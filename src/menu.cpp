#include "menu.h"
#include "audio.h"
#include "call_subtitles.h"
#include "i18n.h"
#include "locale.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <commdlg.h>
#include <shellapi.h>

#include <algorithm>
#include <cstdio>
#include <map>

namespace fa {

MenuController::MenuController(Prefs& prefs,
                               const std::string& prefsPath,
                               SpeechManager& speech,
                               SpeechBackend& backend,
                               InputManager& input,
                               IGameBridge& bridge,
                               DeathLog& deathLog,
                               std::function<void(int nightNumber, LaunchIntent intent)> onStartLiveNight,
                               std::function<void(int nightNumber)> onStartPracticeNight,
                               std::function<void()> onStartTutorial,
                               std::function<void()> onQuit)
    : prefs_(prefs),
      prefsPath_(prefsPath),
      speech_(speech),
      backend_(backend),
      input_(input),
      bridge_(bridge),
      deathLog_(deathLog),
      onStartLiveNight_(std::move(onStartLiveNight)),
      onStartPracticeNight_(std::move(onStartPracticeNight)),
      onStartTutorial_(std::move(onStartTutorial)),
      onQuit_(std::move(onQuit)) {}

void MenuController::savePrefs() {
    prefs_.save(prefsPath_);
    speech_.setEnabled(prefs_.readerEnabled);
    input_.setVibrationEnabled(prefs_.vibration);
}

std::string MenuController::yn(bool v) const {
    return tr(prefs_.lang, v ? "menu.yn.on" : "menu.yn.off");
}

std::string MenuController::detailName() const {
    if (prefs_.detail == 0) return tr(prefs_.lang, "menu.detail.minimal");
    if (prefs_.detail == 1) return tr(prefs_.lang, "menu.detail.normal");
    return tr(prefs_.lang, "menu.detail.full");
}

const MenuScreen* MenuController::currentScreen() const {
    return stack_.empty() ? nullptr : &stack_.back();
}

std::string MenuController::hintBar() const {
    return tr(prefs_.lang, "menu.hint_bar");
}

void MenuController::openMainMenu(int64_t t) {
    overlayOnClose_ = nullptr;
    stack_.clear();
    pushScreen(buildMainMenu(), t);
}

void MenuController::openHelpOverlay(int64_t t, std::function<void()> onClose) {
    overlayOnClose_ = std::move(onClose);
    stack_.clear();
    pushScreen(buildHelp(), t);
}

void MenuController::openLanguageOverlay(int64_t t, std::function<void()> onClose) {
    overlayOnClose_ = std::move(onClose);
    stack_.clear();
    pushScreen(buildLanguageMenu(), t);
}

void MenuController::rebuildMainInPlace() {
    if (stack_.empty()) return;
    int oldFocus = stack_[0].focus;
    stack_[0] = buildMainMenu();
    if (!stack_[0].items.empty()) {
        stack_[0].focus = std::clamp(oldFocus, 0, static_cast<int>(stack_[0].items.size()) - 1);
    }
}

MenuScreen MenuController::buildByKind(ScreenKind kind) {
    switch (kind) {
    case ScreenKind::Main:       return buildMainMenu();
    case ScreenKind::Options:    return buildOptions();
    case ScreenKind::Language:   return buildLanguageMenu();
    case ScreenKind::Voice:      return buildVoice();
    case ScreenKind::Sound:      return buildSound();
    case ScreenKind::Narration:  return buildNarration();
    case ScreenKind::Keybinds:   return buildKeybinds();
    case ScreenKind::Deaths:     return buildDeathHistory();
    case ScreenKind::System:     return buildSystemStatus();
    case ScreenKind::PiaCreator: return buildPiaBlindAudioGamer();
    case ScreenKind::VgStudio:   return buildVgStudio();
    default:                     return buildMainMenu();
    }
}

void MenuController::applyPendingRebuilds(int64_t t, bool speakAfter) {
    if (pendingRebuildMain_) {
        pendingRebuildMain_ = false;
        if (stack_.size() > 1) {
            rebuildMainInPlace();
        }
    }
    if (pendingRebuildTop_ && !stack_.empty()) {
        pendingRebuildTop_ = false;
        ScreenKind k = stack_.back().kind;
        int oldFocus = stack_.back().focus;
        if (k != ScreenKind::Other) {
            stack_.back() = buildByKind(k);
            if (!stack_.back().items.empty()) {
                stack_.back().focus = std::clamp(oldFocus, 0, static_cast<int>(stack_.back().items.size()) - 1);
            }
        }
        if (speakAfter) {
            std::string pfx = pendingSpeakPrefix_;
            pendingSpeakPrefix_.clear();
            speakFocus(t, pfx);
        }
    }
}

void MenuController::pushScreen(MenuScreen screen, int64_t t) {
    stack_.push_back(std::move(screen));
    MenuScreen& s = stack_.back();
    std::string prefix = s.title + ". ";
    if (!s.intro.empty()) prefix += s.intro + " ";
    speakFocus(t, prefix);
}

void MenuController::popScreen(int64_t t) {
    if (stack_.size() <= 1) {
        if (overlayOnClose_) {
            AudioCues::playMenuBlip(prefs_.cueVolume);
            input_.vibrate(t, 12, 0.25f, 0.25f);
            stack_.clear();
            auto cb = std::move(overlayOnClose_);
            overlayOnClose_ = nullptr;
            cb();
            return;
        }
        speech_.say("menu", tr(prefs_.lang, "menu.main_exit_reminder"), Priority::Normal, t, true);
        return;
    }
    AudioCues::playMenuBlip(prefs_.cueVolume);
    input_.vibrate(t, 12, 0.25f, 0.25f);
    stack_.pop_back();
    if (stack_.size() == 1) rebuildMainInPlace();
    speakFocus(t, stack_.back().title + ". ");
}

void MenuController::speakFocus(int64_t t, const std::string& prefix) {
    MenuScreen* s = stack_.empty() ? nullptr : &stack_.back();
    if (!s || s->items.empty()) return;
    s->focus = std::clamp(s->focus, 0, static_cast<int>(s->items.size()) - 1);
    std::string txt = prefix + s->items[static_cast<size_t>(s->focus)].label();
    speech_.say("menu", txt, Priority::High, t, true);
}

void MenuController::handleAction(Action action, int64_t t) {
    if (stack_.empty()) return;
    MenuScreen& s = stack_.back();
    int size = static_cast<int>(s.items.size());

    switch (action) {
    case Action::Up:
        if (s.focus <= 0) {
            AudioCues::playBoundaryBlip(prefs_.cueVolume);
            speakFocus(t, tr(prefs_.lang, "menu.top_of_list"));
            return;
        }
        s.focus--;
        AudioCues::playMenuBlip(prefs_.cueVolume);
        input_.vibrate(t, 12, 0.2f, 0.2f);
        speakFocus(t);
        return;

    case Action::Down:
        if (s.focus >= size - 1) {
            AudioCues::playBoundaryBlip(prefs_.cueVolume);
            speakFocus(t, tr(prefs_.lang, "menu.end_of_list"));
            return;
        }
        s.focus++;
        AudioCues::playMenuBlip(prefs_.cueVolume);
        input_.vibrate(t, 12, 0.2f, 0.2f);
        speakFocus(t);
        return;

    case Action::Left:
    case Action::Right: {
        if (size == 0) return;
        MenuItem& item = s.items[static_cast<size_t>(s.focus)];
        if (!item.onAdjust) {
            AudioCues::playBoundaryBlip(prefs_.cueVolume);
            speakFocus(t);
            return;
        }
        skipNextAdjustSpeak_ = false;
        auto adjustFn = item.onAdjust;
        adjustFn(action == Action::Right ? 1 : -1);
        AudioCues::playMenuBlip(prefs_.cueVolume);
        input_.vibrate(t, 12, 0.3f, 0.2f);
        bool didRebuildTop = pendingRebuildTop_;
        applyPendingRebuilds(t, !skipNextAdjustSpeak_);
        if (!didRebuildTop && !skipNextAdjustSpeak_) {
            speakFocus(t);
        }
        skipNextAdjustSpeak_ = false;
        return;
    }

    case Action::Confirm: {
        if (size == 0) return;
        MenuItem& item = s.items[static_cast<size_t>(s.focus)];
        if (item.onActivate) {
            AudioCues::playMenuBlip(prefs_.cueVolume);
            input_.vibrate(t, 25, 0.45f, 0.45f);
            auto activateFn = item.onActivate;
            activateFn();
            applyPendingRebuilds(t, true);
        } else if (item.onAdjust) {
            skipNextAdjustSpeak_ = false;
            auto adjustFn = item.onAdjust;
            adjustFn(1);
            AudioCues::playMenuBlip(prefs_.cueVolume);
            input_.vibrate(t, 12, 0.3f, 0.2f);
            bool didRebuildTop = pendingRebuildTop_;
            applyPendingRebuilds(t, !skipNextAdjustSpeak_);
            if (!didRebuildTop && !skipNextAdjustSpeak_) {
                speakFocus(t);
            }
            skipNextAdjustSpeak_ = false;
        } else {
            speakFocus(t);
        }
        return;
    }

    case Action::Back:
        if (capturingKeySlot_ >= 0) {
            capturingKeySlot_ = -1;
            input_.setKeyCaptureMode(false);
            speakFocus(t, tr(prefs_.lang, "menu.cancelled"));
            return;
        }
        popScreen(t);
        return;

    case Action::Repeat:
        speakFocus(t);
        return;

    case Action::Silence:
        speech_.stop();
        return;

    case Action::Help:
        pushScreen(buildHelp(), t);
        return;

    case Action::Pause:
        if (stack_.size() == 1) {
            pushScreen(buildOptions(), t);
        }
        return;

    default:
        return;
    }
}

MenuScreen MenuController::buildMainMenu() {
    SaveProgress save = bridge_.saveProgress();
    bool hasContinue = save.exists || prefs_.simulateUnlocks;
    bool hasNight6 = save.beatGame || prefs_.simulateUnlocks;
    bool hasCustom = save.beat6 || prefs_.simulateUnlocks;

    MenuScreen s;
    s.kind = ScreenKind::Main;
    s.title = tr(prefs_.lang, "menu.main.title");
    s.intro = "";

    if (hasContinue) {
        int lvl = prefs_.simulateUnlocks ? std::max(save.level, 3) : save.level;
        s.items.push_back(MenuItem{
            [this, lvl]() {
                return trf(prefs_.lang, "menu.main.continue", {{"level", std::to_string(lvl)}});
            },
            [this, lvl]() {
                if (!bridge_.isSteamGameInstalled() && !bridge_.isGameRunning()) {
                    speech_.say("status", tr(prefs_.lang, "menu.exe_not_found_pick"), Priority::High, nowMs(), true);
                    if (!promptSelectGameExe(nowMs())) return;
                }
                std::string st;
                bool ok = bridge_.launchSteamGame(lvl, false, 0, 0, 0, 0, st);
                lastStatus_ = st;
                speech_.say("status", st, Priority::High, nowMs(), true);
                if (ok && onStartLiveNight_) onStartLiveNight_(lvl, LaunchIntent::Continue);
            },
            nullptr, false
        });
    }

    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.main.new_game"); },
        [this]() {
            if (!bridge_.isSteamGameInstalled() && !bridge_.isGameRunning()) {
                speech_.say("status", tr(prefs_.lang, "menu.exe_not_found_pick"), Priority::High, nowMs(), true);
                if (!promptSelectGameExe(nowMs())) return;
            }
            std::string st;
            bool ok = bridge_.launchSteamGame(1, false, 0, 0, 0, 0, st);
            lastStatus_ = st;
            speech_.say("status", st, Priority::High, nowMs(), true);
            if (ok && onStartLiveNight_) onStartLiveNight_(1, LaunchIntent::NewGame);
        },
        nullptr, false
    });

    if (hasNight6) {
        s.items.push_back(MenuItem{
            [this]() { return tr(prefs_.lang, "menu.main.sixth_night"); },
            [this]() {
                if (!bridge_.isSteamGameInstalled() && !bridge_.isGameRunning()) {
                    speech_.say("status", tr(prefs_.lang, "menu.exe_not_found_pick"), Priority::High, nowMs(), true);
                    if (!promptSelectGameExe(nowMs())) return;
                }
                std::string st;
                bool ok = bridge_.launchSteamGame(6, false, 0, 0, 0, 0, st);
                lastStatus_ = st;
                speech_.say("status", st, Priority::High, nowMs(), true);
                if (ok && onStartLiveNight_) onStartLiveNight_(6, LaunchIntent::SixthNight);
            },
            nullptr, false
        });
    }

    if (hasCustom) {
        s.items.push_back(MenuItem{
            [this]() { return tr(prefs_.lang, "menu.main.custom_night"); },
            [this]() { pushScreen(buildCustomNight(), nowMs()); },
            nullptr, false
        });
    }

    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.main.tutorial"); },
        [this]() { if (onStartTutorial_) onStartTutorial_(); },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.main.practice"); },
        [this]() { if (onStartPracticeNight_) onStartPracticeNight_(1); },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.main.options"); },
        [this]() { pushScreen(buildOptions(), nowMs()); },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.main.help"); },
        [this]() { pushScreen(buildHelp(), nowMs()); },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.main.pia", "Pía BlindAudioGamer"); },
        [this]() { pushScreen(buildPiaBlindAudioGamer(), nowMs()); },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.main.exit"); },
        [this]() {
            speech_.say("exit", tr(prefs_.lang, "menu.main.exiting"), Priority::Critical, nowMs(), true);
            if (onQuit_) onQuit_();
        },
        nullptr, false
    });

    return s;
}

