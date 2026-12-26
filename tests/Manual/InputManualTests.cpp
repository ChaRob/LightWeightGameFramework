#include <framework/Application.h>
#include <glad/gl.h>

#include <iomanip>
#include <iostream>
#include <string>

namespace
{
    bool Run(bool _text)
    {
        Application app;
        if (!app.Initialize(_text ? "LWGF - type text here (Esc to exit)"
                                  : "LWGF - move, scroll and click here (Esc to exit)"))
            return false;

        if (_text)
            std::cout << "Type A1! and commit Hangul (HAN = U+D55C). Check order and repeats.\n";
        else
            std::cout << "Move right/up (+X/+Y), scroll both axes and press/release available buttons 1-8.\n";
        std::cout << "Use the test window. Esc returns to the menu.\n" << std::flush;

        const auto& input = app.GetInput();
        unsigned int frame = 0;
        while (app.IsRunning())
        {
            app.BeginFrame();
            ++frame;
            bool moved = false;
            bool scrolled = false;
            for (const auto& event : input.GetEvents())
            {
                if (_text)
                {
                    if (const auto* text = event.GetIf<TextInputEvent>())
                        std::cout << frame << " U+" << std::hex << std::uppercase << std::setw(4)
                                  << std::setfill('0') << static_cast<unsigned int>(text->codePoint)
                                  << std::dec << '\n';
                    continue;
                }

                if (const auto* button = event.GetIf<MouseButtonEvent>())
                {
                    std::cout << frame << " button " << static_cast<int>(button->button) + 1
                              << (button->action == InputAction::Press ? " press" : " release")
                              << " at " << button->position.x << ", " << button->position.y << '\n';
                }
                if (const auto* wheel = event.GetIf<MouseWheelEvent>())
                {
                    scrolled = true;
                    std::cout << frame << " scroll " << wheel->scrollDelta.x << ", " << wheel->scrollDelta.y
                              << " at " << wheel->position.x << ", " << wheel->position.y << '\n';
                }
                if (event.GetIf<MouseMoveEvent>())
                    moved = true;
            }
            if (moved || scrolled)
            {
                const auto delta = input.GetMouseDelta();
                const auto wheel = input.GetMouseWheel();
                std::cout << frame << " position " << input.GetMouseX() << ", " << input.GetMouseY()
                          << " delta " << delta.x << ", " << delta.y
                          << " wheel " << wheel.x << ", " << wheel.y << '\n';
            }
            if (input.HasEventOverflow())
                std::cout << frame << " dropped " << input.GetDroppedEventCount() << '\n';
            if (input.IsKeyPressed(Key::ESCAPE))
                app.RequestClose();
            glClear(GL_COLOR_BUFFER_BIT);
            app.EndFrame();
        }
        return true;
    }
}

int main()
{
    std::string choice;
    while (true)
    {
        std::cout << "\n1 Mouse / 2 Unicode / 0 Exit > ";
        if (!std::getline(std::cin, choice) || choice == "0")
            return 0;
        if (choice != "1" && choice != "2")
            continue;

        if (!Run(choice == "2"))
        {
            std::cerr << "Window initialization failed. Test not run.\n";
            return 1;
        }
        std::cout << "Observed result [p=pass, f=fail, Enter=unverified] > ";
        std::string result;
        if (!std::getline(std::cin, result))
            return 0;
        std::cout << "Test " << choice << ": "
                  << (result == "p" ? "PASS" : result == "f" ? "FAIL" : "UNVERIFIED") << '\n';
    }
}
