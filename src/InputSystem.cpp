#include <framework/InputSystem.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <new>
#include <type_traits>

namespace
{
    template<typename Enum, typename Array>
    bool IsValid(Enum _value, const Array& _states)
    {
        if (static_cast<std::size_t>(_value) < _states.size())
            return true;
#ifndef NDEBUG
        static const bool reported = (std::fputs("InputSystem: invalid digital input index\n", stderr), true);
        (void)reported;
#endif
        return false;
    }
}

static_assert(std::is_nothrow_move_constructible_v<InputEvent>);
static_assert(std::is_nothrow_copy_constructible_v<InputEvent>);

void ModifierState::Update(Key _key, bool _down)
{
    Bit bit;
    switch (_key)
    {
    case Key::LEFT_CONTROL:  bit = LeftCtrl; break;
    case Key::RIGHT_CONTROL: bit = RightCtrl; break;
    case Key::LEFT_SHIFT:    bit = LeftShift; break;
    case Key::RIGHT_SHIFT:   bit = RightShift; break;
    case Key::LEFT_ALT:      bit = LeftAlt; break;
    case Key::RIGHT_ALT:     bit = RightAlt; break;
    case Key::LEFT_SUPER:    bit = LeftSuper; break;
    case Key::RIGHT_SUPER:   bit = RightSuper; break;
    default: return;
    }
    if (_down)
        m_bits |= bit;
    else
        m_bits &= static_cast<std::uint8_t>(~bit);
}

bool InputSystem::Initialize(InputVector2 _position, bool _focused, bool _inside,
    CursorControl _control, void* _context)
{
    Shutdown();
    try
    {
        m_reserve(m_pendingEvents, kInitialCapacity);
        m_reserve(m_publishedEvents, kInitialCapacity);
    }
    catch (const std::bad_alloc&)
    {
        std::fprintf(stderr, "InputSystem: failed to reserve %zu events per buffer\n", kInitialCapacity);
        Shutdown();
        return false;
    }

    m_control = _control;
    m_context = _context;
    m_effective = CursorMode::Normal;
    m_pending.focused = _focused;
    m_pending.inside = _inside;
    if (std::isfinite(_position.x) && std::isfinite(_position.y))
    {
        m_pending.position = _position;
        m_hasMouseBaseline = _focused && _inside;
    }
    m_published = m_pending;
    return true;
}

void InputSystem::Shutdown()
{
    if (m_control)
        ApplyMode(CursorMode::Normal);
    m_control = nullptr;
    m_context = nullptr;
    m_requested = CursorMode::Normal;
    m_effective.reset();
    m_restorePending = false;
    m_ignorePositionEcho = false;
    m_hasMouseBaseline = false;
    m_pending = {};
    m_published = {};
    EventBuffer{}.swap(m_pendingEvents);
    EventBuffer{}.swap(m_publishedEvents);
}

void InputSystem::ResetMouseBaseline(InputVector2 _position)
{
    m_hasMouseBaseline = std::isfinite(_position.x) && std::isfinite(_position.y);
    if (m_hasMouseBaseline)
        m_pending.position = _position;
    m_ignorePositionEcho = m_hasMouseBaseline;
}

bool InputSystem::ApplyMode(CursorMode _mode)
{
    if (m_effective == _mode)
        return true;

    InputVector2 position{};
    m_applyingMode = true;
    const bool applied = m_control(m_context, _mode, position);
    m_applyingMode = false;
    if (!applied)
    {
        m_effective.reset();
        m_hasMouseBaseline = false;
        m_ignorePositionEcho = false;
        std::fprintf(stderr, "InputSystem: failed to apply cursor mode %d\n", static_cast<int>(_mode));
        return false;
    }

    m_effective = _mode;
    if (m_pending.focused)
        ResetMouseBaseline(position);
    return true;
}

bool InputSystem::SetCursorMode(CursorMode _mode)
{
    if (!m_control || m_applyingMode)
        return false;

    switch (_mode)
    {
    case CursorMode::Normal:
    case CursorMode::Hidden:
    case CursorMode::Confined:
    case CursorMode::Disabled:
        break;
    default:
#ifndef NDEBUG
        static const bool reported = (std::fputs("InputSystem: invalid cursor mode\n", stderr), true);
        (void)reported;
#endif
        return false;
    }

    if (m_pending.focused)
    {
        m_restorePending = false;
        const CursorMode previous = m_effective.value_or(m_requested);
        if (!ApplyMode(_mode))
        {
            ApplyMode(previous);
            return false;
        }
    }
    m_requested = _mode;
    return true;
}

