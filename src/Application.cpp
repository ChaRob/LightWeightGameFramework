#include <framework/Application.h>

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <iostream>
#include <iterator>
#include <glad/gl.h>

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

namespace
{
    // Ordered to match the public Key enum. Unknown platform keys are ignored.
    constexpr int kGlfwKeyCodes[] =
    {
        // Printable keys
        GLFW_KEY_SPACE,
        GLFW_KEY_APOSTROPHE,
        GLFW_KEY_COMMA,
        GLFW_KEY_MINUS,
        GLFW_KEY_PERIOD,
        GLFW_KEY_SLASH,
        GLFW_KEY_0,
        GLFW_KEY_1,
        GLFW_KEY_2,
        GLFW_KEY_3,
        GLFW_KEY_4,
        GLFW_KEY_5,
        GLFW_KEY_6,
        GLFW_KEY_7,
        GLFW_KEY_8,
        GLFW_KEY_9,
        GLFW_KEY_SEMICOLON,
        GLFW_KEY_EQUAL,
        GLFW_KEY_A,
        GLFW_KEY_B,
        GLFW_KEY_C,
        GLFW_KEY_D,
        GLFW_KEY_E,
        GLFW_KEY_F,
        GLFW_KEY_G,
        GLFW_KEY_H,
        GLFW_KEY_I,
        GLFW_KEY_J,
        GLFW_KEY_K,
        GLFW_KEY_L,
        GLFW_KEY_M,
        GLFW_KEY_N,
        GLFW_KEY_O,
        GLFW_KEY_P,
        GLFW_KEY_Q,
        GLFW_KEY_R,
        GLFW_KEY_S,
        GLFW_KEY_T,
        GLFW_KEY_U,
        GLFW_KEY_V,
        GLFW_KEY_W,
        GLFW_KEY_X,
        GLFW_KEY_Y,
        GLFW_KEY_Z,
        GLFW_KEY_LEFT_BRACKET,
        GLFW_KEY_BACKSLASH,
        GLFW_KEY_RIGHT_BRACKET,
        GLFW_KEY_GRAVE_ACCENT,
        GLFW_KEY_WORLD_1,
        GLFW_KEY_WORLD_2,

        // Editing and navigation
        GLFW_KEY_ESCAPE,
        GLFW_KEY_ENTER,
        GLFW_KEY_TAB,
        GLFW_KEY_BACKSPACE,
        GLFW_KEY_INSERT,
        GLFW_KEY_DELETE,
        GLFW_KEY_RIGHT,
        GLFW_KEY_LEFT,
        GLFW_KEY_DOWN,
        GLFW_KEY_UP,
        GLFW_KEY_PAGE_UP,
        GLFW_KEY_PAGE_DOWN,
        GLFW_KEY_HOME,
        GLFW_KEY_END,

        // Lock and system keys
        GLFW_KEY_CAPS_LOCK,
        GLFW_KEY_SCROLL_LOCK,
        GLFW_KEY_NUM_LOCK,
        GLFW_KEY_PRINT_SCREEN,
        GLFW_KEY_PAUSE,

        // Function keys
        GLFW_KEY_F1,
        GLFW_KEY_F2,
        GLFW_KEY_F3,
        GLFW_KEY_F4,
        GLFW_KEY_F5,
        GLFW_KEY_F6,
        GLFW_KEY_F7,
        GLFW_KEY_F8,
        GLFW_KEY_F9,
        GLFW_KEY_F10,
        GLFW_KEY_F11,
        GLFW_KEY_F12,
        GLFW_KEY_F13,
        GLFW_KEY_F14,
        GLFW_KEY_F15,
        GLFW_KEY_F16,
        GLFW_KEY_F17,
        GLFW_KEY_F18,
        GLFW_KEY_F19,
        GLFW_KEY_F20,
        GLFW_KEY_F21,
        GLFW_KEY_F22,
        GLFW_KEY_F23,
        GLFW_KEY_F24,
        GLFW_KEY_F25,

        // Numeric keypad
        GLFW_KEY_KP_0,
        GLFW_KEY_KP_1,
        GLFW_KEY_KP_2,
        GLFW_KEY_KP_3,
        GLFW_KEY_KP_4,
        GLFW_KEY_KP_5,
        GLFW_KEY_KP_6,
        GLFW_KEY_KP_7,
        GLFW_KEY_KP_8,
        GLFW_KEY_KP_9,
        GLFW_KEY_KP_DECIMAL,
        GLFW_KEY_KP_DIVIDE,
        GLFW_KEY_KP_MULTIPLY,
        GLFW_KEY_KP_SUBTRACT,
        GLFW_KEY_KP_ADD,
        GLFW_KEY_KP_ENTER,
        GLFW_KEY_KP_EQUAL,

        // Modifiers and menu
        GLFW_KEY_LEFT_SHIFT,
        GLFW_KEY_LEFT_CONTROL,
        GLFW_KEY_LEFT_ALT,
        GLFW_KEY_LEFT_SUPER,
        GLFW_KEY_RIGHT_SHIFT,
        GLFW_KEY_RIGHT_CONTROL,
        GLFW_KEY_RIGHT_ALT,
        GLFW_KEY_RIGHT_SUPER,
        GLFW_KEY_MENU,
    };

