#include "audio.h"
#include "call_subtitles.h"
#include "clickteam_bridge.h"
#include "death_log.h"
#include "game_bridge.h"
#include "i18n.h"
#include "input.h"
#include "locale.h"
#include "menu.h"
#include "night_state.h"
#include "practice_sim.h"
#include "prefs.h"
#include "speech.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <mmsystem.h>

#include <algorithm>
#include <clocale>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

namespace {

enum class AppMode {
    Menu,
    Night,
};

struct AppState {
    fa::Prefs prefs;
    std::string prefsPath;
    std::string deathLogPath;
    fa::SpeechBackend backend;
    fa::SpeechManager speech;
    fa::InputManager input;
    fa::DeathLog deathLog;
    fa::SteamProcessBridge* bridge = nullptr;
    fa::ClickteamBridge liveBridge;
    fa::PracticeSimBridge practiceBridge;
    fa::MenuController* menu = nullptr;
    fa::NightController* night = nullptr;
    AppMode mode = AppMode::Menu;
    bool pauseHelpOpen = false;
    bool activated = false;
    bool running = true;
    HWND hwnd = nullptr;
};

static AppState* gApp = nullptr;

static void enablePerMonitorDpiAwareness() {
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    if (user32) {
        using SetDpiCtxFn = BOOL(WINAPI*)(HANDLE);
        auto setCtx = reinterpret_cast<SetDpiCtxFn>(
            reinterpret_cast<void*>(GetProcAddress(user32, "SetProcessDpiAwarenessContext")));
        if (setCtx) {
            // DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2 = -4, PER_MONITOR_AWARE = -3
            if (setCtx(reinterpret_cast<HANDLE>(static_cast<intptr_t>(-4)))) return;
            if (setCtx(reinterpret_cast<HANDLE>(static_cast<intptr_t>(-3)))) return;
        }
    }
    SetProcessDPIAware();
}

static UINT querySystemDpi() {
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    if (user32) {
        using GetDpiFn = UINT(WINAPI*)();
        auto fn = reinterpret_cast<GetDpiFn>(
            reinterpret_cast<void*>(GetProcAddress(user32, "GetDpiForSystem")));
        if (fn) {
            UINT dpi = fn();
            if (dpi > 0) return dpi;
        }
    }
    return 96;
}

static int runProbeGame() {
    std::printf("=== FNAF Access Windows Live Process Probe ===\n");
    fa::ClickteamBridge cb;
    std::printf("%s", cb.probeReport().c_str());
    return 0;
}

static std::string getExeDir() {
    return fa::getExecutableDirUtf8();
}

static int runSimulateLive() {
    std::printf("=== FNAF Access Windows Live Gameplay Simulation ===\n");
    fa::ClickteamBridge cb;
    cb.setLogPath("fnaf_access_sim_debug.log");
    int failures = 0;

    auto waitAttach = [&]() -> bool {
        for (int i = 0; i < 40; ++i) {
            if (cb.attach()) return true;
            Sleep(250);
        }
        return false;
    };
    if (!waitAttach()) {
        std::printf("[FAIL] Could not attach to FiveNightsatFreddys.exe.\n");
        return 1;
    }

    auto pump = [&](int ms, fa::NightSnapshot& outSnap) {
        int64_t end = fa::nowMs() + ms;
        while (fa::nowMs() < end) {
            int64_t t = fa::nowMs();
            cb.tick(t);
            cb.readSnapshot(outSnap, t);
            Sleep(20);
        }
    };
    auto waitUntil = [&](int maxMs, fa::NightSnapshot& outSnap, auto pred) -> bool {
        int64_t end = fa::nowMs() + maxMs;
        while (fa::nowMs() < end) {
            int64_t t = fa::nowMs();
            cb.tick(t);
            if (cb.readSnapshot(outSnap, t) && pred(outSnap)) return true;
            Sleep(20);
        }
        return false;
    };
    auto check = [&](const char* label, bool ok, const fa::NightSnapshot& s) {
        std::printf("[%s] %s (f=%d hr=%d pwr=%d%% use=%d look=%d view=%d lD=%d rD=%d lL=%d rL=%d B/C/F=%d/%d/%d)\n",
                    ok ? "PASS" : "FAIL", label,
                    s.frame, s.hour, s.powerPercent, s.usageBars,
                    s.lookSide, s.viewing, s.leftDoor, s.rightDoor,
                    s.lightLeft ? 1 : 0, s.lightRight ? 1 : 0,
                    s.bonnieOnCam ? 1 : 0, s.chicaOnCam ? 1 : 0, s.freddyOnCam ? 1 : 0);
        if (!ok) failures++;
    };

    fa::NightSnapshot snap;
    // Wait up to 8s to reach Frame 1 (clicking through Frame 0 Warning if needed).
    if (cb.readSnapshot(snap, fa::nowMs()) && snap.frame == 0) {
        cb.sendClickContinue();
        pump(400, snap);
    }
    bool atTitle = waitUntil(8000, snap, [](const fa::NightSnapshot& s) { return s.frame == 1; });
    check("Reached Frame 1 (Title)", atTitle, snap);
    if (!atTitle) return 1;

    // Give Frame 1 ~900 ms to finish initializing (same as NightController's 850 ms settle).
    pump(900, snap);
    cb.sendTitleOption(fa::LaunchIntent::NewGame);
    bool enteredF3 = false;
    int64_t startWait = fa::nowMs();
    int64_t deadline = startWait + 22000;
    bool clickedAd = false;
    bool retriedTitle = false;
    while (fa::nowMs() < deadline) {
        int64_t t = fa::nowMs();
        cb.tick(t);
        if (cb.readSnapshot(snap, t)) {
            if (snap.frame == 1 && !retriedTitle && (t - startWait) > 2500) {
                retriedTitle = true;
                cb.sendTitleOption(fa::LaunchIntent::NewGame);
            } else if (snap.frame == 10 && !clickedAd) {
                clickedAd = true;
                pump(500, snap);
                cb.sendClickContinue();
            } else if (snap.frame == 3) {
                enteredF3 = true;
                break;
            }
        }
        Sleep(25);
    }
    check("Entered Frame 3 (Office)", enteredF3, snap);
    if (!enteredF3) return 1;

    pump(700, snap);
    bool initOk = (snap.hour == 12 || snap.hour == 0) && snap.powerPercent >= 95 &&
                  snap.usageBars == 1 && snap.lookSide == 0 && snap.viewing == 0 &&
                  snap.leftDoor == 0 && snap.rightDoor == 0 &&
                  !snap.lightLeft && !snap.lightRight;
    check("Initial Office state", initOk, snap);

    cb.sendLook(-1);
    check("Pan Left", waitUntil(2000, snap, [](const fa::NightSnapshot& s) { return s.lookSide == -1; }), snap);

    cb.sendToggleDoor(-1);
    check("Close Left Door (leftDoor==2, usage==2)",
          waitUntil(2500, snap, [](const fa::NightSnapshot& s) { return s.leftDoor == 2 && s.usageBars == 2; }), snap);

    cb.sendSetLight(-1, true);
    check("Left Light ON (lightLeft==1, usage==3)",
          waitUntil(2000, snap, [](const fa::NightSnapshot& s) { return s.lightLeft && s.usageBars == 3; }), snap);

    cb.sendSetLight(-1, false);
    check("Left Light OFF (lightLeft==0, usage==2)",
          waitUntil(2000, snap, [](const fa::NightSnapshot& s) { return !s.lightLeft && s.usageBars == 2; }), snap);

    cb.sendToggleDoor(-1);
    check("Open Left Door (leftDoor==0, usage==1)",
          waitUntil(2500, snap, [](const fa::NightSnapshot& s) { return s.leftDoor == 0 && s.usageBars == 1; }), snap);

    cb.sendLook(1);
    check("Pan Right", waitUntil(2500, snap, [](const fa::NightSnapshot& s) { return s.lookSide == 1; }), snap);

    cb.sendToggleDoor(1);
    check("Close Right Door (rightDoor==2, usage==2)",
          waitUntil(2500, snap, [](const fa::NightSnapshot& s) { return s.rightDoor == 2 && s.usageBars == 2; }), snap);

    cb.sendSetLight(1, true);
    check("Right Light ON (lightRight==1, usage==3)",
          waitUntil(2000, snap, [](const fa::NightSnapshot& s) { return s.lightRight && s.usageBars == 3; }), snap);

    cb.sendSetLight(1, false);
    check("Right Light OFF (lightRight==0, usage==2)",
          waitUntil(2000, snap, [](const fa::NightSnapshot& s) { return !s.lightRight && s.usageBars == 2; }), snap);

    cb.sendToggleDoor(1);
    check("Open Right Door (rightDoor==0, usage==1)",
          waitUntil(2500, snap, [](const fa::NightSnapshot& s) { return s.rightDoor == 0 && s.usageBars == 1; }), snap);

    cb.sendLook(0);
    check("Pan Center (lookSide==0)",
          waitUntil(2500, snap, [](const fa::NightSnapshot& s) { return s.lookSide == 0; }), snap);

    cb.sendSetMonitor(true);
    check("Open Monitor (viewing==1, B+C+F on 1A)",
          waitUntil(2500, snap, [](const fa::NightSnapshot& s) {
              return s.viewing == 1 && s.bonnieOnCam && s.chicaOnCam && s.freddyOnCam;
          }), snap);

    cb.sendSelectCamera(2);
    check("Switch Camera 1C (viewing==99)",
          waitUntil(2000, snap, [](const fa::NightSnapshot& s) { return s.viewing == 99; }), snap);

    cb.sendSelectCamera(9);
    check("Switch Camera 6 Kitchen (viewing==6)",
          waitUntil(2000, snap, [](const fa::NightSnapshot& s) { return s.viewing == 6; }), snap);

    cb.sendSetMonitor(false);
    check("Close Monitor (viewing==0)",
          waitUntil(2500, snap, [](const fa::NightSnapshot& s) { return s.viewing == 0; }), snap);

    // 19th check: wait for close animation to finish, then open monitor and select 2B (matching NightController).
    pump(700, snap);
    cb.sendSetMonitor(true);
    if (waitUntil(2500, snap, [](const fa::NightSnapshot& s) { return s.viewing > 0; })) {
        pump(200, snap);
        cb.sendSelectCamera(4);
    }
    check("Direct Camera 2B from office (viewing==22)",
          waitUntil(2500, snap, [](const fa::NightSnapshot& s) { return s.viewing == 22; }), snap);

    std::printf("=== Live simulation finished with %d failure(s) ===\n", failures);
    return failures == 0 ? 0 : 1;
}

static int runSelfTest() {
    std::printf("=== FNAF Access Windows C++ Self-Test ===\n");
    fa::LocaleManager::instance().loadDefaultDirs();
    int failures = 0;

    // 1. SpeechManager priority, deduplication, and interruption tests (no audio output).
    {
        fa::SpeechManager sm(nullptr);
        bool r1 = sm.say("power", "Bateria 90 por ciento", fa::Priority::Normal, 1000);
        bool r2 = sm.say("power", "Bateria 90 por ciento", fa::Priority::Normal, 1200);
        bool r3 = sm.say("power", "Bateria 80 por ciento", fa::Priority::Normal, 1200);
        bool r4 = sm.say("cam", "Camara 1A", fa::Priority::Low, 1300);
        bool r5 = sm.say("alert", "Foxy corriendo", fa::Priority::Critical, 1300);
        if (!r1 || r2 || !r3 || r4 || !r5) {
            std::printf("[FAIL] SpeechManager rules: r1=%d r2=%d r3=%d r4=%d r5=%d\n", r1, r2, r3, r4, r5);
            failures++;
        } else {
            std::printf("[PASS] SpeechManager priority/dedup/interrupt rules verified.\n");
        }
    }

    // 2. Foxy 3-beep stereo PCM synthesis (left channel must dominate right channel).
    {
        auto pcm = fa::AudioCues::buildFoxyBeeps(3, 1.0f);
        double sumL = 0.0, sumR = 0.0;
        for (size_t i = 0; i + 1 < pcm.size(); i += 2) {
            sumL += std::abs(static_cast<double>(pcm[i]));
            sumR += std::abs(static_cast<double>(pcm[i + 1]));
        }
        double ratio = (sumL > 0.0) ? (sumR / sumL) : 0.0;
        if (pcm.size() != 3 * 7717 * 2 || !(ratio > 0.30 && ratio < 0.40)) {
            std::printf("[FAIL] Foxy stereo beeps: samples=%zu R/L=%.3f\n", pcm.size(), ratio);
            failures++;
        } else {
            std::printf("[PASS] Foxy 3-beep stereo PCM verified (samples=%zu, R/L ratio=%.3f).\n", pcm.size(), ratio);
        }
    }

    // 3. Steam FNAF 1 detection & real save file read.
    {
        fa::Prefs p;
        p.cueVolume = 0.0f;
        p.vibration = false;
        fa::SteamProcessBridge bridge(p);
        std::printf("[INFO] Steam FNAF exe: %s\n", bridge.isSteamGameInstalled() ? bridge.steamExePath().c_str() : "(not found)");
        fa::SaveProgress sp = bridge.saveProgress();
        std::printf("[INFO] Save file: exists=%d level=%d beatGame=%d beat6=%d\n", sp.exists, sp.level, sp.beatGame, sp.beat6);
        if (!bridge.isSteamGameInstalled()) {
            std::printf("[WARN] Steam FNAF executable not found in default paths.\n");
        } else {
            std::printf("[PASS] Steam FNAF 1 installation detected.\n");
        }
    }

    // 4. Backend loading probe (Tolk / NVDA / SAPI5).
    {
        fa::SpeechBackend sb;
        bool ok = sb.init(true);
        std::printf("[INFO] Speech backend: ok=%d name=%s nvdaRunning=%d\n", ok, sb.name().c_str(), sb.isNvdaRunning());
        if (!ok) {
            std::printf("[FAIL] No speech backend available.\n");
            failures++;
        } else {
            std::printf("[PASS] Speech backend initialized.\n");
        }
    }

    // 5. Menu navigation & submenus test (including Practice Simulator & Death History).
    {
        fa::Prefs p;
        p.cueVolume = 0.0f;
        p.vibration = false;
        p.simulateUnlocks = true;
        fa::SpeechManager sm(nullptr);
        fa::SpeechBackend sb;
        fa::InputManager im;
        fa::DeathLog dl;
        fa::SteamProcessBridge bridge(p);
        bool quitCalled = false;
        fa::MenuController menu(p, "self_test_unused.ini", sm, sb, im, bridge, dl,
                                [](int, fa::LaunchIntent) {}, [](int) {}, []() {}, [&quitCalled]() { quitCalled = true; });
        menu.openMainMenu(1000);
        const auto* mainScr = menu.currentScreen();
        size_t mainItemCount = mainScr ? mainScr->items.size() : 0;
        if (!mainScr || mainItemCount < 8) {
            std::printf("[FAIL] Main menu item count unexpected: %zu\n", mainItemCount);
            failures++;
        } else {
            menu.handleAction(fa::Action::Down, 1100);
            menu.handleAction(fa::Action::Help, 1200);
            size_t helpDepth = menu.stackDepth();
            menu.handleAction(fa::Action::Back, 1300);
            size_t backDepth = menu.stackDepth();
            if (helpDepth != 2 || backDepth != 1 || quitCalled) {
                std::printf("[FAIL] Menu navigation state mismatch.\n");
                failures++;
            } else {
                std::printf("[PASS] Menu navigation & submenus verified (%zu items on main menu).\n", mainItemCount);
            }
        }
    }

    // 6. XInput DLL availability check.
    {
        fa::InputManager im;
        bool ok = im.init();
        std::printf("[INFO] XInput init=%d gamepadConnected=%d\n", ok, im.isGamepadConnected());
        if (!ok) {
            std::printf("[WARN] XInput not available (keyboard still works).\n");
        } else {
            std::printf("[PASS] XInput initialized.\n");
        }
    }

    // 7. DeathLog persistence & VG Studio ES/EN tactical causes verification.
    {
        std::string tmpPath = "self_test_deaths.log";
        fa::DeathLog dl(tmpPath);
        dl.clear();
        dl.add("FOXY", 2, 3, 45, 2, 1700000000000LL);   // silent 25s timeout
        dl.add("FOXY", 2, 2, 55, 1, 1700000001000LL);   // monitor up
        dl.add("FOXY", 2, 1, 65, 0, 1700000002000LL);   // open door
        dl.add("BONNIE", 1, 4, 30, 0, 1700000003000LL);
        dl.add("CHICA", 1, 5, 20, 0, 1700000004000LL);
        dl.add("FREDDY_DARK", 3, 5, 0, 0, 1700000005000LL);
        dl.add("GOLDEN", 4, 2, 70, 0, 1700000006000LL);

        auto list = dl.entries();
        bool ok = (list.size() == 7);
        if (ok) {
            std::string cSilent = fa::DeathLog::cause(list[6], "es");
            std::string cMon = fa::DeathLog::cause(list[5], "es");
            std::string cOpen = fa::DeathLog::cause(list[4], "es");
            std::string cGolden = fa::DeathLog::cause(list[0], "es");
            ok = (cSilent.find("25 segundos") != std::string::npos) &&
                 (cMon.find("monitor abierto") != std::string::npos) &&
                 (cOpen.find("1C") != std::string::npos) &&
                 (cGolden.find("Freddy dorado") != std::string::npos);
        }
        dl.clear();
        if (!ok || !dl.entries().empty()) {
            std::printf("[FAIL] DeathLog persistence/causes failed (count=%zu).\n", list.size());
            failures++;
        } else {
            std::printf("[PASS] DeathLog persistence & all VG Studio tactical explanations verified.\n");
        }
    }

    // 8. NightController + PracticeSimBridge full state machine verification (silent).
    {
        std::string tmpLog = "self_test_night_deaths.log";
        fa::DeathLog dl(tmpLog);
        dl.clear();
        fa::Prefs p;
        p.cueVolume = 0.0f;
        p.vibration = false;
        p.lang = "es";
        fa::SpeechManager sm(nullptr);
        fa::InputManager im;
        fa::PracticeSimBridge sim;
        bool exited = false;
        fa::NightController nc(p, sm, im, dl, [&exited]() { exited = true; });

        int64_t t = 10000;
        sim.startNight(1, t);
        nc.start(&sim, t);
        bool startOk = (nc.snapshot().frame == 3) && (nc.lastAnnouncement().find("12 de la noche") != std::string::npos);

        // Turn left & close left door
        nc.handleAction(fa::Action::LookLeft, t + 100);
        nc.tick(t + 120);
        nc.handleAction(fa::Action::ContextDoor, t + 200);
        nc.tick(t + 220);
        bool doorOk = (nc.snapshot().leftDoor == 2) && (nc.lastAnnouncement().find("Puerta cerrada") != std::string::npos);

        // Bonnie at left door + light
        sim.forceBonnieAtLeftDoor();
        nc.handleAction(fa::Action::LightContextDown, t + 300);
        nc.tick(t + 320);
        bool bonnieOk = (nc.lastAnnouncement().find("Bonnie") != std::string::npos);
        nc.handleAction(fa::Action::LightContextUp, t + 400);
        nc.tick(t + 420);

        // Open monitor & switch to 1C (index 2) and 6 (index 9); check animatronic-first ordering
        nc.handleAction(fa::Action::ToggleMonitor, t + 500);
        nc.tick(t + 520);
        std::string cam1AAnn = nc.lastAnnouncement();
        bool monOpenOk = (nc.snapshot().viewing == 1) &&
                         (cam1AAnn.find("Monitor abierto") == std::string::npos) &&
                         (cam1AAnn.find("Freddy") != std::string::npos) &&
                         (cam1AAnn.find("1A") != std::string::npos) &&
                         (cam1AAnn.find("Freddy") < cam1AAnn.find("1A"));
        nc.handleAction(fa::Action::CamDirect3, t + 600);
        nc.tick(t + 620);
        std::string cam1CAnn = nc.lastAnnouncement();
        bool cam1COk = (nc.snapshot().viewing == 99) &&
                       (cam1CAnn.find("Pirate Cove") != std::string::npos) &&
                       (cam1CAnn.find("1C") != std::string::npos) &&
                       (cam1CAnn.find("Pirate Cove") < cam1CAnn.find("1C"));
        nc.handleAction(fa::Action::CamDirect10, t + 700);
        nc.tick(t + 720);
        bool cam6Ok = (nc.snapshot().viewing == 6) && (nc.lastAnnouncement().find("cocina") != std::string::npos);
        nc.handleAction(fa::Action::ToggleMonitor, t + 800);
        nc.tick(t + 820);
        bool monCloseOk = (nc.snapshot().viewing == 0);

        // Chica at right window (closing monitor returns to Center; one Right step goes 0 -> +1)
        bool centerOk = (nc.snapshot().lookSide == 0);
        nc.handleAction(fa::Action::LookRight, t + 900);
        nc.tick(t + 920);
        sim.forceChicaAtRightWindow();
        nc.handleAction(fa::Action::LightContextToggle, t + 1000);
        nc.tick(t + 1020);
        bool chicaOk = centerOk && (nc.snapshot().lookSide == 1) && (nc.lastAnnouncement().find("Chica") != std::string::npos);
        nc.handleAction(fa::Action::LightContextToggle, t + 1100);
        nc.tick(t + 1120);

        // Foxy sprint (foxProgress == 4 -> silence window 2600 ms)
        sim.forceFoxySprint();
        nc.tick(t + 1200);
        bool foxyOk = nc.isFoxySprintSilencing(t + 1500) && !nc.isFoxySprintSilencing(t + 4000);

        // Golden Freddy alert
        sim.forceGoldenFreddy();
        nc.tick(t + 4100);
        bool goldenOk = (nc.lastAnnouncement().find("Freddy dorado") != std::string::npos);

        // Power out
        sim.forcePowerOut();
        nc.tick(t + 4200);
        bool powerOutOk = nc.snapshot().powerDown && (nc.lastAnnouncement().find("batería") != std::string::npos);

        // Game Over death logging
        sim.forceDeath("FOXY", 2);
        nc.tick(t + 4300);
        auto recorded = dl.entries();
        bool deathOk = (recorded.size() == 1) && (recorded[0].who == "FOXY") && (recorded[0].flags == 2);
        dl.clear();

        // Win 6 AM
        sim.startNight(2, t + 5000);
        nc.tick(t + 5020);
        sim.forceWin6AM();
        nc.tick(t + 5100);
        bool winOk = (nc.snapshot().frame == 6) && (nc.lastAnnouncement().find("6 de la mañana") != std::string::npos);

        nc.stop();
        if (!startOk || !doorOk || !bonnieOk || !monOpenOk || !cam1COk || !cam6Ok ||
            !monCloseOk || !chicaOk || !foxyOk || !goldenOk || !powerOutOk || !deathOk || !winOk || exited) {
            std::printf("[FAIL] NightController checks: start=%d door=%d bonnie=%d monO=%d 1C=%d 6=%d monC=%d chica=%d foxy=%d golden=%d pwr=%d death=%d win=%d exit=%d\n",
                        startOk, doorOk, bonnieOk, monOpenOk, cam1COk, cam6Ok, monCloseOk, chicaOk, foxyOk, goldenOk, powerOutOk, deathOk, winOk, exited);
            failures++;
        } else {
            std::printf("[PASS] NightController + PracticeSimBridge full night cycle verified (13/13 checks).\n");
        }
    }

    // 9. ClickteamBridge structural constants sanity check.
    {
        bool ok = (fa::ClickteamBridge::kRvaRunApp == 0x0ac9ac) &&
                  (fa::ClickteamBridge::kAppCurFrame == 0x1f0) &&
                  (fa::ClickteamBridge::kRhObjList == 0x1278) &&
                  (fa::ClickteamBridge::kHoX == 0x4c) &&
                  (fa::ClickteamBridge::kHoY == 0x54) &&
                  (fa::ClickteamBridge::kHoRvValuesPtr == 0x242) &&
                  (fa::ClickteamBridge::kOilNameDefault == 0x5a) &&
                  (fa::ClickteamBridge::kCounterValue == 0x20a) &&
                  (fa::ClickteamBridge::kFlipDownY == 599) &&
                  (fa::ClickteamBridge::kFlipUpY == 691) &&
                  (fa::viewingToCamIndex(99) == 2) &&
                  (fa::viewingToCamIndex(22) == 4) &&
                  (fa::viewingToCamIndex(42) == 7);
        if (!ok) {
            std::printf("[FAIL] ClickteamBridge constants mismatch.\n");
            failures++;
        } else {
            std::printf("[PASS] ClickteamBridge verified RVAs/offsets & camera map verified.\n");
        }
    }

    // 10. Clean non-redundant NVDA-safe default Night keyboard layout check.
    {
        fa::InputManager im;
        im.setMode(fa::InputMode::Night);
        std::vector<fa::Action> acts;
        auto pressOne = [&](uint32_t vk) {
            acts.clear();
            im.handleKeyDown(vk, false);
            im.poll(1000, acts);
        };
        pressOne(VK_SPACE);   bool sp = (acts.size() == 1 && acts[0] == fa::Action::ContextDoor);
        pressOne(VK_RETURN);  bool en = (acts.size() == 1 && acts[0] == fa::Action::Confirm);
        pressOne(VK_DOWN);    bool dn = (acts.size() == 1 && acts[0] == fa::Action::ToggleMonitor);
        pressOne(VK_TAB);     bool tb = acts.empty();
        pressOne(VK_BACK);    bool bk = acts.empty();
        fa::InputManager imMenuBack;
        imMenuBack.setMode(fa::InputMode::Menu);
        std::vector<fa::Action> menuBkActs;
        imMenuBack.handleKeyDown(VK_BACK, false);
        imMenuBack.poll(1000, menuBkActs);
        bool bkMenu = menuBkActs.empty();
        pressOne(VK_ESCAPE);  bool es = (acts.size() == 1 && acts[0] == fa::Action::Back);
        pressOne('P');        bool ps = (acts.size() == 1 && acts[0] == fa::Action::Pause);
        pressOne('3');        bool d3 = (acts.size() == 1 && acts[0] == fa::Action::CamDirect3);
        pressOne(VK_NUMPAD3); bool n3 = acts.empty();
        pressOne(VK_OEM_4);   bool o4 = (acts.size() == 1 && acts[0] == fa::Action::CamDirect11);
        acts.clear();
        im.handleKeyDown('F', false);
        im.poll(1000, acts);
        bool lt = (acts.size() == 1 && acts[0] == fa::Action::LightContextDown);
        acts.clear();
        im.handleKeyUp('F');
        im.poll(1000, acts);
        bool ltUp = (acts.size() == 1 && acts[0] == fa::Action::LightContextUp);
        pressOne('M');        bool mu = (acts.size() == 1 && acts[0] == fa::Action::MuteCall);
        pressOne(VK_F1);      bool hp = (acts.size() == 1 && acts[0] == fa::Action::Help);
        pressOne('A');        bool dl = acts.empty();
        pressOne('D');        bool dr = acts.empty();
        pressOne('Q');        bool ll = acts.empty();
        pressOne('E');        bool lr = acts.empty();
        pressOne('L');        bool lh = acts.empty();
        pressOne('Z');        bool zh = acts.empty();
        pressOne('C');        bool ch = acts.empty();
        pressOne('S');        bool sk = acts.empty();
        pressOne(VK_SHIFT);   bool sh = acts.empty();
        pressOne(VK_INSERT);  bool ins = acts.empty();
        pressOne(VK_CAPITAL); bool cap = acts.empty();
        pressOne(VK_CONTROL); bool ctrl = acts.empty();
        pressOne(VK_LCONTROL); bool lctrl = acts.empty();
        pressOne(VK_RCONTROL); bool rctrl = acts.empty();

        if (!sp || !en || !dn || !tb || !bk || !bkMenu || !es || !ps || !d3 || !n3 || !o4 ||
            !lt || !ltUp || !mu || !hp || !dl || !dr || !ll || !lr || !lh || !zh || !ch || !sk ||
            !sh || !ins || !cap || !ctrl || !lctrl || !rctrl) {
            std::printf("[FAIL] Clean Night keys: sp=%d en=%d dn=%d tb=%d bk=%d bkM=%d es=%d ps=%d d3=%d n3=%d o4=%d lt=%d ltU=%d mu=%d hp=%d dl=%d dr=%d ll=%d lr=%d l=%d z=%d c=%d s=%d sh=%d ins=%d cap=%d ctrl=%d/%d/%d\n",
                        sp, en, dn, tb, bk, bkMenu, es, ps, d3, n3, o4, lt, ltUp, mu, hp, dl, dr, ll, lr, lh, zh, ch, sk, sh, ins, cap, ctrl, lctrl, rctrl);
            failures++;
        } else {
            std::printf("[PASS] Clean non-redundant NVDA-safe Night keyboard layout verified (29/29 checks).\n");
        }
    }

    // 11. Mock Live Bridge: Frame 0/1 non-exit, auto-Continue on Frame 1, delayed PID hook sync.
    {
        struct MockLiveBridge : public fa::INightBridge {
            bool connected = false;
            uint32_t pid = 0;
            int frame = 0;
            bool clickedContinue = false;
            fa::LaunchIntent titleIntent = fa::LaunchIntent::None;

            const char* name() const override { return "Mock Live"; }
            bool isConnected() const override { return connected; }
            bool isPractice() const override { return false; }
            uint32_t targetProcessId() const override { return pid; }
            bool readSnapshot(fa::NightSnapshot& out, int64_t) override {
                if (!connected) return false;
                out = fa::NightSnapshot{};
                out.frame = frame;
                return true;
            }
            bool sendLook(int) override { return true; }
            bool sendToggleDoor(int) override { return true; }
            bool sendSetLight(int, bool) override { return true; }
            bool sendSetMonitor(bool) override { return true; }
            bool sendSelectCamera(int) override { return true; }
            bool sendMuteCall() override { return true; }
            bool sendHonkNose() override { return true; }
            bool sendClickContinue() override { clickedContinue = true; return true; }
            bool sendTitleOption(fa::LaunchIntent intent) override { titleIntent = intent; return true; }
            void setPaused(bool) override {}
            void returnToMenu() override {}
        };

        fa::Prefs p;
        p.cueVolume = 0.0f;
        p.vibration = false;
        fa::SpeechManager sm(nullptr);
        fa::InputManager im;
        fa::DeathLog dl;
        MockLiveBridge mock;
        bool exited = false;
        fa::NightController nc(p, sm, im, dl, [&exited]() { exited = true; });

        nc.start(&mock, 1000, fa::LaunchIntent::Continue);
        bool notHookedYet = (nc.activeHookPid() == 0);

        // Connect after start() (simulates Steam startup delay) on Frame 0 (Warning)
        mock.connected = true;
        mock.pid = 4242;
        mock.frame = 0;
        nc.tick(1300);
        bool pidSynced = (nc.activeHookPid() == 4242) && !exited;
        nc.tick(2000);
        bool warnAdvanced = mock.clickedContinue && !exited;

        // Transition to Frame 1 (FNAF Title Screen) — must NOT exit!
        mock.frame = 1;
        nc.tick(2100);
        bool stayedOnTitle = !exited && nc.isActive();
        nc.tick(3100);
        bool autoContinued = (mock.titleIntent == fa::LaunchIntent::Continue) && !exited;

        nc.stop();
        if (!notHookedYet || !pidSynced || !warnAdvanced || !stayedOnTitle || !autoContinued) {
            std::printf("[FAIL] Live bridge lifecycle: init=%d pid=%d warn=%d title=%d auto=%d exited=%d\n",
                        notHookedYet, pidSynced, warnAdvanced, stayedOnTitle, autoContinued, exited);
            failures++;
        } else {
            std::printf("[PASS] Live bridge lifecycle (delayed PID sync, Frame 0/1 non-exit, auto-Continue) verified.\n");
        }
    }

    // 12. Procedural Practice stereo SFX PCM synthesis verification.
    {
        auto energyLR = [](const std::vector<int16_t>& pcm, double& outL, double& outR) {
            outL = 0.0;
            outR = 0.0;
            for (size_t i = 0; i + 1 < pcm.size(); i += 2) {
                outL += std::abs(static_cast<double>(pcm[i]));
                outR += std::abs(static_cast<double>(pcm[i + 1]));
            }
        };
        double l1 = 0, r1 = 0, l2 = 0, r2 = 0;
        auto slamL = fa::AudioCues::buildDoorSlam(true, 1.0f);
        auto slamR = fa::AudioCues::buildDoorSlam(false, 1.0f);
        energyLR(slamL, l1, r1);
        energyLR(slamR, l2, r2);
        bool ok = (l1 > r1 * 2.0) &&
                  (r2 > l2 * 2.0) &&
                  !fa::AudioCues::buildDoorOpen(true, 1.0f).empty() &&
                  !fa::AudioCues::buildLightBuzz(false, 1.0f).empty() &&
                  !fa::AudioCues::buildThreatSting(true, 1.0f).empty() &&
                  !fa::AudioCues::buildMonitorFlip(true, 1.0f).empty() &&
                  !fa::AudioCues::buildCameraSwitch(1.0f).empty() &&
                  !fa::AudioCues::buildNoseHonk(1.0f).empty() &&
                  !fa::AudioCues::buildPowerOut(1.0f).empty() &&
                  !fa::AudioCues::buildWinChime(1.0f).empty() &&
                  !fa::AudioCues::buildFoxyBang(1.0f).empty();
        if (!ok) {
            std::printf("[FAIL] Practice stereo SFX check: slamL(L=%.0f R=%.0f) slamR(L=%.0f R=%.0f)\n", l1, r1, l2, r2);
            failures++;
        } else {
            std::printf("[PASS] Practice procedural stereo SFX verified (10 cues, L/R panning confirmed).\n");
        }
    }

    // 13. Options menu NVDA speech fix & full VG Studio submenu parity.
    {
        fa::Prefs p;
        p.cueVolume = 0.0f;
        p.vibration = false;
        p.lang = "es";
        fa::SpeechManager sm(nullptr);
        bool testOk1 = sm.say("alert", "Alerta critica de prueba", fa::Priority::Critical, 1000, true);
        bool forceAfterCrit = sm.say("menu", "Narrador: activado", fa::Priority::High, 1050, true);

        fa::SpeechBackend sb;
        fa::InputManager im;
        fa::DeathLog dl;
        fa::SteamProcessBridge bridge(p);
        fa::MenuController menu(p, "self_test_unused.ini", sm, sb, im, bridge, dl,
                                [](int, fa::LaunchIntent) {}, [](int) {}, []() {}, []() {});
        menu.openMainMenu(2000);
        // Walk to Opciones and open it
        bool openedOptions = false;
        for (int i = 0; i < 12; ++i) {
            const auto* scr = menu.currentScreen();
            if (scr && scr->items[static_cast<size_t>(scr->focus)].label() == "Opciones") {
                menu.handleAction(fa::Action::Confirm, 2100 + i * 20);
                openedOptions = (menu.currentScreen() && menu.currentScreen()->title == "Opciones");
                break;
            }
            menu.handleAction(fa::Action::Down, 2100 + i * 20);
        }
        bool optLabelsOk = openedOptions;
        bool voiceSubOk = false;
        bool voiceOffSpoke = false;
        bool noCircusOptionOk = true;
        bool langRebuildOk = false;
        if (openedOptions) {
            const auto* opt = menu.currentScreen();
            for (const auto& it : opt->items) {
                if (it.label().empty()) optLabelsOk = false;
            }
            // Verify Sound menu no longer has circus tune option
            for (int i = 0; i < 12; ++i) {
                const auto* curOpt = menu.currentScreen();
                if (curOpt && curOpt->items[static_cast<size_t>(curOpt->focus)].label() == "Sonido") {
                    menu.handleAction(fa::Action::Confirm, 2320);
                    if (const auto* snd = menu.currentScreen()) {
                        for (const auto& it : snd->items) {
                            std::string lbl = it.label();
                            if (lbl.find("circo") != std::string::npos || lbl.find("circus") != std::string::npos) {
                                noCircusOptionOk = false;
                            }
                        }
                    }
                    menu.handleAction(fa::Action::Back, 2340);
                    // Reset focus to top for Voice submenu check
                    for (int k = 0; k < 5; ++k) menu.handleAction(fa::Action::Up, 2350 + k * 5);
                    break;
                }
                menu.handleAction(fa::Action::Down, 2250 + i * 5);
            }
            // Open item 0: Voz del narrador
            menu.handleAction(fa::Action::Confirm, 2400);
            if (menu.currentScreen() && menu.currentScreen()->title == "Voz del narrador") {
                voiceSubOk = (menu.currentScreen()->items.size() >= 6);
                // Toggle Narrador OFF -> must speak "Narrador: desactivado." BEFORE muting!
                menu.handleAction(fa::Action::Right, 2500);
                voiceOffSpoke = (!p.readerEnabled) && (sm.lastText().find("desactivado") != std::string::npos);
                // Toggle back ON
                menu.handleAction(fa::Action::Right, 2600);
                menu.handleAction(fa::Action::Back, 2700);
            }
            // Navigate to Idioma by label cleanly via deferred rebuild (cycles alphabetically across all locales)
            for (int i = 0; i < 12; ++i) {
                const auto* curOpt = menu.currentScreen();
                if (curOpt && curOpt->items[static_cast<size_t>(curOpt->focus)].label().find("Idioma") != std::string::npos) {
                    menu.handleAction(fa::Action::Right, 2900);
                    std::string nextLang = p.lang;
                    bool movedForward = (nextLang != "es") &&
                                        menu.currentScreen() &&
                                        menu.currentScreen()->title == fa::tr(nextLang, "menu.options.title");
                    menu.handleAction(fa::Action::Left, 2920);
                    bool movedBack = (p.lang == "es") &&
                                     menu.currentScreen() &&
                                     menu.currentScreen()->title == "Opciones";
                    langRebuildOk = movedForward && movedBack;
                    break;
                }
                menu.handleAction(fa::Action::Down, 2800 + i * 10);
            }
            menu.handleAction(fa::Action::Back, 2950);
        }

        // Verify "Pía BlindAudioGamer" menu entry, Telegram link, donation buttons, and nested VG Studio button.
        bool piaMenuOk = false;
        bool piaTgOk = false;
        bool piaPayPalOk = false;
        bool piaMercadoPagoOk = false;
        bool vgFromPiaOk = false;
        p.lang = "es";
        menu.openMainMenu(3000);
        for (int i = 0; i < 12; ++i) {
            const auto* scr = menu.currentScreen();
            if (scr && scr->items[static_cast<size_t>(scr->focus)].label() == "Pía BlindAudioGamer") {
                menu.handleAction(fa::Action::Confirm, 3050 + i * 10);
                const auto* pia = menu.currentScreen();
                piaMenuOk = pia && pia->title == "Pía BlindAudioGamer";
                if (piaMenuOk) {
                    for (const auto& it : pia->items) {
                        std::string lbl = it.label();
                        if (lbl.find("blindaudiogamer") != std::string::npos) piaTgOk = true;
                        if (lbl.find("PayPal") != std::string::npos) piaPayPalOk = true;
                        if (lbl.find("Mercado Pago") != std::string::npos) piaMercadoPagoOk = true;
                    }
                    // Navigate to VG Studio acknowledgement button and open it.
                    for (int j = 0; j < static_cast<int>(pia->items.size()); ++j) {
                        const auto* cur = menu.currentScreen();
                        if (cur && cur->items[static_cast<size_t>(cur->focus)].label().find("VG Studio") != std::string::npos) {
                            menu.handleAction(fa::Action::Confirm, 3200 + j * 10);
                            vgFromPiaOk = menu.currentScreen() && menu.currentScreen()->title == "VG Studio";
                            break;
                        }
                        menu.handleAction(fa::Action::Down, 3200 + j * 10);
                    }
                }
                break;
            }
            menu.handleAction(fa::Action::Down, 3050 + i * 10);
        }

        if (!testOk1 || !forceAfterCrit || !optLabelsOk || !voiceSubOk || !voiceOffSpoke || !noCircusOptionOk || !langRebuildOk ||
            !piaMenuOk || !piaTgOk || !piaPayPalOk || !piaMercadoPagoOk || !vgFromPiaOk) {
            std::printf("[FAIL] Options/Pia/VG parity: crit=%d force=%d opt=%d voice=%d offSpoke=%d noCirc=%d lang=%d pia=%d tg=%d pp=%d mp=%d vg=%d\n",
                        testOk1, forceAfterCrit, optLabelsOk, voiceSubOk, voiceOffSpoke, noCircusOptionOk, langRebuildOk,
                        piaMenuOk, piaTgOk, piaPayPalOk, piaMercadoPagoOk, vgFromPiaOk);
            failures++;
        } else {
            std::printf("[PASS] Options speech fix, no circus option, Pía BlindAudioGamer menu, donations & nested VG Studio verified (12/12 checks).\n");
        }
    }

    // 14. Phone call synchronized subtitles & T summary key verification.
    {
        fa::Prefs p;
        p.cueVolume = 0.0f;
        p.vibration = false;
        p.lang = "es";
        p.callSubtitles = true;
        fa::SpeechManager sm(nullptr);
        fa::InputManager im;
        fa::DeathLog dl;
        fa::PracticeSimBridge sim;
        fa::NightController nc(p, sm, im, dl, []() {});

        int64_t t = 10000;
        sim.startNight(1, t);
        nc.start(&sim, t);
        bool cuesOk = (fa::callSubtitlesForNight(1).size() >= 14) &&
                      (fa::callFullTranscript(1, "es").size() > 500) &&
                      (fa::callParagraphsForNight(1, "es").size() >= 14);
        // Advance during phone ringtone (5s) -> NO subtitle yet!
        nc.tick(t + 5000);
        bool silentDuringRing = (nc.lastAnnouncement().find("Freddy Fazbear") == std::string::npos);
        // Pause for 5s and resume -> callStartMs_ must shift by +5000 so ring still holds until ~23.9s
        nc.handleAction(fa::Action::Pause, t + 6000);
        nc.handleAction(fa::Action::Pause, t + 11000);
        nc.tick(t + 20000);
        bool pauseShiftedOk = (nc.lastAnnouncement().find("Freddy Fazbear") == std::string::npos);
        // Advance past shifted cue 0 (18900 + 5000 = 23900 ms) + overdue window (4000 ms)
        nc.tick(t + 28500);
        bool cue0Spoken = (nc.lastAnnouncement().find("Subtítulo:") == std::string::npos) &&
                          (nc.lastAnnouncement().find("Freddy Fazbear") != std::string::npos);
        // Door speech (High) must NOT be blocked by subtitle (Normal)
        nc.handleAction(fa::Action::LookLeft, t + 28600);
        nc.handleAction(fa::Action::ContextDoor, t + 28650);
        nc.tick(t + 28700);
        bool highNotBlocked = (nc.lastAnnouncement().find("Puerta cerrada") != std::string::npos);
        // Mute call stops further subtitles, and T reads the FULL Night 1 call transcript in neutral Spanish
        nc.handleAction(fa::Action::MuteCall, t + 28900);
        nc.tick(t + 45000);
        bool stoppedAfterMute = (nc.lastAnnouncement().find("Llamada colgada") != std::string::npos);
        nc.handleAction(fa::Action::CallTranscript, t + 45100);
        bool fullCallOk = (nc.lastAnnouncement().find("Llamada completa de la noche 1:") != std::string::npos) &&
                          (nc.lastAnnouncement().size() > 500) &&
                          (nc.lastAnnouncement().find("Subtítulo:") == std::string::npos) &&
                          (nc.lastAnnouncement().find(" vos") == std::string::npos) &&
                          (nc.lastAnnouncement().find("tenés") == std::string::npos);
        nc.stop();

        if (!cuesOk || !silentDuringRing || !pauseShiftedOk || !cue0Spoken || !highNotBlocked || !stoppedAfterMute || !fullCallOk) {
            std::printf("[FAIL] Call subtitles: cues=%d ring=%d pause=%d c0=%d high=%d mute=%d full=%d\n",
                        cuesOk, silentDuringRing, pauseShiftedOk, cue0Spoken, highNotBlocked, stoppedAfterMute, fullCallOk);
            failures++;
        } else {
            std::printf("[PASS] Voice-synced phone call subtitles (no ring overlap + pause shift), mute & T full call verified (7/7 checks).\n");
        }
    }

    // 15. Dedicated WH_KEYBOARD_LL hook thread + pending direct camera (1-9) from office.
    {
        fa::InputManager imHook;
        imHook.setMode(fa::InputMode::Night);
        imHook.setHookTargetPid(GetCurrentProcessId());
        bool hookUp = imHook.isKeyboardHookActive();
        imHook.setHookTargetPid(0);
        bool hookDown = !imHook.isKeyboardHookActive();

        struct CamMockBridge : public fa::INightBridge {
            int viewing = 0;
            bool openedMonitor = false;
            int selectedCamBeforeOpen = -1;
            int selectedCamAfterOpen = -1;
            const char* name() const override { return "CamMock"; }
            bool isConnected() const override { return true; }
            bool isPractice() const override { return false; }
            uint32_t targetProcessId() const override { return 9999; }
            bool readSnapshot(fa::NightSnapshot& out, int64_t) override {
                out = fa::NightSnapshot{};
                out.frame = 3;
                out.viewing = viewing;
                return true;
            }
            bool sendLook(int) override { return true; }
            bool sendToggleDoor(int) override { return true; }
            bool sendSetLight(int, bool) override { return true; }
            bool sendSetMonitor(bool open) override { openedMonitor = open; return true; }
            bool sendSelectCamera(int idx) override {
                if (viewing <= 0) selectedCamBeforeOpen = idx;
                else selectedCamAfterOpen = idx;
                return true;
            }
            bool sendMuteCall() override { return true; }
            bool sendHonkNose() override { return true; }
            bool sendClickContinue() override { return true; }
            void setPaused(bool) override {}
            void returnToMenu() override {}
        };

        fa::Prefs p;
        p.cueVolume = 0.0f;
        p.vibration = false;
        p.lang = "es";
        fa::SpeechManager sm(nullptr);
        fa::InputManager im;
        fa::DeathLog dl;
        CamMockBridge mock;
        fa::NightController nc(p, sm, im, dl, []() {});
        nc.start(&mock, 1000);
        nc.handleAction(fa::Action::CamDirect3, 1100); // 1C while monitor is closed -> MUST NOT open monitor!
        bool didNotOpenFromOffice = !mock.openedMonitor && (mock.selectedCamBeforeOpen == -1);
        mock.viewing = 1; // now monitor IS open
        nc.tick(1400);
        nc.handleAction(fa::Action::CamDirect3, 1500); // switches to 1C while monitor is open
        bool switchedWhenOpen = (mock.selectedCamAfterOpen == 2);
        mock.viewing = 99;
        nc.tick(1700);
        nc.handleAction(fa::Action::CamDirect3, 1800); // press 3 while already on 1C
        bool repeatSpoke = (nc.lastAnnouncement().find("1C") != std::string::npos);
        nc.stop();

        if (!hookUp || !hookDown || !didNotOpenFromOffice || !switchedWhenOpen || !repeatSpoke) {
            std::printf("[FAIL] Hook thread / cam-only-when-open: up=%d down=%d noOpen=%d sw=%d rep=%d\n",
                        hookUp, hookDown, didNotOpenFromOffice, switchedWhenOpen, repeatSpoke);
            failures++;
        } else {
            std::printf("[PASS] Dedicated hook thread & camera-only number keys (1-9) verified (5/5 checks).\n");
        }
    }

    // 16. Tactical Coach (G key) & full 6-step Guided Tutorial walkthrough (0 -> 6).
    {
        // 16a. 'G' maps to Action::TacticalHint in Night mode.
        fa::InputManager imG;
        imG.setMode(fa::InputMode::Night);
        std::vector<fa::Action> gActs;
        imG.handleKeyDown('G', false);
        imG.poll(1000, gActs);
        bool gKeyOk = (gActs.size() == 1 && gActs[0] == fa::Action::TacticalHint);

        // 16b. Contextual Tactical Coach hints in Practice Mode.
        fa::Prefs p;
        p.cueVolume = 0.0f;
        p.vibration = false;
        p.lang = "es";
        fa::SpeechManager sm(nullptr);
        fa::InputManager im;
        fa::DeathLog dl;
        fa::PracticeSimBridge sim;
        fa::NightController nc(p, sm, im, dl, []() {});

        int64_t t = 20000;
        sim.startNight(1, t);
        nc.start(&sim, t);
        nc.handleAction(fa::Action::TacticalHint, t + 100);
        bool hintCalm = (nc.lastAnnouncement().find("ciclo básico") != std::string::npos) &&
                        (nc.lastAnnouncement().find("tranquila") == std::string::npos) &&
                        (nc.lastAnnouncement().find("lista") == std::string::npos);
        sim.forceBonnieAtLeftDoor();
        nc.tick(t + 200);
        nc.handleAction(fa::Action::TacticalHint, t + 250);
        bool hintBonnie = (nc.lastAnnouncement().find("Bonnie") != std::string::npos) &&
                          (nc.lastAnnouncement().find("izquierda") != std::string::npos);
        sim.forceFoxySprint();
        nc.tick(t + 300);
        nc.handleAction(fa::Action::TacticalHint, t + 350);
        bool hintFoxy = (nc.lastAnnouncement().find("Foxy") != std::string::npos);
        nc.stop();

        // 16c. Full 6-step Guided Tutorial walkthrough (step 0 -> 6).
        t = 30000;
        sim.startTutorial(t);
        nc.start(&sim, t);
        bool tutStart = sim.isTutorial() && (sim.tutorialStep() == 0) &&
                        (nc.lastAnnouncement().find("paso 1 de 6") != std::string::npos) &&
                        (nc.lastAnnouncement().find("tranquila") == std::string::npos);

        // Step 0 -> 1: Look left spawns Bonnie.
        nc.handleAction(fa::Action::LookLeft, t + 100);
        nc.tick(t + 150);
        bool st1 = (sim.tutorialStep() == 1) && (nc.snapshot().controlRoomView == 1);

        // Step 1 -> 2: Hold left light spots Bonnie, then release.
        nc.handleAction(fa::Action::LightContextDown, t + 200);
        nc.tick(t + 250);
        bool st2 = (sim.tutorialStep() == 2);
        nc.handleAction(fa::Action::LightContextUp, t + 270);
        nc.tick(t + 280);

        // Step 2 -> 3: Close left door clears Bonnie.
        nc.handleAction(fa::Action::ContextDoor, t + 300);
        nc.tick(t + 350);
        bool st3 = (sim.tutorialStep() == 3) && (nc.snapshot().controlRoomView == 0);

        // Step 3 -> 4: Open left door spawns Chica, then step right through center to right door + hold right light.
        nc.handleAction(fa::Action::ContextDoor, t + 400);
        nc.tick(t + 450);
        bool chicaSpawned = (nc.snapshot().controlRoomView == 3);
        nc.handleAction(fa::Action::LookRight, t + 480);
        nc.tick(t + 490);
        nc.handleAction(fa::Action::LookRight, t + 500);
        nc.tick(t + 550);
        nc.handleAction(fa::Action::LightContextDown, t + 600);
        nc.tick(t + 650);
        bool st4 = chicaSpawned && (sim.tutorialStep() == 4);
        nc.handleAction(fa::Action::LightContextUp, t + 670);
        nc.tick(t + 680);

        // Step 4 -> 5: Close right door clears Chica, open monitor first, then select 1C Pirate Cove.
        nc.handleAction(fa::Action::ContextDoor, t + 700);
        nc.tick(t + 750);
        nc.handleAction(fa::Action::ToggleMonitor, t + 780);
        nc.tick(t + 790);
        nc.handleAction(fa::Action::CamDirect3, t + 800);
        nc.tick(t + 850);
        bool st5 = (sim.tutorialStep() == 5) && (nc.snapshot().viewing == 99);

        // Step 5 -> 6: Close monitor -> Foxy sprints -> look left + close left door -> Foxy bangs -> complete!
        nc.handleAction(fa::Action::ToggleMonitor, t + 900);
        nc.tick(t + 950);
        bool foxyStarted = (nc.snapshot().foxProgress == 4);
        nc.handleAction(fa::Action::LookLeft, t + 1050);
        nc.tick(t + 1070);
        nc.handleAction(fa::Action::ContextDoor, t + 1100);
        for (int k = 1; k <= 6; ++k) {
            nc.tick(t + 1100 + k * 150);
        }
        bool st6 = foxyStarted && (sim.tutorialStep() == 6) &&
                   (nc.lastAnnouncement().find("Completaste el tutorial guiado") != std::string::npos);
        bool frozenPwr = (nc.snapshot().powerPercent == 100);
        nc.stop();

        if (!gKeyOk || !hintCalm || !hintBonnie || !hintFoxy ||
            !tutStart || !st1 || !st2 || !st3 || !st4 || !st5 || !st6 || !frozenPwr) {
            std::printf("[FAIL] Tactical coach / tutorial: g=%d calm=%d bon=%d fox=%d s0=%d s1=%d s2=%d s3=%d s4=%d s5=%d s6=%d pwr=%d\n",
                        gKeyOk, hintCalm, hintBonnie, hintFoxy, tutStart, st1, st2, st3, st4, st5, st6, frozenPwr);
            failures++;
        } else {
            std::printf("[PASS] Tactical Coach (G key) & 6-step Guided Tutorial walkthrough verified (12/12 checks).\n");
        }
    }

    // 17. Keyboard auto-repeat filtering, Esc/gamepad-B monitor close, rapid camera stepping, pending cam cancel.
    {
        // 17a. WH_KEYBOARD_LL auto-repeat suppression
        fa::InputManager imRep;
        imRep.setMode(fa::InputMode::Night);
        std::vector<fa::Action> repActs;
        imRep.processDrainedHookEvent(VK_DOWN, true);
        imRep.processDrainedHookEvent(VK_DOWN, true);
        imRep.processDrainedHookEvent(VK_DOWN, true);
        imRep.poll(1000, repActs);
        bool singleDown = (repActs.size() == 1 && repActs[0] == fa::Action::ToggleMonitor);
        repActs.clear();
        imRep.processDrainedHookEvent(VK_DOWN, false);
        imRep.processDrainedHookEvent(VK_DOWN, true);
        imRep.poll(1050, repActs);
        bool secondAfterRelease = (repActs.size() == 1 && repActs[0] == fa::Action::ToggleMonitor);

        // 17b/c/d. Mock live bridge for Esc/gamepad-B monitor close, P pause, rapid camera step, cancel pending cam.
        struct MonMockBridge : public fa::INightBridge {
            int viewing = 0;
            bool lastSetMonitor = false;
            int setMonitorCalls = 0;
            std::vector<int> selectedCams;
            const char* name() const override { return "MonMock"; }
            bool isConnected() const override { return true; }
            bool isPractice() const override { return false; }
            uint32_t targetProcessId() const override { return 8888; }
            bool readSnapshot(fa::NightSnapshot& out, int64_t) override {
                out = fa::NightSnapshot{};
                out.frame = 3;
                out.viewing = viewing;
                return true;
            }
            bool sendLook(int) override { return true; }
            bool sendToggleDoor(int) override { return true; }
            bool sendSetLight(int, bool) override { return true; }
            bool sendSetMonitor(bool open) override {
                lastSetMonitor = open;
                setMonitorCalls++;
                return true;
            }
            bool sendSelectCamera(int idx) override {
                selectedCams.push_back(idx);
                return true;
            }
            bool sendMuteCall() override { return true; }
            bool sendHonkNose() override { return true; }
            bool sendClickContinue() override { return true; }
            void setPaused(bool) override {}
            void returnToMenu() override {}
        };

        fa::Prefs p;
        p.cueVolume = 0.0f;
        p.vibration = false;
        p.lang = "es";
        fa::SpeechManager sm(nullptr);
        fa::InputManager im;
        fa::DeathLog dl;
        MonMockBridge mock;
        bool pauseHelpTriggered = false;
        fa::NightController nc(p, sm, im, dl, []() {}, {}, [&pauseHelpTriggered]() { pauseHelpTriggered = true; });

        int64_t t = 50000;
        mock.viewing = 1; // Monitor open on 1A
        nc.start(&mock, t);

        // 17b. Escape (Back) while monitor open closes monitor instead of pausing.
        nc.handleAction(fa::Action::Back, t + 100);
        bool escClosedMon = !nc.isPaused() && mock.setMonitorCalls == 1 && !mock.lastSetMonitor;

        // Simulate monitor still open, wait past debounce, gamepad B (CloseMonitor) closes monitor without pausing.
        nc.handleAction(fa::Action::CloseMonitor, t + 750);
        bool bsClosedMon = !nc.isPaused() && mock.setMonitorCalls == 2 && !mock.lastSetMonitor;

        // P pauses even when monitor is open, and index 7 opens Help and tutorials.
        nc.handleAction(fa::Action::Pause, t + 800);
        bool pPausedOnMon = nc.isPaused();
        for (int k = 0; k < 7; ++k) nc.handleAction(fa::Action::Down, t + 810 + k * 2);
        nc.handleAction(fa::Action::Confirm, t + 830);
        bool pauseHelpOk = pauseHelpTriggered && (nc.pauseMenuText().find("Ayuda y tutoriales") != std::string::npos);
        nc.handleAction(fa::Action::Pause, t + 850); // resume
        bool resumed = !nc.isPaused();

        // 17c. Rapid camera stepping while viewing stays 1 -> 1B(1), 1C(2), 2A(3).
        mock.selectedCams.clear();
        nc.handleAction(fa::Action::LookRight, t + 900);
        nc.handleAction(fa::Action::LookRight, t + 950);
        nc.handleAction(fa::Action::LookRight, t + 1000);
        bool rapidStepOk = (mock.selectedCams.size() == 3) &&
                           (mock.selectedCams[0] == 1) &&
                           (mock.selectedCams[1] == 2) &&
                           (mock.selectedCams[2] == 3);

        // 17d. CamDirect5 while monitor closed must NOT open monitor or queue a pending cam.
        mock.viewing = 0;
        nc.tick(t + 1100);
        // Escape in office pauses.
        nc.handleAction(fa::Action::Back, t + 1150);
        bool escPausedInOffice = nc.isPaused();
        nc.handleAction(fa::Action::Pause, t + 1200); // resume

        mock.selectedCams.clear();
        int prevMonCalls = mock.setMonitorCalls;
        nc.handleAction(fa::Action::CamDirect5, t + 1300);
        mock.viewing = 1;
        nc.tick(t + 1500);
        nc.tick(t + 1800);
        bool pendingCancelled = mock.selectedCams.empty() && (mock.setMonitorCalls == prevMonCalls);
        nc.stop();

        if (!singleDown || !secondAfterRelease || !escClosedMon || !bsClosedMon ||
            !pPausedOnMon || !pauseHelpOk || !resumed || !rapidStepOk || !escPausedInOffice || !pendingCancelled) {
            std::printf("[FAIL] Monitor/keyboard regression: rep1=%d rep2=%d escMon=%d bsMon=%d pMon=%d pHelp=%d res=%d step=%d escOff=%d cancel=%d\n",
                        singleDown, secondAfterRelease, escClosedMon, bsClosedMon,
                        pPausedOnMon, pauseHelpOk, resumed, rapidStepOk, escPausedInOffice, pendingCancelled);
            failures++;
        } else {
            std::printf("[PASS] Keyboard auto-repeat, Esc/gamepad-B monitor close, pause Help, rapid cam step & no office-cam verified (10/10 checks).\n");
        }
    }

    // 20. Portable/custom Win32 executable picker & dynamic basename matching.
    {
        std::string bn = fa::SteamProcessBridge::extractFileName("C:\\Games\\FNAF\\Five Nights at Freddy's.exe");
        bool bnOk = (bn == "Five Nights at Freddy's.exe");

        fa::Prefs p;
        p.cueVolume = 0.0f;
        p.vibration = false;
        p.lang = "es";
        p.steamExePath = "build\\fnaf_access_win.exe"; // existing file path for deterministic test
        fa::SteamProcessBridge sbBridge(p);
        bool customOk = sbBridge.isSteamGameInstalled() &&
                        (fa::SteamProcessBridge::extractFileName(sbBridge.steamExePath()) == "fnaf_access_win.exe");
        p.steamExePath.clear();
        sbBridge.refresh();
        bool resetOk = p.steamExePath.empty() &&
                       (!sbBridge.isSteamGameInstalled() ||
                        fa::SteamProcessBridge::extractFileName(sbBridge.steamExePath()) == "FiveNightsatFreddys.exe");

        fa::SpeechManager sm(nullptr);
        fa::SpeechBackend sbe;
        fa::InputManager im;
        fa::DeathLog dl;
        fa::MenuController menu(p, "self_test_unused.ini", sm, sbe, im, sbBridge, dl,
                                [](int, fa::LaunchIntent) {}, [](int) {}, []() {}, []() {});
        menu.openMainMenu(1000);
        bool hasPicker = false, hasReset = false;
        for (int i = 0; i < 12; ++i) {
            const auto* scr = menu.currentScreen();
            if (scr && scr->items[static_cast<size_t>(scr->focus)].label() == "Opciones") {
                menu.handleAction(fa::Action::Confirm, 1100 + i * 10);
                break;
            }
            menu.handleAction(fa::Action::Down, 1100 + i * 10);
        }
        for (int i = 0; i < 12; ++i) {
            const auto* scr = menu.currentScreen();
            if (scr && scr->items[static_cast<size_t>(scr->focus)].label() == "Estado del juego") {
                menu.handleAction(fa::Action::Confirm, 1300 + i * 10);
                break;
            }
            menu.handleAction(fa::Action::Down, 1300 + i * 10);
        }
        if (const auto* st = menu.currentScreen()) {
            for (const auto& it : st->items) {
                std::string lbl = it.label();
                if (lbl.find("Elegir ejecutable") != std::string::npos) hasPicker = true;
                if (lbl.find("Restablecer detección automática") != std::string::npos) hasReset = true;
            }
        }

        if (!bnOk || !customOk || !resetOk || !hasPicker || !hasReset) {
            std::printf("[FAIL] Portable/custom exe support: bn=%d custom=%d reset=%d picker=%d rstMenu=%d\n",
                        bnOk, customOk, resetOk, hasPicker, hasReset);
            failures++;
        } else {
            std::printf("[PASS] Portable/custom Win32 exe support & manual picker menu verified (5/5 checks).\n");
        }
    }

    // Suite 21: DPI awareness, physical coordinate scaling, and pause/resume flow.
    {
        bool dpiAwareOk = (IsProcessDPIAware() != FALSE);
        bool scaleOk =
            fa::ClickteamBridge::scaleLogicalCoord(554, 1280, 1280) == 554 &&
            fa::ClickteamBridge::scaleLogicalCoord(691, 720, 720) == 691 &&
            fa::ClickteamBridge::scaleLogicalCoord(554, 1280, 1600) == 693 &&
            fa::ClickteamBridge::scaleLogicalCoord(691, 720, 900) == 864 &&
            fa::ClickteamBridge::scaleLogicalCoord(554, 1280, 1920) == 831 &&
            fa::ClickteamBridge::scaleLogicalCoord(691, 720, 1080) == 1037 &&
            fa::ClickteamBridge::scaleLogicalCoord(554, 1280, 0) == 554;

        // Verify pause/resume via Pause and Back (Escape) stays inside the night without exiting to menu.
        bool exitedToMenu = false;
        fa::Prefs pp;
        pp.cueVolume = 0.0f;
        pp.vibration = false;
        fa::SpeechBackend sb;
        fa::SpeechManager sm;
        sm.setBackend(&sb);
        fa::InputManager im;
        fa::DeathLog dl;
        fa::PracticeSimBridge sim;
        fa::NightController nc(pp, sm, im, dl, [&]() { exitedToMenu = true; });
        sim.startNight(1, 1000);
        nc.start(&sim, 1000);
        nc.tick(1100);
        nc.handleAction(fa::Action::Pause, 1200);
        bool pausedViaP = nc.isPaused();
        nc.handleAction(fa::Action::Back, 1300);
        bool resumedViaEsc = !nc.isPaused();
        nc.handleAction(fa::Action::Back, 1400);
        bool pausedViaEsc = nc.isPaused();
        nc.handleAction(fa::Action::Pause, 1500);
        bool resumedViaP = !nc.isPaused();
        nc.stop();
        bool pauseFlowOk = pausedViaP && resumedViaEsc && pausedViaEsc && resumedViaP && !exitedToMenu;

        if (!dpiAwareOk || !scaleOk || !pauseFlowOk) {
            std::printf("[FAIL] DPI/scaling/pause check: dpiAware=%d scale=%d pause=%d\n",
                        dpiAwareOk ? 1 : 0, scaleOk ? 1 : 0, pauseFlowOk ? 1 : 0);
            failures++;
        } else {
            std::printf("[PASS] DPI awareness, physical coordinate scaling & pause/resume verified (3/3 checks).\n");
        }
    }

    // Suite 22: Stepped look, no auto-doors/lights, mute-call start hint, keybind persistence & swap, PauseMenu hook mode.
    {
        // 22a. Stepped look navigation (0 -> -1 -> 0 -> +1 -> 0) and clamping, plus refuse doors/lights when not facing.
        fa::Prefs p22;
        p22.cueVolume = 0.0f;
        p22.vibration = false;
        p22.lang = "es";
        fa::SpeechManager sm22(nullptr);
        fa::InputManager im22;
        fa::DeathLog dl22;
        fa::PracticeSimBridge sim22;
        fa::NightController nc22(p22, sm22, im22, dl22, []() {});

        int64_t t = 60000;
        sim22.startNight(1, t);
        nc22.start(&sim22, t);
        bool muteHintDefault = (nc22.lastAnnouncement().find("M para mutear la llamada") != std::string::npos);

        // At center, DoorLeft/DoorRight/LightLeftToggle/ContextDoor must NOT toggle doors or hang up call.
        nc22.handleAction(fa::Action::DoorLeft, t + 50);
        nc22.handleAction(fa::Action::LightLeftToggle, t + 60);
        nc22.handleAction(fa::Action::ContextDoor, t + 70);
        nc22.tick(t + 80);
        bool noAutoAtCenter = (nc22.snapshot().leftDoor == 0) &&
                              (!nc22.snapshot().lightLeft) &&
                              (nc22.snapshot().callActive);

        // Step: 0 -> -1 -> -1(clamp) -> 0 -> +1 -> +1(clamp) -> 0
        nc22.handleAction(fa::Action::LookLeft, t + 100);
        bool sL = (nc22.snapshot().lookSide == -1);
        nc22.handleAction(fa::Action::LookLeft, t + 150);
        bool sLClamp = (nc22.snapshot().lookSide == -1);
        nc22.handleAction(fa::Action::LookRight, t + 200);
        bool sC1 = (nc22.snapshot().lookSide == 0);
        nc22.handleAction(fa::Action::LookRight, t + 250);
        bool sR = (nc22.snapshot().lookSide == 1);
        nc22.handleAction(fa::Action::LookRight, t + 300);
        bool sRClamp = (nc22.snapshot().lookSide == 1);
        nc22.handleAction(fa::Action::LookLeft, t + 350);
        bool sC2 = (nc22.snapshot().lookSide == 0);
        nc22.stop();

        // 22b. Custom muteCall key appears in night start announcement & persists via Prefs save/load.
        p22.keys.muteCall = 'K';
        std::string tmpIni = "self_test_keys.ini";
        bool savedIni = p22.save(tmpIni);
        fa::Prefs pLoaded;
        bool loadedIni = pLoaded.load(tmpIni) && (pLoaded.keys.muteCall == 'K');
        std::remove(tmpIni.c_str());

        fa::NightController ncCustom(pLoaded, sm22, im22, dl22, []() {});
        sim22.startNight(1, t + 1000);
        ncCustom.start(&sim22, t + 1000);
        bool muteHintCustom = (ncCustom.lastAnnouncement().find("K para mutear la llamada") != std::string::npos);
        ncCustom.stop();

        // 22c. InputManager honors rebound keys & PauseMenu drains hook events to menu actions.
        im22.setKeyBindings(pLoaded.keys);
        im22.setMode(fa::InputMode::Night);
        std::vector<fa::Action> kActs;
        im22.handleKeyDown('K', false);
        im22.poll(t + 1100, kActs);
        bool customKeyAction = (kActs.size() == 1 && kActs[0] == fa::Action::MuteCall);
        kActs.clear();
        im22.handleKeyDown('M', false);
        im22.poll(t + 1110, kActs);
        bool oldKeyCleared = kActs.empty();

        im22.setMode(fa::InputMode::PauseMenu);
        kActs.clear();
        im22.processDrainedHookEvent(VK_DOWN, true);
        im22.processDrainedHookEvent(VK_RETURN, true);
        im22.poll(t + 1120, kActs);
        bool pauseHookOk = (kActs.size() == 2 && kActs[0] == fa::Action::Down && kActs[1] == fa::Action::Confirm);

        // 22d. Keybind swap in MenuController::handleKeyCapture.
        fa::Prefs pMenu;
        pMenu.cueVolume = 0.0f;
        pMenu.vibration = false;
        pMenu.lang = "es";
        fa::SpeechManager smMenu(nullptr);
        fa::SpeechBackend sbMenu;
        fa::InputManager imMenu;
        fa::DeathLog dlMenu;
        fa::SteamProcessBridge brMenu(pMenu);
        fa::MenuController mc(pMenu, "self_test_unused_keys.ini", smMenu, sbMenu, imMenu, brMenu, dlMenu,
                              [](int, fa::LaunchIntent) {}, [](int) {}, []() {}, []() {});
        mc.openMainMenu(2000);
        for (int i = 0; i < 12; ++i) {
            const auto* scr = mc.currentScreen();
            if (scr && scr->items[static_cast<size_t>(scr->focus)].label() == "Opciones") {
                mc.handleAction(fa::Action::Confirm, 2050 + i * 10);
                break;
            }
            mc.handleAction(fa::Action::Down, 2050 + i * 10);
        }
        bool openedKeybinds = false;
        for (int i = 0; i < 12; ++i) {
            const auto* scr = mc.currentScreen();
            if (scr && scr->items[static_cast<size_t>(scr->focus)].label() == "Configurar teclas") {
                mc.handleAction(fa::Action::Confirm, 2200 + i * 10);
                openedKeybinds = mc.currentScreen() && mc.currentScreen()->title == "Configurar teclas";
                break;
            }
            mc.handleAction(fa::Action::Down, 2200 + i * 10);
        }
        bool swapOk = false;
        if (openedKeybinds) {
            // Slot 0 is lookLeft (default VK_LEFT). Assign VK_RIGHT -> should swap with lookRight!
            mc.handleAction(fa::Action::Confirm, 2400);
            bool capturing = mc.isCapturingKey();
            mc.handleKeyCapture(VK_RIGHT, 2450);
            swapOk = capturing && !mc.isCapturingKey() &&
                     (pMenu.keys.lookLeft == VK_RIGHT) && (pMenu.keys.lookRight == VK_LEFT);
            std::remove("self_test_unused_keys.ini");
        }

        if (!muteHintDefault || !noAutoAtCenter || !sL || !sLClamp || !sC1 || !sR || !sRClamp || !sC2 ||
            !savedIni || !loadedIni || !muteHintCustom || !customKeyAction || !oldKeyCleared || !pauseHookOk ||
            !openedKeybinds || !swapOk) {
            std::printf("[FAIL] Suite 22 (new features): defHint=%d noAuto=%d steps=%d%d%d%d%d%d ini=%d%d cusHint=%d cusAct=%d oldClr=%d pauseHook=%d kbMenu=%d swap=%d\n",
                        muteHintDefault, noAutoAtCenter, sL, sLClamp, sC1, sR, sRClamp, sC2,
                        savedIni, loadedIni, muteHintCustom, customKeyAction, oldKeyCleared, pauseHookOk, openedKeybinds, swapOk);
            failures++;
        } else {
            std::printf("[PASS] Stepped look, no auto-doors, mute-call hint, custom keybind swap & PauseMenu hook verified (16/16 checks).\n");
        }
    }

    // Suite 23: Progress-loss prevention on Frame 1 after death + neutral Spanish checks.
    {
        bool targetMapOk =
            (fa::ClickteamBridge::titleOptionTarget(fa::LaunchIntent::NewGame) == 0) &&
            (fa::ClickteamBridge::titleOptionTarget(fa::LaunchIntent::Continue) == 1) &&
            (fa::ClickteamBridge::titleOptionTarget(fa::LaunchIntent::SixthNight) == 2) &&
            (fa::ClickteamBridge::titleOptionTarget(fa::LaunchIntent::CustomNight) == 3) &&
            (fa::ClickteamBridge::titleOptionTarget(fa::LaunchIntent::None) == -1);

        struct MockLiveBridge : public fa::INightBridge {
            fa::NightSnapshot snap;
            fa::LaunchIntent lastTitleIntent = fa::LaunchIntent::None;
            int titleCalls = 0;
            bool returnedToMenu = false;

            const char* name() const override { return "MockLive"; }
            bool isConnected() const override { return true; }
            bool isPractice() const override { return false; }
            bool readSnapshot(fa::NightSnapshot& out, int64_t) override { out = snap; return true; }
            bool sendLook(int) override { return true; }
            bool sendToggleDoor(int) override { return true; }
            bool sendSetLight(int, bool) override { return true; }
            bool sendSetMonitor(bool) override { return true; }
            bool sendSelectCamera(int) override { return true; }
            bool sendMuteCall() override { return true; }
            bool sendHonkNose() override { return true; }
            bool sendClickContinue() override { return true; }
            bool sendTitleOption(fa::LaunchIntent intent) override {
                lastTitleIntent = intent;
                titleCalls++;
                return true;
            }
            void setPaused(bool) override {}
            void returnToMenu() override { returnedToMenu = true; }
        };

        fa::Prefs p23;
        p23.cueVolume = 0.0f;
        p23.vibration = false;
        p23.lang = "es";
        fa::SpeechManager sm23(nullptr);
        fa::InputManager im23;
        fa::DeathLog dl23("self_test_suite23_deaths.log");
        dl23.clear();
        bool exitedCb = false;
        fa::NightController nc23(p23, sm23, im23, dl23, [&exitedCb]() { exitedCb = true; });
        MockLiveBridge mock;
        mock.snap.frame = 3;
        mock.snap.nightNumber = 2;
        nc23.start(&mock, 1000, fa::LaunchIntent::Continue);
        // Simulate dying on Night 2: 3 -> 4 -> 8 -> 1
        mock.snap.frame = 4;
        nc23.tick(1100);
        mock.snap.frame = 8;
        nc23.tick(1200);
        bool frame8AnnOk = !nc23.lastAnnouncement().empty() &&
                           (nc23.lastAnnouncement().find("Fin del juego") != std::string::npos);
        mock.snap.frame = 1;
        nc23.tick(1300);

        // Down Arrow / Look actions on Frame 1 must NEVER send NewGame or any title option!
        nc23.handleAction(fa::Action::ToggleMonitor, 1400);
        nc23.handleAction(fa::Action::LookLeft, 1450);
        nc23.handleAction(fa::Action::LookRight, 1500);
        nc23.handleAction(fa::Action::LookCenter, 1550);
        bool noAccidentalNewGame = (mock.titleCalls == 0) && (mock.lastTitleIntent == fa::LaunchIntent::None);

        // Confirm (Enter) and ContextDoor (Space) must send Continue (never NewGame).
        nc23.handleAction(fa::Action::Confirm, 1600);
        bool confirmContinueOk = (mock.titleCalls == 1) && (mock.lastTitleIntent == fa::LaunchIntent::Continue);
        nc23.handleAction(fa::Action::ContextDoor, 1650);
        bool spaceContinueOk = (mock.titleCalls == 2) && (mock.lastTitleIntent == fa::LaunchIntent::Continue);

        // Back (Escape) on Frame 1 must call returnToMenu() and onExitToMenu callback.
        nc23.handleAction(fa::Action::Back, 1700);
        bool escExitOk = mock.returnedToMenu && exitedCb;

        // Sixth night retry test: 3 -> 4 -> 8 -> 1, Confirm -> SixthNight.
        MockLiveBridge mock6;
        mock6.snap.frame = 3;
        mock6.snap.nightNumber = 6;
        nc23.start(&mock6, 2000, fa::LaunchIntent::SixthNight);
        mock6.snap.frame = 4; nc23.tick(2100);
        mock6.snap.frame = 8; nc23.tick(2200);
        mock6.snap.frame = 1; nc23.tick(2300);
        nc23.handleAction(fa::Action::Confirm, 2400);
        bool sixthRetryOk = (mock6.titleCalls == 1) && (mock6.lastTitleIntent == fa::LaunchIntent::SixthNight);
        nc23.stop();
        dl23.clear();

        // Neutral Spanish check across I18nTexts, DeathLog, and callSubtitlesForNight(1..5).
        std::vector<std::string> esTexts;
        auto appendVec = [&](const std::vector<std::string>& v) {
            esTexts.insert(esTexts.end(), v.begin(), v.end());
        };
        fa::KeyBindings defKeys;
        appendVec(fa::I18nTexts::aboutGame("es"));
        appendVec(fa::I18nTexts::howToPlay("es"));
        appendVec(fa::I18nTexts::controls("es", defKeys));
        appendVec(fa::I18nTexts::menusHelp("es"));
        appendVec(fa::I18nTexts::animatronicFreddy("es"));
        appendVec(fa::I18nTexts::animatronicBonnie("es"));
        appendVec(fa::I18nTexts::animatronicChica("es"));
        appendVec(fa::I18nTexts::animatronicFoxy("es"));
        appendVec(fa::I18nTexts::animatronicGolden("es"));
        appendVec(fa::I18nTexts::soundsAndAlerts("es"));
        appendVec(fa::I18nTexts::tips("es"));
        appendVec(fa::I18nTexts::thanks("es"));
        appendVec(fa::I18nTexts::vgStudio("es"));
        esTexts.push_back(fa::DeathLog::cause({0, "FOXY", 2, 1, 50, 0}, "es"));
        esTexts.push_back(fa::DeathLog::cause({0, "FOXY", 2, 1, 50, 1}, "es"));
        esTexts.push_back(fa::DeathLog::cause({0, "FOXY", 2, 1, 50, 2}, "es"));
        esTexts.push_back(fa::DeathLog::cause({0, "BONNIE", 1, 1, 50, 0}, "es"));
        esTexts.push_back(fa::DeathLog::cause({0, "CHICA", 1, 1, 50, 0}, "es"));
        esTexts.push_back(fa::DeathLog::cause({0, "FREDDY", 3, 1, 50, 0}, "es"));
        esTexts.push_back(fa::DeathLog::cause({0, "FREDDY_DARK", 3, 1, 0, 0}, "es"));
        esTexts.push_back(fa::DeathLog::cause({0, "GOLDEN", 4, 1, 50, 0}, "es"));
        for (int n = 1; n <= 5; ++n) {
            const auto& cues = fa::callSubtitlesForNight(n);
            for (size_t ci = 0; ci < cues.size(); ++ci) {
                esTexts.emplace_back(fa::callCueText(n, ci, "es"));
            }
        }
        static const char* kForbiddenEs[] = {
            " vos", "tenés", "podés", "querés", "mirás", "abrí ",
            "elegí", "descargá", "apretás", "chicos", "cuarto chico",
            "corrida", "cada tanto"
        };
        std::string badHit;
        for (const auto& s : esTexts) {
            for (const char* bad : kForbiddenEs) {
                if (s.find(bad) != std::string::npos) {
                    badHit = std::string(bad) + " in: " + s;
                    break;
                }
            }
            if (!badHit.empty()) break;
        }
        bool neutralEsOk = badHit.empty();

        // Retry after death with no active call (callActive == false): must NOT announce mute hint or play subtitles.
        MockLiveBridge mockNoCall;
        mockNoCall.snap.frame = 3;
        mockNoCall.snap.nightNumber = 2;
        mockNoCall.snap.callActive = false;
        nc23.start(&mockNoCall, 3000, fa::LaunchIntent::Continue);
        bool noCallHintOk = (nc23.lastAnnouncement().find("mutear la llamada") == std::string::npos);
        nc23.tick(33000); // +30000ms, well past Night 2's 18700ms subtitle onset
        bool noCallSubsOk = (nc23.lastAnnouncement().find("primera noche") == std::string::npos) &&
                            (nc23.lastAnnouncement().find("Bonnie") == std::string::npos);
        nc23.stop();

        // Mute stops subtitles even after callActive turns false (40s mute button timeout).
        MockLiveBridge mockTimeout;
        mockTimeout.snap.frame = 3;
        mockTimeout.snap.nightNumber = 1;
        mockTimeout.snap.callActive = true;
        nc23.start(&mockTimeout, 40000, fa::LaunchIntent::Continue);
        mockTimeout.snap.callActive = false;
        nc23.tick(81000); // +41000ms
        nc23.handleAction(fa::Action::MuteCall, 81100);
        bool muteAfterTimeoutOk = (nc23.lastAnnouncement().find("Subtítulos de la llamada detenidos.") != std::string::npos);
        nc23.tick(110000); // +70000ms
        bool noSubsAfterTimeoutMuteOk = (nc23.lastAnnouncement().find("Subtítulos de la llamada detenidos.") != std::string::npos);
        nc23.stop();
        dl23.clear();

        if (!targetMapOk || !frame8AnnOk || !noAccidentalNewGame || !confirmContinueOk ||
            !spaceContinueOk || !escExitOk || !sixthRetryOk || !neutralEsOk ||
            !noCallHintOk || !noCallSubsOk || !muteAfterTimeoutOk || !noSubsAfterTimeoutMuteOk) {
            std::printf("[FAIL] Suite 23: map=%d f8=%d noNG=%d confC=%d spC=%d esc=%d n6=%d es=%d (%s) noCH=%d noCS=%d muteTO=%d noSubsTO=%d\n",
                        targetMapOk, frame8AnnOk, noAccidentalNewGame, confirmContinueOk,
                        spaceContinueOk, escExitOk, sixthRetryOk, neutralEsOk, badHit.c_str(),
                        noCallHintOk, noCallSubsOk, muteAfterTimeoutOk, noSubsAfterTimeoutMuteOk);
            failures++;
        } else {
            std::printf("[PASS] Frame 1 death/progress safety, call subtitle guards & neutral Spanish verified (12/12 checks).\n");
        }
    }

    // Suite 24: Win/loss transition audit (live killer attribution, held-light reset, post-win prompts, Frame 8 Esc).
    {
        struct MockWinLossBridge : public fa::INightBridge {
            fa::NightSnapshot snap;
            int lightOffCalls = 0;
            int lastLightOffSide = 0;
            int lookCalls = 0;
            int lastLookSide = 99;
            bool returnedToMenu = false;

            const char* name() const override { return "MockWinLoss"; }
            bool isConnected() const override { return true; }
            bool isPractice() const override { return false; }
            bool readSnapshot(fa::NightSnapshot& out, int64_t) override { out = snap; return true; }
            bool sendLook(int side) override { lookCalls++; lastLookSide = side; snap.lookSide = side; return true; }
            bool sendToggleDoor(int) override { return true; }
            bool sendSetLight(int side, bool on) override {
                if (!on) { lightOffCalls++; lastLightOffSide = side; }
                return true;
            }
            bool sendSetMonitor(bool) override { return true; }
            bool sendSelectCamera(int) override { return true; }
            bool sendMuteCall() override { return true; }
            bool sendHonkNose() override { return true; }
            bool sendClickContinue() override { return true; }
            bool sendTitleOption(fa::LaunchIntent) override { return true; }
            void setPaused(bool) override {}
            void returnToMenu() override { returnedToMenu = true; }
        };

        fa::Prefs p24;
        p24.cueVolume = 0.0f;
        p24.vibration = false;
        p24.lang = "es";
        fa::SpeechManager sm24(nullptr);
        fa::InputManager im24;
        fa::DeathLog dl24("self_test_suite24_deaths.log");
        dl24.clear();
        bool exitedCb = false;
        fa::NightController nc24(p24, sm24, im24, dl24, [&exitedCb]() { exitedCb = true; });

        // 24a. Live Bonnie death (controlRoomView == 2, empty killer string).
        MockWinLossBridge bBon;
        bBon.snap.frame = 3; bBon.snap.nightNumber = 1; bBon.snap.controlRoomView = 2;
        nc24.start(&bBon, 1000, fa::LaunchIntent::Continue);
        nc24.tick(1100);
        bBon.snap.frame = 4;
        nc24.tick(1200);
        auto eBon = dl24.entries();
        bool bonnieOk = !eBon.empty() && eBon[0].who == "BONNIE" &&
                        nc24.lastAnnouncement().find("Bonnie") != std::string::npos;

        // 24b. Live Chica death (controlRoomView == 4, empty killer string).
        MockWinLossBridge bChi;
        bChi.snap.frame = 3; bChi.snap.nightNumber = 1; bChi.snap.controlRoomView = 4;
        nc24.start(&bChi, 2000, fa::LaunchIntent::Continue);
        nc24.tick(2100);
        bChi.snap.frame = 4;
        nc24.tick(2200);
        auto eChi = dl24.entries();
        bool chicaOk = !eChi.empty() && eChi[0].who == "CHICA" &&
                       nc24.lastAnnouncement().find("Chica") != std::string::npos;

        // 24c. Live Freddy death (Night 3, controlRoomView == 0, powerDown == false).
        MockWinLossBridge bFre;
        bFre.snap.frame = 3; bFre.snap.nightNumber = 3; bFre.snap.controlRoomView = 0; bFre.snap.powerDown = false;
        nc24.start(&bFre, 3000, fa::LaunchIntent::Continue);
        nc24.tick(3100);
        bFre.snap.frame = 4;
        nc24.tick(3200);
        auto eFre = dl24.entries();
        bool freddyOk = !eFre.empty() && eFre[0].who == "FREDDY" &&
                        nc24.lastAnnouncement().find("Freddy") != std::string::npos;

        // 24d. Center start on live night entry + held light reset across night win (3 -> 6 -> 2 -> 3).
        MockWinLossBridge bWin;
        bWin.snap.frame = 3; bWin.snap.nightNumber = 1; bWin.snap.lookSide = -1;
        nc24.start(&bWin, 4000, fa::LaunchIntent::Continue);
        bool centerLeftOk = (bWin.lookCalls == 1) && (bWin.lastLookSide == 0) && (nc24.snapshot().lookSide == 0);
        nc24.handleAction(fa::Action::LookLeft, 4020);
        bool stepLeftOk = (nc24.snapshot().lookSide == -1);
        nc24.handleAction(fa::Action::LightContextDown, 4050);
        bWin.snap.frame = 6; nc24.tick(4100);
        bWin.snap.frame = 2; nc24.tick(4200);
        bWin.snap.frame = 3; bWin.snap.nightNumber = 2; bWin.snap.lookSide = 1; nc24.tick(4300);
        bool centerRightOk = (nc24.snapshot().lookSide == 0) && (bWin.lastLookSide == 0);
        bWin.lightOffCalls = 0;
        nc24.handleAction(fa::Action::LookRight, 4400);
        bool lightResetOk = (bWin.lightOffCalls == 0);
        bool centerStartOk = centerLeftOk && stepLeftOk && centerRightOk;

        // 24e. Post-victory Frame 1 prompts (Night 5 -> 9 -> 1, Night 6 -> 11 -> 1, Night 7 -> 13 -> 1).
        MockWinLossBridge bN5;
        bN5.snap.frame = 3; bN5.snap.nightNumber = 5;
        nc24.start(&bN5, 5000, fa::LaunchIntent::Continue);
        bN5.snap.frame = 9; nc24.tick(5100);
        bN5.snap.frame = 1; nc24.tick(5200);
        bool n5PromptOk = (nc24.lastAnnouncement().find("sexta noche") != std::string::npos);

        MockWinLossBridge bN6;
        bN6.snap.frame = 3; bN6.snap.nightNumber = 6;
        nc24.start(&bN6, 6000, fa::LaunchIntent::SixthNight);
        bN6.snap.frame = 11; nc24.tick(6100);
        bN6.snap.frame = 1; nc24.tick(6200);
        bool n6PromptOk = (nc24.lastAnnouncement().find("noche personalizada") != std::string::npos) &&
                          (nc24.lastAnnouncement().find("reintentar") == std::string::npos);

        MockWinLossBridge bN7;
        bN7.snap.frame = 3; bN7.snap.nightNumber = 7;
        nc24.start(&bN7, 7000, fa::LaunchIntent::CustomNight);
        bN7.snap.frame = 13; nc24.tick(7100);
        bN7.snap.frame = 1; nc24.tick(7200);
        bool n7PromptOk = (nc24.lastAnnouncement().find("Completaste la noche personalizada") != std::string::npos);

        // 24f. Frame 8 accurate message & Escape quick-exit.
        MockWinLossBridge bF8;
        exitedCb = false;
        bF8.snap.frame = 3; bF8.snap.nightNumber = 2;
        nc24.start(&bF8, 8000, fa::LaunchIntent::Continue);
        bF8.snap.frame = 4; nc24.tick(8100);
        bF8.snap.frame = 8; nc24.tick(8200);
        bool f8MsgOk = (nc24.lastAnnouncement().find("Pulsa Enter o Espacio para continuar") == std::string::npos) &&
                       (nc24.lastAnnouncement().find("Escape") != std::string::npos);
        nc24.handleAction(fa::Action::Back, 8300);
        bool f8EscOk = bF8.returnedToMenu && exitedCb;

        nc24.stop();
        dl24.clear();

        if (!bonnieOk || !chicaOk || !freddyOk || !centerStartOk || !lightResetOk ||
            !n5PromptOk || !n6PromptOk || !n7PromptOk || !f8MsgOk || !f8EscOk) {
            std::printf("[FAIL] Suite 24: bon=%d chi=%d fre=%d ctr=%d lRst=%d n5=%d n6=%d n7=%d f8m=%d f8e=%d\n",
                        bonnieOk, chicaOk, freddyOk, centerStartOk, lightResetOk,
                        n5PromptOk, n6PromptOk, n7PromptOk, f8MsgOk, f8EscOk);
            failures++;
        } else {
            std::printf("[PASS] Win/loss audit (live killers, center start, light reset, post-win prompts, Frame 8 Esc) verified (10/10 checks).\n");
        }
    }

    // Suite 25: JSON localization system (default English, 12 locales sorted A-Z, fallback, legacy INI migration).
    {
        fa::Prefs defPrefs;
        bool defEnOk = (defPrefs.lang == "en");

        const auto& locs = fa::LocaleManager::instance().locales();
        bool countOk = (locs.size() == 12);
        bool alphaOk = !locs.empty();
        for (size_t i = 1; i < locs.size(); ++i) {
            std::string a = locs[i - 1].name;
            std::string b = locs[i].name;
            for (char& ch : a) if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch - 'A' + 'a');
            for (char& ch : b) if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch - 'A' + 'a');
            if (a > b) { alphaOk = false; break; }
        }
        bool boundsOk = countOk && (locs.front().code == "ar") && (locs.back().code == "vi");

