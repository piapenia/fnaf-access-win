#include "night_state.h"
#include "audio.h"
#include "call_subtitles.h"

#include <algorithm>
#include <cstdio>

namespace fa {

static const NightCamInfo kCameras[11] = {
    { 1,  "1A", "en el escenario", "on the show stage",
      "Es el escenario principal del restaurante, con estrellas y adornos de fiesta en la pared del fondo. Ahí empiezan la noche Freddy, Bonnie y Chica.",
      "It's the restaurant's main show stage, with stars and party decorations on the back wall. Freddy, Bonnie and Chica start the night there." },
    { 2,  "1B", "en el comedor", "in the dining area",
      "Es el comedor principal: mesas largas con manteles y gorros de fiesta en una sala amplia y oscura.",
      "It's the main dining area: long tables with tablecloths and party hats in a wide, dark room." },
    { 99, "1C", "en Pirate Cove", "at Pirate Cove",
      "Es Pirate Cove, el escenario de Foxy: una cortina violeta con estrellas y un cartel que dice que está fuera de servicio.",
      "It's Pirate Cove, Foxy's stage: a purple curtain with stars and a sign saying it is out of order." },
    { 3,  "2A", "en el pasillo oeste", "in the west hall",
      "Es el pasillo oeste: un pasillo largo y oscuro, con carteles en las paredes. Termina en tu puerta izquierda.",
      "It's the west hall: a long, dark hallway with posters on the walls. It ends at your left door." },
    { 22, "2B", "en la esquina del pasillo oeste", "at the west hall corner",
      "Es la esquina del pasillo oeste, la parte más cercana a tu puerta izquierda. En la pared hay un póster de Freddy, Bonnie y Chica.",
      "It's the west hall corner, the part closest to your left door. There is a poster of Freddy, Bonnie and Chica on the wall." },
    { 33, "3",  "en el armario de limpieza", "in the supply closet",
      "Es el armario de limpieza: un cuarto pequeño con estantes, una escoba, un trapeador y productos de limpieza. Está junto al pasillo oeste.",
      "It's the supply closet: a small room with shelves, a broom, a mop and cleaning supplies. It's next to the west hall." },
    { 4,  "4A", "en el pasillo este", "in the east hall",
      "Es el pasillo este: un pasillo largo con dibujos de niños y carteles en las paredes. Termina en tu puerta derecha.",
      "It's the east hall: a long hallway with children's drawings and posters on the walls. It ends at your right door." },
    { 42, "4B", "en la esquina del pasillo este", "at the east hall corner",
      "Es la esquina del pasillo este, la parte más cercana a tu puerta derecha, con dibujos de niños en la pared.",
      "It's the east hall corner, the part closest to your right door, with children's drawings on the wall." },
    { 5,  "5",  "en los bastidores", "backstage",
      "Son los bastidores: un taller con un banco de trabajo y cabezas de animatrónicos de repuesto en los estantes.",
      "It's backstage: a workshop with a workbench and spare animatronic heads on the shelves." },
    { 6,  "6",  "en la cocina", "in the kitchen",
      "La cámara de la cocina está rota: la pantalla queda en negro y sólo se oye el sonido. Si hay alguien en la cocina, se oyen ollas y platos.",
      "The kitchen camera is broken: the screen stays black and you only get sound. If someone is in the kitchen, you hear pots and pans." },
    { 7,  "7",  "en los baños", "in the restrooms",
      "Son los baños: un pasillo con las puertas del baño de hombres y del de mujeres.",
      "It's the restrooms: a hallway with the doors to the men's and women's rooms." },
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
                                 std::function<void()> onHideAppWindow)
    : prefs_(prefs),
      speech_(speech),
      input_(input),
      deathLog_(deathLog),
      onExitToMenu_(std::move(onExitToMenu)),
      onFocusAppWindow_(std::move(onFocusAppWindow)),
      onOpenPauseHelp_(std::move(onOpenPauseHelp)),
      onHideAppWindow_(std::move(onHideAppWindow)) {}

void NightController::start(INightBridge* bridge, int64_t nowMs, LaunchIntent intent) {
    bridge_ = bridge;
    paused_ = false;
    pauseFocus_ = 0;
    contextLightHeld_ = false;
    contextLightSide_ = 0;
    pendingDeathLogged_ = false;
    foxySilenceUntilMs_ = 0;
    pendingIntent_ = intent;
    sessionIntent_ = intent;
    lastEndedFrame_ = -1;
    everConnected_ = false;
    activeHookPid_ = 0;
    nextRetryAttachMs_ = nowMs;
    autoActionAtMs_ = 0;
    autoActionFrame_ = -1;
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
                cur_ = snap;
                prevFoxyBangCount_ = cur_.foxyBangCount;
                if (!bridge_->isPractice()) {
                    if (onHideAppWindow_) onHideAppWindow_();
                    bridge_->focusGameWindow();
                }
                announceFrameChange(-1, nowMs);
                prevFrame_ = cur_.frame;
                return;
            }
        }
        if (!bridge_->isPractice()) {
            sayNight("status",
                     prefs_.english
                         ? "Connecting to Five Nights at Freddy's..."
                         : "Conectando con Five Nights at Freddy's...",
                     Priority::High, nowMs, true);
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
    sessionIntent_ = LaunchIntent::None;
    lastEndedFrame_ = -1;
    everConnected_ = false;
    activeHookPid_ = 0;
    autoActionAtMs_ = 0;
    autoActionFrame_ = -1;
    callMutedByUser_ = false;
    callSubtitlesActive_ = false;
    pauseStartedMs_ = 0;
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
    // During Foxy's 2600 ms sprint window, suppress non-critical TTS so footsteps and left beeps stay audible.
    if (nowMs < foxySilenceUntilMs_ && prio != Priority::Critical) {
        return;
    }
    lastAnnouncement_ = text;
    speech_.say(cat, text, prio, nowMs, force);
}

std::string NightController::formatHour(int hour) const {
    int h = (hour == 0) ? 12 : hour;
    if (prefs_.english) {
        return std::to_string(h) + " AM";
    }
    if (h == 1) return "Es la 1 AM";
    if (h == 12) return "12 de la noche";
    return "Son las " + std::to_string(h) + " AM";
}

std::string NightController::formatPowerStatus() const {
    bool en = prefs_.english;
    std::string out = (en ? "Power " : "Batería ") + std::to_string(cur_.powerPercent)
                    + (en ? " percent. Usage " : " por ciento. Consumo ");
    if (cur_.usageBars <= 1) {
        out += en ? "minimal, one bar." : "mínimo, una barra.";
    } else if (cur_.usageBars == 2) {
        out += en ? "low, two bars." : "bajo, dos barras.";
    } else if (cur_.usageBars == 3) {
        out += en ? "medium, three bars." : "medio, tres barras.";
    } else {
        out += (en ? "high, " : "alto, ") + std::to_string(cur_.usageBars) + (en ? " bars." : " barras.");
    }
    return out;
}

std::string NightController::formatSummary() const {
    bool en = prefs_.english;
    std::string n = (cur_.nightNumber >= 7)
        ? (en ? "Custom night" : "Noche personalizada")
        : ((en ? "Night " : "Noche ") + std::to_string(cur_.nightNumber));
    return n + ". " + formatHour(cur_.hour) + ". " + formatPowerStatus();
}

std::string NightController::describeDoor(int state) const {
    bool en = prefs_.english;
    switch (state) {
    case 1: return en ? "door closing" : "puerta cerrándose";
    case 2: return en ? "door closed" : "puerta cerrada";
    case 4: return en ? "door opening" : "puerta abriéndose";
    default: return en ? "door open" : "puerta abierta";
    }
}

std::string NightController::describeLight(int side) const {
    bool en = prefs_.english;
    if (side < 0) {
        if (cur_.controlRoomView == 1) {
            return en ? "Bonnie is at the left door!" : "¡Bonnie está en la puerta izquierda!";
        }
        return en ? "Nobody there." : "No hay nadie.";
    }
    if (cur_.controlRoomView == 3) {
        return en ? "Chica is at the right window!" : "¡Chica está en la ventana derecha!";
    }
    return en ? "Nobody there." : "No hay nadie.";
}

