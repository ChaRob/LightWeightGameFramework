#include <framework/InputSystem.h>

#include <cstdio>
#include <new>

#if defined(_MSC_VER) && defined(_DEBUG)
#include <crtdbg.h>

namespace
{
    // Only installed during the single-threaded, windowless steady-state loop.
    std::size_t allocations = 0;

    int __cdecl CountAllocations(int _type, void*, std::size_t, int _block, long,
        const unsigned char*, int)
    {
        if (_block != _CRT_BLOCK && (_type == _HOOK_ALLOC || _type == _HOOK_REALLOC))
            ++allocations;
        return 1;
    }
}
#endif

#define CHECK(_condition) do { if (!(_condition)) { \
    std::fprintf(stderr, "Line %d: %s\n", __LINE__, #_condition); return 1; } } while (false)

class InputSystemTestAccess
{
public:
    static int Reuse()
    {
        InputSystem input;
        static std::size_t reserves;
        input.m_reserve = [](auto& _buffer, std::size_t _size)
        {
            ++reserves;
            _buffer.reserve(_size);
        };

        CHECK(input.Initialize({}));
        CHECK(reserves == 2);
        std::printf("LWGF input: pointer=%zu event=%zu frame=%zu system=%zu bytes; initial=%zu/%zu\n",
            sizeof(void*), sizeof(InputEvent), sizeof(InputSystem::InputFrameState), sizeof(InputSystem),
            input.m_pendingEvents.capacity(), input.m_publishedEvents.capacity());

        const InputEvent* storage[2]{};
        std::size_t capacities[2]{};
        for (int pass = 0; pass < 2; ++pass)
        {
            const auto before = reserves;
            for (int i = 0; i < 4096; ++i)
                input.OnMouseMove({static_cast<double>(i), static_cast<double>(pass)});
            if (pass == 1)
            {
                CHECK(input.GetEvents().data() == storage[0]);
                const auto* last = input.GetEvents().back().GetIf<MouseMoveEvent>();
                CHECK(last && last->position.x == 4095 && last->position.y == 0);
            }
            storage[pass] = input.m_pendingEvents.data();
            capacities[pass] = input.m_pendingEvents.capacity();
            input.PublishFrame();
            CHECK(input.GetEvents().size() == 4096 && !input.HasEventOverflow());
            CHECK(input.GetEvents().data() == storage[pass]);
            CHECK(capacities[pass] >= 4096);
            std::printf("LWGF input: buffer=%d growths=%zu capacity=%zu\n",
                pass, reserves - before, capacities[pass]);
        }
        CHECK(storage[0] != storage[1]);
        const auto warmReserves = reserves;
        bool stable = true;
#if defined(_MSC_VER) && defined(_DEBUG)
        const auto previousHook = _CrtSetAllocHook(CountAllocations);
#endif
        // Every pair of buffers sees both empty and full frames.
        for (int frame = 0; frame < 256; ++frame)
        {
            const std::size_t count = frame % 4 < 2 ? 0 : 4096;
            for (std::size_t i = 0; i < count; ++i)
                input.OnTextInput(U'x');
            input.PublishFrame();
            stable = stable && input.GetEvents().size() == count && !input.HasEventOverflow()
                && input.m_publishedEvents.capacity() == capacities[frame % 2]
                && input.m_pendingEvents.capacity() == capacities[1 - frame % 2]
                && (count == 0 || input.GetEvents().data() == storage[frame % 2]);
        }
#if defined(_MSC_VER) && defined(_DEBUG)
        _CrtSetAllocHook(previousHook);
        std::printf("LWGF input: steady-state CRT allocation attempts=%zu\n", allocations);
        CHECK(allocations == 0);
#endif
        CHECK(stable && warmReserves == reserves);
        std::printf("LWGF input: idle=128 full=128 additional reserves=%zu\n", reserves - warmReserves);
        input.Shutdown();
        CHECK(!input.m_pendingEvents.capacity() && !input.m_publishedEvents.capacity());
        return 0;
    }

    static int Recovery()
    {
        InputSystem input;
        const auto reserve = input.m_reserve;
        static std::size_t attempts;
        static std::size_t failAt;
        input.m_reserve = [](auto& _buffer, std::size_t _size)
        {
            if (++attempts == failAt)
                throw std::bad_alloc{};
            _buffer.reserve(_size);
        };

        for (failAt = 1; failAt <= 2; ++failAt)
        {
            attempts = 0;
            CHECK(!input.Initialize({5, 6}));
            CHECK(attempts == failAt && !input.GetEffectiveCursorMode());
            CHECK(!input.m_pendingEvents.capacity() && !input.m_publishedEvents.capacity());
        }

        input.m_reserve = reserve;
        CHECK(input.Initialize({}));
        input.OnTextInput(U'Z');
        input.PublishFrame();
        const auto* published = input.GetEvents().data();

        // Force failure with a held modifier and button. All subsequent transitions
        // must still update state, including the framework-generated releases.
        const auto capacity = input.m_pendingEvents.capacity();
        CHECK(capacity < 4096);
        input.OnKey(Key::LEFT_SHIFT, InputAction::Press);
        input.OnMouseButton(MouseButton::Button8, true);
        for (std::size_t i = 2; i < capacity; ++i)
            input.OnMouseMove({static_cast<double>(i), 1});
        attempts = 0;
        input.m_reserve = [](auto&, std::size_t) { ++attempts; throw std::bad_alloc{}; };
        input.OnMouseWheel({0.5, -1});
        input.OnTextInput(0xD800);
        input.OnMouseMove({-5, 8});
        input.OnFocus(false);
        input.OnFocus(false);
        input.OnCursorBoundary(false);
        input.OnMouseWheel({10, 10});
        CHECK(attempts == 1 && !input.HasEventOverflow() && input.IsFocused());
        CHECK(input.GetEvents().data() == published && input.GetEvents().size() == 1);
        const auto* saved = input.GetEvents().front().GetIf<TextInputEvent>();
        CHECK(saved && saved->codePoint == U'Z');

        input.PublishFrame();
        CHECK(input.m_published.overflow == InputSystem::EventOverflowReason::AllocationFailed);
        CHECK(input.GetDroppedEventCount() == 6 && input.GetEvents().size() == capacity);
        CHECK(!input.IsFocused() && !input.IsCursorInside() && !input.GetModifiers().IsShift());
        CHECK(input.IsKeyPressed(Key::LEFT_SHIFT) && input.IsKeyReleased(Key::LEFT_SHIFT));
        CHECK(input.IsMouseButtonReleased(MouseButton::Button8) && !input.IsMouseButtonDown(MouseButton::Button8));
        CHECK(input.GetMouseWheel().x == 0.5 && input.GetMouseDelta().x == -5);
        CHECK(input.GetEvents()[0].GetIf<KeyboardEvent>() && input.GetEvents()[1].GetIf<MouseButtonEvent>());
        for (std::size_t i = 2; i < capacity; ++i)
        {
            const auto* move = input.GetEvents()[i].GetIf<MouseMoveEvent>();
            CHECK(move && move->position.x == static_cast<double>(i) && input.GetEvents()[i].GetModifiers().IsShift());
        }
        std::printf("LWGF input: allocation failure kept=%zu dropped=%zu attempts=%zu\n",
            input.GetEvents().size(), input.GetDroppedEventCount(), attempts);

        input.m_reserve = reserve;
        input.OnFocus(true);
        input.OnCursorBoundary(true);
        input.PublishFrame();
        CHECK(!input.HasEventOverflow() && input.GetEvents().size() == 2);
        CHECK(input.GetMouseWheel().x == 0 && input.GetMouseDelta().x == 0);
        for (int i = 0; i < 4097; ++i)
            input.OnTextInput(U'y');
        input.PublishFrame();
        CHECK(input.m_published.overflow == InputSystem::EventOverflowReason::CapacityLimit);
        CHECK(input.GetEvents().size() == 4096 && input.GetDroppedEventCount() == 1);
        std::printf("LWGF input: capacity limit received=4097 kept=%zu dropped=%zu\n",
            input.GetEvents().size(), input.GetDroppedEventCount());
        input.PublishFrame();
        CHECK(input.GetEvents().empty() && !input.HasEventOverflow() && !input.GetDroppedEventCount());
        return 0;
    }

    static int Lifecycle()
    {
        InputSystem input;
#if defined(_MSC_VER) && defined(_DEBUG)
        _CrtMemState before{}, after{};
        _CrtMemCheckpoint(&before);
#endif
        for (int cycle = 0; cycle < 32; ++cycle)
        {
            CHECK(input.Initialize({}));
            for (int i = 0; i < 1024; ++i)
                input.OnTextInput(U'a');
            input.PublishFrame();
            input.OnKey(Key::A, InputAction::Press);
            input.Shutdown();
            CHECK(input.GetEvents().empty() && !input.IsFocused() && !input.GetEffectiveCursorMode());
            CHECK(!input.m_pendingEvents.capacity() && !input.m_publishedEvents.capacity());
        }
#if defined(_MSC_VER) && defined(_DEBUG)
        _CrtMemCheckpoint(&after);
        CHECK(before.lCounts[_NORMAL_BLOCK] == after.lCounts[_NORMAL_BLOCK]);
        CHECK(before.lSizes[_NORMAL_BLOCK] == after.lSizes[_NORMAL_BLOCK]);
        std::puts("LWGF input: 32 lifecycle cycles, net CRT normal blocks/bytes=0/0");
#endif
        return 0;
    }
};

int main()
{
    CHECK(InputSystemTestAccess::Reuse() == 0);
    CHECK(InputSystemTestAccess::Recovery() == 0);
    CHECK(InputSystemTestAccess::Lifecycle() == 0);
}
