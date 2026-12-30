#include "prefs.h"
#include "locale.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <algorithm>
#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <sstream>
#include <vector>

namespace fa {

void KeyBindings::resetDefaults() {
    *this = KeyBindings{};
}

const std::vector<KeybindSpec>& keybindSpecs() {
    static const std::vector<KeybindSpec> kSpecs = {
        { "key_look_left",       "keybind.look_left",       &KeyBindings::lookLeft },
        { "key_look_right",      "keybind.look_right",      &KeyBindings::lookRight },
        { "key_look_center",     "keybind.look_center",     &KeyBindings::lookCenter },
        { "key_toggle_monitor",  "keybind.toggle_monitor",  &KeyBindings::toggleMonitor },
        { "key_door",            "keybind.door",            &KeyBindings::door },
        { "key_light",           "keybind.light",           &KeyBindings::light },
        { "key_mute_call",       "keybind.mute_call",       &KeyBindings::muteCall },
        { "key_query_time",      "keybind.query_time",      &KeyBindings::queryTime },
        { "key_query_power",     "keybind.query_power",     &KeyBindings::queryPower },
        { "key_query_status",    "keybind.query_status",    &KeyBindings::queryStatus },
        { "key_describe_scene",  "keybind.describe_scene",  &KeyBindings::describeScene },
        { "key_call_transcript", "keybind.call_transcript", &KeyBindings::callTranscript },
        { "key_tactical_hint",   "keybind.tactical_hint",   &KeyBindings::tacticalHint },
        { "key_honk_nose",       "keybind.honk_nose",       &KeyBindings::honkNose },
        { "key_repeat",          "keybind.repeat",          &KeyBindings::repeat },
        { "key_help",            "keybind.help",            &KeyBindings::help },
        { "key_pause",           "keybind.pause",           &KeyBindings::pause },
    };
    return kSpecs;
}

bool isReservedRebindVk(uint32_t vk) {
    if (vk == 0 || vk >= 256) return true;
    switch (vk) {
    case VK_INSERT:
    case VK_CAPITAL:
    case VK_SHIFT:
    case VK_LSHIFT:
    case VK_RSHIFT:
    case VK_CONTROL:
    case VK_LCONTROL:
    case VK_RCONTROL:
    case VK_MENU:
    case VK_LMENU:
    case VK_RMENU:
    case VK_LWIN:
    case VK_RWIN:
    case VK_NUMLOCK:
    case VK_SCROLL:
        return true;
    default:
        return false;
    }
}

std::string vkToDisplayName(uint32_t vk, const std::string& lang) {
    switch (vk) {
    case VK_LEFT:       return tr(lang, "key.left_arrow", "Left Arrow");
    case VK_RIGHT:      return tr(lang, "key.right_arrow", "Right Arrow");
    case VK_UP:         return tr(lang, "key.up_arrow", "Up Arrow");
    case VK_DOWN:       return tr(lang, "key.down_arrow", "Down Arrow");
    case VK_SPACE:      return tr(lang, "key.space", "Space");
    case VK_RETURN:     return "Enter";
    case VK_TAB:        return "Tab";
    case VK_ESCAPE:     return "Escape";
    case VK_BACK:       return tr(lang, "key.backspace", "Backspace");
    case VK_DELETE:     return tr(lang, "key.delete", "Delete");
    case VK_HOME:       return tr(lang, "key.home", "Home");
    case VK_END:        return tr(lang, "key.end", "End");
    case VK_PRIOR:      return tr(lang, "key.page_up", "Page Up");
    case VK_NEXT:       return tr(lang, "key.page_down", "Page Down");
    case VK_OEM_MINUS:  return tr(lang, "key.minus", "Minus");
    case VK_OEM_PLUS:   return tr(lang, "key.plus", "Plus");
    case VK_OEM_COMMA:  return tr(lang, "key.comma", "Comma");
    case VK_OEM_PERIOD: return tr(lang, "key.period", "Period");
    case VK_OEM_4:      return tr(lang, "key.open_bracket", "Open Bracket");
    default:
        break;
    }
    if (vk >= VK_F1 && vk <= VK_F12) {
        return "F" + std::to_string(vk - VK_F1 + 1);
    }
    if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9')) {
        return std::string(1, static_cast<char>(vk));
    }
    if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) {
        return trf(lang, "key.numpad", {{"n", std::to_string(vk - VK_NUMPAD0)}}, "Numpad {n}");
    }
    UINT scan = MapVirtualKeyW(vk, MAPVK_VK_TO_VSC);
    if (scan != 0) {
        LONG lParam = static_cast<LONG>(scan << 16);
        wchar_t nameBuf[64] = {};
        if (GetKeyNameTextW(lParam, nameBuf, 64) > 0) {
            int needed = WideCharToMultiByte(CP_UTF8, 0, nameBuf, -1, nullptr, 0, nullptr, nullptr);
            if (needed > 1) {
                std::string out(static_cast<size_t>(needed - 1), '\0');
                WideCharToMultiByte(CP_UTF8, 0, nameBuf, -1, out.data(), needed, nullptr, nullptr);
                return out;
            }
        }
    }
    return trf(lang, "key.generic", {{"n", std::to_string(vk)}}, "Key {n}");
}