std::string NightController::describeCamera(int viewing, bool fullDetail) const {
    bool en = prefs_.english;
    int idx = viewingToCamIndex(viewing);
    if (idx < 0) return en ? "Camera." : "Cámara.";

    const NightCamInfo& c = kCameras[idx];
    if (!fullDetail && prefs_.detail == 0 && viewing != 6 && viewing != 99) {
        std::vector<std::string> who;
        if (cur_.freddyOnCam) who.push_back("Freddy");
        if (cur_.bonnieOnCam) who.push_back("Bonnie");
        if (cur_.chicaOnCam) who.push_back("Chica");
        if (who.empty()) {
            return std::string(en ? "Camera " : "Cámara ") + c.code + (en ? ": empty." : ": vacía.");
        }
        std::string list;
        for (size_t i = 0; i < who.size(); ++i) {
            if (i > 0) list += (i + 1 == who.size()) ? (en ? " and " : " y ") : ", ";
            list += who[i];
        }
        return list + (en ? ", camera " : ", cámara ") + c.code + ".";
    }

    std::string result;
    if (viewing == 6) {
        result = en ? "Camera 6, kitchen, audio only." : "Cámara 6, cocina, solo audio.";
    } else if (viewing == 99) {
        if (cur_.foxProgress <= 0) {
            result = en ? "Curtain closed at Pirate Cove, camera 1C." : "Cortina cerrada en Pirate Cove, cámara 1C.";
        } else if (cur_.foxProgress == 1) {
            result = en ? "Foxy peeking out at Pirate Cove, camera 1C." : "Foxy asomándose en Pirate Cove, cámara 1C.";
        } else if (cur_.foxProgress == 2) {
            result = en ? "Foxy out of the curtain at Pirate Cove, camera 1C." : "Foxy fuera de la cortina en Pirate Cove, cámara 1C.";
        } else {
            result = en ? "Foxy is gone, Pirate Cove is empty, camera 1C." : "Foxy se fue, Pirate Cove vacía, cámara 1C.";
        }
    } else {
        std::vector<std::string> who;
        if (cur_.freddyOnCam) who.push_back("Freddy");
        if (cur_.bonnieOnCam) who.push_back("Bonnie");
        if (cur_.chicaOnCam) who.push_back("Chica");

        const char* loc = en ? c.enLocation : c.esLocation;
        if (who.empty()) {
            if (viewing == 22 && cur_.goldenPoster2B) {
                result = en ? "Golden Freddy on the poster, camera 2B."
                            : "Freddy dorado en el póster, cámara 2B.";
            } else {
                result = std::string(en ? "Camera " : "Cámara ") + c.code
                       + (en ? ", nobody " : ", nadie ") + loc + ".";
                if (viewing == 22 && cur_.posterDifferent2B) {
                    result += en ? " The poster looks different than usual."
                                 : " El póster es distinto al habitual.";
                }
            }
        } else {
            std::string list;
            for (size_t i = 0; i < who.size(); ++i) {
                if (i > 0) {
                    if (i + 1 == who.size()) list += en ? " and " : " y ";
                    else list += ", ";
                }
                list += who[i];
            }
            result = list + " " + loc + (en ? ", camera " : ", cámara ") + c.code + ".";
        }
    }

    if (fullDetail) {
        result += std::string(" ") + (en ? c.enDetail : c.esDetail);
    }
    return result;
}

