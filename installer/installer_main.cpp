#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <commdlg.h>
#include <objbase.h>
#include <shellapi.h>
#include <shlobj.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

struct PayloadEntry {
    int id;
    const wchar_t* fileName;
};

static constexpr PayloadEntry kPayloads[] = {
    { 101, L"fnaf_access_win.exe" },
    { 102, L"nvdaControllerClient64.dll" },
    { 103, L"tolk.dll" },
    { 104, L"LEEME.txt" },
    { 105, L"README_EN.txt" },
};

static void enablePerMonitorDpiAwareness() {
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    if (user32) {
        using SetDpiCtxFn = BOOL(WINAPI*)(HANDLE);
        auto setCtx = reinterpret_cast<SetDpiCtxFn>(
            reinterpret_cast<void*>(GetProcAddress(user32, "SetProcessDpiAwarenessContext")));
        if (setCtx) {
            if (setCtx(reinterpret_cast<HANDLE>(static_cast<intptr_t>(-4)))) return;
            if (setCtx(reinterpret_cast<HANDLE>(static_cast<intptr_t>(-3)))) return;
        }
    }
    SetProcessDPIAware();
}

static std::string wideToUtf8(const std::wstring& ws) {
    if (ws.empty()) return {};
    int needed = WideCharToMultiByte(CP_UTF8, 0, ws.data(), static_cast<int>(ws.size()), nullptr, 0, nullptr, nullptr);
    if (needed <= 0) return {};
    std::string out(static_cast<size_t>(needed), '\0');
    WideCharToMultiByte(CP_UTF8, 0, ws.data(), static_cast<int>(ws.size()), out.data(), needed, nullptr, nullptr);
    return out;
}

static std::wstring utf8ToWide(const std::string& s) {
    if (s.empty()) return {};
    int needed = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    if (needed <= 0) return {};
    std::wstring out(static_cast<size_t>(needed), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), out.data(), needed);
    return out;
}

static std::wstring toLowerWide(std::wstring s) {
    for (wchar_t& c : s) {
        if (c >= L'A' && c <= L'Z') c = static_cast<wchar_t>(c - L'A' + L'a');
    }
    return s;
}

static std::wstring trimPath(const std::wstring& raw) {
    size_t a = raw.find_first_not_of(L" \t\r\n");
    if (a == std::wstring::npos) return {};
    size_t b = raw.find_last_not_of(L" \t\r\n");
    std::wstring s = raw.substr(a, b - a + 1);
    while (s.size() >= 2 && ((s.front() == L'"' && s.back() == L'"') || (s.front() == L'\'' && s.back() == L'\''))) {
        s = s.substr(1, s.size() - 2);
        a = s.find_first_not_of(L" \t\r\n");
        if (a == std::wstring::npos) return {};
        b = s.find_last_not_of(L" \t\r\n");
        s = s.substr(a, b - a + 1);
    }
    while (s.size() > 3 && (s.back() == L'\\' || s.back() == L'/')) {
        s.pop_back();
    }
    return s;
}

static std::wstring parentDir(const std::wstring& path) {
    size_t pos = path.find_last_of(L"\\/");
    if (pos == std::wstring::npos) return {};
    if (pos == 2 && path.size() >= 3 && path[1] == L':') return path.substr(0, 3);
    return path.substr(0, pos);
}

static std::wstring fileNameOnly(const std::wstring& path) {
    size_t pos = path.find_last_of(L"\\/");
    return (pos == std::wstring::npos) ? path : path.substr(pos + 1);
}

static std::wstring getSelfExePath() {
    wchar_t buf[MAX_PATH] = {};
    DWORD len = GetModuleFileNameW(nullptr, buf, MAX_PATH);
    if (len == 0 || len >= MAX_PATH) return {};
    return std::wstring(buf, len);
}

static bool fileExistsW(const std::wstring& path) {
    if (path.empty()) return false;
    DWORD attrs = GetFileAttributesW(path.c_str());
    return attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

static bool dirExistsW(const std::wstring& path) {
    if (path.empty()) return false;
    DWORD attrs = GetFileAttributesW(path.c_str());
    return attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY) != 0;
}

static bool createDirsRecursive(const std::wstring& dir) {
    std::wstring clean = trimPath(dir);
    if (clean.empty()) return false;
    if (dirExistsW(clean)) return true;
    std::wstring parent = parentDir(clean);
    if (!parent.empty() && parent != clean && !dirExistsW(parent)) {
        if (!createDirsRecursive(parent)) return false;
    }
    if (CreateDirectoryW(clean.c_str(), nullptr)) return true;
    return GetLastError() == ERROR_ALREADY_EXISTS && dirExistsW(clean);
}

