#include <framework/Application.h>
#include <glad/gl.h>

#include <chrono>
#include <thread>
#include <iomanip>
#include <iostream>
#include <string>

namespace
{
    const char* ModeName(CursorMode _mode)
    {
        switch (_mode)
        {
        case CursorMode::Normal: return "Normal";
        case CursorMode::Hidden: return "Hidden";
        case CursorMode::Confined: return "Confined";
        case CursorMode::Disabled: return "Disabled";
        }
        return "Unknown";
    }

    void PrintStatus(const InputSystem& _input)
    {
        const auto mode = _input.GetEffectiveCursorMode();
        std::cout << "focused=" << _input.IsFocused() << " inside=" << _input.IsCursorInside()
                  << " requested=" << ModeName(_input.GetCursorMode())
                  << " effective=" << (mode ? ModeName(*mode) : "Unknown") << '\n';
    }

    bool RunCursor()
    {
        Application app;
        if (!app.Initialize("LWGF | 1 Normal  2 Hidden  3 Confined  4 Disabled  Esc Exit"))
            return false;
        auto& input = app.GetInput();
        std::cout << "1 Normal, 2 Hidden, 3 Confined, 4 Disabled. Esc closes the window.\n"
                  << "Hold W and Alt+Tab: expect FocusLost releases, Normal, then mode restore.\n"
                  << "Drag outside in Normal: expect leave and a normal button release.\n"
                  << "Check delta after switching. First movement and periodic samples are shown.\n";
        PrintStatus(input);
        bool sampleNext = true;
        unsigned int frame = 0;
        while (app.IsRunning())
        {
            app.BeginFrame();
            ++frame;
            bool changed = false;
            bool moved = false;
            for (const auto& event : input.GetEvents())
            {
                if (const auto* focus = event.GetIf<FocusEvent>())
                {
                    std::cout << frame << (focus->focused ? " focus gained" : " focus lost") << '\n';
                    changed = true;
                }
                if (const auto* edge = event.GetIf<CursorBoundaryEvent>())
                {
                    std::cout << frame << (edge->inside ? " enter" : " leave") << '\n';
                    changed = true;
                }
                if (const auto* key = event.GetIf<KeyboardEvent>())
                {
                    if (key->action == InputAction::Release)
                        std::cout << frame << " key " << static_cast<int>(key->key)
                                  << (key->releaseReason == ReleaseReason::FocusLost ? " FocusLost" : " Normal") << '\n';
                    if (key->action != InputAction::Press)
                        continue;
                    CursorMode mode;
                    switch (key->key)
                    {
                    case Key::NUM_1: mode = CursorMode::Normal; break;
                    case Key::NUM_2: mode = CursorMode::Hidden; break;
                    case Key::NUM_3: mode = CursorMode::Confined; break;
                    case Key::NUM_4: mode = CursorMode::Disabled; break;
                    default: continue;
                    }
                    if (!input.SetCursorMode(mode))
                        std::cerr << "Failed to set " << ModeName(mode) << '\n';
                    changed = true;
                }
                if (const auto* button = event.GetIf<MouseButtonEvent>())
                {
                    std::cout << frame << " button " << static_cast<int>(button->button) + 1
                              << (button->action == InputAction::Press ? " press" : " release")
                              << (button->releaseReason == ReleaseReason::FocusLost ? " FocusLost" : "")
                              << " at " << button->position.x << ", " << button->position.y << '\n';
                }
                if (event.GetIf<MouseMoveEvent>())
                    moved = true;
            }
            if (changed)
                PrintStatus(input);
            if (moved && (sampleNext || frame % 15 == 0))
            {
                const auto delta = input.GetMouseDelta();
                std::cout << frame << " position " << input.GetMouseX() << ", " << input.GetMouseY()
                          << " delta " << delta.x << ", " << delta.y << '\n';
                sampleNext = false;
            }
            if (changed)
                sampleNext = true;
            if (input.IsKeyPressed(Key::ESCAPE))
                app.RequestClose();
            glClear(GL_COLOR_BUFFER_BIT);
            app.EndFrame();
        }
        return true;
    }

