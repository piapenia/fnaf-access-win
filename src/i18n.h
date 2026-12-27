#pragma once

#include "prefs.h"

#include <string>
#include <vector>

namespace fa {

// Bilingual ES/EN texts reusing VG Studio's FNAF Access content,
// with input instructions adapted to Windows keyboard, joystick, and NVDA.
struct I18nTexts {
    static const char* t(bool en, const char* es, const char* enText) {
        return en ? enText : es;
    }

    static std::vector<std::string> aboutGame(bool en);
    static std::vector<std::string> howToPlay(bool en);
    static std::vector<std::string> controls(bool en, const KeyBindings& keys = KeyBindings{});
    static std::vector<std::string> menusHelp(bool en);
    static std::vector<std::string> animatronicFreddy(bool en);
    static std::vector<std::string> animatronicBonnie(bool en);
    static std::vector<std::string> animatronicChica(bool en);
    static std::vector<std::string> animatronicFoxy(bool en);
    static std::vector<std::string> animatronicGolden(bool en);
    static std::vector<std::string> soundsAndAlerts(bool en);
    static std::vector<std::string> tips(bool en);
    static std::vector<std::string> thanks(bool en);
    static std::vector<std::string> vgStudio(bool en);
};

} // namespace fa
