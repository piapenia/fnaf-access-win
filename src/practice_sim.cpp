#include "practice_sim.h"

#include <algorithm>

namespace fa {

PracticeSimBridge::PracticeSimBridge() {
    startNight(1, 0);
}

void PracticeSimBridge::startNight(int nightNumber, int64_t nowMs) {
    state_ = NightSnapshot{};
    state_.frame = 3; // Office
    state_.nightNumber = std::clamp(nightNumber, 1, 7);
    state_.hour = 0;
    state_.powerPercent = 100;
    state_.usageBars = 1;
    state_.powerDown = false;
    state_.viewing = 0;
    state_.lookSide = 0;
    state_.leftDoor = 0;
    state_.rightDoor = 0;
    state_.lightLeft = false;
    state_.lightRight = false;
    state_.controlRoomView = 0;
    state_.callActive = (nightNumber <= 5);
    state_.callMuteReady = state_.callActive;
    state_.blip = false;
    state_.foxProgress = 0;
    state_.foxyBangCount = 0;
    state_.goldenFreddyOffice = false;
    state_.leftResponsive = true;
    state_.rightResponsive = true;
    state_.killer.clear();
    state_.foxyFlags = 0;

    paused_ = false;
    tutorialMode_ = false;
    tutorialStep_ = 0;
    tutorialChicaSpawned_ = false;
    tutorialChicaCleared_ = false;
    tutorialFoxyTriggered_ = false;
    tutorialFoxyRetryMs_ = 0;
    lastTickMs_ = nowMs;
    nightElapsedMs_ = 0;
    powerAccum_ = 100.0;
    animMoveTimerMs_ = 0;
    foxyRunTimerMs_ = 0;
    freddyLoc_ = 0;
    bonnieLoc_ = 0;
    chicaLoc_ = 0;
    updateCameraPresence();
}

void PracticeSimBridge::startTutorial(int64_t nowMs) {
    startNight(1, nowMs);
    tutorialMode_ = true;
    tutorialStep_ = 0;
    tutorialChicaSpawned_ = false;
    tutorialChicaCleared_ = false;
    tutorialFoxyTriggered_ = false;
    tutorialFoxyRetryMs_ = 0;
    state_.callActive = false; // No phone call overlap while teaching controls
    state_.callMuteReady = false;
    state_.powerPercent = 100;
    powerAccum_ = 100.0;
    state_.hour = 0;
}

void PracticeSimBridge::advanceTutorialStep() {
    if (tutorialMode_ && tutorialStep_ < 6) {
        tutorialStep_++;
    }
}

void PracticeSimBridge::tickTutorial(int64_t dt) {
    // Keep battery, clock, and random AI frozen during the guided tutorial.
    state_.powerPercent = 100;
    powerAccum_ = 100.0;
    state_.hour = 0;

    switch (tutorialStep_) {
    case 0:
        // Wait for player to look left -> spawn Bonnie at left door.
        if (state_.lookSide == -1) {
            forceBonnieAtLeftDoor();
            tutorialStep_ = 1;
        }
        break;
    case 1:
        // Wait for player to turn on left light and spot Bonnie.
        if (state_.lightLeft) {
            tutorialStep_ = 2;
        }
        break;
    case 2:
        // Wait for player to close left door -> clear Bonnie.
        if (state_.leftDoor == 2) {
            bonnieLoc_ = 1;
            state_.controlRoomView = 0;
            tutorialStep_ = 3;
        }
        break;
    case 3:
        // First wait for player to reopen left door (power saving lesson) -> spawn Chica.
        if (!tutorialChicaSpawned_) {
            if (state_.leftDoor == 0) {
                tutorialChicaSpawned_ = true;
                forceChicaAtRightWindow();
            }
        } else if (state_.lightRight) {
            // Player spotted Chica with the right light!
            tutorialStep_ = 4;
        }
        break;
    case 4:
        // First wait for player to close right door -> clear Chica.
        if (!tutorialChicaCleared_) {
            if (state_.rightDoor == 2) {
                chicaLoc_ = 1;
                state_.controlRoomView = 0;
                tutorialChicaCleared_ = true;
            }
        } else if (state_.viewing == 99) {
            // Player opened monitor and selected 1C Pirate Cove!
            tutorialStep_ = 5;
        }
        break;
    case 5:
        // Wait for player to close the monitor -> trigger Foxy sprint (generous 5.5s window).
        if (!tutorialFoxyTriggered_) {
            if (state_.viewing == 0) {
                tutorialFoxyTriggered_ = true;
                tutorialFoxyRetryMs_ = 0;
                state_.leftDoor = 0; // ensure player practices closing the door during the sprint
                forceFoxySprint();
            }
        } else if (state_.foxProgress == 4) {
            foxyRunTimerMs_ += dt;
            bool doorClosed = (state_.leftDoor == 2 || state_.leftDoor == 1);
            if ((doorClosed && foxyRunTimerMs_ >= 600) || foxyRunTimerMs_ >= 5500) {
                if (doorClosed) {
                    state_.foxProgress = 0;
                    state_.foxyBangCount++;
                    foxyRunTimerMs_ = 0;
                    tutorialStep_ = 6; // Complete!
                } else {
                    // Non-lethal retry if door stayed open!
                    state_.foxProgress = 3;
                    foxyRunTimerMs_ = 0;
                    tutorialFoxyRetryMs_ = 2800;
                }
            }
        } else if (tutorialFoxyRetryMs_ > 0) {
            tutorialFoxyRetryMs_ -= dt;
            if (tutorialFoxyRetryMs_ <= 0) {
                tutorialFoxyRetryMs_ = 0;
                forceFoxySprint();
            }
        }
        break;
    default:
        break;
    }
    updateUsage();
    updateCameraPresence();
}

void PracticeSimBridge::updateUsage() {
    if (state_.powerDown) {
        state_.usageBars = 0;
        return;
    }
    int bars = 1;
    if (state_.leftDoor == 2 || state_.leftDoor == 1) bars++;
    if (state_.rightDoor == 2 || state_.rightDoor == 1) bars++;
    if (state_.lightLeft || state_.lightRight) bars++;
    if (state_.viewing > 0) bars++;
    state_.usageBars = std::clamp(bars, 1, 5);
}

void PracticeSimBridge::updateCameraPresence() {
    int idx = viewingToCamIndex(state_.viewing);
    state_.freddyOnCam = (idx >= 0 && freddyLoc_ == idx);
    state_.bonnieOnCam = (idx >= 0 && bonnieLoc_ == idx);
    state_.chicaOnCam  = (idx >= 0 && chicaLoc_ == idx);
}

bool PracticeSimBridge::readSnapshot(NightSnapshot& out, int64_t /*nowMs*/) {
    updateUsage();
    updateCameraPresence();
    state_.callMuteReady = state_.callActive;
    out = state_;
    return true;
}

void PracticeSimBridge::tick(int64_t nowMs) {
    if (paused_ || state_.frame != 3) {
        lastTickMs_ = nowMs;
        return;
    }
    if (lastTickMs_ == 0) {
        lastTickMs_ = nowMs;
        return;
    }
    int64_t dt = std::clamp<int64_t>(nowMs - lastTickMs_, 0, 200);
    lastTickMs_ = nowMs;

    if (tutorialMode_) {
        tickTutorial(dt);
        return;
    }

    nightElapsedMs_ += dt;
    animMoveTimerMs_ += dt;

    // 1. Practice clock: 1 in-game hour every 45 seconds (fast enough for comfortable testing).
    int newHour = static_cast<int>(nightElapsedMs_ / 45000);
    if (newHour >= 6) {
        forceWin6AM();
        return;
    }
    state_.hour = newHour;

    // 2. Power drain scaled by usage bars.
    if (!state_.powerDown) {
        updateUsage();
        double drainPerSec = 0.14 * state_.usageBars;
        powerAccum_ -= drainPerSec * (static_cast<double>(dt) / 1000.0);
        if (powerAccum_ <= 0.0) {
            forcePowerOut();
            return;
        }
        state_.powerPercent = std::clamp(static_cast<int>(powerAccum_ + 0.5), 0, 100);
    }

    // 3. Foxy sprint countdown (2.6 seconds to close left door!).
    if (state_.foxProgress == 4) {
        foxyRunTimerMs_ += dt;
        if (foxyRunTimerMs_ >= 2600) {
            if (state_.leftDoor == 2 || state_.leftDoor == 1) {
                // Saved! Foxy bangs and resets to Pirate Cove curtain.
                state_.foxProgress = 0;
                state_.foxyBangCount++;
                foxyRunTimerMs_ = 0;
                powerAccum_ = std::max(0.0, powerAccum_ - 3.0);
                state_.powerPercent = static_cast<int>(powerAccum_ + 0.5);
            } else {
                forceDeath("FOXY", state_.viewing > 0 ? 1 : 0);
            }
        }
    }

    // 4. Gentle scripted movement every 14 seconds so practice stays lively and fair.
    if (animMoveTimerMs_ >= 14000) {
        animMoveTimerMs_ = 0;
        if (bonnieLoc_ == 0) bonnieLoc_ = 1; // 1B
        else if (bonnieLoc_ == 1) bonnieLoc_ = 3; // 2A
        else if (bonnieLoc_ == 3) bonnieLoc_ = 4; // 2B
        else if (bonnieLoc_ == 4) {
            bonnieLoc_ = 100;
            state_.controlRoomView = 1;
        } else if (bonnieLoc_ == 100 && state_.leftDoor == 2) {
            bonnieLoc_ = 1;
            if (state_.controlRoomView == 1) state_.controlRoomView = 0;
        }

        if (chicaLoc_ == 0) chicaLoc_ = 1; // 1B
        else if (chicaLoc_ == 1) chicaLoc_ = 6; // 4A
        else if (chicaLoc_ == 6) chicaLoc_ = 7; // 4B
        else if (chicaLoc_ == 7) {
            chicaLoc_ = 100;
            if (state_.controlRoomView == 0) state_.controlRoomView = 3;
        } else if (chicaLoc_ == 100 && state_.rightDoor == 2) {
            chicaLoc_ = 1;
            if (state_.controlRoomView == 3) state_.controlRoomView = 0;
        }

        if (state_.foxProgress < 3 && state_.viewing != 99) {
            state_.foxProgress++;
        } else if (state_.foxProgress == 3 && state_.viewing == 3) {
            forceFoxySprint();
        }
    }

    updateCameraPresence();
}

bool PracticeSimBridge::sendLook(int side) {
    state_.lookSide = std::clamp(side, -1, 1);
    return true;
}

bool PracticeSimBridge::sendToggleDoor(int side) {
    if (state_.powerDown || state_.viewing > 0) return false;
    if (side < 0) {
        state_.leftDoor = (state_.leftDoor == 2) ? 0 : 2;
    } else if (side > 0) {
        state_.rightDoor = (state_.rightDoor == 2) ? 0 : 2;
    }
    updateUsage();
    return true;
}

bool PracticeSimBridge::sendSetLight(int side, bool on) {
    if (state_.powerDown || state_.viewing > 0) return false;
    if (side < 0) {
        state_.lightLeft = on;
        if (on) state_.lightRight = false;
    } else if (side > 0) {
        state_.lightRight = on;
        if (on) state_.lightLeft = false;
    }
    updateUsage();
    return true;
}

bool PracticeSimBridge::sendSetMonitor(bool open) {
    if (state_.powerDown) return false;
    if (open) {
        state_.lightLeft = false;
        state_.lightRight = false;
        if (state_.viewing <= 0) state_.viewing = 1; // 1A default
        state_.goldenFreddyOffice = false;           // raising monitor dismisses Golden Freddy!
    } else {
        state_.viewing = 0;
        state_.lookSide = 0;
    }
    updateUsage();
    updateCameraPresence();
    return true;
}

bool PracticeSimBridge::sendSelectCamera(int camIndex) {
    if (state_.powerDown || camIndex < 0 || camIndex >= 11) return false;
    state_.viewing = camIndexToViewing(camIndex);
    if (!tutorialMode_ && state_.viewing == 3 && state_.foxProgress == 3) {
        forceFoxySprint();
    }
    updateUsage();
    updateCameraPresence();
    return true;
}

bool PracticeSimBridge::sendMuteCall() {
    state_.callActive = false;
    state_.callMuteReady = false;
    return true;
}

bool PracticeSimBridge::sendHonkNose() {
    return true;
}

bool PracticeSimBridge::sendClickContinue() {
    if (state_.frame == 0) state_.frame = 10;
    else if (state_.frame == 10) state_.frame = 2;
    else if (state_.frame == 2) state_.frame = 3;
    else state_.frame = 1;
    return true;
}

void PracticeSimBridge::forceBonnieAtLeftDoor() {
    bonnieLoc_ = 100;
    state_.controlRoomView = 1;
}

void PracticeSimBridge::forceChicaAtRightWindow() {
    chicaLoc_ = 100;
    state_.controlRoomView = 3;
}

void PracticeSimBridge::forceFoxySprint() {
    state_.foxProgress = 4;
    foxyRunTimerMs_ = 0;
}

void PracticeSimBridge::forceGoldenFreddy() {
    state_.goldenFreddyOffice = true;
}

void PracticeSimBridge::forcePowerOut() {
    state_.powerDown = true;
    state_.powerPercent = 0;
    state_.usageBars = 0;
    state_.leftDoor = 0;
    state_.rightDoor = 0;
    state_.lightLeft = false;
    state_.lightRight = false;
    state_.viewing = 0;
}

void PracticeSimBridge::forceWin6AM() {
    state_.hour = 6;
    state_.frame = 6;
}

void PracticeSimBridge::forceDeath(const std::string& who, int foxyFlags) {
    state_.killer = who;
    state_.foxyFlags = foxyFlags;
    if (who == "FREDDY_DARK") state_.frame = 5;
    else if (who == "GOLDEN") state_.frame = 15;
    else state_.frame = 4;
}

} // namespace fa