        std::string ngEn = fa::tr("en", "menu.main.new_game");
        std::string ngEs = fa::tr("es", "menu.main.new_game");
        std::string ngPt = fa::tr("pt-BR", "menu.main.new_game");
        std::string ngRu = fa::tr("ru", "menu.main.new_game");
        std::string ngZh = fa::tr("zh-CN", "menu.main.new_game");
        std::string ngAr = fa::tr("ar", "menu.main.new_game");
        bool multiOk = !ngEn.empty() && ngEn != "menu.main.new_game" &&
                       !ngEs.empty() && ngEs != ngEn &&
                       !ngPt.empty() && ngPt != ngEn &&
                       !ngRu.empty() && ngRu != ngEn &&
                       !ngZh.empty() && ngZh != ngEn &&
                       !ngAr.empty() && ngAr != ngEn;

        bool fallbackOk = (fa::tr("zz-UNKNOWN", "menu.main.new_game") == ngEn);

        auto testLegacy = [](const char* val, const char* expected) -> bool {
            const char* fn = "self_test_legacy_lang.ini";
            FILE* f = std::fopen(fn, "wb");
            if (!f) return false;
            std::fprintf(f, "[fnaf_access_win]\r\nlang=%s\r\n", val);
            std::fclose(f);
            fa::Prefs p;
            bool ok = p.load(fn) && (p.lang == expected);
            std::remove(fn);
            return ok;
        };
        bool ini0Ok = testLegacy("0", "es");
        bool ini1Ok = testLegacy("1", "en");
        bool iniCodeOk = testLegacy("pt-BR", "pt-BR");