MenuScreen MenuController::buildCustomNight() {
    MenuScreen s;
    s.title = tr(prefs_.lang, "menu.custom.title");
    s.intro = tr(prefs_.lang, "menu.custom.intro");

    auto makeAiItem = [](const char* name, int* val) {
        return MenuItem{
            [name, val]() { return std::string(name) + ": " + std::to_string(*val); },
            nullptr,
            [val](int d) { *val = std::clamp(*val + d, 0, 20); },
            false
        };
    };

    s.items.push_back(makeAiItem("Freddy", &customFreddy));
    s.items.push_back(makeAiItem("Bonnie", &customBonnie));
    s.items.push_back(makeAiItem("Chica", &customChica));
    s.items.push_back(makeAiItem("Foxy", &customFoxy));

    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.custom.ready"); },
        [this]() {
            if (!bridge_.isSteamGameInstalled() && !bridge_.isGameRunning()) {
                speech_.say("status", tr(prefs_.lang, "menu.exe_not_found_pick"), Priority::High, nowMs(), true);
                if (!promptSelectGameExe(nowMs())) return;
            }
            std::string st;
            bool ok = bridge_.launchSteamGame(7, true, customFreddy, customBonnie, customChica, customFoxy, st);
            lastStatus_ = st;
            speech_.say("status", st, Priority::High, nowMs(), true);
            if (ok && onStartLiveNight_) onStartLiveNight_(7, LaunchIntent::CustomNight);
        },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.back"); },
        [this]() { popScreen(nowMs()); },
        nullptr, false
    });
    return s;
}

