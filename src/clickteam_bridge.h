#pragma once

#include "night_state.h"

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace fa {

// Live read/control bridge for the legitimate Steam copy of Five Nights at Freddy's 1
// (Clickteam Fusion 2.5 Unicode runtime, PE32 x86, ASLR-aware).
// NEVER writes to game memory and NEVER modifies any file on disk.
class ClickteamBridge : public INightBridge {
public:
    ClickteamBridge();
    ~ClickteamBridge() override;

    // Verified static RVAs/offsets from FiveNightsatFreddys.exe disassembly:
    static constexpr uint32_t kRvaRunApp     = 0x0ac9ac;
    static constexpr uint32_t kRvaRunFrame   = 0x0ac9b0;
    static constexpr uint32_t kRvaRunHeader  = 0x0ac9b4;
    static constexpr uint32_t kRvaMainWin    = 0x0ac988;

    static constexpr uint32_t kAppGaFlags         = 0x14;
    static constexpr uint32_t kAppMainWin         = 0x1d0;
    static constexpr uint32_t kAppEditWin         = 0x1d4;
    static constexpr uint32_t kAppFramePtr        = 0x1d8;
    static constexpr uint32_t kAppTransitionState = 0x1e4;
    static constexpr uint32_t kAppCurFrame        = 0x1f0;

    static constexpr uint32_t kFrameRunHdr        = 0x7c;

    static constexpr uint32_t kRhMouseFlags       = 0x28;
    static constexpr uint32_t kRhMaxObjects       = 0x40;
    static constexpr uint32_t kRhDisplayX         = 0xb0;
    static constexpr uint32_t kRhDisplayY         = 0xb4;
    static constexpr uint32_t kRhMouseX           = 0x150;
    static constexpr uint32_t kRhMouseY           = 0x154;
    static constexpr uint32_t kRhRawMouseX        = 0x158;
    static constexpr uint32_t kRhRawMouseY        = 0x15C;
    static constexpr uint32_t kRhPauseCount       = 0x178;
    static constexpr uint32_t kRhXMin             = 0x190;
    static constexpr uint32_t kRhFlagsByte        = 0x1a7;
    static constexpr uint32_t kRhObjListHead      = 0x4f0;
    static constexpr uint32_t kRhObjList          = 0x1278;

    static constexpr uint32_t kWmCommandPause     = 0x03F4;

    static constexpr uint32_t kHoType        = 0x18;
    static constexpr uint32_t kHoOiList      = 0x1c;
    static constexpr uint32_t kHoX           = 0x4c;
    static constexpr uint32_t kHoY           = 0x54;
    static constexpr uint32_t kHoImgXSpot    = 0x58;
    static constexpr uint32_t kHoImgYSpot    = 0x5c;
    static constexpr uint32_t kHoImgWidth    = 0x60;
    static constexpr uint32_t kHoImgHeight   = 0x64;
    static constexpr uint32_t kHoNext        = 0x96;
    static constexpr uint32_t kHoRSprOff     = 0xbc;
    static constexpr uint32_t kRsFlags       = 0x20;
    static constexpr uint32_t kHoRvValuesPtr = 0x242;
    static constexpr uint32_t kHoRvCount     = 0x246;
    static constexpr uint32_t kCValueStride  = 0x10;
    static constexpr uint32_t kOilNameDefault = 0x5a;

    static constexpr uint32_t kCounterType   = 0x202;
    static constexpr uint32_t kCounterValue  = 0x20a;

    static constexpr int kLogicalWidth       = 1280;
    static constexpr int kLogicalHeight      = 720;

    // Live-verified FNAF 1 Steam monitor hover strips (task-725.log):
    //   "flip down": xy=(589,599), wh=(1070,82) -> y=558..640
    //   "flip up":   xy=(442,691), wh=(792,82)  -> y=650..732
    static constexpr int kFlipX              = 554;
    static constexpr int kFlipDownY          = 599;
    static constexpr int kFlipUpY            = 691;
    // Safe Y coordinate for edge panning and center parking (avoids door buttons at y~255..375 and mute call at y~22..53).
    static constexpr int kSafePanY           = 140;

    void setLogPath(const std::string& path);
    void setTargetExePath(const std::string& path);
    bool attach();
    void detach();

    const char* name() const override { return "Clickteam Fusion 2.5 Live Bridge"; }
    bool isConnected() const override { return procHandle_ != nullptr; }
    bool isPractice() const override { return false; }
    uint32_t targetProcessId() const override { return pid_; }
    bool hasLastProcessExitCode() const override { return hasLastExitCode_; }
    uint32_t lastProcessExitCode() const override { return lastExitCode_; }

    bool readSnapshot(NightSnapshot& out, int64_t nowMs) override;
    void tick(int64_t nowMs) override;
    bool isGameForeground() const override;

    bool sendLook(int side) override;
    bool sendToggleDoor(int side) override;
    bool sendSetLight(int side, bool on) override;
    bool sendSetMonitor(bool open) override;
    bool sendSelectCamera(int camIndex) override;
    bool sendMuteCall() override;
    bool sendHonkNose() override;
    bool sendClickContinue() override;
    bool sendTitleOption(LaunchIntent intent) override;
    void setCustomNightLevels(int freddy, int bonnie, int chica, int foxy) override;
    bool sendCustomNightStart() override;
    void setPaused(bool paused) override;
    void returnToMenu() override;
    void focusGameWindow() override;

    // Pure logical->target scaling helper (exposed for unit tests).
    static int scaleLogicalCoord(int logicalVal, int logicalSpan, int targetSpan);
    // Maps LaunchIntent to FNAF 1 Frame 1 "option selected" counter value (0..3, or -1).
    static int titleOptionTarget(LaunchIntent intent);
    // Computes bounding-box visual center regardless of hotspot alignment (verified @ PE 0x14c4).
    static void computeObjectCenter(int32_t x, int32_t y, int32_t xSpot, int32_t ySpot,
                                    int32_t width, int32_t height, int& outCx, int& outCy);
    // Checks proximity between Bonnie/Chica and "got you left"/"got you right" office jam markers.
    static bool isAnimatronicAtJamMarker(int32_t animX, int32_t animY, int32_t markerX, int32_t markerY);
    // Pure closed-loop Custom Night Frame 12 stepper: returns -1 if counters not ready,
    // 1 if outSlot (0..3) needs a click in outDir (-1 left, +1 right), or 0 when all 4 match (click Ready).
    static int nextCustomNightStep(const int currentAi[4], const int targetAi[4], int& outSlot, int& outDir);

    // Diagnostic report for CLI --probe-game.
    std::string probeReport();

private:
    struct ObjInfo {
        uint32_t addr = 0;
        int16_t type = 0;
        int32_t x = 0;
        int32_t y = 0;
        int32_t xSpot = 0;
        int32_t ySpot = 0;
        int32_t width = 0;
        int32_t height = 0;
        bool visible = true;
        int32_t counterVal = 0;
        int32_t altVal0 = -1;
        std::string name;
    };

    struct PendingInput {
        int lx = 640;
        int ly = 360;
        int kind = 0; // 0=move, 1=click, 2=down, 3=up, 4=key down (lx=vk), 5=key up (lx=vk)
        int64_t atMs = 0;
    };

    bool readMem(uint32_t addr, void* dst, size_t size) const;
    template <typename T>
    bool readVal(uint32_t addr, T& out) const {
        return readMem(addr, &out, sizeof(T));
    }

    void logLine(const std::string& msg) const;
    uint32_t findModuleBase(uint32_t pid, const std::wstring& modName) const;
    void* findMainWindowForPid(uint32_t pid) const;
    bool validateRunAppPtr(uint32_t pApp, int32_t& outFrame) const;
    bool autoProbeRunAppRva();
    std::string readOilName(uint32_t oilAddr) const;
    int32_t readAltValAt(uint32_t pObj, uint32_t index, int& outUsedOff) const;
    int32_t readFirstAltVal(uint32_t pObj, int& outUsedOff) const;
    bool autoProbeOilNameOffset(uint32_t rhPtr, int32_t maxObj, uint32_t objListPtr);
    void collectObjects(uint32_t rhPtr, std::unordered_map<std::string, ObjInfo>& outMap);
    bool logicalToTargetCoords(int lx, int ly, int& outClientX, int& outClientY,
                               int& outScreenX, int& outScreenY) const;
    bool logicalToClient(int lx, int ly, int& outX, int& outY) const;
    bool isGameProcessForeground() const;
    void ensureGameForeground();
    void postMouseEvent(int lx, int ly, int kind);
    void postKeyEvent(uint32_t vk, bool down);
    void cancelPendingQueue();
    void releaseMouseButton();
    void* topWindow() const;
    bool updateGameReady(int64_t nowMs);
    void scheduleMonitorSweep(int64_t baseMs, int dwellMs);
    void queueAction(int lx, int ly, int kind, int delayMs);
    void queueClick(int lx, int ly, int delayMs);
    void queueKeyTap(uint32_t vk, int delayMs = 0);
    bool queryNativePauseState(int32_t& outPauseCount, int32_t& outTransitionState, uint32_t& outRhPtr) const;
    void* findNativePauseDialog() const;
    bool requestNativePause();
    bool dismissNativePauseDialog();

    std::string logPath_;
    std::string targetExeName_;
    void* procHandle_ = nullptr;
    uint32_t pid_ = 0;
    bool hasLastExitCode_ = false;
    uint32_t lastExitCode_ = 0;
    uint32_t modBase_ = 0;
    uint32_t rvaRunApp_ = kRvaRunApp;
    bool probedRunAppRva_ = false;
    void* hwnd_ = nullptr;

    int oilNameOffset_ = static_cast<int>(kOilNameDefault);
    int oilNameMode_ = 0; // 0=UTF-16LE inline, 1=UTF-16LE ptr, 2=ASCII inline
    int lastLoggedFrame_ = -1;
    bool loggedRValInfo_ = false;
    int32_t lastScrollX_ = 0;
    int32_t lastCrfX_ = 800;
    bool centeringActive_ = false;
    bool needInitialCenter_ = false;
    int64_t centeringDeadlineMs_ = 0;
    bool paused_ = false;
    int64_t pausedAtMs_ = 0;
    bool pendingNativePause_ = false;
    int64_t nextNativePauseTryMs_ = 0;
    bool gameReady_ = false;
    int64_t readyCandidateMs_ = 0;
    int64_t wantFocusUntilMs_ = 0;
    int64_t nextFocusTryMs_ = 0;
    int64_t lastClickDoneMs_ = 0;
    std::unordered_map<uint32_t, std::string> nameCache_;
    int64_t nameCacheAtMs_ = 0;
    bool userMutedCall_ = false;
    bool pendingMuteCall_ = false;
    bool sawMuteVisWhilePending_ = false;
    int muteRetries_ = 0;
    int64_t muteNextTryMs_ = 0;
    bool hasDesiredLight_ = false;
    int desiredLightSide_ = 0;
    bool desiredLightOn_ = false;
    int lightRetries_ = 0;
    int64_t lightCheckAtMs_ = 0;
    bool lastLoggedCallActive_ = false;
    bool mouseButtonDown_ = false;
    bool hasDesiredMonitor_ = false;
    bool desiredMonitorOpen_ = false;
    int monitorRetries_ = 0;
    int64_t monitorCheckAtMs_ = 0;
    int64_t monitorCooldownUntilMs_ = 0;
    bool hasDesiredTitleOption_ = false;
    LaunchIntent desiredTitleIntent_ = LaunchIntent::None;
    int desiredTitleTarget_ = -1;
    int titleStepAttempts_ = 0;
    int titleKeyMovesSent_ = 0;
    int64_t titleStepNextMs_ = 0;
    bool hasCustomAiTargets_ = false;
    int desiredCustomAi_[4] = { 1, 3, 3, 1 };
    bool pendingCustomNightStart_ = false;
    int customStepAttempts_ = 0;
    int64_t customStepNextMs_ = 0;
    int lastLoggedViewing_ = -1;
    int lastLoggedClientW_ = 0;
    int lastLoggedClientH_ = 0;
    int lastLoggedIconic_ = -1;
    uint8_t lastAppGaFlags_ = 0;
    uint8_t lastRhMouseFlags_ = 0;
    int32_t lastRhMouseX_ = 0;
    int32_t lastRhMouseY_ = 0;
    int32_t lastRhRawX_ = 0;
    int32_t lastRhRawY_ = 0;
    int64_t lastTickMs_ = 0;
    int64_t lastClickEndMs_ = 0;
    NightSnapshot lastGood_;
    std::unordered_map<std::string, ObjInfo> lastObjects_;
    std::vector<PendingInput> inputQueue_;
};

} // namespace fa
