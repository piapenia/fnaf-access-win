#include "night_state.h"
#include "audio.h"
#include "call_subtitles.h"
#include "locale.h"

#include <algorithm>
#include <cstdio>

namespace fa {

static const NightCamInfo kCameras[11] = {
    { 1,  "1A", "cam.1A.loc", "cam.1A.detail" },
    { 2,  "1B", "cam.1B.loc", "cam.1B.detail" },
    { 99, "1C", "cam.1C.loc", "cam.1C.detail" },
    { 3,  "2A", "cam.2A.loc", "cam.2A.detail" },
    { 22, "2B", "cam.2B.loc", "cam.2B.detail" },
    { 33, "3",  "cam.3.loc",  "cam.3.detail"  },
    { 4,  "4A", "cam.4A.loc", "cam.4A.detail" },
    { 42, "4B", "cam.4B.loc", "cam.4B.detail" },
    { 5,  "5",  "cam.5.loc",  "cam.5.detail"  },
    { 6,  "6",  "cam.6.loc",  "cam.6.detail"  },
    { 7,  "7",  "cam.7.loc",  "cam.7.detail"  },
};

const NightCamInfo* nightCameras() {
    return kCameras;
}

int viewingToCamIndex(int viewing) {
    for (int i = 0; i < 11; ++i) {
        if (kCameras[i].viewingVal == viewing) return i;
    }
    return -1;
}

int camIndexToViewing(int idx) {
    if (idx < 0 || idx >= 11) return 1;
    return kCameras[idx].viewingVal;
}

NightController::NightController(Prefs& prefs,
                                 SpeechManager& speech,
                                 InputManager& input,
                                 DeathLog& deathLog,
                                 std::function<void()> onExitToMenu,
                                 std::function<void()> onFocusAppWindow,
                                 std::function<void()> onOpenPauseHelp,
                                 std::function<void()> onHideAppWindow,
                                 std::function<void()> onSavePrefs,
                                 std::function<void()> onOpenPauseLang,
                                 std::function<void()> onShowAppWindowQuietly)
    : prefs_(prefs),
      speech_(speech),
      input_(input),
      deathLog_(deathLog),
      onExitToMenu_(std::move(onExitToMenu)),
      onFocusAppWindow_(std::move(onFocusAppWindow)),
      onOpenPauseHelp_(std::move(onOpenPauseHelp)),
      onHideAppWindow_(std::move(onHideAppWindow)),
      onSavePrefs_(std::move(onSavePrefs)),
      onOpenPauseLang_(std::move(onOpenPauseLang)),
      onShowAppWindowQuietly_(std::move(onShowAppWindowQuietly)) {}

void NightController::setCustomNightLevels(int freddy, int bonnie, int chica, int foxy) {
    customAi_[0] = std::clamp(freddy, 0, 20);
    customAi_[1] = std::clamp(bonnie, 0, 20);
    customAi_[2] = std::clamp(chica, 0, 20);
    customAi_[3] = std::clamp(foxy, 0, 20);
    hasCustomAi_ = true;
    if (bridge_) {
        bridge_->setCustomNightLevels(customAi_[0], customAi_[1], customAi_[2], customAi_[3]);
    }
}

void NightController::start(INightBridge* bridge, int64_t nowMs, LaunchIntent intent) {
    bridge_ = bridge;
    paused_ = false;
    pauseFocus_ = 0;
    contextLightHeld_ = false;
    contextLightSide_ = 0;
    pendingDeathLogged_ = false;
    foxySilenceUntilMs_ = 0;
    pendingIntent_ = intent;
    savedStartupIntent_ = intent;
    sessionIntent_ = intent;
    pendingCustomAutoStart_ = (intent == LaunchIntent::CustomNight && hasCustomAi_);
    if (bridge_ && intent == LaunchIntent::CustomNight && hasCustomAi_) {
        bridge_->setCustomNightLevels(customAi_[0], customAi_[1], customAi_[2], customAi_[3]);
    }
    lastEndedFrame_ = -1;
    everConnected_ = false;
    activeHookPid_ = 0;
    waitStartMs_ = nowMs;
    firstConnectAtMs_ = 0;
    reconnectDeadlineMs_ = 0;
    steamRelaunchCount_ = 0;
    nextRetryAttachMs_ = nowMs;
    autoActionAtMs_ = 0;
    autoActionFrame_ = -1;
    warningClicks_ = 0;
    autoPaused_ = false;
    sawOfficeForeground_ = false;
    awaySinceMs_ = 0;
    nextAppFocusMs_ = 0;
    prevFoxyBangCount_ = 0;
    lastTutorialStep_ = -1;
    prevTutorialFoxProgress_ = -1;
    tutorialSubPrompted3_ = false;
    tutorialSubPrompted4_ = false;
    tutorialSubPrompted5_ = false;
    callStartMs_ = 0;
    callCueIndex_ = 0;
    callMutedByUser_ = false;
    callSubtitlesActive_ = false;
    pauseStartedMs_ = 0;
    autoPaused_ = false;
    sawOfficeForeground_ = false;
    awaySinceMs_ = 0;
    nextAppFocusMs_ = 0;
    warningClicks_ = 0;
    pendingDirectCam_ = -1;
    pendingDirectCamAtMs_ = 0;
    pendingCamReadyMs_ = 0;
    desiredCamIndex_ = -1;
    desiredCamUntilMs_ = 0;
    pendingMonitorDir_ = 0;
    pendingMonitorAtMs_ = 0;
    desiredLookSide_ = 0;
    desiredLookUntilMs_ = 0;
    announcedCallHintForNight_ = false;
    lastCallSubtitle_.clear();
    lastKiller_.clear();
    lastFoxyFlags_ = 0;
    prevFrame_ = -1;
    prevViewing_ = -1;
    prevHour_ = -1;
    prevPower_ = -1;
    prevPowerDown_ = false;
    prevLeftDoor_ = -1;
    prevRightDoor_ = -1;
    prevLightLeft_ = false;
    prevLightRight_ = false;
    prevControlRoomView_ = 0;
    prevCallActive_ = false;
    prevBlip_ = false;
    prevFoxProgress_ = -1;
    prevGoldenOffice_ = false;
    prevCamDesc_.clear();
    lastLookSide_ = 0;
    lastCamIndex_ = 0;
    cur_ = NightSnapshot{};

    input_.setMode(InputMode::Night);
    input_.setHookTargetPid(0);

    if (bridge_) {
        if (bridge_->isConnected()) {
            if (!bridge_->isPractice()) {
                uint32_t pid = bridge_->targetProcessId();
                if (pid != 0) {
                    activeHookPid_ = pid;
                    input_.setHookTargetPid(activeHookPid_);
                }
            }
            NightSnapshot snap;
            if (bridge_->readSnapshot(snap, nowMs)) {
                everConnected_ = true;
                firstConnectAtMs_ = nowMs;
                cur_ = snap;
                prevFoxyBangCount_ = cur_.foxyBangCount;
                if (!bridge_->isPractice()) {
                    bridge_->focusGameWindow();
                    if (onHideAppWindow_) onHideAppWindow_();
                }
                announceFrameChange(-1, nowMs);
                prevFrame_ = cur_.frame;
                return;
            }
        }
        if (!bridge_->isPractice()) {
            sayNight("status", tr(prefs_.lang, "night.connecting"), Priority::High, nowMs, true);
        }
    }
}

void NightController::stop() {
    if (bridge_ && paused_) {
        bridge_->setPaused(false);
    }
    paused_ = false;
    contextLightHeld_ = false;
    pendingIntent_ = LaunchIntent::None;
    savedStartupIntent_ = LaunchIntent::None;
    sessionIntent_ = LaunchIntent::None;
    pendingCustomAutoStart_ = false;
    lastEndedFrame_ = -1;
    everConnected_ = false;
    activeHookPid_ = 0;
    waitStartMs_ = 0;
    firstConnectAtMs_ = 0;
    reconnectDeadlineMs_ = 0;
    steamRelaunchCount_ = 0;
    autoActionAtMs_ = 0;
    autoActionFrame_ = -1;
    callMutedByUser_ = false;
    callSubtitlesActive_ = false;
    pauseStartedMs_ = 0;
    autoPaused_ = false;
    sawOfficeForeground_ = false;
    awaySinceMs_ = 0;
    nextAppFocusMs_ = 0;
    warningClicks_ = 0;
    pendingDirectCam_ = -1;
    pendingDirectCamAtMs_ = 0;
    pendingCamReadyMs_ = 0;
    desiredCamIndex_ = -1;
    desiredCamUntilMs_ = 0;
    pendingMonitorDir_ = 0;
    pendingMonitorAtMs_ = 0;
    desiredLookSide_ = 0;
    desiredLookUntilMs_ = 0;
    announcedCallHintForNight_ = false;
    input_.setHookTargetPid(0);
    input_.setMode(InputMode::Menu);
    bridge_ = nullptr;
}

void NightController::sayNight(const std::string& cat, const std::string& text, Priority prio, int64_t nowMs, bool force) {
    if (text.empty()) return;
    if (nowMs < foxySilenceUntilMs_ && prio != Priority::Critical) {
        return;
    }
    lastAnnouncement_ = text;
    speech_.say(cat, text, prio, nowMs, force);
}

std::string NightController::formatHour(int hour) const {
    int h = (hour == 0) ? 12 : hour;
    if (h == 1) return tr(prefs_.lang, "night.hour.1am");
    if (h == 12) return tr(prefs_.lang, "night.hour.12am");
    return trf(prefs_.lang, "night.hour.am", {{"h", std::to_string(h)}});
}

std::string NightController::formatPowerStatus() const {
    std::string out = trf(prefs_.lang, "night.power_status_prefix", {{"power", std::to_string(cur_.powerPercent)}});
    if (cur_.usageBars <= 1) {
        out += tr(prefs_.lang, "night.usage.1");
    } else if (cur_.usageBars == 2) {
        out += tr(prefs_.lang, "night.usage.2");
    } else if (cur_.usageBars == 3) {
        out += tr(prefs_.lang, "night.usage.3");
    } else {
        out += trf(prefs_.lang, "night.usage.high", {{"usage", std::to_string(cur_.usageBars)}});
    }
    return out;
}

std::string NightController::formatSummary() const {
    std::string n = (cur_.nightNumber >= 7)
        ? tr(prefs_.lang, "night.summary.custom")
        : trf(prefs_.lang, "night.summary.night", {{"night", std::to_string(cur_.nightNumber)}});
    return n + ". " + formatHour(cur_.hour) + ". " + formatPowerStatus();
}

std::string NightController::describeDoor(int state) const {
    switch (state) {
    case 1: return tr(prefs_.lang, "night.door.closing");
    case 2: return tr(prefs_.lang, "night.door.closed");
    case 4: return tr(prefs_.lang, "night.door.opening");
    default: return tr(prefs_.lang, "night.door.open");
    }
}

std::string NightController::describeLight(int side) const {
    if (side < 0) {
        return tr(prefs_.lang, cur_.controlRoomView == 1 ? "night.light.bonnie_left" : "night.light.nobody");
    }
    return tr(prefs_.lang, cur_.controlRoomView == 3 ? "night.light.chica_right" : "night.light.nobody");
}

std::string NightController::describeCamera(int viewing, bool fullDetail) const {
    int idx = viewingToCamIndex(viewing);
    if (idx < 0) return tr(prefs_.lang, "cam.generic");

    const NightCamInfo& c = kCameras[idx];
    std::string andWord = tr(prefs_.lang, "cam.and");

    auto joinWho = [&](const std::vector<std::string>& who) {
        std::string list;
        for (size_t i = 0; i < who.size(); ++i) {
            if (i > 0) list += (i + 1 == who.size()) ? andWord : ", ";
            list += who[i];
        }
        return list;
    };

    if (!fullDetail && prefs_.detail == 0 && viewing != 6 && viewing != 99) {
        std::vector<std::string> who;
        if (cur_.freddyOnCam) who.push_back("Freddy");
        if (cur_.bonnieOnCam) who.push_back("Bonnie");
        if (cur_.chicaOnCam) who.push_back("Chica");
        if (who.empty()) {
            return trf(prefs_.lang, "cam.empty_min", {{"code", c.code}});
        }
        return trf(prefs_.lang, "cam.present_min", {{"who", joinWho(who)}, {"code", c.code}});
    }

    std::string result;
    if (viewing == 6) {
        result = tr(prefs_.lang, "cam.kitchen");
    } else if (viewing == 99) {
        if (cur_.foxProgress <= 0) result = tr(prefs_.lang, "cam.1c.closed");
        else if (cur_.foxProgress == 1) result = tr(prefs_.lang, "cam.1c.peeking");
        else if (cur_.foxProgress == 2) result = tr(prefs_.lang, "cam.1c.out");
        else result = tr(prefs_.lang, "cam.1c.empty");
    } else {
        std::vector<std::string> who;
        if (cur_.freddyOnCam) who.push_back("Freddy");
        if (cur_.bonnieOnCam) who.push_back("Bonnie");
        if (cur_.chicaOnCam) who.push_back("Chica");

        std::string loc = tr(prefs_.lang, c.locKey);
        if (who.empty()) {
            if (viewing == 22 && cur_.goldenPoster2B) {
                result = tr(prefs_.lang, "cam.2b.golden_poster");
            } else {
                result = trf(prefs_.lang, "cam.empty", {{"code", c.code}, {"loc", loc}});
                if (viewing == 22 && cur_.posterDifferent2B) {
                    result += tr(prefs_.lang, "cam.2b.diff_poster");
                }
            }
        } else {
            result = trf(prefs_.lang, "cam.present", {
                { "who", joinWho(who) },
                { "loc", loc },
                { "code", c.code },
            });
        }
    }

    if (fullDetail) {
        result += " " + tr(prefs_.lang, c.detailKey);
    }
    return result;
}

std::string NightController::describeOffice(bool fullDetail) const {
    if (cur_.powerDown) {
        return tr(prefs_.lang, "night.office.power_out");
    }

    std::string out;
    if (cur_.lookSide < 0) {
        out = trf(prefs_.lang, "night.office.left_base", {{"door", describeDoor(cur_.leftDoor)}});
        if (fullDetail) {
            out += trf(prefs_.lang, "night.office.left_detail", {
                { "doorKey", vkToDisplayName(prefs_.keys.door, prefs_.lang) },
                { "lightKey", vkToDisplayName(prefs_.keys.light, prefs_.lang) },
            });
        }
        if (cur_.lightLeft) {
            out += tr(prefs_.lang, "night.office.light_on") + describeLight(-1);
        } else {
            out += tr(prefs_.lang, "night.office.light_off");
        }
    } else if (cur_.lookSide > 0) {
        out = trf(prefs_.lang, "night.office.right_base", {{"door", describeDoor(cur_.rightDoor)}});
        if (fullDetail) {
            out += trf(prefs_.lang, "night.office.right_detail", {
                { "doorKey", vkToDisplayName(prefs_.keys.door, prefs_.lang) },
                { "lightKey", vkToDisplayName(prefs_.keys.light, prefs_.lang) },
            });
        }
        if (cur_.lightRight) {
            out += tr(prefs_.lang, "night.office.light_on") + describeLight(1);
        } else {
            out += tr(prefs_.lang, "night.office.light_off");
        }
    } else {
        out = tr(prefs_.lang, "night.office.center_base");
        if (fullDetail) {
            out += trf(prefs_.lang, "night.office.center_detail", {
                { "noseKey", vkToDisplayName(prefs_.keys.honkNose, prefs_.lang) },
            });
        }
        out += trf(prefs_.lang, "night.office.center_doors", {
            { "leftDoor", describeDoor(cur_.leftDoor) },
            { "rightDoor", describeDoor(cur_.rightDoor) },
        });
    }

    if (cur_.goldenFreddyOffice) {
        out += tr(prefs_.lang, "night.office.golden");
    }
    return out;
}

std::string NightController::describeScene(bool fullDetail) const {
    if (cur_.viewing > 0) {
        return describeCamera(cur_.viewing, fullDetail);
    }
    return describeOffice(fullDetail);
}

void NightController::announceFrameChange(int prevFrame, int64_t nowMs) {
    int f = cur_.frame;

    if (f != 3) {
        callSubtitlesActive_ = false;
        callStartMs_ = 0;
        callCueIndex_ = 0;
        contextLightHeld_ = false;
        contextLightSide_ = 0;
    }
    if (f == 4 || f == 5 || f == 8 || f == 9 || f == 11 || f == 13 || f == 15) {
        lastEndedFrame_ = f;
    }

    if (prevFrame == 3 && (f == 4 || f == 5 || f == 15) && !pendingDeathLogged_) {
        std::string who = "UNKNOWN";
        int flags = 0;
        if (f == 5) who = "FREDDY_DARK";
        else if (f == 15) who = "GOLDEN";
        else if (!cur_.killer.empty()) who = cur_.killer;
        else if (!lastKiller_.empty()) who = lastKiller_;
        else if (prevPowerDown_) who = "FREDDY_DARK";
        else if (cur_.nightNumber >= 3) who = "FREDDY";

        if (lastKiller_.empty() && who != "UNKNOWN") {
            lastKiller_ = who;
        }
        if (who == "FOXY") {
            flags = lastFoxyFlags_ | cur_.foxyFlags;
        }
        deathLog_.add(who, cur_.nightNumber, std::max(0, cur_.hour), std::clamp(cur_.powerPercent, 0, 100), flags);
        pendingDeathLogged_ = true;
    }

    Priority prio = Priority::High;
    std::string msg;

    switch (f) {
    case 0:
        warningClicks_ = 0;
        if (!(steamRelaunchCount_ > 0 && prevFrame < 0)) {
            msg = tr(prefs_.lang, "night.frame.0");
        }
        if (bridge_ && !bridge_->isPractice() && pendingIntent_ != LaunchIntent::None) {
            autoActionAtMs_ = nowMs + 450;
            autoActionFrame_ = 0;
        }
        break;
    case 1:
        if (!bridge_ || bridge_->isPractice()) {
            msg = tr(prefs_.lang, "night.frame.1_back");
            if (onExitToMenu_) {
                sayNight("frame", msg, Priority::High, nowMs, true);
                onExitToMenu_();
                return;
            }
            break;
        }
        if (pendingIntent_ != LaunchIntent::None) {
            msg = tr(prefs_.lang, "night.frame.1_launching");
            autoActionAtMs_ = nowMs + 350;
            autoActionFrame_ = 1;
        } else {
            msg = buildFrame1Prompt();
        }
        break;
    case 2:
        msg = trf(prefs_.lang, "night.frame.2", {{"night", std::to_string(cur_.nightNumber)}});
        break;
    case 3:
        pendingDeathLogged_ = false;
        pendingIntent_ = LaunchIntent::None;
        savedStartupIntent_ = LaunchIntent::None;
        pendingCustomAutoStart_ = false;
        reconnectDeadlineMs_ = 0;
        autoActionAtMs_ = 0;
        autoActionFrame_ = -1;
        lastEndedFrame_ = -1;
        contextLightHeld_ = false;
        contextLightSide_ = 0;
        lastKiller_.clear();
        lastFoxyFlags_ = 0;
        foxySilenceUntilMs_ = 0;
        prevViewing_ = -1;
        prevHour_ = cur_.hour;
        prevPower_ = cur_.powerPercent;
        prevPowerDown_ = cur_.powerDown;
        prevLeftDoor_ = cur_.leftDoor;
        prevRightDoor_ = cur_.rightDoor;
        prevLightLeft_ = cur_.lightLeft;
        prevLightRight_ = cur_.lightRight;
        prevControlRoomView_ = cur_.controlRoomView;
        prevCallActive_ = cur_.callActive;
        prevBlip_ = cur_.blip;
        prevFoxProgress_ = cur_.foxProgress;
        prevFoxyBangCount_ = cur_.foxyBangCount;
        lastTutorialStep_ = -1;
        tutorialSubPrompted3_ = false;
        tutorialSubPrompted4_ = false;
        tutorialSubPrompted5_ = false;
        prevGoldenOffice_ = cur_.goldenFreddyOffice;
        callMutedByUser_ = false;
        callSubtitlesActive_ = cur_.callActive &&
                               (!bridge_ || !bridge_->isTutorial()) &&
                               (cur_.nightNumber >= 1 && cur_.nightNumber <= 5);
        callStartMs_ = callSubtitlesActive_ ? nowMs : 0;
        callCueIndex_ = 0;
        pauseStartedMs_ = 0;
        autoPaused_ = false;
        sawOfficeForeground_ = bridge_ && !bridge_->isPractice() && bridge_->isGameForeground();
        awaySinceMs_ = 0;
        pendingDirectCam_ = -1;
        pendingDirectCamAtMs_ = 0;
        pendingCamReadyMs_ = 0;
        desiredCamIndex_ = -1;
        desiredCamUntilMs_ = 0;
        pendingMonitorDir_ = 0;
        pendingMonitorAtMs_ = 0;
        if (bridge_ && !bridge_->isPractice() && bridge_->isGameForeground()) {
            bridge_->sendLook(0);
            cur_.lookSide = 0;
            desiredLookSide_ = 0;
            desiredLookUntilMs_ = nowMs + 900;
            lastLookSide_ = 0;
        } else {
            desiredLookSide_ = cur_.lookSide;
            desiredLookUntilMs_ = 0;
            lastLookSide_ = cur_.lookSide;
        }
        announcedCallHintForNight_ = false;
        lastCallSubtitle_.clear();
        prevCamDesc_.clear();
        if (bridge_ && bridge_->isTutorial()) {
            msg = tutorialPromptForStep(bridge_->tutorialStep(), false);
            lastTutorialStep_ = bridge_->tutorialStep();
        } else {
            std::string muteKey = vkToDisplayName(prefs_.keys.muteCall, prefs_.lang);
            std::string helpKey = vkToDisplayName(prefs_.keys.help, prefs_.lang);
            if (cur_.nightNumber >= 7) {
                msg = tr(prefs_.lang, "night.frame.3_custom");
            } else {
                msg = trf(prefs_.lang, "night.frame.3_night", {{"night", std::to_string(cur_.nightNumber)}});
            }
            if (cur_.callActive) {
                msg += trf(prefs_.lang, "night.frame.3_mute_hint", {{"mute", muteKey}});
                announcedCallHintForNight_ = true;
            }
            msg += trf(prefs_.lang, "night.frame.3_help_hint", {{"help", helpKey}});
        }
        break;
    case 4: {
        prio = Priority::Critical;
        std::string k = !cur_.killer.empty() ? cur_.killer : lastKiller_;
        if (!k.empty()) {
            msg = trf(prefs_.lang, "night.frame.4_killer", {{"who", DeathLog::whoName(k, prefs_.lang)}});
        } else {
            msg = tr(prefs_.lang, "night.frame.4_generic");
        }
        break;
    }
    case 5:
        prio = Priority::Critical;
        msg = tr(prefs_.lang, "night.frame.5");
        break;
    case 6:
        prio = Priority::Critical;
        if (bridge_ && bridge_->isPractice()) {
            AudioCues::playWinChime(prefs_.cueVolume);
        }
        msg = tr(prefs_.lang, "night.frame.6");
        break;
    case 8:
        prio = Priority::Critical;
        msg = tr(prefs_.lang, "night.frame.8");
        break;
    case 9:
        msg = tr(prefs_.lang, "night.frame.9");
        break;
    case 10:
        msg = tr(prefs_.lang, "night.frame.10");
        break;
    case 11:
        msg = tr(prefs_.lang, "night.frame.11");
        break;
    case 12:
        if (bridge_ && !bridge_->isPractice() && pendingCustomAutoStart_) {
            msg = tr(prefs_.lang, "night.frame.1_launching");
            autoActionAtMs_ = nowMs + 550;
            autoActionFrame_ = 12;
        } else {
            msg = tr(prefs_.lang, "night.frame.12");
        }
        break;
    case 13:
        msg = tr(prefs_.lang, "night.frame.13");
        break;
    case 15:
        prio = Priority::Critical;
        msg = tr(prefs_.lang, "night.frame.15");
        break;
    default:
        break;
    }

    if (!msg.empty()) {
        sayNight("frame", msg, prio, nowMs, true);
    }
}

void NightController::handleDoorTransition(int prevState, int curState, int side, int64_t nowMs) {
    if (curState == prevState || !prefs_.narrDoors) return;
    bool practice = bridge_ && bridge_->isPractice();
    if (curState == 1 || (curState == 2 && prevState != 1)) {
        if (practice) AudioCues::playDoorSlam(side < 0, prefs_.cueVolume);
        sayNight("door", tr(prefs_.lang, "night.door.event_closed"), Priority::High, nowMs, true);
        input_.vibrate(nowMs, 35, side < 0 ? 0.6f : 0.1f, side > 0 ? 0.6f : 0.1f);
    } else if (curState == 4 || (curState == 0 && prevState != 4)) {
        if (practice) AudioCues::playDoorOpen(side < 0, prefs_.cueVolume);
        sayNight("door", tr(prefs_.lang, "night.door.event_open"), Priority::High, nowMs, true);
        input_.vibrate(nowMs, 25, side < 0 ? 0.35f : 0.1f, side > 0 ? 0.35f : 0.1f);
    }
}

void NightController::processOfficeTick(int64_t nowMs) {
    bool practice = bridge_ && bridge_->isPractice();

    bool justLostPower = (cur_.powerDown && !prevPowerDown_);
    if (justLostPower) {
        speech_.stop();
        if (practice) AudioCues::playPowerOut(prefs_.cueVolume);
        else AudioCues::playBoundaryBlip(prefs_.cueVolume);
        input_.vibrate(nowMs, 300, 0.9f, 0.9f);
        sayNight("power", tr(prefs_.lang, "night.power_out_event"), Priority::Critical, nowMs, true);
    }

    if (cur_.hour != prevHour_ && prefs_.narrPower) {
        std::string h = formatHour(cur_.hour);
        sayNight("time", trf(prefs_.lang, "night.hour_announce", {{"hour", h}}), Priority::High, nowMs, false);
    }

    if (!justLostPower && cur_.powerPercent != prevPower_ && cur_.powerPercent < prevPower_ && prefs_.narrPower) {
        if ((cur_.powerPercent % 10 == 0) || cur_.powerPercent <= 5) {
            Priority p = (cur_.powerPercent <= 10) ? Priority::High : Priority::Normal;
            sayNight("power",
                     trf(prefs_.lang, "night.power_percent", {{"power", std::to_string(cur_.powerPercent)}}),
                     p, nowMs, false);
        }
    }

    if (!justLostPower) {
        handleDoorTransition(prevLeftDoor_, cur_.leftDoor, -1, nowMs);
        handleDoorTransition(prevRightDoor_, cur_.rightDoor, 1, nowMs);
    }

    if (!justLostPower && prefs_.narrDoors) {
        if (cur_.lightLeft && (!prevLightLeft_ || cur_.controlRoomView != prevControlRoomView_)) {
            if (practice) {
                AudioCues::playLightBuzz(true, prefs_.cueVolume);
                if (cur_.controlRoomView == 1) AudioCues::playThreatSting(true, prefs_.cueVolume);
            }
            Priority p = (cur_.controlRoomView == 1) ? Priority::Critical : Priority::High;
            sayNight("light", describeLight(-1), p, nowMs, true);
            if (cur_.controlRoomView == 1) input_.vibrate(nowMs, 180, 0.9f, 0.1f);
        }
        if (cur_.lightRight && (!prevLightRight_ || cur_.controlRoomView != prevControlRoomView_)) {
            if (practice) {
                AudioCues::playLightBuzz(false, prefs_.cueVolume);
                if (cur_.controlRoomView == 3) AudioCues::playThreatSting(false, prefs_.cueVolume);
            }
            Priority p = (cur_.controlRoomView == 3) ? Priority::Critical : Priority::High;
            sayNight("light", describeLight(1), p, nowMs, true);
            if (cur_.controlRoomView == 3) input_.vibrate(nowMs, 180, 0.1f, 0.9f);
        }
        if (!cur_.lightLeft && !cur_.lightRight && (prevLightLeft_ || prevLightRight_) && prefs_.detail >= 2) {
            sayNight("light", tr(prefs_.lang, "night.light.off"), Priority::Low, nowMs, false);
        }
    }

    if (cur_.viewing != prevViewing_) {
        if ((pendingMonitorDir_ > 0 && cur_.viewing > 0) ||
            (pendingMonitorDir_ < 0 && cur_.viewing == 0)) {
            pendingMonitorDir_ = 0;
            pendingMonitorAtMs_ = 0;
        }
        if (cur_.viewing > 0 && prevViewing_ <= 0) {
            if (practice) AudioCues::playMonitorFlip(true, prefs_.cueVolume);
            std::string desc = describeCamera(cur_.viewing, false);
            if (prefs_.narrCameras) {
                sayNight("cam", desc, Priority::High, nowMs, true);
            }
            prevCamDesc_ = desc;
            int idx = viewingToCamIndex(cur_.viewing);
            if (idx >= 0) {
                lastCamIndex_ = idx;
                if (idx == desiredCamIndex_) {
                    desiredCamIndex_ = -1;
                    desiredCamUntilMs_ = 0;
                }
            }
        } else if (cur_.viewing == 0 && prevViewing_ > 0) {
            if (practice) AudioCues::playMonitorFlip(false, prefs_.cueVolume);
            prevCamDesc_.clear();
            desiredCamIndex_ = -1;
            desiredCamUntilMs_ = 0;
            desiredLookSide_ = cur_.lookSide;
            desiredLookUntilMs_ = 0;
            std::string where = tr(prefs_.lang,
                                   cur_.lookSide < 0 ? "night.where_left"
                                                     : (cur_.lookSide > 0 ? "night.where_right" : "night.where_center"));
            sayNight("cam", trf(prefs_.lang, "night.monitor_down", {{"where", where}}), Priority::High, nowMs, true);
        } else if (cur_.viewing > 0 && prefs_.narrCameras) {
            if (practice) AudioCues::playCameraSwitch(prefs_.cueVolume);
            std::string desc = describeCamera(cur_.viewing, false);
            prevCamDesc_ = desc;
            int idx = viewingToCamIndex(cur_.viewing);
            if (idx >= 0) {
                lastCamIndex_ = idx;
                if (idx == desiredCamIndex_) {
                    desiredCamIndex_ = -1;
                    desiredCamUntilMs_ = 0;
                }
            }
            sayNight("cam", desc, Priority::High, nowMs, true);
        }
    } else if (cur_.viewing > 0 && prefs_.narrCameras) {
        std::string desc = describeCamera(cur_.viewing, false);
        if (desc != prevCamDesc_) {
            prevCamDesc_ = desc;
            sayNight("cam", desc, Priority::Normal, nowMs, false);
        }
    }

    if (pendingMonitorDir_ != 0 && (nowMs - pendingMonitorAtMs_) >= 2200) {
        bool wasOpening = (pendingMonitorDir_ > 0);
        pendingMonitorDir_ = 0;
        pendingMonitorAtMs_ = 0;
        sayNight("cam",
                 tr(prefs_.lang, wasOpening ? "night.monitor_open_fail" : "night.monitor_close_fail"),
                 Priority::High, nowMs, true);
    }

    if (pendingDirectCam_ >= 0) {
        if (cur_.viewing > 0) {
            if (cur_.viewing == camIndexToViewing(pendingDirectCam_)) {
                pendingDirectCam_ = -1;
                pendingCamReadyMs_ = 0;
            } else if (pendingCamReadyMs_ == 0) {
                pendingCamReadyMs_ = nowMs + 160;
            } else if (nowMs >= pendingCamReadyMs_) {
                bridge_->sendSelectCamera(pendingDirectCam_);
                lastCamIndex_ = pendingDirectCam_;
                pendingDirectCam_ = -1;
                pendingCamReadyMs_ = 0;
            }
        } else if ((nowMs - pendingDirectCamAtMs_) > 2500) {
            pendingDirectCam_ = -1;
            pendingCamReadyMs_ = 0;
            sayNight("cam", tr(prefs_.lang, "night.monitor_open_fail"), Priority::High, nowMs, true);
        }
    }

    if (cur_.viewing > 0 && cur_.blip && !prevBlip_ && prefs_.narrEvents && prefs_.detail >= 2) {
        sayNight("blip", tr(prefs_.lang, "night.interference"), Priority::Low, nowMs, false);
    }

    if (cur_.callActive && !prevCallActive_) {
        if (!callSubtitlesActive_ && !callMutedByUser_ &&
            (!bridge_ || !bridge_->isTutorial()) &&
            cur_.nightNumber >= 1 && cur_.nightNumber <= 5) {
            callSubtitlesActive_ = true;
            callStartMs_ = nowMs;
            callCueIndex_ = 0;
            lastCallSubtitle_.clear();
        }
        if (prefs_.narrEvents && !announcedCallHintForNight_) {
            std::string muteKey = vkToDisplayName(prefs_.keys.muteCall, prefs_.lang);
            sayNight("call", trf(prefs_.lang, "night.call_incoming", {{"mute", muteKey}}), Priority::Normal, nowMs, false);
        }
    }

    if (callSubtitlesActive_ && !callMutedByUser_ && prefs_.callSubtitles &&
        !cur_.powerDown && !isFoxySprintSilencing(nowMs)) {
        const auto& cues = callSubtitlesForNight(cur_.nightNumber);
        if (callCueIndex_ < cues.size()) {
            int64_t elapsed = nowMs - callStartMs_;
            int64_t dueAt = cues[callCueIndex_].offsetMs;
            if (elapsed >= dueAt) {
                bool overdue = (elapsed - dueAt) > 4000;
                bool speakingNow = speech_.isSpeaking(nowMs);
                bool criticalActive = speakingNow && (speech_.lastPriority() == Priority::Critical);
                if (!criticalActive && (!speakingNow || overdue)) {
                    std::string cap = callCueText(cur_.nightNumber, callCueIndex_, prefs_.lang);
                    if (speech_.say("subtitle", cap, Priority::Normal, nowMs, overdue)) {
                        lastAnnouncement_ = cap;
                        lastCallSubtitle_ = cap;
                        callCueIndex_++;
                        if (callCueIndex_ >= cues.size()) {
                            callSubtitlesActive_ = false;
                        }
                    }
                }
            }
        } else {
            callSubtitlesActive_ = false;
        }
    }

    if (cur_.goldenFreddyOffice && !prevGoldenOffice_) {
        speech_.stop();
        input_.vibrate(nowMs, 350, 1.0f, 1.0f);
        sayNight("golden", tr(prefs_.lang, "night.golden_alert"), Priority::Critical, nowMs, true);
    }

    if (cur_.foxProgress == 4 && prevFoxProgress_ != 4 && prevFoxProgress_ >= 0) {
        speech_.stop();
        foxySilenceUntilMs_ = nowMs + 2600;
        AudioCues::playFoxyBeeps(3, prefs_.cueVolume);
        input_.vibrate(nowMs, 520, 0.95f, 0.1f);
        lastAnnouncement_ = tr(prefs_.lang, "night.foxy_beeps_log");
    } else if (cur_.foxProgress != 4 && prevFoxProgress_ == 4) {
        foxySilenceUntilMs_ = 0;
    }

    if (cur_.foxyBangCount > prevFoxyBangCount_) {
        if (practice) AudioCues::playFoxyBang(prefs_.cueVolume);
        input_.vibrate(nowMs, 260, 0.95f, 0.25f);
        sayNight("foxy", tr(prefs_.lang, "night.foxy_bang"), Priority::High, nowMs, true);
    }

    if (cur_.foxProgress == 5 && prevFoxProgress_ != 5) {
        lastFoxyFlags_ = (cur_.viewing > 0 ? 1 : 0) | (prevFoxProgress_ == 3 ? 2 : 0);
        lastKiller_ = "FOXY";
    }
    if (cur_.controlRoomView == 2) {
        lastKiller_ = !cur_.killer.empty() ? cur_.killer : "BONNIE";
    } else if (cur_.controlRoomView == 4) {
        lastKiller_ = !cur_.killer.empty() ? cur_.killer : "CHICA";
    }
    if (cur_.goldenFreddyOffice) {
        lastKiller_ = "GOLDEN";
    }

    prevViewing_ = cur_.viewing;
    prevHour_ = cur_.hour;
    prevPower_ = cur_.powerPercent;
    prevPowerDown_ = cur_.powerDown;
    prevLeftDoor_ = cur_.leftDoor;
    prevRightDoor_ = cur_.rightDoor;
    prevLightLeft_ = cur_.lightLeft;
    prevLightRight_ = cur_.lightRight;
    prevControlRoomView_ = cur_.controlRoomView;
    prevCallActive_ = cur_.callActive;
    prevBlip_ = cur_.blip;
    prevFoxProgress_ = cur_.foxProgress;
    prevFoxyBangCount_ = cur_.foxyBangCount;
    prevGoldenOffice_ = cur_.goldenFreddyOffice;
    lastLookSide_ = cur_.lookSide;
}

void NightController::tick(int64_t nowMs) {
    if (!bridge_) return;
    if (paused_) {
        bridge_->tick(nowMs);
        // If the player Alt+Tabs back to the paused game window, bring them to our accessible Pause Menu.
        if (!bridge_->isPractice() && nowMs >= nextAppFocusMs_ && bridge_->isGameForeground()) {
            nextAppFocusMs_ = nowMs + 600;
            if (onFocusAppWindow_) onFocusAppWindow_();
            if (autoPaused_) {
                autoPaused_ = false;
                speech_.say("pause", tr(prefs_.lang, "night.pause.enter"), Priority::High, nowMs, true);
            }
        }
        return;
    }
    bridge_->tick(nowMs);

    NightSnapshot snap;
    if (!bridge_->isPractice()) {
        auto handleLiveDisconnect = [&]() -> bool {
            if (everConnected_) {
                bool cleanExitCode = !bridge_->hasLastProcessExitCode() ||
                                     (bridge_->lastProcessExitCode() == 0);
                bool earlyStartupExit = (steamRelaunchCount_ < 2) &&
                                        (cur_.frame <= 0) &&
                                        (firstConnectAtMs_ > 0 && (nowMs - firstConnectAtMs_) <= 12000) &&
                                        cleanExitCode;
                if (earlyStartupExit) {
                    // Official Steam builds launched directly call SteamAPI_RestartAppIfNecessary(319510)
                    // right after Frame 0's ~2.45s fade-in and exit cleanly with code 0 while Steam spawns
                    // the real game PID. Enter a 25s automatic re-attach window instead of aborting.
                    ++steamRelaunchCount_;
                    everConnected_ = false;
                    firstConnectAtMs_ = 0;
                    reconnectDeadlineMs_ = nowMs + 25000;
                    if (savedStartupIntent_ != LaunchIntent::None) {
                        pendingIntent_ = savedStartupIntent_;
                    }
                    prevFrame_ = -1;
                    cur_ = NightSnapshot{};
                    autoActionAtMs_ = 0;
                    autoActionFrame_ = -1;
                    warningClicks_ = 0;
                    activeHookPid_ = 0;
                    input_.setHookTargetPid(0);
                    nextRetryAttachMs_ = nowMs + 250;
                    return true;
                }
                speech_.say("status", tr(prefs_.lang, "night.game_closed"), Priority::High, nowMs, true);
                auto exitCb = onExitToMenu_;
                stop();
                if (exitCb) exitCb();
                return true;
            }
            int64_t deadline = (reconnectDeadlineMs_ > 0) ? reconnectDeadlineMs_ : (waitStartMs_ + 35000);
            if (waitStartMs_ > 0 && nowMs >= deadline) {
                const char* errKey = (steamRelaunchCount_ > 0) ? "night.game_closed" : "bridge.launch_failed";
                speech_.say("status", tr(prefs_.lang, errKey), Priority::High, nowMs, true);
                auto exitCb = onExitToMenu_;
                stop();
                if (exitCb) exitCb();
                return true;
            }
            return false;
        };

        if (!bridge_->isConnected()) {
            if (handleLiveDisconnect()) return;
            if (nowMs < nextRetryAttachMs_) return;
            nextRetryAttachMs_ = nowMs + 250;
        }
        if (!bridge_->readSnapshot(snap, nowMs)) {
            if (!bridge_->isConnected()) {
                handleLiveDisconnect();
            }
            return;
        }

        bool firstConnect = !everConnected_;
        if (firstConnect) {
            everConnected_ = true;
            firstConnectAtMs_ = nowMs;
            reconnectDeadlineMs_ = 0;
        }
        uint32_t pid = bridge_->targetProcessId();
        if (pid != 0 && pid != activeHookPid_) {
            activeHookPid_ = pid;
            input_.setHookTargetPid(activeHookPid_);
        }
        cur_ = snap;
        if (firstConnect) {
            bridge_->focusGameWindow();
            if (onHideAppWindow_) onHideAppWindow_();
        }
        if (cur_.lookSide == desiredLookSide_) {
            desiredLookUntilMs_ = 0;
        } else if (nowMs < desiredLookUntilMs_) {
            cur_.lookSide = desiredLookSide_;
        }
        if (firstConnect && prevFrame_ == -1 && cur_.frame < 0) {
            sayNight("status", tr(prefs_.lang, "night.connected"), Priority::High, nowMs, true);
        }
    } else {
        if (!bridge_->readSnapshot(snap, nowMs)) return;
        cur_ = snap;
        if (cur_.lookSide == desiredLookSide_) {
            desiredLookUntilMs_ = 0;
        } else if (nowMs < desiredLookUntilMs_) {
            cur_.lookSide = desiredLookSide_;
        }
    }

    if (cur_.frame != prevFrame_) {
        int oldF = prevFrame_;
        prevFrame_ = cur_.frame;
        announceFrameChange(oldF, nowMs);
        return;
    }

    if (autoActionAtMs_ > 0 && nowMs >= autoActionAtMs_ && cur_.frame == autoActionFrame_) {
        autoActionAtMs_ = 0;
        if (cur_.frame == 0 && pendingIntent_ != LaunchIntent::None) {
            bridge_->sendClickContinue();
            // Warning screen ignores clicks during initial fade-in; keep retrying gently while still on Frame 0.
            if (++warningClicks_ < 8) {
                autoActionAtMs_ = nowMs + 600;
            }
        } else if (cur_.frame == 1 && pendingIntent_ != LaunchIntent::None) {
            LaunchIntent toLaunch = pendingIntent_;
            pendingIntent_ = LaunchIntent::None;
            bridge_->sendTitleOption(toLaunch);
        } else if (cur_.frame == 12 && pendingCustomAutoStart_) {
            pendingCustomAutoStart_ = false;
            if (hasCustomAi_) {
                bridge_->setCustomNightLevels(customAi_[0], customAi_[1], customAi_[2], customAi_[3]);
            }
            bridge_->sendCustomNightStart();
        }
    }

    if (cur_.frame == 3) {
        processOfficeTick(nowMs);
        processTutorialTick(nowMs);

        if (!bridge_->isPractice()) {
            if (bridge_->isGameForeground()) {
                sawOfficeForeground_ = true;
                awaySinceMs_ = 0;
            } else if (sawOfficeForeground_) {
                if (awaySinceMs_ == 0) {
                    awaySinceMs_ = nowMs;
                } else if (nowMs - awaySinceMs_ >= 150) {
                    autoPause(nowMs);
                }
            }
        }
    }
}

void NightController::autoPause(int64_t nowMs) {
    if (cur_.frame == 3 && !paused_) {
        togglePause(true, nowMs, /*automatic=*/true);
    }
}

void NightController::onAppWindowActivated(int64_t nowMs) {
    if (!paused_ || !autoPaused_) return;
    autoPaused_ = false;
    speech_.say("pause", tr(prefs_.lang, "night.pause.enter"), Priority::High, nowMs, true);
}

void NightController::togglePause(bool paused, int64_t nowMs, bool automatic) {
    if (!bridge_ || paused_ == paused) return;
    paused_ = paused;
    pauseFocus_ = 0;
    autoPaused_ = paused && automatic;
    awaySinceMs_ = 0;

    if (paused_) {
        pauseStartedMs_ = nowMs;
        if (contextLightHeld_) {
            bridge_->sendSetLight(contextLightSide_, false);
            contextLightHeld_ = false;
        }
        input_.setMode(InputMode::PauseMenu);
        if (!bridge_->isPractice()) {
            uint32_t pid = bridge_->targetProcessId();
            if (pid != 0) input_.setHookTargetPid(pid);
        }
        nextAppFocusMs_ = nowMs + 600;
        bridge_->setPaused(true);
        if (automatic) {
            if (onShowAppWindowQuietly_) onShowAppWindowQuietly_();
        } else {
            if (onFocusAppWindow_) onFocusAppWindow_();
            speech_.say("pause", tr(prefs_.lang, "night.pause.enter"), Priority::High, nowMs, true);
        }
    } else {
        if (pauseStartedMs_ > 0) {
            int64_t pausedDur = nowMs - pauseStartedMs_;
            if (callStartMs_ > 0) callStartMs_ += pausedDur;
            if (firstConnectAtMs_ > 0) firstConnectAtMs_ += pausedDur;
            if (waitStartMs_ > 0) waitStartMs_ += pausedDur;
            if (reconnectDeadlineMs_ > 0) reconnectDeadlineMs_ += pausedDur;
            if (autoActionAtMs_ > 0) autoActionAtMs_ += pausedDur;
        }
        pauseStartedMs_ = 0;
        autoPaused_ = false;
        input_.setMode(InputMode::Night);
        if (!bridge_->isPractice()) {
            uint32_t pid = bridge_->targetProcessId();
            if (pid != 0) input_.setHookTargetPid(pid);
        }
        bridge_->setPaused(false);
        if (!bridge_->isPractice()) {
            bridge_->focusGameWindow();
            if (onHideAppWindow_) onHideAppWindow_();
        }
        if (cur_.frame == 3 && cur_.viewing > 0) {
            speech_.say("pause",
                        trf(prefs_.lang, "night.pause.resume_cam", {{"cam", describeCamera(cur_.viewing, false)}}),
                        Priority::High, nowMs, true);
        } else {
            speech_.say("pause", tr(prefs_.lang, "night.pause.resume"), Priority::High, nowMs, true);
        }
    }
}

void NightController::announcePauseFocus(int64_t nowMs) {
    if (!paused_) return;
    std::string itemText;
    if (pauseFocus_ == 0) itemText = tr(prefs_.lang, "night.pause.item_0");
    else if (pauseFocus_ == 1) itemText = tr(prefs_.lang, "night.pause.item_1");
    else if (pauseFocus_ == 2) itemText = tr(prefs_.lang, "night.pause.item_2");
    else if (pauseFocus_ == 3) {
        itemText = trf(prefs_.lang, "night.pause.item_3", {
            {"state", tr(prefs_.lang, prefs_.callSubtitles ? "menu.yn.on" : "menu.yn.off")}
        });
    } else if (pauseFocus_ == 4) {
        const char* dk = (prefs_.detail == 0) ? "menu.detail.minimal"
                       : (prefs_.detail == 1) ? "menu.detail.normal"
                                              : "menu.detail.full";
        itemText = trf(prefs_.lang, "night.pause.item_4", {{"detail", tr(prefs_.lang, dk)}});
    } else if (pauseFocus_ == 5) {
        itemText = tr(prefs_.lang, "menu.options.language") + ": "
                 + LocaleManager::instance().displayName(prefs_.lang);
    } else if (pauseFocus_ == 6) itemText = tr(prefs_.lang, "night.pause.item_5");
    else if (pauseFocus_ == 7) itemText = tr(prefs_.lang, "night.pause.item_6");
    else itemText = tr(prefs_.lang, "night.pause.item_7");
    speech_.say("pause", itemText, Priority::High, nowMs, true);
}

void NightController::handlePauseAction(Action action, int64_t nowMs) {
    static constexpr int kPauseItems = 9;
    switch (action) {
    case Action::Up:
        if (pauseFocus_ > 0) pauseFocus_--;
        AudioCues::playMenuBlip(prefs_.cueVolume);
        break;
    case Action::Down:
        if (pauseFocus_ < kPauseItems - 1) pauseFocus_++;
        AudioCues::playMenuBlip(prefs_.cueVolume);
        break;
    case Action::Left:
    case Action::Right:
        if (pauseFocus_ == 3) {
            prefs_.callSubtitles = !prefs_.callSubtitles;
            if (onSavePrefs_) onSavePrefs_();
            AudioCues::playMenuBlip(prefs_.cueVolume);
        } else if (pauseFocus_ == 4) {
            int d = (action == Action::Right) ? 1 : -1;
            prefs_.detail = (prefs_.detail + d + 3) % 3;
            if (onSavePrefs_) onSavePrefs_();
            AudioCues::playMenuBlip(prefs_.cueVolume);
        } else if (pauseFocus_ == 5) {
            int d = (action == Action::Right) ? 1 : -1;
            prefs_.lang = LocaleManager::instance().nextLocale(prefs_.lang, d);
            if (onSavePrefs_) onSavePrefs_();
            AudioCues::playMenuBlip(prefs_.cueVolume);
        } else {
            AudioCues::playBoundaryBlip(prefs_.cueVolume);
        }
        break;
    case Action::Back:
    case Action::Pause:
        togglePause(false, nowMs);
        return;
    case Action::Help:
        speakQuickNightControls(nowMs);
        return;
    case Action::Silence:
        speech_.stop();
        return;
    case Action::Confirm:
        AudioCues::playMenuBlip(prefs_.cueVolume);
        if (pauseFocus_ == 0) {
            togglePause(false, nowMs);
        } else if (pauseFocus_ == 1) {
            speech_.say("pause", formatSummary() + " " + describeScene(true), Priority::High, nowMs, true);
        } else if (pauseFocus_ == 2) {
            speech_.say("pause", callFullTranscript(cur_.nightNumber, prefs_.lang), Priority::High, nowMs, true);
        } else if (pauseFocus_ == 3) {
            prefs_.callSubtitles = !prefs_.callSubtitles;
            if (onSavePrefs_) onSavePrefs_();
            break;
        } else if (pauseFocus_ == 4) {
            prefs_.detail = (prefs_.detail + 1) % 3;
            if (onSavePrefs_) onSavePrefs_();
            break;
        } else if (pauseFocus_ == 5) {
            if (onOpenPauseLang_) {
                onOpenPauseLang_();
                return;
            }
            prefs_.lang = LocaleManager::instance().nextLocale(prefs_.lang, 1);
            if (onSavePrefs_) onSavePrefs_();
            break;
        } else if (pauseFocus_ == 6) {
            speakQuickNightControls(nowMs);
        } else if (pauseFocus_ == 7) {
            if (onOpenPauseHelp_) onOpenPauseHelp_();
        } else {
            if (bridge_) bridge_->returnToMenu();
            stop();
            speech_.say("menu", tr(prefs_.lang, "night.frame.1_back"), Priority::High, nowMs, true);
            if (onExitToMenu_) onExitToMenu_();
        }
        return;
    case Action::Repeat:
        break;
    default:
        return;
    }

    announcePauseFocus(nowMs);
}

void NightController::handleLookStep(int delta, int64_t nowMs) {
    if (!bridge_) return;
    int baseSide = (nowMs < desiredLookUntilMs_) ? desiredLookSide_ : cur_.lookSide;
    int targetSide = std::clamp(baseSide + delta, -1, 1);
    if (targetSide == baseSide) {
        const char* k = targetSide < 0 ? "night.look.already_left"
                      : targetSide > 0 ? "night.look.already_right"
                                       : "night.look.already_center";
        sayNight("look", tr(prefs_.lang, k), Priority::Normal, nowMs, true);
        return;
    }
    desiredLookSide_ = targetSide;
    desiredLookUntilMs_ = nowMs + 900;
    handleLookAction(targetSide, nowMs);
}

void NightController::handleLookAction(int targetSide, int64_t nowMs) {
    if (!bridge_) return;
    if (cur_.lookSide == targetSide) {
        const char* k = targetSide < 0 ? "night.look.already_left"
                      : targetSide > 0 ? "night.look.already_right"
                                       : "night.look.already_center";
        sayNight("look", tr(prefs_.lang, k), Priority::Normal, nowMs, true);
        return;
    }
    if (contextLightHeld_) {
        handleLight(contextLightSide_, false, nowMs);
        contextLightHeld_ = false;
    }
    bridge_->sendLook(targetSide);
    cur_.lookSide = targetSide;
    lastLookSide_ = targetSide;
    input_.vibrate(nowMs, 15, targetSide < 0 ? 0.35f : 0.1f, targetSide > 0 ? 0.35f : 0.1f);
    std::string msg;
    if (targetSide < 0) {
        msg = trf(prefs_.lang, prefs_.detail == 0 ? "night.look.left_min" : "night.look.left_full",
                  {{"door", describeDoor(cur_.leftDoor)}});
    } else if (targetSide > 0) {
        msg = trf(prefs_.lang, prefs_.detail == 0 ? "night.look.right_min" : "night.look.right_full",
                  {{"door", describeDoor(cur_.rightDoor)}});
    } else {
        msg = tr(prefs_.lang, "night.look.center");
    }
    sayNight("look", msg, Priority::High, nowMs, true);
}

void NightController::handleCameraStep(int delta, int64_t nowMs) {
    if (!bridge_) return;
    int idx = (desiredCamIndex_ >= 0 && nowMs < desiredCamUntilMs_)
        ? desiredCamIndex_
        : viewingToCamIndex(cur_.viewing);
    if (idx < 0) idx = lastCamIndex_;
    int next = (idx + delta + 11) % 11;
    desiredCamIndex_ = next;
    desiredCamUntilMs_ = nowMs + 1500;
    handleDirectCamera(next, nowMs);
}

void NightController::requestMonitorState(bool open, int64_t nowMs) {
    if (!bridge_) return;
    if (cur_.powerDown) {
        sayNight("cam", tr(prefs_.lang, "night.monitor_open_fail"), Priority::High, nowMs, true);
        return;
    }
    if (open && cur_.viewing > 0) {
        sayNight("cam", describeCamera(cur_.viewing, false), Priority::High, nowMs, true);
        return;
    }
    if (!open && cur_.viewing <= 0 && pendingDirectCam_ < 0 && pendingMonitorDir_ <= 0) {
        pendingDirectCam_ = -1;
        pendingCamReadyMs_ = 0;
        desiredCamIndex_ = -1;
        desiredCamUntilMs_ = 0;
        return;
    }
    int dir = open ? 1 : -1;
    if (pendingMonitorDir_ == dir && (nowMs - pendingMonitorAtMs_) < 550) {
        return;
    }
    if (!open) {
        pendingDirectCam_ = -1;
        pendingCamReadyMs_ = 0;
        desiredCamIndex_ = -1;
        desiredCamUntilMs_ = 0;
    } else if (contextLightHeld_) {
        handleLight(contextLightSide_, false, nowMs);
        contextLightHeld_ = false;
    }
    pendingMonitorDir_ = dir;
    pendingMonitorAtMs_ = nowMs;
    bridge_->sendSetMonitor(open);
}

void NightController::handleDirectCamera(int camIndex, int64_t nowMs) {
    if (!bridge_ || cur_.powerDown) {
        sayNight("cam", tr(prefs_.lang, "night.cam_switch_fail"), Priority::High, nowMs, true);
        return;
    }
    if (cur_.viewing <= 0) return;
    int targetViewing = camIndexToViewing(camIndex);
    if (cur_.viewing == targetViewing && (desiredCamIndex_ < 0 || nowMs >= desiredCamUntilMs_ || desiredCamIndex_ == camIndex)) {
        sayNight("cam", describeCamera(cur_.viewing, false), Priority::High, nowMs, true);
        return;
    }

    desiredCamIndex_ = camIndex;
    desiredCamUntilMs_ = nowMs + 1500;
    pendingDirectCam_ = -1;
    pendingCamReadyMs_ = 0;
    if (!bridge_->sendSelectCamera(camIndex)) {
        sayNight("cam", tr(prefs_.lang, "night.cam_switch_fail"), Priority::High, nowMs, true);
        return;
    }
    lastCamIndex_ = camIndex;
}

void NightController::handleContextDoor(int64_t nowMs) {
    if (cur_.lookSide == 0) {
        sayNight("door",
                 trf(prefs_.lang, "night.door.center_msg", {
                     { "leftDoor", describeDoor(cur_.leftDoor) },
                     { "rightDoor", describeDoor(cur_.rightDoor) },
                     { "left", vkToDisplayName(prefs_.keys.lookLeft, prefs_.lang) },
                     { "right", vkToDisplayName(prefs_.keys.lookRight, prefs_.lang) },
                 }),
                 Priority::Normal, nowMs, true);
        return;
    }
    handleDoor(cur_.lookSide, nowMs);
}

void NightController::speakQuickNightControls(int64_t nowMs) {
    const auto& k = prefs_.keys;
    std::string msg = trf(prefs_.lang, "night.quick_controls", {
        { "left",       vkToDisplayName(k.lookLeft, prefs_.lang) },
        { "right",      vkToDisplayName(k.lookRight, prefs_.lang) },
        { "center",     vkToDisplayName(k.lookCenter, prefs_.lang) },
        { "monitor",    vkToDisplayName(k.toggleMonitor, prefs_.lang) },
        { "door",       vkToDisplayName(k.door, prefs_.lang) },
        { "light",      vkToDisplayName(k.light, prefs_.lang) },
        { "mute",       vkToDisplayName(k.muteCall, prefs_.lang) },
        { "time",       vkToDisplayName(k.queryTime, prefs_.lang) },
        { "power",      vkToDisplayName(k.queryPower, prefs_.lang) },
        { "status",     vkToDisplayName(k.queryStatus, prefs_.lang) },
        { "describe",   vkToDisplayName(k.describeScene, prefs_.lang) },
        { "transcript", vkToDisplayName(k.callTranscript, prefs_.lang) },
        { "hint",       vkToDisplayName(k.tacticalHint, prefs_.lang) },
        { "nose",       vkToDisplayName(k.honkNose, prefs_.lang) },
        { "repeat",     vkToDisplayName(k.repeat, prefs_.lang) },
        { "pause",      vkToDisplayName(k.pause, prefs_.lang) },
    });
    sayNight("help", msg, Priority::High, nowMs, true);
}

std::string NightController::buildTacticalHint() const {
    std::vector<std::pair<std::string, std::string>> args = {
        { "left",    vkToDisplayName(prefs_.keys.lookLeft, prefs_.lang) },
        { "right",   vkToDisplayName(prefs_.keys.lookRight, prefs_.lang) },
        { "monitor", vkToDisplayName(prefs_.keys.toggleMonitor, prefs_.lang) },
        { "door",    vkToDisplayName(prefs_.keys.door, prefs_.lang) },
        { "light",   vkToDisplayName(prefs_.keys.light, prefs_.lang) },
        { "usage",   std::to_string(cur_.usageBars) },
        { "power",   std::to_string(cur_.powerPercent) },
    };

    if (bridge_ && bridge_->isTutorial()) {
        int st = bridge_->tutorialStep();
        bool sub = (st == 3 && tutorialSubPrompted3_) || (st == 4 && tutorialSubPrompted4_);
        return tutorialPromptForStep(st, sub);
    }
    if (cur_.powerDown) return tr(prefs_.lang, "night.hint.power_out");
    if (cur_.goldenFreddyOffice) return trf(prefs_.lang, "night.hint.golden", args);
    if (cur_.foxProgress == 4) return trf(prefs_.lang, "night.hint.foxy_run", args);
    if (cur_.controlRoomView == 1) {
        return trf(prefs_.lang, cur_.leftDoor == 2 ? "night.hint.bonnie_closed" : "night.hint.bonnie_open", args);
    }
    if (cur_.controlRoomView == 3) {
        return trf(prefs_.lang, cur_.rightDoor == 2 ? "night.hint.chica_closed" : "night.hint.chica_open", args);
    }
    if (cur_.leftDoor == 2 || cur_.rightDoor == 2) return trf(prefs_.lang, "night.hint.door_closed", args);
    if (cur_.viewing > 0) return trf(prefs_.lang, "night.hint.monitor_open", args);
    if (cur_.foxProgress == 3) return trf(prefs_.lang, "night.hint.foxy_empty", args);
    return trf(prefs_.lang, "night.hint.calm", args);
}

std::string NightController::tutorialPromptForStep(int step, bool subPrompt) const {
    std::vector<std::pair<std::string, std::string>> args = {
        { "left",    vkToDisplayName(prefs_.keys.lookLeft, prefs_.lang) },
        { "right",   vkToDisplayName(prefs_.keys.lookRight, prefs_.lang) },
        { "monitor", vkToDisplayName(prefs_.keys.toggleMonitor, prefs_.lang) },
        { "door",    vkToDisplayName(prefs_.keys.door, prefs_.lang) },
        { "light",   vkToDisplayName(prefs_.keys.light, prefs_.lang) },
        { "hint",    vkToDisplayName(prefs_.keys.tacticalHint, prefs_.lang) },
        { "pause",   vkToDisplayName(prefs_.keys.pause, prefs_.lang) },
    };

    switch (step) {
    case 0: return trf(prefs_.lang, "night.tut.0", args);
    case 1: return trf(prefs_.lang, "night.tut.1", args);
    case 2: return trf(prefs_.lang, "night.tut.2", args);
    case 3: return trf(prefs_.lang, subPrompt ? "night.tut.3_sub" : "night.tut.3", args);
    case 4: return trf(prefs_.lang, subPrompt ? "night.tut.4_sub" : "night.tut.4", args);
    case 5: return trf(prefs_.lang, "night.tut.5", args);
    default: return trf(prefs_.lang, "night.tut.done", args);
    }
}

void NightController::processTutorialTick(int64_t nowMs) {
    if (!bridge_ || !bridge_->isTutorial()) return;
    int step = bridge_->tutorialStep();
    if (step != lastTutorialStep_) {
        lastTutorialStep_ = step;
        sayNight("tutorial", tutorialPromptForStep(step, false), Priority::High, nowMs, true);
        return;
    }
    if (step == 3 && !tutorialSubPrompted3_ && cur_.leftDoor == 0) {
        tutorialSubPrompted3_ = true;
        sayNight("tutorial", tutorialPromptForStep(3, true), Priority::High, nowMs, true);
        return;
    }
    if (step == 4 && !tutorialSubPrompted4_ && cur_.rightDoor == 2) {
        tutorialSubPrompted4_ = true;
        sayNight("tutorial", tutorialPromptForStep(4, true), Priority::High, nowMs, true);
        return;
    }
    if (step == 5 && prevTutorialFoxProgress_ == 4 && cur_.foxProgress == 3 && !tutorialSubPrompted5_) {
        tutorialSubPrompted5_ = true;
        sayNight("tutorial",
                 trf(prefs_.lang, "night.tut.5_retry", {
                     { "left", vkToDisplayName(prefs_.keys.lookLeft, prefs_.lang) },
                     { "door", vkToDisplayName(prefs_.keys.door, prefs_.lang) },
                 }),
                 Priority::High, nowMs, true);
    } else if (step == 5 && cur_.foxProgress == 4) {
        tutorialSubPrompted5_ = false;
    }
    prevTutorialFoxProgress_ = cur_.foxProgress;
}

void NightController::handleDoor(int side, int64_t nowMs) {
    if (!bridge_) return;
    if (cur_.viewing > 0) {
        sayNight("door", tr(prefs_.lang, "night.door.close_monitor"), Priority::High, nowMs, true);
        return;
    }
    if (cur_.lookSide != side) {
        sayNight("door", tr(prefs_.lang, "night.door.look_first"), Priority::High, nowMs, true);
        return;
    }
    if (cur_.powerDown || (side < 0 && !cur_.leftResponsive) || (side > 0 && !cur_.rightResponsive)) {
        sayNight("door", tr(prefs_.lang, side < 0 ? "night.door.left_unresp" : "night.door.right_unresp"),
                 Priority::High, nowMs, true);
        return;
    }
    bridge_->sendToggleDoor(side);
}

void NightController::handleLight(int side, bool on, int64_t nowMs) {
    if (!bridge_) return;
    if (on) {
        if (cur_.viewing > 0) {
            sayNight("light", tr(prefs_.lang, "night.light.close_monitor"), Priority::High, nowMs, true);
            return;
        }
        if (cur_.lookSide == 0 || side == 0) {
            sayNight("light", tr(prefs_.lang, "night.light.center_msg"), Priority::Normal, nowMs, true);
            return;
        }
        if (cur_.lookSide != side) {
            sayNight("light", tr(prefs_.lang, "night.light.look_first"), Priority::High, nowMs, true);
            return;
        }
        if (cur_.powerDown || (side < 0 && !cur_.leftResponsive) || (side > 0 && !cur_.rightResponsive)) {
            sayNight("light", tr(prefs_.lang, side < 0 ? "night.light.left_unresp" : "night.light.right_unresp"),
                     Priority::High, nowMs, true);
            return;
        }
    }
    bridge_->sendSetLight(side, on);
}

LaunchIntent NightController::safeRetryIntentForFrame1() const {
    if (sessionIntent_ == LaunchIntent::SixthNight) return LaunchIntent::SixthNight;
    if (sessionIntent_ == LaunchIntent::CustomNight) return LaunchIntent::CustomNight;
    return LaunchIntent::Continue;
}

std::string NightController::buildFrame1Prompt() const {
    if (lastEndedFrame_ == 9) return tr(prefs_.lang, "night.frame.1_win_5");
    if (lastEndedFrame_ == 11) return tr(prefs_.lang, "night.frame.1_win_6");
    if (lastEndedFrame_ == 13) return tr(prefs_.lang, "night.frame.1_win_7");
    if (sessionIntent_ == LaunchIntent::SixthNight) return tr(prefs_.lang, "night.frame.1_retry_6");
    if (sessionIntent_ == LaunchIntent::CustomNight) return tr(prefs_.lang, "night.frame.1_retry_7");
    SaveProgress sp = readFnafSaveFile();
    if (sp.exists) {
        return trf(prefs_.lang, "night.frame.1_continue_saved", {{"level", std::to_string(sp.level)}});
    }
    return tr(prefs_.lang, "night.frame.1_continue_generic");
}

void NightController::handleAction(Action action, int64_t nowMs) {
    if (!bridge_) return;

    if (paused_) {
        handlePauseAction(action, nowMs);
        return;
    }

    if (cur_.frame != 3) {
        if (action == Action::Help) {
            speakQuickNightControls(nowMs);
            return;
        }
        if (action == Action::Back && !bridge_->isPractice() && !everConnected_) {
            auto exitCb = onExitToMenu_;
            stop();
            if (exitCb) exitCb();
            return;
        }
        if (action == Action::Back && !bridge_->isPractice() &&
            (cur_.frame == 1 || cur_.frame == 4 || cur_.frame == 8 ||
             cur_.frame == 9 || cur_.frame == 11 || cur_.frame == 13)) {
            auto exitCb = onExitToMenu_;
            bridge_->returnToMenu();
            stop();
            if (exitCb) exitCb();
            return;
        }
        if (action == Action::Pause || action == Action::Back) {
            togglePause(true, nowMs);
            return;
        }
        if (action == Action::Silence) {
            speech_.stop();
            return;
        }
        if ((action == Action::Repeat || action == Action::DescribeScene) && !lastAnnouncement_.empty()) {
            sayNight("repeat", lastAnnouncement_, Priority::High, nowMs, true);
            return;
        }

        if (cur_.frame == 1 && !bridge_->isPractice()) {
            if (action == Action::ContextDoor || action == Action::Confirm) {
                pendingIntent_ = LaunchIntent::None;
                autoActionAtMs_ = 0;
                LaunchIntent retry = safeRetryIntentForFrame1();
                bridge_->sendTitleOption(retry);
                if (retry == LaunchIntent::SixthNight) {
                    sayNight("frame", tr(prefs_.lang, "night.frame.1_go_6"), Priority::High, nowMs, true);
                } else if (retry == LaunchIntent::CustomNight) {
                    sayNight("frame", tr(prefs_.lang, "night.frame.1_go_7"), Priority::High, nowMs, true);
                } else {
                    sayNight("frame", tr(prefs_.lang, "night.frame.1_go_continue"), Priority::High, nowMs, true);
                }
            } else if (action == Action::ToggleMonitor ||
                       action == Action::LookLeft ||
                       action == Action::LookRight ||
                       action == Action::LookCenter) {
                sayNight("frame", buildFrame1Prompt(), Priority::High, nowMs, true);
            }
            return;
        }

        if (cur_.frame == 12 && !bridge_->isPractice()) {
            if (action == Action::ContextDoor || action == Action::Confirm) {
                pendingCustomAutoStart_ = false;
                if (hasCustomAi_) {
                    bridge_->setCustomNightLevels(customAi_[0], customAi_[1], customAi_[2], customAi_[3]);
                }
                bridge_->sendCustomNightStart();
            }
            return;
        }

        if (action == Action::Confirm || action == Action::ContextDoor || action == Action::ToggleMonitor) {
            if (bridge_->isPractice() &&
                (cur_.frame == 1 || cur_.frame == 4 || cur_.frame == 5 || cur_.frame == 6 ||
                 cur_.frame == 9 || cur_.frame == 11 || cur_.frame == 13 || cur_.frame == 15)) {
                bridge_->returnToMenu();
                stop();
                if (onExitToMenu_) onExitToMenu_();
            } else {
                bridge_->sendClickContinue();
            }
        }
        return;
    }

    switch (action) {
    case Action::Help:
        speakQuickNightControls(nowMs);
        return;
    case Action::Back:
        if (cur_.viewing > 0 || pendingDirectCam_ >= 0 || pendingMonitorDir_ > 0) requestMonitorState(false, nowMs);
        else togglePause(true, nowMs);
        return;
    case Action::Pause:
        togglePause(true, nowMs);
        return;
    case Action::Silence:
        speech_.stop();
        return;
    case Action::Repeat:
        if (!lastAnnouncement_.empty()) sayNight("repeat", lastAnnouncement_, Priority::High, nowMs, true);
        return;
    case Action::QueryTime:
        sayNight("status", formatHour(cur_.hour) + ".", Priority::High, nowMs, true);
        return;
    case Action::QueryPower:
        sayNight("status", formatPowerStatus(), Priority::High, nowMs, true);
        return;
    case Action::QueryStatus:
        sayNight("status", formatSummary(), Priority::High, nowMs, true);
        return;
    case Action::DescribeScene:
        sayNight("describe", describeScene(true), Priority::High, nowMs, true);
        return;
    case Action::MuteCall:
        if (cur_.callActive) {
            bridge_->sendMuteCall();
            callMutedByUser_ = true;
            callSubtitlesActive_ = false;
            callStartMs_ = 0;
            callCueIndex_ = 0;
            if (!bridge_->isPractice() && !cur_.callMuteReady) {
                sayNight("call", tr(prefs_.lang, "night.call_muted_queued"), Priority::High, nowMs, true);
            } else {
                sayNight("call", tr(prefs_.lang, "night.call_hung_up"), Priority::High, nowMs, true);
            }
        } else if (callSubtitlesActive_) {
            callMutedByUser_ = true;
            callSubtitlesActive_ = false;
            callStartMs_ = 0;
            callCueIndex_ = 0;
            sayNight("call", tr(prefs_.lang, "night.call_subtitles_stopped"), Priority::High, nowMs, true);
        } else if (callMutedByUser_) {
            sayNight("call", tr(prefs_.lang, "night.call_already_muted"), Priority::Normal, nowMs, true);
        } else {
            sayNight("call", tr(prefs_.lang, "night.call_none"), Priority::Normal, nowMs, true);
        }
        return;
    case Action::CallTranscript:
        sayNight("subtitle", callFullTranscript(cur_.nightNumber, prefs_.lang), Priority::High, nowMs, true);
        return;
    case Action::TacticalHint:
        sayNight("hint", buildTacticalHint(), Priority::High, nowMs, true);
        return;
    case Action::HonkNose:
        if (cur_.viewing <= 0 && !cur_.powerDown) {
            bridge_->sendHonkNose();
            if (bridge_->isPractice()) {
                AudioCues::playNoseHonk(prefs_.cueVolume);
                sayNight("nose", tr(prefs_.lang, "night.honk"), Priority::Normal, nowMs, true);
            }
        }
        return;

    case Action::LookLeft:
        if (cur_.viewing > 0) handleCameraStep(-1, nowMs);
        else handleLookStep(-1, nowMs);
        return;
    case Action::LookRight:
        if (cur_.viewing > 0) handleCameraStep(1, nowMs);
        else handleLookStep(1, nowMs);
        return;
    case Action::LookCenter:
        if (cur_.viewing > 0) sayNight("cam", describeCamera(cur_.viewing, false), Priority::High, nowMs, true);
        else {
            desiredLookSide_ = 0;
            desiredLookUntilMs_ = nowMs + 900;
            handleLookAction(0, nowMs);
        }
        return;

    case Action::ToggleMonitor:
        requestMonitorState(cur_.viewing <= 0, nowMs);
        return;
    case Action::CloseMonitor:
        if (cur_.viewing > 0 || pendingDirectCam_ >= 0 || pendingMonitorDir_ > 0) {
            requestMonitorState(false, nowMs);
        } else {
            handleLookAction(0, nowMs);
        }
        return;
    case Action::CamPrev:
        handleCameraStep(-1, nowMs);
        return;
    case Action::CamNext:
        handleCameraStep(1, nowMs);
        return;
    case Action::CamRepeat:
        if (cur_.viewing > 0) sayNight("cam", describeCamera(cur_.viewing, false), Priority::High, nowMs, true);
        return;

    case Action::CamDirect1:  handleDirectCamera(0, nowMs); return;
    case Action::CamDirect2:  handleDirectCamera(1, nowMs); return;
    case Action::CamDirect3:  handleDirectCamera(2, nowMs); return;
    case Action::CamDirect4:  handleDirectCamera(3, nowMs); return;
    case Action::CamDirect5:  handleDirectCamera(4, nowMs); return;
    case Action::CamDirect6:  handleDirectCamera(5, nowMs); return;
    case Action::CamDirect7:  handleDirectCamera(6, nowMs); return;
    case Action::CamDirect8:  handleDirectCamera(7, nowMs); return;
    case Action::CamDirect9:  handleDirectCamera(8, nowMs); return;
    case Action::CamDirect10: handleDirectCamera(9, nowMs); return;
    case Action::CamDirect11: handleDirectCamera(10, nowMs); return;

    case Action::ContextDoor:
        if (cur_.viewing > 0) {
            sayNight("cam",
                     trf(prefs_.lang, "night.door.on_cam_msg", {
                         { "cam", describeCamera(cur_.viewing, false) },
                         { "monitor", vkToDisplayName(prefs_.keys.toggleMonitor, prefs_.lang) },
                     }),
                     Priority::High, nowMs, true);
        } else {
            handleContextDoor(nowMs);
        }
        return;
    case Action::DoorLeft:
        if (cur_.viewing > 0) handleCameraStep(-1, nowMs);
        else handleDoor(-1, nowMs);
        return;
    case Action::DoorRight:
        if (cur_.viewing > 0) handleCameraStep(1, nowMs);
        else handleDoor(1, nowMs);
        return;

    case Action::LightContextToggle:
        if (cur_.viewing > 0) {
            sayNight("light",
                     trf(prefs_.lang, "night.light.on_cam_msg", {
                         { "monitor", vkToDisplayName(prefs_.keys.toggleMonitor, prefs_.lang) },
                     }),
                     Priority::High, nowMs, true);
        } else if (cur_.lookSide == 0) {
            sayNight("light", tr(prefs_.lang, "night.light.center_msg"), Priority::Normal, nowMs, true);
        } else {
            bool currentlyOn = (cur_.lookSide < 0) ? cur_.lightLeft : cur_.lightRight;
            handleLight(cur_.lookSide, !currentlyOn, nowMs);
        }
        return;
    case Action::LightContextDown:
        if (cur_.viewing > 0) {
            sayNight("light",
                     trf(prefs_.lang, "night.light.on_cam_msg", {
                         { "monitor", vkToDisplayName(prefs_.keys.toggleMonitor, prefs_.lang) },
                     }),
                     Priority::High, nowMs, true);
        } else if (cur_.lookSide == 0) {
            sayNight("light", tr(prefs_.lang, "night.light.center_msg"), Priority::Normal, nowMs, true);
        } else {
            contextLightHeld_ = true;
            contextLightSide_ = cur_.lookSide;
            handleLight(cur_.lookSide, true, nowMs);
        }
        return;
    case Action::LightContextUp:
        if (contextLightHeld_) {
            handleLight(contextLightSide_, false, nowMs);
            contextLightHeld_ = false;
        }
        return;
    case Action::LightLeftToggle:
        handleLight(-1, !cur_.lightLeft, nowMs);
        return;
    case Action::LightRightToggle:
        handleLight(1, !cur_.lightRight, nowMs);
        return;
    case Action::LightLeftDown:
        handleLight(-1, true, nowMs);
        return;
    case Action::LightLeftUp:
        handleLight(-1, false, nowMs);
        return;
    case Action::LightRightDown:
        handleLight(1, true, nowMs);
        return;
    case Action::LightRightUp:
        handleLight(1, false, nowMs);
        return;

    default:
        return;
    }
}

std::string NightController::statusSummaryLines() const {
    std::string mode = tr(prefs_.lang, (bridge_ && bridge_->isPractice())
        ? "night.pause.mode_practice" : "night.pause.mode_live");
    if (paused_) {
        return mode + " — " + tr(prefs_.lang, "night.pause.paused_tag") + "\n\n" + pauseMenuText();
    }
    std::string s = mode + "\n";
    s += formatSummary() + "\n";
    if (cur_.viewing > 0) {
        s += describeCamera(cur_.viewing, false) + "\n";
    } else {
        std::string look = tr(prefs_.lang, cur_.lookSide < 0 ? "night.pause.view_left"
                                         : (cur_.lookSide > 0 ? "night.pause.view_right" : "night.pause.view_center"));
        s += trf(prefs_.lang, "night.pause.status_line", {
            { "look", look },
            { "leftDoor", describeDoor(cur_.leftDoor) },
            { "rightDoor", describeDoor(cur_.rightDoor) },
        }) + "\n";
    }
    if (!lastAnnouncement_.empty()) {
        s += "\n" + lastAnnouncement_;
    }
    return s;
}

std::string NightController::pauseMenuText() const {
    std::string subLine = trf(prefs_.lang, "night.pause.item_3", {
        {"state", tr(prefs_.lang, prefs_.callSubtitles ? "menu.yn.on" : "menu.yn.off")}
    });
    const char* dk = (prefs_.detail == 0) ? "menu.detail.minimal"
                   : (prefs_.detail == 1) ? "menu.detail.normal"
                                          : "menu.detail.full";
    std::string detLine = trf(prefs_.lang, "night.pause.item_4", {{"detail", tr(prefs_.lang, dk)}});
    std::string langLine = tr(prefs_.lang, "menu.options.language") + ": "
                         + LocaleManager::instance().displayName(prefs_.lang);

    std::string items[9] = {
        tr(prefs_.lang, "night.pause.item_0"),
        tr(prefs_.lang, "night.pause.item_1"),
        tr(prefs_.lang, "night.pause.item_2"),
        subLine,
        detLine,
        langLine,
        tr(prefs_.lang, "night.pause.item_5"),
        tr(prefs_.lang, "night.pause.item_6"),
        tr(prefs_.lang, "night.pause.item_7"),
    };
    std::string out;
    for (int i = 0; i < 9; ++i) {
        out += (i == pauseFocus_ ? ">> " : "   ");
        out += items[i];
        out += "\n";
    }
    return out;
}

std::string NightController::hintBar() const {
    return trf(prefs_.lang, "night.hint_bar", {
        { "left",    vkToDisplayName(prefs_.keys.lookLeft, prefs_.lang) },
        { "right",   vkToDisplayName(prefs_.keys.lookRight, prefs_.lang) },
        { "door",    vkToDisplayName(prefs_.keys.door, prefs_.lang) },
        { "light",   vkToDisplayName(prefs_.keys.light, prefs_.lang) },
        { "monitor", vkToDisplayName(prefs_.keys.toggleMonitor, prefs_.lang) },
        { "mute",    vkToDisplayName(prefs_.keys.muteCall, prefs_.lang) },
        { "pause",   vkToDisplayName(prefs_.keys.pause, prefs_.lang) },
    });
}

} // namespace fa