void InputSystem::OnFocus(bool _focused, std::optional<InputVector2> _position)
{
    if (m_pending.focused == _focused)
        return;

    m_pending.focused = _focused;
    Record(FocusEvent{_focused});
    m_hasMouseBaseline = false;
    m_ignorePositionEcho = false;
    m_restorePending = _focused && m_control;
    if (_focused)
    {
        if (_position)
            ResetMouseBaseline(*_position);
        return;
    }

    // Synthetic releases follow enum order, with modifiers sampled after each release.
    for (std::size_t i = 0; i < m_pending.keys.size(); ++i)
    {
        auto& state = m_pending.keys[i];
        if (!state.down)
            continue;
        const auto key = static_cast<Key>(i);
        state.SetDown(false);
        m_pending.modifiers.Update(key, false);
        Record(KeyboardEvent{key, InputAction::Release, ReleaseReason::FocusLost});
    }
    for (std::size_t i = 0; i < m_pending.buttons.size(); ++i)
    {
        auto& state = m_pending.buttons[i];
        if (!state.down)
            continue;
        state.SetDown(false);
        Record(MouseButtonEvent{static_cast<MouseButton>(i), InputAction::Release,
            ReleaseReason::FocusLost, m_pending.position});
    }
    if (m_control)
        ApplyMode(CursorMode::Normal);
}

void InputSystem::OnCursorBoundary(bool _inside)
{
    if (m_pending.inside == _inside)
        return;

    m_pending.inside = _inside;
    Record(CursorBoundaryEvent{_inside});
    // During an external drag GLFW can keep delivering positions across the edge.
    if (_inside && std::none_of(m_pending.buttons.begin(), m_pending.buttons.end(),
        [](const DigitalInputState& _button) { return _button.down; }))
    {
        m_hasMouseBaseline = false;
        m_ignorePositionEcho = false;
    }
}

void InputSystem::Record(const InputEvent::Payload& _payload)
{
    // No callbacks are registered before both buffers have been reserved.
    if (m_pendingEvents.capacity() == 0)
        return;

    // Keep the complete prefix. Once a gap occurs, count every subsequent
    // eligible event without attempting another allocation in this interval.
    if (m_pending.overflow != EventOverflowReason::None)
    {
        ++m_pending.dropped;
        return;
    }

    const auto size = m_pendingEvents.size();
    const auto capacity = m_pendingEvents.capacity();
    if (size >= kMaxEvents)
    {
        m_pending.overflow = EventOverflowReason::CapacityLimit;
    }
    else if (size == capacity)
    {
        const auto requested = capacity >= kMaxEvents / 2 ? kMaxEvents : capacity * 2;
        try
        {
            m_reserve(m_pendingEvents, requested);
        }
        catch (const std::bad_alloc&)
        {
            m_pending.overflow = EventOverflowReason::AllocationFailed;
            if (m_published.overflow != m_pending.overflow)
                std::fprintf(stderr, "InputSystem: event allocation failed (%zu -> %zu)\n",
                    capacity, requested);
        }
    }

    if (m_pending.overflow != EventOverflowReason::None)
    {
        ++m_pending.dropped;
        return;
    }

    // Capacity is available and InputEvent moves cannot throw.
    m_pendingEvents.push_back(InputEvent(m_pending.modifiers, _payload));
}

void InputSystem::DigitalInputState::SetDown(bool _down)
{
    down = _down;
    if (down)
        pressed = true;
    else
        released = true;
}

void InputSystem::OnKey(Key _key, InputAction _action)
{
    if (!m_pending.focused || !IsValid(_key, m_pending.keys))
        return;

    auto& state = m_pending.keys[static_cast<std::size_t>(_key)];
    switch (_action)
    {
    case InputAction::Repeat:
        if (!state.down)
            return;
        break;
    case InputAction::Press:
    case InputAction::Release:
        if (state.down == (_action == InputAction::Press))
            return;
        state.SetDown(_action == InputAction::Press);
        m_pending.modifiers.Update(_key, state.down);
        break;
    default:
        return;
    }

    Record(KeyboardEvent{_key, _action,
        _action == InputAction::Release ? ReleaseReason::Normal : ReleaseReason::None});
}

void InputSystem::OnMouseButton(MouseButton _button, bool _down)
{
    if (!m_pending.focused || !IsValid(_button, m_pending.buttons))
        return;

    auto& state = m_pending.buttons[static_cast<std::size_t>(_button)];
    if (state.down == _down)
        return;

    state.SetDown(_down);
    Record(MouseButtonEvent{_button, _down ? InputAction::Press : InputAction::Release,
        _down ? ReleaseReason::None : ReleaseReason::Normal, m_pending.position});
}