static bool isIgnoredInstallerOrModExe(const std::wstring& name) {
    std::wstring low = toLowerWide(name);
    std::wstring selfName = toLowerWide(fileNameOnly(getSelfExePath()));
    if (low == L"fnaf_access_win.exe" ||
        low == L"fnaf_access_windows_instalador.exe" ||
        low == L"unins000.exe" ||
        (!selfName.empty() && low == selfName)) {
        return true;
    }
    return false;
}

static bool resolveUserInputPath(const std::wstring& raw, std::wstring& outDir, std::wstring& outExe) {
    outDir.clear();
    outExe.clear();
    std::wstring p = trimPath(raw);
    if (p.empty()) return false;

    DWORD attrs = GetFileAttributesW(p.c_str());
    if (attrs == INVALID_FILE_ATTRIBUTES) return false;

    if ((attrs & FILE_ATTRIBUTE_DIRECTORY) == 0) {
        std::wstring fname = fileNameOnly(p);
        std::wstring low = toLowerWide(fname);
        if (low.size() < 4 || low.substr(low.size() - 4) != L".exe") return false;
        if (isIgnoredInstallerOrModExe(fname)) return false;
        outExe = p;
        outDir = parentDir(p);
        return !outDir.empty();
    }

    outDir = p;
    std::wstring preferred = p + L"\\FiveNightsatFreddys.exe";
    if (fileExistsW(preferred)) {
        outExe = preferred;
        return true;
    }

    WIN32_FIND_DATAW fd{};
    HANDLE hFind = FindFirstFileW((p + L"\\*.exe").c_str(), &fd);
    std::vector<std::wstring> candidates;
    if (hFind != INVALID_HANDLE_VALUE) {
        do {
            if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) continue;
            if (isIgnoredInstallerOrModExe(fd.cFileName)) continue;
            candidates.push_back(p + L"\\" + fd.cFileName);
        } while (FindNextFileW(hFind, &fd));
        FindClose(hFind);
    }
    if (candidates.size() == 1) {
        outExe = candidates[0];
    }
    return true;
}

static std::wstring detectGameExeAuto() {
    // 1. Check same folder as installer first (portable or extracted next to the game).
    std::wstring selfDir = parentDir(getSelfExePath());
    if (!selfDir.empty()) {
        std::wstring local = selfDir + L"\\FiveNightsatFreddys.exe";
        if (fileExistsW(local)) return local;
    }

    auto checkLib = [](const std::wstring& libRoot) -> std::wstring {
        std::wstring root = libRoot;
        for (wchar_t& c : root) {
            if (c == L'/') c = L'\\';
        }
        while (root.size() > 3 && root.back() == L'\\') root.pop_back();
        if (root.empty()) return {};
        std::wstring cand = root + L"\\steamapps\\common\\Five Nights at Freddy's\\FiveNightsatFreddys.exe";
        return fileExistsW(cand) ? cand : std::wstring{};
    };

    // 2. Query Steam registry path + libraryfolders.vdf across all drives.
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        wchar_t regPath[MAX_PATH] = {};
        DWORD regSize = sizeof(regPath);
        DWORD regType = 0;
        if (RegQueryValueExW(hKey, L"SteamPath", nullptr, &regType,
                             reinterpret_cast<LPBYTE>(regPath), &regSize) == ERROR_SUCCESS &&
            (regType == REG_SZ || regType == REG_EXPAND_SZ) && regPath[0] != L'\0') {
            std::wstring steamRoot(regPath);
            std::wstring direct = checkLib(steamRoot);
            if (!direct.empty()) {
                RegCloseKey(hKey);
                return direct;
            }
            for (wchar_t& c : steamRoot) {
                if (c == L'/') c = L'\\';
            }
            while (steamRoot.size() > 3 && steamRoot.back() == L'\\') steamRoot.pop_back();
            std::wstring vdfPath = steamRoot + L"\\steamapps\\libraryfolders.vdf";
            HANDLE hf = CreateFileW(vdfPath.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
            if (hf != INVALID_HANDLE_VALUE) {
                DWORD sz = GetFileSize(hf, nullptr);
                if (sz > 0 && sz < 4u * 1024u * 1024u) {
                    std::string content(sz, '\0');
                    DWORD got = 0;
                    if (ReadFile(hf, content.data(), sz, &got, nullptr) && got == sz) {
                        size_t pos = 0;
                        while ((pos = content.find("\"path\"", pos)) != std::string::npos) {
                            size_t q1 = content.find('"', pos + 6);
                            if (q1 == std::string::npos) break;
                            size_t q2 = content.find('"', q1 + 1);
                            if (q2 == std::string::npos) break;
                            std::string raw = content.substr(q1 + 1, q2 - q1 - 1);
                            std::string unescaped;
                            for (size_t i = 0; i < raw.size(); ++i) {
                                if (raw[i] == '\\' && i + 1 < raw.size() && raw[i + 1] == '\\') {
                                    unescaped.push_back('\\');
                                    ++i;
                                } else {
                                    unescaped.push_back(raw[i]);
                                }
                            }
                            std::wstring found = checkLib(utf8ToWide(unescaped));
                            if (!found.empty()) {
                                CloseHandle(hf);
                                RegCloseKey(hKey);
                                return found;
                            }
                            pos = q2 + 1;
                        }
                    }
                }
                CloseHandle(hf);
            }
        }
        RegCloseKey(hKey);
    }

    // 3. Fallback to standard C: paths.
    const wchar_t* kDefaults[] = {
        L"C:\\Program Files (x86)\\Steam\\steamapps\\common\\Five Nights at Freddy's\\FiveNightsatFreddys.exe",
        L"C:\\Program Files\\Steam\\steamapps\\common\\Five Nights at Freddy's\\FiveNightsatFreddys.exe",
    };
    for (const wchar_t* p : kDefaults) {
        if (fileExistsW(p)) return p;
    }
    return {};
}