std::string NightController::describeOffice(bool fullDetail) const {
    bool en = prefs_.english;
    if (cur_.powerDown) {
        return en
            ? "Dark office. The power is out: the lights and the monitor don't work and both doors are open. You can barely see anything."
            : "Oficina a oscuras. Se acabó la batería: las luces y el monitor no funcionan y las dos puertas quedaron abiertas. Casi no se ve nada.";
    }

    std::string out;
    if (cur_.lookSide < 0) {
        out = (en ? "Left side of the office. You see the left door, a metal door that comes down from the ceiling; it is now "
                  : "Lado izquierdo de la oficina. Ves la puerta izquierda, una puerta de metal que baja desde el techo; ahora está ")
              + describeDoor(cur_.leftDoor) + ". ";
        if (fullDetail) {
            std::string doorKey = vkToDisplayName(prefs_.keys.door, en);
            std::string lightKey = vkToDisplayName(prefs_.keys.light, en);
            out += en
                ? ("On the other side is the dark west hall. On the wall next to the door there are two buttons: " + doorKey + " closes or opens the door, and holding " + lightKey + " turns on the hall light (release to turn it off). ")
                : ("Del otro lado está el pasillo oeste, oscuro. En la pared, junto a la puerta, hay dos botones: " + doorKey + " cierra o abre la puerta y mantener presionada " + lightKey + " enciende la luz del pasillo (suelta para apagarla). ");
        }
        if (cur_.lightLeft) {
            out += (en ? "The light is on. " : "La luz está encendida. ") + describeLight(-1);
        } else {
            out += en ? "The light is off." : "La luz está apagada.";
        }
    } else if (cur_.lookSide > 0) {
        out = (en ? "Right side of the office. You see the right door, a metal door that comes down from the ceiling; it is now "
                  : "Lado derecho de la oficina. Ves la puerta derecha, una puerta de metal que baja desde el techo; ahora está ")
              + describeDoor(cur_.rightDoor) + ". ";
        if (fullDetail) {
            std::string doorKey = vkToDisplayName(prefs_.keys.door, en);
            std::string lightKey = vkToDisplayName(prefs_.keys.light, en);
            out += en
                ? ("Next to the door there is a window to the east hall, right where the camera can't see. Press " + doorKey + " to close or open the door, and hold " + lightKey + " to turn on the window light (release to turn it off). ")
                : ("Al lado de la puerta hay una ventana que da al pasillo este, justo donde la cámara no llega. Pulsa " + doorKey + " para cerrar o abrir la puerta, y mantén presionada " + lightKey + " para encender la luz de la ventana (suelta para apagarla). ");
        }
        if (cur_.lightRight) {
            out += (en ? "The light is on. " : "La luz está encendida. ") + describeLight(1);
        } else {
            out += en ? "The light is off." : "La luz está apagada.";
        }
    } else {
        out = en ? "You are at the center of the office. " : "Estás en el centro de la oficina. ";
        if (fullDetail) {
            out += en
                ? "It's a small security office. In front of you there is a desk with several old monitors, a small spinning fan, papers, cups and a pink toy cupcake. "
                : "Es una oficina de seguridad pequeña. Delante tienes un escritorio con varios monitores viejos, un ventilador pequeño que gira, papeles, vasos y un cupcake rosado de juguete. ";
            std::string noseKey = vkToDisplayName(prefs_.keys.honkNose, en);
            out += en
                ? ("The wall is covered with children's drawings of the animatronics, and there is a Freddy poster: press " + noseKey + " to honk his nose. ")
                : ("La pared está llena de dibujos de niños de los animatrónicos, y hay un póster de Freddy: pulsa " + noseKey + " para tocarle la nariz. ");
        }
        out += (en ? "To the left is the left door, " : "A la izquierda está la puerta izquierda, ")
             + describeDoor(cur_.leftDoor)
             + (en ? ", and to the right the right door, " : ", y a la derecha la puerta derecha, ")
             + describeDoor(cur_.rightDoor) + ".";
    }

    if (cur_.goldenFreddyOffice) {
        out += en
            ? " Golden Freddy is sitting in the office, in front of you! Raise the monitor right away."
            : " ¡Freddy dorado está sentado en la oficina, frente a ti! Levanta el monitor enseguida.";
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
    bool en = prefs_.english;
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

    // Record death if we just left Frame 3 (office) into Frame 4 (died), 5 (freddy), or 15 (creepy end).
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
        msg = en
            ? "Warning: this game contains flashing lights, loud noises and lots of jumpscares. Press Enter or Space to continue."
            : "Aviso: este juego tiene luces intermitentes, ruidos fuertes y muchos sustos. Pulsa Enter o Espacio para continuar.";
        if (bridge_ && !bridge_->isPractice() && pendingIntent_ != LaunchIntent::None) {
            autoActionAtMs_ = nowMs + 600;
            autoActionFrame_ = 0;
        }
        break;
    case 1:
        // In Practice Mode, frame 1 means return to our accessible main menu.
        // In Live Steam Mode, frame 1 is FNAF 1's OWN title screen — NEVER kick out!
        if (!bridge_ || bridge_->isPractice()) {
            msg = en ? "Back to the main menu." : "Volviendo al menú principal.";
            if (onExitToMenu_) {
                sayNight("frame", msg, Priority::High, nowMs, true);
                onExitToMenu_();
                return;
            }
            break;
        }
        if (pendingIntent_ != LaunchIntent::None) {
            msg = en
                ? "Game title screen detected. Starting your night..."
                : "Menú del juego detectado. Iniciando tu partida...";
            autoActionAtMs_ = nowMs + 850;
            autoActionFrame_ = 1;
        } else {
            msg = buildFrame1Prompt();
        }
        break;
    case 2:
        msg = (en ? "Night " : "Noche ") + std::to_string(cur_.nightNumber) + ".";
        break;
    case 3:
        pendingDeathLogged_ = false;
        pendingIntent_ = LaunchIntent::None;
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
        pendingDirectCam_ = -1;
        pendingDirectCamAtMs_ = 0;
        pendingCamReadyMs_ = 0;
        desiredCamIndex_ = -1;
        desiredCamUntilMs_ = 0;
        pendingMonitorDir_ = 0;
        pendingMonitorAtMs_ = 0;
        desiredLookSide_ = cur_.lookSide;
        desiredLookUntilMs_ = 0;
        announcedCallHintForNight_ = false;
        lastCallSubtitle_.clear();
        prevCamDesc_.clear();
        lastLookSide_ = cur_.lookSide;
        if (bridge_ && bridge_->isTutorial()) {
            msg = tutorialPromptForStep(bridge_->tutorialStep(), false);
            lastTutorialStep_ = bridge_->tutorialStep();
        } else {
            std::string muteKey = vkToDisplayName(prefs_.keys.muteCall, en);
            std::string helpKey = vkToDisplayName(prefs_.keys.help, en);
            if (cur_.nightNumber >= 7) {
                msg = en ? "12 AM. Custom night." : "12 de la noche. Noche personalizada.";
            } else {
                msg = (en ? "12 AM. Night " : "12 de la noche. Noche ") + std::to_string(cur_.nightNumber) + ".";
            }
            if (cur_.callActive) {
                msg += en
                    ? (" Press " + muteKey + " to mute the call.")
                    : (" Pulsa " + muteKey + " para mutear la llamada.");
                announcedCallHintForNight_ = true;
            }
            msg += en
                ? (" Press " + helpKey + " to hear the controls.")
                : (" Pulsa " + helpKey + " para escuchar los controles.");
        }
        break;
    case 4: {
        prio = Priority::Critical;
        std::string k = !cur_.killer.empty() ? cur_.killer : lastKiller_;
        if (!k.empty()) {
            std::string kn = DeathLog::whoName(k, en);
            msg = en ? (kn + " got you! Game over.") : ("¡Te atrapó " + kn + "! Fin del juego.");
        } else {
            msg = en ? "Game over." : "Fin del juego.";
        }
        break;
    }
    case 5:
        prio = Priority::Critical;
        msg = en ? "Freddy got you in the dark! Game over." : "¡Freddy te atrapó en la oscuridad! Fin del juego.";
        break;
    case 6:
        prio = Priority::Critical;
        if (bridge_ && bridge_->isPractice()) {
            AudioCues::playWinChime(prefs_.cueVolume);
        }
        msg = en ? "It's 6 AM! You survived the night." : "¡Son las 6 de la mañana! Sobreviviste la noche.";
        break;
    case 8:
        prio = Priority::Critical;
        msg = en
            ? "Game over. Returning to the title screen in a few seconds. Press Escape if you want to return to the FNAF Access main menu."
            : "Fin del juego. Volviendo a la pantalla de título en unos segundos. Pulsa Escape si quieres volver al menú principal de FNAF Access.";
        break;
    case 9:
        msg = en
            ? "Congratulations! You completed all five nights. You get your paycheck."
            : "¡Felicidades! Completaste las cinco noches. Recibes tu cheque de pago.";
        break;
    case 10:
        msg = en
            ? "Newspaper ad: Freddy Fazbear Pizza is looking for a night security guard, from midnight to 6 AM. Press Enter or Space to continue."
            : "Recorte de periódico: la pizzería Freddy Fazbear busca guardia de seguridad para el turno de noche, de medianoche a las 6 de la mañana. Pulsa Enter o Espacio para continuar.";
        break;
    case 11:
        msg = en
            ? "Congratulations! You completed the sixth night. You get an overtime paycheck."
            : "¡Felicidades! Completaste la sexta noche. Recibes un cheque por las horas extra.";
        break;
    case 12:
        msg = en
            ? "Custom night screen. Press Enter or Space to start."
            : "Noche personalizada del juego. Pulsa Enter o Espacio para comenzar.";
        break;
    case 13:
        msg = en
            ? "You completed the custom night. You get a termination notice."
            : "Completaste la noche personalizada. Recibes una notificación de despido.";
        break;
    case 15:
        prio = Priority::Critical;
        msg = en ? "Golden Freddy got you! Game over." : "¡Te atrapó Freddy dorado! Fin del juego.";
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
    bool en = prefs_.english;
    bool practice = bridge_ && bridge_->isPractice();
    if (curState == 1 || (curState == 2 && prevState != 1)) {
        if (practice) AudioCues::playDoorSlam(side < 0, prefs_.cueVolume);
        sayNight("door", en ? "Door closed." : "Puerta cerrada.", Priority::High, nowMs, true);
        input_.vibrate(nowMs, 35, side < 0 ? 0.6f : 0.1f, side > 0 ? 0.6f : 0.1f);
    } else if (curState == 4 || (curState == 0 && prevState != 4)) {
        if (practice) AudioCues::playDoorOpen(side < 0, prefs_.cueVolume);
        sayNight("door", en ? "Door open." : "Puerta abierta.", Priority::High, nowMs, true);
        input_.vibrate(nowMs, 25, side < 0 ? 0.35f : 0.1f, side > 0 ? 0.35f : 0.1f);
    }
}

void NightController::processOfficeTick(int64_t nowMs) {
    bool en = prefs_.english;
    bool practice = bridge_ && bridge_->isPractice();

    // 1. Power out (critical) — skip door-open/light-off chatter on the same tick
    // so we never cut the critical power-out announcement.
    bool justLostPower = (cur_.powerDown && !prevPowerDown_);
    if (justLostPower) {
        speech_.stop();
        if (practice) AudioCues::playPowerOut(prefs_.cueVolume);
        else AudioCues::playBoundaryBlip(prefs_.cueVolume);
        input_.vibrate(nowMs, 300, 0.9f, 0.9f);
        sayNight("power",
                 en ? "The power is out! The doors opened and the lights went off."
                    : "¡Se acabó la batería! Las puertas se abrieron y las luces se apagaron.",
                 Priority::Critical, nowMs, true);
    }

    // 2. Hour change
    if (cur_.hour != prevHour_ && prefs_.narrPower) {
        std::string h = formatHour(cur_.hour);
        if (en) h = "It's " + h + ".";
        else if (cur_.hour != 1 && cur_.hour != 12) h += ".";
        else h += ".";
        sayNight("time", h, Priority::Normal, nowMs, false);
    }

    // 3. Power percentage thresholds (every 10% and every 1% at <= 5%)
    if (!justLostPower && cur_.powerPercent != prevPower_ && cur_.powerPercent < prevPower_ && prefs_.narrPower) {
        if ((cur_.powerPercent % 10 == 0) || cur_.powerPercent <= 5) {
            Priority p = (cur_.powerPercent <= 10) ? Priority::High : Priority::Normal;
            std::string txt = (en ? "Power " : "Batería ")
                            + std::to_string(cur_.powerPercent)
                            + (en ? " percent." : " por ciento.");
            sayNight("power", txt, p, nowMs, false);
        }
    }

    // 4. Doors
    if (!justLostPower) {
        handleDoorTransition(prevLeftDoor_, cur_.leftDoor, -1, nowMs);
        handleDoorTransition(prevRightDoor_, cur_.rightDoor, 1, nowMs);
    }

    // 5. Lights & Bonnie/Chica detection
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
            sayNight("light", en ? "Light off." : "Luz apagada.", Priority::Low, nowMs, false);
        }
    }

    // 6. Monitor open/close and camera switching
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
            std::string where = cur_.lookSide < 0
                ? (en ? "Left door." : "Puerta izquierda.")
                : cur_.lookSide > 0
                    ? (en ? "Right door." : "Puerta derecha.")
                    : (en ? "Center." : "Centro.");
            sayNight("cam", (en ? "Monitor down. " : "Monitor cerrado. ") + where, Priority::High, nowMs, true);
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

    // 6a. Monitor open/close timeout guard so user is never left without feedback.
    if (pendingMonitorDir_ != 0 && (nowMs - pendingMonitorAtMs_) >= 2200) {
        bool wasOpening = (pendingMonitorDir_ > 0);
        pendingMonitorDir_ = 0;
        pendingMonitorAtMs_ = 0;
        sayNight("cam",
                 wasOpening
                     ? (en ? "Could not open the monitor." : "No se pudo abrir el monitor.")
                     : (en ? "Could not close the monitor." : "No se pudo cerrar el monitor."),
                 Priority::High, nowMs, true);
    }

    // 6b. Pending direct camera selection (1-9, 0, -) opened from the office.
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
            sayNight("cam",
                     en ? "Could not open the monitor." : "No se pudo abrir el monitor.",
                     Priority::High, nowMs, true);
        }
    }

    // 7. Camera interference blip
    if (cur_.viewing > 0 && cur_.blip && !prevBlip_ && prefs_.narrEvents && prefs_.detail >= 2) {
        sayNight("blip", en ? "Interference." : "Interferencia.", Priority::Low, nowMs, false);
    }

    // 8. Phone call start & synchronized accessible subtitles (Low priority — never blocks alerts!)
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
            std::string muteKey = vkToDisplayName(prefs_.keys.muteCall, en);
            std::string callMsg = en
                ? ("Phone call. Press " + muteKey + " to mute it.")
                : ("Llamada telefónica. Pulsa " + muteKey + " para mutearla.");
            sayNight("call", callMsg, Priority::Normal, nowMs, false);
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
                    std::string cap = en ? cues[callCueIndex_].en : cues[callCueIndex_].es;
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

    // 9. Golden Freddy in office (CRITICAL)
    if (cur_.goldenFreddyOffice && !prevGoldenOffice_) {
        speech_.stop();
        input_.vibrate(nowMs, 350, 1.0f, 1.0f);
        sayNight("golden",
                 en ? "Golden Freddy is sitting in the office, in front of you! Raise the monitor right away."
                    : "¡Freddy dorado está sentado en la oficina, frente a ti! Levanta el monitor enseguida.",
                 Priority::Critical, nowMs, true);
    }

    // 10. Foxy sprint (EXACT VG Studio rule from fa::AccessTick):
    // When foxProgress transitions to 4: stop TTS immediately, silence non-critical for 2600 ms,
    // play 3 left-panned 1200 Hz beeps, vibrate left motor.
    if (cur_.foxProgress == 4 && prevFoxProgress_ != 4 && prevFoxProgress_ >= 0) {
        speech_.stop();
        foxySilenceUntilMs_ = nowMs + 2600;
        AudioCues::playFoxyBeeps(3, prefs_.cueVolume);
        input_.vibrate(nowMs, 520, 0.95f, 0.1f);
        lastAnnouncement_ = en ? "[Foxy alert: 3 left beeps]" : "[Alerta de Foxy: 3 pitidos a la izquierda]";
    } else if (cur_.foxProgress != 4 && prevFoxProgress_ == 4) {
        foxySilenceUntilMs_ = 0;
    }

    // 10b. Foxy bang on closed left door (Practice Simulator SFX + alert)
    if (cur_.foxyBangCount > prevFoxyBangCount_) {
        if (practice) AudioCues::playFoxyBang(prefs_.cueVolume);
        input_.vibrate(nowMs, 260, 0.95f, 0.25f);
        sayNight("foxy",
                 en ? "Foxy banged on the closed left door!"
                    : "¡Foxy golpeó la puerta izquierda cerrada!",
                 Priority::High, nowMs, true);
    }

    // 11. Remember Foxy death attribution flags when foxProgress hits 5.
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

    // Commit previous state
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
    if (!bridge_ || paused_) return;
    bridge_->tick(nowMs);

    NightSnapshot snap;
    if (!bridge_->isPractice()) {
        if (!bridge_->isConnected()) {
            if (everConnected_) {
                speech_.say("status",
                            prefs_.english
                                ? "Five Nights at Freddy's was closed. Returning to main menu."
                                : "Se cerró Five Nights at Freddy's. Volviendo al menú principal.",
                            Priority::High, nowMs, true);
                auto exitCb = onExitToMenu_;
                stop();
                if (exitCb) exitCb();
                return;
            }
            if (nowMs < nextRetryAttachMs_) return;
            nextRetryAttachMs_ = nowMs + 250;
        }
        if (!bridge_->readSnapshot(snap, nowMs)) return;

        bool firstConnect = !everConnected_;
        everConnected_ = true;
        uint32_t pid = bridge_->targetProcessId();
        if (pid != 0 && pid != activeHookPid_) {
            activeHookPid_ = pid;
            input_.setHookTargetPid(activeHookPid_);
        }
        cur_ = snap;
        if (firstConnect) {
            if (onHideAppWindow_) onHideAppWindow_();
            bridge_->focusGameWindow();
        }
        if (cur_.lookSide == desiredLookSide_) {
            desiredLookUntilMs_ = 0;
        } else if (nowMs < desiredLookUntilMs_) {
            cur_.lookSide = desiredLookSide_;
        }
        if (firstConnect && prevFrame_ == -1 && cur_.frame < 0) {
            sayNight("status",
                     prefs_.english
                         ? "Connected to Five Nights at Freddy's."
                         : "Conectado a Five Nights at Freddy's.",
                     Priority::High, nowMs, true);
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
        } else if (cur_.frame == 1 && pendingIntent_ != LaunchIntent::None) {
            LaunchIntent toLaunch = pendingIntent_;
            pendingIntent_ = LaunchIntent::None;
            bridge_->sendTitleOption(toLaunch);
        }
    }

    if (cur_.frame == 3) {
        processOfficeTick(nowMs);
        processTutorialTick(nowMs);
    }
}