MenuScreen MenuController::buildOptions() {
    MenuScreen s;
    s.kind = ScreenKind::Options;
    s.title = tr(prefs_.lang, "menu.options.title");

    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.options.voice"); },
        [this]() { pushScreen(buildVoice(), nowMs()); },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.options.sound"); },
        [this]() { pushScreen(buildSound(), nowMs()); },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.options.narration"); },
        [this]() { pushScreen(buildNarration(), nowMs()); },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.options.keybinds"); },
        [this]() { pushScreen(buildKeybinds(), nowMs()); },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.options.controls"); },
        [this]() {
            pushScreen(buildTextPage(
                           tr(prefs_.lang, "menu.options.controls"),
                           I18nTexts::controls(prefs_.lang, prefs_.keys)),
                       nowMs());
        },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.options.deaths"); },
        [this]() { pushScreen(buildDeathHistory(), nowMs()); },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [this]() {
            return tr(prefs_.lang, "menu.options.language") + ": "
                 + LocaleManager::instance().displayName(prefs_.lang);
        },
        [this]() { pushScreen(buildLanguageMenu(), nowMs()); },
        [this](int d) {
            prefs_.lang = LocaleManager::instance().nextLocale(prefs_.lang, d);
            savePrefs();
            pendingRebuildTop_ = true;
            pendingRebuildMain_ = true;
            pendingSpeakPrefix_.clear();
        },
        false
    });

    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.options.system"); },
        [this]() { pushScreen(buildSystemStatus(), nowMs()); },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.options.reset"); },
        [this]() {
            prefs_.reset();
            savePrefs();
            input_.setKeyBindings(prefs_.keys);
            backend_.initWithMode(prefs_.voiceBackend);
            backend_.applySapiSettings(prefs_.sapiRate, prefs_.sapiVolume);
            pendingRebuildTop_ = true;
            pendingRebuildMain_ = true;
            pendingSpeakPrefix_ = tr(prefs_.lang, "menu.options.reset_done");
        },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.back"); },
        [this]() { popScreen(nowMs()); },
        nullptr, false
    });
    return s;
}