static bool loadRcData(int resId, const uint8_t*& outPtr, DWORD& outSize) {
    outPtr = nullptr;
    outSize = 0;
    HMODULE mod = GetModuleHandleW(nullptr);
    HRSRC hRes = FindResourceW(mod, MAKEINTRESOURCEW(resId), MAKEINTRESOURCEW(10));
    if (!hRes) return false;
    DWORD sz = SizeofResource(mod, hRes);
    if (sz == 0) return false;
    HGLOBAL hData = LoadResource(mod, hRes);
    if (!hData) return false;
    const void* ptr = LockResource(hData);
    if (!ptr) return false;
    outPtr = static_cast<const uint8_t*>(ptr);
    outSize = sz;
    return true;
}

static bool writeBytesToFile(const std::wstring& path, const uint8_t* data, DWORD size, DWORD& outErr) {
    outErr = 0;
    HANDLE hf = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hf == INVALID_HANDLE_VALUE) {
        outErr = GetLastError();
        return false;
    }
    DWORD total = 0;
    while (total < size) {
        DWORD chunk = 0;
        if (!WriteFile(hf, data + total, size - total, &chunk, nullptr)) {
            outErr = GetLastError();
            CloseHandle(hf);
            return false;
        }
        total += chunk;
    }
    CloseHandle(hf);
    return total == size;
}

