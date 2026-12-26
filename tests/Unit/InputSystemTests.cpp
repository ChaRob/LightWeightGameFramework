#include <framework/InputSystem.h>

#include <iostream>
#include <iterator>
#include <limits>
#include <new>

#define CHECK(_condition) do { if (!(_condition)) { std::cerr << "Line " << __LINE__ << ": " #_condition << '\n'; return 1; } } while (false)

class InputSystemTestAccess
{
public:
    static int Events()
    {
        InputSystem input;
        CHECK(input.Initialize({10.5, 20}));
        CHECK(input.GetEvents().empty());
        input.OnKey(Key::W, InputAction::Repeat);
        input.OnKey(Key::W, InputAction::Release);
        input.OnKey(Key::LEFT_CONTROL, InputAction::Press);
        input.OnMouseMove({-1.5, 25});
        input.OnMouseButton(MouseButton::Left, true);
        input.OnKey(Key::RIGHT_CONTROL, InputAction::Press);
        input.OnKey(Key::LEFT_CONTROL, InputAction::Release);
        input.OnMouseMove({2, 8});
        input.OnMouseButton(MouseButton::Left, false);
        CHECK(input.GetEvents().empty() && !input.GetModifiers().IsCtrl());
        input.PublishFrame();

        const auto events = input.GetEvents();
        CHECK(events.size() == 7 && input.GetEvents().data() == events.data());
        const auto* press = events[0].GetIf<KeyboardEvent>();
        CHECK(press && press->key == Key::LEFT_CONTROL && press->action == InputAction::Press);
        CHECK(press->releaseReason == ReleaseReason::None && !events[0].GetIf<MouseMoveEvent>());
        CHECK(events[0].GetModifiers().IsLeftCtrl() && !events[0].GetModifiers().IsRightCtrl());
        const auto* move = events[1].GetIf<MouseMoveEvent>();
        CHECK(move && move->delta.x == -12 && move->delta.y == 5);
        const auto* click = events[2].GetIf<MouseButtonEvent>();
        CHECK(click && click->button == MouseButton::Left && click->action == InputAction::Press);
        CHECK(click->position.x == -1.5 && click->position.y == 25 && events[2].GetModifiers().IsCtrl());
        CHECK(events[3].GetModifiers().IsLeftCtrl() && events[3].GetModifiers().IsRightCtrl());
        const auto* release = events[4].GetIf<KeyboardEvent>();
        CHECK(release && release->releaseReason == ReleaseReason::Normal);
        CHECK(!events[4].GetModifiers().IsLeftCtrl() && events[4].GetModifiers().IsCtrl());
        const auto* up = events[6].GetIf<MouseButtonEvent>();
        CHECK(up && up->releaseReason == ReleaseReason::Normal && up->position.y == 8);

        const InputEvent saved = events[0];
        input.OnKey(Key::RIGHT_CONTROL, InputAction::Repeat);
        input.OnKey(Key::RIGHT_CONTROL, InputAction::Release);
        CHECK(input.GetModifiers().IsRightCtrl() && input.GetEvents().size() == 7);
        input.PublishFrame();
        CHECK(input.GetEvents().size() == 2 && !input.GetModifiers().IsCtrl());
        const auto* repeat = input.GetEvents()[0].GetIf<KeyboardEvent>();
        CHECK(repeat && repeat->action == InputAction::Repeat && repeat->releaseReason == ReleaseReason::None);
        CHECK(!input.IsKeyPressed(Key::RIGHT_CONTROL) && input.GetEvents()[0].GetModifiers().IsCtrl());
        CHECK(!input.GetEvents()[1].GetModifiers().IsCtrl());
        CHECK(saved.GetModifiers().IsLeftCtrl());

        for (Key key : {Key::LEFT_ALT, Key::RIGHT_ALT, Key::LEFT_SHIFT, Key::RIGHT_SHIFT,
                        Key::LEFT_SUPER, Key::RIGHT_SUPER})
            input.OnKey(key, InputAction::Press);
        input.PublishFrame();
        const auto mods = input.GetModifiers();
        CHECK(mods.IsLeftShift() && mods.IsRightShift() && mods.IsShift());
        CHECK(mods.IsLeftAlt() && mods.IsRightAlt() && mods.IsAlt());
        CHECK(mods.IsLeftSuper() && mods.IsRightSuper() && mods.IsSuper());

        input.OnMouseWheel({0.5, -2});
        input.OnTextInput(U'\uAC00');
        input.Record(FocusEvent{false});
        input.Record(CursorBoundaryEvent{true});
        input.PublishFrame();
        const auto other = input.GetEvents();
        CHECK(other.size() == 4);
        CHECK(other[0].GetIf<MouseWheelEvent>() && !other[0].GetIf<TextInputEvent>());
        CHECK(other[1].GetIf<TextInputEvent>() && !other[1].GetIf<FocusEvent>());
        CHECK(other[2].GetIf<FocusEvent>() && !other[2].GetIf<CursorBoundaryEvent>());
        CHECK(other[3].GetIf<CursorBoundaryEvent>() && !other[3].GetIf<KeyboardEvent>());
        CHECK(other[1].GetModifiers().IsAlt() && other[1].GetIf<TextInputEvent>()->codePoint == U'\uAC00');
        input.PublishFrame();
        CHECK(input.GetEvents().empty() && input.GetModifiers().IsShift());
        return 0;
    }

