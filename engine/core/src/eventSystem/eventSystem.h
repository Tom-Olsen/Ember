#pragma once
#include "emberCoreExport.h"
#include "emberMath.h"
#include "commonInput.h"
#include <cstdint>
#include <limits>
#include <unordered_map>
#include <unordered_set>
#include <vector>



// Foward declarations:
namespace emberCommon
{
    struct Event;
}
namespace emberApplication
{
    class Application;
}



namespace emberCore
{
    // Foward declarations:
    class Editor;
    class EventConsumerScope;



    class EMBER_CORE_API EventSystem
    {
    private: // Friends:
        friend class EventConsumerScope;



    public: // Enums:
        enum class Consumer { none, gui, editor, scene, game, count };
        enum class KeyState { none, down, up, held, count };
        enum class MouseState { none, down, up, held, count };
        enum class ControllerButtonState { none, down, up, held, count };

    private: // Structs:
        struct KeyPressState
        {
            KeyState state = KeyState::none;
            Consumer owner = Consumer::none;
        };
        struct MouseButtonPressState
        {
            MouseState state = MouseState::none;
            Consumer owner = Consumer::none;
            bool cancelled = false;
        };

    private: // Members
        static bool s_isInitialized;
        // Input states:
        static std::unordered_map<emberCommon::Input::Key, KeyPressState> s_keyStates;
        static std::unordered_map<emberCommon::Input::MouseButton, MouseButtonPressState> s_mouseButtonStates;
        static std::unordered_map<uint32_t, std::unordered_map<emberCommon::Input::ControllerButton, ControllerButtonState>> s_controllerButtonStates;
        static std::unordered_map<uint32_t, std::unordered_map<emberCommon::Input::ControllerAxis, float>> s_controllerAxisStates;
        static std::unordered_set<uint32_t> s_connectedControllers;
        // Input consumption:
        static std::unordered_map<emberCommon::Input::Key, Consumer> s_consumedKeys;
        static std::unordered_map<emberCommon::Input::MouseButton, Consumer> s_consumedMouseButtons;
        static std::unordered_map<uint32_t, std::unordered_map<emberCommon::Input::ControllerButton, Consumer>> s_consumedControllerButtons;
        static std::unordered_map<uint32_t, std::unordered_map<emberCommon::Input::ControllerAxis, Consumer>> s_consumedControllerAxes;
        static Consumer s_currentConsumer;
        static Consumer s_keyboardLockConsumer;
        static Consumer s_keyboardFocusConsumer;
        static Consumer s_mouseScrollConsumer;
        // Basics:
        static Float2 s_mousePos;
        static float s_mouseScrollX;
        static float s_mouseScrollY;
		static int s_windowWidth;
		static int s_windowHeight;

	public: // Members:
		static constexpr uint32_t invalidControllerId = std::numeric_limits<uint32_t>::max();

    public: // Methods:
        static void Init();
        static void Clear();

        // Event handling:
        static bool ProcessEvents();

        // Event queries:
        static bool AnyKeyDown();
        static bool AnyKeyUp();
        static bool AnyKeyHeld();
        static bool AnyMouseDown();
        static bool AnyMouseUp();
        static bool AnyMouseHeld();
        static bool KeyDown(emberCommon::Input::Key key);
        static bool KeyUp(emberCommon::Input::Key key);
        static bool KeyHeld(emberCommon::Input::Key key);
        static bool KeyDownOrHeld(emberCommon::Input::Key key);
        static bool MouseDown(emberCommon::Input::MouseButton button);
        static bool MouseUp(emberCommon::Input::MouseButton button);
        static bool MouseHeld(emberCommon::Input::MouseButton button);
        static Float2 MousePos();   // Latest position in the SDL window that reported the event.
        static Float2 MousePos01(); // Latest position normalized by the main SDL window size.
        static float MouseScrollX();
        static float MouseScrollY();
        static bool ControllerButtonDown(uint32_t controllerId, emberCommon::Input::ControllerButton button);
        static bool ControllerButtonUp(uint32_t controllerId, emberCommon::Input::ControllerButton button);
        static bool ControllerButtonHeld(uint32_t controllerId, emberCommon::Input::ControllerButton button);
        static bool ControllerButtonDownOrHeld(uint32_t controllerId, emberCommon::Input::ControllerButton button);
        static float ControllerAxis(uint32_t controllerId, emberCommon::Input::ControllerAxis axis);
        static Float2 ControllerLeftStick(uint32_t controllerId, float deadZone = 0.05f);
        static Float2 ControllerRightStick(uint32_t controllerId, float deadZone = 0.05f);

		// Controller id:
        static uint32_t GetMainControllerId();
        static bool ControllerConnected(uint32_t controllerId);
        static std::vector<uint32_t> GetConnectedControllerIds();