static bool updateIniWithExePath(const std::wstring& iniPath,
                                 const std::string& gameExeUtf8,
                                 const std::string& langCode,
                                 DWORD& outErr) {
    outErr = 0;
    if (gameExeUtf8.empty() && langCode.empty()) return true;

    std::string existing;
    HANDLE hr = CreateFileW(iniPath.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hr != INVALID_HANDLE_VALUE) {
        DWORD sz = GetFileSize(hr, nullptr);
        if (sz > 0 && sz < 1024u * 1024u) {
            existing.resize(sz);
            DWORD got = 0;
            if (!ReadFile(hr, existing.data(), sz, &got, nullptr) || got != sz) {
                existing.clear();
            }
        }
        CloseHandle(hr);
    }

    std::string out;
    if (existing.empty()) {
        out = "[fnaf_access_win]\r\n";
        if (!langCode.empty()) out += "lang=" + langCode + "\r\n";
        if (!gameExeUtf8.empty()) out += "steam_exe_path=" + gameExeUtf8 + "\r\n";
    } else {
        std::istringstream iss(existing);
        std::string line;
        bool replacedPath = false;
        bool replacedLang = false;
        bool hasSection = false;
        while (std::getline(iss, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            std::string trimmed = line;
            size_t a = trimmed.find_first_not_of(" \t");
            if (a != std::string::npos) trimmed = trimmed.substr(a);
            if (trimmed == "[fnaf_access_win]") hasSection = true;
            if (!gameExeUtf8.empty() && trimmed.rfind("steam_exe_path=", 0) == 0) {
                out += "steam_exe_path=" + gameExeUtf8 + "\r\n";
                replacedPath = true;
            } else if (!langCode.empty() && trimmed.rfind("lang=", 0) == 0) {
                out += "lang=" + langCode + "\r\n";
                replacedLang = true;
            } else {
                out += line + "\r\n";
            }
        }
        if (!hasSection) {
            out = "[fnaf_access_win]\r\n" + out;
        }
        if (!langCode.empty() && !replacedLang) {
            out += "lang=" + langCode + "\r\n";
        }
        if (!gameExeUtf8.empty() && !replacedPath) {
            out += "steam_exe_path=" + gameExeUtf8 + "\r\n";
        }
    }

    return writeBytesToFile(iniPath, reinterpret_cast<const uint8_t*>(out.data()),
                            static_cast<DWORD>(out.size()), outErr);
}

static bool extractPayloadToDir(const std::wstring& installDir,
                                const std::wstring& gameExePath,
                                const std::string& langCode,
                                bool english,
                                std::string& outErr,
                                bool& outAccessDenied) {
    outErr.clear();
    outAccessDenied = false;

    if (!createDirsRecursive(installDir)) {
        DWORD err = GetLastError();
        if (err == ERROR_ACCESS_DENIED) outAccessDenied = true;
        outErr = english
            ? ("Could not create destination folder (error " + std::to_string(err) + ").")
            : ("No se pudo crear la carpeta de destino (código " + std::to_string(err) + ").");
        return false;
    }

    for (const auto& entry : kPayloads) {
        const uint8_t* ptr = nullptr;
        DWORD sz = 0;
        if (!loadRcData(entry.id, ptr, sz)) {
            outErr = english
                ? "Internal error: missing embedded resource."
                : "Error interno: falta un recurso empaquetado.";
            return false;
        }
        std::wstring dst = installDir + L"\\" + entry.fileName;
        DWORD err = 0;
        if (!writeBytesToFile(dst, ptr, sz, err)) {
            if (err == ERROR_ACCESS_DENIED) outAccessDenied = true;
            outErr = english
                ? ("Could not write " + wideToUtf8(entry.fileName) + " (error " + std::to_string(err) + ").")
                : ("No se pudo escribir " + wideToUtf8(entry.fileName) + " (código " + std::to_string(err) + ").");
            return false;
        }
    }

    if (!gameExePath.empty() || !langCode.empty()) {
        DWORD err = 0;
        if (!updateIniWithExePath(installDir + L"\\fnaf_access_win.ini", wideToUtf8(gameExePath), langCode, err)) {
            if (err == ERROR_ACCESS_DENIED) outAccessDenied = true;
            outErr = english
                ? ("Could not save fnaf_access_win.ini (error " + std::to_string(err) + ").")
                : ("No se pudo guardar fnaf_access_win.ini (código " + std::to_string(err) + ").");
            return false;
        }
    }
    return true;
}

static std::wstring browseForGameExe(bool english) {
    wchar_t fileBuf[MAX_PATH] = {};
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = GetConsoleWindow();
    ofn.lpstrFilter = english
        ? L"Executables (*.exe)\0*.exe\0All files (*.*)\0*.*\0"
        : L"Ejecutables (*.exe)\0*.exe\0Todos los archivos (*.*)\0*.*\0";
    ofn.lpstrFile = fileBuf;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrTitle = english
        ? L"Select Five Nights at Freddy's executable (.exe)"
        : L"Elige el ejecutable de Five Nights at Freddy's (.exe)";
    ofn.Flags = OFN_NOCHANGEDIR | OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (GetOpenFileNameW(&ofn)) {
        return std::wstring(fileBuf);
    }
    return {};
}

static bool openTextFile(const std::wstring& filePath, const std::wstring& workDir) {
    HINSTANCE res = ShellExecuteW(nullptr, L"open", filePath.c_str(), nullptr, workDir.c_str(), SW_SHOWNORMAL);
    return reinterpret_cast<intptr_t>(res) > 32;
}

static std::wstring getLocalAppDataInstallDir() {
    wchar_t buf[MAX_PATH] = {};
    if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, buf))) {
        return std::wstring(buf) + L"\\FNAF_Access_Windows";
    }
    DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", buf, MAX_PATH);
    if (n > 0 && n < MAX_PATH) {
        return std::wstring(buf, n) + L"\\FNAF_Access_Windows";
    }
    return {};
}

static bool createDesktopShortcut(const std::wstring& targetExe, const std::wstring& workDir) {
    wchar_t desk[MAX_PATH] = {};
    if (FAILED(SHGetFolderPathW(nullptr, CSIDL_DESKTOPDIRECTORY, nullptr, 0, desk))) {
        return false;
    }
    std::wstring lnkPath = std::wstring(desk) + L"\\FNAF Access Windows.lnk";

    HRESULT hrInit = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    bool shouldUninit = SUCCEEDED(hrInit);
    bool ok = false;

    IShellLinkW* psl = nullptr;
    if (SUCCEEDED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER,
                                   IID_IShellLinkW, reinterpret_cast<void**>(&psl))) && psl) {
        psl->SetPath(targetExe.c_str());
        psl->SetWorkingDirectory(workDir.c_str());
        psl->SetDescription(L"FNAF Access Windows - Pia BlindAudioGamer");
        IPersistFile* ppf = nullptr;
        if (SUCCEEDED(psl->QueryInterface(IID_IPersistFile, reinterpret_cast<void**>(&ppf))) && ppf) {
            ok = SUCCEEDED(ppf->Save(lnkPath.c_str(), TRUE));
            ppf->Release();
        }
        psl->Release();
    }
    if (shouldUninit) CoUninitialize();
    return ok;
}

static bool launchModExe(const std::wstring& exePath, const std::wstring& workDir) {
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    BOOL ok = CreateProcessW(exePath.c_str(), nullptr, nullptr, nullptr, FALSE, 0,
                             nullptr, workDir.c_str(), &si, &pi);
    if (!ok) return false;
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return true;
}