void NightController::togglePause(bool paused, int64_t nowMs) {
    if (!bridge_ || paused_ == paused) return;
    paused_ = paused;
    pauseFocus_ = 0;

    if (paused_) {
        pauseStartedMs_ = nowMs;
        // Release any held light so nothing drains on resume.
        if (contextLightHeld_) {
            bridge_->sendSetLight(contextLightSide_, false);
            contextLightHeld_ = false;
        }
        // Keep the LL hook alive in PauseMenu mode (only captures if FNAF window remains foreground).
        input_.setMode(InputMode::PauseMenu);
        if (!bridge_->isPractice()) {
            uint32_t pid = bridge_->targetProcessId();
            if (pid != 0) input_.setHookTargetPid(pid);
        }
        // Focus our window BEFORE suspending FNAF so Windows switches foreground cleanly without deadlocking.
        if (onFocusAppWindow_) onFocusAppWindow_();
        bridge_->setPaused(true);
        speech_.say("pause",
                    prefs_.english
                        ? "Pause. The night is paused: time and power are frozen. Continue the night."
                        : "Pausa. La noche está detenida: la hora y la batería no avanzan. Continuar la noche.",
                    Priority::High, nowMs, true);
    } else {
        if (pauseStartedMs_ > 0 && callStartMs_ > 0) {
            callStartMs_ += (nowMs - pauseStartedMs_);
        }
        pauseStartedMs_ = 0;
        // Switch back to Night mode and ensure LL hook is active BEFORE resuming FNAF.
        input_.setMode(InputMode::Night);
        if (!bridge_->isPractice()) {
            uint32_t pid = bridge_->targetProcessId();
            if (pid != 0) input_.setHookTargetPid(pid);
        }
        bridge_->setPaused(false);
        if (!bridge_->isPractice()) {
            if (onHideAppWindow_) onHideAppWindow_();
            bridge_->focusGameWindow();
        }
        if (cur_.frame == 3 && cur_.viewing > 0) {
            std::string rmsg = (prefs_.english ? "Resuming. " : "Continuando. ")
                             + describeCamera(cur_.viewing, false);
            speech_.say("pause", rmsg, Priority::High, nowMs, true);
        } else {
            speech_.say("pause",
                        prefs_.english ? "Resuming." : "Continuando.",
                        Priority::High, nowMs, true);
        }
    }
}

void NightController::announcePauseFocus(int64_t nowMs) {
    if (!paused_) return;
    bool en = prefs_.english;
    std::string itemText;
    if (pauseFocus_ == 0) {
        itemText = en ? "Continue the night" : "Continuar la noche";
    } else if (pauseFocus_ == 1) {
        itemText = en ? "Read current state and description" : "Leer estado actual y descripción";
    } else if (pauseFocus_ == 2) {
        itemText = en ? "Read full call for this night" : "Leer llamada completa de esta noche";
    } else if (pauseFocus_ == 3) {
        itemText = std::string(en ? "Phone call subtitles: " : "Subtítulos de llamadas: ")
                 + (prefs_.callSubtitles ? (en ? "on" : "activado") : (en ? "off" : "desactivado"));
    } else if (pauseFocus_ == 4) {
        const char* det = (prefs_.detail == 0) ? (en ? "minimal" : "mínimo")
                        : (prefs_.detail == 1) ? "normal"
                                               : (en ? "full" : "completo");
        itemText = std::string(en ? "Detail level: " : "Nivel de detalle: ") + det;
    } else if (pauseFocus_ == 5) {
        itemText = en ? "Read night controls" : "Escuchar controles de la noche";
    } else if (pauseFocus_ == 6) {
        itemText = en ? "Help and tutorials" : "Ayuda y tutoriales";
    } else {
        itemText = en ? "Return to main menu" : "Volver al menú principal";
    }
    speech_.say("pause", itemText, Priority::High, nowMs, true);
}