MenuScreen MenuController::buildLanguageMenu() {
    MenuScreen s;
    s.kind = ScreenKind::Language;
    s.title = tr(prefs_.lang, "menu.options.language");

    const auto& locs = LocaleManager::instance().locales();
    int initialFocus = 0;
    for (size_t i = 0; i < locs.size(); ++i) {
        if (locs[i].code == prefs_.lang) {
            initialFocus = static_cast<int>(i);
        }
        std::string code = locs[i].code;
        std::string labelStr = locs[i].displayLabel;
        s.items.push_back(MenuItem{
            [labelStr]() { return labelStr; },
            [this, code]() {
                MenuController* self = this;
                std::string chosen = code;
                self->prefs_.lang = chosen;
                self->savePrefs();
                if (self->overlayOnClose_) {
                    auto cb = std::move(self->overlayOnClose_);
                    self->overlayOnClose_ = nullptr;
                    self->stack_.clear();
                    cb();
                    return;
                }
                if (self->stack_.size() > 1) {
                    self->stack_.pop_back();
                    self->rebuildMainInPlace();
                    ScreenKind parentKind = self->stack_.back().kind;
                    int parentFocus = self->stack_.back().focus;
                    if (parentKind != ScreenKind::Other) {
                        self->stack_.back() = self->buildByKind(parentKind);
                        if (!self->stack_.back().items.empty()) {
                            self->stack_.back().focus = std::clamp(
                                parentFocus, 0, static_cast<int>(self->stack_.back().items.size()) - 1);
                        }
                    }
                    self->speakFocus(nowMs(), self->stack_.back().title + ". ");
                } else {
                    self->pendingRebuildTop_ = true;
                    self->pendingSpeakPrefix_.clear();
                }
            },
            nullptr,
            false
        });
    }

    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.back"); },
        [this]() { popScreen(nowMs()); },
        nullptr, false
    });
    s.focus = initialFocus;
    return s;
}

MenuScreen MenuController::buildVoice() {
    MenuScreen s;
    s.kind = ScreenKind::Voice;
    s.title = tr(prefs_.lang, "menu.voice.title");

    s.items.push_back(MenuItem{
        [this]() { return trf(prefs_.lang, "menu.voice.narrator", {{"state", yn(prefs_.readerEnabled)}}); },
        nullptr,
        [this](int) {
            if (prefs_.readerEnabled) {
                speech_.say("options", tr(prefs_.lang, "menu.voice.narrator_off"), Priority::High, nowMs(), true);
                prefs_.readerEnabled = false;
                savePrefs();
                skipNextAdjustSpeak_ = true;
            } else {
                prefs_.readerEnabled = true;
                savePrefs();
            }
        },
        false
    });

    s.items.push_back(MenuItem{
        [this]() {
            std::string mode = (prefs_.voiceBackend == 1)
                ? tr(prefs_.lang, "menu.voice.engine_sapi")
                : tr(prefs_.lang, "menu.voice.engine_auto");
            return trf(prefs_.lang, "menu.voice.engine", {{"mode", mode}});
        },
        nullptr,
        [this](int) {
            prefs_.voiceBackend = (prefs_.voiceBackend == 0) ? 1 : 0;
            savePrefs();
            backend_.initWithMode(prefs_.voiceBackend);
            backend_.applySapiSettings(prefs_.sapiRate, prefs_.sapiVolume);
        },
        false
    });

    s.items.push_back(MenuItem{
        [this]() {
            char buf[32];
            std::snprintf(buf, sizeof(buf), "%.1f", prefs_.sapiRate);
            bool usingNvda = (backend_.kind() == BackendKind::NvdaDirect || backend_.kind() == BackendKind::Tolk);
            return trf(prefs_.lang,
                       usingNvda ? "menu.voice.sapi_speed_nvda" : "menu.voice.sapi_speed",
                       {{"rate", buf}});
        },
        nullptr,
        [this](int d) {
            prefs_.sapiRate = std::clamp(prefs_.sapiRate + d * 0.1f, 0.5f, 2.5f);
            backend_.applySapiSettings(prefs_.sapiRate, prefs_.sapiVolume);
            savePrefs();
        },
        false
    });

    s.items.push_back(MenuItem{
        [this]() {
            int pct = static_cast<int>(prefs_.sapiVolume * 100.0f + 0.5f);
            return trf(prefs_.lang, "menu.voice.sapi_volume", {{"pct", std::to_string(pct)}});
        },
        nullptr,
        [this](int d) {
            prefs_.sapiVolume = std::clamp(prefs_.sapiVolume + d * 0.1f, 0.1f, 1.0f);
            backend_.applySapiSettings(prefs_.sapiRate, prefs_.sapiVolume);
            savePrefs();
        },
        false
    });

    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.voice.test"); },
        [this]() {
            std::string msg = trf(prefs_.lang, "menu.voice.test_msg", {{"backend", backend_.name()}});
            speech_.say("test", msg, Priority::High, nowMs(), true);
        },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.back"); },
        [this]() { popScreen(nowMs()); },
        nullptr, false
    });
    return s;
}

MenuScreen MenuController::buildSound() {
    MenuScreen s;
    s.kind = ScreenKind::Sound;
    s.title = tr(prefs_.lang, "menu.sound.title");

    s.items.push_back(MenuItem{
        [this]() {
            int pct = static_cast<int>(prefs_.cueVolume * 100.0f + 0.5f);
            return trf(prefs_.lang, "menu.sound.cue_volume", {{"pct", std::to_string(pct)}});
        },
        nullptr,
        [this](int d) {
            prefs_.cueVolume = std::clamp(prefs_.cueVolume + d * 0.1f, 0.0f, 1.0f);
            savePrefs();
        },
        false
    });

    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.sound.test_foxy"); },
        [this]() {
            speech_.stop();
            AudioCues::playFoxyBeeps(3, prefs_.cueVolume);
            input_.vibrate(nowMs(), 520, 0.9f, 0.1f);
            lastStatus_ = tr(prefs_.lang, "menu.sound.test_foxy_status");
        },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [this]() { return trf(prefs_.lang, "menu.sound.vibration", {{"state", yn(prefs_.vibration)}}); },
        nullptr,
        [this](int) {
            prefs_.vibration = !prefs_.vibration;
            savePrefs();
        },
        false
    });

    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.back"); },
        [this]() { popScreen(nowMs()); },
        nullptr, false
    });
    return s;
}