    static int ExtendedMouse()
    {
        InputSystem input;
        const double nan = std::numeric_limits<double>::quiet_NaN();
        const double inf = std::numeric_limits<double>::infinity();
        CHECK(input.Initialize({nan, 0}));
        input.OnMouseMove({17, -9});
        input.PublishFrame();
        CHECK(input.GetMouseDelta().x == 0 && input.GetMouseDelta().y == 0);
        CHECK(input.Initialize({1, 4}));
        input.OnMouseMove({-1, 6.5});
        input.OnMouseWheel({0.25, -1.5});
        input.OnMouseWheel({nan, 1});
        input.OnMouseWheel({1, inf});
        input.OnMouseMove({2, 2});
        input.OnMouseWheel({-1, 0.25});
        CHECK(input.GetMouseDelta().x == 0 && input.GetMouseWheel().y == 0);
        input.PublishFrame();
        CHECK(input.GetMouseDelta().x == 1 && input.GetMouseDelta().y == -2);
        CHECK(input.GetMouseWheel().x == -0.75 && input.GetMouseWheel().y == -1.25);
        const auto events = input.GetEvents();
        CHECK(events.size() == 4);
        const auto* wheel = events[1].GetIf<MouseWheelEvent>();
        CHECK(wheel && wheel->position.x == -1 && wheel->position.y == 6.5);
        CHECK(wheel->scrollDelta.x == 0.25 && wheel->scrollDelta.y == -1.5);
        const auto* move = events[2].GetIf<MouseMoveEvent>();
        CHECK(move && move->delta.x == 3 && move->delta.y == -4.5);
        input.PublishFrame();
        CHECK(input.GetMouseDelta().x == 0 && input.GetMouseDelta().y == 0);
        CHECK(input.GetMouseWheel().x == 0 && input.GetMouseWheel().y == 0);
        CHECK(input.GetMouseX() == 2 && input.GetMouseY() == 2);

        for (int i = 0; i < 8; ++i)
            input.OnMouseButton(static_cast<MouseButton>(i), true);
        input.OnMouseButton(static_cast<MouseButton>(8), true);
        input.PublishFrame();
        CHECK(input.GetEvents().size() == 8);
        for (int i = 0; i < 8; ++i)
        {
            const auto button = static_cast<MouseButton>(i);
            const auto* press = input.GetEvents()[i].GetIf<MouseButtonEvent>();
            CHECK(press && press->button == button && press->position.x == 2);
            CHECK(input.IsMouseButtonDown(button) && input.IsMouseButtonPressed(button));
            input.OnMouseButton(button, false);
        }
        input.PublishFrame();
        CHECK(input.GetEvents().size() == 8);
        for (int i = 0; i < 8; ++i)
        {
            const auto button = static_cast<MouseButton>(i);
            CHECK(input.IsMouseButtonReleased(button) && !input.IsMouseButtonDown(button));
        }
        return 0;
    }