void NightController::handlePauseAction(Action action, int64_t nowMs) {
    static constexpr int kPauseItems = 8;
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
            AudioCues::playMenuBlip(prefs_.cueVolume);
        } else if (pauseFocus_ == 4) {
            int d = (action == Action::Right) ? 1 : -1;
            prefs_.detail = (prefs_.detail + d + 3) % 3;
            AudioCues::playMenuBlip(prefs_.cueVolume);
        } else {
            AudioCues::playBoundaryBlip(prefs_.cueVolume);
        }
        break;
    case Action::Back:
    case Action::Pause:
        togglePause(false, nowMs);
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
            speech_.say("pause", callFullTranscript(cur_.nightNumber, prefs_.english), Priority::High, nowMs, true);
        } else if (pauseFocus_ == 3) {
            prefs_.callSubtitles = !prefs_.callSubtitles;
            break;
        } else if (pauseFocus_ == 4) {
            prefs_.detail = (prefs_.detail + 1) % 3;
            break;
        } else if (pauseFocus_ == 5) {
            speakQuickNightControls(nowMs);
        } else if (pauseFocus_ == 6) {
            if (onOpenPauseHelp_) {
                onOpenPauseHelp_();
            }
        } else {
            if (bridge_) bridge_->returnToMenu();
            stop();
            speech_.say("menu", prefs_.english ? "Back to the main menu." : "Volviendo al menú principal.", Priority::High, nowMs, true);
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
        bool en = prefs_.english;
        std::string where = targetSide < 0 ? (en ? "left." : "a la izquierda.")
                          : targetSide > 0 ? (en ? "right." : "a la derecha.")
                                           : (en ? "at the center." : "al centro.");
        sayNight("look", std::string(en ? "You are already looking " : "Ya estás mirando ") + where, Priority::Normal, nowMs, true);
        return;
    }
    desiredLookSide_ = targetSide;
    desiredLookUntilMs_ = nowMs + 900;
    handleLookAction(targetSide, nowMs);
}