std::wstring MenuController::buildOpenFileFilterWide(const std::string& filterSpec) {
    static const char* kDefaultSpec = "Executables (*.exe)|*.exe|All files (*.*)|*.*";
    std::string spec = filterSpec;
    size_t pipes = 0;
    for (char c : spec) {
        if (c == '|') ++pipes;
    }
    if (spec.empty() || pipes == 0 || (pipes % 2) == 0) {
        spec = kDefaultSpec;
    }
    while (!spec.empty() && spec.back() == '|') {
        spec.pop_back();
    }
    std::wstring wide = utf8ToWidePath(spec);
    if (wide.empty()) {
        wide = L"Executables (*.exe)|*.exe|All files (*.*)|*.*";
    }
    for (wchar_t& ch : wide) {
        if (ch == L'|') ch = L'\0';
    }
    wide.push_back(L'\0');
    wide.push_back(L'\0');
    return wide;
}

bool MenuController::promptSelectGameExe(int64_t t) {
    std::vector<wchar_t> fileBuf(4096, L'\0');
    std::wstring filterW = buildOpenFileFilterWide(
        tr(prefs_.lang, "menu.exe_filter", "Executables (*.exe)|*.exe|All files (*.*)|*.*"));
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = GetForegroundWindow();
    ofn.lpstrFilter = filterW.c_str();
    ofn.lpstrFile = fileBuf.data();
    ofn.nMaxFile = static_cast<DWORD>(fileBuf.size());
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (GetOpenFileNameW(&ofn)) {
        int needed = WideCharToMultiByte(CP_UTF8, 0, fileBuf.data(), -1, nullptr, 0, nullptr, nullptr);
        if (needed > 1) {
            std::string chosen(static_cast<size_t>(needed - 1), '\0');
            WideCharToMultiByte(CP_UTF8, 0, fileBuf.data(), -1, chosen.data(), needed, nullptr, nullptr);
            prefs_.steamExePath = chosen;
            savePrefs();
            bridge_.refresh();
            pendingRebuildMain_ = true;
            pendingRebuildTop_ = true;
            std::string fname = SteamProcessBridge::extractFileName(chosen);
            pendingSpeakPrefix_ = trf(prefs_.lang, "menu.exe_selected", {{"name", fname}});
            lastStatus_ = pendingSpeakPrefix_;
            return true;
        }
    }
    speech_.say("status", tr(prefs_.lang, "menu.selection_cancelled"), Priority::High, t, true);
    return false;
}

MenuScreen MenuController::buildSystemStatus() {
    MenuScreen s;
    s.kind = ScreenKind::System;
    s.title = tr(prefs_.lang, "menu.system.title");

    s.items.push_back(MenuItem{
        [this]() {
            std::string gameState;
            if (!prefs_.steamExePath.empty() && bridge_.isSteamGameInstalled()) {
                gameState = trf(prefs_.lang, "menu.system.manual_path",
                                {{"name", SteamProcessBridge::extractFileName(bridge_.steamExePath())}});
            } else if (bridge_.isSteamGameInstalled()) {
                std::wstring exeDirW = getExecutableDirWide();
                std::string gameDir = bridge_.steamExePath();
                size_t gsl = gameDir.find_last_of("\\/");
                if (gsl != std::string::npos) gameDir = gameDir.substr(0, gsl);
                std::wstring gameDirW = utf8ToWidePath(gameDir);
                if (!exeDirW.empty() && !gameDirW.empty() && _wcsicmp(exeDirW.c_str(), gameDirW.c_str()) == 0) {
                    gameState = trf(prefs_.lang, "menu.system.found_local",
                                    {{"name", SteamProcessBridge::extractFileName(bridge_.steamExePath())}});
                } else {
                    gameState = tr(prefs_.lang, "menu.system.steam_found");
                }
            } else {
                gameState = tr(prefs_.lang, "menu.system.not_found");
            }
            std::string padState = tr(prefs_.lang,
                                      input_.isGamepadConnected() ? "menu.system.pad_connected" : "menu.system.pad_none");
            return trf(prefs_.lang, "menu.system.status_line", {
                { "game", gameState },
                { "pad", padState },
                { "backend", backend_.name() },
            });
        },
        [this]() { speakFocus(nowMs()); },
        nullptr, true
    });

    s.items.push_back(MenuItem{
        [this]() -> std::string {
            SaveProgress sp = bridge_.saveProgress();
            if (!sp.exists) return tr(prefs_.lang, "menu.system.save_none");
            return trf(prefs_.lang, "menu.system.save_night", {{"level", std::to_string(sp.level)}});
        },
        [this]() { speakFocus(nowMs()); },
        nullptr, true
    });

    s.items.push_back(MenuItem{
        [this]() { return trf(prefs_.lang, "menu.system.sim_unlocks", {{"state", yn(prefs_.simulateUnlocks)}}); },
        nullptr,
        [this](int) {
            prefs_.simulateUnlocks = !prefs_.simulateUnlocks;
            savePrefs();
            pendingRebuildMain_ = true;
        },
        false
    });

    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.system.pick_exe"); },
        [this]() { promptSelectGameExe(nowMs()); },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.system.reset_exe"); },
        [this]() {
            prefs_.steamExePath.clear();
            savePrefs();
            bridge_.refresh();
            pendingRebuildMain_ = true;
            pendingRebuildTop_ = true;
            pendingSpeakPrefix_ = tr(prefs_.lang,
                                     bridge_.isSteamGameInstalled() ? "menu.system.reset_exe_found"
                                                                    : "menu.system.reset_exe_missing");
            lastStatus_ = pendingSpeakPrefix_;
        },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.back"); },
        [this]() { popScreen(nowMs()); },
        nullptr, false
    });
    return s;
}

