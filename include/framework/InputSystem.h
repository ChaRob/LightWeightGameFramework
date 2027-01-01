#pragma once

#include <framework/CursorMode.h>
#include <framework/InputEvent.h>
#include <optional>
#include <array>
#include <cstddef>
#include <span>
#include <vector>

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
    InputVector2 GetMouseDelta() const { return m_published.delta; }
    InputVector2 GetMouseWheel() const { return m_published.wheel; }
    double GetMouseX() const { return m_published.position.x; }
    double GetMouseY() const { return m_published.position.y; }

    bool IsFocused() const { return m_published.focused; }
    bool IsCursorInside() const { return m_published.inside; }

    // Control state is live, unlike the frame snapshot. An unfocused request is deferred.
    CursorMode GetCursorMode() const { return m_requested; }
    std::optional<CursorMode> GetEffectiveCursorMode() const { return m_effective; }
    bool SetCursorMode(CursorMode _mode);

    ModifierState GetModifiers() const { return m_published.modifiers; }
    // Non-consuming view. Copy individual events to retain them beyond the next
    // BeginFrame or shutdown. Payload pointers have the same lifetime as the view.
    std::span<const InputEvent> GetEvents() const { return m_publishedEvents; }
    bool HasEventOverflow() const { return m_published.overflow != EventOverflowReason::None; }
    std::size_t GetDroppedEventCount() const { return m_published.dropped; }

private:
    InputSystem() = default;

    struct DigitalInputState
    {
        bool down = false;
        bool pressed = false;
        bool released = false;

        void SetDown(bool _down);
    };

    enum class EventOverflowReason { None, CapacityLimit, AllocationFailed };

    struct InputFrameState
    {
        std::array<DigitalInputState, static_cast<std::size_t>(Key::Count)> keys{};
        std::array<DigitalInputState, static_cast<std::size_t>(MouseButton::Button8) + 1> buttons{};
        ModifierState modifiers{};
        bool focused = false;
        bool inside = false;
        EventOverflowReason overflow = EventOverflowReason::None;
        std::size_t dropped = 0;
        InputVector2 position{};
        InputVector2 delta{};
        InputVector2 wheel{};
    };

    using CursorControl = bool (*)(void*, CursorMode, InputVector2&);
    [[nodiscard]] bool Initialize(InputVector2 _position, bool _focused = true, bool _inside = true,
        CursorControl _control = nullptr, void* _context = nullptr);
    bool ApplyMode(CursorMode _mode);
    void OnFocus(bool _focused, std::optional<InputVector2> _position = std::nullopt);
    void OnCursorBoundary(bool _inside);
    void ResetMouseBaseline(InputVector2 _position);
    void Shutdown();
    void OnKey(Key _key, InputAction _action);
    void OnMouseButton(MouseButton _button, bool _down);
    void OnMouseMove(InputVector2 _position);
    void OnMouseWheel(InputVector2 _scroll);
    void OnTextInput(char32_t _codePoint);
    void Record(const InputEvent::Payload& _payload);
    void PublishFrame();

    static constexpr std::size_t kInitialCapacity = 256;
    static constexpr std::size_t kMaxEvents = 4096;
    using EventBuffer = std::vector<InputEvent>;
    // Private reserve seam for deterministic bad_alloc tests. No custom allocator.
    void (*m_reserve)(EventBuffer&, std::size_t) =
        [](EventBuffer& _events, std::size_t _count) { _events.reserve(_count); };
    EventBuffer m_pendingEvents;
    EventBuffer m_publishedEvents;

    CursorControl m_control = nullptr;
    void* m_context = nullptr;
    CursorMode m_requested = CursorMode::Normal;
    std::optional<CursorMode> m_effective;
    bool m_restorePending = false;
    bool m_applyingMode = false;
    bool m_ignorePositionEcho = false;
    bool m_hasMouseBaseline = false;
    InputFrameState m_pending{};
    InputFrameState m_published{};
};
