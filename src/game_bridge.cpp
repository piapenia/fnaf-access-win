#include "game_bridge.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <tlhelp32.h>

#include <cstring>

namespace fa {

static uint32_t findProcessByExeName(const wchar_t* targetName) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    uint32_t pid = 0;
    if (Process32FirstW(snap, &pe)) {
        do {
            if (_wcsicmp(pe.szExeFile, targetName) == 0) {
                pid = static_cast<uint32_t>(pe.th32ProcessID);
                break;
            }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return pid;
}

static std::wstring utf8ToWideLocal(const std::string& s) {
    if (s.empty()) return {};
    int needed = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    if (needed <= 0) return {};
    std::wstring out(static_cast<size_t>(needed), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), out.data(), needed);
    return out;
}

static std::string wideToUtf8Local(const std::wstring& ws) {
    if (ws.empty()) return {};
    int needed = WideCharToMultiByte(CP_UTF8, 0, ws.data(), static_cast<int>(ws.size()), nullptr, 0, nullptr, nullptr);
    if (needed <= 0) return {};
    std::string out(static_cast<size_t>(needed), '\0');
    WideCharToMultiByte(CP_UTF8, 0, ws.data(), static_cast<int>(ws.size()), out.data(), needed, nullptr, nullptr);
    return out;
}

static bool fileExistsUtf8Local(const std::string& path) {
    std::wstring w = utf8ToWideLocal(path);
    if (w.empty()) return false;
    DWORD attrs = GetFileAttributesW(w.c_str());
    return attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

static std::string localBesideExeGamePath() {
    wchar_t modBuf[MAX_PATH] = {};
    DWORD len = GetModuleFileNameW(nullptr, modBuf, MAX_PATH);
    if (len == 0 || len >= MAX_PATH) return {};
    std::wstring dir(modBuf, len);
    size_t pos = dir.find_last_of(L"\\/");
    if (pos == std::wstring::npos) return {};
    dir = dir.substr(0, pos);
    std::wstring candidate = dir + L"\\FiveNightsatFreddys.exe";
    DWORD attrs = GetFileAttributesW(candidate.c_str());
    if (attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY) == 0) {
        return wideToUtf8Local(candidate);
    }
    return {};
}

std::string SteamProcessBridge::extractFileName(const std::string& path) {
    size_t pos = path.find_last_of("\\/");
    return (pos == std::string::npos) ? path : path.substr(pos + 1);
}

SteamProcessBridge::SteamProcessBridge(const Prefs& prefs) : prefs_(prefs) {
    refresh();
}

void SteamProcessBridge::refresh() {
    if (!prefs_.steamExePath.empty() && fileExistsUtf8Local(prefs_.steamExePath)) {
        exePath_ = prefs_.steamExePath;
    } else {
        std::string local = localBesideExeGamePath();
        if (!local.empty()) {
            exePath_ = local;
        } else {
            exePath_ = defaultSteamExePath();
        }
    }
    save_ = readFnafSaveFile();
    pid_ = 0;
    if (!exePath_.empty()) {
        std::wstring baseW = utf8ToWideLocal(extractFileName(exePath_));
        if (!baseW.empty()) pid_ = findProcessByExeName(baseW.c_str());
    }
    if (pid_ == 0) {
        pid_ = findProcessByExeName(L"FiveNightsatFreddys.exe");
    }
}

bool SteamProcessBridge::launchSteamGame(int nightNumber,
                                         bool customNight,
                                         int freddyAi,
                                         int bonnieAi,
                                         int chicaAi,
                                         int foxyAi,
                                         std::string& outStatus) {
    refresh();
    (void)freddyAi;
    (void)bonnieAi;
    (void)chicaAi;
    (void)foxyAi;

    if (exePath_.empty()) {
        outStatus = prefs_.english
            ? "Five Nights at Freddy's executable was not found. You can choose it in Options, Game status."
            : "No se encontró el ejecutable de Five Nights at Freddy's. Puedes elegirlo en Opciones, Estado del juego.";
        return false;
    }

    if (isGameRunning()) {
        outStatus = prefs_.english
            ? "Five Nights at Freddy's is already running. Connecting accessible narrator..."
            : "Five Nights at Freddy's ya está abierto. Conectando el narrador accesible...";
        return true;
    }

    // Launch via official executable path using wide APIs (supports accented Spanish paths).
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    std::wstring wExe = utf8ToWideLocal(exePath_);
    std::wstring wDir = wExe;
    size_t slash = wDir.find_last_of(L"\\/");
    if (slash != std::wstring::npos) wDir = wDir.substr(0, slash);
    else wDir.clear();

    BOOL ok = CreateProcessW(
        wExe.c_str(),
        nullptr,
        nullptr,
        nullptr,
        FALSE,
        0,
        nullptr,
        wDir.empty() ? nullptr : wDir.c_str(),
        &si,
        &pi);

    if (!ok) {
        outStatus = prefs_.english
            ? "Could not start Five Nights at Freddy's from Steam."
            : "No se pudo iniciar Five Nights at Freddy's desde Steam.";
        return false;
    }

    pid_ = static_cast<uint32_t>(pi.dwProcessId);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);

    bool customExe = !prefs_.steamExePath.empty();
    if (customNight) {
        outStatus = prefs_.english
            ? (customExe ? "Starting Five Nights at Freddy's from configured path for Custom Night. Connecting accessible narrator..."
                         : "Starting Steam Five Nights at Freddy's for Custom Night. Connecting accessible narrator...")
            : (customExe ? "Iniciando Five Nights at Freddy's desde la ruta configurada para la noche personalizada. Conectando el narrador accesible..."
                         : "Iniciando Five Nights at Freddy's de Steam para la noche personalizada. Conectando el narrador accesible...");
    } else if (nightNumber <= 1) {
        outStatus = prefs_.english
            ? (customExe ? "Starting Five Nights at Freddy's from configured path for a new game. Connecting accessible narrator..."
                         : "Starting Steam Five Nights at Freddy's for a new game. Connecting accessible narrator...")
            : (customExe ? "Iniciando Five Nights at Freddy's desde la ruta configurada para nueva partida. Conectando el narrador accesible..."
                         : "Iniciando Five Nights at Freddy's de Steam para nueva partida. Conectando el narrador accesible...");
    } else {
        outStatus = prefs_.english
            ? (customExe ? ("Starting Five Nights at Freddy's from configured path (night " + std::to_string(nightNumber) + "). Connecting accessible narrator...")
                         : ("Starting Steam Five Nights at Freddy's (night " + std::to_string(nightNumber) + "). Connecting accessible narrator..."))
            : (customExe ? ("Iniciando Five Nights at Freddy's desde la ruta configurada (noche " + std::to_string(nightNumber) + "). Conectando el narrador accesible...")
                         : ("Iniciando Five Nights at Freddy's de Steam (noche " + std::to_string(nightNumber) + "). Conectando el narrador accesible..."));
    }
    return true;
}

} // namespace fa
