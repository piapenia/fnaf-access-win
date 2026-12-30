#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace fa {

struct KeyBindings {
    uint32_t lookLeft = 0x25;       // VK_LEFT
    uint32_t lookRight = 0x27;      // VK_RIGHT
    uint32_t lookCenter = 0x26;     // VK_UP
    uint32_t toggleMonitor = 0x28;  // VK_DOWN
    uint32_t door = 0x20;           // VK_SPACE
    uint32_t light = 'F';
    uint32_t muteCall = 'M';
    uint32_t queryTime = 'H';
    uint32_t queryPower = 'B';
    uint32_t queryStatus = 'I';
    uint32_t describeScene = 'V';
    uint32_t callTranscript = 'T';
    uint32_t tacticalHint = 'G';
    uint32_t honkNose = 'N';
    uint32_t repeat = 'R';
    uint32_t help = 0x70;           // VK_F1
    uint32_t pause = 'P';

    void resetDefaults();
};

struct KeybindSpec {
    const char* iniKey;
    const char* labelKey;
    uint32_t KeyBindings::* field;
};

const std::vector<KeybindSpec>& keybindSpecs();
bool isReservedRebindVk(uint32_t vk);
std::string vkToDisplayName(uint32_t vk, const std::string& lang);

struct Prefs {
    bool readerEnabled = true;
    std::string lang = "en";  // Locale code from locales/*.json ("en" default)
    int detail = 2;           // 0 = minimal, 1 = normal, 2 = full
    bool narrCameras = true;
    bool narrDoors = true;
    bool narrPower = true;
    bool narrEvents = true;
    bool callSubtitles = true; // Subtitles for Night 1-5 phone calls
    int voiceBackend = 0;      // 0 = Auto (NVDA/Tolk), 1 = Windows SAPI 5
    float sapiRate = 1.4f;     // 0.5 .. 2.5 (SAPI 5 only; NVDA uses its own rate)
    float sapiVolume = 1.0f;   // 0.1 .. 1.0 (SAPI 5 only; NVDA uses its own volume)
    bool vibration = true;
    float cueVolume = 0.8f;   // 0.0 .. 1.0
    bool simulateUnlocks = false;
    std::string steamExePath;
    uint64_t installSeedMtime = 0;
    KeyBindings keys;

    void reset();
    bool load(const std::string& path);
    bool save(const std::string& path) const;
};

struct SaveProgress {
    bool exists = false;
    int level = 1;
    bool beatGame = false;  // unlocks Night 6
    bool beat6 = false;     // unlocks Custom Night
    bool beat7 = false;     // 4/20 star
};

SaveProgress readFnafSaveFile(const std::string& path = "");
std::string defaultFnafSavePath();
std::string defaultSteamExePath();

// UTF-8 <-> UTF-16 helpers and UTF-8-safe file / user-data directory utilities.
std::wstring utf8ToWidePath(const std::string& utf8);
std::string wideToUtf8Path(const std::wstring& wide);
std::wstring getExecutableDirWide();
std::string getExecutableDirUtf8();
bool readFileUtf8Path(const std::string& utf8Path, std::string& outBytes);
bool writeFileAtomicUtf8Path(const std::string& utf8Path, const std::string& bytes);
bool deleteFileUtf8Path(const std::string& utf8Path);
bool isDirectoryWritableUtf8(const std::string& utf8Dir);
std::string resolveUserDataDir(const std::string& exeDirUtf8, const std::string& overrideFallbackDirUtf8 = "");
bool loadPrefsWithInstallSeed(Prefs& prefs, const std::string& userPrefsPath, const std::string& installPrefsPath);
void initDebugLogUtf8(const std::string& utf8Path);
void appendDebugLogLineUtf8(const std::string& utf8Path, const std::string& msg, bool withTimestamp = true);

} // namespace fa