static std::wstring readLineUtf16() {
    HANDLE hIn = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode = 0;
    if (hIn != INVALID_HANDLE_VALUE && GetConsoleMode(hIn, &mode)) {
        wchar_t buf[1024] = {};
        DWORD readCount = 0;
        if (ReadConsoleW(hIn, buf, 1023, &readCount, nullptr)) {
            std::wstring s(buf, readCount);
            while (!s.empty() && (s.back() == L'\r' || s.back() == L'\n')) s.pop_back();
            return s;
        }
        return {};
    }
    std::string line;
    if (!std::getline(std::cin, line)) return {};
    while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
    return utf8ToWide(line);
}

static void printLine(const std::string& s) {
    std::printf("%s\n", s.c_str());
    std::fflush(stdout);
}

static bool askYesNoDefaultYes(const std::string& prompt) {
    std::printf("%s ", prompt.c_str());
    std::fflush(stdout);
    std::wstring ans = trimPath(readLineUtf16());
    if (ans.empty()) return true;
    wchar_t ch = ans[0];
    if (ch == L'n' || ch == L'N') return false;
    return true;
}

static void deleteDirRecursive(const std::wstring& dir) {
    WIN32_FIND_DATAW fd{};
    HANDLE hFind = FindFirstFileW((dir + L"\\*").c_str(), &fd);
    if (hFind != INVALID_HANDLE_VALUE) {
        do {
            if (std::wcscmp(fd.cFileName, L".") == 0 || std::wcscmp(fd.cFileName, L"..") == 0) continue;
            std::wstring full = dir + L"\\" + fd.cFileName;
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
                deleteDirRecursive(full);
            } else {
                DeleteFileW(full.c_str());
            }
        } while (FindNextFileW(hFind, &fd));
        FindClose(hFind);
    }
    RemoveDirectoryW(dir.c_str());
}

