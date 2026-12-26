#include <framework/InputSystem.h>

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

bool InputSystem::Initialize(InputVector2 _position)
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

    if (std::isfinite(_position.x) && std::isfinite(_position.y))
    {
        m_pending.position = _position;
        m_hasMouseBaseline = true;
    }
    m_published = m_pending;
    return true;
}

void InputSystem::Shutdown()
{
    m_hasMouseBaseline = false;
    m_pending = {};
    m_published = {};
    EventBuffer{}.swap(m_pendingEvents);
    EventBuffer{}.swap(m_publishedEvents);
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
    if (!IsValid(_key, m_pending.keys))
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
    if (!IsValid(_button, m_pending.buttons))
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
    if (!std::isfinite(_position.x) || !std::isfinite(_position.y))
    {
#ifndef NDEBUG
        static const bool reported = (std::fputs("InputSystem: non-finite mouse position\n", stderr), true);
        (void)reported;
#endif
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