    static_assert(std::size(kGlfwKeyCodes) == static_cast<std::size_t>(Key::Count),
        "Every Key value must have a GLFW mapping.");

    constexpr MouseButton kMouseButtons[] = {
        MouseButton::Left, MouseButton::Right, MouseButton::Middle,
        MouseButton::Button4, MouseButton::Button5, MouseButton::Button6,
        MouseButton::Button7, MouseButton::Button8
    };
    static_assert(std::size(kMouseButtons) == GLFW_MOUSE_BUTTON_LAST + 1);
}

void Application::KeyCallback(GLFWwindow* _window, int _key, int, int _action, int)
{
    auto* app = static_cast<Application*>(glfwGetWindowUserPointer(_window));
    if (!app)
        return;

    InputAction action;
    switch (_action)
    {
    case GLFW_PRESS:   action = InputAction::Press; break;
    case GLFW_RELEASE: action = InputAction::Release; break;
    case GLFW_REPEAT:  action = InputAction::Repeat; break;
    default: return;
    }

    const auto it = std::find(std::begin(kGlfwKeyCodes), std::end(kGlfwKeyCodes), _key);
    if (it != std::end(kGlfwKeyCodes))
        app->m_input.OnKey(static_cast<Key>(it - std::begin(kGlfwKeyCodes)), action);
}

void Application::MouseButtonCallback(GLFWwindow* _window, int _button, int _action, int)
{
    auto* app = static_cast<Application*>(glfwGetWindowUserPointer(_window));
    if (!app || (_action != GLFW_PRESS && _action != GLFW_RELEASE))
        return;

    if (static_cast<std::size_t>(_button) < std::size(kMouseButtons))
        app->m_input.OnMouseButton(kMouseButtons[_button], _action == GLFW_PRESS);
}

void Application::CursorPositionCallback(GLFWwindow* _window, double _x, double _y)
{
    auto* app = static_cast<Application*>(glfwGetWindowUserPointer(_window));
    if (app)
        app->m_input.OnMouseMove({_x, app->m_height - _y});
}

void Application::ScrollCallback(GLFWwindow* _window, double _x, double _y)
{
    auto* app = static_cast<Application*>(glfwGetWindowUserPointer(_window));
    if (app)
        app->m_input.OnMouseWheel({_x, _y});
}

void Application::CharCallback(GLFWwindow* _window, unsigned int _codePoint)
{
    auto* app = static_cast<Application*>(glfwGetWindowUserPointer(_window));
    if (app)
        app->m_input.OnTextInput(static_cast<char32_t>(_codePoint));
}

bool Application::ApplyCursorMode(void* _context, CursorMode _mode, InputVector2& _position)
{
    auto& app = *static_cast<Application*>(_context);
    int mode;
    switch (_mode)
    {
    case CursorMode::Normal:   mode = GLFW_CURSOR_NORMAL; break;
    case CursorMode::Hidden:   mode = GLFW_CURSOR_HIDDEN; break;
    case CursorMode::Confined: mode = GLFW_CURSOR_CAPTURED; break;
    case CursorMode::Disabled: mode = GLFW_CURSOR_DISABLED; break;
    default: return false;
    }

    const auto check = [](const char* _operation)
    {
        const char* description = nullptr;
        const int error = glfwGetError(&description);
        if (error == GLFW_NO_ERROR)
            return true;
        std::fprintf(stderr, "%s: GLFW error %d (%s)\n", _operation, error,
            description ? description : "no description");
        return false;
    };

    check("Before cursor mode change");
    glfwSetInputMode(app.m_window, GLFW_CURSOR, mode);
    if (!check("glfwSetInputMode"))
        return false;
    const int actual = glfwGetInputMode(app.m_window, GLFW_CURSOR);
    if (!check("glfwGetInputMode") || actual != mode)
        return false;

    double x = 0.0;
    double y = 0.0;
    glfwGetCursorPos(app.m_window, &x, &y);
    if (!check("glfwGetCursorPos"))
        return false;
    _position = {x, app.m_height - y};
    return true;
}

void Application::FocusCallback(GLFWwindow* _window, int _focused)
{
    auto* app = static_cast<Application*>(glfwGetWindowUserPointer(_window));
    if (!app)
        return;

    if (_focused == GLFW_TRUE)
    {
        double x = 0.0;
        double y = 0.0;
        glfwGetCursorPos(_window, &x, &y);
        app->m_input.OnFocus(true, InputVector2{x, app->m_height - y});
    }
    else
        app->m_input.OnFocus(false);
}