void NightController::handleLookAction(int targetSide, int64_t nowMs) {
    if (!bridge_) return;
    bool en = prefs_.english;
    if (cur_.lookSide == targetSide) {
        std::string where = targetSide < 0 ? (en ? "left." : "a la izquierda.")
                          : targetSide > 0 ? (en ? "right." : "a la derecha.")
                                           : (en ? "at the center." : "al centro.");
        sayNight("look", std::string(en ? "You are already looking " : "Ya estás mirando ") + where, Priority::Normal, nowMs, true);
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
    if (prefs_.detail == 0) {
        msg = targetSide < 0
            ? (std::string(en ? "Left, " : "Izquierda, ") + describeDoor(cur_.leftDoor) + ".")
            : targetSide > 0
                ? (std::string(en ? "Right, " : "Derecha, ") + describeDoor(cur_.rightDoor) + ".")
                : (en ? "Center." : "Centro.");
    } else {
        msg = targetSide < 0
            ? (std::string(en ? "Left door, " : "Puerta izquierda, ") + describeDoor(cur_.leftDoor) + ".")
            : targetSide > 0
                ? (std::string(en ? "Right door, " : "Puerta derecha, ") + describeDoor(cur_.rightDoor) + ".")
                : (en ? "Center." : "Centro.");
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
    bool en = prefs_.english;
    if (cur_.powerDown) {
        sayNight("cam",
                 en ? "Could not open the monitor." : "No se pudo abrir el monitor.",
                 Priority::High, nowMs, true);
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
        AudioCues::playMenuBlip(prefs_.cueVolume);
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
    AudioCues::playMenuBlip(prefs_.cueVolume);
    bridge_->sendSetMonitor(open);
}

void NightController::handleDirectCamera(int camIndex, int64_t nowMs) {
    if (!bridge_ || cur_.powerDown) {
        sayNight("cam", prefs_.english ? "Can't switch cameras right now." : "No se puede cambiar de cámara ahora.", Priority::High, nowMs, true);
        return;
    }
    // Number keys only switch cameras while the monitor is already open.
    if (cur_.viewing <= 0) {
        return;
    }
    int targetViewing = camIndexToViewing(camIndex);
    if (cur_.viewing == targetViewing && (desiredCamIndex_ < 0 || nowMs >= desiredCamUntilMs_ || desiredCamIndex_ == camIndex)) {
        AudioCues::playMenuBlip(prefs_.cueVolume);
        sayNight("cam", describeCamera(cur_.viewing, false), Priority::High, nowMs, true);
        return;
    }

    desiredCamIndex_ = camIndex;
    desiredCamUntilMs_ = nowMs + 1500;
    pendingDirectCam_ = -1;
    pendingCamReadyMs_ = 0;
    if (!bridge_->sendSelectCamera(camIndex)) {
        sayNight("cam", prefs_.english ? "Can't switch cameras right now." : "No se puede cambiar de cámara ahora.", Priority::High, nowMs, true);
        return;
    }
    lastCamIndex_ = camIndex;
    AudioCues::playMenuBlip(prefs_.cueVolume);
}

void NightController::handleContextDoor(int64_t nowMs) {
    bool en = prefs_.english;
    if (cur_.lookSide == 0) {
        std::string leftKey = vkToDisplayName(prefs_.keys.lookLeft, en);
        std::string rightKey = vkToDisplayName(prefs_.keys.lookRight, en);
        std::string msg = en
            ? ("Center. Left door " + describeDoor(cur_.leftDoor)
               + ", right door " + describeDoor(cur_.rightDoor)
               + ". Look to a door with " + leftKey + " or " + rightKey + " to use it.")
            : ("Centro. Puerta izquierda " + describeDoor(cur_.leftDoor)
               + ", puerta derecha " + describeDoor(cur_.rightDoor)
               + ". Gira hacia una puerta con " + leftKey + " o " + rightKey + " para usarla.");
        sayNight("door", msg, Priority::Normal, nowMs, true);
        return;
    }
    handleDoor(cur_.lookSide, nowMs);
}

void NightController::speakQuickNightControls(int64_t nowMs) {
    bool en = prefs_.english;
    const auto& k = prefs_.keys;
    std::string leftK = vkToDisplayName(k.lookLeft, en);
    std::string rightK = vkToDisplayName(k.lookRight, en);
    std::string centerK = vkToDisplayName(k.lookCenter, en);
    std::string monK = vkToDisplayName(k.toggleMonitor, en);
    std::string doorK = vkToDisplayName(k.door, en);
    std::string lightK = vkToDisplayName(k.light, en);
    std::string muteK = vkToDisplayName(k.muteCall, en);
    std::string timeK = vkToDisplayName(k.queryTime, en);
    std::string pwrK = vkToDisplayName(k.queryPower, en);
    std::string statK = vkToDisplayName(k.queryStatus, en);
    std::string descK = vkToDisplayName(k.describeScene, en);
    std::string transK = vkToDisplayName(k.callTranscript, en);
    std::string hintK = vkToDisplayName(k.tacticalHint, en);
    std::string noseK = vkToDisplayName(k.honkNose, en);
    std::string repK = vkToDisplayName(k.repeat, en);
    std::string pauseK = vkToDisplayName(k.pause, en);

    std::string msg = en
        ? ("Night controls: " + leftK + " and " + rightK + " turn step by step through the center to the doors, or switch cameras. "
           + centerK + " looks center or repeats the camera. "
           + monK + " toggles the camera monitor. "
           + doorK + " opens or closes the door you are looking at. "
           + "Hold " + lightK + " to turn on the light on the side you are looking at, release to turn it off. "
           + "When the monitor is open, keys 1 through 9, 0 and minus jump between cameras. "
           + muteK + " mutes the call, " + transK + " reads the full call, " + hintK + " gives a tactical hint, "
           + timeK + " time, " + pwrK + " power, " + statK + " summary, " + descK + " describe view, "
           + noseK + " honk Freddy's nose, " + repK + " repeat, Control silence, " + pauseK + " pause (or Escape in the office), where you can also open Help and tutorials.")
        : ("Controles de la noche: " + leftK + " y " + rightK + " giran pasando por el centro hacia cada puerta, o cambian de cámara. "
           + centerK + " mira al centro o repite la cámara. "
           + monK + " abre o cierra el monitor de cámaras. "
           + doorK + " abre o cierra la puerta que estás mirando. "
           + "Mantén presionada " + lightK + " para encender la luz del lado que estás mirando y suéltala para apagarla. "
           + "Con el monitor abierto, las teclas 1 al 9, 0 y guion cambian de cámara. "
           + muteK + " mutea la llamada, " + transK + " lee la llamada completa, " + hintK + " da un consejo táctico, "
           + timeK + " hora, " + pwrK + " batería, " + statK + " resumen, " + descK + " describir vista, "
           + noseK + " tocar la nariz de Freddy, " + repK + " repetir, Control callar, " + pauseK + " pausa (o Escape en la oficina), donde también tienes Ayuda y tutoriales.");
    sayNight("help", msg, Priority::High, nowMs, true);
}

std::string NightController::buildTacticalHint() const {
    bool en = prefs_.english;
    std::string leftK = vkToDisplayName(prefs_.keys.lookLeft, en);
    std::string rightK = vkToDisplayName(prefs_.keys.lookRight, en);
    std::string monK = vkToDisplayName(prefs_.keys.toggleMonitor, en);
    std::string doorK = vkToDisplayName(prefs_.keys.door, en);
    std::string lightK = vkToDisplayName(prefs_.keys.light, en);

    if (bridge_ && bridge_->isTutorial()) {
        int st = bridge_->tutorialStep();
        bool sub = (st == 3 && tutorialSubPrompted3_) || (st == 4 && tutorialSubPrompted4_);
        return tutorialPromptForStep(st, sub);
    }
    if (cur_.powerDown) {
        return en
            ? "Hint: the power is out. Doors, lights and monitor no longer respond. Wait and see if 6 AM arrives before Freddy attacks."
            : "Consejo: se agotó la batería. Las puertas, las luces y el monitor ya no responden. Espera a ver si llegan las 6 AM antes de que ataque Freddy.";
    }
    if (cur_.goldenFreddyOffice) {
        return en
            ? ("Urgent hint: Golden Freddy is in your office! Open the monitor right now with " + monK + " to make him disappear.")
            : ("Consejo urgente: ¡Freddy dorado está en la oficina! Abre el monitor de inmediato con " + monK + " para que desaparezca.");
    }
    if (cur_.foxProgress == 4) {
        return en
            ? ("Urgent hint: Foxy is sprinting down the left hall! Turn to the LEFT door with " + leftK + " and close it immediately with " + doorK + ".")
            : ("Consejo urgente: ¡Foxy está corriendo por el pasillo izquierdo! Mira hacia la puerta IZQUIERDA con " + leftK + " y ciérrala de inmediato con " + doorK + ".");
    }
    if (cur_.controlRoomView == 1) {
        return (cur_.leftDoor == 2)
            ? (en ? ("Hint: Bonnie is outside the left door, and it is closed. Wait a few seconds, check with the light (" + lightK + "), and open it when he leaves to save power.")
                  : ("Consejo: Bonnie está en la puerta izquierda, pero la puerta está cerrada. Espera unos segundos; cuando quieras ahorrar batería, revisa con la luz (" + lightK + ") para confirmar si ya se fue."))
            : (en ? ("Urgent hint: Bonnie is at the left door! Look left with " + leftK + " and close the door with " + doorK + ".")
                  : ("Consejo urgente: ¡Bonnie está en la puerta izquierda! Mira a la izquierda con " + leftK + " y cierra la puerta con " + doorK + "."));
    }
    if (cur_.controlRoomView == 3) {
        return (cur_.rightDoor == 2)
            ? (en ? ("Hint: Chica is outside the right window, and the right door is closed. Wait a few seconds and check with the light (" + lightK + ") before opening.")
                  : ("Consejo: Chica está en la ventana derecha, pero la puerta derecha está cerrada. Espera unos segundos y revisa con la luz (" + lightK + ") antes de abrir."))
            : (en ? ("Urgent hint: Chica is at the right window! Look right with " + rightK + " and close the door with " + doorK + ".")
                  : ("Consejo urgente: ¡Chica está en la ventana derecha! Mira a la derecha con " + rightK + " y cierra la puerta con " + doorK + "."));
    }
    if (cur_.leftDoor == 2 || cur_.rightDoor == 2) {
        return en
            ? ("Hint: you have a closed door draining power (usage " + std::to_string(cur_.usageBars)
               + " bars, power " + std::to_string(cur_.powerPercent)
               + " percent). Look at that door, turn on the light with " + lightK + ", and if nobody is there, open it with " + doorK + " to save battery.")
            : ("Consejo: tienes una puerta cerrada gastando batería (consumo " + std::to_string(cur_.usageBars)
               + " barras, batería " + std::to_string(cur_.powerPercent)
               + " por ciento). Mira hacia esa puerta, enciende la luz con " + lightK + ", y si no hay nadie, ábrela con " + doorK + " para ahorrar energía.");
    }
    if (cur_.viewing > 0) {
        return en
            ? ("Hint: the monitor is open and draining power. Check camera 1C with key 3 to keep Foxy calm, then close the monitor with " + monK + " and check both door lights.")
            : ("Consejo: el monitor está abierto y consume batería. Pulsa 3 para revisar a Foxy en la cámara 1C (Pirate Cove), y después cierra el monitor con " + monK + " para ahorrar batería y revisar las luces.");
    }
    if (cur_.foxProgress == 3) {
        return en
            ? ("Hint: Pirate Cove is empty! Foxy left the curtain. Be ready to look left with " + leftK + " and close the door with " + doorK + " if you check camera 2A (key 4) and hear his three beeps.")
            : ("Consejo: ¡Pirate Cove está vacía! Foxy salió de la cortina. Prepárate para mirar a la izquierda con " + leftK + " y cerrar la puerta con " + doorK + " si revisas la cámara 2A (tecla 4) y escuchas los tres pitidos.");
    }
    return en
        ? ("Hint: everything looks calm (power " + std::to_string(cur_.powerPercent)
           + " percent, usage " + std::to_string(cur_.usageBars)
           + "). Follow the basic loop: 1) look left with " + leftK + " and check the light with " + lightK + "; 2) return through center and look right with " + rightK + " to check the light with " + lightK + "; 3) open the monitor with " + monK + " and press 3 for Foxy on 1C; 4) close the monitor right away to save power. Only close a door if you spot someone or hear Foxy running.")
        : ("Consejo: todo está tranquilo por ahora (batería " + std::to_string(cur_.powerPercent)
           + " por ciento, consumo " + std::to_string(cur_.usageBars)
           + "). Sigue el ciclo básico: 1) mira a la izquierda con " + leftK + " y enciende la luz con " + lightK + "; 2) pasa por el centro hacia la derecha con " + rightK + " y enciende la luz con " + lightK + "; 3) abre el monitor con " + monK + " y pulsa 3 para revisar a Foxy en 1C; 4) cierra el monitor enseguida para ahorrar batería. Solo cierra una puerta si ves a alguien con la luz o escuchas a Foxy.");
}

std::string NightController::tutorialPromptForStep(int step, bool subPrompt) const {
    bool en = prefs_.english;
    std::string leftK = vkToDisplayName(prefs_.keys.lookLeft, en);
    std::string rightK = vkToDisplayName(prefs_.keys.lookRight, en);
    std::string monK = vkToDisplayName(prefs_.keys.toggleMonitor, en);
    std::string doorK = vkToDisplayName(prefs_.keys.door, en);
    std::string lightK = vkToDisplayName(prefs_.keys.light, en);
    std::string hintK = vkToDisplayName(prefs_.keys.tacticalHint, en);
    std::string pauseK = vkToDisplayName(prefs_.keys.pause, en);

    switch (step) {
    case 0:
        return en
            ? ("Guided tutorial, step 1 of 6. Battery, clock and enemies are frozen so you can learn calmly. Your goal each night is to survive from 12 AM to 6 AM by checking the two doors and the cameras. First, press " + leftK + " to look at the left door.")
            : ("Tutorial guiado, paso 1 de 6. La batería, la hora y los enemigos están detenidos para que practiques con calma. En una partida real tu objetivo es sobrevivir de 12 AM a 6 AM vigilando las dos puertas y las cámaras. Primero, pulsa " + leftK + " para mirar la puerta izquierda.");
    case 1:
        return en
            ? ("Step 2 of 6. Good! You are facing the left door. Notice you can't see into the dark hall until you turn on the light. Hold " + lightK + " to turn on the left hall light and check if someone is there, then release it.")
            : ("Paso 2 de 6. ¡Bien! Estás mirando la puerta izquierda. No puedes ver el pasillo oscuro hasta encender la luz. Mantén presionada " + lightK + " para encender la luz izquierda y comprobar si hay alguien, y luego suéltala.");
    case 2:
        return en
            ? ("Step 3 of 6. You spotted Bonnie at the left door! When someone is right there, close the door immediately so they can't get in. Press " + doorK + " to close the left door.")
            : ("Paso 3 de 6. ¡Viste a Bonnie en la puerta izquierda! Cuando alguien está justo ahí, cierra la puerta enseguida para que no entre. Pulsa " + doorK + " para cerrar la puerta izquierda.");
    case 3:
        if (subPrompt) {
            return en
                ? ("Great! Opening unused doors saves battery. Now something moved on the right side. Press " + rightK + " to return to the center, press " + rightK + " again to look at the right door, and then hold " + lightK + " to turn on the right light.")
                : ("¡Bien! Abrir la puerta cuando ya se fue ahorra batería. Ahora se escuchó algo del lado derecho. Pulsa " + rightK + " para volver al centro, vuelve a pulsar " + rightK + " para mirar la puerta derecha y después mantén presionada " + lightK + " para encender la luz.");
        }
        return en
            ? ("Step 4 of 6. Awesome, Bonnie left! Never keep a door closed longer than needed because it drains power fast. Press " + doorK + " to open the left door again.")
            : ("Paso 4 de 6. ¡Excelente, Bonnie se fue! Nunca dejes una puerta cerrada más tiempo del necesario porque consume mucha batería. Pulsa " + doorK + " para abrir de nuevo la puerta izquierda.");
    case 4:
        if (subPrompt) {
            return en
                ? ("Great, Chica left! Now let's check the cameras. Press " + monK + " to open the monitor, then press 3 to switch to camera 1C, Pirate Cove, where Foxy hides.")
                : ("¡Bien, Chica se fue! Ahora probemos las cámaras. Pulsa " + monK + " para abrir el monitor y después pulsa 3 para ir a la cámara 1C, Pirate Cove, donde se esconde Foxy.");
        }
        return en
            ? ("Step 5 of 6. You spotted Chica at the right window! Press " + doorK + " to close the right door and block her.")
            : ("Paso 5 de 6. ¡Viste a Chica en la ventana derecha! Pulsa " + doorK + " para cerrar la puerta derecha y bloquearla.");
    case 5:
        return en
            ? ("Step 6 of 6. You are viewing Pirate Cove, camera 1C. Checking this camera occasionally slows Foxy down, while keeping the monitor closed saves power. Now close the monitor with " + monK + ". Next you will hear 3 beeps on the left: that means Foxy is running! Look at the LEFT door with " + leftK + " and close it immediately with " + doorK + ".")
            : ("Paso 6 de 6. Estás en Pirate Cove, cámara 1C. Revisar esta cámara de vez en cuando frena a Foxy, y mantener el monitor cerrado ahorra batería. Ahora cierra el monitor con " + monK + ". En cuanto lo cierres escucharás 3 pitidos a la izquierda: eso avisa que Foxy viene corriendo. Mira hacia la puerta IZQUIERDA con " + leftK + " y ciérrala enseguida con " + doorK + ".");
    default:
        return en
            ? ("Congratulations! You completed the guided tutorial. You now know how to look at both doors, check lights, save power by reopening doors, check Foxy on camera 1C, and block Foxy's rush. Press Escape or " + pauseK + " to return to the main menu, and remember you can press " + hintK + " for a tactical hint in any real night.")
            : ("¡Felicidades! Completaste el tutorial guiado. Ya sabes mirar las puertas, usar las luces, ahorrar batería abriendo puertas vacías, revisar a Foxy en la cámara 1C y frenar su carrera. Pulsa Escape o " + pauseK + " para volver al menú principal, y recuerda que en cualquier noche real puedes pulsar " + hintK + " para pedir un consejo táctico.");
    }
}

void NightController::processTutorialTick(int64_t nowMs) {
    if (!bridge_ || !bridge_->isTutorial()) return;
    bool en = prefs_.english;
    std::string leftK = vkToDisplayName(prefs_.keys.lookLeft, en);
    std::string doorK = vkToDisplayName(prefs_.keys.door, en);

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
                 en
                     ? ("Almost! In a real night Foxy would have caught you. Let's try again with no penalty: when you hear the three left beeps, look at the LEFT door with " + leftK + " and close it with " + doorK + ".")
                     : ("¡Casi! En una partida real Foxy te habría atrapado. Intentemos de nuevo sin perder: cuando escuches los tres pitidos a la izquierda, mira hacia la puerta IZQUIERDA con " + leftK + " y ciérrala con " + doorK + "."),
                 Priority::High, nowMs, true);
    } else if (step == 5 && cur_.foxProgress == 4) {
        tutorialSubPrompted5_ = false;
    }
    prevTutorialFoxProgress_ = cur_.foxProgress;
}

void NightController::handleDoor(int side, int64_t nowMs) {
    if (!bridge_) return;
    bool en = prefs_.english;
    if (cur_.viewing > 0) {
        sayNight("door",
                 en ? "Close the monitor to use the doors." : "Cierra el monitor para usar las puertas.",
                 Priority::High, nowMs, true);
        return;
    }
    if (cur_.lookSide != side) {
        sayNight("door",
                 en ? "Look at that door first to use it." : "Primero mira hacia esa puerta para usarla.",
                 Priority::High, nowMs, true);
        return;
    }
    if (cur_.powerDown || (side < 0 && !cur_.leftResponsive) || (side > 0 && !cur_.rightResponsive)) {
        sayNight("door",
                 side < 0
                     ? (en ? "The left door is not responding." : "La puerta izquierda no responde.")
                     : (en ? "The right door is not responding." : "La puerta derecha no responde."),
                 Priority::High, nowMs, true);
        return;
    }
    bridge_->sendToggleDoor(side);
}

void NightController::handleLight(int side, bool on, int64_t nowMs) {
    if (!bridge_) return;
    bool en = prefs_.english;
    if (on) {
        if (cur_.viewing > 0) {
            sayNight("light",
                     en ? "Close the monitor to use the lights." : "Cierra el monitor para usar las luces.",
                     Priority::High, nowMs, true);
            return;
        }
        if (cur_.lookSide == 0 || side == 0) {
            sayNight("light",
                     en ? "You are at the center. Look at a door to use the light." : "Estás en el centro. Gira hacia una puerta para usar la luz.",
                     Priority::Normal, nowMs, true);
            return;
        }
        if (cur_.lookSide != side) {
            sayNight("light",
                     en ? "Look at that door first to use the light." : "Primero mira hacia esa puerta para usar la luz.",
                     Priority::High, nowMs, true);
            return;
        }
        if (cur_.powerDown || (side < 0 && !cur_.leftResponsive) || (side > 0 && !cur_.rightResponsive)) {
            sayNight("light",
                     side < 0
                         ? (en ? "The left light won't turn on." : "La luz izquierda no enciende.")
                         : (en ? "The right light won't turn on." : "La luz derecha no enciende."),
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
    bool en = prefs_.english;
    if (lastEndedFrame_ == 9) {
        return en
            ? "Title screen. You completed all five nights and unlocked the sixth night. Press Escape to return to the FNAF Access main menu, or Enter or Space to continue night 5."
            : "Pantalla de título. Completaste las cinco noches y desbloqueaste la sexta noche. Pulsa Escape para volver al menú principal de FNAF Access, o Enter o Espacio para continuar en la noche 5.";
    }
    if (lastEndedFrame_ == 11) {
        return en
            ? "Title screen. You completed the sixth night and unlocked Custom Night. Press Escape to return to the FNAF Access main menu, or Enter or Space to play the sixth night again."
            : "Pantalla de título. Completaste la sexta noche y desbloqueaste la noche personalizada. Pulsa Escape para volver al menú principal de FNAF Access, o Enter o Espacio para volver a jugar la sexta noche.";
    }
    if (lastEndedFrame_ == 13) {
        return en
            ? "Title screen. You completed Custom Night. Press Escape to return to the FNAF Access main menu, or Enter or Space to open it again."
            : "Pantalla de título. Completaste la noche personalizada. Pulsa Escape para volver al menú principal de FNAF Access, o Enter o Espacio para volver a abrirla.";
    }
    if (sessionIntent_ == LaunchIntent::SixthNight) {
        return en
            ? "Title screen. Press Enter or Space to retry the sixth night, or Escape to return to the FNAF Access main menu."
            : "Pantalla de título. Pulsa Enter o Espacio para reintentar la sexta noche, o Escape para volver al menú principal de FNAF Access.";
    }
    if (sessionIntent_ == LaunchIntent::CustomNight) {
        return en
            ? "Title screen. Press Enter or Space to open Custom Night again, or Escape to return to the FNAF Access main menu."
            : "Pantalla de título. Pulsa Enter o Espacio para volver a la noche personalizada, o Escape para volver al menú principal de FNAF Access.";
    }
    SaveProgress sp = readFnafSaveFile();
    if (sp.exists) {
        return en
            ? ("Title screen. Saved progress: night " + std::to_string(sp.level) + ". Press Enter or Space to continue night " + std::to_string(sp.level) + ", or Escape to return to the FNAF Access main menu.")
            : ("Pantalla de título. Progreso guardado: noche " + std::to_string(sp.level) + ". Pulsa Enter o Espacio para continuar en la noche " + std::to_string(sp.level) + ", o Escape para volver al menú principal de FNAF Access.");
    }
    return en
        ? "Title screen. Press Enter or Space to continue your saved game, or Escape to return to the FNAF Access main menu."
        : "Pantalla de título. Pulsa Enter o Espacio para continuar tu partida guardada, o Escape para volver al menú principal de FNAF Access.";
}

void NightController::handleAction(Action action, int64_t nowMs) {
    if (!bridge_) return;
    bool en = prefs_.english;

    if (paused_) {
        handlePauseAction(action, nowMs);
        return;
    }

    // Outside Frame 3 (warning, title, newspaper, 6 AM, game over, custom night):
    if (cur_.frame != 3) {
        if (action == Action::Help) {
            speakQuickNightControls(nowMs);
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
                    sayNight("frame", en ? "Starting the sixth night..." : "Iniciando la sexta noche...", Priority::High, nowMs, true);
                } else if (retry == LaunchIntent::CustomNight) {
                    sayNight("frame", en ? "Opening Custom Night..." : "Abriendo la noche personalizada...", Priority::High, nowMs, true);
                } else {
                    sayNight("frame", en ? "Continuing your saved game..." : "Continuando tu partida guardada...", Priority::High, nowMs, true);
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
                sayNight("call",
                         en ? "Call mute queued: it will hang up as soon as the button appears."
                            : "Mutear llamada activado: se colgará en cuanto aparezca el botón.",
                         Priority::High, nowMs, true);
            } else {
                sayNight("call", en ? "Call hung up." : "Llamada colgada.", Priority::High, nowMs, true);
            }
        } else if (callSubtitlesActive_) {
            callMutedByUser_ = true;
            callSubtitlesActive_ = false;
            callStartMs_ = 0;
            callCueIndex_ = 0;
            sayNight("call",
                     en ? "Call subtitles stopped." : "Subtítulos de la llamada detenidos.",
                     Priority::High, nowMs, true);
        } else if (callMutedByUser_) {
            sayNight("call",
                     en ? "The call is already muted." : "La llamada ya está muteada.",
                     Priority::Normal, nowMs, true);
        } else {
            sayNight("call", en ? "No active call." : "No hay llamada activa.", Priority::Normal, nowMs, true);
        }
        return;
    case Action::CallTranscript:
        sayNight("subtitle", callFullTranscript(cur_.nightNumber, en), Priority::High, nowMs, true);
        return;
    case Action::TacticalHint:
        sayNight("hint", buildTacticalHint(), Priority::High, nowMs, true);
        return;
    case Action::HonkNose:
        if (cur_.viewing <= 0 && !cur_.powerDown) {
            bridge_->sendHonkNose();
            if (bridge_->isPractice()) {
                AudioCues::playNoseHonk(prefs_.cueVolume);
                sayNight("nose", en ? "Honk!" : "¡Bocina de Freddy!", Priority::Normal, nowMs, true);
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
            std::string monK = vkToDisplayName(prefs_.keys.toggleMonitor, en);
            std::string msg = describeCamera(cur_.viewing, false)
                            + (en ? (" Press " + monK + " or Escape to return to the office doors.")
                                  : (" Para volver a las puertas, pulsa " + monK + " o Escape."));
            sayNight("cam", msg, Priority::High, nowMs, true);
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
            std::string monK = vkToDisplayName(prefs_.keys.toggleMonitor, en);
            sayNight("light",
                     en ? ("Press " + monK + " or Escape to return to the office doors and use the lights.")
                        : ("Para volver a las puertas y usar las luces, pulsa " + monK + " o Escape."),
                     Priority::High, nowMs, true);
        } else if (cur_.lookSide == 0) {
            sayNight("light",
                     en ? "You are at the center. Look at a door to use the light."
                        : "Estás en el centro. Gira hacia una puerta para usar la luz.",
                     Priority::Normal, nowMs, true);
        } else {
            bool currentlyOn = (cur_.lookSide < 0) ? cur_.lightLeft : cur_.lightRight;
            handleLight(cur_.lookSide, !currentlyOn, nowMs);
        }
        return;
    case Action::LightContextDown:
        if (cur_.viewing > 0) {
            std::string monK = vkToDisplayName(prefs_.keys.toggleMonitor, en);
            sayNight("light",
                     en ? ("Press " + monK + " or Escape to return to the office doors and use the lights.")
                        : ("Para volver a las puertas y usar las luces, pulsa " + monK + " o Escape."),
                     Priority::High, nowMs, true);
        } else if (cur_.lookSide == 0) {
            sayNight("light",
                     en ? "You are at the center. Look at a door to use the light."
                        : "Estás en el centro. Gira hacia una puerta para usar la luz.",
                     Priority::Normal, nowMs, true);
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
    bool en = prefs_.english;
    std::string mode = (bridge_ && bridge_->isPractice())
        ? (en ? "PRACTICE SIMULATOR" : "SIMULADOR DE PRÁCTICA")
        : (en ? "STEAM LIVE" : "STEAM EN VIVO");
    if (paused_) {
        return mode + " — " + (en ? "PAUSED" : "EN PAUSA") + "\n\n" + pauseMenuText();
    }
    std::string s = mode + "\n";
    s += formatSummary() + "\n";
    if (cur_.viewing > 0) {
        s += describeCamera(cur_.viewing, false) + "\n";
    } else {
        std::string look = cur_.lookSide < 0 ? (en ? "Left" : "Izquierda")
                         : cur_.lookSide > 0 ? (en ? "Right" : "Derecha")
                                             : (en ? "Center" : "Centro");
        s += (en ? "View: " : "Vista: ") + look + " | "
           + (en ? "Left door: " : "Puerta izq: ") + describeDoor(cur_.leftDoor) + " | "
           + (en ? "Right door: " : "Puerta der: ") + describeDoor(cur_.rightDoor) + "\n";
    }
    if (!lastAnnouncement_.empty()) {
        s += "\n" + lastAnnouncement_;
    }
    return s;
}

std::string NightController::pauseMenuText() const {
    bool en = prefs_.english;
    std::string subLine = std::string(en ? "Phone call subtitles: " : "Subtítulos de llamadas: ")
                        + (prefs_.callSubtitles ? (en ? "on" : "activado") : (en ? "off" : "desactivado"));
    const char* det = (prefs_.detail == 0) ? (en ? "minimal" : "mínimo")
                    : (prefs_.detail == 1) ? "normal"
                                           : (en ? "full" : "completo");
    std::string detLine = std::string(en ? "Detail level: " : "Nivel de detalle: ") + det;

    std::string items[8] = {
        en ? "Continue the night" : "Continuar la noche",
        en ? "Read current state and description" : "Leer estado actual y descripción",
        en ? "Read full call for this night" : "Leer llamada completa de esta noche",
        subLine,
        detLine,
        en ? "Read night controls" : "Escuchar controles de la noche",
        en ? "Help and tutorials" : "Ayuda y tutoriales",
        en ? "Return to main menu" : "Volver al menú principal",
    };
    std::string out;
    for (int i = 0; i < 8; ++i) {
        out += (i == pauseFocus_ ? ">> " : "   ");
        out += items[i];
        out += "\n";
    }
    return out;
}

std::string NightController::hintBar() const {
    bool en = prefs_.english;
    std::string leftK = vkToDisplayName(prefs_.keys.lookLeft, en);
    std::string rightK = vkToDisplayName(prefs_.keys.lookRight, en);
    std::string monK = vkToDisplayName(prefs_.keys.toggleMonitor, en);
    std::string doorK = vkToDisplayName(prefs_.keys.door, en);
    std::string lightK = vkToDisplayName(prefs_.keys.light, en);
    std::string muteK = vkToDisplayName(prefs_.keys.muteCall, en);
    std::string pauseK = vkToDisplayName(prefs_.keys.pause, en);
    if (en) {
        return leftK + "/" + rightK + ": turn/cam   " + doorK + ": door   " + lightK + ": light   " + monK + ": monitor   " + muteK + ": mute   " + pauseK + "/Esc: pause";
    }
    return leftK + "/" + rightK + ": girar/cám   " + doorK + ": puerta   " + lightK + ": luz   " + monK + ": monitor   " + muteK + ": mutear   " + pauseK + "/Esc: pausa";
}

} // namespace fa
