#include "prefs.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <sstream>

namespace fa {

void KeyBindings::resetDefaults() {
    *this = KeyBindings{};
}

const std::vector<KeybindSpec>& keybindSpecs() {
    static const std::vector<KeybindSpec> kSpecs = {
        { "key_look_left",      "Mirar a la izquierda / cámara anterior", "Look left / previous camera", &KeyBindings::lookLeft },
        { "key_look_right",     "Mirar a la derecha / cámara siguiente",  "Look right / next camera",    &KeyBindings::lookRight },
        { "key_look_center",    "Mirar al centro / repetir cámara",       "Look center / repeat camera", &KeyBindings::lookCenter },
        { "key_toggle_monitor", "Abrir o cerrar el monitor de cámaras",   "Toggle camera monitor",       &KeyBindings::toggleMonitor },
        { "key_door",           "Abrir o cerrar la puerta actual",        "Toggle current door",         &KeyBindings::door },
        { "key_light",          "Encender la luz actual (mantener presionada)", "Turn on current light (hold)", &KeyBindings::light },
        { "key_mute_call",      "Mutear o colgar la llamada",             "Mute or hang up call",        &KeyBindings::muteCall },
        { "key_query_time",     "Consultar la hora",                      "Check time",                  &KeyBindings::queryTime },
        { "key_query_power",    "Consultar la batería y consumo",         "Check power and usage",       &KeyBindings::queryPower },
        { "key_query_status",   "Resumen de estado",                      "Status summary",              &KeyBindings::queryStatus },
        { "key_describe_scene", "Describir vista actual",                 "Describe current view",       &KeyBindings::describeScene },
        { "key_call_transcript","Leer llamada completa",                  "Read full call",              &KeyBindings::callTranscript },
        { "key_tactical_hint",  "Consejo táctico",                        "Tactical hint",               &KeyBindings::tacticalHint },
        { "key_honk_nose",      "Tocar la nariz de Freddy",               "Honk Freddy's nose",          &KeyBindings::honkNose },
        { "key_repeat",         "Repetir último aviso",                   "Repeat last announcement",    &KeyBindings::repeat },
        { "key_help",           "Ayuda rápida de controles",              "Quick controls help",         &KeyBindings::help },
        { "key_pause",          "Pausa",                                  "Pause",                       &KeyBindings::pause },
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

std::string vkToDisplayName(uint32_t vk, bool english) {
    switch (vk) {
    case VK_LEFT:   return english ? "Left Arrow" : "Flecha Izquierda";
    case VK_RIGHT:  return english ? "Right Arrow" : "Flecha Derecha";
    case VK_UP:     return english ? "Up Arrow" : "Flecha Arriba";
    case VK_DOWN:   return english ? "Down Arrow" : "Flecha Abajo";
    case VK_SPACE:  return english ? "Space" : "Espacio";
    case VK_RETURN: return "Enter";
    case VK_TAB:    return "Tab";
    case VK_ESCAPE: return "Escape";
    case VK_BACK:   return english ? "Backspace" : "Retroceso";
    case VK_DELETE: return english ? "Delete" : "Suprimir";
    case VK_HOME:   return english ? "Home" : "Inicio";
    case VK_END:    return english ? "End" : "Fin";
    case VK_PRIOR:  return english ? "Page Up" : "Re Pág";
    case VK_NEXT:   return english ? "Page Down" : "Av Pág";
    case VK_OEM_MINUS: return english ? "Minus" : "Guion";
    case VK_OEM_PLUS:  return english ? "Plus" : "Más";
    case VK_OEM_COMMA: return english ? "Comma" : "Coma";
    case VK_OEM_PERIOD:return english ? "Period" : "Punto";
    case VK_OEM_4:     return english ? "Open Bracket" : "Llave/Comilla";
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
        return (english ? "Numpad " : "Teclado numérico ") + std::to_string(vk - VK_NUMPAD0);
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
    return (english ? "Key " : "Tecla ") + std::to_string(vk);
}

void Prefs::reset() {
    std::string keepPath = steamExePath;
    *this = Prefs{};
    steamExePath = keepPath;
    keys.resetDefaults();
}

static std::wstring utf8ToWideLocal(const std::string& s) {
    if (s.empty()) return {};
    int needed = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    if (needed <= 0) return {};
    std::wstring out(static_cast<size_t>(needed), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), out.data(), needed);
    return out;
}

static bool fileExistsUtf8(const std::string& path) {
    if (path.empty()) return false;
    std::wstring w = utf8ToWideLocal(path);
    if (w.empty()) return false;
    DWORD attrs = GetFileAttributesW(w.c_str());
    return attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

static std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return {};
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

bool Prefs::load(const std::string& path) {
    std::ifstream in(path);
    if (!in.is_open()) return false;
    std::string line;
    while (std::getline(in, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#' || line[0] == ';' || line[0] == '[') continue;
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string k = trim(line.substr(0, eq));
        std::string v = trim(line.substr(eq + 1));
        if (k == "reader_enabled") readerEnabled = (v != "0");
        else if (k == "lang") english = (v == "en" || v == "1");
        else if (k == "detail") detail = std::clamp(std::atoi(v.c_str()), 0, 2);
        else if (k == "narr_cameras") narrCameras = (v != "0");
        else if (k == "narr_doors") narrDoors = (v != "0");
        else if (k == "narr_power") narrPower = (v != "0");
        else if (k == "narr_events") narrEvents = (v != "0");
        else if (k == "call_subtitles") callSubtitles = (v != "0");
        else if (k == "voice_backend") voiceBackend = std::clamp(std::atoi(v.c_str()), 0, 1);
        else if (k == "sapi_rate") sapiRate = std::clamp(static_cast<float>(std::atof(v.c_str())), 0.5f, 2.5f);
        else if (k == "sapi_volume") sapiVolume = std::clamp(static_cast<float>(std::atof(v.c_str())), 0.1f, 1.0f);
        else if (k == "vibration") vibration = (v != "0");
        else if (k == "cue_volume") cueVolume = std::clamp(static_cast<float>(std::atof(v.c_str())), 0.0f, 1.0f);
        else if (k == "simulate_unlocks") simulateUnlocks = (v != "0");
        else if (k == "steam_exe_path") steamExePath = v;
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
    std::ofstream out(path, std::ios::trunc);
    if (!out.is_open()) return false;
    out << "[fnaf_access_win]\n";
    out << "reader_enabled=" << (readerEnabled ? 1 : 0) << "\n";
    out << "lang=" << (english ? "en" : "es") << "\n";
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
    for (const auto& spec : keybindSpecs()) {
        out << spec.iniKey << "=" << (keys.*(spec.field)) << "\n";
    }
    return true;
}

std::string defaultFnafSavePath() {
    char buf[MAX_PATH] = {};
    DWORD n = GetEnvironmentVariableA("APPDATA", buf, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) return {};
    return std::string(buf) + "\\MMFApplications\\freddy";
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

    // 1. Query Steam install path from registry and parse libraryfolders.vdf (multi-drive Steam support).
    HKEY hKey = nullptr;
    if (RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\Valve\\Steam", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        char regPath[MAX_PATH] = {};
        DWORD regSize = sizeof(regPath);
        DWORD regType = 0;
        if (RegQueryValueExA(hKey, "SteamPath", nullptr, &regType,
                             reinterpret_cast<LPBYTE>(regPath), &regSize) == ERROR_SUCCESS &&
            (regType == REG_SZ || regType == REG_EXPAND_SZ) && regPath[0] != '\0') {
            std::string steamRoot(regPath);
            std::string direct = checkLib(steamRoot);
            if (!direct.empty()) {
                RegCloseKey(hKey);
                return direct;
            }
            for (char& c : steamRoot) {
                if (c == '/') c = '\\';
            }
            while (!steamRoot.empty() && steamRoot.back() == '\\') steamRoot.pop_back();
            std::ifstream vdf(steamRoot + "\\steamapps\\libraryfolders.vdf");
            if (vdf.is_open()) {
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
    std::ifstream in(p);
    if (!in.is_open()) return sp;
    sp.exists = true;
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
