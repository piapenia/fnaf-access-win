#include "game_bridge.h"
#include "locale.h"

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
        outStatus = tr(prefs_.lang, "bridge.exe_not_found");
        return false;
    }

    if (isGameRunning()) {
        outStatus = tr(prefs_.lang, "bridge.already_running");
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
        outStatus = tr(prefs_.lang, "bridge.launch_failed");
        return false;
    }

    pid_ = static_cast<uint32_t>(pi.dwProcessId);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);

    bool customExe = !prefs_.steamExePath.empty();
    if (customNight) {
        outStatus = tr(prefs_.lang, customExe ? "bridge.start_custom_cfg" : "bridge.start_custom_steam");
    } else if (nightNumber <= 1) {
        outStatus = tr(prefs_.lang, customExe ? "bridge.start_new_cfg" : "bridge.start_new_steam");
    } else {
        outStatus = trf(prefs_.lang,
                        customExe ? "bridge.start_night_cfg" : "bridge.start_night_steam",
                        {{"night", std::to_string(nightNumber)}});
    }
    return true;
}

} // namespace fa