MenuScreen MenuController::buildPiaBlindAudioGamer() {
    MenuScreen s;
    s.kind = ScreenKind::PiaCreator;
    s.title = "Pía BlindAudioGamer";

    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.pia.intro"); },
        nullptr, nullptr, true
    });

    auto makePiaLink = [this](const char* labelKey, const char* openKey, const char* url) {
        return MenuItem{
            [this, labelKey]() { return tr(prefs_.lang, labelKey); },
            [this, openKey, url]() {
                HINSTANCE res = ShellExecuteA(nullptr, "open", url, nullptr, nullptr, SW_SHOWNORMAL);
                if (reinterpret_cast<intptr_t>(res) > 32) {
                    speech_.say("link", tr(prefs_.lang, openKey), Priority::High, nowMs(), true);
                } else {
                    speech_.say("link", tr(prefs_.lang, "menu.no_app_for_link"), Priority::High, nowMs(), true);
                }
            },
            nullptr, false
        };
    };

    s.items.push_back(makePiaLink("menu.pia.telegram", "menu.pia.telegram_open", "https://t.me/blindaudiogamer"));
    s.items.push_back(makePiaLink("menu.pia.paypal", "menu.pia.paypal_open", "https://paypal.me/blindaudiogamer"));
    s.items.push_back(makePiaLink("menu.pia.mercadopago", "menu.pia.mercadopago_open", "https://link.mercadopago.com.ar/piatecno"));

    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.pia.vg_thanks"); },
        [this]() { pushScreen(buildVgStudio(), nowMs()); },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.back"); },
        [this]() { popScreen(nowMs()); },
        nullptr, false
    });
    return s;
}

MenuScreen MenuController::buildVgStudio() {
    MenuScreen s;
    s.kind = ScreenKind::VgStudio;
    s.title = "VG Studio";

    s.items.push_back(MenuItem{ [this]() { return tr(prefs_.lang, "menu.vg.intro1"); }, nullptr, nullptr, true });
    s.items.push_back(MenuItem{ [this]() { return tr(prefs_.lang, "menu.vg.intro2"); }, nullptr, nullptr, true });
    s.items.push_back(MenuItem{ [this]() { return tr(prefs_.lang, "menu.vg.intro3"); }, nullptr, nullptr, true });

    auto makeLink = [this](const char* labelKey, const char* url) {
        return MenuItem{
            [this, labelKey]() { return tr(prefs_.lang, labelKey); },
            [this, labelKey, url]() {
                std::string lbl = tr(prefs_.lang, labelKey);
                HINSTANCE res = ShellExecuteA(nullptr, "open", url, nullptr, nullptr, SW_SHOWNORMAL);
                if (reinterpret_cast<intptr_t>(res) > 32) {
                    speech_.say("link", trf(prefs_.lang, "menu.opening_link", {{"label", lbl}}), Priority::High, nowMs(), true);
                } else {
                    speech_.say("link", tr(prefs_.lang, "menu.no_app_for_link"), Priority::High, nowMs(), true);
                }
            },
            nullptr, false
        };
    };

    s.items.push_back(makeLink("menu.vg.wa_channel", "https://whatsapp.com/channel/0029VbE4w17Bvvsmlt10dI3c"));
    s.items.push_back(makeLink("menu.vg.wa_group", "https://chat.whatsapp.com/EfnAsPN6GZ3AAXkZi44svJ"));
    s.items.push_back(makeLink("menu.vg.telegram", "https://t.me/VGStudio2"));
    s.items.push_back(makeLink("menu.vg.instagram", "https://www.instagram.com/vg.studio.acces"));
    s.items.push_back(makeLink("menu.vg.email", "mailto:vgstudio.acces@gmail.com"));

    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.vg.thanks"); },
        [this]() {
            pushScreen(buildTextPage(
                           tr(prefs_.lang, "menu.vg.thanks"),
                           I18nTexts::thanks(prefs_.lang)),
                       nowMs());
        },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.back"); },
        [this]() { popScreen(nowMs()); },
        nullptr, false
    });
    return s;
}