void Application::CursorEnterCallback(GLFWwindow* _window, int _inside)
{
    auto* app = static_cast<Application*>(glfwGetWindowUserPointer(_window));
    if (app)
        app->m_input.OnCursorBoundary(_inside == GLFW_TRUE);
}

Application::~Application()
{
    if (m_window != nullptr)
    {
        glfwSetKeyCallback(m_window, nullptr);
        glfwSetMouseButtonCallback(m_window, nullptr);
        glfwSetCursorPosCallback(m_window, nullptr);
        glfwSetScrollCallback(m_window, nullptr);
        glfwSetCharCallback(m_window, nullptr);
        glfwSetWindowFocusCallback(m_window, nullptr);
        glfwSetCursorEnterCallback(m_window, nullptr);
        m_input.Shutdown();
        glfwSetWindowUserPointer(m_window, nullptr);
        glfwDestroyWindow(m_window);
        m_window = nullptr;
    }

    glfwTerminate();
}

bool Application::Initialize(const char* _windowTitle)
{
    if (glfwInit() != GLFW_TRUE)
    {
        std::cerr << "Failed to initialize GLFW.\n";
        return false;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(
        GLFW_OPENGL_PROFILE,
        GLFW_OPENGL_CORE_PROFILE
    );

    // 이번 단계에서는 Window 크기 고정
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

    m_window = glfwCreateWindow(
        m_width,
        m_height,
        (_windowTitle != nullptr && _windowTitle[0] != '\0') ? _windowTitle : "LightWeightGameFramework",
        nullptr,
        nullptr
    );

    if (m_window == nullptr)
    {
        std::cerr << "Failed to create GLFW window.\n";
        return false;
    }

    glfwMakeContextCurrent(m_window);

    if (gladLoadGL(reinterpret_cast<GLADloadfunc>(glfwGetProcAddress)) == 0)
    {
        std::cerr << "Failed to initialize GLAD.\n";
        return false;
    }

    std::cout
        << "OpenGL Version: "
        << reinterpret_cast<const char*>(glGetString(GL_VERSION))
        << '\n';

    glViewport(
        0,
        0,
        m_width,
        m_height
    );

    double x = 0.0;
    double y = 0.0;
    glfwGetCursorPos(m_window, &x, &y);
    const bool focused = glfwGetWindowAttrib(m_window, GLFW_FOCUSED) == GLFW_TRUE;
    const bool inside = glfwGetWindowAttrib(m_window, GLFW_HOVERED) == GLFW_TRUE;
    if (!m_input.Initialize({x, m_height - y}, focused, inside, ApplyCursorMode, this))
    {
        glfwDestroyWindow(m_window);
        m_window = nullptr;
        glfwTerminate();
        return false;
    }
    glfwSetWindowUserPointer(m_window, this);
    glfwSetKeyCallback(m_window, KeyCallback);
    glfwSetMouseButtonCallback(m_window, MouseButtonCallback);
    glfwSetCursorPosCallback(m_window, CursorPositionCallback);
    glfwSetScrollCallback(m_window, ScrollCallback);
    glfwSetCharCallback(m_window, CharCallback);
    glfwSetWindowFocusCallback(m_window, FocusCallback);
    glfwSetCursorEnterCallback(m_window, CursorEnterCallback);

    m_previousTime = glfwGetTime();

    return true;
}

bool Application::IsRunning() const
{
    return glfwWindowShouldClose(m_window) == GLFW_FALSE;
}

void Application::BeginFrame()
{
    glfwPollEvents();
    m_input.PublishFrame();

    const double currentTime = glfwGetTime();

    m_deltaTime = static_cast<float>(currentTime - m_previousTime);

    m_previousTime = currentTime;
}

void Application::EndFrame()
{
    glfwSwapBuffers(m_window);
}

float Application::GetDeltaTime() const
{
    return m_deltaTime;
}

bool Application::IsKeyDown(Key _key) const
{
    return m_input.IsKeyDown(_key);
}

bool Application::IsKeyPressed(Key _key) const
{
    return m_input.IsKeyPressed(_key);
}

bool Application::IsKeyReleased(Key _key) const
{
    return m_input.IsKeyReleased(_key);
}

void Application::RequestClose()
{
    glfwSetWindowShouldClose(
        m_window,
        GLFW_TRUE
    );
}

int Application::GetWidth() const
{
    return m_width;
}

int Application::GetHeight() const
{
    return m_height;
}

bool Application::IsMouseButtonDown(MouseButton _button) const
{
    return m_input.IsMouseButtonDown(_button);
}

bool Application::IsMouseButtonPressed(MouseButton _button) const
{
    return m_input.IsMouseButtonPressed(_button);
}

bool Application::IsMouseButtonReleased(MouseButton _button) const
{
    return m_input.IsMouseButtonReleased(_button);
}

double Application::GetMouseX() const
{
    return m_input.GetMouseX();
}

double Application::GetMouseY() const
{
    return m_input.GetMouseY();
}