    static int Unicode()
    {
        InputSystem input;
        CHECK(input.Initialize({}));
        input.OnKey(Key::A, InputAction::Press);
        input.OnKey(Key::A, InputAction::Repeat);
        constexpr char32_t scalars[] = {U'a', U'a', U'\uD55C', U'\U0001F603', 0, 0xD7FF, 0xE000, 0x10FFFF};
        for (auto scalar : scalars)
            input.OnTextInput(scalar);
        input.OnTextInput(0xD800);
        input.OnTextInput(0xDFFF);
        input.OnTextInput(0x110000);
        input.OnMouseWheel({0, 1});
        input.PublishFrame();
        const auto events = input.GetEvents();
        CHECK(events.size() == std::size(scalars) + 3);
        CHECK(events[0].GetIf<KeyboardEvent>() && events[1].GetIf<KeyboardEvent>());
        for (std::size_t i = 0; i < std::size(scalars); ++i)
        {
            const auto* text = events[i + 2].GetIf<TextInputEvent>();
            CHECK(text && text->codePoint == scalars[i]);
        }
        CHECK(events.back().GetIf<MouseWheelEvent>() && !input.HasEventOverflow());
        return 0;
    }

    static int Focus()
    {
        InputSystem input;
        CHECK(input.Initialize({1, 1}, true, true));
        CHECK(input.IsFocused() && input.IsCursorInside());
        input.OnMouseButton(MouseButton::Button8, true);
        input.OnKey(Key::LEFT_SHIFT, InputAction::Press);
        input.OnKey(Key::A, InputAction::Press);
        input.OnMouseButton(MouseButton::Left, true);
        input.PublishFrame();
        input.OnMouseMove({6, -2});
        input.OnFocus(false);
        input.OnFocus(false);
        input.OnKey(Key::A, InputAction::Release);
        input.OnKey(Key::B, InputAction::Press);
        input.OnMouseButton(MouseButton::Right, true);
        input.OnMouseButton(MouseButton::Left, false);
        input.OnMouseMove({100, 100});
        input.OnMouseWheel({1, 2});
        input.OnTextInput(U'x');
        input.OnCursorBoundary(false);
        input.OnCursorBoundary(false);
        CHECK(input.IsFocused() && input.IsKeyDown(Key::A) && input.GetEvents().size() == 4);
        input.PublishFrame();
        const auto events = input.GetEvents();
        CHECK(!input.IsFocused() && !input.IsCursorInside() && events.size() == 7);
        CHECK(events[1].GetIf<FocusEvent>() && !events[1].GetIf<FocusEvent>()->focused);
        CHECK(events[1].GetModifiers().IsShift() && events[2].GetModifiers().IsShift());
        CHECK(!events[3].GetModifiers().IsShift() && !input.GetModifiers().IsShift());
        const auto* a = events[2].GetIf<KeyboardEvent>();
        CHECK(a && a->key == Key::A && a->action == InputAction::Release);
        CHECK(a->releaseReason == ReleaseReason::FocusLost && input.IsKeyReleased(Key::A));
        const auto* shift = events[3].GetIf<KeyboardEvent>();
        CHECK(shift && shift->key == Key::LEFT_SHIFT && input.IsKeyReleased(shift->key));
        const auto* left = events[4].GetIf<MouseButtonEvent>();
        CHECK(left && left->button == MouseButton::Left && left->position.y == -2);
        CHECK(left->releaseReason == ReleaseReason::FocusLost && input.IsMouseButtonReleased(left->button));
        const auto* last = events[5].GetIf<MouseButtonEvent>();
        CHECK(last && last->button == MouseButton::Button8 && !input.IsMouseButtonDown(last->button));
        CHECK(events[6].GetIf<CursorBoundaryEvent>() && !input.IsKeyDown(Key::B));
        CHECK(input.GetMouseDelta().x == 5 && input.GetMouseWheel().x == 0);

        input.OnCursorBoundary(true);
        input.OnFocus(true);
        input.OnFocus(true);
        input.OnKey(Key::A, InputAction::Repeat);
        input.OnKey(Key::A, InputAction::Release);
        input.OnMouseMove({100, 200});
        input.PublishFrame();
        CHECK(input.IsFocused() && input.IsCursorInside() && input.GetEvents().size() == 3);
        CHECK(!input.IsKeyDown(Key::A) && !input.IsKeyPressed(Key::A));
        CHECK(input.GetMouseDelta().x == 0 && input.GetMouseDelta().y == 0);

        input.OnMouseButton(MouseButton::Left, true);
        input.OnCursorBoundary(false);
        input.OnMouseMove({-3, 10});
        input.PublishFrame();
        CHECK(input.IsFocused() && !input.IsCursorInside() && input.IsMouseButtonDown(MouseButton::Left));
        CHECK(input.GetMouseX() == -3 && input.GetMouseDelta().x == -103);
        input.OnMouseButton(MouseButton::Left, false);
        input.OnCursorBoundary(true);
        input.OnMouseMove({80, 50});
        input.PublishFrame();
        CHECK(input.GetMouseDelta().x == 0 && input.IsMouseButtonReleased(MouseButton::Left));
        const auto* up = input.GetEvents().front().GetIf<MouseButtonEvent>();
        CHECK(up && up->releaseReason == ReleaseReason::Normal && up->position.x == -3);

        input.OnKey(Key::LEFT_ALT, InputAction::Press);
        input.OnMouseButton(MouseButton::Right, true);
        for (int i = 0; i < 4094; ++i)
            input.OnTextInput(U'a');
        input.OnFocus(false);
        input.PublishFrame();
        CHECK(input.GetDroppedEventCount() == 3 && !input.IsFocused());
        CHECK(input.IsKeyPressed(Key::LEFT_ALT) && input.IsKeyReleased(Key::LEFT_ALT));
        CHECK(!input.GetModifiers().IsAlt() && input.IsMouseButtonReleased(MouseButton::Right));
        return 0;
    }

