#pragma once

#include "night_state.h"

#include <cstdint>
#include <string>

namespace fa {

// Complete playable FNAF 1 Office & Night Simulator implementing INightBridge.
// Used for accessible practice, the guided step-by-step tutorial, and --self-test verification.
class PracticeSimBridge : public INightBridge {
public:
    PracticeSimBridge();

    void startNight(int nightNumber, int64_t nowMs);
    void startTutorial(int64_t nowMs);

    const char* name() const override { return "Practice Simulator"; }
    bool isConnected() const override { return true; }
    bool isPractice() const override { return true; }
    bool isTutorial() const override { return tutorialMode_; }
    int tutorialStep() const override { return tutorialStep_; }
    void advanceTutorialStep() override;

    bool readSnapshot(NightSnapshot& out, int64_t nowMs) override;
    void tick(int64_t nowMs) override;

    bool sendLook(int side) override;
    bool sendToggleDoor(int side) override;
    bool sendSetLight(int side, bool on) override;
    bool sendSetMonitor(bool open) override;
    bool sendSelectCamera(int camIndex) override;
    bool sendMuteCall() override;
    bool sendHonkNose() override;
    bool sendClickContinue() override;
    void setPaused(bool paused) override { paused_ = paused; }
    void returnToMenu() override { state_.frame = 1; }

    // Deterministic triggers for automated --self-test verification:
    void forceBonnieAtLeftDoor();
    void forceChicaAtRightWindow();
    void forceFoxySprint();
    void forceGoldenFreddy();
    void forcePowerOut();
    void forceWin6AM();
    void forceDeath(const std::string& who, int foxyFlags = 0);

private:
    void updateUsage();
    void updateCameraPresence();
    void tickTutorial(int64_t dt);

    NightSnapshot state_;
    bool paused_ = false;
    bool tutorialMode_ = false;
    int tutorialStep_ = 0; // 0..5 active steps, 6 = complete
    bool tutorialChicaSpawned_ = false;
    bool tutorialChicaCleared_ = false;
    bool tutorialFoxyTriggered_ = false;
    int64_t tutorialFoxyRetryMs_ = 0;

    int64_t lastTickMs_ = 0;
    int64_t nightElapsedMs_ = 0;
    double powerAccum_ = 100.0;
    int64_t animMoveTimerMs_ = 0;
    int64_t foxyRunTimerMs_ = 0;

    // Logical animatronic locations (camera index 0..10, or 100 = at door/window, 200 = office)
    int freddyLoc_ = 0; // 1A
    int bonnieLoc_ = 0; // 1A
    int chicaLoc_ = 0;  // 1A
};

} // namespace fa
