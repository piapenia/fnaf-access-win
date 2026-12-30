#include "game_bridge.h"
#include "locale.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <shellapi.h>
#include <tlhelp32.h>

#include <cwctype>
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

static bool fileExistsUtf8Local(const std::string& path) {
    std::wstring w = utf8ToWidePath(path);
    if (w.empty()) return false;
    DWORD attrs = GetFileAttributesW(w.c_str());
    return attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

static std::string localBesideExeGamePath() {
    std::wstring dir = getExecutableDirWide();
    if (dir.empty()) return {};
    std::wstring candidate = dir + L"\\FiveNightsatFreddys.exe";
    DWORD attrs = GetFileAttributesW(candidate.c_str());
    if (attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY) == 0) {
        return wideToUtf8Path(candidate);
    }
    return {};
}

std::string SteamProcessBridge::extractFileName(const std::string& path) {
    size_t pos = path.find_last_of("\\/");
    return (pos == std::string::npos) ? path : path.substr(pos + 1);
}

bool SteamProcessBridge::isSteamLibraryExePath(const std::string& exePath, const std::string& defaultSteamExe) {
    if (exePath.empty()) return false;
    std::wstring wExe = utf8ToWidePath(exePath);
    if (wExe.empty()) return false;
    for (wchar_t& ch : wExe) {
        if (ch == L'/') ch = L'\\';
        else ch = static_cast<wchar_t>(std::towlower(ch));
    }
    if (!defaultSteamExe.empty()) {
        std::wstring wDef = utf8ToWidePath(defaultSteamExe);
        for (wchar_t& ch : wDef) {
            if (ch == L'/') ch = L'\\';
            else ch = static_cast<wchar_t>(std::towlower(ch));
        }
        if (!wDef.empty() && wExe == wDef) return true;
    }
    size_t sl = wExe.find_last_of(L'\\');
    std::wstring base = (sl == std::wstring::npos) ? wExe : wExe.substr(sl + 1);
    if (base != L"fivenightsatfreddys.exe") return false;
    return wExe.find(L"\\steamapps\\common\\") != std::wstring::npos;
}

bool SteamProcessBridge::isSteamClientInstalled() {
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        DWORD regType = 0;
        DWORD regBytes = 0;
        bool hasSteamExe = false;
        if (RegQueryValueExW(hKey, L"SteamExe", nullptr, &regType, nullptr, &regBytes) == ERROR_SUCCESS &&
            (regType == REG_SZ || regType == REG_EXPAND_SZ) && regBytes >= sizeof(wchar_t)) {
            std::wstring wVal(regBytes / sizeof(wchar_t) + 1, L'\0');
            if (RegQueryValueExW(hKey, L"SteamExe", nullptr, &regType,
                                 reinterpret_cast<LPBYTE>(wVal.data()), &regBytes) == ERROR_SUCCESS) {
                wVal.resize(std::wcslen(wVal.c_str()));
                for (wchar_t& ch : wVal) {
                    if (ch == L'/') ch = L'\\';
                }
                DWORD attrs = wVal.empty() ? INVALID_FILE_ATTRIBUTES : GetFileAttributesW(wVal.c_str());
                hasSteamExe = (attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY) == 0);
            }
        }
        if (!hasSteamExe) {
            regType = 0;
            regBytes = 0;
            if (RegQueryValueExW(hKey, L"SteamPath", nullptr, &regType, nullptr, &regBytes) == ERROR_SUCCESS &&
                (regType == REG_SZ || regType == REG_EXPAND_SZ) && regBytes >= sizeof(wchar_t)) {
                std::wstring wDir(regBytes / sizeof(wchar_t) + 1, L'\0');
                if (RegQueryValueExW(hKey, L"SteamPath", nullptr, &regType,
                                     reinterpret_cast<LPBYTE>(wDir.data()), &regBytes) == ERROR_SUCCESS) {
                    wDir.resize(std::wcslen(wDir.c_str()));
                    for (wchar_t& ch : wDir) {
                        if (ch == L'/') ch = L'\\';
                    }
                    while (!wDir.empty() && wDir.back() == L'\\') wDir.pop_back();
                    if (!wDir.empty()) {
                        std::wstring cand = wDir + L"\\steam.exe";
                        DWORD attrs = GetFileAttributesW(cand.c_str());
                        hasSteamExe = (attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY) == 0);
                    }
                }
            }
        }
        RegCloseKey(hKey);
        if (hasSteamExe) return true;
    }
    return false;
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

    bool useSteamUri = isSteamLibraryExePath(exePath_, defaultSteamExePath()) && isSteamClientInstalled();
    bool launchedViaUri = false;
    if (useSteamUri) {
        HINSTANCE hShell = ShellExecuteW(nullptr, L"open", L"steam://rungameid/319510",
                                         nullptr, nullptr, SW_SHOWNORMAL);
        if (reinterpret_cast<intptr_t>(hShell) > 32) {
            launchedViaUri = true;
            pid_ = findProcessByExeName(L"FiveNightsatFreddys.exe");
        }
    }

    if (!launchedViaUri) {
        // Portable copy or fallback when Steam URI handler fails: launch executable directly via wide APIs.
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
    }

    bool customExe = !prefs_.steamExePath.empty() && !launchedViaUri;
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
