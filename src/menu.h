#pragma once

#include "death_log.h"
#include "game_bridge.h"
#include "input.h"
#include "night_state.h"
#include "prefs.h"
#include "speech.h"

#include <functional>
#include <string>
#include <vector>

namespace fa {

struct MenuItem {
    std::function<std::string()> label;
    std::function<void()> onActivate;
    std::function<void(int)> onAdjust; // -1 left, +1 right
    bool isText = false;
};

enum class ScreenKind {
    Other,
    Main,
    Options,
    Language,
    Voice,
    Sound,
    Narration,
    Keybinds,
    Deaths,
    System,
    PiaCreator,
    VgStudio,
};

struct MenuScreen {
    std::string title;
    std::string intro;
    std::vector<MenuItem> items;
    int focus = 0;
    ScreenKind kind = ScreenKind::Other;
};

class MenuController {
public:
    MenuController(Prefs& prefs,
                   const std::string& prefsPath,
                   SpeechManager& speech,
                   SpeechBackend& backend,
                   InputManager& input,
                   IGameBridge& bridge,
                   DeathLog& deathLog,
                   std::function<void(int nightNumber, LaunchIntent intent)> onStartLiveNight,
                   std::function<void(int nightNumber)> onStartPracticeNight,
                   std::function<void()> onStartTutorial,
                   std::function<void()> onQuit);

    void openMainMenu(int64_t nowMs);
    void openHelpOverlay(int64_t nowMs, std::function<void()> onClose);
    void openLanguageOverlay(int64_t nowMs, std::function<void()> onClose);
    void handleAction(Action action, int64_t nowMs);
    bool isCapturingKey() const { return capturingKeySlot_ >= 0; }
    void handleKeyCapture(uint32_t vk, int64_t nowMs);

    const MenuScreen* currentScreen() const;
    size_t stackDepth() const { return stack_.size(); }
    std::string hintBar() const;
    const std::string& lastStatus() const { return lastStatus_; }
    static std::wstring buildOpenFileFilterWide(const std::string& filterSpec);

    // Direct custom night levels (0..20), matching original FNAF 1 defaults (1/3/3/1)
    int customFreddy = 1;
    int customBonnie = 3;
    int customChica = 3;
    int customFoxy = 1;

private:
    MenuScreen buildMainMenu();
    MenuScreen buildCustomNight();
    MenuScreen buildOptions();
    MenuScreen buildLanguageMenu();
    MenuScreen buildVoice();
    MenuScreen buildSound();
    MenuScreen buildDeathHistory();
    MenuScreen buildNarration();
    MenuScreen buildKeybinds();
    MenuScreen buildSystemStatus();
    MenuScreen buildPiaBlindAudioGamer();
    MenuScreen buildVgStudio();
    MenuScreen buildHelp();
    MenuScreen buildPhoneCallsHelp();
    MenuScreen buildAnimatronics();
    MenuScreen buildTextPage(const std::string& title, const std::vector<std::string>& lines);
    MenuScreen buildByKind(ScreenKind kind);

    void pushScreen(MenuScreen screen, int64_t nowMs);
    void popScreen(int64_t nowMs);
    void rebuildMainInPlace();
    void applyPendingRebuilds(int64_t nowMs, bool speakAfter);
    void speakFocus(int64_t nowMs, const std::string& prefix = "");
    void savePrefs();
    bool promptSelectGameExe(int64_t nowMs);

    std::string yn(bool v) const;
    std::string detailName() const;

    Prefs& prefs_;
    std::string prefsPath_;
    SpeechManager& speech_;
    SpeechBackend& backend_;
    InputManager& input_;
    IGameBridge& bridge_;
    DeathLog& deathLog_;
    std::function<void(int nightNumber, LaunchIntent intent)> onStartLiveNight_;
    std::function<void(int nightNumber)> onStartPracticeNight_;
    std::function<void()> onStartTutorial_;
    std::function<void()> onQuit_;
    std::function<void()> overlayOnClose_;
    std::vector<MenuScreen> stack_;
    std::string lastStatus_;
    bool pendingRebuildTop_ = false;
    bool pendingRebuildMain_ = false;
    bool skipNextAdjustSpeak_ = false;
    int capturingKeySlot_ = -1;
    std::string pendingSpeakPrefix_;
};

} // namespace fa