    static int Cursor()
    {
        struct Platform
        {
            InputSystem* input;
            int calls = 0;
            int failures = 0;
            CursorMode mode = CursorMode::Normal;
        };
        InputSystem input;
        Platform platform{&input};
        const auto apply = [](void* _context, CursorMode _mode, InputVector2& _position)
        {
            auto& p = *static_cast<Platform*>(_context);
            ++p.calls;
            p.input->OnMouseMove({777, 888}); // synchronous mode change callback
            if (p.failures > 0)
            {
                --p.failures;
                return false;
            }
            p.mode = _mode;
            _position = {100, 200};
            return true;
        };
        CHECK(!input.SetCursorMode(CursorMode::Disabled) && !input.GetEffectiveCursorMode());
        CHECK(input.Initialize({5, 5}, false, false, apply, &platform));
        CHECK(!input.IsFocused() && !input.IsCursorInside());
        CHECK(input.SetCursorMode(CursorMode::Hidden));
        CHECK(input.SetCursorMode(CursorMode::Disabled));
        CHECK(!input.SetCursorMode(static_cast<CursorMode>(99)));
        CHECK(input.GetCursorMode() == CursorMode::Disabled && platform.calls == 0);
        CHECK(input.GetEffectiveCursorMode() == CursorMode::Normal);
        input.OnFocus(true);
        input.PublishFrame();
        CHECK(platform.calls == 1 && input.GetEffectiveCursorMode() == CursorMode::Disabled);
        CHECK(input.GetEvents().size() == 1 && input.GetMouseDelta().x == 0);
        input.OnMouseMove({100, 200}); // delayed echo
        input.OnMouseMove({102, 203});
        CHECK(input.SetCursorMode(CursorMode::Disabled) && platform.calls == 1);
        input.OnMouseMove({105, 204});
        CHECK(input.SetCursorMode(CursorMode::Confined));
        CHECK(input.GetMouseX() == 100 && input.GetEvents().size() == 1);
        input.PublishFrame();
        CHECK(input.GetMouseDelta().x == 5 && input.GetMouseDelta().y == 4);
        CHECK(input.GetEvents().size() == 2 && input.GetEffectiveCursorMode() == CursorMode::Confined);

        platform.failures = 1;
        CHECK(!input.SetCursorMode(CursorMode::Hidden));
        CHECK(input.GetCursorMode() == CursorMode::Confined && platform.mode == CursorMode::Confined);
        CHECK(input.GetEffectiveCursorMode() == CursorMode::Confined && platform.calls == 4);
        platform.failures = 2;
        CHECK(!input.SetCursorMode(CursorMode::Hidden) && !input.GetEffectiveCursorMode());
        CHECK(input.SetCursorMode(CursorMode::Confined) && platform.calls == 7);
        input.OnFocus(false);
        CHECK(input.IsFocused() && input.GetEffectiveCursorMode() == CursorMode::Normal);
        CHECK(input.GetCursorMode() == CursorMode::Confined);
        CHECK(input.SetCursorMode(CursorMode::Hidden) && platform.calls == 8);
        input.OnFocus(true);
        platform.failures = 1;
        input.PublishFrame();
        CHECK(input.GetCursorMode() == CursorMode::Hidden);
        CHECK(input.GetEffectiveCursorMode() == CursorMode::Normal && platform.calls == 10);
        CHECK(input.SetCursorMode(CursorMode::Hidden) && platform.calls == 11);
        input.Shutdown();
        CHECK(platform.mode == CursorMode::Normal && !input.GetEffectiveCursorMode());
        CHECK(!input.SetCursorMode(CursorMode::Normal));
        return 0;
    }