static int runSelfTest() {
    printLine("=== FNAF Access Windows Installer Self-Test ===");
    int failures = 0;

    // 1. Verify all 5 embedded RCDATA payloads.
    bool rcOk = true;
    DWORD expectedSizes[5] = {};
    for (size_t i = 0; i < 5; ++i) {
        const uint8_t* ptr = nullptr;
        DWORD sz = 0;
        if (!loadRcData(kPayloads[i].id, ptr, sz) || sz == 0) {
            std::printf("[FAIL] Missing or empty resource id=%d\n", kPayloads[i].id);
            rcOk = false;
            continue;
        }
        expectedSizes[i] = sz;
        if (i < 3) {
            if (sz < 2 || ptr[0] != 'M' || ptr[1] != 'Z') {
                std::printf("[FAIL] Resource id=%d is not a valid PE (MZ) binary\n", kPayloads[i].id);
                rcOk = false;
            }
        } else {
            std::string text(reinterpret_cast<const char*>(ptr), sz);
            if (text.find("Pía BlindAudioGamer") == std::string::npos ||
                text.find("paypal.me/blindaudiogamer") == std::string::npos ||
                text.find("link.mercadopago.com.ar/piatecno") == std::string::npos) {
                std::printf("[FAIL] Resource id=%d missing creator or donation links\n", kPayloads[i].id);
                rcOk = false;
            }
        }
    }
    if (rcOk) {
        printLine("[PASS] All 5 embedded RCDATA payloads verified (PE headers + LEEME/README_EN donation links).");
    } else {
        failures++;
    }

    // 2. Verify resolveUserInputPath (quotes, folder, accented Spanish path) and extraction + INI preservation.
    std::wstring selfDir = parentDir(getSelfExePath());
    std::wstring tempRoot = selfDir + L"\\_installer_selftest";
    std::wstring tempDir = tempRoot + L"\\Prueba Ñáéíóú";
    deleteDirRecursive(tempRoot);

    bool extractOk = false;
    bool resolveOk = false;
    bool iniOk = false;

    if (createDirsRecursive(tempDir)) {
        // Pre-write an existing fnaf_access_win.ini setting that must be preserved.
        DWORD dummyErr = 0;
        std::string seedIni = "[fnaf_access_win]\r\nlang=en\r\nsteam_exe_path=C:\\old\\path.exe\r\n";
        writeBytesToFile(tempDir + L"\\fnaf_access_win.ini",
                         reinterpret_cast<const uint8_t*>(seedIni.data()),
                         static_cast<DWORD>(seedIni.size()), dummyErr);

        // Create a dummy game exe marker inside the accented folder.
        std::wstring fakeGameExe = tempDir + L"\\FiveNightsatFreddys.exe";
        const char* fake = "FAKE";
        writeBytesToFile(fakeGameExe, reinterpret_cast<const uint8_t*>(fake), 4, dummyErr);

        std::wstring rDir, rExe;
        bool r1 = resolveUserInputPath(L"  \"" + tempDir + L"\\\"  ", rDir, rExe) &&
                  _wcsicmp(rDir.c_str(), tempDir.c_str()) == 0 &&
                  _wcsicmp(rExe.c_str(), fakeGameExe.c_str()) == 0;
        std::wstring rDir2, rExe2;
        bool r2 = resolveUserInputPath(L"\"" + fakeGameExe + L"\"", rDir2, rExe2) &&
                  _wcsicmp(rDir2.c_str(), tempDir.c_str()) == 0 &&
                  _wcsicmp(rExe2.c_str(), fakeGameExe.c_str()) == 0;
        resolveOk = r1 && r2;

        std::string errMsg;
        bool denied = false;
        extractOk = extractPayloadToDir(tempDir, fakeGameExe, "", false, errMsg, denied);
        if (extractOk) {
            for (size_t i = 0; i < 5; ++i) {
                WIN32_FILE_ATTRIBUTE_DATA fad{};
                if (!GetFileAttributesExW((tempDir + L"\\" + kPayloads[i].fileName).c_str(), GetFileExInfoStandard, &fad) ||
                    fad.nFileSizeLow != expectedSizes[i]) {
                    extractOk = false;
                }
            }
        }
        // Verify INI preserved lang=en when langCode is empty and updated steam_exe_path.
        std::wstring iniW = tempDir + L"\\fnaf_access_win.ini";
        HANDLE hf = CreateFileW(iniW.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (hf != INVALID_HANDLE_VALUE) {
            DWORD sz = GetFileSize(hf, nullptr);
            if (sz > 0 && sz < 65536) {
                std::string iniData(sz, '\0');
                DWORD got = 0;
                if (ReadFile(hf, iniData.data(), sz, &got, nullptr) && got == sz) {
                    std::string expectedPathLine = "steam_exe_path=" + wideToUtf8(fakeGameExe);
                    iniOk = (iniData.find("lang=en") != std::string::npos) &&
                            (iniData.find(expectedPathLine) != std::string::npos) &&
                            (iniData.find("C:\\old\\path.exe") == std::string::npos);
                }
            }
            CloseHandle(hf);
        }
        // Verify explicit langCode update ("es") replaces lang=en while keeping steam_exe_path intact.
        if (iniOk && updateIniWithExePath(iniW, wideToUtf8(fakeGameExe), "es", dummyErr)) {
            HANDLE hf2 = CreateFileW(iniW.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
            if (hf2 != INVALID_HANDLE_VALUE) {
                DWORD sz = GetFileSize(hf2, nullptr);
                if (sz > 0 && sz < 65536) {
                    std::string iniData(sz, '\0');
                    DWORD got = 0;
                    if (ReadFile(hf2, iniData.data(), sz, &got, nullptr) && got == sz) {
                        std::string expectedPathLine = "steam_exe_path=" + wideToUtf8(fakeGameExe);
                        iniOk = (iniData.find("lang=es") != std::string::npos) &&
                                (iniData.find("lang=en") == std::string::npos) &&
                                (iniData.find(expectedPathLine) != std::string::npos);
                    }
                }
                CloseHandle(hf2);
            } else {
                iniOk = false;
            }
        } else {
            iniOk = false;
        }
    }

    deleteDirRecursive(tempRoot);

    if (resolveOk) {
        printLine("[PASS] resolveUserInputPath verified (quotes, folders, accented Spanish paths).");
    } else {
        printLine("[FAIL] resolveUserInputPath check failed.");
        failures++;
    }
    if (extractOk && iniOk) {
        printLine("[PASS] Payload extraction and INI preservation verified.");
    } else {
        std::printf("[FAIL] Extraction/INI check failed: extract=%d ini=%d\n", extractOk ? 1 : 0, iniOk ? 1 : 0);
        failures++;
    }

    std::printf("=== Installer self-test finished with %d failure(s) ===\n", failures);
    return failures == 0 ? 0 : 1;
}

} // namespace

int main(int argc, char** argv) {
    enablePerMonitorDpiAwareness();
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    SetConsoleTitleW(L"Instalador de FNAF Access Windows - Pia BlindAudioGamer");

    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--self-test") == 0) {
            return runSelfTest();
        }
    }

    printLine("Select language / Elige tu idioma:");
    printLine("1. Español [Enter]");
    printLine("2. English");
    std::printf("Option / Opción (1 o 2): ");
    std::fflush(stdout);
    std::wstring langOpt = trimPath(readLineUtf16());
    std::wstring langLow = toLowerWide(langOpt);
    bool english = (langOpt == L"2" || langLow == L"en" || langLow == L"english");
    std::string langCode = english ? "en" : "es";
    auto tr = [&](const char* es, const char* en) -> std::string { return english ? en : es; };

    SetConsoleTitleW(english
        ? L"FNAF Access Windows Installer - Pia BlindAudioGamer"
        : L"Instalador de FNAF Access Windows - Pia BlindAudioGamer");

    printLine("");
    printLine(tr("Instalador de FNAF Access Windows", "FNAF Access Windows Installer"));
    printLine(tr("Adaptado por Pía BlindAudioGamer (con agradecimiento a VG Studio por el trabajo en Android).",
                 "Adapted by Pía BlindAudioGamer (with thanks to VG Studio for their Android work)."));
    printLine(tr("Este instalador no modifica ningún archivo original del juego.",
                 "This installer does not modify any original game files."));
    printLine("");

    std::wstring gameExe = detectGameExeAuto();
    std::wstring installDir;

    if (!gameExe.empty()) {
        installDir = parentDir(gameExe);
        printLine(tr("Se detectó Five Nights at Freddy's en:",
                     "Five Nights at Freddy's was detected at:"));
        printLine(wideToUtf8(gameExe));
        printLine("");
        printLine(tr("Opciones:", "Options:"));
        printLine(tr("1. Instalar en esta carpeta del juego (recomendado). [Enter]",
                     "1. Install into this game folder (recommended). [Enter]"));
        printLine(tr("2. Elegir otro archivo ejecutable (.exe) o carpeta manualmente.",
                     "2. Choose another executable (.exe) or folder manually."));
        printLine(tr("3. Salir.", "3. Exit."));
        std::printf("%s", english ? "Choose an option (1, 2 or 3): " : "Elige una opción (1, 2 o 3): ");
        std::fflush(stdout);
        std::wstring opt = trimPath(readLineUtf16());
        if (opt == L"3") {
            printLine(tr("Instalación cancelada.", "Installation cancelled."));
            return 0;
        }
        if (opt == L"2") {
            gameExe.clear();
            installDir.clear();
        }
    } else {
        printLine(tr("No se detectó automáticamente Five Nights at Freddy's.",
                     "Five Nights at Freddy's was not detected automatically."));
    }

    while (installDir.empty()) {
        printLine("");
        printLine(tr("Cómo quieres indicar la ubicación del juego:",
                     "How would you like to locate the game:"));
        printLine(tr("1. Abrir el explorador de Windows para elegir el archivo .exe del juego. [Enter]",
                     "1. Open Windows Explorer to select the game .exe file. [Enter]"));
        printLine(tr("2. Escribir o pegar la ruta de la carpeta o del archivo .exe.",
                     "2. Type or paste the folder or .exe path."));
        printLine(tr("3. Salir.", "3. Exit."));
        std::printf("%s", english ? "Choose an option (1, 2 or 3): " : "Elige una opción (1, 2 o 3): ");
        std::fflush(stdout);
        std::wstring opt = trimPath(readLineUtf16());
        if (opt == L"3") {
            printLine(tr("Instalación cancelada.", "Installation cancelled."));
            return 0;
        }
        std::wstring chosen;
        if (opt == L"2") {
            std::printf("%s", english
                ? "Paste or type the folder or game .exe path: "
                : "Pega o escribe la ruta de la carpeta o del .exe del juego: ");
            std::fflush(stdout);
            chosen = readLineUtf16();
        } else {
            chosen = browseForGameExe(english);
            if (chosen.empty()) {
                printLine(tr("Selección cancelada.", "Selection cancelled."));
                continue;
            }
        }
        std::wstring rDir, rExe;
        if (!resolveUserInputPath(chosen, rDir, rExe)) {
            printLine(tr("La ruta ingresada no existe o no corresponde a una carpeta ni a un archivo .exe válido.",
                         "The path does not exist or is not a valid folder or .exe file."));
            continue;
        }
        if (rExe.empty()) {
            printLine(tr("En esa carpeta no se encontró un único ejecutable del juego.",
                         "No unique game executable was found in that folder."));
            if (!askYesNoDefaultYes(tr("¿Quieres instalar los archivos de todas formas en esa carpeta? (S/N, Enter = Sí):",
                                       "Do you still want to install the files in that folder? (Y/N, Enter = Yes):"))) {
                continue;
            }
        }
        installDir = rDir;
        gameExe = rExe;
    }

    printLine("");
    printLine(tr("Instalando FNAF Access Windows en:", "Installing FNAF Access Windows to:"));
    printLine(wideToUtf8(installDir));

    std::string errMsg;
    bool accessDenied = false;
    bool ok = extractPayloadToDir(installDir, gameExe, langCode, english, errMsg, accessDenied);

    while (!ok) {
        printLine("");
        printLine(tr("Error al instalar: ", "Installation error: ") + errMsg);
        if (accessDenied) {
            std::wstring fallbackDir = getLocalAppDataInstallDir();
            printLine(tr("Windows no permitió escribir en esa carpeta sin permisos de administrador.",
                         "Windows did not allow writing to that folder without administrator permissions."));
            printLine(tr("Opciones:", "Options:"));
            printLine(english
                ? ("1. Install to " + wideToUtf8(fallbackDir) + " (no admin required, linked to your game). [Enter]")
                : ("1. Instalar en " + wideToUtf8(fallbackDir) + " (sin administrador, ya vinculado al juego). [Enter]"));
            printLine(tr("2. Reintentar abriendo este instalador como Administrador.",
                         "2. Retry by launching this installer as Administrator."));
            printLine(tr("3. Salir.", "3. Exit."));
            std::printf("%s", english ? "Choose an option (1, 2 or 3): " : "Elige una opción (1, 2 o 3): ");
            std::fflush(stdout);
            std::wstring opt = trimPath(readLineUtf16());
            if (opt == L"2") {
                std::wstring selfExe = getSelfExePath();
                HINSTANCE res = ShellExecuteW(nullptr, L"runas", selfExe.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
                if (reinterpret_cast<intptr_t>(res) > 32) {
                    printLine(tr("Reiniciando como Administrador...", "Relaunching as Administrator..."));
                    return 0;
                }
                printLine(tr("No se pudo abrir como Administrador.", "Could not launch as Administrator."));
                return 1;
            }
            if (opt == L"3") {
                printLine(tr("Instalación cancelada.", "Installation cancelled."));
                return 1;
            }
            if (fallbackDir.empty()) {
                printLine(tr("No se pudo determinar la carpeta LOCALAPPDATA.",
                             "Could not determine the LOCALAPPDATA folder."));
                return 1;
            }
            installDir = fallbackDir;
            printLine(tr("Instalando en: ", "Installing to: ") + wideToUtf8(installDir));
            ok = extractPayloadToDir(installDir, gameExe, langCode, english, errMsg, accessDenied);
            if (!ok) {
                printLine(tr("Error en la carpeta alternativa: ", "Error in fallback folder: ") + errMsg);
                printLine(tr("Presiona Enter para salir.", "Press Enter to exit."));
                readLineUtf16();
                return 1;
            }
        } else {
            printLine(tr("Presiona Enter para salir.", "Press Enter to exit."));
            readLineUtf16();
            return 1;
        }
    }

    std::wstring installedExe = installDir + L"\\fnaf_access_win.exe";
    printLine("");
    printLine(tr("Instalación completada con éxito.", "Installation completed successfully."));
    printLine(tr("Archivos instalados en: ", "Files installed to: ") + wideToUtf8(installDir));
    printLine(tr("Ejecutable del mod: fnaf_access_win.exe", "Mod executable: fnaf_access_win.exe"));
    printLine(tr("No se modificó ningún archivo original del juego.",
                 "No original game files were modified."));
    printLine("");

    if (askYesNoDefaultYes(tr("¿Quieres crear un acceso directo en el Escritorio? (S/N, Enter = Sí):",
                              "Do you want to create a Desktop shortcut? (Y/N, Enter = Yes):"))) {
        if (createDesktopShortcut(installedExe, installDir)) {
            printLine(tr("Acceso directo creado en el Escritorio: FNAF Access Windows.",
                         "Desktop shortcut created: FNAF Access Windows."));
        } else {
            printLine(tr("No se pudo crear el acceso directo en el Escritorio.",
                         "Could not create Desktop shortcut."));
        }
    }

    std::wstring readmeName = english ? L"README_EN.txt" : L"LEEME.txt";
    std::wstring readmePath = installDir + L"\\" + readmeName;
    printLine(english ? "Opening README_EN.txt..." : "Abriendo LEEME.txt...");
    if (!openTextFile(readmePath, installDir)) {
        printLine(english
            ? ("Could not open README_EN.txt automatically. You can find it in: " + wideToUtf8(installDir))
            : ("No se pudo abrir LEEME.txt automáticamente. Puedes encontrarlo en: " + wideToUtf8(installDir)));
    }

    if (askYesNoDefaultYes(tr("¿Quieres abrir FNAF Access Windows ahora? (S/N, Enter = Sí):",
                              "Do you want to launch FNAF Access Windows now? (Y/N, Enter = Yes):"))) {
        if (!launchModExe(installedExe, installDir)) {
            printLine(tr("No se pudo iniciar fnaf_access_win.exe automáticamente. Puedes abrirlo desde la carpeta de instalación.",
                         "Could not launch fnaf_access_win.exe automatically. You can open it from the install folder."));
        }
    }

    printLine("");
    printLine(tr("Gracias por usar FNAF Access Windows.", "Thank you for using FNAF Access Windows."));
    printLine("Telegram: https://t.me/blindaudiogamer");
    printLine("PayPal: https://paypal.me/blindaudiogamer");
    printLine("Mercado Pago: https://link.mercadopago.com.ar/piatecno");
    printLine(tr("Presiona Enter para cerrar.", "Press Enter to close."));
    readLineUtf16();
    return 0;
}