void Prefs::reset() {
    std::string keepPath = steamExePath;
    uint64_t keepSeedMtime = installSeedMtime;
    *this = Prefs{};
    steamExePath = keepPath;
    installSeedMtime = keepSeedMtime;
    keys.resetDefaults();
}

std::wstring utf8ToWidePath(const std::string& s) {
    if (s.empty()) return {};
    int needed = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    if (needed <= 0) return {};
    std::wstring out(static_cast<size_t>(needed), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), out.data(), needed);
    return out;
}

std::string wideToUtf8Path(const std::wstring& ws) {
    if (ws.empty()) return {};
    int needed = WideCharToMultiByte(CP_UTF8, 0, ws.data(), static_cast<int>(ws.size()), nullptr, 0, nullptr, nullptr);
    if (needed <= 0) return {};
    std::string out(static_cast<size_t>(needed), '\0');
    WideCharToMultiByte(CP_UTF8, 0, ws.data(), static_cast<int>(ws.size()), out.data(), needed, nullptr, nullptr);
    return out;
}

std::wstring getExecutableDirWide() {
    std::vector<wchar_t> buf(1024, L'\0');
    DWORD len = 0;
    for (;;) {
        len = GetModuleFileNameW(nullptr, buf.data(), static_cast<DWORD>(buf.size()));
        if (len == 0) return L".";
        if (len < buf.size() - 1) break;
        if (buf.size() >= 32768) return L".";
        buf.resize(buf.size() * 2, L'\0');
    }
    std::wstring full(buf.data(), len);
    size_t pos = full.find_last_of(L"\\/");
    return (pos != std::wstring::npos) ? full.substr(0, pos) : L".";
}

std::string getExecutableDirUtf8() {
    return wideToUtf8Path(getExecutableDirWide());
}

