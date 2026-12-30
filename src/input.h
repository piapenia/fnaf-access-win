#pragma once

#include "prefs.h"

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace fa {

enum class InputMode {
    Menu,
    Night,
    PauseMenu,
};

enum class Action {
    // Menu / shared navigation
    Up,
    Down,
    Left,
    Right,
    Confirm,
    Back,
    Repeat,
    Silence,
    Help,
    Pause,

    // Night gameplay actions
    LookLeft,
    LookCenter,
    LookRight,
    ContextDoor,
    DoorLeft,
    DoorRight,
    LightContextDown,
    LightContextUp,
    LightContextToggle,
    LightLeftDown,
    LightLeftUp,
    LightLeftToggle,
    LightRightDown,
    LightRightUp,
    LightRightToggle,
    ToggleMonitor,
    CloseMonitor,
    CamPrev,
    CamNext,
    CamRepeat,
    CamDirect1,
    CamDirect2,
    CamDirect3,
    CamDirect4,
    CamDirect5,
    CamDirect6,
    CamDirect7,
    CamDirect8,
    CamDirect9,
    CamDirect10,
    CamDirect11,
    QueryTime,
    QueryPower,
    QueryStatus,
    DescribeScene,
    MuteCall,
    HonkNose,
    CallTranscript,
    TacticalHint,
};

// Unified Keyboard (WM_KEY + optional WH_KEYBOARD_LL for Steam FNAF) + XInput Gamepad handler.
class InputManager {
public:
    InputManager();
    ~InputManager();

    bool init();
    void shutdown();

    void setMode(InputMode mode);
    InputMode mode() const { return mode_; }

    void setKeyBindings(const KeyBindings& keys);
    const KeyBindings& keyBindings() const { return keys_; }
    void setKeyCaptureMode(bool enabled);
    bool isKeyCaptureMode() const { return keyCaptureMode_; }
    bool consumeCapturedKey(uint32_t& outVk);

    // Target PID for low-level keyboard hook (0 = no global hook, e.g. Practice Simulator).
    void setLogPath(const std::string& path);
    void setHookTargetPid(uint32_t pid);
    void installKeyboardHook();
    void uninstallKeyboardHook();
    bool isKeyboardHookActive() const { return hookInstalled_.load(); }

    void handleKeyDown(uint32_t vk, bool repeat);
    void handleKeyUp(uint32_t vk);
    void poll(int64_t nowMs, std::vector<Action>& outActions);
    // Signalled by the hook thread when a key is queued, so the main loop can wake immediately.
    void* wakeEvent() const { return wakeEvent_; }

    bool isGamepadConnected() const { return connectedController_ >= 0; }
    int connectedControllerIndex() const { return connectedController_; }

    void vibrate(int64_t nowMs, int durationMs, float leftMotor, float rightMotor);
    void setVibrationEnabled(bool enabled) { vibrationEnabled_ = enabled; }
    bool isVibrationEnabled() const { return vibrationEnabled_; }

    // Internal callback invoked by WH_KEYBOARD_LL proc.
    bool processHookKey(uint32_t vk, bool isDown, bool isExtended, bool isAltDown);
    // Core hook key logic once target foreground eligibility is confirmed (exposed for deterministic --self-test).
    bool processHookKeyAssumingTargetForeground(uint32_t vk, bool isDown, bool isExtended, bool isAltDown);
    // Process a drained hook event with auto-repeat filtering (public for deterministic --self-test).
    void processDrainedHookEvent(uint32_t vk, bool isDown);
    uint32_t fallbackRestartCount() const { return fallbackRestartCount_; }

private:
    void logLine(const std::string& msg) const;
    void queueHookEvent(uint32_t vk, bool isDown);
    void rebuildHandledVkTables();
    void hookThreadMain();
    void syncAsyncKeySnapshot();
    void pollAsyncKeyFallback(int64_t nowMs);
    void mapMenuKeyDown(uint32_t vk, bool repeat);
    void mapNightKeyDown(uint32_t vk, bool repeat);
    void mapNightKeyUp(uint32_t vk);
    void pollMenuGamepad(int64_t nowMs, uint16_t cur, uint16_t pressed, int16_t lx, int16_t ly, std::vector<Action>& out);
    void pollNightGamepad(int64_t nowMs, uint16_t cur, uint16_t pressed, uint16_t released,
                          uint8_t lt, uint8_t rt, int16_t lx, int16_t ly, std::vector<Action>& out);

    struct XInputGamepad {
        uint16_t buttons;
        uint8_t leftTrigger;
        uint8_t rightTrigger;
        int16_t thumbLX;
        int16_t thumbLY;
        int16_t thumbRX;
        int16_t thumbRY;
    };
    struct XInputState {
        uint32_t packetNumber;
        XInputGamepad gamepad;
    };
    struct XInputVibration {
        uint16_t leftMotorSpeed;
        uint16_t rightMotorSpeed;
    };

    void* wakeEvent_ = nullptr;
    std::atomic<bool> hookSwallowed_[256] = {};
    std::atomic<bool> screenReaderInsertDown_{false};
    std::atomic<bool> screenReaderCapsDown_{false};
    int64_t nextPadScanMs_ = 0;
    int nextPadSlot_ = 0;

    void* xinputModule_ = nullptr;
    unsigned long (*getState_)(unsigned long, void*) = nullptr;
    unsigned long (*setState_)(unsigned long, void*) = nullptr;

    InputMode mode_ = InputMode::Menu;
    KeyBindings keys_;
    bool keyCaptureMode_ = false;
    bool hasCapturedVk_ = false;
    uint32_t capturedVk_ = 0;
    uint32_t hookTargetPid_ = 0;
    std::string logPath_;

    std::thread hookThread_;
    std::atomic<uint32_t> hookThreadId_{0};
    std::atomic<bool> hookInstalled_{false};
    std::atomic<uint32_t> hookTargetPidAtomic_{0};
    std::atomic<int> inputModeAtomic_{0}; // 0=Menu, 1=Night, 2=PauseMenu
    std::atomic<bool> nightHandledVk_[256] = {};
    std::atomic<bool> pauseHandledVk_[256] = {};
    std::atomic<int64_t> lastHookKeyMs_{0};
    std::atomic<bool> loggedFirstHookKey_{false};
    std::atomic<bool> hookLCtrlDown_{false};
    std::atomic<bool> hookRCtrlDown_{false};
    std::mutex hookQueueMutex_;
    std::vector<std::pair<uint32_t, bool>> hookRawQueue_;
    bool prevAsyncKeyDown_[256] = {};
    bool hookKeyDown_[256] = {};
    int64_t asyncPendingDownAtMs_[256] = {};
    bool fallbackFiredDown_[256] = {};
    bool wasTargetForeground_ = false;
    int64_t lastFallbackRestartMs_ = 0;
    uint32_t fallbackRestartCount_ = 0;

    int connectedController_ = -1;
    uint16_t prevButtons_ = 0;
    bool prevLtDown_ = false;
    bool prevRtDown_ = false;
    int heldDir_ = 0; // 0=none, 1=up, 2=down, 3=left, 4=right
    int64_t dirNextRepeatMs_ = 0;
    bool vibrationEnabled_ = true;
    int64_t vibeUntilMs_ = 0;
    bool vibeActive_ = false;
    std::vector<Action> keyQueue_;
};

} // namespace fa