        if (!defEnOk || !countOk || !alphaOk || !boundsOk || !multiOk || !fallbackOk ||
            !ini0Ok || !ini1Ok || !iniCodeOk) {
            std::printf("[FAIL] Suite 25 (JSON locales): def=%d cnt=%zu alpha=%d bounds=%d multi=%d fb=%d ini=%d%d%d\n",
                        defEnOk, locs.size(), alphaOk, boundsOk, multiOk, fallbackOk, ini0Ok, ini1Ok, iniCodeOk);
            failures++;
        } else {
            std::printf("[PASS] JSON localization (default en, 12 locales A-Z, multi-lang, fallback, legacy INI) verified (9/9 checks).\n");
        }
    }

    // Suite 26: Windows Unicode (multi-script UTF-8) file I/O, locale-invariant floats, read-only user-data fallback & Pause Menu save.
    {
        DWORD tmpNeed = GetTempPathW(0, nullptr);
        std::vector<wchar_t> tmpBaseW(tmpNeed > 0 ? (tmpNeed + 2) : 4, L'\0');
        DWORD tmpLen = (tmpNeed > 0) ? GetTempPathW(static_cast<DWORD>(tmpBaseW.size()), tmpBaseW.data()) : 0;
        std::wstring rootW = (tmpLen > 0 && tmpLen < tmpBaseW.size())
            ? std::wstring(tmpBaseW.data(), tmpLen)
            : std::wstring(L".\\");
        if (!rootW.empty() && rootW.back() != L'\\' && rootW.back() != L'/') rootW.push_back(L'\\');
        // Multi-script folder: Spanish accents + Cyrillic + Arabic + CJK (impossible in any single ANSI codepage!).
        std::wstring uniRootW = rootW + L"_fa_u8_\x00D1\x00E1\x00ED_\x0420\x0443\x0441_\x0639\x0631\x0628_\x4E2D\x6587_"
                              + std::to_wstring(GetCurrentProcessId());
        CreateDirectoryW(uniRootW.c_str(), nullptr);
        std::wstring fbDirW = uniRootW + L"\\AppData_Fallback";
        std::string uniRoot = fa::wideToUtf8Path(uniRootW);
        std::string fbDir = fa::wideToUtf8Path(fbDirW);

        // 26a. Prefs save & load across multi-script UTF-8 path + non-ASCII steamExePath + UTF-8 BOM & comma LC_NUMERIC resilience.
        std::string uniIni = uniRoot + "\\fnaf_access_win.ini";
        fa::Prefs pOut;
        pOut.lang = "ru";
        pOut.detail = 1;
        pOut.callSubtitles = false;
        pOut.sapiRate = 1.8f;
        pOut.sapiVolume = 0.7f;
        pOut.cueVolume = 0.6f;
        pOut.steamExePath = uniRoot + "\\FiveNightsatFreddys.exe";
        pOut.keys.muteCall = 'K';
        bool saveUniOk = pOut.save(uniIni);

        const char* prevLoc = std::setlocale(LC_NUMERIC, nullptr);
        std::string savedLoc = prevLoc ? prevLoc : "C";
        std::setlocale(LC_NUMERIC, "French_France.1252");
        if (std::string(std::setlocale(LC_NUMERIC, nullptr)).find("French") == std::string::npos) {
            std::setlocale(LC_NUMERIC, "es-ES");
        }
        fa::Prefs pIn;
        bool loadUniOk = pIn.load(uniIni) &&
                         pIn.lang == "ru" &&
                         pIn.detail == 1 &&
                         !pIn.callSubtitles &&
                         std::fabs(pIn.sapiRate - 1.8f) < 0.01f &&
                         std::fabs(pIn.sapiVolume - 0.7f) < 0.01f &&
                         std::fabs(pIn.cueVolume - 0.6f) < 0.01f &&
                         pIn.steamExePath == pOut.steamExePath &&
                         pIn.keys.muteCall == 'K';
        std::setlocale(LC_NUMERIC, savedLoc.c_str());

        // UTF-8 BOM .ini support check
        std::string bomIni = uniRoot + "\\bom_test.ini";
        bool bomOk = fa::writeFileAtomicUtf8Path(bomIni, "\xEF\xBB\xBF[fnaf_access_win]\r\nreader_enabled=0\r\nlang=ar\r\n");
        fa::Prefs pBom;
        bomOk = bomOk && pBom.load(bomIni) && !pBom.readerEnabled && pBom.lang == "ar";
        fa::deleteFileUtf8Path(bomIni);

        // 26b. DeathLog + readFnafSaveFile + debug log across multi-script UTF-8 path.
        std::string uniDeaths = uniRoot + "\\fnaf_access_deaths.log";
        fa::DeathLog dlUni(uniDeaths);
        dlUni.add("FOXY", 4, 3, 25, 1, 1700000000000LL);
        auto dlEntries = dlUni.entries();
        bool deathUniOk = (dlEntries.size() == 1 && dlEntries[0].who == "FOXY" && dlEntries[0].night == 4);
        dlUni.clear();
        deathUniOk = deathUniOk && dlUni.entries().empty();

        std::string uniSave = uniRoot + "\\freddy_save";
        fa::writeFileAtomicUtf8Path(uniSave, "[freddy]\r\nlevel=5\r\nbeatgame=1\r\nbeat6=1\r\nbeat7=0\r\n");
        fa::SaveProgress spUni = fa::readFnafSaveFile(uniSave);
        bool saveFileUniOk = spUni.exists && spUni.level == 5 && spUni.beatGame && spUni.beat6 && !spUni.beat7;
        fa::deleteFileUtf8Path(uniSave);

        std::string uniDbg = uniRoot + "\\fnaf_access_debug.log";
        {
            fa::ClickteamBridge cbLog;
            cbLog.setLogPath(uniDbg);
            std::thread tA([&uniDbg]() {
                for (int i = 0; i < 30; ++i) fa::appendDebugLogLineUtf8(uniDbg, "threadA line");
            });
            std::thread tB([&uniDbg]() {
                for (int i = 0; i < 30; ++i) fa::appendDebugLogLineUtf8(uniDbg, "threadB line");
            });
            tA.join();
            tB.join();
        }
        std::string dbgBytes;
        size_t dbgLines = 0;
        if (fa::readFileUtf8Path(uniDbg, dbgBytes)) {
            for (char ch : dbgBytes) {
                if (ch == '\n') ++dbgLines;
            }
        }
        bool dbgUniOk = dbgBytes.find("FNAF Access Debug Log") != std::string::npos && dbgLines == 61;
        fa::deleteFileUtf8Path(uniDbg);

        bool exeDirHelperOk = !fa::getExecutableDirUtf8().empty() && !fa::getExecutableDirWide().empty();
        bool filterLocalesOk = !fa::LocaleManager::instance().locales().empty();
        for (const auto& li : fa::LocaleManager::instance().locales()) {
            std::wstring fw = fa::MenuController::buildOpenFileFilterWide(fa::tr(li.code, "menu.exe_filter"));
            size_t nulCount = 0;
            for (wchar_t wc : fw) {
                if (wc == L'\0') ++nulCount;
            }
            if (fw.size() < 12 || nulCount < 5 || fw[fw.size() - 1] != L'\0' || fw[fw.size() - 2] != L'\0') {
                filterLocalesOk = false;
                break;
            }
        }

        // 26c. Writable vs unwritable install directory fallback + installer .ini seed migration & reinstall merge.
        bool writableSelfOk = (fa::resolveUserDataDir(uniRoot, fbDir) == uniRoot);
        // Pass a regular file path as simulated unwritable install dir -> must fall back to and create fbDir!
        std::string unwritableDir = uniIni; // uniIni is a file, not a writable directory
        std::string resolvedFb = fa::resolveUserDataDir(unwritableDir, fbDir);
        bool fallbackDirOk = (resolvedFb == fbDir) && fa::isDirectoryWritableUtf8(fbDir);

        std::string userSeededIni = fbDir + "\\fnaf_access_win.ini";
        fa::Prefs seeded;
        bool seedMigrateOk = fa::loadPrefsWithInstallSeed(seeded, userSeededIni, uniIni) &&
                             seeded.lang == "ru" &&
                             seeded.steamExePath == pOut.steamExePath;
        seeded.lang = "pt-BR";
        seeded.keys.muteCall = 'J';
        seeded.detail = 1;
        seeded.save(userSeededIni);
        fa::Prefs reloadedUser;
        bool userOverrideKeptOk = fa::loadPrefsWithInstallSeed(reloadedUser, userSeededIni, uniIni) &&
                                  reloadedUser.lang == "pt-BR" &&
                                  reloadedUser.keys.muteCall == 'J';

        // Simulate installer re-run writing a newer installPrefsPath (lang=fr, updated steam_exe_path)
        // while preserving user's custom keybinds & detail in userSeededIni.
        std::string reinstalledExe = uniRoot + "\\Reinstalled_FNAF\\FiveNightsatFreddys.exe";
        fa::writeFileAtomicUtf8Path(uniIni, "[fnaf_access_win]\r\nlang=fr\r\nsteam_exe_path=" + reinstalledExe + "\r\n");
        {
            std::wstring wInst = fa::utf8ToWidePath(uniIni);
            HANDLE hf = CreateFileW(wInst.c_str(), FILE_WRITE_ATTRIBUTES,
                                    FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                                    OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
            if (hf != INVALID_HANDLE_VALUE) {
                FILETIME nowFt{};
                GetSystemTimeAsFileTime(&nowFt);
                ULARGE_INTEGER uli{};
                uli.LowPart = nowFt.dwLowDateTime;
                uli.HighPart = nowFt.dwHighDateTime;
                uli.QuadPart += 50000000ULL; // +5 seconds newer than userSeededIni
                nowFt.dwLowDateTime = uli.LowPart;
                nowFt.dwHighDateTime = uli.HighPart;
                SetFileTime(hf, nullptr, nullptr, &nowFt);
                CloseHandle(hf);
            }
        }
        fa::Prefs afterReinstall;
        bool reinstallMergeOk = fa::loadPrefsWithInstallSeed(afterReinstall, userSeededIni, uniIni) &&
                                afterReinstall.lang == "fr" &&
                                afterReinstall.steamExePath == reinstalledExe &&
                                afterReinstall.keys.muteCall == 'J' &&
                                afterReinstall.detail == 1;
        // And if the user subsequently switches language in-app, the older install seed must NOT overwrite it again!
        afterReinstall.lang = "de";
        afterReinstall.save(userSeededIni);
        fa::Prefs afterPostReinstallEdit;
        reinstallMergeOk = reinstallMergeOk &&
                           fa::loadPrefsWithInstallSeed(afterPostReinstallEdit, userSeededIni, uniIni) &&
                           afterPostReinstallEdit.lang == "de";

        // 26d. Pause Menu toggling subtitles & detail persists immediately via onSavePrefs callback.
        fa::SpeechManager smP(nullptr);
        fa::InputManager imP;
        fa::DeathLog dlP;
        fa::PracticeSimBridge simP;
        reloadedUser.cueVolume = 0.0f;
        reloadedUser.vibration = false;
        reloadedUser.callSubtitles = true;
        reloadedUser.detail = 2;
        reloadedUser.save(userSeededIni);
        fa::NightController ncP(
            reloadedUser, smP, imP, dlP,
            []() {}, {}, {}, {},
            [&reloadedUser, &userSeededIni]() { reloadedUser.save(userSeededIni); });
        simP.startNight(1, 1000);
        ncP.start(&simP, 1000);
        ncP.handleAction(fa::Action::Pause, 1100);
        // Move down to item 3 (Phone call subtitles) and toggle OFF, then item 4 (Detail level) and cycle to 0 (minimal).
        ncP.handleAction(fa::Action::Down, 1110);
        ncP.handleAction(fa::Action::Down, 1120);
        ncP.handleAction(fa::Action::Down, 1130);
        ncP.handleAction(fa::Action::Right, 1140); // callSubtitles -> false
        ncP.handleAction(fa::Action::Down, 1150);
        ncP.handleAction(fa::Action::Confirm, 1160); // detail 2 -> 0
        ncP.stop();
        fa::Prefs afterPause;
        bool pausePersistOk = afterPause.load(userSeededIni) && !afterPause.callSubtitles && (afterPause.detail == 0);

        // Cleanup temporary Unicode directories
        fa::deleteFileUtf8Path(userSeededIni);
        fa::deleteFileUtf8Path(uniIni);
        RemoveDirectoryW(fbDirW.c_str());
        RemoveDirectoryW(uniRootW.c_str());

        if (!saveUniOk || !loadUniOk || !bomOk || !deathUniOk || !saveFileUniOk || !dbgUniOk ||
            !exeDirHelperOk || !filterLocalesOk || !writableSelfOk || !fallbackDirOk ||
            !seedMigrateOk || !userOverrideKeptOk || !reinstallMergeOk || !pausePersistOk) {
            std::printf("[FAIL] Suite 26 (Unicode/UserData): save=%d load=%d bom=%d death=%d fnafSave=%d dbg=%d exeDir=%d flt=%d wr=%d fb=%d seed=%d keep=%d reinst=%d pause=%d\n",
                        saveUniOk, loadUniOk, bomOk, deathUniOk, saveFileUniOk, dbgUniOk,
                        exeDirHelperOk, filterLocalesOk, writableSelfOk, fallbackDirOk,
                        seedMigrateOk, userOverrideKeptOk, reinstallMergeOk, pausePersistOk);
            failures++;
        } else {
            std::printf("[PASS] Windows multi-script UTF-8 file I/O, thread-safe log, 12-locale filters, AppData fallback & reinstall merge verified (14/14 checks).\n");
        }
    }

    // Suite 27: Ctrl completely removed from FNAF Access (reserved exclusively for NVDA), held-Ctrl stability & Ctrl+P guard.
    {
        fa::InputManager imCtrl;
        std::vector<fa::Action> acts;

        // 1. Menu mode WM_KEYDOWN: VK_CONTROL / VK_LCONTROL / VK_RCONTROL must emit ZERO game actions.
        imCtrl.setMode(fa::InputMode::Menu);
        imCtrl.handleKeyDown(VK_CONTROL, false);
        imCtrl.handleKeyDown(VK_LCONTROL, false);
        imCtrl.handleKeyDown(VK_RCONTROL, false);
        imCtrl.poll(500, acts);
        bool menuCtrlIgnoredOk = acts.empty();

        // 2. Night mode WH_KEYBOARD_LL + WM_KEYDOWN: never swallowed, zero actions emitted.
        imCtrl.setMode(fa::InputMode::Night);
        bool ctrlPassThroughOk = true;
        int nightCtrlActions = 0;
        for (int i = 0; i < 5; ++i) {
            bool swLDown = imCtrl.processHookKeyAssumingTargetForeground(VK_LCONTROL, true, false, false);
            bool swLUp   = imCtrl.processHookKeyAssumingTargetForeground(VK_LCONTROL, false, false, false);
            bool swRDown = imCtrl.processHookKeyAssumingTargetForeground(VK_RCONTROL, true, true, false);
            bool swRUp   = imCtrl.processHookKeyAssumingTargetForeground(VK_RCONTROL, false, true, false);
            if (swLDown || swLUp || swRDown || swRUp) ctrlPassThroughOk = false;
            imCtrl.handleKeyDown(VK_CONTROL, false);
            acts.clear();
            imCtrl.poll(1000 + i * 50, acts);
            nightCtrlActions += static_cast<int>(acts.size());
        }

        // 3. Hold VK_LCONTROL down for 500 ms with auto-repeats: 0 actions and 0 fallback restarts.
        int heldActions = 0;
        imCtrl.processHookKeyAssumingTargetForeground(VK_LCONTROL, true, false, false);
        for (int step = 0; step <= 10; ++step) {
            if (step > 0 && (step % 2) == 0) {
                imCtrl.processHookKeyAssumingTargetForeground(VK_LCONTROL, true, false, false);
            }
            acts.clear();
            imCtrl.poll(3000 + step * 50, acts);
            heldActions += static_cast<int>(acts.size());
        }

        // 4. While Ctrl is held, rebind pause to F8 so 'P' is unbound: 'P' must STILL be swallowed under Ctrl+P,
        //    and once Ctrl is released, unbound 'P' passes through normally.
        fa::KeyBindings customKb;
        customKb.pause = VK_F8;
        imCtrl.setKeyBindings(customKb);
        bool ctrlPSwallowedWhenUnbound =
            imCtrl.processHookKeyAssumingTargetForeground('P', true, false, false) &&
            imCtrl.processHookKeyAssumingTargetForeground('P', false, false, false);
        imCtrl.processHookKeyAssumingTargetForeground(VK_LCONTROL, false, false, false);
        acts.clear();
        imCtrl.poll(3600, acts);
        bool barePNotSwallowedWhenUnbound =
            !imCtrl.processHookKeyAssumingTargetForeground('P', true, false, false);

        // 5. PauseMenu mode: Ctrl never swallowed and emits 0 actions; reserved rebind guard blocks Ctrl.
        imCtrl.setMode(fa::InputMode::PauseMenu);
        int pauseCtrlActions = 0;
        for (int i = 0; i < 3; ++i) {
            if (imCtrl.processHookKeyAssumingTargetForeground(VK_LCONTROL, true, false, false) ||
                imCtrl.processHookKeyAssumingTargetForeground(VK_LCONTROL, false, false, false)) {
                ctrlPassThroughOk = false;
            }
            imCtrl.handleKeyDown(VK_LCONTROL, false);
            acts.clear();
            imCtrl.poll(4000 + i * 50, acts);
            pauseCtrlActions += static_cast<int>(acts.size());
        }
        bool ctrlReservedOk = fa::isReservedRebindVk(VK_CONTROL) &&
                              fa::isReservedRebindVk(VK_LCONTROL) &&
                              fa::isReservedRebindVk(VK_RCONTROL);

        bool zeroCtrlActionsOk = menuCtrlIgnoredOk && (nightCtrlActions == 0) && (pauseCtrlActions == 0);
        bool holdStableOk = (heldActions == 0) && (imCtrl.fallbackRestartCount() == 0);
        bool ctrlPGuardOk = ctrlPSwallowedWhenUnbound && barePNotSwallowedWhenUnbound;

        if (!ctrlPassThroughOk || !zeroCtrlActionsOk || !holdStableOk || !ctrlPGuardOk || !ctrlReservedOk) {
            std::printf("[FAIL] Suite 27 (Ctrl free for NVDA): pass=%d menu=%d night=%d pause=%d held=%d rst=%u guard=%d/%d res=%d\n",
                        ctrlPassThroughOk, menuCtrlIgnoredOk, nightCtrlActions, pauseCtrlActions,
                        heldActions, imCtrl.fallbackRestartCount(),
                        ctrlPSwallowedWhenUnbound, barePNotSwallowedWhenUnbound, ctrlReservedOk);
            failures++;
        } else {
            std::printf("[PASS] Ctrl completely removed from game (100%% free for NVDA), hook stability & Ctrl+P guard verified (7/7 checks).\n");
        }
    }

    // Suite 28: Steam URI path detection & Steamworks RestartAppIfNecessary PID handoff / timeout / Escape cancel.
    {
        bool steamLibOk =
            fa::SteamProcessBridge::isSteamLibraryExePath(
                "C:\\Program Files (x86)\\Steam\\steamapps\\common\\Five Nights at Freddy's\\FiveNightsatFreddys.exe") &&
            fa::SteamProcessBridge::isSteamLibraryExePath(
                "D:/Juegos_Ñ/SteamLibrary/steamapps/common/Five Nights at Freddy's/FiveNightsatFreddys.exe") &&
            !fa::SteamProcessBridge::isSteamLibraryExePath(
                "C:\\Downloads\\Portable_FNAF\\FiveNightsatFreddys.exe") &&
            !fa::SteamProcessBridge::isSteamLibraryExePath(
                "C:\\Program Files (x86)\\Steam\\steamapps\\common\\OtherGame\\Other.exe");

        struct MockSteamHandoffBridge : public fa::INightBridge {
            bool connected = false;
            uint32_t pid = 0;
            bool hasExit = false;
            uint32_t exitCode = 0;
            int frame = 0;
            int continueClicks = 0;
            fa::LaunchIntent titleIntent = fa::LaunchIntent::None;

            const char* name() const override { return "MockSteamHandoff"; }
            bool isConnected() const override { return connected; }
            bool isPractice() const override { return false; }
            uint32_t targetProcessId() const override { return pid; }
            bool hasLastProcessExitCode() const override { return hasExit; }
            uint32_t lastProcessExitCode() const override { return exitCode; }
            bool readSnapshot(fa::NightSnapshot& out, int64_t) override {
                if (!connected) return false;
                out = fa::NightSnapshot{};
                out.frame = frame;
                return true;
            }
            bool sendLook(int) override { return true; }
            bool sendToggleDoor(int) override { return true; }
            bool sendSetLight(int, bool) override { return true; }
            bool sendSetMonitor(bool) override { return true; }
            bool sendSelectCamera(int) override { return true; }
            bool sendMuteCall() override { return true; }
            bool sendHonkNose() override { return true; }
            bool sendClickContinue() override { ++continueClicks; return true; }
            bool sendTitleOption(fa::LaunchIntent intent) override { titleIntent = intent; return true; }
            void setPaused(bool) override {}
            void returnToMenu() override {}
        };

        fa::Prefs p28;
        p28.cueVolume = 0.0f;
        p28.vibration = false;
        fa::SpeechManager sm28(nullptr);
        fa::InputManager im28;
        fa::DeathLog dl28;
        MockSteamHandoffBridge bHandoff;
        bool exitedHandoff = false;
        fa::NightController nc28(p28, sm28, im28, dl28, [&exitedHandoff]() { exitedHandoff = true; });

        nc28.start(&bHandoff, 1000, fa::LaunchIntent::Continue);
        bHandoff.connected = true;
        bHandoff.pid = 12544;
        bHandoff.frame = 0;
        nc28.tick(1300);
        nc28.tick(2000);
        nc28.handleAction(fa::Action::Pause, 3000);
        nc28.handleAction(fa::Action::Pause, 26000);
        bHandoff.connected = false;
        bHandoff.pid = 0;
        bHandoff.hasExit = true;
        bHandoff.exitCode = 0;
        nc28.tick(26050);
        nc28.tick(26350);
        bool survivedRelaunchGap = !exitedHandoff && nc28.isActive() && (nc28.activeHookPid() == 0);

        bHandoff.connected = true;
        bHandoff.pid = 17680;
        bHandoff.hasExit = false;
        bHandoff.frame = 0;
        nc28.tick(29100);
        bool reattachedNewPid = !exitedHandoff && (nc28.activeHookPid() == 17680);
        nc28.tick(29800);
        bool clickedSecondPidWarn = (bHandoff.continueClicks == 2);
        bHandoff.frame = 1;
        nc28.tick(30100);
        nc28.tick(31100);
        bool preservedIntentOk = !exitedHandoff && (bHandoff.titleIntent == fa::LaunchIntent::Continue);
        nc28.stop();

        MockSteamHandoffBridge bCrash;
        bool exitedCrash = false;
        fa::NightController ncCrash(p28, sm28, im28, dl28, [&exitedCrash]() { exitedCrash = true; });
        bCrash.connected = true;
        bCrash.pid = 9001;
        bCrash.frame = 0;
        ncCrash.start(&bCrash, 1000, fa::LaunchIntent::Continue);
        bCrash.connected = false;
        bCrash.hasExit = true;
        bCrash.exitCode = 0xC0000005u;
        ncCrash.tick(2000);
        bool crashImmediateExitOk = exitedCrash && !ncCrash.isActive();

        MockSteamHandoffBridge bNever;
        bool exitedEsc = false;
        fa::NightController ncEsc(p28, sm28, im28, dl28, [&exitedEsc]() { exitedEsc = true; });
        ncEsc.start(&bNever, 1000, fa::LaunchIntent::NewGame);
        ncEsc.handleAction(fa::Action::Back, 2500);
        bool escCancelWaitOk = exitedEsc && !ncEsc.isActive();

        bool exitedTimeout = false;
        fa::NightController ncTimeout(p28, sm28, im28, dl28, [&exitedTimeout]() { exitedTimeout = true; });
        ncTimeout.start(&bNever, 1000, fa::LaunchIntent::NewGame);
        ncTimeout.tick(20000);
        bool stillWaitingAt19s = !exitedTimeout && ncTimeout.isActive();
        ncTimeout.tick(36500);
        bool timeoutExitOk = exitedTimeout && !ncTimeout.isActive();

        if (!steamLibOk || !survivedRelaunchGap || !reattachedNewPid || !clickedSecondPidWarn ||
            !preservedIntentOk || !crashImmediateExitOk || !escCancelWaitOk || !stillWaitingAt19s || !timeoutExitOk) {
            std::printf("[FAIL] Suite 28 (Steam Handoff): lib=%d gap=%d pid=%d clk=%d int=%d crsh=%d esc=%d w19=%d to=%d\n",
                        steamLibOk, survivedRelaunchGap, reattachedNewPid, clickedSecondPidWarn,
                        preservedIntentOk, crashImmediateExitOk, escCancelWaitOk, stillWaitingAt19s, timeoutExitOk);
            failures++;
        } else {
            std::printf("[PASS] Steam URI detection, RestartAppIfNecessary PID handoff, crash vs clean exit, Esc cancel & timeout verified (9/9 checks).\n");
        }
    }

    // Suite 29: Native Clickteam pause offsets, deferred pause tick forwarding, and PauseMenu F1 / custom Help & Pause hook keys.
    {
        bool pauseConstsOk = (fa::ClickteamBridge::kAppTransitionState == 0x1e4) &&
                             (fa::ClickteamBridge::kRhPauseCount == 0x178) &&
                             (fa::ClickteamBridge::kWmCommandPause == 0x03F4);

        fa::InputManager imPause;
        fa::KeyBindings kbPause;
        kbPause.help = VK_F2;
        kbPause.pause = VK_F8;
        imPause.setKeyBindings(kbPause);
        imPause.setMode(fa::InputMode::PauseMenu);

        bool swF1 = imPause.processHookKeyAssumingTargetForeground(VK_F1, true, false, false) &&
                    imPause.processHookKeyAssumingTargetForeground(VK_F1, false, false, false);
        bool swCustomHelp = imPause.processHookKeyAssumingTargetForeground(VK_F2, true, false, false) &&
                            imPause.processHookKeyAssumingTargetForeground(VK_F2, false, false, false);
        bool swCustomPause = imPause.processHookKeyAssumingTargetForeground(VK_F8, true, false, false) &&
                             imPause.processHookKeyAssumingTargetForeground(VK_F8, false, false, false);
        std::vector<fa::Action> pActs;
        imPause.poll(1000, pActs);
        int helpCount = 0;
        int pauseCount = 0;
        for (fa::Action a : pActs) {
            if (a == fa::Action::Help) ++helpCount;
            if (a == fa::Action::Pause) ++pauseCount;
        }
        bool pauseHookKeysOk = swF1 && swCustomHelp && swCustomPause && (helpCount == 2) && (pauseCount == 1);

        struct MockDeferredPauseBridge : public fa::INightBridge {
            int pausedTicks = 0;
            bool isPausedState = false;
            std::vector<std::string> order;
            const char* name() const override { return "MockDeferredPause"; }
            bool isConnected() const override { return true; }
            bool isPractice() const override { return false; }
            bool readSnapshot(fa::NightSnapshot& out, int64_t) override {
                out.frame = 3;
                return true;
            }
            void tick(int64_t) override {
                if (isPausedState) ++pausedTicks;
            }
            bool sendLook(int) override { return true; }
            bool sendToggleDoor(int) override { return true; }
            bool sendSetLight(int, bool) override { return true; }
            bool sendSetMonitor(bool) override { return true; }
            bool sendSelectCamera(int) override { return true; }
            bool sendMuteCall() override { return true; }
            bool sendHonkNose() override { return true; }
            bool sendClickContinue() override { return true; }
            void setPaused(bool p) override {
                isPausedState = p;
                order.push_back(p ? "setPaused(1)" : "setPaused(0)");
            }
            void returnToMenu() override {}
        };

        fa::Prefs p29;
        p29.cueVolume = 0.0f;
        p29.vibration = false;
        p29.lang = "es";
        fa::SpeechManager sm29(nullptr);
        fa::InputManager im29;
        fa::DeathLog dl29;
        MockDeferredPauseBridge bPause;
        fa::NightController nc29(
            p29, sm29, im29, dl29,
            []() {},
            [&bPause]() { bPause.order.push_back("focusApp"); });
        nc29.start(&bPause, 1000);
        nc29.handleAction(fa::Action::Pause, 1200);
        nc29.tick(1300);
        nc29.tick(1400);
        // Verify setPaused(true) happens BEFORE focusApp so FNAF Access always ends up on top of any dialog,
        // bridge_->tick() continues servicing deferred native pause while paused, and F1 speaks quick controls in PauseMenu!
        bool orderOk = (bPause.order.size() >= 2 && bPause.order[0] == "setPaused(1)" && bPause.order[1] == "focusApp");
        bool pausedTickForwardedOk = (bPause.pausedTicks == 2);
        nc29.handleAction(fa::Action::Help, 1450);
        bool pauseHelpSpokeOk = !nc29.lastAnnouncement().empty() && nc29.isPaused();
        nc29.handleAction(fa::Action::Pause, 1500);
        bool unpausedOk = !nc29.isPaused() && !bPause.isPausedState;
        nc29.stop();

        if (!pauseConstsOk || !pauseHookKeysOk || !orderOk || !pausedTickForwardedOk || !pauseHelpSpokeOk || !unpausedOk) {
            std::printf("[FAIL] Suite 29 (Native Pause): consts=%d keys=%d ord=%d tick=%d hlp=%d unp=%d\n",
                        pauseConstsOk, pauseHookKeysOk, orderOk, pausedTickForwardedOk, pauseHelpSpokeOk, unpausedOk);
            failures++;
        } else {
            std::printf("[PASS] Native Clickteam pause offsets, focus ordering, deferred pause tick & PauseMenu F1/Help hook verified (6/6 checks).\n");
        }
    }

    // Suite 30: Accessible 12-language selector submenu in Options and in-game Pause Menu (Left/Right + overlay).
    {
        const char* langIni = "self_test_suite30_lang.ini";
        fa::deleteFileUtf8Path(langIni);
        fa::Prefs p30;
        p30.cueVolume = 0.0f;
        p30.vibration = false;
        p30.lang = "es";
        p30.save(langIni);

        fa::SpeechManager sm30(nullptr);
        fa::SpeechBackend sb30;
        fa::InputManager im30;
        fa::DeathLog dl30;
        fa::SteamProcessBridge br30(p30);
        fa::MenuController menu30(p30, langIni, sm30, sb30, im30, br30, dl30,
                                  [](int, fa::LaunchIntent) {}, [](int) {}, []() {}, []() {});

        menu30.openMainMenu(1000);
        // Open Opciones -> Idioma
        for (int i = 0; i < 12; ++i) {
            const auto* scr = menu30.currentScreen();
            if (scr && scr->items[static_cast<size_t>(scr->focus)].label() == "Opciones") {
                menu30.handleAction(fa::Action::Confirm, 1050);
                break;
            }
            menu30.handleAction(fa::Action::Down, 1010 + i * 2);
        }
        for (int i = 0; i < 12; ++i) {
            const auto* scr = menu30.currentScreen();
            if (scr && scr->items[static_cast<size_t>(scr->focus)].label().find("Idioma") != std::string::npos) {
                menu30.handleAction(fa::Action::Confirm, 1100);
                break;
            }
            menu30.handleAction(fa::Action::Down, 1060 + i * 2);
        }

        const auto* langScr = menu30.currentScreen();
        // 12 locales + Back = 13 items, focused initially on Spanish ("es")
        bool openedLangMenuOk = langScr &&
                                (langScr->kind == fa::ScreenKind::Language) &&
                                (langScr->items.size() == 13) &&
                                (langScr->items[static_cast<size_t>(langScr->focus)].label() ==
                                 fa::LocaleManager::instance().displayName("es"));

        // Navigating Up/Down in the submenu must NOT prematurely change p30.lang; Escape cancels cleanly.
        menu30.handleAction(fa::Action::Up, 1120);
        menu30.handleAction(fa::Action::Up, 1130);
        bool browseNoPrematureChangeOk = (p30.lang == "es");
        menu30.handleAction(fa::Action::Back, 1140);
        bool cancelKeptLangOk = (p30.lang == "es") &&
                                menu30.currentScreen() &&
                                (menu30.currentScreen()->kind == fa::ScreenKind::Options);

        // Re-open Language submenu, pick French ("fr"), press Confirm -> saves .ini, pops to Options in French!
        menu30.handleAction(fa::Action::Confirm, 1160);
        bool pickedFrOk = false;
        if (menu30.currentScreen() && menu30.currentScreen()->kind == fa::ScreenKind::Language) {
            while (menu30.currentScreen()->focus > 0) {
                menu30.handleAction(fa::Action::Up, 1170);
            }
            for (int i = 0; i < 12; ++i) {
                const auto* cs = menu30.currentScreen();
                if (cs && cs->items[static_cast<size_t>(cs->focus)].label() ==
                    fa::LocaleManager::instance().displayName("fr")) {
                    menu30.handleAction(fa::Action::Confirm, 1200);
                    break;
                }
                menu30.handleAction(fa::Action::Down, 1180 + i);
            }
            fa::Prefs diskFr;
            pickedFrOk = (p30.lang == "fr") &&
                         diskFr.load(langIni) && (diskFr.lang == "fr") &&
                         menu30.currentScreen() &&
                         (menu30.currentScreen()->kind == fa::ScreenKind::Options) &&
                         (menu30.currentScreen()->title == fa::tr("fr", "menu.options.title"));
        }

        // Now test in-game Pause Menu language switching (both Left/Right cycling and Enter overlay)!
        fa::PracticeSimBridge sim30;
        bool overlayOpen = false;
        fa::NightController* ncPtr = nullptr;
        fa::NightController nc30(
            p30, sm30, im30, dl30,
            []() {}, {}, {}, {},
            [&p30, langIni]() { p30.save(langIni); },
            [&]() {
                overlayOpen = true;
                menu30.openLanguageOverlay(2200, [&]() {
                    overlayOpen = false;
                    if (ncPtr) ncPtr->announcePauseFocus(2300);
                });
            });
        ncPtr = &nc30;
        sim30.startNight(1, 2000);
        nc30.start(&sim30, 2000);
        nc30.handleAction(fa::Action::Pause, 2050);
        // Move to item 5 (Language) in Pause Menu
        for (int k = 0; k < 5; ++k) nc30.handleAction(fa::Action::Down, 2060 + k * 5);
        bool pauseAtLangOk = (nc30.pauseFocus() == 5);
        // Quick Right cycle from "fr" -> next locale, persists immediately
        nc30.handleAction(fa::Action::Right, 2100);
        std::string cycledCode = fa::LocaleManager::instance().nextLocale("fr", 1);
        fa::Prefs diskCycled;
        bool pauseCycleOk = (p30.lang == cycledCode) && diskCycled.load(langIni) && (diskCycled.lang == cycledCode);

        // Press Enter on Language in Pause Menu -> opens overlay, pick "en", closes overlay & translates Pause Menu!
        nc30.handleAction(fa::Action::Confirm, 2200);
        bool pauseOverlayOpenedOk = overlayOpen && menu30.currentScreen() &&
                                    (menu30.currentScreen()->kind == fa::ScreenKind::Language);
        if (pauseOverlayOpenedOk) {
            while (menu30.currentScreen()->focus > 0) {
                menu30.handleAction(fa::Action::Up, 2210);
            }
            for (int i = 0; i < 12; ++i) {
                const auto* cs = menu30.currentScreen();
                if (cs && cs->items[static_cast<size_t>(cs->focus)].label() ==
                    fa::LocaleManager::instance().displayName("en")) {
                    menu30.handleAction(fa::Action::Confirm, 2250);
                    break;
                }
                menu30.handleAction(fa::Action::Down, 2220 + i);
            }
        }
        fa::Prefs diskEn;
        bool pauseOverlayPickOk = !overlayOpen &&
                                  (p30.lang == "en") &&
                                  diskEn.load(langIni) && (diskEn.lang == "en") &&
                                  (nc30.pauseMenuText().find(fa::tr("en", "night.pause.item_0")) != std::string::npos);
        nc30.stop();
        fa::deleteFileUtf8Path(langIni);

        if (!openedLangMenuOk || !browseNoPrematureChangeOk || !cancelKeptLangOk || !pickedFrOk ||
            !pauseAtLangOk || !pauseCycleOk || !pauseOverlayOpenedOk || !pauseOverlayPickOk) {
            std::printf("[FAIL] Suite 30 (Language Selector): open=%d browse=%d cancel=%d pickFr=%d pIdx=%d pCyc=%d pOv=%d pPick=%d\n",
                        openedLangMenuOk, browseNoPrematureChangeOk, cancelKeptLangOk, pickedFrOk,
                        pauseAtLangOk, pauseCycleOk, pauseOverlayOpenedOk, pauseOverlayPickOk);
            failures++;
        } else {
            std::printf("[PASS] 12-language selector submenu in Options & in-game Pause Menu verified (8/8 checks).\n");
        }
    }

    // Suite 31: Speech UTF-8 codepoint duration, 4s max blocking cap, lazy SAPI 5 fallback, Tolk DLL & High-priority hour change.
    {
        // 7 Cyrillic codepoints (14 UTF-8 bytes) and 4 CJK codepoints (12 UTF-8 bytes) must match 7 and 4 ASCII chars!
        size_t cpAscii = fa::SpeechBackend::countUtf8Codepoints("Freddy!");
        size_t cpCyr   = fa::SpeechBackend::countUtf8Codepoints("\xD0\xA0\xD1\x83\xD1\x81\xD1\x81\xD0\xBA\xD0\xB8\xD0\xB9");
        size_t cpCjk   = fa::SpeechBackend::countUtf8Codepoints("\xE7\xAE\x80\xE4\xBD\x93\xE4\xB8\xAD\xE6\x96\x87");
        bool utf8CountOk = (cpAscii == 7) && (cpCyr == 7) && (cpCjk == 4) &&
                           (fa::SpeechManager::estimateDurationMs("Freddy!") ==
                            fa::SpeechManager::estimateDurationMs("\xD0\xA0\xD1\x83\xD1\x81\xD1\x81\xD0\xBA\xD0\xB8\xD0\xB9"));

        std::string longTranscript(2400, 'a');
        int64_t cappedDur = fa::SpeechManager::estimateDurationMs(longTranscript);
        bool cap4sOk = (cappedDur == fa::SpeechManager::kMaxBlockingDurationMs) && (cappedDur == 4000);

        // Verify a 2400-char High-priority transcript (T) does NOT block Normal-priority alerts after 4.1s,
        // and does NOT block High-priority hour changes (1 AM) even within 500 ms!
        fa::SpeechManager sm31(nullptr);
        bool saidTranscript = sm31.say("subtitle", longTranscript, fa::Priority::High, 1000, true);
        bool normalAfter4sOk = sm31.say("cam", "Bonnie on 2A", fa::Priority::Normal, 5100, false);

        struct MockHourBridge : public fa::INightBridge {
            fa::NightSnapshot snap;
            const char* name() const override { return "MockHour"; }
            bool isConnected() const override { return true; }
            bool isPractice() const override { return false; }
            bool readSnapshot(fa::NightSnapshot& out, int64_t) override { out = snap; return true; }
            bool sendLook(int) override { return true; }
            bool sendToggleDoor(int) override { return true; }
            bool sendSetLight(int, bool) override { return true; }
            bool sendSetMonitor(bool) override { return true; }
            bool sendSelectCamera(int) override { return true; }
            bool sendMuteCall() override { return true; }
            bool sendHonkNose() override { return true; }
            bool sendClickContinue() override { return true; }
            void setPaused(bool) override {}
            void returnToMenu() override {}
        };
        fa::Prefs p31;
        p31.cueVolume = 0.0f;
        p31.vibration = false;
        p31.lang = "en";
        fa::InputManager im31;
        fa::DeathLog dl31;
        MockHourBridge bHr;
        bHr.snap.frame = 3;
        bHr.snap.nightNumber = 1;
        bHr.snap.hour = 0;
        fa::NightController nc31(p31, sm31, im31, dl31, []() {});
        nc31.start(&bHr, 10000);
        // Trigger a High-priority transcript at t=10100, then advance hour 0 -> 1 at t=10300 (within 200ms!):
        // Because hour changes are now Priority::High, 1 AM MUST interrupt and never be lost!
        nc31.handleAction(fa::Action::CallTranscript, 10100);
        bHr.snap.hour = 1;
        nc31.tick(10300);
        bool hourNeverDroppedOk = (sm31.lastCategory() == "time") &&
                                  (sm31.lastPriority() == fa::Priority::High) &&
                                  (sm31.lastText().find("1 AM") != std::string::npos);
        nc31.stop();

        // Verify self-contained tolk.dll loads without prism.dll error, survives repeated Auto<->SAPI5 switches,
        // and lazy ensureSapiVoice() works cleanly.
        fa::SpeechBackend sbTolk;
        bool tolkInitOk = sbTolk.init(true);
        bool tolkLoadedOk = tolkInitOk && (sbTolk.kind() == fa::BackendKind::Tolk || sbTolk.kind() == fa::BackendKind::Sapi5 || sbTolk.kind() == fa::BackendKind::NvdaDirect);
        bool modeSwitchOk = sbTolk.initWithMode(1) && sbTolk.initWithMode(0) && sbTolk.initWithMode(1) && sbTolk.initWithMode(0);
        bool lazySapiOk = sbTolk.ensureSapiVoice() && sbTolk.hasSapiFallbackReady();
        sbTolk.stop();
        sbTolk.shutdown();

        if (!utf8CountOk || !cap4sOk || !saidTranscript || !normalAfter4sOk ||
            !hourNeverDroppedOk || !tolkLoadedOk || !modeSwitchOk || !lazySapiOk) {
            std::printf("[FAIL] Suite 31 (Speech/Tolk/SAPI): u8=%d cap=%d(%lld) tr=%d n4s=%d hr=%d tolk=%d sw=%d sapi=%d\n",
                        utf8CountOk, cap4sOk, static_cast<long long>(cappedDur), saidTranscript,
                        normalAfter4sOk, hourNeverDroppedOk, tolkLoadedOk, modeSwitchOk, lazySapiOk);
            failures++;
        } else {
            std::printf("[PASS] UTF-8 speech duration, 4s max cap, High-priority hours, pinned Tolk & lazy SAPI 5 verified (8/8 checks).\n");
        }
    }

    // Suite 32: Custom Night original FNAF 1 defaults (1/3/3/1), Frame 12 closed-loop AI stepper & Frame 3 unread states (2.4).
    {
        fa::Prefs p32;
        p32.cueVolume = 0.0f;
        p32.vibration = false;
        p32.simulateUnlocks = true;
        p32.lang = "en";
        fa::SpeechManager sm32(nullptr);
        fa::SpeechBackend sb32;
        fa::InputManager im32;
        fa::DeathLog dl32;
        fa::SteamProcessBridge br32(p32);
        fa::MenuController menu32(p32, "self_test_unused.ini", sm32, sb32, im32, br32, dl32,
                                  [](int, fa::LaunchIntent) {}, [](int) {}, []() {}, []() {});

        // 1. Verify original FNAF 1 Custom Night defaults (1/3/3/1, avoiding 1/9/8/7 Golden Freddy crash).
        bool defaults1331Ok = (menu32.customFreddy == 1) &&
                              (menu32.customBonnie == 3) &&
                              (menu32.customChica == 3) &&
                              (menu32.customFoxy == 1);

        // 2. Verify closed-loop Frame 12 AI stepper from {1,3,3,1} to {20,0,12,5} (19+3+9+4 = 35 exact steps -> Ready=0).
        int unreadyAi[4] = { 1, -1, 3, 1 };
        int targetAi[4]  = { 20, 0, 12, 5 };
        int slot = -1, dir = 0;
        bool waitWhenUnloadedOk = (fa::ClickteamBridge::nextCustomNightStep(unreadyAi, targetAi, slot, dir) == -1);
        int simAi[4] = { 1, 3, 3, 1 };
        int stepCount = 0;
        while (stepCount < 100) {
            int r = fa::ClickteamBridge::nextCustomNightStep(simAi, targetAi, slot, dir);
            if (r == 0) break;
            if (r < 0 || slot < 0 || slot >= 4 || (dir != -1 && dir != 1)) { stepCount = 999; break; }
            simAi[slot] += dir;
            ++stepCount;
        }
        bool stepperConvergedOk = waitWhenUnloadedOk && (stepCount == 35) &&
                                  (simAi[0] == 20 && simAi[1] == 0 && simAi[2] == 12 && simAi[3] == 5);

        // 3. Verify bounding-box center calculation (top-left vs centered hotspot) & jam marker threshold.
        int cx1 = 0, cy1 = 0, cx2 = 0, cy2 = 0;
        fa::ClickteamBridge::computeObjectCenter(1044, 603, 0, 0, 192, 82, cx1, cy1);
        fa::ClickteamBridge::computeObjectCenter(122, 470, 21, 32, 42, 64, cx2, cy2);
        bool objCenterOk = (cx1 == 1140 && cy1 == 644) && (cx2 == 122 && cy2 == 470);
        // "got you left"=(988,698) vs "ready to attack left"=(906,662); "got you right"=(1085,698) vs "ready to attack right"=(1160,662)
        bool jamThresholdOk =
            fa::ClickteamBridge::isAnimatronicAtJamMarker(988, 698, 988, 698) &&
            !fa::ClickteamBridge::isAnimatronicAtJamMarker(906, 662, 988, 698) &&
            fa::ClickteamBridge::isAnimatronicAtJamMarker(1085, 698, 1085, 698) &&
            !fa::ClickteamBridge::isAnimatronicAtJamMarker(1160, 662, 1085, 698);

        // 4. Verify NightController Frame 12 Custom Night auto-start & Frame 3 unread states (2.4).
        struct MockCustomAndStatesBridge : public fa::INightBridge {
            fa::NightSnapshot snap;
            int gotAi[4] = { -1, -1, -1, -1 };
            bool startedCustom = false;
            int doorToggles = 0;
            int lightOns = 0;
            const char* name() const override { return "MockCustomStates"; }
            bool isConnected() const override { return true; }
            bool isPractice() const override { return false; }
            bool readSnapshot(fa::NightSnapshot& out, int64_t) override { out = snap; return true; }
            bool sendLook(int s) override { snap.lookSide = s; return true; }
            bool sendToggleDoor(int) override { ++doorToggles; return true; }
            bool sendSetLight(int, bool on) override { if (on) ++lightOns; return true; }
            bool sendSetMonitor(bool open) override { snap.viewing = open ? 22 : 0; return true; }
            bool sendSelectCamera(int idx) override { snap.viewing = fa::camIndexToViewing(idx); return true; }
            bool sendMuteCall() override { return true; }
            bool sendHonkNose() override { return true; }
            bool sendClickContinue() override { return true; }
            bool sendTitleOption(fa::LaunchIntent) override { return true; }
            void setCustomNightLevels(int f, int b, int c, int x) override {
                gotAi[0] = f; gotAi[1] = b; gotAi[2] = c; gotAi[3] = x;
            }
            bool sendCustomNightStart() override { startedCustom = true; return true; }
            void setPaused(bool) override {}
            void returnToMenu() override {}
        };

        MockCustomAndStatesBridge b32;
        b32.snap.frame = 12;
        b32.snap.nightNumber = 7;
        fa::NightController nc32(p32, sm32, im32, dl32, []() {});
        nc32.setCustomNightLevels(4, 12, 8, 2);
        nc32.start(&b32, 1000, fa::LaunchIntent::CustomNight);
        nc32.tick(1700);
        bool customWiredOk = b32.startedCustom &&
                             (b32.gotAi[0] == 4 && b32.gotAi[1] == 12 && b32.gotAi[2] == 8 && b32.gotAi[3] == 2);

        // Transition to Frame 3 (Office) and test leftResponsive/rightResponsive, foxyBangCount, goldenPoster2B & posterDifferent2B!
        b32.snap.frame = 3;
        nc32.tick(2000);
        b32.snap.leftResponsive = false;
        b32.snap.rightResponsive = false;
        nc32.tick(3000);
        nc32.handleAction(fa::Action::LookLeft, 3050);
        nc32.tick(3060);
        nc32.handleAction(fa::Action::ContextDoor, 3100);
        bool leftDoorJammedOk = (b32.doorToggles == 0) &&
                                (nc32.lastAnnouncement() == fa::tr("en", "night.door.left_unresp"));
        nc32.handleAction(fa::Action::LightContextDown, 3150);
        bool leftLightJammedOk = (b32.lightOns == 0) &&
                                 (nc32.lastAnnouncement() == fa::tr("en", "night.light.left_unresp"));
        nc32.handleAction(fa::Action::LookRight, 3200);
        nc32.handleAction(fa::Action::LookRight, 3220);
        nc32.tick(3230);
        nc32.handleAction(fa::Action::ContextDoor, 3250);
        bool rightDoorJammedOk = (b32.doorToggles == 0) &&
                                 (nc32.lastAnnouncement() == fa::tr("en", "night.door.right_unresp"));
        bool jammedOk = leftDoorJammedOk && leftLightJammedOk && rightDoorJammedOk;

        // Foxy bang count increment (Val("chica", 15): 0 -> 1)
        b32.snap.foxyBangCount = 1;
        nc32.tick(3400);
        bool foxyBangOk = (nc32.lastAnnouncement() == fa::tr("en", "night.foxy_bang"));

        // Cam 2B (viewing == 22): posterDifferent2B vs goldenPoster2B
        b32.snap.viewing = 22;
        b32.snap.posterDifferent2B = true;
        b32.snap.goldenPoster2B = false;
        nc32.tick(3600);
        bool diffPosterOk = (nc32.lastAnnouncement().find(fa::tr("en", "cam.2b.diff_poster")) != std::string::npos);
        b32.snap.goldenPoster2B = true;
        nc32.tick(3800);
        bool goldenPosterOk = (nc32.lastAnnouncement() == fa::tr("en", "cam.2b.golden_poster"));
        nc32.stop();

        if (!defaults1331Ok || !stepperConvergedOk || !objCenterOk || !jamThresholdOk ||
            !customWiredOk || !jammedOk || !foxyBangOk || !diffPosterOk || !goldenPosterOk) {
            std::printf("[FAIL] Suite 32 (Custom Night & Frame 3 States): def=%d step=%d(%d) ctr=%d jamThr=%d wire=%d jam=%d bang=%d diff=%d gold=%d\n",
                        defaults1331Ok, stepperConvergedOk, stepCount, objCenterOk, jamThresholdOk,
                        customWiredOk, jammedOk, foxyBangOk, diffPosterOk, goldenPosterOk);
            failures++;
        } else {
            std::printf("[PASS] Custom Night 1/3/3/1 defaults, Frame 12 AI stepper & Frame 3 unread states verified (9/9 checks).\n");
        }
    }

    // Suite 33: PR #1 improvements — key release under NVDA modifiers, held key across mode switch,
    // wakeEvent signalling, and silent Alt+Tab auto-pause over Clickteam native pause.
    {
        fa::InputManager im33;
        im33.setMode(fa::InputMode::Night);
        std::vector<fa::Action> acts33;
        auto countAct = [&](fa::Action target) {
            acts33.clear();
            im33.poll(1000, acts33);
            return static_cast<int>(std::count(acts33.begin(), acts33.end(), target));
        };

        bool wakeEventExistsOk = (im33.wakeEvent() != nullptr);

        // 1. Key 'T' pressed, then VK_INSERT pressed before 'T' is released:
        //    'T' release MUST still be tracked so the next 'T' press isn't dropped as auto-repeat,
        //    and Insert+T while Insert is held MUST pass through to NVDA untouched!
        bool tDownOk = im33.processHookKeyAssumingTargetForeground('T', true, false, false);
        bool wakeSignalledOk = wakeEventExistsOk &&
                               (WaitForSingleObject(static_cast<HANDLE>(im33.wakeEvent()), 0) == WAIT_OBJECT_0);
        im33.processHookKeyAssumingTargetForeground(VK_INSERT, true, true, false);
        bool tUpWhileInsertOk = im33.processHookKeyAssumingTargetForeground('T', false, false, false);
        bool insertTPassesToNvdaOk = !im33.processHookKeyAssumingTargetForeground('T', true, false, false);
        im33.processHookKeyAssumingTargetForeground('T', false, false, false);
        im33.processHookKeyAssumingTargetForeground(VK_INSERT, false, true, false);
        bool tFirstCountOk = (countAct(fa::Action::CallTranscript) == 1);
        im33.processHookKeyAssumingTargetForeground('T', true, false, false);
        bool tSecondNotDroppedOk = (countAct(fa::Action::CallTranscript) == 1);
        im33.processHookKeyAssumingTargetForeground('T', false, false, false);
        countAct(fa::Action::CallTranscript);

        // 2. 'P' held across Night -> PauseMenu mode switch is auto-repeat, NOT an immediate unpause.
        im33.processHookKeyAssumingTargetForeground('P', true, false, false);
        bool pFirstOk = (countAct(fa::Action::Pause) == 1);
        im33.setMode(fa::InputMode::PauseMenu);
        im33.processHookKeyAssumingTargetForeground('P', true, false, false);
        bool pHeldNoBounceOk = (countAct(fa::Action::Pause) == 0);
        im33.processHookKeyAssumingTargetForeground('P', false, false, false);

        // 3. Alt+Tab auto-pause over Clickteam native pause: stays silent & leaves focus until returning.
        struct MockAltTabBridge : public fa::INightBridge {
            bool fg = true;
            bool paused = false;
            int pausedTicks = 0;
            const char* name() const override { return "MockAltTab"; }
            bool isConnected() const override { return true; }
            bool isPractice() const override { return false; }
            bool isGameForeground() const override { return fg; }
            bool readSnapshot(fa::NightSnapshot& out, int64_t) override {
                out = fa::NightSnapshot{};
                out.frame = 3;
                return true;
            }
            void tick(int64_t) override {
                if (paused) ++pausedTicks;
            }
            bool sendLook(int) override { return true; }
            bool sendToggleDoor(int) override { return true; }
            bool sendSetLight(int, bool) override { return true; }
            bool sendSetMonitor(bool) override { return true; }
            bool sendSelectCamera(int) override { return true; }
            bool sendMuteCall() override { return true; }
            bool sendHonkNose() override { return true; }
            bool sendClickContinue() override { return true; }
            void setPaused(bool p) override { paused = p; }
            void returnToMenu() override {}
        } awayBr;

        fa::Prefs p33;
        p33.cueVolume = 0.0f;
        p33.vibration = false;
        p33.lang = "es";
        fa::SpeechManager sm33(nullptr);
        fa::InputManager imAway;
        fa::DeathLog dl33;
        int focusedCount = 0;
        int quietShowCount = 0;
        fa::NightController nc33(
            p33, sm33, imAway, dl33,
            []() {},
            [&]() { ++focusedCount; },
            {},
            {},
            {},
            {},
            [&]() { ++quietShowCount; });
        nc33.start(&awayBr, 1000);
        nc33.tick(1010);
        awayBr.fg = false;
        nc33.tick(1020);
        nc33.tick(1100);
        bool briefBlurIgnoredOk = !nc33.isPaused();
        nc33.tick(1200);
        bool silentAutoPausedOk = nc33.isPaused() && awayBr.paused &&
                                  (quietShowCount == 1) && (focusedCount == 0) &&
                                  (sm33.lastCategory() != "pause");
        nc33.tick(1250);
        bool nativePauseTickedOk = (awayBr.pausedTicks >= 1);
        nc33.onAppWindowActivated(1500);
        bool activatedSpokePauseOk = (sm33.lastCategory() == "pause");
        nc33.handleAction(fa::Action::Confirm, 1600);
        bool resumedCleanlyOk = !nc33.isPaused() && !awayBr.paused;
        nc33.stop();

        bool hookModReleaseOk = tDownOk && wakeSignalledOk && tUpWhileInsertOk &&
                                insertTPassesToNvdaOk && tFirstCountOk && tSecondNotDroppedOk;
        bool modeHoldOk = pFirstOk && pHeldNoBounceOk;
        bool altTabFlowOk = briefBlurIgnoredOk && silentAutoPausedOk &&
                            nativePauseTickedOk && activatedSpokePauseOk && resumedCleanlyOk;

        if (!hookModReleaseOk || !modeHoldOk || !altTabFlowOk) {
            std::printf("[FAIL] Suite 33 (PR #1 Latency/Hook/Alt+Tab): mod=%d(d=%d w=%d u=%d p=%d c1=%d c2=%d) hold=%d(%d/%d) altTab=%d(b=%d a=%d t=%d s=%d r=%d)\n",
                        hookModReleaseOk, tDownOk, wakeSignalledOk, tUpWhileInsertOk,
                        insertTPassesToNvdaOk, tFirstCountOk, tSecondNotDroppedOk,
                        modeHoldOk, pFirstOk, pHeldNoBounceOk,
                        altTabFlowOk, briefBlurIgnoredOk, silentAutoPausedOk,
                            nativePauseTickedOk, activatedSpokePauseOk, resumedCleanlyOk);
            failures++;
        } else {
            std::printf("[PASS] Hook key-release under NVDA modifiers, mode-switch hold guard & Alt+Tab native auto-pause verified (13/13 checks).\n");
        }
    }

    std::remove("self_test_unused.ini");
    std::printf("=== Self-test finished with %d failure(s) ===\n", failures);
    return failures == 0 ? 0 : 1;
}