void InputSystem::OnMouseMove(InputVector2 _position)
{
    if (!m_pending.focused || m_applyingMode)
        return;

    if (!std::isfinite(_position.x) || !std::isfinite(_position.y))
    {
#ifndef NDEBUG
        static const bool reported = (std::fputs("InputSystem: non-finite mouse position\n", stderr), true);
        (void)reported;
#endif
        return;
    }

    if (m_ignorePositionEcho)
    {
        m_ignorePositionEcho = false;
        if (_position.x == m_pending.position.x && _position.y == m_pending.position.y)
            return;
    }
    InputVector2 delta{};
    if (m_hasMouseBaseline)
        delta = {_position.x - m_pending.position.x, _position.y - m_pending.position.y};
    m_hasMouseBaseline = true;
    m_pending.delta.x += delta.x;
    m_pending.delta.y += delta.y;
    m_pending.position = _position;
    Record(MouseMoveEvent{_position, delta});
}

void InputSystem::OnMouseWheel(InputVector2 _scroll)
{
    if (!m_pending.focused)
        return;

    if (!std::isfinite(_scroll.x) || !std::isfinite(_scroll.y))
    {
#ifndef NDEBUG
        static const bool reported = (std::fputs("InputSystem: non-finite wheel offset\n", stderr), true);
        (void)reported;
#endif
        return;
    }

    m_pending.wheel.x += _scroll.x;
    m_pending.wheel.y += _scroll.y;
    Record(MouseWheelEvent{m_pending.position, _scroll});
}

void InputSystem::OnTextInput(char32_t _codePoint)
{
    if (!m_pending.focused)
        return;

    if (_codePoint > 0x10FFFF || (_codePoint >= 0xD800 && _codePoint <= 0xDFFF))
    {
#ifndef NDEBUG
        static const bool reported = (std::fputs("InputSystem: invalid Unicode scalar\n", stderr), true);
        (void)reported;
#endif
        return;
    }

    Record(TextInputEvent{_codePoint});
}

void InputSystem::PublishFrame()
{
    // On Win32 GLFW also processes cursor capture after its focus callback returns.
    if (m_restorePending)
    {
        m_restorePending = false;
        if (!ApplyMode(m_requested))
            ApplyMode(CursorMode::Normal);
    }

    if (m_pending.overflow != EventOverflowReason::None && m_pending.overflow != m_published.overflow)
    {
        std::fprintf(stderr, "InputSystem: event overflow (%s), kept %zu, dropped %zu\n",
            m_pending.overflow == EventOverflowReason::CapacityLimit ? "limit" : "allocation",
            m_pendingEvents.size(), m_pending.dropped);
    }
    m_published = m_pending;
    m_pendingEvents.swap(m_publishedEvents);
    m_pendingEvents.clear();
    m_pending.overflow = EventOverflowReason::None;
    m_pending.dropped = 0;
    m_pending.delta = {};
    m_pending.wheel = {};

    // Callbacks after publication belong to the next frame.
    for (auto& key : m_pending.keys)
        key.pressed = key.released = false;
    for (auto& button : m_pending.buttons)
        button.pressed = button.released = false;
}

bool InputSystem::IsKeyDown(Key _key) const
{
    return IsValid(_key, m_published.keys)
        && m_published.keys[static_cast<std::size_t>(_key)].down;
}

bool InputSystem::IsKeyPressed(Key _key) const
{
    return IsValid(_key, m_published.keys)
        && m_published.keys[static_cast<std::size_t>(_key)].pressed;
}

bool InputSystem::IsKeyReleased(Key _key) const
{
    return IsValid(_key, m_published.keys)
        && m_published.keys[static_cast<std::size_t>(_key)].released;
}

bool InputSystem::IsMouseButtonDown(MouseButton _button) const
{
    return IsValid(_button, m_published.buttons)
        && m_published.buttons[static_cast<std::size_t>(_button)].down;
}

bool InputSystem::IsMouseButtonPressed(MouseButton _button) const
{
    return IsValid(_button, m_published.buttons)
        && m_published.buttons[static_cast<std::size_t>(_button)].pressed;
}

bool InputSystem::IsMouseButtonReleased(MouseButton _button) const
{
    return IsValid(_button, m_published.buttons)
        && m_published.buttons[static_cast<std::size_t>(_button)].released;
}
