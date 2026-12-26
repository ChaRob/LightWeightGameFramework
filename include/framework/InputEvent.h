#pragma once

#include <framework/Key.h>
#include <framework/MouseButton.h>
#include <cstdint>
#include <variant>

struct InputVector2
{
    double x = 0.0;
    double y = 0.0;
};

enum class InputAction : std::uint8_t { Press, Release, Repeat };
enum class ReleaseReason : std::uint8_t { None, Normal, FocusLost };

class ModifierState
{
    friend class InputSystem;

public:
    bool IsLeftCtrl() const { return m_bits & LeftCtrl; }
    bool IsRightCtrl() const { return m_bits & RightCtrl; }
    bool IsCtrl() const { return IsLeftCtrl() || IsRightCtrl(); }
    bool IsLeftShift() const { return m_bits & LeftShift; }
    bool IsRightShift() const { return m_bits & RightShift; }
    bool IsShift() const { return IsLeftShift() || IsRightShift(); }
    bool IsLeftAlt() const { return m_bits & LeftAlt; }
    bool IsRightAlt() const { return m_bits & RightAlt; }
    bool IsAlt() const { return IsLeftAlt() || IsRightAlt(); }
    bool IsLeftSuper() const { return m_bits & LeftSuper; }
    bool IsRightSuper() const { return m_bits & RightSuper; }
    bool IsSuper() const { return IsLeftSuper() || IsRightSuper(); }

private:
    enum Bit : std::uint8_t
    {
        LeftCtrl = 1, RightCtrl = 2, LeftShift = 4, RightShift = 8,
        LeftAlt = 16, RightAlt = 32, LeftSuper = 64, RightSuper = 128
    };

    void Update(Key _key, bool _down);
    std::uint8_t m_bits = 0;
};

struct KeyboardEvent
{
    Key key;
    InputAction action;
    ReleaseReason releaseReason;
};

struct MouseButtonEvent
{
    MouseButton button;
    InputAction action;
    ReleaseReason releaseReason;
    InputVector2 position;
};

struct MouseMoveEvent
{
    InputVector2 position;
    InputVector2 delta;
};

struct MouseWheelEvent
{
    InputVector2 position;
    InputVector2 scrollDelta;
};

struct TextInputEvent { char32_t codePoint; };
struct FocusEvent { bool focused; };
struct CursorBoundaryEvent { bool inside; };

class InputEvent
{
    friend class InputSystem;

public:
    const ModifierState& GetModifiers() const { return m_modifiers; }

    template<typename T>
    const T* GetIf() const { return std::get_if<T>(&m_payload); }

private:
    using Payload = std::variant<KeyboardEvent, MouseButtonEvent, MouseMoveEvent,
        MouseWheelEvent, TextInputEvent, FocusEvent, CursorBoundaryEvent>;

    InputEvent(ModifierState _modifiers, const Payload& _payload)
        : m_modifiers(_modifiers), m_payload(_payload) {}

    ModifierState m_modifiers;
    Payload m_payload;
};