    void PrintEvent(const InputEvent& _event)
    {
        const auto& mods = _event.GetModifiers();
        std::cout << "  Ctrl=" << mods.IsLeftCtrl() << mods.IsRightCtrl()
                  << " Shift=" << mods.IsLeftShift() << mods.IsRightShift()
                  << " Alt=" << mods.IsLeftAlt() << mods.IsRightAlt()
                  << " Super=" << mods.IsLeftSuper() << mods.IsRightSuper() << " | ";
        if (const auto* key = _event.GetIf<KeyboardEvent>())
        {
            const char* action = key->action == InputAction::Press ? "press" :
                key->action == InputAction::Repeat ? "repeat" : "release";
            std::cout << "key " << static_cast<int>(key->key) << ' ' << action;
        }
        else if (const auto* button = _event.GetIf<MouseButtonEvent>())
            std::cout << "button " << static_cast<int>(button->button) + 1
                      << (button->action == InputAction::Press ? " press" : " release");
        else if (const auto* move = _event.GetIf<MouseMoveEvent>())
            std::cout << "move " << move->position.x << ", " << move->position.y;
        else if (const auto* wheel = _event.GetIf<MouseWheelEvent>())
            std::cout << "wheel " << wheel->scrollDelta.x << ", " << wheel->scrollDelta.y;
        else if (const auto* text = _event.GetIf<TextInputEvent>())
            std::cout << "text U+" << std::hex << static_cast<unsigned int>(text->codePoint) << std::dec;
        else if (const auto* focus = _event.GetIf<FocusEvent>())
            std::cout << "focus " << focus->focused;
        else if (const auto* boundary = _event.GetIf<CursorBoundaryEvent>())
            std::cout << "inside " << boundary->inside;
        std::cout << '\n';
    }

    bool RunFrames(bool _delay)
    {
        Application app;
        if (!app.Initialize(_delay ? "LWGF | Space: delay next frame 500 ms | Esc: exit"
                                  : "LWGF | W + modifiers | F2: detail | Esc: exit"))
            return false;
        std::cout << (_delay ? "Press Space, then tap W during the delay. Expect pressed and released together.\n"
                             : "Hold W with left/right modifiers and click. F2 toggles all events (bits: left/right).\n")
                  << "Repeat must not retrigger pressed. Esc exits.\n";
        const auto& input = app.GetInput();
        bool detail = false;
        bool showNext = false;
        unsigned int frame = 0;
        while (app.IsRunning())
        {
            app.BeginFrame();
            ++frame;
            if (!_delay && input.IsKeyPressed(Key::F2))
            {
                detail = !detail;
                std::cout << "Detailed events: " << detail << '\n';
            }
            const bool pause = _delay && input.IsKeyPressed(Key::SPACE);
            const bool transition = input.IsKeyPressed(Key::W) || input.IsKeyReleased(Key::W)
                || input.IsMouseButtonPressed(MouseButton::Left) || input.IsMouseButtonReleased(MouseButton::Left);
            const auto events = input.GetEvents();
            if (pause || showNext || transition || input.HasEventOverflow() || (detail && !events.empty()))
            {
                std::cout << frame << " events=" << events.size() << " dropped=" << input.GetDroppedEventCount()
                          << " W down/pressed/released=" << input.IsKeyDown(Key::W) << '/'
                          << input.IsKeyPressed(Key::W) << '/' << input.IsKeyReleased(Key::W)
                          << " left=" << input.IsMouseButtonDown(MouseButton::Left) << '/'
                          << input.IsMouseButtonPressed(MouseButton::Left) << '/'
                          << input.IsMouseButtonReleased(MouseButton::Left) << '\n';
                if (detail)
                    for (const auto& event : events)
                        PrintEvent(event);
            }
            showNext = transition || pause || input.HasEventOverflow();
            if (input.IsKeyPressed(Key::ESCAPE))
                app.RequestClose();
            glClear(GL_COLOR_BUFFER_BIT);
            app.EndFrame();
            if (pause && app.IsRunning())
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
        }
        return true;
    }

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
        std::cout << "\n1 Mouse / 2 Unicode / 3 Focus and cursor / 4 Keys and order / 5 Frame delay / 0 Exit > ";
        if (!std::getline(std::cin, choice) || choice == "0")
            return 0;
        bool ok;
        if (choice == "1" || choice == "2")
            ok = Run(choice == "2");
        else if (choice == "3")
            ok = RunCursor();
        else if (choice == "4" || choice == "5")
            ok = RunFrames(choice == "5");
        else
            continue;
        if (!ok)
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