        // Raw event queries (physical event representation):
        static bool AnyKeyDownRaw();
        static bool AnyKeyUpRaw();
        static bool AnyKeyHeldRaw();
        static bool AnyMouseDownRaw();
        static bool AnyMouseUpRaw();
        static bool AnyMouseHeldRaw();
        static bool KeyDownRaw(emberCommon::Input::Key key);
        static bool KeyUpRaw(emberCommon::Input::Key key);
        static bool KeyHeldRaw(emberCommon::Input::Key key);
        static bool KeyDownOrHeldRaw(emberCommon::Input::Key key);
        static bool MouseDownRaw(emberCommon::Input::MouseButton button);
        static bool MouseUpRaw(emberCommon::Input::MouseButton button);
        static bool MouseHeldRaw(emberCommon::Input::MouseButton button);
        static float MouseScrollXRaw();
        static float MouseScrollYRaw();
        static bool ControllerButtonDownRaw(uint32_t controllerId, emberCommon::Input::ControllerButton button);
        static bool ControllerButtonUpRaw(uint32_t controllerId, emberCommon::Input::ControllerButton button);
        static bool ControllerButtonHeldRaw(uint32_t controllerId, emberCommon::Input::ControllerButton button);
        static bool ControllerButtonDownOrHeldRaw(uint32_t controllerId, emberCommon::Input::ControllerButton button);
        static float ControllerAxisRaw(uint32_t controllerId, emberCommon::Input::ControllerAxis axis);
        static Float2 ControllerLeftStickRaw(uint32_t controllerId, float deadZone = 0.05f);
        static Float2 ControllerRightStickRaw(uint32_t controllerId, float deadZone = 0.05f);

        // Event consumption:
        // Marks an input as used for the current frame. For ordered input phases (e.g. gui->editor->scene), not arbitrary ECS component conflict resolution.
        static void ConsumeKey(emberCommon::Input::Key key);
        static void ConsumeMouseButton(emberCommon::Input::MouseButton button);
        static void ConsumeMouseScroll();
        static void ConsumeControllerButton(uint32_t controllerId, emberCommon::Input::ControllerButton button);
        static void ConsumeControllerAxis(uint32_t controllerId, emberCommon::Input::ControllerAxis axis);
        static bool KeyConsumed(emberCommon::Input::Key key);
        static bool MouseButtonConsumed(emberCommon::Input::MouseButton button);
        static bool MouseScrollConsumed();
        static bool ControllerButtonConsumed(uint32_t controllerId, emberCommon::Input::ControllerButton button);
        static bool ControllerAxisConsumed(uint32_t controllerId, emberCommon::Input::ControllerAxis axis);
        static Consumer GetKeyConsumer(emberCommon::Input::Key key);
        static Consumer GetMouseButtonConsumer(emberCommon::Input::MouseButton button);
        static Consumer GetMouseScrollConsumer();
        static Consumer GetControllerButtonConsumer(uint32_t controllerId, emberCommon::Input::ControllerButton button);
        static Consumer GetControllerAxisConsumer(uint32_t controllerId, emberCommon::Input::ControllerAxis axis);

        // Event locking:
        // Press locks last through the release frame. Unlocking a held input or losing focus cancels the lock.
        static bool TryLockKey(emberCommon::Input::Key key);
        static bool UnlockKey(emberCommon::Input::Key key);
        static Consumer GetKeyLockConsumer(emberCommon::Input::Key key);
        static bool TryLockMouseButton(emberCommon::Input::MouseButton button);
        // Unlocking an active mouse button hides that press and its release from normal queries.
        static bool UnlockMouseButton(emberCommon::Input::MouseButton button);
        static bool MouseButtonLocked(emberCommon::Input::MouseButton button);
        static bool MouseButtonLockedBy(emberCommon::Input::MouseButton button, Consumer consumer);
        static Consumer GetMouseButtonLockConsumer(emberCommon::Input::MouseButton button);
        // An explicit keyboard lock takes priority over focus capture for keys without an owner.
        static bool TryLockKeyboard();
        static bool UnlockKeyboard();
        static bool KeyboardLocked();
        static bool KeyboardLockedBy(Consumer consumer);
        static Consumer GetKeyboardLockConsumer();

    private: // Methods
        static void SetCurrentConsumer(Consumer consumer);
        static Consumer GetCurrentConsumer();
        static void ClearInputState();
        static void ClearEvents();
        static void ClearConsumedEvents();
        static void UpdateKeyState(emberCommon::Input::Key key, KeyState state);
        static void UpdateMouseButtonState(const emberCommon::Event& event, MouseState state);
        static void UpdateMousePosition(const emberCommon::Event& event);
        static KeyState GetKeyState(emberCommon::Input::Key key);
        static KeyState GetKeyStateRaw(emberCommon::Input::Key key);
        static MouseState GetMouseButtonState(emberCommon::Input::MouseButton button);
        static MouseState GetMouseButtonStateRaw(emberCommon::Input::MouseButton button);
        static Consumer GetKeyboardCaptureConsumer();
        static bool KeyBlocked(emberCommon::Input::Key key, const KeyPressState& input);
        static bool MouseButtonBlocked(emberCommon::Input::MouseButton button, const MouseButtonPressState& input);
        static bool MouseScrollBlocked();
        static bool ControllerButtonBlocked(uint32_t controllerId, emberCommon::Input::ControllerButton button);
        static bool ControllerAxisBlocked(uint32_t controllerId, emberCommon::Input::ControllerAxis axis);
        static Float2 ApplyControllerDeadZone(const Float2& stick, float deadZone);

        // Delete all constructors:
        EventSystem() = delete;
        EventSystem(const EventSystem&) = delete;
        EventSystem& operator=(const EventSystem&) = delete;
        ~EventSystem() = delete;
    };



    class EMBER_CORE_API EventConsumerScope
    {
    private: // Friends:
        friend class Editor;
        friend class emberApplication::Application;

    private: // Members:
        EventSystem::Consumer m_previousConsumer; // allows nested consumer scopes.

    private: // Methods:
        EventConsumerScope(EventSystem::Consumer consumer);
        ~EventConsumerScope();
    };
}