static bool fileExistsUtf8(const std::string& path) {
    if (path.empty()) return false;
    std::wstring w = utf8ToWidePath(path);
    if (w.empty()) return false;
    DWORD attrs = GetFileAttributesW(w.c_str());
    return attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

bool readFileUtf8Path(const std::string& utf8Path, std::string& outBytes) {
    outBytes.clear();
    std::wstring w = utf8ToWidePath(utf8Path);
    if (w.empty()) return false;
    HANDLE hf = CreateFileW(w.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                            nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hf == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER sz{};
    if (!GetFileSizeEx(hf, &sz) || sz.QuadPart < 0 || sz.QuadPart > 16LL * 1024LL * 1024LL) {
        CloseHandle(hf);
        return false;
    }
    size_t total = static_cast<size_t>(sz.QuadPart);
    outBytes.resize(total);
    size_t offset = 0;
    while (offset < total) {
        DWORD chunk = static_cast<DWORD>(std::min<size_t>(total - offset, 1u << 20));
        DWORD got = 0;
        if (!ReadFile(hf, outBytes.data() + offset, chunk, &got, nullptr) || got == 0) {
            CloseHandle(hf);
            outBytes.clear();
            return false;
        }
        offset += got;
    }
    CloseHandle(hf);
    return true;
}

static bool writeRawHandleW(const std::wstring& wpath, const std::string& bytes) {
    HANDLE hf = CreateFileW(wpath.c_str(), GENERIC_WRITE, 0, nullptr,
                            CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hf == INVALID_HANDLE_VALUE) return false;
    size_t total = bytes.size();
    size_t offset = 0;
    while (offset < total) {
        DWORD chunk = static_cast<DWORD>(std::min<size_t>(total - offset, 1u << 20));
        DWORD put = 0;
        if (!WriteFile(hf, bytes.data() + offset, chunk, &put, nullptr) || put != chunk) {
            CloseHandle(hf);
            return false;
        }
        offset += put;
    }
    FlushFileBuffers(hf);
    CloseHandle(hf);
    return true;
}

bool writeFileAtomicUtf8Path(const std::string& utf8Path, const std::string& bytes) {
    std::wstring w = utf8ToWidePath(utf8Path);
    if (w.empty()) return false;
    std::wstring tmpW = w + L".tmp." + std::to_wstring(GetCurrentProcessId());
    if (writeRawHandleW(tmpW, bytes)) {
        if (MoveFileExW(tmpW.c_str(), w.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
            return true;
        }
        DeleteFileW(tmpW.c_str());
    }
    return writeRawHandleW(w, bytes);
}

bool deleteFileUtf8Path(const std::string& utf8Path) {
    std::wstring w = utf8ToWidePath(utf8Path);
    if (w.empty()) return false;
    if (DeleteFileW(w.c_str())) return true;
    return GetLastError() == ERROR_FILE_NOT_FOUND;
}

static std::wstring getEnvWide(const wchar_t* name) {
    DWORD needed = GetEnvironmentVariableW(name, nullptr, 0);
    if (needed <= 1) return {};
    std::wstring val(static_cast<size_t>(needed), L'\0');
    DWORD got = GetEnvironmentVariableW(name, val.data(), needed);
    if (got == 0 || got >= needed) return {};
    val.resize(static_cast<size_t>(got));
    return val;
}

bool isDirectoryWritableUtf8(const std::string& utf8Dir) {
    if (utf8Dir.empty()) return false;
    std::wstring wDir = utf8ToWidePath(utf8Dir);
    if (wDir.empty()) return false;
    while (!wDir.empty() && (wDir.back() == L'\\' || wDir.back() == L'/')) {
        wDir.pop_back();
    }
    DWORD attrs = GetFileAttributesW(wDir.c_str());
    if (attrs == INVALID_FILE_ATTRIBUTES || (attrs & FILE_ATTRIBUTE_DIRECTORY) == 0) {
        return false;
    }
    std::wstring probe = wDir + L"\\.~fa_write_probe_" + std::to_wstring(GetCurrentProcessId())
                       + L"_" + std::to_wstring(GetTickCount64());
    HANDLE hf = CreateFileW(probe.c_str(), GENERIC_WRITE, 0, nullptr,
                            CREATE_NEW, FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
    if (hf == INVALID_HANDLE_VALUE) return false;
    CloseHandle(hf);
    return true;
}

static bool ensureDirChainW(const std::wstring& dir) {
    if (dir.empty()) return false;
    DWORD attrs = GetFileAttributesW(dir.c_str());
    if (attrs != INVALID_FILE_ATTRIBUTES) {
        return (attrs & FILE_ATTRIBUTE_DIRECTORY) != 0;
    }
    size_t pos = dir.find_last_of(L"\\/");
    if (pos != std::wstring::npos && pos > 2) {
        ensureDirChainW(dir.substr(0, pos));
    }
    if (CreateDirectoryW(dir.c_str(), nullptr)) return true;
    return GetLastError() == ERROR_ALREADY_EXISTS;
}

std::string resolveUserDataDir(const std::string& exeDirUtf8, const std::string& overrideFallbackDirUtf8) {
    if (isDirectoryWritableUtf8(exeDirUtf8)) {
        return exeDirUtf8;
    }
    std::wstring wFallback;
    if (!overrideFallbackDirUtf8.empty()) {
        wFallback = utf8ToWidePath(overrideFallbackDirUtf8);
    } else {
        std::wstring base = getEnvWide(L"LOCALAPPDATA");
        if (base.empty()) base = getEnvWide(L"APPDATA");
        if (!base.empty()) {
            while (!base.empty() && (base.back() == L'\\' || base.back() == L'/')) base.pop_back();
            wFallback = base + L"\\FNAF_Access_Windows";
        }
    }
    if (!wFallback.empty() && ensureDirChainW(wFallback)) {
        std::string fbUtf8 = wideToUtf8Path(wFallback);
        if (isDirectoryWritableUtf8(fbUtf8)) {
            return fbUtf8;
        }
    }
    return exeDirUtf8;
}

static std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return {};
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

static bool getFileWriteTicksUtf8(const std::string& path, uint64_t& outTicks) {
    outTicks = 0;
    std::wstring w = utf8ToWidePath(path);
    if (w.empty()) return false;
    WIN32_FILE_ATTRIBUTE_DATA fad{};
    if (!GetFileAttributesExW(w.c_str(), GetFileExInfoStandard, &fad)) return false;
    ULARGE_INTEGER uli{};
    uli.LowPart = fad.ftLastWriteTime.dwLowDateTime;
    uli.HighPart = fad.ftLastWriteTime.dwHighDateTime;
    outTicks = uli.QuadPart;
    return true;
}

static void bumpFileWriteTicksAtLeastUtf8(const std::string& path, uint64_t minTicks) {
    uint64_t cur = 0;
    if (getFileWriteTicksUtf8(path, cur) && cur >= minTicks) return;
    std::wstring w = utf8ToWidePath(path);
    if (w.empty()) return;
    HANDLE hf = CreateFileW(w.c_str(), FILE_WRITE_ATTRIBUTES,
                            FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                            OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hf == INVALID_HANDLE_VALUE) return;
    ULARGE_INTEGER uli{};
    uli.QuadPart = minTicks;
    FILETIME ft{};
    ft.dwLowDateTime = uli.LowPart;
    ft.dwHighDateTime = uli.HighPart;
    SetFileTime(hf, nullptr, nullptr, &ft);
    CloseHandle(hf);
}

static void extractInstallSeedOverrides(const std::string& installPrefsPath,
                                        bool& outHasLang, std::string& outLang,
                                        bool& outHasExe, std::string& outExe) {
    outHasLang = false;
    outHasExe = false;
    outLang.clear();
    outExe.clear();
    std::string content;
    if (!readFileUtf8Path(installPrefsPath, content)) return;
    if (content.size() >= 3 &&
        static_cast<unsigned char>(content[0]) == 0xEF &&
        static_cast<unsigned char>(content[1]) == 0xBB &&
        static_cast<unsigned char>(content[2]) == 0xBF) {
        content.erase(0, 3);
    }
    std::istringstream in(content);
    std::string line;
    while (std::getline(in, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#' || line[0] == ';' || line[0] == '[') continue;
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string k = trim(line.substr(0, eq));
        std::string v = trim(line.substr(eq + 1));
        if (k == "lang" && !v.empty()) {
            outHasLang = true;
            if (v == "1") outLang = "en";
            else if (v == "0") outLang = "es";
            else outLang = v;
        } else if (k == "steam_exe_path" && !v.empty()) {
            outHasExe = true;
            outExe = v;
        }
    }
}

bool loadPrefsWithInstallSeed(Prefs& prefs, const std::string& userPrefsPath, const std::string& installPrefsPath) {
    if (fileExistsUtf8(userPrefsPath)) {
        if (!prefs.load(userPrefsPath)) return false;
        if (!installPrefsPath.empty() && installPrefsPath != userPrefsPath && fileExistsUtf8(installPrefsPath)) {
            uint64_t userTicks = 0;
            uint64_t installTicks = 0;
            if (getFileWriteTicksUtf8(installPrefsPath, installTicks) && installTicks > 0) {
                bool installChanged = (prefs.installSeedMtime > 0)
                    ? (installTicks > prefs.installSeedMtime)
                    : (getFileWriteTicksUtf8(userPrefsPath, userTicks) && installTicks > userTicks);
                if (installChanged) {
                    bool hasLang = false;
                    bool hasExe = false;
                    std::string seedLang;
                    std::string seedExe;
                    extractInstallSeedOverrides(installPrefsPath, hasLang, seedLang, hasExe, seedExe);
                    if (hasLang && !seedLang.empty()) prefs.lang = seedLang;
                    if (hasExe && !seedExe.empty()) prefs.steamExePath = seedExe;
                    prefs.installSeedMtime = installTicks;
                    if (prefs.save(userPrefsPath)) {
                        bumpFileWriteTicksAtLeastUtf8(userPrefsPath, installTicks + 10000ULL);
                    }
                } else if (prefs.installSeedMtime == 0) {
                    prefs.installSeedMtime = installTicks;
                    prefs.save(userPrefsPath);
                }
            }
        }
        return true;
    }
    if (!installPrefsPath.empty() && installPrefsPath != userPrefsPath && fileExistsUtf8(installPrefsPath)) {
        uint64_t installTicks = 0;
        getFileWriteTicksUtf8(installPrefsPath, installTicks);
        if (prefs.load(installPrefsPath)) {
            prefs.installSeedMtime = installTicks;
            if (prefs.save(userPrefsPath) && installTicks > 0) {
                bumpFileWriteTicksAtLeastUtf8(userPrefsPath, installTicks + 10000ULL);
            }
            return true;
        }
    }
    return false;
}

static std::mutex& debugLogMutex() {
    static std::mutex m;
    return m;
}

void initDebugLogUtf8(const std::string& utf8Path) {
    if (utf8Path.empty()) return;
    std::wstring wpath = utf8ToWidePath(utf8Path);
    if (wpath.empty()) return;
    std::lock_guard<std::mutex> lk(debugLogMutex());
    writeRawHandleW(wpath, "=== FNAF Access Debug Log ===\n");
}

void appendDebugLogLineUtf8(const std::string& utf8Path, const std::string& msg, bool withTimestamp) {
    if (utf8Path.empty()) return;
    std::wstring wpath = utf8ToWidePath(utf8Path);
    if (wpath.empty()) return;

    std::string line;
    if (withTimestamp) {
        SYSTEMTIME st{};
        GetLocalTime(&st);
        char prefix[32];
        std::snprintf(prefix, sizeof(prefix), "[%02u:%02u:%02u.%03u] ",
                      st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);
        line = prefix;
    }
    line += msg;
    if (line.empty() || line.back() != '\n') line.push_back('\n');

    std::lock_guard<std::mutex> lk(debugLogMutex());
    HANDLE hf = CreateFileW(wpath.c_str(), FILE_APPEND_DATA,
                            FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                            OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hf == INVALID_HANDLE_VALUE) return;
    DWORD put = 0;
    WriteFile(hf, line.data(), static_cast<DWORD>(line.size()), &put, nullptr);
    CloseHandle(hf);
}

static float parseFloatInvariant(const std::string& s, float fallback) {
    float val = fallback;
    auto res = std::from_chars(s.data(), s.data() + s.size(), val);
    if (res.ec == std::errc{}) {
        return val;
    }
    return fallback;
}

bool Prefs::load(const std::string& path) {
    std::string content;
    if (!readFileUtf8Path(path, content)) return false;
    if (content.size() >= 3 &&
        static_cast<unsigned char>(content[0]) == 0xEF &&
        static_cast<unsigned char>(content[1]) == 0xBB &&
        static_cast<unsigned char>(content[2]) == 0xBF) {
        content.erase(0, 3);
    }
    std::istringstream in(content);
    std::string line;
    while (std::getline(in, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#' || line[0] == ';' || line[0] == '[') continue;
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string k = trim(line.substr(0, eq));
        std::string v = trim(line.substr(eq + 1));
        if (k == "reader_enabled") readerEnabled = (v != "0");
        else if (k == "lang") {
            if (v == "1") lang = "en";
            else if (v == "0") lang = "es";
            else if (!v.empty()) lang = v;
        }
        else if (k == "detail") detail = std::clamp(std::atoi(v.c_str()), 0, 2);
        else if (k == "narr_cameras") narrCameras = (v != "0");
        else if (k == "narr_doors") narrDoors = (v != "0");
        else if (k == "narr_power") narrPower = (v != "0");
        else if (k == "narr_events") narrEvents = (v != "0");
        else if (k == "call_subtitles") callSubtitles = (v != "0");
        else if (k == "voice_backend") voiceBackend = std::clamp(std::atoi(v.c_str()), 0, 1);
        else if (k == "sapi_rate") sapiRate = std::clamp(parseFloatInvariant(v, sapiRate), 0.5f, 2.5f);
        else if (k == "sapi_volume") sapiVolume = std::clamp(parseFloatInvariant(v, sapiVolume), 0.1f, 1.0f);
        else if (k == "vibration") vibration = (v != "0");
        else if (k == "cue_volume") cueVolume = std::clamp(parseFloatInvariant(v, cueVolume), 0.0f, 1.0f);
        else if (k == "simulate_unlocks") simulateUnlocks = (v != "0");
        else if (k == "steam_exe_path") steamExePath = v;
        else if (k == "install_seed_mtime") installSeedMtime = std::strtoull(v.c_str(), nullptr, 10);
        else {
            for (const auto& spec : keybindSpecs()) {
                if (k == spec.iniKey) {
                    long parsed = std::strtol(v.c_str(), nullptr, 0);
                    if (parsed > 0 && parsed < 256 && !isReservedRebindVk(static_cast<uint32_t>(parsed))) {
                        keys.*(spec.field) = static_cast<uint32_t>(parsed);
                    }
                    break;
                }
            }
        }
    }
    return true;
}

bool Prefs::save(const std::string& path) const {
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << "[fnaf_access_win]\n";
    out << "reader_enabled=" << (readerEnabled ? 1 : 0) << "\n";
    out << "lang=" << lang << "\n";
    out << "detail=" << detail << "\n";
    out << "narr_cameras=" << (narrCameras ? 1 : 0) << "\n";
    out << "narr_doors=" << (narrDoors ? 1 : 0) << "\n";
    out << "narr_power=" << (narrPower ? 1 : 0) << "\n";
    out << "narr_events=" << (narrEvents ? 1 : 0) << "\n";
    out << "call_subtitles=" << (callSubtitles ? 1 : 0) << "\n";
    out << "voice_backend=" << voiceBackend << "\n";
    out << "sapi_rate=" << sapiRate << "\n";
    out << "sapi_volume=" << sapiVolume << "\n";
    out << "vibration=" << (vibration ? 1 : 0) << "\n";
    out << "cue_volume=" << cueVolume << "\n";
    out << "simulate_unlocks=" << (simulateUnlocks ? 1 : 0) << "\n";
    out << "steam_exe_path=" << steamExePath << "\n";
    if (installSeedMtime > 0) {
        out << "install_seed_mtime=" << installSeedMtime << "\n";
    }
    for (const auto& spec : keybindSpecs()) {
        out << spec.iniKey << "=" << (keys.*(spec.field)) << "\n";
    }
    return writeFileAtomicUtf8Path(path, out.str());
}

std::string defaultFnafSavePath() {
    std::wstring appData = getEnvWide(L"APPDATA");
    if (appData.empty()) return {};
    while (!appData.empty() && (appData.back() == L'\\' || appData.back() == L'/')) {
        appData.pop_back();
    }
    return wideToUtf8Path(appData) + "\\MMFApplications\\freddy";
}

std::string defaultSteamExePath() {
    auto checkLib = [](const std::string& libRoot) -> std::string {
        if (libRoot.empty()) return {};
        std::string root = libRoot;
        for (char& c : root) {
            if (c == '/') c = '\\';
        }
        while (!root.empty() && root.back() == '\\') root.pop_back();
        std::string candidate = root + "\\steamapps\\common\\Five Nights at Freddy's\\FiveNightsatFreddys.exe";
        if (fileExistsUtf8(candidate)) {
            return candidate;
        }
        return {};
    };

    // 1. Query Steam install path from registry using wide APIs and parse libraryfolders.vdf.
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        DWORD regType = 0;
        DWORD regBytes = 0;
        if (RegQueryValueExW(hKey, L"SteamPath", nullptr, &regType, nullptr, &regBytes) == ERROR_SUCCESS &&
            (regType == REG_SZ || regType == REG_EXPAND_SZ) && regBytes >= sizeof(wchar_t)) {
            std::wstring wRegPath(regBytes / sizeof(wchar_t) + 1, L'\0');
            if (RegQueryValueExW(hKey, L"SteamPath", nullptr, &regType,
                                 reinterpret_cast<LPBYTE>(wRegPath.data()), &regBytes) == ERROR_SUCCESS) {
                wRegPath.resize(std::wcslen(wRegPath.c_str()));
                if (!wRegPath.empty()) {
                    std::string steamRoot = wideToUtf8Path(wRegPath);
                    std::string direct = checkLib(steamRoot);
                    if (!direct.empty()) {
                        RegCloseKey(hKey);
                        return direct;
                    }
                    for (char& c : steamRoot) {
                        if (c == '/') c = '\\';
                    }
                    while (!steamRoot.empty() && steamRoot.back() == '\\') steamRoot.pop_back();
                    std::string vdfBytes;
                    if (readFileUtf8Path(steamRoot + "\\steamapps\\libraryfolders.vdf", vdfBytes)) {
                        std::istringstream vdf(vdfBytes);
                        std::string line;
                        while (std::getline(vdf, line)) {
                            size_t keyPos = line.find("\"path\"");
                            if (keyPos == std::string::npos) continue;
                            size_t q1 = line.find('"', keyPos + 6);
                            if (q1 == std::string::npos) continue;
                            size_t q2 = line.find('"', q1 + 1);
                            if (q2 == std::string::npos) continue;
                            std::string raw = line.substr(q1 + 1, q2 - q1 - 1);
                            std::string unescaped;
                            unescaped.reserve(raw.size());
                            for (size_t i = 0; i < raw.size(); ++i) {
                                if (raw[i] == '\\' && i + 1 < raw.size() && raw[i + 1] == '\\') {
                                    unescaped.push_back('\\');
                                    ++i;
                                } else {
                                    unescaped.push_back(raw[i]);
                                }
                            }
                            std::string found = checkLib(unescaped);
                            if (!found.empty()) {
                                RegCloseKey(hKey);
                                return found;
                            }
                        }
                    }
                }
            }
        }
        RegCloseKey(hKey);
    }

    // 2. Fallback to standard C: locations.
    const char* candidates[] = {
        "C:\\Program Files (x86)\\Steam\\steamapps\\common\\Five Nights at Freddy's\\FiveNightsatFreddys.exe",
        "C:\\Program Files\\Steam\\steamapps\\common\\Five Nights at Freddy's\\FiveNightsatFreddys.exe",
    };
    for (const char* p : candidates) {
        if (fileExistsUtf8(p)) {
            return p;
        }
    }
    return {};
}

SaveProgress readFnafSaveFile(const std::string& path) {
    SaveProgress sp;
    std::string p = path.empty() ? defaultFnafSavePath() : path;
    if (p.empty()) return sp;
    std::string content;
    if (!readFileUtf8Path(p, content)) return sp;
    sp.exists = true;
    std::istringstream in(content);
    std::string line;
    while (std::getline(in, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '[' || line[0] == ';') continue;
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string k = trim(line.substr(0, eq));
        int v = std::atoi(trim(line.substr(eq + 1)).c_str());
        if (k == "level") sp.level = std::clamp(v, 1, 7);
        else if (k == "beatgame") sp.beatGame = (v != 0);
        else if (k == "beat6") sp.beat6 = (v != 0);
        else if (k == "beat7") sp.beat7 = (v != 0);
    }
    return sp;
}

} // namespace fa
