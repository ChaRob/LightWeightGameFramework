#include <framework/InputSystem.h>

#include <cmath>
#include <cstdio>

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

void InputSystem::Initialize(InputVector2 _position)
{
    m_pending = {};
    OnMouseMove(_position);
    m_published = m_pending;
}

void InputSystem::Shutdown()
{
    m_pending = {};
    m_published = {};
}

void InputSystem::DigitalInputState::SetDown(bool _down)
{
    if (down == _down)
        return;

    down = _down;
    if (down)
        pressed = true;
    else
        released = true;
}

void InputSystem::OnKey(Key _key, bool _down)
{
    if (IsValid(_key, m_pending.keys))
        m_pending.keys[static_cast<std::size_t>(_key)].SetDown(_down);
}

void InputSystem::OnMouseButton(MouseButton _button, bool _down)
{
    if (IsValid(_button, m_pending.buttons))
        m_pending.buttons[static_cast<std::size_t>(_button)].SetDown(_down);
}

void InputSystem::OnMouseMove(InputVector2 _position)
{
    if (std::isfinite(_position.x) && std::isfinite(_position.y))
        m_pending.position = _position;
#ifndef NDEBUG
    else
    {
        static const bool reported = (std::fputs("InputSystem: non-finite mouse position\n", stderr), true);
        (void)reported;
    }
#endif
}

void InputSystem::PublishFrame()
{
    m_published = m_pending;

    // Only transitions expire. Callbacks after publication belong to the next frame.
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