    static int Buffers()
    {
        InputSystem input;
        CHECK(input.Initialize({}));
        CHECK(input.m_pendingEvents.capacity() >= 256 && input.m_publishedEvents.capacity() >= 256);
        std::cout << "InputEvent bytes = " << sizeof(InputEvent) << ", initial capacities = "
                  << input.m_pendingEvents.capacity() << ", " << input.m_publishedEvents.capacity() << '\n';
        const auto otherCapacity = input.m_publishedEvents.capacity();
        int growths = 0;
        for (int i = 0; i < 4096; ++i)
        {
            const auto old = input.m_pendingEvents.capacity();
            input.OnMouseMove({static_cast<double>(i), 0});
            if (old != input.m_pendingEvents.capacity())
            {
                CHECK(old == static_cast<std::size_t>(i));
                CHECK(input.m_pendingEvents.capacity() >= (old < 2048 ? old * 2 : 4096));
                ++growths;
            }
        }
        CHECK(input.m_pendingEvents.size() == 4096 && !input.m_pending.dropped);
        CHECK(input.m_pending.overflow == InputSystem::EventOverflowReason::None);
        auto* storage = input.m_pendingEvents.data();
        const auto grown = input.m_pendingEvents.capacity();
        input.OnKey(Key::LEFT_SHIFT, InputAction::Press);
        input.OnMouseButton(MouseButton::Left, true);
        input.OnMouseMove({-10, 50});
        input.OnMouseWheel({1, -0.25});
        input.OnTextInput(0xD800);
        input.OnTextInput(U'X');
        input.OnKey(Key::Count, InputAction::Press);
        input.OnKey(Key::A, InputAction::Repeat);
        CHECK(!input.HasEventOverflow());
        input.PublishFrame();
        CHECK(input.HasEventOverflow() && input.GetDroppedEventCount() == 5);
        CHECK(input.m_published.overflow == InputSystem::EventOverflowReason::CapacityLimit);
        CHECK(input.GetEvents().size() == 4096 && input.GetEvents().data() == storage);
        CHECK(input.GetModifiers().IsShift() && input.IsMouseButtonPressed(MouseButton::Left));
        CHECK(input.GetMouseX() == -10 && input.GetMouseDelta().x == -10);
        CHECK(input.GetMouseWheel().y == -0.25);
        CHECK(input.m_pendingEvents.capacity() == otherCapacity);
        for (std::size_t i = 0; i < input.GetEvents().size(); ++i)
        {
            const auto* move = input.GetEvents()[i].GetIf<MouseMoveEvent>();
            CHECK(move && move->position.x == static_cast<double>(i));
        }
        input.OnKey(Key::LEFT_SHIFT, InputAction::Release);
        CHECK(input.GetEvents().data() == storage && input.HasEventOverflow());
        input.PublishFrame();
        CHECK(!input.HasEventOverflow() && input.GetDroppedEventCount() == 0);
        CHECK(input.GetEvents().size() == 1 && !input.GetModifiers().IsShift());
        CHECK(input.m_pendingEvents.empty() && input.m_pendingEvents.capacity() == grown);
        input.OnMouseMove({1, 1});
        input.PublishFrame();
        CHECK(input.GetEvents().data() == storage);
        std::cout << "Growths = " << growths << ", final capacity = " << grown << '\n';
        input.Shutdown();
        CHECK(input.m_pendingEvents.capacity() == 0 && input.m_publishedEvents.capacity() == 0);
        return 0;
    }

