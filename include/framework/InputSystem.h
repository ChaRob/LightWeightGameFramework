#pragma once

#include <framework/Key.h>
#include <framework/MouseButton.h>
#include <array>
#include <cstddef>

struct InputVector2
{
    double x = 0.0;
    double y = 0.0;
};

class InputSystem
{
    friend class Application;
    friend class InputSystemTestAccess;

public:
    InputSystem(const InputSystem&) = delete;
    InputSystem& operator=(const InputSystem&) = delete;

    bool IsKeyDown(Key _key) const;
    bool IsKeyPressed(Key _key) const;
    bool IsKeyReleased(Key _key) const;
    bool IsMouseButtonDown(MouseButton _button) const;
    bool IsMouseButtonPressed(MouseButton _button) const;
    bool IsMouseButtonReleased(MouseButton _button) const;

    InputVector2 GetMousePosition() const { return m_published.position; }
    double GetMouseX() const { return m_published.position.x; }
    double GetMouseY() const { return m_published.position.y; }

private:
    InputSystem() = default;

    struct DigitalInputState
    {
        bool down = false;
        bool pressed = false;
        bool released = false;

        void SetDown(bool _down);
    };

    struct InputFrameState
    {
        std::array<DigitalInputState, static_cast<std::size_t>(Key::Count)> keys{};
        std::array<DigitalInputState, static_cast<std::size_t>(MouseButton::Middle) + 1> buttons{};
        InputVector2 position{};
    };

    void Initialize(InputVector2 _position);
    void Shutdown();
    void OnKey(Key _key, bool _down);
    void OnMouseButton(MouseButton _button, bool _down);
    void OnMouseMove(InputVector2 _position);
    void PublishFrame();

    InputFrameState m_pending{};
    InputFrameState m_published{};
};