MenuScreen MenuController::buildDeathHistory() {
    MenuScreen s;
    s.kind = ScreenKind::Deaths;
    s.title = tr(prefs_.lang, "menu.deaths.title");
    auto list = deathLog_.entries();
    if (list.empty()) {
        s.items.push_back(MenuItem{
            [this]() { return tr(prefs_.lang, "menu.deaths.empty"); },
            nullptr, nullptr, true
        });
    } else {
        std::string lastLine = trf(prefs_.lang, "menu.deaths.last", {{"line", DeathLog::line(list[0], prefs_.lang)}});
        std::string lastCause = DeathLog::cause(list[0], prefs_.lang);
        s.items.push_back(MenuItem{
            [lastLine]() { return lastLine; },
            [this, lastCause, lastLine]() {
                speech_.say("death", lastCause.empty() ? lastLine : lastCause, Priority::High, nowMs(), true);
            },
            nullptr, false
        });

        std::map<std::string, int> counts;
        for (const auto& entry : list) counts[entry.who]++;
        std::string summary = trf(prefs_.lang, "menu.deaths.saved", {{"count", std::to_string(list.size())}});
        static const char* kOrder[7] = { "FOXY", "BONNIE", "CHICA", "FREDDY", "FREDDY_DARK", "GOLDEN", "UNKNOWN" };
        bool first = true;
        for (const char* code : kOrder) {
            auto it = counts.find(code);
            if (it == counts.end() || it->second <= 0) continue;
            if (!first) summary += ", ";
            summary += DeathLog::whoName(code, prefs_.lang) + ": " + std::to_string(it->second);
            first = false;
        }
        summary += ".";
        s.items.push_back(MenuItem{ [summary]() { return summary; }, nullptr, nullptr, true });

        s.items.push_back(MenuItem{
            [this]() { return tr(prefs_.lang, "menu.deaths.intro"); },
            nullptr, nullptr, true
        });

        for (const auto& entry : list) {
            std::string labelStr = DeathLog::line(entry, prefs_.lang);
            std::string causeStr = DeathLog::cause(entry, prefs_.lang);
            s.items.push_back(MenuItem{
                [labelStr]() { return labelStr; },
                [this, causeStr, labelStr]() {
                    speech_.say("death", causeStr.empty() ? labelStr : causeStr, Priority::High, nowMs(), true);
                },
                nullptr, false
            });
        }
        s.items.push_back(MenuItem{
            [this]() { return tr(prefs_.lang, "menu.deaths.clear"); },
            [this]() {
                deathLog_.clear();
                pendingRebuildTop_ = true;
                pendingSpeakPrefix_ = tr(prefs_.lang, "menu.deaths.cleared");
            },
            nullptr, false
        });
    }
    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.back"); },
        [this]() { popScreen(nowMs()); },
        nullptr, false
    });
    return s;
}

MenuScreen MenuController::buildNarration() {
    MenuScreen s;
    s.kind = ScreenKind::Narration;
    s.title = tr(prefs_.lang, "menu.narr.title");

    s.items.push_back(MenuItem{
        [this]() { return trf(prefs_.lang, "menu.narr.detail", {{"detail", detailName()}}); },
        nullptr,
        [this](int d) {
            prefs_.detail = (prefs_.detail + d + 3) % 3;
            savePrefs();
        },
        false
    });
    s.items.push_back(MenuItem{
        [this]() { return trf(prefs_.lang, "menu.narr.cameras", {{"state", yn(prefs_.narrCameras)}}); },
        nullptr, [this](int) { prefs_.narrCameras = !prefs_.narrCameras; savePrefs(); }, false
    });
    s.items.push_back(MenuItem{
        [this]() { return trf(prefs_.lang, "menu.narr.doors", {{"state", yn(prefs_.narrDoors)}}); },
        nullptr, [this](int) { prefs_.narrDoors = !prefs_.narrDoors; savePrefs(); }, false
    });
    s.items.push_back(MenuItem{
        [this]() { return trf(prefs_.lang, "menu.narr.power", {{"state", yn(prefs_.narrPower)}}); },
        nullptr, [this](int) { prefs_.narrPower = !prefs_.narrPower; savePrefs(); }, false
    });
    s.items.push_back(MenuItem{
        [this]() { return trf(prefs_.lang, "menu.narr.events", {{"state", yn(prefs_.narrEvents)}}); },
        nullptr, [this](int) { prefs_.narrEvents = !prefs_.narrEvents; savePrefs(); }, false
    });
    s.items.push_back(MenuItem{
        [this]() { return trf(prefs_.lang, "menu.narr.subtitles", {{"state", yn(prefs_.callSubtitles)}}); },
        nullptr, [this](int) { prefs_.callSubtitles = !prefs_.callSubtitles; savePrefs(); }, false
    });
    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.narr.critical"); },
        nullptr, nullptr, true
    });
    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.back"); },
        [this]() { popScreen(nowMs()); },
        nullptr, false
    });
    return s;
}

MenuScreen MenuController::buildKeybinds() {
    MenuScreen s;
    s.kind = ScreenKind::Keybinds;
    s.title = tr(prefs_.lang, "menu.keybinds.title");
    s.intro = tr(prefs_.lang, "menu.keybinds.intro");

    const auto& specs = keybindSpecs();
    for (size_t i = 0; i < specs.size(); ++i) {
        s.items.push_back(MenuItem{
            [this, i]() {
                const auto& sp = keybindSpecs()[i];
                return tr(prefs_.lang, sp.labelKey) + ": "
                       + vkToDisplayName(prefs_.keys.*(sp.field), prefs_.lang);
            },
            [this, i]() {
                const auto& sp = keybindSpecs()[i];
                capturingKeySlot_ = static_cast<int>(i);
                input_.setKeyCaptureMode(true);
                speech_.say("menu",
                            trf(prefs_.lang, "menu.keybinds.prompt", {{"label", tr(prefs_.lang, sp.labelKey)}}),
                            Priority::High, nowMs(), true);
            },
            nullptr, false
        });
    }

    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.keybinds.reset"); },
        [this]() {
            prefs_.keys.resetDefaults();
            savePrefs();
            input_.setKeyBindings(prefs_.keys);
            pendingRebuildTop_ = true;
            pendingSpeakPrefix_ = tr(prefs_.lang, "menu.keybinds.reset_done");
        },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.back"); },
        [this]() { popScreen(nowMs()); },
        nullptr, false
    });
    return s;
}