static void renderWindow(HWND hwnd) {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hwnd, &ps);
    RECT rc;
    GetClientRect(hwnd, &rc);

    HBRUSH bg = CreateSolidBrush(RGB(12, 12, 16));
    FillRect(hdc, &rc, bg);
    DeleteObject(bg);

    SetBkMode(hdc, TRANSPARENT);
    if (!gApp) {
        EndPaint(hwnd, &ps);
        return;
    }

    HFONT titleFont = CreateFontW(30, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                  OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                  DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    HFONT itemFont = CreateFontW(22, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                 OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                 DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    HFONT itemBold = CreateFontW(22, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                 OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                 DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    HFONT hintFont = CreateFontW(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                 OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                 DEFAULT_PITCH | FF_SWISS, L"Segoe UI");

    int x = 36;
    int y = 28;

    if (gApp->mode == AppMode::Night && gApp->night && !gApp->pauseHelpOpen) {
        SelectObject(hdc, titleFont);
        SetTextColor(hdc, RGB(255, 215, 110));
        std::wstring wt = fa::SpeechBackend::utf8ToWide(
            fa::tr(gApp->prefs.lang, "app.window_title_night"));
        RECT tr{x, y, rc.right - x, y + 48};
        DrawTextW(hdc, wt.c_str(), -1, &tr, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
        y += 62;

        SelectObject(hdc, itemFont);
        SetTextColor(hdc, RGB(230, 235, 245));
        std::wstring body = fa::SpeechBackend::utf8ToWide(gApp->night->statusSummaryLines());
        RECT br{x, y, rc.right - x, rc.bottom - 56};
        DrawTextW(hdc, body.c_str(), -1, &br, DT_LEFT | DT_WORDBREAK);

        SelectObject(hdc, hintFont);
        SetTextColor(hdc, RGB(165, 180, 205));
        std::wstring wh = fa::SpeechBackend::utf8ToWide(gApp->night->hintBar());
        RECT hr{x, rc.bottom - 38, rc.right - x, rc.bottom - 8};
        DrawTextW(hdc, wh.c_str(), -1, &hr, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
    } else if (gApp->menu && gApp->menu->currentScreen()) {
        const fa::MenuScreen* scr = gApp->menu->currentScreen();
        SelectObject(hdc, titleFont);
        SetTextColor(hdc, RGB(255, 215, 110));
        std::wstring wt = fa::SpeechBackend::utf8ToWide(scr->title);
        RECT tr{x, y, rc.right - x, y + 48};
        DrawTextW(hdc, wt.c_str(), -1, &tr, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
        y += 58;

        int maxItemsAreaBottom = rc.bottom - 56;
        int visibleSlots = std::max(1, (maxItemsAreaBottom - y) / 48);
        int firstVisible = 0;
        if (scr->focus >= visibleSlots) {
            firstVisible = scr->focus - visibleSlots + 1;
        }
        for (size_t i = static_cast<size_t>(firstVisible); i < scr->items.size(); ++i) {
            bool focused = (static_cast<int>(i) == scr->focus);
            std::string line = (focused ? ">> " : "   ") + scr->items[i].label();
            std::wstring wl = fa::SpeechBackend::utf8ToWide(line);
            if (focused) {
                HBRUSH hi = CreateSolidBrush(RGB(36, 42, 66));
                RECT hr{x - 10, y - 4, rc.right - x + 10, y + 36};
                FillRect(hdc, &hr, hi);
                DeleteObject(hi);
                SelectObject(hdc, itemBold);
                SetTextColor(hdc, RGB(255, 255, 255));
            } else {
                SelectObject(hdc, itemFont);
                SetTextColor(hdc, RGB(195, 200, 215));
            }
            RECT ir{x, y, rc.right - x, maxItemsAreaBottom};
            int h = DrawTextW(hdc, wl.c_str(), -1, &ir, DT_LEFT | DT_WORDBREAK);
            y += (h > 28 ? h : 28) + 12;
            if (y > maxItemsAreaBottom) break;
        }

        SelectObject(hdc, hintFont);
        SetTextColor(hdc, RGB(165, 180, 205));
        std::wstring wh = fa::SpeechBackend::utf8ToWide(gApp->menu->hintBar());
        RECT hr{x, rc.bottom - 38, rc.right - x, rc.bottom - 8};
        DrawTextW(hdc, wh.c_str(), -1, &hr, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
    }

    DeleteObject(titleFont);
    DeleteObject(itemFont);
    DeleteObject(itemBold);
    DeleteObject(hintFont);
    EndPaint(hwnd, &ps);
}

static void focusAppWindow(HWND hwnd) {
    if (!hwnd || !IsWindow(hwnd)) return;
    // Zero-delta input event lets Windows grant SetForegroundWindow without calling AttachThreadInput
    // (avoiding any coupling between our UI thread and a potentially busy target window).
    INPUT nudge{};
    nudge.type = INPUT_MOUSE;
    SendInput(1, &nudge, sizeof(INPUT));
    ShowWindow(hwnd, IsIconic(hwnd) ? SW_RESTORE : SW_SHOW);
    SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
    SetWindowPos(hwnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
    SetForegroundWindow(hwnd);
    BringWindowToTop(hwnd);
    SetFocus(hwnd);
}

static LRESULT CALLBACK wndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_KEYDOWN: {
        bool repeat = (lParam & (1LL << 30)) != 0;
        if (gApp) gApp->input.handleKeyDown(static_cast<uint32_t>(wParam), repeat);
        return 0;
    }
    case WM_KEYUP: {
        if (gApp) gApp->input.handleKeyUp(static_cast<uint32_t>(wParam));
        return 0;
    }
    case WM_ACTIVATE:
        if (gApp && LOWORD(wParam) != WA_INACTIVE) gApp->activated = true;
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    case WM_PAINT:
        renderWindow(hwnd);
        return 0;
    case WM_DESTROY:
        if (gApp) gApp->running = false;
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
}

} // namespace

int main(int argc, char** argv) {
    enablePerMonitorDpiAwareness();

    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--self-test") == 0) {
            return runSelfTest();
        }
        if (std::strcmp(argv[i], "--probe-game") == 0) {
            return runProbeGame();
        }
        if (std::strcmp(argv[i], "--simulate-live") == 0) {
            return runSimulateLive();
        }
    }

    AppState app;
    gApp = &app;

    std::string baseDir = getExeDir();
    std::string dataDir = fa::resolveUserDataDir(baseDir);
    std::string installPrefsPath = baseDir + "\\fnaf_access_win.ini";
    app.prefsPath = dataDir + "\\fnaf_access_win.ini";
    app.deathLogPath = dataDir + "\\fnaf_access_deaths.log";
    std::string debugLogPath = dataDir + "\\fnaf_access_debug.log";
    app.liveBridge.setLogPath(debugLogPath);
    app.input.setLogPath(debugLogPath);
    fa::LocaleManager::instance().loadDefaultDirs();
    fa::loadPrefsWithInstallSeed(app.prefs, app.prefsPath, installPrefsPath);
    app.deathLog.setPath(app.deathLogPath);

    app.backend.initWithMode(app.prefs.voiceBackend);
    app.backend.applySapiSettings(app.prefs.sapiRate, app.prefs.sapiVolume);
    app.speech.setBackend(&app.backend);
    app.speech.setEnabled(app.prefs.readerEnabled);

    app.input.init();
    app.input.setKeyBindings(app.prefs.keys);
    app.input.setVibrationEnabled(app.prefs.vibration);

    fa::SteamProcessBridge bridge(app.prefs);
    app.bridge = &bridge;

    {
        char diagBuf[256];
        std::snprintf(diagBuf, sizeof(diagBuf),
                      "[STARTUP_DIAG] backend=%s nvda=%d gameFound=%d dpi=%u screen=%dx%d dataDirFallback=%d",
                      app.backend.name().c_str(),
                      app.backend.isNvdaRunning() ? 1 : 0,
                      bridge.isSteamGameInstalled() ? 1 : 0,
                      querySystemDpi(),
                      GetSystemMetrics(SM_CXSCREEN),
                      GetSystemMetrics(SM_CYSCREEN),
                      (dataDir != baseDir) ? 1 : 0);
        fa::appendDebugLogLineUtf8(debugLogPath, diagBuf, false);
    }

    fa::NightController night(
        app.prefs, app.speech, app.input, app.deathLog,
        [&app]() {
            app.pauseHelpOpen = false;
            app.mode = AppMode::Menu;
            app.input.setHookTargetPid(0);
            app.input.setMode(fa::InputMode::Menu);
            if (app.bridge) app.bridge->refresh();
            if (app.hwnd) focusAppWindow(app.hwnd);
            if (app.menu) app.menu->openMainMenu(fa::nowMs());
            if (app.hwnd) InvalidateRect(app.hwnd, nullptr, FALSE);
        },
        [&app]() {
            if (app.hwnd) focusAppWindow(app.hwnd);
        },
        [&app]() {
            if (!app.menu) return;
            app.pauseHelpOpen = true;
            app.menu->openHelpOverlay(fa::nowMs(), [&app]() {
                app.pauseHelpOpen = false;
                if (app.night) app.night->announcePauseFocus(fa::nowMs());
                if (app.hwnd) InvalidateRect(app.hwnd, nullptr, FALSE);
            });
            if (app.hwnd) InvalidateRect(app.hwnd, nullptr, FALSE);
        },
        [&app]() {
            if (app.hwnd && IsWindow(app.hwnd)) {
                ShowWindow(app.hwnd, SW_HIDE);
            }
        },
        [&app]() {
            app.prefs.save(app.prefsPath);
        },
        [&app]() {
            if (!app.menu) return;
            app.pauseHelpOpen = true;
            app.menu->openLanguageOverlay(fa::nowMs(), [&app]() {
                app.pauseHelpOpen = false;
                if (app.night) app.night->announcePauseFocus(fa::nowMs());
                if (app.hwnd) InvalidateRect(app.hwnd, nullptr, FALSE);
            });
            if (app.hwnd) InvalidateRect(app.hwnd, nullptr, FALSE);
        },
        [&app]() {
            // Make our Pause Menu window reachable via Alt+Tab without stealing focus from the program the user switched to.
            if (app.hwnd && IsWindow(app.hwnd)) {
                SetWindowPos(app.hwnd, HWND_BOTTOM, 0, 0, 0, 0,
                             SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
                InvalidateRect(app.hwnd, nullptr, FALSE);
            }
        });
    app.night = &night;

    fa::MenuController menu(
        app.prefs, app.prefsPath, app.speech, app.backend, app.input, bridge, app.deathLog,
        [&app](int /*nightNum*/, fa::LaunchIntent intent) {
            app.liveBridge.setTargetExePath(app.bridge ? app.bridge->steamExePath() : "");
            if (intent == fa::LaunchIntent::CustomNight && app.menu) {
                app.night->setCustomNightLevels(app.menu->customFreddy,
                                                app.menu->customBonnie,
                                                app.menu->customChica,
                                                app.menu->customFoxy);
            }
            app.liveBridge.attach(); // best-effort; NightController::tick retries every 250 ms
            app.mode = AppMode::Night;
            app.night->start(&app.liveBridge, fa::nowMs(), intent);
            if (app.hwnd) InvalidateRect(app.hwnd, nullptr, FALSE);
        },
        [&app](int nightNum) {
            int64_t t = fa::nowMs();
            app.practiceBridge.startNight(nightNum, t);
            app.mode = AppMode::Night;
            app.night->start(&app.practiceBridge, t);
            if (app.hwnd) InvalidateRect(app.hwnd, nullptr, FALSE);
        },
        [&app]() {
            int64_t t = fa::nowMs();
            app.practiceBridge.startTutorial(t);
            app.mode = AppMode::Night;
            app.night->start(&app.practiceBridge, t);
            if (app.hwnd) InvalidateRect(app.hwnd, nullptr, FALSE);
        },
        [&app]() {
            app.running = false;
            if (app.hwnd) PostMessageW(app.hwnd, WM_CLOSE, 0, 0);
        });
    app.menu = &menu;

    WNDCLASSW wc{};
    wc.lpfnWndProc = wndProc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = L"FnafAccessWinMenu";
    wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(
        0,
        wc.lpszClassName,
        L"FNAF Access Windows",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 920, 620,
        nullptr, nullptr, wc.hInstance, nullptr);
    if (!hwnd) return 1;
    app.hwnd = hwnd;

    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);

    menu.openMainMenu(fa::nowMs());
    InvalidateRect(hwnd, nullptr, FALSE);

    std::vector<fa::Action> actions;
    int64_t lastPaintMs = 0;
    int64_t practiceAwaySinceMs = 0;
    bool practiceSawForeground = false;
    bool fineTimer = false;
    HANDLE keyEvent = static_cast<HANDLE>(app.input.wakeEvent());
    MSG msg{};
    while (app.running) {
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                app.running = false;
                break;
            }
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (!app.running) break;

        actions.clear();
        int64_t t = fa::nowMs();
        app.input.poll(t, actions);

        bool live = (app.mode == AppMode::Night && app.night->activeHookPid() != 0);
        if (live && !actions.empty()) {
            // XInput is read globally: ignore gamepad actions while another unrelated program holds foreground.
            DWORD fgPid = 0;
            GetWindowThreadProcessId(GetForegroundWindow(), &fgPid);
            if (fgPid != GetCurrentProcessId() && fgPid != app.night->activeHookPid()) {
                actions.clear();
            }
        }

        if (app.activated) {
            app.activated = false;
            if (app.mode == AppMode::Night && !app.pauseHelpOpen) {
                night.onAppWindowActivated(t);
            }
        }
        if (app.mode == AppMode::Night && !live && app.practiceBridge.isConnected() && !night.isPaused()) {
            if (GetForegroundWindow() == hwnd) {
                practiceSawForeground = true;
                practiceAwaySinceMs = 0;
            } else if (practiceSawForeground) {
                if (practiceAwaySinceMs == 0) practiceAwaySinceMs = t;
                else if (t - practiceAwaySinceMs >= 150) night.autoPause(t);
            }
        } else {
            practiceAwaySinceMs = 0;
            if (app.mode != AppMode::Night) practiceSawForeground = false;
        }

        if (app.mode == AppMode::Night) {
            if (app.pauseHelpOpen) {
                night.tick(t); // keeps servicing any deferred native Clickteam pause while an overlay is open
                if (!actions.empty()) {
                    for (fa::Action a : actions) {
                        if (!app.pauseHelpOpen) break;
                        if (a == fa::Action::Pause) {
                            while (app.pauseHelpOpen) {
                                menu.handleAction(fa::Action::Back, t);
                            }
                        } else {
                            menu.handleAction(a, t);
                        }
                    }
                    InvalidateRect(hwnd, nullptr, FALSE);
                }
            } else {
                for (fa::Action a : actions) {
                    night.handleAction(a, t);
                }
                night.tick(t);
                if (!actions.empty() || (t - lastPaintMs >= 250)) {
                    lastPaintMs = t;
                    InvalidateRect(hwnd, nullptr, FALSE);
                }
            }
        } else {
            uint32_t capturedVk = 0;
            if (app.input.consumeCapturedKey(capturedVk)) {
                menu.handleKeyCapture(capturedVk, t);
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            if (!actions.empty()) {
                for (fa::Action a : actions) {
                    menu.handleAction(a, t);
                }
                InvalidateRect(hwnd, nullptr, FALSE);
            }
        }

        // Request 1 ms timer resolution only during an active unpaused night, and wake immediately on hook keys.
        bool playing = (app.mode == AppMode::Night && !night.isPaused());
        if (playing != fineTimer) {
            fineTimer = playing;
            if (playing) timeBeginPeriod(1);
            else timeEndPeriod(1);
        }
        if (keyEvent) {
            MsgWaitForMultipleObjects(1, &keyEvent, FALSE, playing ? 10 : 16, QS_ALLINPUT);
        } else {
            Sleep(playing ? 10 : 16);
        }
    }
    if (fineTimer) timeEndPeriod(1);

    night.stop();
    app.speech.stop();
    app.input.shutdown();
    app.backend.shutdown();
    return 0;
}
