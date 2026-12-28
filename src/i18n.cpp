#include "i18n.h"
#include "locale.h"

namespace fa {

std::vector<std::string> I18nTexts::aboutGame(const std::string& lang) {
    return trList(lang, "help.about");
}

std::vector<std::string> I18nTexts::howToPlay(const std::string& lang) {
    return trList(lang, "help.how_to_play");
}

std::vector<std::string> I18nTexts::controls(const std::string& lang, const KeyBindings& keys) {
    std::vector<std::pair<std::string, std::string>> args = {
        { "left",       vkToDisplayName(keys.lookLeft, lang) },
        { "right",      vkToDisplayName(keys.lookRight, lang) },
        { "center",     vkToDisplayName(keys.lookCenter, lang) },
        { "monitor",    vkToDisplayName(keys.toggleMonitor, lang) },
        { "door",       vkToDisplayName(keys.door, lang) },
        { "light",      vkToDisplayName(keys.light, lang) },
        { "mute",       vkToDisplayName(keys.muteCall, lang) },
        { "time",       vkToDisplayName(keys.queryTime, lang) },
        { "power",      vkToDisplayName(keys.queryPower, lang) },
        { "status",     vkToDisplayName(keys.queryStatus, lang) },
        { "describe",   vkToDisplayName(keys.describeScene, lang) },
        { "transcript", vkToDisplayName(keys.callTranscript, lang) },
        { "hint",       vkToDisplayName(keys.tacticalHint, lang) },
        { "nose",       vkToDisplayName(keys.honkNose, lang) },
        { "repeat",     vkToDisplayName(keys.repeat, lang) },
        { "help",       vkToDisplayName(keys.help, lang) },
        { "pause",      vkToDisplayName(keys.pause, lang) },
    };
    auto lines = trList(lang, "help.controls");
    for (auto& line : lines) {
        line = LocaleManager::formatArgs(line, args);
    }
    return lines;
}

std::vector<std::string> I18nTexts::menusHelp(const std::string& lang) {
    return trList(lang, "help.menus");
}

std::vector<std::string> I18nTexts::animatronicFreddy(const std::string& lang) {
    return trList(lang, "help.anim.freddy");
}

std::vector<std::string> I18nTexts::animatronicBonnie(const std::string& lang) {
    return trList(lang, "help.anim.bonnie");
}

std::vector<std::string> I18nTexts::animatronicChica(const std::string& lang) {
    return trList(lang, "help.anim.chica");
}

std::vector<std::string> I18nTexts::animatronicFoxy(const std::string& lang) {
    return trList(lang, "help.anim.foxy");
}

std::vector<std::string> I18nTexts::animatronicGolden(const std::string& lang) {
    return trList(lang, "help.anim.golden");
}

std::vector<std::string> I18nTexts::soundsAndAlerts(const std::string& lang) {
    return trList(lang, "help.sounds");
}

std::vector<std::string> I18nTexts::tips(const std::string& lang) {
    return trList(lang, "help.tips");
}

std::vector<std::string> I18nTexts::thanks(const std::string& lang) {
    return trList(lang, "help.thanks");
}

std::vector<std::string> I18nTexts::vgStudio(const std::string& lang) {
    return trList(lang, "help.vg_studio");
}

} // namespace fa