void MenuController::handleKeyCapture(uint32_t vk, int64_t t) {
    if (capturingKeySlot_ < 0) return;
    const auto& specs = keybindSpecs();
    if (capturingKeySlot_ >= static_cast<int>(specs.size())) {
        capturingKeySlot_ = -1;
        input_.setKeyCaptureMode(false);
        return;
    }

    if (vk == VK_ESCAPE) {
        capturingKeySlot_ = -1;
        input_.setKeyCaptureMode(false);
        AudioCues::playBoundaryBlip(prefs_.cueVolume);
        speakFocus(t, tr(prefs_.lang, "menu.cancelled"));
        return;
    }

    if (isReservedRebindVk(vk)) {
        AudioCues::playBoundaryBlip(prefs_.cueVolume);
        speech_.say("menu", tr(prefs_.lang, "menu.keybinds.reserved"), Priority::High, t, true);
        return;
    }

    int slot = capturingKeySlot_;
    capturingKeySlot_ = -1;
    input_.setKeyCaptureMode(false);

    uint32_t oldVk = prefs_.keys.*(specs[static_cast<size_t>(slot)].field);
    std::string swappedName;
    if (vk != oldVk) {
        for (size_t i = 0; i < specs.size(); ++i) {
            if (static_cast<int>(i) == slot) continue;
            if (prefs_.keys.*(specs[i].field) == vk) {
                prefs_.keys.*(specs[i].field) = oldVk;
                swappedName = tr(prefs_.lang, specs[i].labelKey);
                break;
            }
        }
        prefs_.keys.*(specs[static_cast<size_t>(slot)].field) = vk;
        savePrefs();
        input_.setKeyBindings(prefs_.keys);
    }

    AudioCues::playMenuBlip(prefs_.cueVolume);
    std::string newKeyName = vkToDisplayName(vk, prefs_.lang);
    std::string prefix;
    if (!swappedName.empty()) {
        std::string oldKeyName = vkToDisplayName(oldVk, prefs_.lang);
        prefix = trf(prefs_.lang, "menu.keybinds.swapped", {
            { "key", newKeyName },
            { "other", swappedName },
            { "oldKey", oldKeyName },
        });
    } else {
        prefix = trf(prefs_.lang, "menu.keybinds.assigned", {{"key", newKeyName}});
    }
    pendingRebuildTop_ = true;
    pendingSpeakPrefix_ = prefix;
    applyPendingRebuilds(t, true);
}

MenuScreen MenuController::buildHelp() {
    MenuScreen s;
    s.title = tr(prefs_.lang, "menu.help.title");

    auto subPage = [this](const char* titleKey, std::function<std::vector<std::string>(const std::string&)> getter) {
        return MenuItem{
            [this, titleKey]() { return tr(prefs_.lang, titleKey); },
            [this, titleKey, getter]() {
                pushScreen(buildTextPage(tr(prefs_.lang, titleKey), getter(prefs_.lang)), nowMs());
            },
            nullptr, false
        };
    };

    s.items.push_back(subPage("menu.help.about", I18nTexts::aboutGame));
    s.items.push_back(subPage("menu.help.how_to_play", I18nTexts::howToPlay));
    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.options.controls"); },
        [this]() {
            pushScreen(buildTextPage(
                           tr(prefs_.lang, "menu.options.controls"),
                           I18nTexts::controls(prefs_.lang, prefs_.keys)),
                       nowMs());
        },
        nullptr, false
    });
    s.items.push_back(subPage("menu.help.menus", I18nTexts::menusHelp));
    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.help.calls"); },
        [this]() { pushScreen(buildPhoneCallsHelp(), nowMs()); },
        nullptr, false
    });
    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.help.animatronics"); },
        [this]() { pushScreen(buildAnimatronics(), nowMs()); },
        nullptr, false
    });
    s.items.push_back(subPage("menu.help.sounds", I18nTexts::soundsAndAlerts));
    s.items.push_back(subPage("menu.help.tips", I18nTexts::tips));
    s.items.push_back(subPage("menu.help.thanks", I18nTexts::thanks));
    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.back"); },
        [this]() { popScreen(nowMs()); },
        nullptr, false
    });
    return s;
}

MenuScreen MenuController::buildPhoneCallsHelp() {
    MenuScreen s;
    s.title = tr(prefs_.lang, "menu.help.calls");
    for (int n = 1; n <= 5; ++n) {
        s.items.push_back(MenuItem{
            [this, n]() { return trf(prefs_.lang, "menu.help.call_night", {{"n", std::to_string(n)}}); },
            [this, n]() {
                std::string t = trf(prefs_.lang, "menu.help.call_night", {{"n", std::to_string(n)}});
                pushScreen(buildTextPage(t, callParagraphsForNight(n, prefs_.lang)), nowMs());
            },
            nullptr, false
        });
    }
    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.back"); },
        [this]() { popScreen(nowMs()); },
        nullptr, false
    });
    return s;
}

MenuScreen MenuController::buildAnimatronics() {
    MenuScreen s;
    s.title = tr(prefs_.lang, "menu.help.animatronics");
    auto add = [this, &s](const char* nameOrKey, bool isKey, std::function<std::vector<std::string>(const std::string&)> getter) {
        s.items.push_back(MenuItem{
            [this, nameOrKey, isKey]() { return isKey ? tr(prefs_.lang, nameOrKey) : std::string(nameOrKey); },
            [this, nameOrKey, isKey, getter]() {
                std::string title = isKey ? tr(prefs_.lang, nameOrKey) : std::string(nameOrKey);
                pushScreen(buildTextPage(title, getter(prefs_.lang)), nowMs());
            },
            nullptr, false
        });
    };
    add("Freddy", false, I18nTexts::animatronicFreddy);
    add("Bonnie", false, I18nTexts::animatronicBonnie);
    add("Chica", false, I18nTexts::animatronicChica);
    add("Foxy", false, I18nTexts::animatronicFoxy);
    add("menu.anim.golden", true, I18nTexts::animatronicGolden);
    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.back"); },
        [this]() { popScreen(nowMs()); },
        nullptr, false
    });
    return s;
}

MenuScreen MenuController::buildTextPage(const std::string& title, const std::vector<std::string>& lines) {
    MenuScreen s;
    s.title = title;
    for (const auto& l : lines) {
        s.items.push_back(MenuItem{
            [l]() { return l; },
            nullptr,
            nullptr,
            true
        });
    }
    s.items.push_back(MenuItem{
        [this]() { return tr(prefs_.lang, "menu.back"); },
        [this]() { popScreen(nowMs()); },
        nullptr, false
    });
    return s;
}

} // namespace fa
