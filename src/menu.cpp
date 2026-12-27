#include "menu.h"
#include "audio.h"
#include "call_subtitles.h"
#include "i18n.h"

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
    if (prefs_.english) return v ? "on" : "off";
    return v ? "activado" : "desactivado";
}

std::string MenuController::detailName() const {
    if (prefs_.english) {
        if (prefs_.detail == 0) return "minimal";
        if (prefs_.detail == 1) return "normal";
        return "full";
    }
    if (prefs_.detail == 0) return "mínimo";
    if (prefs_.detail == 1) return "normal";
    return "completo";
}

const MenuScreen* MenuController::currentScreen() const {
    return stack_.empty() ? nullptr : &stack_.back();
}

std::string MenuController::hintBar() const {
    if (prefs_.english) {
        return "Up/Down: move   Left/Right: change   Enter/A: select   Esc/B: back   R: repeat   Ctrl: silence";
    }
    return "Arriba/Abajo: mover   Izq/Der: cambiar   Enter/A: aceptar   Esc/B: volver   R: repetir   Ctrl: callar";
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
    case ScreenKind::Main:      return buildMainMenu();
    case ScreenKind::Options:   return buildOptions();
    case ScreenKind::Voice:     return buildVoice();
    case ScreenKind::Sound:     return buildSound();
    case ScreenKind::Narration: return buildNarration();
    case ScreenKind::Keybinds:  return buildKeybinds();
    case ScreenKind::Deaths:    return buildDeathHistory();
    case ScreenKind::System:     return buildSystemStatus();
    case ScreenKind::PiaCreator: return buildPiaBlindAudioGamer();
    case ScreenKind::VgStudio:   return buildVgStudio();
    default:                    return buildMainMenu();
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
        // On main menu, confirm exiting via Back only speaks reminder to prevent accidental quit.
        speech_.say("menu",
                    I18nTexts::t(prefs_.english,
                                 "Estás en el menú principal. Elige Salir para cerrar.",
                                 "You are on the main menu. Choose Exit to close."),
                    Priority::Normal, t, true);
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
            speakFocus(t, I18nTexts::t(prefs_.english, "Principio de la lista. ", "Top of list. "));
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
            speakFocus(t, I18nTexts::t(prefs_.english, "Fin de la lista. ", "End of list. "));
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
        item.onAdjust(action == Action::Right ? 1 : -1);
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
            item.onActivate();
            applyPendingRebuilds(t, true);
        } else if (item.onAdjust) {
            skipNextAdjustSpeak_ = false;
            item.onAdjust(1);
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
            speakFocus(t, I18nTexts::t(prefs_.english, "Cancelado. ", "Cancelled. "));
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
        // On the main menu prototype, Pause opens Options for quick access.
        if (stack_.size() == 1) {
            pushScreen(buildOptions(), t);
        }
        return;

    default:
        return;
    }
}

