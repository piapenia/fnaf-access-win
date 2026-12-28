#pragma once

#include "prefs.h"

#include <string>
#include <vector>

namespace fa {

// Localized help and documentation lists backed by locales/*.json.
struct I18nTexts {
    static std::vector<std::string> aboutGame(const std::string& lang);
    static std::vector<std::string> howToPlay(const std::string& lang);
    static std::vector<std::string> controls(const std::string& lang, const KeyBindings& keys = KeyBindings{});
    static std::vector<std::string> menusHelp(const std::string& lang);
    static std::vector<std::string> animatronicFreddy(const std::string& lang);
    static std::vector<std::string> animatronicBonnie(const std::string& lang);
    static std::vector<std::string> animatronicChica(const std::string& lang);
    static std::vector<std::string> animatronicFoxy(const std::string& lang);
    static std::vector<std::string> animatronicGolden(const std::string& lang);
    static std::vector<std::string> soundsAndAlerts(const std::string& lang);
    static std::vector<std::string> tips(const std::string& lang);
    static std::vector<std::string> thanks(const std::string& lang);
    static std::vector<std::string> vgStudio(const std::string& lang);
};

} // namespace fa