    static int AllocationFailure()
    {
        InputSystem input;
        const auto reserve = input.m_reserve;
        static int attempts;
        input.m_reserve = [](auto& _events, std::size_t _count)
        {
            if (++attempts == 2)
                throw std::bad_alloc{};
            _events.reserve(_count);
        };
        CHECK(!input.Initialize({1, 1}));
        CHECK(input.GetEvents().empty() && input.GetMouseX() == 0);
        CHECK(!input.m_pendingEvents.capacity() && !input.m_publishedEvents.capacity());

        input.m_reserve = reserve;
        CHECK(input.Initialize({}));
        const auto capacity = input.m_pendingEvents.capacity();
        for (std::size_t i = 0; i < capacity; ++i)
            input.OnMouseMove({static_cast<double>(i), 0});
        attempts = 0;
        input.m_reserve = [](auto&, std::size_t) { ++attempts; throw std::bad_alloc{}; };
        input.OnKey(Key::A, InputAction::Press);
        input.OnKey(Key::A, InputAction::Release);
        input.OnKey(Key::A, InputAction::Release);
        input.OnMouseMove({4, 7});
        CHECK(attempts == 1);
        input.PublishFrame();
        CHECK(input.m_published.overflow == InputSystem::EventOverflowReason::AllocationFailed);
        CHECK(input.HasEventOverflow() && input.GetDroppedEventCount() == 3);
        CHECK(input.GetEvents().size() == capacity && input.GetMouseY() == 7);
        CHECK(input.IsKeyPressed(Key::A) && input.IsKeyReleased(Key::A) && !input.IsKeyDown(Key::A));
        input.m_reserve = reserve;
        input.OnKey(Key::A, InputAction::Press);
        input.PublishFrame();
        CHECK(input.GetEvents().size() == 1 && !input.HasEventOverflow());
        for (std::size_t i = 0; i <= capacity; ++i)
            input.OnKey(Key::A, InputAction::Repeat);
        input.PublishFrame();
        CHECK(input.GetEvents().size() == capacity + 1 && !input.HasEventOverflow());
        return 0;
    }

    static int Run()
    {
        InputSystem input;
        const auto key = Key::W;
        const auto button = MouseButton::Middle;
        CHECK(!input.IsKeyDown(key) && !input.IsMouseButtonDown(button));
        CHECK(input.GetMouseX() == 0 && input.GetMouseY() == 0);
        CHECK(input.Initialize({12.5, 30}));
        CHECK(input.GetMousePosition().x == 12.5 && input.GetMouseY() == 30);

        input.OnKey(key, InputAction::Release);
        input.OnMouseButton(button, false);
        input.PublishFrame();
        CHECK(!input.IsKeyReleased(key) && !input.IsMouseButtonReleased(button));

        input.OnKey(key, InputAction::Press);
        input.OnMouseButton(button, true);
        input.OnMouseMove({-3, 7});
        CHECK(!input.IsKeyPressed(key) && !input.IsMouseButtonDown(button));
        CHECK(input.GetMouseX() == 12.5);
        input.PublishFrame();
        CHECK(input.IsKeyDown(key) && input.IsKeyPressed(key) && !input.IsKeyReleased(key));
        CHECK(input.IsMouseButtonDown(button) && input.IsMouseButtonPressed(button));
        CHECK(!input.IsMouseButtonReleased(button));

        input.OnKey(key, InputAction::Press);
        input.OnMouseButton(button, true);
        input.OnMouseMove({std::numeric_limits<double>::infinity(), 20});
        input.OnMouseMove({0, std::numeric_limits<double>::quiet_NaN()});
        input.PublishFrame();
        CHECK(input.GetMouseX() == -3 && input.GetMouseY() == 7);
        CHECK(input.IsKeyDown(key) && !input.IsKeyPressed(key));
        CHECK(input.IsMouseButtonDown(button) && !input.IsMouseButtonPressed(button));

        input.OnKey(key, InputAction::Release);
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
                input.OnKey(key, down ? InputAction::Press : InputAction::Release);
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
            input.OnKey(invalid, InputAction::Press);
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
    CHECK(InputSystemTestAccess::Run() == 0);
    CHECK(InputSystemTestAccess::Events() == 0);
    CHECK(InputSystemTestAccess::ExtendedMouse() == 0);
    CHECK(InputSystemTestAccess::Unicode() == 0);
    CHECK(InputSystemTestAccess::Focus() == 0);
    CHECK(InputSystemTestAccess::Cursor() == 0);
    CHECK(InputSystemTestAccess::Buffers() == 0);
    CHECK(InputSystemTestAccess::AllocationFailure() == 0);
}