MenuScreen MenuController::buildMainMenu() {
    bool en = prefs_.english;
    SaveProgress save = bridge_.saveProgress();
    bool hasContinue = save.exists || prefs_.simulateUnlocks;
    bool hasNight6 = save.beatGame || prefs_.simulateUnlocks;
    bool hasCustom = save.beat6 || prefs_.simulateUnlocks;

    MenuScreen s;
    s.kind = ScreenKind::Main;
    s.title = I18nTexts::t(en, "Five Nights at Freddys. Menú principal", "Five Nights at Freddys. Main menu");
    s.intro = "";

    if (hasContinue) {
        int lvl = prefs_.simulateUnlocks ? std::max(save.level, 3) : save.level;
        s.items.push_back(MenuItem{
            [en, lvl]() {
                return std::string(I18nTexts::t(en, "Continuar, noche ", "Continue, night ")) + std::to_string(lvl);
            },
        [this, lvl]() {
            if (!bridge_.isSteamGameInstalled() && !bridge_.isGameRunning()) {
                speech_.say("status",
                            I18nTexts::t(prefs_.english,
                                         "No se encontró Five Nights at Freddy's automáticamente. Elige el archivo ejecutable del juego.",
                                         "Five Nights at Freddy's was not found automatically. Choose the game executable file."),
                            Priority::High, nowMs(), true);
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
        [en]() { return I18nTexts::t(en, "Nueva partida", "New game"); },
        [this]() {
            if (!bridge_.isSteamGameInstalled() && !bridge_.isGameRunning()) {
                speech_.say("status",
                            I18nTexts::t(prefs_.english,
                                         "No se encontró Five Nights at Freddy's automáticamente. Elige el archivo ejecutable del juego.",
                                         "Five Nights at Freddy's was not found automatically. Choose the game executable file."),
                            Priority::High, nowMs(), true);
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
            [en]() { return I18nTexts::t(en, "Sexta noche", "Sixth night"); },
            [this]() {
                if (!bridge_.isSteamGameInstalled() && !bridge_.isGameRunning()) {
                    speech_.say("status",
                                I18nTexts::t(prefs_.english,
                                             "No se encontró Five Nights at Freddy's automáticamente. Elige el archivo ejecutable del juego.",
                                             "Five Nights at Freddy's was not found automatically. Choose the game executable file."),
                                Priority::High, nowMs(), true);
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
            [en]() { return I18nTexts::t(en, "Noche personalizada", "Custom night"); },
            [this]() { pushScreen(buildCustomNight(), nowMs()); },
            nullptr, false
        });
    }

    s.items.push_back(MenuItem{
        [en]() {
            return I18nTexts::t(en,
                                "Tutorial guiado paso a paso (aprende a jugar)",
                                "Guided step-by-step tutorial (learn to play)");
        },
        [this]() {
            if (onStartTutorial_) onStartTutorial_();
        },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [en]() {
            return I18nTexts::t(en,
                                "Práctica de oficina (simulador accesible)",
                                "Office practice (accessible simulator)");
        },
        [this]() {
            if (onStartPracticeNight_) onStartPracticeNight_(1);
        },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [en]() { return I18nTexts::t(en, "Opciones", "Options"); },
        [this]() { pushScreen(buildOptions(), nowMs()); },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [en]() { return I18nTexts::t(en, "Ayuda y tutoriales", "Help and tutorials"); },
        [this]() { pushScreen(buildHelp(), nowMs()); },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        []() { return "Pía BlindAudioGamer"; },
        [this]() { pushScreen(buildPiaBlindAudioGamer(), nowMs()); },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [en]() { return I18nTexts::t(en, "Salir", "Exit"); },
        [this]() {
            speech_.say("exit", I18nTexts::t(prefs_.english, "Saliendo del juego.", "Exiting the game."), Priority::Critical, nowMs(), true);
            if (onQuit_) onQuit_();
        },
        nullptr, false
    });

    return s;
}

MenuScreen MenuController::buildCustomNight() {
    bool en = prefs_.english;
    MenuScreen s;
    s.title = I18nTexts::t(en, "Noche personalizada", "Custom night");
    s.intro = I18nTexts::t(en,
                           "Arriba o abajo elige personaje; izquierda o derecha cambia el nivel de 0 a 20; Enter o A en Listo empieza.",
                           "Up or down chooses character; left or right changes level from 0 to 20; Enter or A on Ready starts.");

    auto makeAiItem = [this](const char* name, int* val) {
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
        [en]() { return I18nTexts::t(en, "Listo", "Ready"); },
        [this]() {
            if (!bridge_.isSteamGameInstalled() && !bridge_.isGameRunning()) {
                speech_.say("status",
                            I18nTexts::t(prefs_.english,
                                         "No se encontró Five Nights at Freddy's automáticamente. Elige el archivo ejecutable del juego.",
                                         "Five Nights at Freddy's was not found automatically. Choose the game executable file."),
                            Priority::High, nowMs(), true);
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
        [en]() { return I18nTexts::t(en, "Volver", "Back"); },
        [this]() { popScreen(nowMs()); },
        nullptr, false
    });
    return s;
}

MenuScreen MenuController::buildOptions() {
    bool en = prefs_.english;
    MenuScreen s;
    s.kind = ScreenKind::Options;
    s.title = I18nTexts::t(en, "Opciones", "Options");

    s.items.push_back(MenuItem{
        [this]() { return I18nTexts::t(prefs_.english, "Voz del narrador", "Narrator voice"); },
        [this]() { pushScreen(buildVoice(), nowMs()); },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [this]() { return I18nTexts::t(prefs_.english, "Sonido", "Sound"); },
        [this]() { pushScreen(buildSound(), nowMs()); },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [this]() { return I18nTexts::t(prefs_.english, "Narración", "Narration"); },
        [this]() { pushScreen(buildNarration(), nowMs()); },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [this]() { return I18nTexts::t(prefs_.english, "Configurar teclas", "Customize keys"); },
        [this]() { pushScreen(buildKeybinds(), nowMs()); },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [this]() { return I18nTexts::t(prefs_.english, "Controles de teclado y joystick", "Keyboard and gamepad controls"); },
        [this]() {
            pushScreen(buildTextPage(
                           I18nTexts::t(prefs_.english, "Controles de teclado y joystick", "Keyboard and gamepad controls"),
                           I18nTexts::controls(prefs_.english, prefs_.keys)),
                       nowMs());
        },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [this]() { return I18nTexts::t(prefs_.english, "Historial de muertes", "Death history"); },
        [this]() { pushScreen(buildDeathHistory(), nowMs()); },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [this]() { return prefs_.english ? "Language: English" : "Idioma: español"; },
        nullptr,
        [this](int) {
            prefs_.english = !prefs_.english;
            savePrefs();
            pendingRebuildTop_ = true;
            pendingRebuildMain_ = true;
            pendingSpeakPrefix_.clear();
        },
        false
    });

    s.items.push_back(MenuItem{
        [this]() { return I18nTexts::t(prefs_.english, "Estado del juego", "Game status"); },
        [this]() { pushScreen(buildSystemStatus(), nowMs()); },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [this]() { return I18nTexts::t(prefs_.english, "Restablecer todas las opciones", "Reset all options"); },
        [this]() {
            prefs_.reset();
            savePrefs();
            input_.setKeyBindings(prefs_.keys);
            backend_.initWithMode(prefs_.voiceBackend);
            backend_.applySapiSettings(prefs_.sapiRate, prefs_.sapiVolume);
            pendingRebuildTop_ = true;
            pendingRebuildMain_ = true;
            pendingSpeakPrefix_ = I18nTexts::t(
                prefs_.english,
                "Todas las opciones volvieron a sus valores iniciales. ",
                "All options were reset. ");
        },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [this]() { return I18nTexts::t(prefs_.english, "Volver", "Back"); },
        [this]() { popScreen(nowMs()); },
        nullptr, false
    });
    return s;
}

MenuScreen MenuController::buildVoice() {
    bool en = prefs_.english;
    MenuScreen s;
    s.kind = ScreenKind::Voice;
    s.title = I18nTexts::t(en, "Voz del narrador", "Narrator voice");

    s.items.push_back(MenuItem{
        [this]() {
            return std::string(I18nTexts::t(prefs_.english, "Narrador: ", "Narrator: ")) + yn(prefs_.readerEnabled);
        },
        nullptr,
        [this](int) {
            if (prefs_.readerEnabled) {
                // Announce OFF BEFORE silencing SpeechManager so NVDA reads the change.
                speech_.say("options",
                            I18nTexts::t(prefs_.english, "Narrador: desactivado.", "Narrator: off."),
                            Priority::High, nowMs(), true);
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
            const char* mode = (prefs_.voiceBackend == 1)
                ? "Windows SAPI 5"
                : I18nTexts::t(prefs_.english, "Automático (NVDA)", "Automatic (NVDA)");
            return std::string(I18nTexts::t(prefs_.english, "Motor de voz: ", "Voice engine: ")) + mode;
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
            if (usingNvda) {
                return std::string(I18nTexts::t(prefs_.english,
                                                "Velocidad SAPI: ",
                                                "SAPI speed: ")) + buf
                       + I18nTexts::t(prefs_.english,
                                      " (NVDA usa su propia velocidad)",
                                      " (NVDA uses its own speed)");
            }
            return std::string(I18nTexts::t(prefs_.english, "Velocidad de voz SAPI: ", "SAPI voice speed: ")) + buf;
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
            return std::string(I18nTexts::t(prefs_.english, "Volumen de voz SAPI: ", "SAPI voice volume: "))
                   + std::to_string(pct) + (prefs_.english ? " percent" : " por ciento");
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
        [this]() { return I18nTexts::t(prefs_.english, "Probar la voz", "Test the voice"); },
        [this]() {
            std::string msg = std::string(I18nTexts::t(
                prefs_.english,
                "Esta es la voz del narrador de Five Nights at Freddys Access. Motor activo: ",
                "This is the narrator voice of Five Nights at Freddys Access. Active backend: ")) + backend_.name();
            speech_.say("test", msg, Priority::High, nowMs(), true);
        },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [this]() { return I18nTexts::t(prefs_.english, "Volver", "Back"); },
        [this]() { popScreen(nowMs()); },
        nullptr, false
    });
    return s;
}

MenuScreen MenuController::buildSound() {
    bool en = prefs_.english;
    MenuScreen s;
    s.kind = ScreenKind::Sound;
    s.title = I18nTexts::t(en, "Sonido", "Sound");

    s.items.push_back(MenuItem{
        [this]() {
            int pct = static_cast<int>(prefs_.cueVolume * 100.0f + 0.5f);
            return std::string(I18nTexts::t(prefs_.english, "Volumen de avisos y práctica: ", "Sound cue and practice volume: "))
                   + std::to_string(pct) + (prefs_.english ? " percent" : " por ciento");
        },
        nullptr,
        [this](int d) {
            prefs_.cueVolume = std::clamp(prefs_.cueVolume + d * 0.1f, 0.0f, 1.0f);
            savePrefs();
        },
        false
    });

    s.items.push_back(MenuItem{
        [this]() {
            return I18nTexts::t(prefs_.english,
                                "Probar alerta de Foxy (tres pitidos a la izquierda)",
                                "Test Foxy alert (three left-ear beeps)");
        },
        [this]() {
            speech_.stop();
            AudioCues::playFoxyBeeps(3, prefs_.cueVolume);
            input_.vibrate(nowMs(), 520, 0.9f, 0.1f);
            lastStatus_ = I18nTexts::t(prefs_.english,
                                       "Alerta de Foxy reproducida a la izquierda.",
                                       "Foxy alert played on left channel.");
        },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [this]() {
            return std::string(I18nTexts::t(prefs_.english,
                                            "Vibración del joystick al reconocer acciones: ",
                                            "Gamepad vibration on actions: ")) + yn(prefs_.vibration);
        },
        nullptr,
        [this](int) {
            prefs_.vibration = !prefs_.vibration;
            savePrefs();
        },
        false
    });

    s.items.push_back(MenuItem{
        [this]() { return I18nTexts::t(prefs_.english, "Volver", "Back"); },
        [this]() { popScreen(nowMs()); },
        nullptr, false
    });
    return s;
}

bool MenuController::promptSelectGameExe(int64_t t) {
    wchar_t fileBuf[MAX_PATH] = {};
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = GetForegroundWindow();
    ofn.lpstrFilter = prefs_.english
        ? L"Executables (*.exe)\0*.exe\0All files (*.*)\0*.*\0"
        : L"Ejecutables (*.exe)\0*.exe\0Todos los archivos (*.*)\0*.*\0";
    ofn.lpstrFile = fileBuf;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (GetOpenFileNameW(&ofn)) {
        int needed = WideCharToMultiByte(CP_UTF8, 0, fileBuf, -1, nullptr, 0, nullptr, nullptr);
        if (needed > 1) {
            std::string chosen(static_cast<size_t>(needed - 1), '\0');
            WideCharToMultiByte(CP_UTF8, 0, fileBuf, -1, chosen.data(), needed, nullptr, nullptr);
            prefs_.steamExePath = chosen;
            savePrefs();
            bridge_.refresh();
            pendingRebuildMain_ = true;
            pendingRebuildTop_ = true;
            std::string fname = SteamProcessBridge::extractFileName(chosen);
            pendingSpeakPrefix_ = std::string(I18nTexts::t(
                prefs_.english, "Ejecutable configurado: ", "Executable set: ")) + fname + ". ";
            lastStatus_ = pendingSpeakPrefix_;
            return true;
        }
    }
    speech_.say("status",
                I18nTexts::t(prefs_.english, "Selección cancelada.", "Selection cancelled."),
                Priority::High, t, true);
    return false;
}

MenuScreen MenuController::buildSystemStatus() {
    bool en = prefs_.english;
    MenuScreen s;
    s.kind = ScreenKind::System;
    s.title = I18nTexts::t(en, "Estado del juego", "Game status");

    s.items.push_back(MenuItem{
        [this]() {
            std::string gameState;
            if (!prefs_.steamExePath.empty() && bridge_.isSteamGameInstalled()) {
                gameState = std::string(I18nTexts::t(prefs_.english, "Ruta manual configurada: ", "Configured manual path: "))
                          + SteamProcessBridge::extractFileName(bridge_.steamExePath());
            } else if (bridge_.isSteamGameInstalled()) {
                std::string exeDir;
                wchar_t modBuf[MAX_PATH] = {};
                DWORD len = GetModuleFileNameW(nullptr, modBuf, MAX_PATH);
                if (len > 0 && len < MAX_PATH) {
                    int n = WideCharToMultiByte(CP_UTF8, 0, modBuf, static_cast<int>(len), nullptr, 0, nullptr, nullptr);
                    if (n > 0) {
                        exeDir.resize(static_cast<size_t>(n));
                        WideCharToMultiByte(CP_UTF8, 0, modBuf, static_cast<int>(len), exeDir.data(), n, nullptr, nullptr);
                        size_t sl = exeDir.find_last_of("\\/");
                        if (sl != std::string::npos) exeDir = exeDir.substr(0, sl);
                    }
                }
                std::string gameDir = bridge_.steamExePath();
                size_t gsl = gameDir.find_last_of("\\/");
                if (gsl != std::string::npos) gameDir = gameDir.substr(0, gsl);
                if (!exeDir.empty() && !gameDir.empty() && _stricmp(exeDir.c_str(), gameDir.c_str()) == 0) {
                    gameState = std::string(I18nTexts::t(prefs_.english, "Detectado en esta carpeta: ", "Found in this folder: "))
                              + SteamProcessBridge::extractFileName(bridge_.steamExePath());
                } else {
                    gameState = I18nTexts::t(prefs_.english, "Steam detectado", "Steam found");
                }
            } else {
                gameState = I18nTexts::t(prefs_.english, "Juego no encontrado", "Game not found");
            }
            std::string padState = input_.isGamepadConnected()
                ? I18nTexts::t(prefs_.english, "joystick conectado", "gamepad connected")
                : I18nTexts::t(prefs_.english, "sin joystick", "no gamepad");
            return std::string(I18nTexts::t(prefs_.english, "Estado: ", "Status: "))
                   + gameState + ", " + padState + ", " + backend_.name();
        },
        [this]() { speakFocus(nowMs()); },
        nullptr, true
    });

    s.items.push_back(MenuItem{
        [this]() -> std::string {
            SaveProgress sp = bridge_.saveProgress();
            if (!sp.exists) {
                return I18nTexts::t(prefs_.english,
                                    "Progreso guardado: sin partida guardada.",
                                    "Saved progress: no saved game.");
            }
            return std::string(I18nTexts::t(prefs_.english,
                                            "Progreso guardado: noche ",
                                            "Saved progress: night ")) + std::to_string(sp.level);
        },
        [this]() { speakFocus(nowMs()); },
        nullptr, true
    });

    s.items.push_back(MenuItem{
        [this]() {
            return std::string(I18nTexts::t(prefs_.english,
                                            "Simular noches desbloqueadas en este menú: ",
                                            "Simulate unlocked nights in menu: ")) + yn(prefs_.simulateUnlocks);
        },
        nullptr,
        [this](int) {
            prefs_.simulateUnlocks = !prefs_.simulateUnlocks;
            savePrefs();
            pendingRebuildMain_ = true;
        },
        false
    });

    s.items.push_back(MenuItem{
        [this]() {
            return I18nTexts::t(prefs_.english,
                                "Elegir ejecutable del juego manualmente (.exe)",
                                "Choose game executable manually (.exe)");
        },
        [this]() {
            promptSelectGameExe(nowMs());
        },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [this]() {
            return I18nTexts::t(prefs_.english,
                                "Restablecer detección automática del juego",
                                "Reset automatic game detection");
        },
        [this]() {
            prefs_.steamExePath.clear();
            savePrefs();
            bridge_.refresh();
            pendingRebuildMain_ = true;
            pendingRebuildTop_ = true;
            pendingSpeakPrefix_ = bridge_.isSteamGameInstalled()
                ? I18nTexts::t(prefs_.english,
                               "Detección automática restablecida. Juego detectado automáticamente. ",
                               "Automatic detection reset. Game detected automatically. ")
                : I18nTexts::t(prefs_.english,
                               "Detección automática restablecida. No se encontró el juego automáticamente. ",
                               "Automatic detection reset. Game not found automatically. ");
            lastStatus_ = pendingSpeakPrefix_;
        },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [this]() { return I18nTexts::t(prefs_.english, "Volver", "Back"); },
        [this]() { popScreen(nowMs()); },
        nullptr, false
    });
    return s;
}

MenuScreen MenuController::buildPiaBlindAudioGamer() {
    bool en = prefs_.english;
    MenuScreen s;
    s.kind = ScreenKind::PiaCreator;
    s.title = "Pía BlindAudioGamer";

    s.items.push_back(MenuItem{
        [en]() {
            return I18nTexts::t(en,
                                "FNAF Access para Windows fue adaptado por Pía BlindAudioGamer para que personas ciegas y con baja visión puedan jugar con NVDA, teclado y joystick.",
                                "FNAF Access for Windows was adapted by Pía BlindAudioGamer so blind and low vision people can play with NVDA, keyboard and gamepad.");
        },
        nullptr, nullptr, true
    });

    s.items.push_back(MenuItem{
        [this]() {
            return I18nTexts::t(prefs_.english,
                                "Contáctame por Telegram: t punto me barra blindaudiogamer",
                                "Contact me on Telegram: t dot me slash blindaudiogamer");
        },
        [this]() {
            HINSTANCE res = ShellExecuteA(nullptr, "open", "https://t.me/blindaudiogamer", nullptr, nullptr, SW_SHOWNORMAL);
            if (reinterpret_cast<intptr_t>(res) > 32) {
                speech_.say("link",
                            I18nTexts::t(prefs_.english,
                                         "Abriendo Telegram de Pía BlindAudioGamer.",
                                         "Opening Pía BlindAudioGamer's Telegram."),
                            Priority::High, nowMs(), true);
            } else {
                speech_.say("link",
                            I18nTexts::t(prefs_.english,
                                         "No hay ninguna aplicación para abrir este enlace.",
                                         "There is no app to open this link."),
                            Priority::High, nowMs(), true);
            }
        },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [this]() {
            return I18nTexts::t(prefs_.english,
                                "Dona al desarrollo de mis mods mediante PayPal",
                                "Donate to the development of my mods via PayPal");
        },
        [this]() {
            HINSTANCE res = ShellExecuteA(nullptr, "open", "https://paypal.me/blindaudiogamer", nullptr, nullptr, SW_SHOWNORMAL);
            if (reinterpret_cast<intptr_t>(res) > 32) {
                speech_.say("link",
                            I18nTexts::t(prefs_.english,
                                         "Abriendo PayPal de Pía BlindAudioGamer.",
                                         "Opening Pía BlindAudioGamer's PayPal."),
                            Priority::High, nowMs(), true);
            } else {
                speech_.say("link",
                            I18nTexts::t(prefs_.english,
                                         "No hay ninguna aplicación para abrir este enlace.",
                                         "There is no app to open this link."),
                            Priority::High, nowMs(), true);
            }
        },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [this]() {
            return I18nTexts::t(prefs_.english,
                                "Dona al desarrollo de mis mods en Mercado Pago",
                                "Donate to the development of my mods on Mercado Pago");
        },
        [this]() {
            HINSTANCE res = ShellExecuteA(nullptr, "open", "https://link.mercadopago.com.ar/piatecno", nullptr, nullptr, SW_SHOWNORMAL);
            if (reinterpret_cast<intptr_t>(res) > 32) {
                speech_.say("link",
                            I18nTexts::t(prefs_.english,
                                         "Abriendo Mercado Pago de Pía BlindAudioGamer.",
                                         "Opening Pía BlindAudioGamer's Mercado Pago."),
                            Priority::High, nowMs(), true);
            } else {
                speech_.say("link",
                            I18nTexts::t(prefs_.english,
                                         "No hay ninguna aplicación para abrir este enlace.",
                                         "There is no app to open this link."),
                            Priority::High, nowMs(), true);
            }
        },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [this]() {
            return I18nTexts::t(prefs_.english,
                                "Agradeciendo el trabajo en Android para este juego de VG Studio",
                                "Thanking VG Studio for their Android work on this game");
        },
        [this]() { pushScreen(buildVgStudio(), nowMs()); },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [this]() { return I18nTexts::t(prefs_.english, "Volver", "Back"); },
        [this]() { popScreen(nowMs()); },
        nullptr, false
    });
    return s;
}

MenuScreen MenuController::buildVgStudio() {
    bool en = prefs_.english;
    MenuScreen s;
    s.kind = ScreenKind::VgStudio;
    s.title = "VG Studio";

    s.items.push_back(MenuItem{
        [en]() {
            return I18nTexts::t(en,
                                "VG Studio es un estudio independiente que crea adaptaciones accesibles de videojuegos para personas ciegas y con baja visión, para que todos puedan jugar sin depender de la vista.",
                                "VG Studio is an independent studio that makes accessible adaptations of video games for blind and low vision people, so everyone can play without relying on sight.");
        },
        nullptr, nullptr, true
    });
    s.items.push_back(MenuItem{
        [en]() {
            return I18nTexts::t(en,
                                "Five Nights at Freddys Access es una de esas adaptaciones: narrador propio, controles pensados para jugar sin ver y el juego original intacto.",
                                "Five Nights at Freddys Access is one of those adaptations: its own narrator, controls designed to play without sight, and the original game intact.");
        },
        nullptr, nullptr, true
    });
    s.items.push_back(MenuItem{
        [en]() {
            return I18nTexts::t(en,
                                "Síguenos y escríbenos. Pulsa Enter para abrir.",
                                "Follow us and get in touch. Press Enter to open.");
        },
        nullptr, nullptr, true
    });

    auto makeLink = [this](const char* esLabel, const char* enLabel, const char* url) {
        return MenuItem{
            [this, esLabel, enLabel]() { return I18nTexts::t(prefs_.english, esLabel, enLabel); },
            [this, esLabel, enLabel, url]() {
                std::string lbl = I18nTexts::t(prefs_.english, esLabel, enLabel);
                HINSTANCE res = ShellExecuteA(nullptr, "open", url, nullptr, nullptr, SW_SHOWNORMAL);
                if (reinterpret_cast<intptr_t>(res) > 32) {
                    speech_.say("link",
                                std::string(I18nTexts::t(prefs_.english, "Abriendo ", "Opening ")) + lbl,
                                Priority::High, nowMs(), true);
                } else {
                    speech_.say("link",
                                I18nTexts::t(prefs_.english,
                                             "No hay ninguna aplicación para abrir este enlace.",
                                             "There is no app to open this link."),
                                Priority::High, nowMs(), true);
                }
            },
            nullptr, false
        };
    };

    s.items.push_back(makeLink("Canal de WhatsApp", "WhatsApp channel",
                               "https://whatsapp.com/channel/0029VbE4w17Bvvsmlt10dI3c"));
    s.items.push_back(makeLink("Grupo de WhatsApp", "WhatsApp group",
                               "https://chat.whatsapp.com/EfnAsPN6GZ3AAXkZi44svJ"));
    s.items.push_back(makeLink("Telegram", "Telegram", "https://t.me/VGStudio2"));
    s.items.push_back(makeLink("Instagram: arroba vg punto studio punto acces",
                               "Instagram: at vg dot studio dot acces",
                               "https://www.instagram.com/vg.studio.acces"));
    s.items.push_back(makeLink("Correo: vgstudio punto acces arroba gmail punto com",
                               "Email: vgstudio dot acces at gmail dot com",
                               "mailto:vgstudio.acces@gmail.com"));

    s.items.push_back(MenuItem{
        [this]() { return I18nTexts::t(prefs_.english, "Agradecimientos", "Thanks"); },
        [this]() {
            pushScreen(buildTextPage(
                           I18nTexts::t(prefs_.english, "Agradecimientos", "Thanks"),
                           I18nTexts::thanks(prefs_.english)),
                       nowMs());
        },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [this]() { return I18nTexts::t(prefs_.english, "Volver", "Back"); },
        [this]() { popScreen(nowMs()); },
        nullptr, false
    });
    return s;
}

MenuScreen MenuController::buildDeathHistory() {
    bool en = prefs_.english;
    MenuScreen s;
    s.kind = ScreenKind::Deaths;
    s.title = I18nTexts::t(en, "Historial de muertes", "Death history");
    auto list = deathLog_.entries();
    if (list.empty()) {
        s.items.push_back(MenuItem{
            [en]() {
                return I18nTexts::t(en, "Todavía no hay muertes registradas.", "No deaths recorded yet.");
            },
            nullptr, nullptr, true
        });
    } else {
        // VG Studio summary items: Last death + per-animatronic counts.
        std::string lastLine = std::string(I18nTexts::t(en, "Última muerte: ", "Last death: ")) + DeathLog::line(list[0], en);
        std::string lastCause = DeathLog::cause(list[0], en);
        s.items.push_back(MenuItem{
            [lastLine]() { return lastLine; },
            [this, lastCause, lastLine]() {
                speech_.say("death", lastCause.empty() ? lastLine : lastCause, Priority::High, nowMs(), true);
            },
            nullptr, false
        });

        std::map<std::string, int> counts;
        for (const auto& entry : list) counts[entry.who]++;
        std::string summary = std::string(I18nTexts::t(en, "Muertes guardadas: ", "Saved deaths: "))
                            + std::to_string(list.size()) + ". ";
        static const char* kOrder[7] = { "FOXY", "BONNIE", "CHICA", "FREDDY", "FREDDY_DARK", "GOLDEN", "UNKNOWN" };
        bool first = true;
        for (const char* code : kOrder) {
            auto it = counts.find(code);
            if (it == counts.end() || it->second <= 0) continue;
            if (!first) summary += ", ";
            summary += DeathLog::whoName(code, en) + ": " + std::to_string(it->second);
            first = false;
        }
        summary += ".";
        s.items.push_back(MenuItem{
            [summary]() { return summary; },
            nullptr, nullptr, true
        });

        s.items.push_back(MenuItem{
            [en]() {
                return I18nTexts::t(en,
                                    "Todas, de la más reciente a la más antigua. Pulsa Enter para saber cómo evitarla.",
                                    "All of them, newest first. Press Enter to hear how to avoid it.");
            },
            nullptr, nullptr, true
        });

        for (const auto& entry : list) {
            std::string labelStr = DeathLog::line(entry, en);
            std::string causeStr = DeathLog::cause(entry, en);
            s.items.push_back(MenuItem{
                [labelStr]() { return labelStr; },
                [this, causeStr, labelStr]() {
                    speech_.say("death", causeStr.empty() ? labelStr : causeStr, Priority::High, nowMs(), true);
                },
                nullptr, false
            });
        }
        s.items.push_back(MenuItem{
            [en]() { return I18nTexts::t(en, "Borrar historial de muertes", "Clear death history"); },
            [this]() {
                deathLog_.clear();
                pendingRebuildTop_ = true;
                pendingSpeakPrefix_ = I18nTexts::t(prefs_.english, "Historial borrado. ", "History cleared. ");
            },
            nullptr, false
        });
    }
    s.items.push_back(MenuItem{
        [this]() { return I18nTexts::t(prefs_.english, "Volver", "Back"); },
        [this]() { popScreen(nowMs()); },
        nullptr, false
    });
    return s;
}

MenuScreen MenuController::buildNarration() {
    bool en = prefs_.english;
    MenuScreen s;
    s.kind = ScreenKind::Narration;
    s.title = I18nTexts::t(en, "Narración", "Narration");

    s.items.push_back(MenuItem{
        [this]() {
            return std::string(I18nTexts::t(prefs_.english, "Nivel de detalle: ", "Detail level: ")) + detailName();
        },
        nullptr,
        [this](int d) {
            prefs_.detail = (prefs_.detail + d + 3) % 3;
            savePrefs();
        },
        false
    });
    s.items.push_back(MenuItem{
        [this]() { return std::string(I18nTexts::t(prefs_.english, "Describir las cámaras: ", "Describe cameras: ")) + yn(prefs_.narrCameras); },
        nullptr, [this](int) { prefs_.narrCameras = !prefs_.narrCameras; savePrefs(); }, false
    });
    s.items.push_back(MenuItem{
        [this]() { return std::string(I18nTexts::t(prefs_.english, "Avisar puertas y luces: ", "Announce doors and lights: ")) + yn(prefs_.narrDoors); },
        nullptr, [this](int) { prefs_.narrDoors = !prefs_.narrDoors; savePrefs(); }, false
    });
    s.items.push_back(MenuItem{
        [this]() { return std::string(I18nTexts::t(prefs_.english, "Avisar la hora y la batería: ", "Announce time and power: ")) + yn(prefs_.narrPower); },
        nullptr, [this](int) { prefs_.narrPower = !prefs_.narrPower; savePrefs(); }, false
    });
    s.items.push_back(MenuItem{
        [this]() { return std::string(I18nTexts::t(prefs_.english, "Avisar llamadas e interferencias: ", "Announce calls and interference: ")) + yn(prefs_.narrEvents); },
        nullptr, [this](int) { prefs_.narrEvents = !prefs_.narrEvents; savePrefs(); }, false
    });
    s.items.push_back(MenuItem{
        [this]() { return std::string(I18nTexts::t(prefs_.english, "Subtítulos de llamadas telefónicas: ", "Phone call subtitles: ")) + yn(prefs_.callSubtitles); },
        nullptr, [this](int) { prefs_.callSubtitles = !prefs_.callSubtitles; savePrefs(); }, false
    });
    s.items.push_back(MenuItem{
        [this]() { return I18nTexts::t(prefs_.english, "Alertas críticas: siempre activadas", "Critical alerts: always on"); },
        nullptr, nullptr, true
    });
    s.items.push_back(MenuItem{
        [this]() { return I18nTexts::t(prefs_.english, "Volver", "Back"); },
        [this]() { popScreen(nowMs()); },
        nullptr, false
    });
    return s;
}

MenuScreen MenuController::buildKeybinds() {
    bool en = prefs_.english;
    MenuScreen s;
    s.kind = ScreenKind::Keybinds;
    s.title = I18nTexts::t(en, "Configurar teclas", "Customize keys");
    s.intro = I18nTexts::t(en,
                           "Pulsa Enter sobre una acción para asignarle otra tecla. Si otra acción ya la usa, se intercambian automáticamente.",
                           "Press Enter on an action to assign a different key. If another action already uses it, they swap automatically.");

    const auto& specs = keybindSpecs();
    for (size_t i = 0; i < specs.size(); ++i) {
        s.items.push_back(MenuItem{
            [this, i]() {
                const auto& sp = keybindSpecs()[i];
                bool isEn = prefs_.english;
                return std::string(isEn ? sp.enLabel : sp.esLabel) + ": "
                       + vkToDisplayName(prefs_.keys.*(sp.field), isEn);
            },
            [this, i]() {
                const auto& sp = keybindSpecs()[i];
                bool isEn = prefs_.english;
                capturingKeySlot_ = static_cast<int>(i);
                input_.setKeyCaptureMode(true);
                std::string prompt = isEn
                    ? ("Press the new key for " + std::string(sp.enLabel) + ", or Escape to cancel.")
                    : ("Pulsa la nueva tecla para " + std::string(sp.esLabel) + ", o Escape para cancelar.");
                speech_.say("menu", prompt, Priority::High, nowMs(), true);
            },
            nullptr, false
        });
    }

    s.items.push_back(MenuItem{
        [this]() { return I18nTexts::t(prefs_.english, "Restablecer teclas por defecto", "Reset default keys"); },
        [this]() {
            prefs_.keys.resetDefaults();
            savePrefs();
            input_.setKeyBindings(prefs_.keys);
            pendingRebuildTop_ = true;
            pendingSpeakPrefix_ = I18nTexts::t(
                prefs_.english,
                "Teclas restablecidas a los valores por defecto. ",
                "Keys reset to defaults. ");
        },
        nullptr, false
    });

    s.items.push_back(MenuItem{
        [this]() { return I18nTexts::t(prefs_.english, "Volver", "Back"); },
        [this]() { popScreen(nowMs()); },
        nullptr, false
    });
    return s;
}

void MenuController::handleKeyCapture(uint32_t vk, int64_t t) {
    if (capturingKeySlot_ < 0) return;
    bool en = prefs_.english;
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
        speakFocus(t, en ? "Cancelled. " : "Cancelado. ");
        return;
    }

    if (isReservedRebindVk(vk)) {
        AudioCues::playBoundaryBlip(prefs_.cueVolume);
        speech_.say("menu",
                    en ? "That key is reserved by Windows or NVDA. Choose another key, or press Escape to cancel."
                       : "Esa tecla está reservada por Windows o NVDA. Elige otra tecla o pulsa Escape para cancelar.",
                    Priority::High, t, true);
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
                swappedName = en ? specs[i].enLabel : specs[i].esLabel;
                break;
            }
        }
        prefs_.keys.*(specs[static_cast<size_t>(slot)].field) = vk;
        savePrefs();
        input_.setKeyBindings(prefs_.keys);
    }

    AudioCues::playMenuBlip(prefs_.cueVolume);
    std::string newKeyName = vkToDisplayName(vk, en);
    std::string prefix;
    if (!swappedName.empty()) {
        std::string oldKeyName = vkToDisplayName(oldVk, en);
        prefix = en
            ? ("Assigned " + newKeyName + ". Swapped with " + swappedName + " (" + oldKeyName + "). ")
            : ("Asignada " + newKeyName + ". Se intercambió con " + swappedName + " (" + oldKeyName + "). ");
    } else {
        prefix = en
            ? ("Assigned " + newKeyName + ". ")
            : ("Asignada " + newKeyName + ". ");
    }
    pendingRebuildTop_ = true;
    pendingSpeakPrefix_ = prefix;
    applyPendingRebuilds(t, true);
}

MenuScreen MenuController::buildHelp() {
    bool en = prefs_.english;
    MenuScreen s;
    s.title = I18nTexts::t(en, "Ayuda y tutoriales", "Help and tutorials");

    auto subPage = [this](const char* es, const char* enTitle, std::function<std::vector<std::string>(bool)> getter) {
        return MenuItem{
            [this, es, enTitle]() { return I18nTexts::t(prefs_.english, es, enTitle); },
            [this, es, enTitle, getter]() {
                pushScreen(buildTextPage(I18nTexts::t(prefs_.english, es, enTitle), getter(prefs_.english)), nowMs());
            },
            nullptr, false
        };
    };

    s.items.push_back(subPage("De qué trata el juego", "What the game is about", I18nTexts::aboutGame));
    s.items.push_back(subPage("Cómo se juega", "How to play", I18nTexts::howToPlay));
    s.items.push_back(MenuItem{
        [this]() { return I18nTexts::t(prefs_.english, "Controles de teclado y joystick", "Keyboard and gamepad controls"); },
        [this]() {
            pushScreen(buildTextPage(
                           I18nTexts::t(prefs_.english, "Controles de teclado y joystick", "Keyboard and gamepad controls"),
                           I18nTexts::controls(prefs_.english, prefs_.keys)),
                       nowMs());
        },
        nullptr, false
    });
    s.items.push_back(subPage("Los menús", "The menus", I18nTexts::menusHelp));
    s.items.push_back(MenuItem{
        [this]() { return I18nTexts::t(prefs_.english, "Llamadas telefónicas (Noches 1 a 5)", "Phone calls (Nights 1 to 5)"); },
        [this]() { pushScreen(buildPhoneCallsHelp(), nowMs()); },
        nullptr, false
    });
    s.items.push_back(MenuItem{
        [this]() { return I18nTexts::t(prefs_.english, "Los animatrónicos", "The animatronics"); },
        [this]() { pushScreen(buildAnimatronics(), nowMs()); },
        nullptr, false
    });
    s.items.push_back(subPage("Sonidos y avisos", "Sounds and alerts", I18nTexts::soundsAndAlerts));
    s.items.push_back(subPage("Consejos", "Tips", I18nTexts::tips));
    s.items.push_back(subPage("Agradecimientos", "Thanks", I18nTexts::thanks));
    s.items.push_back(MenuItem{
        [this]() { return I18nTexts::t(prefs_.english, "Volver", "Back"); },
        [this]() { popScreen(nowMs()); },
        nullptr, false
    });
    return s;
}

MenuScreen MenuController::buildPhoneCallsHelp() {
    bool en = prefs_.english;
    MenuScreen s;
    s.title = I18nTexts::t(en, "Llamadas telefónicas (Noches 1 a 5)", "Phone calls (Nights 1 to 5)");
    for (int n = 1; n <= 5; ++n) {
        s.items.push_back(MenuItem{
            [this, n]() {
                return std::string(I18nTexts::t(prefs_.english, "Llamada de la noche ", "Night "))
                     + std::to_string(n)
                     + (prefs_.english ? " phone call" : "");
            },
            [this, n]() {
                std::string t = std::string(I18nTexts::t(prefs_.english, "Llamada de la noche ", "Night "))
                              + std::to_string(n)
                              + (prefs_.english ? " phone call" : "");
                pushScreen(buildTextPage(t, callParagraphsForNight(n, prefs_.english)), nowMs());
            },
            nullptr, false
        });
    }
    s.items.push_back(MenuItem{
        [this]() { return I18nTexts::t(prefs_.english, "Volver", "Back"); },
        [this]() { popScreen(nowMs()); },
        nullptr, false
    });
    return s;
}

MenuScreen MenuController::buildAnimatronics() {
    bool en = prefs_.english;
    MenuScreen s;
    s.title = I18nTexts::t(en, "Los animatrónicos", "The animatronics");
    auto add = [this, &s](const char* es, const char* enTitle, std::function<std::vector<std::string>(bool)> getter) {
        s.items.push_back(MenuItem{
            [this, es, enTitle]() { return I18nTexts::t(prefs_.english, es, enTitle); },
            [this, es, enTitle, getter]() {
                pushScreen(buildTextPage(I18nTexts::t(prefs_.english, es, enTitle), getter(prefs_.english)), nowMs());
            },
            nullptr, false
        });
    };
    add("Freddy", "Freddy", I18nTexts::animatronicFreddy);
    add("Bonnie", "Bonnie", I18nTexts::animatronicBonnie);
    add("Chica", "Chica", I18nTexts::animatronicChica);
    add("Foxy", "Foxy", I18nTexts::animatronicFoxy);
    add("Freddy dorado", "Golden Freddy", I18nTexts::animatronicGolden);
    s.items.push_back(MenuItem{
        [this]() { return I18nTexts::t(prefs_.english, "Volver", "Back"); },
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
        [this]() { return I18nTexts::t(prefs_.english, "Volver", "Back"); },
        [this]() { popScreen(nowMs()); },
        nullptr, false
    });
    return s;
}

} // namespace fa
