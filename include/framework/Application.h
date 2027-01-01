#pragma once

#include <framework/InputSystem.h>

struct GLFWwindow;

class Application
{
public:
    Application() = default;
    ~Application();

    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    bool Initialize(const char* _windowTitle = "LightWeightGameFramework");

    bool IsRunning() const;

    void BeginFrame();
    void EndFrame();

    float GetDeltaTime() const;

    InputSystem& GetInput() { return m_input; }
    const InputSystem& GetInput() const { return m_input; }

    // Compatibility only. Prefer GetInput() for keyboard and mouse queries.
    // Pressed and Released may both be true in one frame.
    bool IsKeyDown(Key _key) const;
    bool IsKeyPressed(Key _key) const;
    bool IsKeyReleased(Key _key) const;

    void RequestClose();

    int GetWidth() const;
    int GetHeight() const;

    bool IsMouseButtonDown(MouseButton _button) const;
    bool IsMouseButtonPressed(MouseButton _button) const;
    bool IsMouseButtonReleased(MouseButton _button) const;

    double GetMouseX() const;
    double GetMouseY() const;

private:
    GLFWwindow* m_window = nullptr;

    double m_previousTime = 0.0;
    float m_deltaTime = 0.0f;

    int m_width = 1280;
    int m_height = 720;

    InputSystem m_input;

    static bool ApplyCursorMode(void* _context, CursorMode _mode, InputVector2& _position);
    static void FocusCallback(GLFWwindow* _window, int _focused);
    static void CursorEnterCallback(GLFWwindow* _window, int _inside);
    static void KeyCallback(GLFWwindow* _window, int _key, int, int _action, int);
    static void MouseButtonCallback(GLFWwindow* _window, int _button, int _action, int);
    static void ScrollCallback(GLFWwindow* _window, double _x, double _y);
    static void CharCallback(GLFWwindow* _window, unsigned int _codePoint);
    static void CursorPositionCallback(GLFWwindow* _window, double _x, double _y);
};
