#include <framework/InputSystem.h>

#include <iostream>
#include <limits>

#define CHECK(_condition) do { if (!(_condition)) { std::cerr << "Line " << __LINE__ << ": " #_condition << '\n'; return 1; } } while (false)

class InputSystemTestAccess
{
public:
    static int Run()
    {
        InputSystem input;
        const auto key = Key::W;
        const auto button = MouseButton::Middle;
        CHECK(!input.IsKeyDown(key) && !input.IsMouseButtonDown(button));
        CHECK(input.GetMouseX() == 0 && input.GetMouseY() == 0);
        input.Initialize({12.5, 30});
        CHECK(input.GetMousePosition().x == 12.5 && input.GetMouseY() == 30);

        input.OnKey(key, false);
        input.OnMouseButton(button, false);
        input.PublishFrame();
        CHECK(!input.IsKeyReleased(key) && !input.IsMouseButtonReleased(button));

        input.OnKey(key, true);
        input.OnMouseButton(button, true);
        input.OnMouseMove({-3, 7});
        CHECK(!input.IsKeyPressed(key) && !input.IsMouseButtonDown(button));
        CHECK(input.GetMouseX() == 12.5);
        input.PublishFrame();
        CHECK(input.IsKeyDown(key) && input.IsKeyPressed(key) && !input.IsKeyReleased(key));
        CHECK(input.IsMouseButtonDown(button) && input.IsMouseButtonPressed(button));
        CHECK(!input.IsMouseButtonReleased(button));

        input.OnKey(key, true);
        input.OnMouseButton(button, true);
        input.OnMouseMove({std::numeric_limits<double>::infinity(), 20});
        input.OnMouseMove({0, std::numeric_limits<double>::quiet_NaN()});
        input.PublishFrame();
        CHECK(input.GetMouseX() == -3 && input.GetMouseY() == 7);
        CHECK(input.IsKeyDown(key) && !input.IsKeyPressed(key));
        CHECK(input.IsMouseButtonDown(button) && !input.IsMouseButtonPressed(button));

        input.OnKey(key, false);
        input.OnMouseButton(button, false);
        CHECK(input.IsKeyDown(key) && input.IsMouseButtonDown(button));
        input.PublishFrame();
        CHECK(!input.IsKeyDown(key) && input.IsKeyReleased(key));
        CHECK(!input.IsMouseButtonDown(button) && input.IsMouseButtonReleased(button));
        input.PublishFrame();
        CHECK(!input.IsKeyReleased(key) && !input.IsMouseButtonReleased(button));

        for (bool finishDown : {false, true})
        {
            for (bool down : {true, false, finishDown})
            {
                input.OnKey(key, down);
                input.OnMouseButton(button, down);
            }
            input.PublishFrame();
            CHECK(input.IsKeyDown(key) == finishDown);
            CHECK(input.IsKeyPressed(key) && input.IsKeyReleased(key));
            CHECK(input.IsMouseButtonDown(button) == finishDown);
            CHECK(input.IsMouseButtonPressed(button) && input.IsMouseButtonReleased(button));
        }

        for (auto invalid : {static_cast<Key>(-1), Key::Count})
        {
            input.OnKey(invalid, true);
            CHECK(!input.IsKeyDown(invalid) && !input.IsKeyPressed(invalid) && !input.IsKeyReleased(invalid));
        }
        for (auto invalid : {static_cast<MouseButton>(-1), static_cast<MouseButton>(8)})
        {
            input.OnMouseButton(invalid, true);
            CHECK(!input.IsMouseButtonDown(invalid) && !input.IsMouseButtonPressed(invalid));
            CHECK(!input.IsMouseButtonReleased(invalid));
        }
        input.PublishFrame();
        CHECK(input.IsKeyDown(key) && !input.IsKeyPressed(key) && !input.IsKeyReleased(key));
        CHECK(input.IsMouseButtonDown(button) && !input.IsMouseButtonPressed(button));
        CHECK(!input.IsMouseButtonReleased(button) && !input.IsMouseButtonDown(MouseButton::Left));
        input.Shutdown();
        input.Shutdown();
        CHECK(!input.IsKeyDown(key) && !input.IsMouseButtonDown(button));
        CHECK(input.GetMouseY() == 0);
        std::cout << "InputFrameState bytes = " << sizeof(InputSystem::InputFrameState)
                  << ", InputSystem bytes = " << sizeof(InputSystem) << '\n';
        return 0;
    }
};

int main()
{
    return InputSystemTestAccess::Run();
}
