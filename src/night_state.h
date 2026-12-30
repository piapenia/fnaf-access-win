#pragma once

#include "death_log.h"
#include "input.h"
#include "prefs.h"
#include "speech.h"

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace fa {

// Which option the user picked in our accessible menu before launching Steam FNAF 1.
enum class LaunchIntent {
    None,
    NewGame,
    Continue,
    SixthNight,
    CustomNight,
};

// Mirror of FNAF 1 runtime state (sourced from ClickteamBridge or PracticeSimBridge).
struct NightSnapshot {
    int frame = -1;             // 0..16 (1=title, 2=what day, 3=office, 4=died, 5=freddy, 6=next day, 9=end, 10=ad, 11=end2, 12=customize, 13=end3, 15=creepy end)
    int nightNumber = 1;        // 1..7
    int hour = 0;               // 0 = 12 AM, 1..6 = 1..6 AM
    int powerPercent = 100;     // 0..100
    int usageBars = 1;          // 1..5
    bool powerDown = false;

    int viewing = 0;            // 0 = office, else 1,2,99,3,22,33,4,42,5,6,7
    int lookSide = 0;           // -1 = left, 0 = center, +1 = right
    int leftDoor = 0;           // 0=open, 1=closing, 2=closed, 4=opening
    int rightDoor = 0;          // 0=open, 1=closing, 2=closed, 4=opening
    bool lightLeft = false;
    bool lightRight = false;
    int controlRoomView = 0;    // 0=normal, 1=Bonnie at left door, 3=Chica at right window, 2/4=office jumpscare
    bool callActive = false;
    bool callMuteReady = false;
    bool blip = false;          // camera static/interference
    int foxProgress = 0;        // 0=curtain, 1=peeking, 2=out, 3=empty/gone, 4=running, 5=hit door/jumpscare
    int foxyBangCount = 0;      // incremented when Foxy bangs the closed left door (Practice SFX)
    bool goldenFreddyOffice = false;
    bool goldenPoster2B = false;
    bool posterDifferent2B = false;

    // Camera presence (indexed 0..10 matching kCamViewingValues)
    bool freddyOnCam = false;
    bool bonnieOnCam = false;
    bool chicaOnCam = false;

    // Door/light responsiveness (false when animatronic already entered office)
    bool leftResponsive = true;
    bool rightResponsive = true;

    // Killer attribution for Game Over / DeathLog
    std::string killer;         // "BONNIE", "CHICA", "FREDDY", "FREDDY_DARK", "FOXY", "GOLDEN"
    int foxyFlags = 0;          // bit0=monitor up, bit1=silent 25s timeout
    int starsCount = 0;         // main menu stars (0..3)
};

class INightBridge {
public:
    virtual ~INightBridge() = default;

    virtual const char* name() const = 0;
    virtual bool isConnected() const = 0;
    virtual bool isPractice() const = 0;
    virtual bool isTutorial() const { return false; }
    virtual int tutorialStep() const { return 0; }
    virtual void advanceTutorialStep() {}
    virtual uint32_t targetProcessId() const { return 0; }
    virtual bool hasLastProcessExitCode() const { return false; }
    virtual uint32_t lastProcessExitCode() const { return 0; }

    virtual bool readSnapshot(NightSnapshot& out, int64_t nowMs) = 0;
    virtual void tick(int64_t /*nowMs*/) {}
    virtual bool isGameForeground() const { return true; }

    virtual bool sendLook(int side) = 0;                 // -1 left, 0 center, +1 right
    virtual bool sendToggleDoor(int side) = 0;           // -1 left, +1 right
    virtual bool sendSetLight(int side, bool on) = 0;    // -1 left, +1 right
    virtual bool sendSetMonitor(bool open) = 0;
    virtual bool sendSelectCamera(int camIndex) = 0;     // 0..10
    virtual bool sendMuteCall() = 0;
    virtual bool sendHonkNose() = 0;
    virtual bool sendClickContinue() = 0;
    virtual bool sendTitleOption(LaunchIntent /*intent*/) { return false; }
    virtual void setCustomNightLevels(int /*freddy*/, int /*bonnie*/, int /*chica*/, int /*foxy*/) {}
    virtual bool sendCustomNightStart() { return false; }
    virtual void setPaused(bool paused) = 0;
    virtual void returnToMenu() = 0;
    virtual void focusGameWindow() {}
};

struct NightCamInfo {
    int viewingVal;
    const char* code;
    const char* locKey;
    const char* detailKey;
};

const NightCamInfo* nightCameras(); // 11 entries
int viewingToCamIndex(int viewing);
int camIndexToViewing(int idx);

class NightController {
public:
    NightController(Prefs& prefs,
                    SpeechManager& speech,
                    InputManager& input,
                    DeathLog& deathLog,
                    std::function<void()> onExitToMenu,
                    std::function<void()> onFocusAppWindow = {},
                    std::function<void()> onOpenPauseHelp = {},
                    std::function<void()> onHideAppWindow = {},
                    std::function<void()> onSavePrefs = {},
                    std::function<void()> onOpenPauseLang = {},
                    std::function<void()> onShowAppWindowQuietly = {});

    void start(INightBridge* bridge, int64_t nowMs, LaunchIntent intent = LaunchIntent::None);
    void setCustomNightLevels(int freddy, int bonnie, int chica, int foxy);
    void stop();
    bool isActive() const { return bridge_ != nullptr; }
    bool isPaused() const { return paused_; }
    bool isFoxySprintSilencing(int64_t nowMs) const { return nowMs < foxySilenceUntilMs_; }
    uint32_t activeHookPid() const { return activeHookPid_; }

    void tick(int64_t nowMs);
    void handleAction(Action action, int64_t nowMs);

    // Pause automatically when the player switches to another program (stays silent and preserves focus).
    void autoPause(int64_t nowMs);
    // Announces the pause menu once our window is activated after an autoPause().
    void onAppWindowActivated(int64_t nowMs);

    const NightSnapshot& snapshot() const { return cur_; }
    std::string statusSummaryLines() const;
    std::string pauseMenuText() const;
    int pauseFocus() const { return pauseFocus_; }
    void announcePauseFocus(int64_t nowMs);
    std::string hintBar() const;
    const std::string& lastAnnouncement() const { return lastAnnouncement_; }

private:
    void announceFrameChange(int prevFrame, int64_t nowMs);
    void processOfficeTick(int64_t nowMs);
    void handleDoorTransition(int prevState, int curState, int side, int64_t nowMs);
    void handlePauseAction(Action action, int64_t nowMs);
    void togglePause(bool paused, int64_t nowMs, bool automatic = false);
    void sayNight(const std::string& cat, const std::string& text, Priority prio, int64_t nowMs, bool force = false);

    std::string formatHour(int hour) const;
    std::string formatPowerStatus() const;
    std::string formatSummary() const;
    std::string describeDoor(int state) const;
    std::string describeLight(int side) const;
    std::string describeCamera(int viewing, bool fullDetail) const;
    std::string describeOffice(bool fullDetail) const;
    std::string describeScene(bool fullDetail) const;

    void handleLookStep(int delta, int64_t nowMs);
    void handleLookAction(int targetSide, int64_t nowMs);
    void handleCameraStep(int delta, int64_t nowMs);
    void handleDirectCamera(int camIndex, int64_t nowMs);
    void handleContextDoor(int64_t nowMs);
    void handleDoor(int side, int64_t nowMs);
    void handleLight(int side, bool on, int64_t nowMs);
    void requestMonitorState(bool open, int64_t nowMs);
    LaunchIntent safeRetryIntentForFrame1() const;
    std::string buildFrame1Prompt() const;
    void speakQuickNightControls(int64_t nowMs);
    std::string buildTacticalHint() const;
    std::string tutorialPromptForStep(int step, bool subPrompt = false) const;
    void processTutorialTick(int64_t nowMs);

    Prefs& prefs_;
    SpeechManager& speech_;
    InputManager& input_;
    DeathLog& deathLog_;
    std::function<void()> onExitToMenu_;
    std::function<void()> onFocusAppWindow_;
    std::function<void()> onOpenPauseHelp_;
    std::function<void()> onHideAppWindow_;
    std::function<void()> onSavePrefs_;
    std::function<void()> onOpenPauseLang_;
    std::function<void()> onShowAppWindowQuietly_;

    INightBridge* bridge_ = nullptr;
    NightSnapshot cur_;
    int prevFrame_ = -1;
    int prevViewing_ = -1;
    int prevHour_ = -1;
    int prevPower_ = -1;
    bool prevPowerDown_ = false;
    int prevLeftDoor_ = -1;
    int prevRightDoor_ = -1;
    bool prevLightLeft_ = false;
    bool prevLightRight_ = false;
    int prevControlRoomView_ = 0;
    bool prevCallActive_ = false;
    bool prevBlip_ = false;
    int prevFoxProgress_ = -1;
    bool prevGoldenOffice_ = false;
    std::string prevCamDesc_;
    int lastLookSide_ = 0;
    int lastCamIndex_ = 0;
    bool pendingDeathLogged_ = false;

    std::string lastKiller_;
    int lastFoxyFlags_ = 0;
    int64_t foxySilenceUntilMs_ = 0;
    bool paused_ = false;
    int pauseFocus_ = 0;
    bool contextLightHeld_ = false;
    int contextLightSide_ = 0;
    LaunchIntent pendingIntent_ = LaunchIntent::None;
    LaunchIntent savedStartupIntent_ = LaunchIntent::None;
    LaunchIntent sessionIntent_ = LaunchIntent::None;
    int customAi_[4] = { 1, 3, 3, 1 };
    bool hasCustomAi_ = false;
    bool pendingCustomAutoStart_ = false;
    int lastEndedFrame_ = -1;
    bool everConnected_ = false;
    uint32_t activeHookPid_ = 0;
    int64_t waitStartMs_ = 0;
    int64_t firstConnectAtMs_ = 0;
    int64_t reconnectDeadlineMs_ = 0;
    int steamRelaunchCount_ = 0;
    int64_t nextRetryAttachMs_ = 0;
    int64_t autoActionAtMs_ = 0;
    int autoActionFrame_ = -1;
    int prevFoxyBangCount_ = 0;
    int lastTutorialStep_ = -1;
    int prevTutorialFoxProgress_ = -1;
    bool tutorialSubPrompted3_ = false;
    bool tutorialSubPrompted4_ = false;
    bool tutorialSubPrompted5_ = false;
    int64_t callStartMs_ = 0;
    size_t callCueIndex_ = 0;
    bool callMutedByUser_ = false;
    bool callSubtitlesActive_ = false;
    int64_t pauseStartedMs_ = 0;
    bool autoPaused_ = false;
    bool sawOfficeForeground_ = false;
    int64_t awaySinceMs_ = 0;
    int64_t nextAppFocusMs_ = 0;
    int warningClicks_ = 0;
    int pendingDirectCam_ = -1;
    int64_t pendingDirectCamAtMs_ = 0;
    int64_t pendingCamReadyMs_ = 0;
    int desiredCamIndex_ = -1;
    int64_t desiredCamUntilMs_ = 0;
    int pendingMonitorDir_ = 0; // +1 opening, -1 closing, 0 idle
    int64_t pendingMonitorAtMs_ = 0;
    int desiredLookSide_ = 0;
    int64_t desiredLookUntilMs_ = 0;
    bool announcedCallHintForNight_ = false;
    std::string lastCallSubtitle_;
    std::string lastAnnouncement_;
};

} // namespace fa
