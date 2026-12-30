#include "clickteam_bridge.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <tlhelp32.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>

namespace fa {

namespace {

static std::wstring utf8ToWideLocal(const std::string& s) {
    if (s.empty()) return {};
    int needed = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    if (needed <= 0) return {};
    std::wstring out(static_cast<size_t>(needed), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), out.data(), needed);
    return out;
}

static uint32_t findProcessByName(const std::wstring& exeName) {
    if (exeName.empty()) return 0;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    uint32_t pid = 0;
    if (Process32FirstW(snap, &pe)) {
        do {
            if (_wcsicmp(pe.szExeFile, exeName.c_str()) == 0) {
                pid = static_cast<uint32_t>(pe.th32ProcessID);
                break;
            }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return pid;
}

struct Mf2WinSearchCtx {
    DWORD pid = 0;
};

static BOOL CALLBACK enumMf2WinCb(HWND hwnd, LPARAM lParam) {
    auto* ctx = reinterpret_cast<Mf2WinSearchCtx*>(lParam);
    if (!IsWindowVisible(hwnd)) return TRUE;
    wchar_t cls[64] = {};
    wchar_t title[256] = {};
    GetClassNameW(hwnd, cls, 64);
    if (_wcsicmp(cls, L"Mf2MainClassTh") != 0) return TRUE;
    GetWindowTextW(hwnd, title, 256);
    std::wstring lt(title);
    for (wchar_t& c : lt) c = static_cast<wchar_t>(towlower(c));
    if (lt.find(L"five nights") != std::wstring::npos || lt.find(L"freddy") != std::wstring::npos) {
        DWORD wpid = 0;
        GetWindowThreadProcessId(hwnd, &wpid);
        if (wpid != 0) {
            ctx->pid = wpid;
            return FALSE;
        }
    }
    return TRUE;
}

static std::wstring findExeNameForPid(uint32_t pid) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return {};
    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    std::wstring name;
    if (Process32FirstW(snap, &pe)) {
        do {
            if (static_cast<uint32_t>(pe.th32ProcessID) == pid) {
                name = pe.szExeFile;
                break;
            }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return name;
}

static uint32_t findFnafPid(const std::wstring& preferredExe, std::wstring& outMatchedExe) {
    outMatchedExe.clear();
    if (!preferredExe.empty()) {
        uint32_t pid = findProcessByName(preferredExe);
        if (pid != 0) {
            outMatchedExe = preferredExe;
            return pid;
        }
    }
    uint32_t steamPid = findProcessByName(L"FiveNightsatFreddys.exe");
    if (steamPid != 0) {
        outMatchedExe = L"FiveNightsatFreddys.exe";
        return steamPid;
    }
    Mf2WinSearchCtx ctx{};
    EnumWindows(enumMf2WinCb, reinterpret_cast<LPARAM>(&ctx));
    if (ctx.pid != 0) {
        outMatchedExe = findExeNameForPid(ctx.pid);
        return static_cast<uint32_t>(ctx.pid);
    }
    return 0;
}

struct EnumCtx {
    DWORD pid;
    HWND found;
    int bestArea;
};

static BOOL CALLBACK enumWindowsCb(HWND hwnd, LPARAM lParam) {
    auto* ctx = reinterpret_cast<EnumCtx*>(lParam);
    DWORD wpid = 0;
    GetWindowThreadProcessId(hwnd, &wpid);
    if (wpid != ctx->pid) return TRUE;
    if (!IsWindowVisible(hwnd)) return TRUE;
    wchar_t cls[64] = {};
    GetClassNameW(hwnd, cls, 64);
    // Ignore Direct3D proxy overlay window — it swallows WM_MOUSE* events.
    if (_wcsicmp(cls, L"D3DProxyWindow") == 0) return TRUE;
    RECT rc{};
    if (!GetClientRect(hwnd, &rc)) return TRUE;
    int area = (rc.right - rc.left) * (rc.bottom - rc.top);
    bool isMf2 = (_wcsicmp(cls, L"Mf2MainClassTh") == 0);
    int score = area + (isMf2 ? 100000000 : 0);
    if (score > ctx->bestArea) {
        ctx->bestArea = score;
        ctx->found = hwnd;
    }
    return TRUE;
}

struct PauseDlgSearchCtx {
    DWORD pid = 0;
    HWND found = nullptr;
};

static BOOL CALLBACK enumPauseDlgCb(HWND hwnd, LPARAM lParam) {
    auto* ctx = reinterpret_cast<PauseDlgSearchCtx*>(lParam);
    DWORD wpid = 0;
    GetWindowThreadProcessId(hwnd, &wpid);
    if (wpid != ctx->pid) return TRUE;
    wchar_t cls[32] = {};
    GetClassNameW(hwnd, cls, 32);
    if (_wcsicmp(cls, L"#32770") == 0) {
        ctx->found = hwnd;
        return FALSE;
    }
    return TRUE;
}

static bool isKnownFnafName(const std::string& s) {
    static const char* kKnown[] = {
        "viewing", "time of day", "power left", "power left 2", "power down",
        "usage meter", "left door", "right door", "door open left", "door open right",
        "light on left", "light on right", "control room view", "control room follow",
        "mute call", "blip", "fox progress", "night number", "night number 2",
        "bonnie", "chica", "freddy bear", "yellow bear", "you", "star 1", "star 2", "star 3",
        "got you left", "got you right", "ready to attack left", "ready to attack right",
        "freddy got in", "random for pic", "Active 26", "Active 2",
        "cam 1A", "cam 1B", "cam 1C", "cam 2A", "cam 2B", "cam 3 closet",
        "cam 4A", "cam 4B", "cam 5", "cam 6 kitchen", "cam 7 bathrooms",
        "freddy AI", "bonie AI", "chica AI", "foxy AI",
        "freddy left", "freddy right", "bonnie left", "bonnie right",
        "chica left", "chica right", "foxy left", "foxy right",
        "new game", "continue", "continue word", "6th night", "custom night", "option selected", "warning", "newspaper",
        "fan", "left button", "right button", "monitor", "static", "office", "freddy",
        "flip up", "flip down", "flip panel",
    };
    for (const char* k : kKnown) {
        if (s == k) return true;
    }
    return false;
}

static std::string sanitizeAscii(const char* buf, size_t maxChars) {
    std::string out;
    out.reserve(maxChars);
    for (size_t i = 0; i < maxChars && buf[i] != '\0'; ++i) {
        unsigned char c = static_cast<unsigned char>(buf[i]);
        if (c < 0x20 || c > 0x7E) return {};
        out.push_back(static_cast<char>(c));
    }
    return out;
}

static std::string wideToUtf8(const wchar_t* ws, size_t maxChars) {
    size_t len = 0;
    while (len < maxChars && ws[len] != L'\0') ++len;
    if (len == 0) return {};
    int needed = WideCharToMultiByte(CP_UTF8, 0, ws, static_cast<int>(len), nullptr, 0, nullptr, nullptr);
    if (needed <= 0) return {};
    std::string out(static_cast<size_t>(needed), '\0');
    WideCharToMultiByte(CP_UTF8, 0, ws, static_cast<int>(len), out.data(), needed, nullptr, nullptr);
    return out;
}

// Exact live-verified 1280x720 FNAF 1 camera map button centers.
static void cameraButtonLogicalPos(int camIdx, int& lx, int& ly) {
    static const int kCoords[11][2] = {
        { 983, 353 }, // 1A Show Stage
        { 963, 409 }, // 1B Dining Area
        { 931, 487 }, // 1C Pirate Cove
        { 983, 603 }, // 2A West Hall
        { 983, 643 }, // 2B West Hall Corner
        { 899, 585 }, // 3  Supply Closet
        { 1089, 604 }, // 4A East Hall
        { 1089, 644 }, // 4B East Hall Corner
        { 857, 436 }, // 5  Backstage
        { 1186, 568 }, // 6  Kitchen
        { 1172, 424 }, // 7  Restrooms
    };
    camIdx = std::clamp(camIdx, 0, 10);
    lx = kCoords[camIdx][0];
    ly = kCoords[camIdx][1];
}

} // namespace

ClickteamBridge::ClickteamBridge() = default;

ClickteamBridge::~ClickteamBridge() {
    detach();
}

void ClickteamBridge::setTargetExePath(const std::string& path) {
    size_t pos = path.find_last_of("\\/");
    targetExeName_ = (pos == std::string::npos) ? path : path.substr(pos + 1);
}

uint32_t ClickteamBridge::findModuleBase(uint32_t pid, const std::wstring& modName) const {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
    if (snap == INVALID_HANDLE_VALUE) return 0;
    MODULEENTRY32W me{};
    me.dwSize = sizeof(me);
    uint32_t base = 0;
    if (Module32FirstW(snap, &me)) {
        do {
            if (modName.empty() || _wcsicmp(me.szModule, modName.c_str()) == 0) {
                base = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(me.modBaseAddr));
                break;
            }
        } while (Module32NextW(snap, &me));
    }
    CloseHandle(snap);
    return base;
}

void* ClickteamBridge::findMainWindowForPid(uint32_t pid) const {
    EnumCtx ctx{ static_cast<DWORD>(pid), nullptr, 0 };
    EnumWindows(enumWindowsCb, reinterpret_cast<LPARAM>(&ctx));
    return ctx.found;
}

void ClickteamBridge::setLogPath(const std::string& path) {
    logPath_ = path;
    if (!logPath_.empty()) {
        initDebugLogUtf8(logPath_);
    }
}

void ClickteamBridge::logLine(const std::string& msg) const {
    if (logPath_.empty()) return;
    appendDebugLogLineUtf8(logPath_, msg, true);
}

bool ClickteamBridge::attach() {
    detach();
    std::wstring preferred = utf8ToWideLocal(targetExeName_);
    std::wstring matchedExe;
    uint32_t pid = findFnafPid(preferred, matchedExe);
    if (pid == 0) {
        logLine("attach: Win32 Clickteam FNAF not running");
        return false;
    }

    DWORD access = PROCESS_VM_READ | PROCESS_QUERY_INFORMATION | SYNCHRONIZE;
    HANDLE h = OpenProcess(access | 0x0800 /*PROCESS_SUSPEND_RESUME*/, FALSE, pid);
    if (!h) {
        DWORD err1 = GetLastError();
        h = OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION, FALSE, pid);
        if (!h) {
            DWORD err2 = GetLastError();
            char buf[160];
            std::snprintf(buf, sizeof(buf), "attach: OpenProcess failed pid=%u err1=%lu err2=%lu", pid, err1, err2);
            logLine(buf);
            return false;
        }
    }

    uint32_t base = findModuleBase(pid, matchedExe);
    if (base == 0) {
        DWORD err = GetLastError();
        char buf[160];
        std::snprintf(buf, sizeof(buf), "attach: findModuleBase failed pid=%u err=%lu", pid, err);
        logLine(buf);
        CloseHandle(h);
        return false;
    }

    procHandle_ = h;
    pid_ = pid;
    hasLastExitCode_ = false;
    lastExitCode_ = 0;
    modBase_ = base;
    rvaRunApp_ = kRvaRunApp;
    probedRunAppRva_ = false;
    hwnd_ = findMainWindowForPid(pid);
    oilNameOffset_ = static_cast<int>(kOilNameDefault);
    oilNameMode_ = 0;
    lastLoggedFrame_ = -1;
    loggedRValInfo_ = false;
    centeringActive_ = false;
    needInitialCenter_ = false;
    centeringDeadlineMs_ = 0;
    userMutedCall_ = false;
    pendingMuteCall_ = false;
    sawMuteVisWhilePending_ = false;
    muteRetries_ = 0;
    muteNextTryMs_ = 0;
    hasDesiredLight_ = false;
    desiredLightSide_ = 0;
    desiredLightOn_ = false;
    lightRetries_ = 0;
    lightCheckAtMs_ = 0;
    lastLoggedCallActive_ = false;
    mouseButtonDown_ = false;
    hasDesiredMonitor_ = false;
    desiredMonitorOpen_ = false;
    monitorRetries_ = 0;
    monitorCheckAtMs_ = 0;
    monitorCooldownUntilMs_ = 0;
    hasDesiredTitleOption_ = false;
    desiredTitleIntent_ = LaunchIntent::None;
    desiredTitleTarget_ = -1;
    titleStepAttempts_ = 0;
    titleKeyMovesSent_ = 0;
    titleStepNextMs_ = 0;
    pendingCustomNightStart_ = false;
    customStepAttempts_ = 0;
    customStepNextMs_ = 0;
    lastLoggedViewing_ = -1;
    lastLoggedClientW_ = 0;
    lastLoggedClientH_ = 0;
    lastLoggedIconic_ = -1;
    lastAppGaFlags_ = 0;
    lastRhMouseFlags_ = 0;
    lastRhMouseX_ = 0;
    lastRhMouseY_ = 0;
    lastRhRawX_ = 0;
    lastRhRawY_ = 0;
    lastCrfX_ = 800;
    lastClickEndMs_ = 0;
    lastClickDoneMs_ = 0;
    gameReady_ = false;
    readyCandidateMs_ = 0;
    wantFocusUntilMs_ = 0;
    nextFocusTryMs_ = 0;
    pausedAtMs_ = 0;
    nameCache_.clear();
    nameCacheAtMs_ = 0;
    RECT rc{};
    if (hwnd_) GetClientRect(static_cast<HWND>(hwnd_), &rc);
    char buf[224];
    std::snprintf(buf, sizeof(buf), "attach: OK pid=%u modBase=0x%08X hwnd=0x%p client=%ldx%ld",
                  pid_, modBase_, hwnd_, rc.right - rc.left, rc.bottom - rc.top);
    logLine(buf);
    return true;
}

void ClickteamBridge::detach() {
    if (paused_) {
        dismissNativePauseDialog();
    }
    paused_ = false;
    pendingNativePause_ = false;
    nextNativePauseTryMs_ = 0;
    inputQueue_.clear();
    if (procHandle_) {
        logLine("detach: closing process handle");
        CloseHandle(static_cast<HANDLE>(procHandle_));
        procHandle_ = nullptr;
    }
    pid_ = 0;
    modBase_ = 0;
    rvaRunApp_ = kRvaRunApp;
    probedRunAppRva_ = false;
    hwnd_ = nullptr;
    lastObjects_.clear();
    lastLoggedFrame_ = -1;
    loggedRValInfo_ = false;
    centeringActive_ = false;
    needInitialCenter_ = false;
    centeringDeadlineMs_ = 0;
    userMutedCall_ = false;
    pendingMuteCall_ = false;
    sawMuteVisWhilePending_ = false;
    muteRetries_ = 0;
    muteNextTryMs_ = 0;
    hasDesiredLight_ = false;
    desiredLightSide_ = 0;
    desiredLightOn_ = false;
    lightRetries_ = 0;
    lightCheckAtMs_ = 0;
    lastLoggedCallActive_ = false;
    mouseButtonDown_ = false;
    hasDesiredMonitor_ = false;
    desiredMonitorOpen_ = false;
    monitorRetries_ = 0;
    monitorCheckAtMs_ = 0;
    monitorCooldownUntilMs_ = 0;
    hasDesiredTitleOption_ = false;
    desiredTitleIntent_ = LaunchIntent::None;
    desiredTitleTarget_ = -1;
    titleStepAttempts_ = 0;
    titleKeyMovesSent_ = 0;
    titleStepNextMs_ = 0;
    pendingCustomNightStart_ = false;
    customStepAttempts_ = 0;
    customStepNextMs_ = 0;
    lastLoggedViewing_ = -1;
    lastLoggedClientW_ = 0;
    lastLoggedClientH_ = 0;
    lastLoggedIconic_ = -1;
    lastAppGaFlags_ = 0;
    lastRhMouseFlags_ = 0;
    lastRhMouseX_ = 0;
    lastRhMouseY_ = 0;
    lastRhRawX_ = 0;
    lastRhRawY_ = 0;
    lastCrfX_ = 800;
    lastClickEndMs_ = 0;
    lastClickDoneMs_ = 0;
    gameReady_ = false;
    readyCandidateMs_ = 0;
    wantFocusUntilMs_ = 0;
    nextFocusTryMs_ = 0;
    pausedAtMs_ = 0;
    nameCache_.clear();
    nameCacheAtMs_ = 0;
}

bool ClickteamBridge::readMem(uint32_t addr, void* dst, size_t size) const {
    if (!procHandle_ || addr < 0x10000) return false;
    SIZE_T got = 0;
    return ReadProcessMemory(
        static_cast<HANDLE>(procHandle_),
        reinterpret_cast<LPCVOID>(static_cast<uintptr_t>(addr)),
        dst, size, &got) && got == size;
}

std::string ClickteamBridge::readOilName(uint32_t oilAddr) const {
    if (oilNameOffset_ < 0 || oilAddr < 0x10000) return {};
    if (oilNameMode_ == 2) {
        char abuf[48] = {};
        if (!readMem(oilAddr + static_cast<uint32_t>(oilNameOffset_), abuf, sizeof(abuf) - 1)) return {};
        abuf[47] = '\0';
        return sanitizeAscii(abuf, 47);
    }
    wchar_t wbuf[40] = {};
    if (oilNameMode_ == 1) {
        uint32_t strPtr = 0;
        if (!readVal(oilAddr + static_cast<uint32_t>(oilNameOffset_), strPtr) || strPtr < 0x10000) return {};
        if (!readMem(strPtr, wbuf, sizeof(wbuf) - sizeof(wchar_t))) return {};
    } else {
        if (!readMem(oilAddr + static_cast<uint32_t>(oilNameOffset_), wbuf, sizeof(wbuf) - sizeof(wchar_t))) return {};
    }
    wbuf[39] = L'\0';
    return wideToUtf8(wbuf, 39);
}

int32_t ClickteamBridge::readAltValAt(uint32_t pObj, uint32_t index, int& outUsedOff) const {
    outUsedOff = -1;
    // Live-verified CTF2.5 Unicode layout on FiveNightsatFreddys.exe:
    //   pObj + 0x242 -> uint32_t rvValuesPtr
    //   pObj + 0x246 -> uint32_t rvCount (26)
    //   rvValues[i]  -> stride 0x10: int32_t m_type (+0x00), int32_t/double value (+0x08), NOT inverted.
    uint32_t rvPtr = 0;
    uint32_t rvCnt = 0;
    if (readVal(pObj + kHoRvValuesPtr, rvPtr) && readVal(pObj + kHoRvCount, rvCnt) &&
        rvPtr >= 0x10000 && rvCnt > index && rvCnt <= 64) {
        uint32_t elemAddr = rvPtr + index * kCValueStride;
        int32_t mType = -1;
        if (readVal(elemAddr, mType)) {
            if (mType == 0) {
                int32_t v = 0;
                if (readVal(elemAddr + 0x08, v)) {
                    outUsedOff = static_cast<int>(kHoRvValuesPtr);
                    return v;
                }
            } else if (mType == 2) {
                double dv = 0.0;
                if (readVal(elemAddr + 0x08, dv)) {
                    outUsedOff = static_cast<int>(kHoRvValuesPtr);
                    return static_cast<int32_t>(dv);
                }
            }
        }
    }
    return -1;
}

int32_t ClickteamBridge::readFirstAltVal(uint32_t pObj, int& outUsedOff) const {
    return readAltValAt(pObj, 0, outUsedOff);
}

bool ClickteamBridge::autoProbeOilNameOffset(uint32_t /*rhPtr*/, int32_t maxObj, uint32_t objListPtr) {
    if (maxObj <= 0 || maxObj > 4096 || objListPtr < 0x10000) return false;
    int bestOff = -1;
    int bestMode = 0;
    int bestHits = 0;

    std::vector<uint32_t> oils;
    oils.reserve(180);
    for (int32_t i = 0; i < maxObj && oils.size() < 180; ++i) {
        uint32_t pObj = 0;
        if (!readVal(objListPtr + static_cast<uint32_t>(i * 8), pObj) || pObj < 0x10000) continue;
        uint32_t oil = 0;
        if (!readVal(pObj + kHoOiList, oil) || oil < 0x10000) continue;
        oils.push_back(oil);
    }
    if (oils.empty()) return false;

    for (int mode = 0; mode < 3; ++mode) {
        for (int off = 0x10; off <= 0xC0; off += 2) {
            int hits = 0;
            for (uint32_t oil : oils) {
                std::string s;
                if (mode == 2) {
                    char abuf[40] = {};
                    if (!readMem(oil + static_cast<uint32_t>(off), abuf, sizeof(abuf) - 1)) continue;
                    abuf[39] = '\0';
                    s = sanitizeAscii(abuf, 39);
                } else if (mode == 1) {
                    wchar_t wbuf[36] = {};
                    uint32_t sp = 0;
                    if (!readVal(oil + static_cast<uint32_t>(off), sp) || sp < 0x10000) continue;
                    if (!readMem(sp, wbuf, sizeof(wbuf) - sizeof(wchar_t))) continue;
                    wbuf[35] = L'\0';
                    s = wideToUtf8(wbuf, 35);
                } else {
                    wchar_t wbuf[36] = {};
                    if (!readMem(oil + static_cast<uint32_t>(off), wbuf, sizeof(wbuf) - sizeof(wchar_t))) continue;
                    wbuf[35] = L'\0';
                    s = wideToUtf8(wbuf, 35);
                }
                if (isKnownFnafName(s)) hits++;
            }
            if (hits > bestHits) {
                bestHits = hits;
                bestOff = off;
                bestMode = mode;
            }
        }
    }

    int threshold = (oils.size() <= 20) ? 1 : 2;
    if (bestHits >= threshold) {
        nameCache_.clear();
        oilNameOffset_ = bestOff;
        oilNameMode_ = bestMode;
        std::string sample;
        int shown = 0;
        for (uint32_t oil : oils) {
            std::string nm = readOilName(oil);
            if (!nm.empty() && sample.find(nm) == std::string::npos) {
                if (!sample.empty()) sample += ", ";
                sample += nm;
                if (++shown >= 8) break;
            }
        }
        char buf[384];
        std::snprintf(buf, sizeof(buf),
                      "autoProbeOilNameOffset: OK off=0x%X mode=%d hits=%d oils=%zu sample=[%s]",
                      oilNameOffset_, oilNameMode_, bestHits, oils.size(), sample.c_str());
        logLine(buf);
        return true;
    }
    return false;
}

void ClickteamBridge::collectObjects(uint32_t rhPtr, std::unordered_map<std::string, ObjInfo>& outMap) {
    outMap.clear();
    int32_t maxObj = 0;
    uint32_t objListPtr = 0;
    if (!readVal(rhPtr + kRhMaxObjects, maxObj)) return;
    if (!readVal(rhPtr + kRhObjList, objListPtr)) return;
    if (maxObj <= 0 || maxObj > 4096 || objListPtr < 0x10000) return;

    if (oilNameOffset_ < 0) {
        autoProbeOilNameOffset(rhPtr, maxObj, objListPtr);
    }
    if (oilNameOffset_ < 0) return;

    // Refresh cached OI names once a second in case an OI table was read mid-load.
    if (lastTickMs_ - nameCacheAtMs_ > 1000) {
        nameCache_.clear();
        nameCacheAtMs_ = lastTickMs_;
    }

    std::vector<uint32_t> list(static_cast<size_t>(maxObj) * 2, 0);
    bool listOk = readMem(objListPtr, list.data(), list.size() * sizeof(uint32_t));

    // One block ReadProcessMemory per object covers every header/counter/rVal pointer field (~8x faster).
    static constexpr uint32_t kObjBlock = kHoRvCount + 4;
    uint8_t block[kObjBlock];

    for (int32_t i = 0; i < maxObj; ++i) {
        uint32_t pObj = listOk ? list[static_cast<size_t>(i) * 2] : 0;
        if (!listOk && !readVal(objListPtr + static_cast<uint32_t>(i * 8), pObj)) continue;
        if (pObj < 0x10000) continue;

        bool blockOk = readMem(pObj, block, sizeof(block));
        auto field = [&](uint32_t off, auto& out) -> bool {
            if (blockOk && off + sizeof(out) <= sizeof(block)) {
                std::memcpy(&out, block + off, sizeof(out));
                return true;
            }
            return readVal(pObj + off, out);
        };

        uint32_t oil = 0;
        if (!field(kHoOiList, oil) || oil < 0x10000) continue;

        std::string nm;
        auto cached = nameCache_.find(oil);
        if (cached != nameCache_.end()) {
            nm = cached->second;
        } else {
            nm = readOilName(oil);
            if (!nm.empty()) nameCache_[oil] = nm;
        }
        if (nm.empty()) continue;

        ObjInfo info;
        info.addr = pObj;
        info.name = nm;
        field(kHoType, info.type);
        field(kHoX, info.x);
        field(kHoY, info.y);
        field(kHoImgXSpot, info.xSpot);
        field(kHoImgYSpot, info.ySpot);
        field(kHoImgWidth, info.width);
        field(kHoImgHeight, info.height);

        uint32_t rSprOff = 0;
        if (field(kHoRSprOff, rSprOff) && rSprOff > 0 && rSprOff < 0x800) {
            uint8_t flags = 0;
            if (field(rSprOff + kRsFlags, flags)) {
                info.visible = (flags & 0x05) == 0;
            }
        }

        if (info.type == 7) {
            int32_t vtype = 0;
            if (field(kCounterType, vtype)) {
                if (vtype == 0) {
                    int32_t raw = 0;
                    if (field(kCounterValue, raw)) {
                        // Live-verified: FNAF 1 Steam stores int32 counters bitwise-NOT obfuscated.
                        info.counterVal = ~raw;
                    }
                } else if (vtype == 2) {
                    double dv = 0.0;
                    if (field(kCounterValue, dv)) {
                        info.counterVal = static_cast<int32_t>(dv);
                    }
                }
            }
        } else if (info.type == 2) {
            int usedOff = -1;
            info.altVal0 = readFirstAltVal(pObj, usedOff);
            if (!loggedRValInfo_ && usedOff >= 0 && (nm == "left door" || nm == "right door")) {
                loggedRValInfo_ = true;
                char rbuf[160];
                std::snprintf(rbuf, sizeof(rbuf),
                              "rVal probe: obj='%s' usedOff=0x%X altVal0=%d",
                              nm.c_str(), usedOff, info.altVal0);
                logLine(rbuf);
            }
        }

        outMap[nm] = info;
    }
}

bool ClickteamBridge::validateRunAppPtr(uint32_t pApp, int32_t& outFrame) const {
    outFrame = -1;
    if (pApp < 0x10000) return false;
    int32_t curFrame = -1;
    if (!readVal(pApp + kAppCurFrame, curFrame) || curFrame < 0 || curFrame > 20) return false;
    uint32_t hMainVal = 0;
    if (!readVal(pApp + kAppMainWin, hMainVal) || hMainVal == 0) return false;
    HWND candidate = reinterpret_cast<HWND>(static_cast<uintptr_t>(hMainVal));
    if (!IsWindow(candidate)) return false;
    DWORD wpid = 0;
    GetWindowThreadProcessId(candidate, &wpid);
    if (wpid != pid_) return false;
    uint32_t pFrame = 0, rhPtr = 0;
    if (!readVal(pApp + kAppFramePtr, pFrame) || pFrame < 0x10000) return false;
    if (!readVal(pFrame + kFrameRunHdr, rhPtr) || rhPtr < 0x10000) return false;
    int32_t maxObj = 0;
    uint32_t objListPtr = 0;
    if (!readVal(rhPtr + kRhMaxObjects, maxObj) || maxObj < 1 || maxObj > 4096) return false;
    if (!readVal(rhPtr + kRhObjList, objListPtr) || objListPtr < 0x10000) return false;
    outFrame = curFrame;
    return true;
}

bool ClickteamBridge::autoProbeRunAppRva() {
    if (!procHandle_ || modBase_ < 0x10000) return false;
    uint8_t hdr[2048] = {};
    if (!readMem(modBase_, hdr, sizeof(hdr))) return false;
    uint16_t mz = 0;
    std::memcpy(&mz, hdr, 2);
    if (mz != 0x5A4D) return false;
    uint32_t eLfanew = 0;
    std::memcpy(&eLfanew, hdr + 0x3C, 4);
    if (eLfanew + 24 > sizeof(hdr)) return false;
    uint16_t numSec = 0, sizeOpt = 0;
    std::memcpy(&numSec, hdr + eLfanew + 6, 2);
    std::memcpy(&sizeOpt, hdr + eLfanew + 20, 2);

    uint32_t dataRva = 0, dataSize = 0;
    size_t secOff = static_cast<size_t>(eLfanew) + 24 + sizeOpt;
    for (uint16_t i = 0; i < numSec && secOff + 40 <= sizeof(hdr); ++i, secOff += 40) {
        char nm[9] = {};
        std::memcpy(nm, hdr + secOff, 8);
        if (std::strcmp(nm, ".data") == 0) {
            std::memcpy(&dataSize, hdr + secOff + 8, 4);
            std::memcpy(&dataRva, hdr + secOff + 12, 4);
            break;
        }
    }
    if (dataRva == 0 || dataSize == 0 || dataSize > 4u * 1024u * 1024u) {
        if (hwnd_) probedRunAppRva_ = true;
        return false;
    }
    std::vector<uint8_t> dbuf(dataSize);
    if (!readMem(modBase_ + dataRva, dbuf.data(), dbuf.size())) {
        if (hwnd_) probedRunAppRva_ = true;
        return false;
    }
    for (size_t off = 0; off + 4 <= dbuf.size(); off += 4) {
        uint32_t pApp = 0;
        std::memcpy(&pApp, dbuf.data() + off, 4);
        int32_t foundFrame = -1;
        if (validateRunAppPtr(pApp, foundFrame)) {
            rvaRunApp_ = dataRva + static_cast<uint32_t>(off);
            probedRunAppRva_ = true;
            char buf[160];
            std::snprintf(buf, sizeof(buf),
                          "autoProbeRunAppRva: OK rva=0x%X pApp=0x%08X frame=%d",
                          rvaRunApp_, pApp, foundFrame);
            logLine(buf);
            return true;
        }
    }
    if (hwnd_) probedRunAppRva_ = true;
    return false;
}

bool ClickteamBridge::readSnapshot(NightSnapshot& out, int64_t nowMs) {
    lastTickMs_ = nowMs;
    if (!procHandle_) {
        if (!attach()) return false;
    }
    if (!hwnd_ || !IsWindow(static_cast<HWND>(hwnd_))) {
        hwnd_ = findMainWindowForPid(pid_);
    }

    DWORD exitCode = 0;
    BOOL exitOk = GetExitCodeProcess(static_cast<HANDLE>(procHandle_), &exitCode);
    if (!exitOk || exitCode != STILL_ACTIVE) {
        hasLastExitCode_ = (exitOk != FALSE);
        lastExitCode_ = exitOk ? static_cast<uint32_t>(exitCode) : 0xFFFFFFFFu;
        char ebuf[160];
        std::snprintf(ebuf, sizeof(ebuf),
                      "readSnapshot: target process exited pid=%u exitCode=0x%08lX ok=%d",
                      pid_, static_cast<unsigned long>(exitCode), exitOk ? 1 : 0);
        logLine(ebuf);
        detach();
        return false;
    }

    uint32_t pApp = 0;
    int32_t validatedFrame = -1;
    bool pAppOk = readVal(modBase_ + rvaRunApp_, pApp) && validateRunAppPtr(pApp, validatedFrame);
    if (!pAppOk && !probedRunAppRva_) {
        if (autoProbeRunAppRva()) {
            pAppOk = readVal(modBase_ + rvaRunApp_, pApp) && (pApp >= 0x10000);
        }
    }
    if (pApp < 0x10000) return false;
    readVal(pApp + kAppGaFlags, lastAppGaFlags_);

    // Prefer Clickteam's real frame/main window (CRunApp+0x1d0) over D3DProxyWindow.
    uint32_t hMainVal = 0;
    if (readVal(pApp + kAppMainWin, hMainVal) && hMainVal != 0) {
        HWND candidate = reinterpret_cast<HWND>(static_cast<uintptr_t>(hMainVal));
        if (IsWindow(candidate) && candidate != static_cast<HWND>(hwnd_)) {
            hwnd_ = candidate;
            char hbuf[128];
            std::snprintf(hbuf, sizeof(hbuf), "readSnapshot: using CRunApp+0x1d0 hwnd=0x%p", hwnd_);
            logLine(hbuf);
        }
    }
    if (!hwnd_ || !IsWindow(static_cast<HWND>(hwnd_))) {
        hwnd_ = findMainWindowForPid(pid_);
    }

    int32_t curFrame = -1;
    if (!readVal(pApp + kAppCurFrame, curFrame) || curFrame < 0 || curFrame > 32) return false;

    if (curFrame != lastLoggedFrame_) {
        lastLoggedFrame_ = curFrame;
        userMutedCall_ = false;
        pendingMuteCall_ = false;
        sawMuteVisWhilePending_ = false;
        muteRetries_ = 0;
        muteNextTryMs_ = 0;
        hasDesiredLight_ = false;
        desiredLightSide_ = 0;
        desiredLightOn_ = false;
        lightRetries_ = 0;
        lightCheckAtMs_ = 0;
        lastLoggedCallActive_ = false;
        hasDesiredMonitor_ = false;
        desiredMonitorOpen_ = false;
        monitorRetries_ = 0;
        monitorCheckAtMs_ = 0;
        monitorCooldownUntilMs_ = 0;
        hasDesiredTitleOption_ = false;
        desiredTitleIntent_ = LaunchIntent::None;
        desiredTitleTarget_ = -1;
        titleStepAttempts_ = 0;
        titleKeyMovesSent_ = 0;
        titleStepNextMs_ = 0;
        lastLoggedViewing_ = -1;
        centeringActive_ = false;
        needInitialCenter_ = false;
        centeringDeadlineMs_ = 0;
        nameCache_.clear();
        cancelPendingQueue();
        if (curFrame == 2 || curFrame == 7 || curFrame == 3) {
            postMouseEvent(640, kSafePanY, 0);
        }
        if (curFrame == 3) {
            needInitialCenter_ = true;
            lastCrfX_ = 800;
            int keepNight = lastGood_.nightNumber;
            int keepStars = lastGood_.starsCount;
            lastGood_ = NightSnapshot{};
            lastGood_.nightNumber = keepNight;
            lastGood_.starsCount = keepStars;
            lastGood_.frame = 3;
        }
        char fbuf[160];
        std::snprintf(fbuf, sizeof(fbuf), "frame change: frame=%d pApp=0x%08X hwnd=0x%p mapped=%zu",
                      curFrame, pApp, hwnd_, lastObjects_.size());
        logLine(fbuf);
    }

    if (hwnd_ && IsWindow(static_cast<HWND>(hwnd_))) {
        HWND hw = static_cast<HWND>(hwnd_);
        int iconic = IsIconic(static_cast<HWND>(topWindow())) ? 1 : 0;
        if (iconic != lastLoggedIconic_) {
            lastLoggedIconic_ = iconic;
            char ibuf[128];
            std::snprintf(ibuf, sizeof(ibuf), "window iconic changed: iconic=%d fgSamePid=%d",
                          iconic, isGameProcessForeground() ? 1 : 0);
            logLine(ibuf);
        }
        RECT crc{};
        if (GetClientRect(hw, &crc)) {
            int cw = crc.right - crc.left;
            int ch = crc.bottom - crc.top;
            if (cw != lastLoggedClientW_ || ch != lastLoggedClientH_) {
                lastLoggedClientW_ = cw;
                lastLoggedClientH_ = ch;
                RECT wrc{};
                GetWindowRect(hw, &wrc);
                POINT tl{ 0, 0 };
                ClientToScreen(hw, &tl);
                int fg = isGameProcessForeground() ? 1 : 0;
                char rbuf[224];
                std::snprintf(rbuf, sizeof(rbuf),
                              "client rect changed: %dx%d win=%ldx%ld tl=(%ld,%ld) fg=%d scaleFlags=(0x%02X,0x%02X)",
                              cw, ch, wrc.right - wrc.left, wrc.bottom - wrc.top,
                              tl.x, tl.y, fg,
                              static_cast<unsigned>(lastAppGaFlags_),
                              static_cast<unsigned>(lastRhMouseFlags_));
                logLine(rbuf);
            }
        }
    }

    out = lastGood_;
    out.frame = curFrame;

    uint32_t pFrame = 0;
    uint32_t rhPtr = 0;
    if (!readVal(pApp + kAppFramePtr, pFrame) || pFrame < 0x10000) {
        lastGood_ = out;
        return true;
    }
    if (!readVal(pFrame + kFrameRunHdr, rhPtr) || rhPtr < 0x10000) {
        lastGood_ = out;
        return true;
    }

    // Auto-heal: if Clickteam entered its native #32770 pause dialog unexpectedly while FNAF Access is unpaused,
    // dismiss it automatically so gameplay never freezes silently.
    if (!paused_) {
        int32_t rhPauseCount = 0;
        if (readVal(rhPtr + kRhPauseCount, rhPauseCount) && rhPauseCount > 0) {
            char abuf[160];
            std::snprintf(abuf, sizeof(abuf),
                          "readSnapshot: unexpected native pause while unpaused (rhPauseCount=%d) — auto-resuming",
                          rhPauseCount);
            logLine(abuf);
            dismissNativePauseDialog();
        }
    }

    readVal(rhPtr + kRhMouseFlags, lastRhMouseFlags_);
    readVal(rhPtr + kRhMouseX, lastRhMouseX_);
    readVal(rhPtr + kRhMouseY, lastRhMouseY_);
    readVal(rhPtr + kRhRawMouseX, lastRhRawX_);
    readVal(rhPtr + kRhRawMouseY, lastRhRawY_);

    uint8_t rhFlags = 0;
    readVal(rhPtr + kRhFlagsByte, rhFlags);
    if (rhFlags & 1) {
        readVal(rhPtr + kRhXMin, lastScrollX_);
    } else {
        readVal(rhPtr + kRhDisplayX, lastScrollX_);
    }

    collectObjects(rhPtr, lastObjects_);
    if (lastObjects_.empty()) {
        oilNameOffset_ = -1;
        collectObjects(rhPtr, lastObjects_);
    }

    auto getCounter = [&](const char* nm, int defVal) -> int {
        auto it = lastObjects_.find(nm);
        if (it == lastObjects_.end()) return defVal;
        return it->second.counterVal;
    };
    auto isVis = [&](const char* nm) -> bool {
        auto it = lastObjects_.find(nm);
        if (it == lastObjects_.end()) return false;
        return it->second.visible;
    };

    if (curFrame == 1) {
        out.starsCount = (isVis("star 1") ? 1 : 0) + (isVis("star 2") ? 1 : 0) + (isVis("star 3") ? 1 : 0);
        if (hasDesiredTitleOption_ && nowMs >= titleStepNextMs_) {
            int curOpt = getCounter("option selected", -1);
            titleStepAttempts_++;
            char tbuf[192];
            std::snprintf(tbuf, sizeof(tbuf),
                          "titleOption step: intent=%d target=%d curOpt=%d attempt=%d",
                          static_cast<int>(desiredTitleIntent_), desiredTitleTarget_,
                          curOpt, titleStepAttempts_);
            logLine(tbuf);

            auto targetY = [](LaunchIntent intent) -> int {
                switch (intent) {
                case LaunchIntent::NewGame:     return 420;
                case LaunchIntent::Continue:    return 492;
                case LaunchIntent::SixthNight:  return 571;
                case LaunchIntent::CustomNight: return 639;
                default:                        return 492;
                }
            };

            if (titleStepAttempts_ > 18) {
                logLine("titleOption aborted: max attempts reached");
                hasDesiredTitleOption_ = false;
            } else if (curOpt < 0) {
                if (titleStepAttempts_ < 10) {
                    titleStepNextMs_ = nowMs + 120;
                } else {
                    ensureGameForeground();
                    int ly = targetY(desiredTitleIntent_);
                    int64_t baseMs = std::max<int64_t>(lastTickMs_, lastClickEndMs_ + 40);
                    inputQueue_.push_back(PendingInput{ 225, ly, 0, baseMs });
                    queueClick(225, ly, 60);
                    titleStepNextMs_ = nowMs + 400;
                }
            } else if (curOpt < desiredTitleTarget_) {
                ensureGameForeground();
                if (titleKeyMovesSent_ < 4) {
                    queueKeyTap(VK_DOWN, 0);
                    titleKeyMovesSent_++;
                } else {
                    int ly = targetY(desiredTitleIntent_);
                    int64_t baseMs = lastTickMs_;
                    inputQueue_.push_back(PendingInput{ 195, ly, 0, baseMs });
                    inputQueue_.push_back(PendingInput{ 235, ly, 0, baseMs + 30 });
                    inputQueue_.push_back(PendingInput{ 275, ly, 0, baseMs + 60 });
                    inputQueue_.push_back(PendingInput{ 315, ly, 0, baseMs + 90 });
                }
                titleStepNextMs_ = nowMs + 160;
            } else if (curOpt > desiredTitleTarget_) {
                ensureGameForeground();
                if (titleKeyMovesSent_ < 4) {
                    queueKeyTap(VK_UP, 0);
                    titleKeyMovesSent_++;
                } else {
                    int ly = targetY(desiredTitleIntent_);
                    int64_t baseMs = lastTickMs_;
                    inputQueue_.push_back(PendingInput{ 195, ly, 0, baseMs });
                    inputQueue_.push_back(PendingInput{ 235, ly, 0, baseMs + 30 });
                    inputQueue_.push_back(PendingInput{ 275, ly, 0, baseMs + 60 });
                    inputQueue_.push_back(PendingInput{ 315, ly, 0, baseMs + 90 });
                }
                titleStepNextMs_ = nowMs + 160;
            } else {
                // Verified match: only send Enter when "option selected" equals desiredTitleTarget_.
                ensureGameForeground();
                queueKeyTap(VK_RETURN, 0);
                titleStepNextMs_ = nowMs + 450;
            }
        }
    } else if (curFrame == 2) {
        out.nightNumber = getCounter("night number", out.nightNumber);
    } else if (curFrame == 3) {
        out.nightNumber = getCounter("night number", out.nightNumber);
        out.viewing = getCounter("viewing", 0);
        if (out.viewing != lastLoggedViewing_) {
            char vbuf[128];
            std::snprintf(vbuf, sizeof(vbuf), "viewing transition: %d -> %d", lastLoggedViewing_, out.viewing);
            logLine(vbuf);
            lastLoggedViewing_ = out.viewing;
        }
        out.hour = getCounter("time of day", 0);
        out.powerPercent = getCounter("power left 2", out.powerPercent);
        out.usageBars = std::clamp(getCounter("usage meter", 1), 1, 5);
        out.powerDown = getCounter("power down", 0) == 1;
        if (!gameReady_) {
            // Game window is away or settling: postpone pending retry judgements until it is ready.
            monitorCheckAtMs_ = std::max<int64_t>(monitorCheckAtMs_, nowMs + 850);
            lightCheckAtMs_ = std::max<int64_t>(lightCheckAtMs_, nowMs + 300);
        }
        if (hasDesiredMonitor_) {
            bool reached = (desiredMonitorOpen_ && out.viewing > 0) ||
                           (!desiredMonitorOpen_ && out.viewing == 0);
            if (reached) {
                char mbuf[128];
                std::snprintf(mbuf, sizeof(mbuf), "monitor target reached: open=%d viewing=%d",
                              desiredMonitorOpen_ ? 1 : 0, out.viewing);
                logLine(mbuf);
                hasDesiredMonitor_ = false;
                monitorRetries_ = 0;
                monitorCooldownUntilMs_ = nowMs + 220;
            } else if (out.powerDown) {
                hasDesiredMonitor_ = false;
                monitorRetries_ = 0;
            } else if (nowMs >= monitorCheckAtMs_) {
                int putDown = getCounter("put down", -1);
                int flipIt = getCounter("flip it", -1);
                HWND hw = static_cast<HWND>(hwnd_);
                int cw = 0, ch = 0, fg = 0;
                POINT cur{};
                if (hw && IsWindow(hw)) {
                    RECT crc{};
                    if (GetClientRect(hw, &crc)) {
                        cw = crc.right - crc.left;
                        ch = crc.bottom - crc.top;
                    }
                    fg = isGameProcessForeground() ? 1 : 0;
                }
                GetCursorPos(&cur);
                if (monitorRetries_ < 2) {
                    monitorRetries_++;
                    cancelPendingQueue();
                    scheduleMonitorSweep(nowMs, 150);
                    monitorCheckAtMs_ = nowMs + 900;
                    char mbuf[288];
                    std::snprintf(mbuf, sizeof(mbuf),
                                  "monitor retry #%d targetOpen=%d curViewing=%d putDown=%d flipIt=%d client=%dx%d fg=%d gameMouse=(%d,%d) raw=(%d,%d) cur=(%ld,%ld)",
                                  monitorRetries_, desiredMonitorOpen_ ? 1 : 0, out.viewing, putDown, flipIt,
                                  cw, ch, fg, lastRhMouseX_, lastRhMouseY_, lastRhRawX_, lastRhRawY_, cur.x, cur.y);
                    logLine(mbuf);
                } else {
                    char mbuf[288];
                    std::snprintf(mbuf, sizeof(mbuf),
                                  "monitor retry exhausted targetOpen=%d curViewing=%d putDown=%d flipIt=%d client=%dx%d fg=%d gameMouse=(%d,%d) raw=(%d,%d) cur=(%ld,%ld)",
                                  desiredMonitorOpen_ ? 1 : 0, out.viewing, putDown, flipIt,
                                  cw, ch, fg, lastRhMouseX_, lastRhMouseY_, lastRhRawX_, lastRhRawY_, cur.x, cur.y);
                    logLine(mbuf);
                    hasDesiredMonitor_ = false;
                }
            }
        }
        out.foxProgress = getCounter("fox progress", 0);
        out.controlRoomView = getCounter("control room view", 0);
        out.blip = getCounter("blip", 0) == 1;
        out.goldenFreddyOffice = isVis("yellow bear");
        auto itYB = lastObjects_.find("yellow bear");
        out.goldenPoster2B = (itYB != lastObjects_.end() && itYB->second.altVal0 >= 1);
        auto itRandPic = lastObjects_.find("random for pic");
        out.posterDifferent2B = (!out.goldenPoster2B &&
                                 itRandPic != lastObjects_.end() &&
                                 itRandPic->second.counterVal <= 1);
        auto itBonnie = lastObjects_.find("bonnie");
        auto itGotLeft = lastObjects_.find("got you left");
        out.leftResponsive = !(itBonnie != lastObjects_.end() &&
                               itGotLeft != lastObjects_.end() &&
                               isAnimatronicAtJamMarker(itBonnie->second.x, itBonnie->second.y,
                                                        itGotLeft->second.x, itGotLeft->second.y));
        auto itChica = lastObjects_.find("chica");
        auto itGotRight = lastObjects_.find("got you right");
        out.rightResponsive = !(itChica != lastObjects_.end() &&
                                itGotRight != lastObjects_.end() &&
                                isAnimatronicAtJamMarker(itChica->second.x, itChica->second.y,
                                                         itGotRight->second.x, itGotRight->second.y));
        if (itChica != lastObjects_.end() && itChica->second.addr >= 0x10000) {
            int unusedOff = -1;
            int32_t bangVal = readAltValAt(itChica->second.addr, 15, unusedOff);
            if (bangVal >= 0 && bangVal <= 1000) {
                out.foxyBangCount = std::max(lastGood_.foxyBangCount, static_cast<int>(bangVal));
            }
        }
        auto itMute = lastObjects_.find("mute call");
        bool muteExists = (itMute != lastObjects_.end());
        bool muteVis = muteExists && itMute->second.visible;
        int32_t muteAlt0 = muteExists ? itMute->second.altVal0 : -1;
        // In FNAF 1: Event_362..366 sets altVal0=1 (hidden), Event_380 shows button at 20s,
        // Event_379 (click) and Event_378 (40s timeout) hide it and set altVal0=2.
        bool mutePresent = muteExists && (muteVis || muteAlt0 == 1);
        if (pendingMuteCall_) {
            if (!muteExists || muteAlt0 == 2 || (sawMuteVisWhilePending_ && !muteVis)) {
                userMutedCall_ = true;
                pendingMuteCall_ = false;
                sawMuteVisWhilePending_ = false;
                muteRetries_ = 0;
                char cbuf[160];
                std::snprintf(cbuf, sizeof(cbuf),
                              "mute call confirmed: exists=%d vis=%d alt0=%d",
                              muteExists ? 1 : 0, muteVis ? 1 : 0, muteAlt0);
                logLine(cbuf);
            } else if (muteVis) {
                sawMuteVisWhilePending_ = true;
                if (nowMs >= muteNextTryMs_ && muteRetries_ < 4 && !mouseButtonDown_ && !out.powerDown) {
                    muteRetries_++;
                    muteNextTryMs_ = nowMs + 450;
                    queueClick(87, 37, 0);
                    inputQueue_.push_back(PendingInput{ 640, kSafePanY, 0, lastClickEndMs_ + 30 });
                    char cbuf[160];
                    std::snprintf(cbuf, sizeof(cbuf),
                                  "mute call retry #%d click=(87,37) alt0=%d",
                                  muteRetries_, muteAlt0);
                    logLine(cbuf);
                }
            }
        }
        out.callActive = mutePresent && !userMutedCall_;
        out.callMuteReady = muteVis && !userMutedCall_;
        if (out.callActive != lastLoggedCallActive_) {
            lastLoggedCallActive_ = out.callActive;
            char cbuf[160];
            std::snprintf(cbuf, sizeof(cbuf),
                          "callActive transition: active=%d vis=%d alt0=%d userMuted=%d pending=%d",
                          out.callActive ? 1 : 0, muteVis ? 1 : 0, muteAlt0,
                          userMutedCall_ ? 1 : 0, pendingMuteCall_ ? 1 : 0);
            logLine(cbuf);
        }

        // Live-verified Active object Alterable Value A (+0x242 -> rvValues[0] + 0x08).
        auto itLD = lastObjects_.find("left door");
        if (itLD != lastObjects_.end() && itLD->second.altVal0 >= 0 && itLD->second.altVal0 <= 4) {
            out.leftDoor = itLD->second.altVal0;
        }
        auto itRD = lastObjects_.find("right door");
        if (itRD != lastObjects_.end() && itRD->second.altVal0 >= 0 && itRD->second.altVal0 <= 4) {
            out.rightDoor = itRD->second.altVal0;
        }
        auto itLL = lastObjects_.find("light on left");
        if (itLL != lastObjects_.end() && itLL->second.altVal0 >= 0) {
            out.lightLeft = (itLL->second.altVal0 != 0);
        }
        auto itLR = lastObjects_.find("light on right");
        if (itLR != lastObjects_.end() && itLR->second.altVal0 >= 0) {
            out.lightRight = (itLR->second.altVal0 != 0);
        }

        if (hasDesiredLight_) {
            if (out.powerDown || out.viewing > 0) {
                hasDesiredLight_ = false;
                lightRetries_ = 0;
            } else {
                bool curOn = (desiredLightSide_ < 0) ? out.lightLeft : out.lightRight;
                if (curOn == desiredLightOn_) {
                    if (nowMs >= lastClickEndMs_ + 150) {
                        hasDesiredLight_ = false;
                        lightRetries_ = 0;
                    }
                } else if (nowMs >= lightCheckAtMs_ && !mouseButtonDown_) {
                    if (lightRetries_ < 2) {
                        lightRetries_++;
                        int lx = (desiredLightSide_ < 0) ? 54 : 1228;
                        int ly = (desiredLightSide_ < 0) ? 449 : 454;
                        int panX = (desiredLightSide_ < 0) ? 40 : 1240;
                        int64_t startMs = std::max<int64_t>(lastTickMs_, lastClickEndMs_ + 320);
                        if (out.lookSide != desiredLightSide_) {
                            int64_t panAt = std::max<int64_t>(lastTickMs_, lastClickEndMs_ + 20);
                            inputQueue_.push_back(PendingInput{ panX, kSafePanY, 0, panAt });
                            startMs = std::max<int64_t>(startMs, panAt + 380);
                        }
                        inputQueue_.push_back(PendingInput{ lx, ly, 0, startMs });
                        inputQueue_.push_back(PendingInput{ lx, ly, 2, startMs + 30 });
                        inputQueue_.push_back(PendingInput{ lx, ly, 3, startMs + 90 });
                        lastClickEndMs_ = startMs + 90;
                        lightCheckAtMs_ = lastClickEndMs_ + 320;
                    } else {
                        hasDesiredLight_ = false;
                        lightRetries_ = 0;
                    }
                }
            }
        }

        auto itFollow = lastObjects_.find("control room follow");
        if (itFollow != lastObjects_.end()) {
            int x = itFollow->second.x;
            lastCrfX_ = x;
            if (x < 661) out.lookSide = -1;
            else if (x > 939) out.lookSide = 1;
            else out.lookSide = 0;

            if (needInitialCenter_ && gameReady_) {
                needInitialCenter_ = false;
                char cbuf[96];
                std::snprintf(cbuf, sizeof(cbuf), "initial office center: crfX=%d", x);
                logLine(cbuf);
                if (x < 740) {
                    centeringActive_ = true;
                    centeringDeadlineMs_ = nowMs + 750;
                    postMouseEvent(1120, kSafePanY, 0);
                } else if (x > 860) {
                    centeringActive_ = true;
                    centeringDeadlineMs_ = nowMs + 750;
                    postMouseEvent(160, kSafePanY, 0);
                } else {
                    postMouseEvent(640, kSafePanY, 0);
                }
            }

            if (centeringActive_) {
                if ((x >= 740 && x <= 860) || (centeringDeadlineMs_ > 0 && nowMs >= centeringDeadlineMs_)) {
                    centeringActive_ = false;
                    centeringDeadlineMs_ = 0;
                    postMouseEvent(640, kSafePanY, 0);
                }
            }
        }

        // Camera animatronic presence via proximity to "you" marker (only valid while monitor is up).
        auto itYou = lastObjects_.find("you");
        if (out.viewing > 0 && itYou != lastObjects_.end()) {
            auto nearYou = [&](const char* nm) -> bool {
                auto it = lastObjects_.find(nm);
                if (it == lastObjects_.end()) return false;
                return std::abs(it->second.x - itYou->second.x) <= 45 &&
                       std::abs(it->second.y - itYou->second.y) <= 45;
            };
            out.freddyOnCam = nearYou("freddy bear");
            out.bonnieOnCam = nearYou("bonnie");
            out.chicaOnCam  = nearYou("chica");
        } else {
            out.freddyOnCam = false;
            out.bonnieOnCam = false;
            out.chicaOnCam  = false;
        }
    } else if (curFrame == 12) {
        out.nightNumber = 7;
        if (pendingCustomNightStart_ && nowMs >= customStepNextMs_ &&
            !mouseButtonDown_ && nowMs >= lastClickEndMs_ + 50) {
            struct CustomSlotSpec {
                const char* counterName;
                const char* leftBtnName;
                const char* rightBtnName;
                int fbLeftX;
                int fbRightX;
                int fbY;
            };
            // Binary-verified Frame 12 object names (note Clickteam typo: "bonie AI" vs "bonnie left"/"bonnie right").
            static const CustomSlotSpec kSlots[4] = {
                { "freddy AI", "freddy left", "freddy right", 143, 332, 502 },
                { "bonie AI",  "bonnie left", "bonnie right", 427, 614, 502 },
                { "chica AI",  "chica left",  "chica right",  711, 897, 502 },
                { "foxy AI",   "foxy left",   "foxy right",   990, 1175, 502 },
            };

            auto resolveBtnPos = [&](const char* nm, int fbX, int fbY, int& outX, int& outY) {
                auto it = lastObjects_.find(nm);
                if (it != lastObjects_.end() && it->second.x > 0 && it->second.y > 0) {
                    int cx = 0, cy = 0;
                    computeObjectCenter(it->second.x, it->second.y,
                                        it->second.xSpot, it->second.ySpot,
                                        it->second.width, it->second.height,
                                        cx, cy);
                    outX = std::clamp(cx, 10, 1270);
                    outY = std::clamp(cy, 10, 710);
                } else {
                    outX = fbX;
                    outY = fbY;
                }
            };

            int curAi[4] = {
                getCounter(kSlots[0].counterName, -1),
                getCounter(kSlots[1].counterName, -1),
                getCounter(kSlots[2].counterName, -1),
                getCounter(kSlots[3].counterName, -1),
            };
            int slot = -1;
            int dir = 0;
            int stepAction = hasCustomAiTargets_
                ? nextCustomNightStep(curAi, desiredCustomAi_, slot, dir)
                : 0;

            customStepAttempts_++;
            if (stepAction < 0 && customStepAttempts_ < 15) {
                // Frame 12 objects still loading during fade-in.
                customStepNextMs_ = nowMs + 100;
            } else if (stepAction > 0 && slot >= 0 && slot < 4 && customStepAttempts_ <= 140) {
                ensureGameForeground();
                const auto& sp = kSlots[slot];
                int bx = 0, by = 0;
                if (dir > 0) resolveBtnPos(sp.rightBtnName, sp.fbRightX, sp.fbY, bx, by);
                else resolveBtnPos(sp.leftBtnName, sp.fbLeftX, sp.fbY, bx, by);

                int64_t startMs = std::max<int64_t>(std::max<int64_t>(nowMs, lastTickMs_), lastClickEndMs_ + 55);
                inputQueue_.push_back(PendingInput{ bx, by, 0, startMs });
                inputQueue_.push_back(PendingInput{ bx, by, 2, startMs + 18 });
                inputQueue_.push_back(PendingInput{ bx, by, 3, startMs + 48 });
                lastClickEndMs_ = startMs + 48;
                customStepNextMs_ = lastClickEndMs_ + 60;

                char sbuf[192];
                std::snprintf(sbuf, sizeof(sbuf),
                              "customNight step #%d: slot=%d cur=%d target=%d click=(%d,%d)",
                              customStepAttempts_, slot, curAi[slot], desiredCustomAi_[slot], bx, by);
                logLine(sbuf);
            } else {
                // All 4 counters match desired AI levels (or safety limit reached): click "Active 2" (READY >).
                ensureGameForeground();
                int rx = 1140, ry = 645;
                resolveBtnPos("Active 2", 1140, 645, rx, ry);
                pendingCustomNightStart_ = false;
                char rbuf[192];
                std::snprintf(rbuf, sizeof(rbuf),
                              "customNight READY: ai=[%d,%d,%d,%d] target=[%d,%d,%d,%d] click=(%d,%d)",
                              curAi[0], curAi[1], curAi[2], curAi[3],
                              desiredCustomAi_[0], desiredCustomAi_[1], desiredCustomAi_[2], desiredCustomAi_[3],
                              rx, ry);
                logLine(rbuf);
                queueClick(rx, ry, 0);
                inputQueue_.push_back(PendingInput{ 640, kSafePanY, 0, lastClickEndMs_ + 30 });
            }
        }
    }

    lastGood_ = out;
    return true;
}

int ClickteamBridge::scaleLogicalCoord(int logicalVal, int logicalSpan, int targetSpan) {
    if (logicalSpan <= 0 || targetSpan <= 0) return logicalVal;
    return static_cast<int>(static_cast<double>(logicalVal) * targetSpan / logicalSpan + 0.5);
}

int ClickteamBridge::titleOptionTarget(LaunchIntent intent) {
    switch (intent) {
    case LaunchIntent::NewGame:     return 0;
    case LaunchIntent::Continue:    return 1;
    case LaunchIntent::SixthNight:  return 2;
    case LaunchIntent::CustomNight: return 3;
    default:                        return -1;
    }
}

void ClickteamBridge::computeObjectCenter(int32_t x, int32_t y, int32_t xSpot, int32_t ySpot,
                                          int32_t width, int32_t height, int& outCx, int& outCy) {
    outCx = (width > 0 && width <= kLogicalWidth) ? ((x - xSpot) + width / 2) : x;
    outCy = (height > 0 && height <= kLogicalHeight) ? ((y - ySpot) + height / 2) : y;
}

bool ClickteamBridge::isAnimatronicAtJamMarker(int32_t animX, int32_t animY, int32_t markerX, int32_t markerY) {
    return std::abs(animX - markerX) <= 32 && std::abs(animY - markerY) <= 32;
}

int ClickteamBridge::nextCustomNightStep(const int currentAi[4], const int targetAi[4], int& outSlot, int& outDir) {
    outSlot = -1;
    outDir = 0;
    for (int i = 0; i < 4; ++i) {
        if (currentAi[i] < 0 || currentAi[i] > 20) {
            return -1;
        }
    }
    for (int i = 0; i < 4; ++i) {
        int goal = std::clamp(targetAi[i], 0, 20);
        if (currentAi[i] < goal) {
            outSlot = i;
            outDir = 1;
            return 1;
        }
        if (currentAi[i] > goal) {
            outSlot = i;
            outDir = -1;
            return 1;
        }
    }
    return 0;
}

bool ClickteamBridge::logicalToTargetCoords(int lx, int ly, int& outClientX, int& outClientY,
                                            int& outScreenX, int& outScreenY) const {
    if (!hwnd_) return false;
    HWND h = static_cast<HWND>(hwnd_);
    RECT rc{};
    if (!GetClientRect(h, &rc)) return false;
    int cw = rc.right - rc.left;
    int ch = rc.bottom - rc.top;
    if (cw <= 0 || ch <= 0) return false;

    POINT tl{ 0, 0 };
    POINT br{ rc.right, rc.bottom };
    ClientToScreen(h, &tl);
    ClientToScreen(h, &br);
    int physW = br.x - tl.x;
    int physH = br.y - tl.y;
    if (physW <= 0) physW = cw;
    if (physH <= 0) physH = ch;

    // Matches REA-verified FUN_0042a610 exact client-rect scaling.
    outClientX = scaleLogicalCoord(lx, kLogicalWidth, cw);
    outClientY = scaleLogicalCoord(ly, kLogicalHeight, ch);
    outScreenX = tl.x + scaleLogicalCoord(lx, kLogicalWidth, physW);
    outScreenY = tl.y + scaleLogicalCoord(ly, kLogicalHeight, physH);
    return true;
}

bool ClickteamBridge::logicalToClient(int lx, int ly, int& outX, int& outY) const {
    int sx = 0, sy = 0;
    return logicalToTargetCoords(lx, ly, outX, outY, sx, sy);
}

void ClickteamBridge::postMouseEvent(int lx, int ly, int kind) {
    if (!hwnd_ || !IsWindow(static_cast<HWND>(hwnd_))) return;
    HWND h = static_cast<HWND>(hwnd_);
    if (kind == 3 && !isGameProcessForeground()) {
        releaseMouseButton();
        return;
    }
    // Never move the mouse or click while another program holds foreground.
    if (IsIconic(static_cast<HWND>(topWindow())) || !isGameProcessForeground()) return;
    int cx = 0, cy = 0, sx = 0, sy = 0;
    if (!logicalToTargetCoords(lx, ly, cx, cy, sx, sy)) return;
    LPARAM lp = MAKELPARAM(cx, cy);

    // Clickteam Fusion 2.5 reads GetCursorPos() for mouse-over, panning, and button clicks.
    SetCursorPos(sx, sy);

    switch (kind) {
    case 0: // move
        PostMessageW(h, WM_MOUSEMOVE, 0, lp);
        break;
    case 1: // click (legacy immediate fallback)
        PostMessageW(h, WM_MOUSEMOVE, 0, lp);
        PostMessageW(h, WM_LBUTTONDOWN, MK_LBUTTON, lp);
        PostMessageW(h, WM_LBUTTONUP, 0, lp);
        break;
    case 2: // down
        mouseButtonDown_ = true;
        PostMessageW(h, WM_MOUSEMOVE, 0, lp);
        PostMessageW(h, WM_LBUTTONDOWN, MK_LBUTTON, lp);
        break;
    case 3: // up
        mouseButtonDown_ = false;
        PostMessageW(h, WM_LBUTTONUP, 0, lp);
        break;
    default:
        break;
    }
}

void ClickteamBridge::postKeyEvent(uint32_t vk, bool down) {
    if (!hwnd_ || !IsWindow(static_cast<HWND>(hwnd_))) return;
    if (down && (IsIconic(static_cast<HWND>(topWindow())) || !isGameProcessForeground())) return;
    INPUT inp{};
    inp.type = INPUT_KEYBOARD;
    inp.ki.wVk = static_cast<WORD>(vk);
    inp.ki.wScan = static_cast<WORD>(MapVirtualKeyW(vk, MAPVK_VK_TO_VSC));
    DWORD flags = 0;
    if (vk == VK_UP || vk == VK_DOWN || vk == VK_LEFT || vk == VK_RIGHT) {
        flags |= KEYEVENTF_EXTENDEDKEY;
    }
    if (!down) {
        flags |= KEYEVENTF_KEYUP;
    }
    inp.ki.dwFlags = flags;
    SendInput(1, &inp, sizeof(INPUT));
}

void ClickteamBridge::queueKeyTap(uint32_t vk, int delayMs) {
    inputQueue_.push_back(PendingInput{ static_cast<int>(vk), 0, 4, lastTickMs_ + delayMs });
    inputQueue_.push_back(PendingInput{ static_cast<int>(vk), 0, 5, lastTickMs_ + delayMs + 40 });
}

void ClickteamBridge::cancelPendingQueue() {
    if (mouseButtonDown_) {
        postMouseEvent(640, kSafePanY, 3);
        lastClickDoneMs_ = lastTickMs_;
    }
    for (size_t i = 0; i < inputQueue_.size(); ++i) {
        if (inputQueue_[i].kind != 5) continue;
        bool downPending = std::any_of(
            inputQueue_.begin(),
            inputQueue_.begin() + static_cast<std::ptrdiff_t>(i),
            [&](const PendingInput& e) { return e.kind == 4 && e.lx == inputQueue_[i].lx; });
        if (!downPending) {
            postKeyEvent(static_cast<uint32_t>(inputQueue_[i].lx), false);
        }
    }
    inputQueue_.clear();
    // Cancelled future clicks never fired, so they must not delay the replacement click.
    lastClickEndMs_ = lastClickDoneMs_;
}

void ClickteamBridge::releaseMouseButton() {
    if (!mouseButtonDown_) return;
    mouseButtonDown_ = false;
    if (hwnd_) PostMessageW(static_cast<HWND>(hwnd_), WM_LBUTTONUP, 0, 0);
}

void* ClickteamBridge::topWindow() const {
    if (!hwnd_) return nullptr;
    HWND root = GetAncestor(static_cast<HWND>(hwnd_), GA_ROOT);
    return root ? root : hwnd_;
}

bool ClickteamBridge::updateGameReady(int64_t nowMs) {
    bool ok = false;
    if (hwnd_ && IsWindow(static_cast<HWND>(hwnd_))) {
        HWND h = static_cast<HWND>(hwnd_);
        bool foreground = isGameProcessForeground();
        bool iconic = IsIconic(static_cast<HWND>(topWindow())) != FALSE;
        if (foreground && !iconic) {
            wantFocusUntilMs_ = 0;
        } else if (!paused_ && nowMs < wantFocusUntilMs_ && nowMs >= nextFocusTryMs_) {
            focusGameWindow();
        }
        RECT rc{};
        ok = foreground && !iconic && GetClientRect(h, &rc) && rc.right >= 640 && rc.bottom >= 360;
    }
    if (!ok) {
        readyCandidateMs_ = 0;
        gameReady_ = false;
    } else if (!gameReady_) {
        if (readyCandidateMs_ == 0) readyCandidateMs_ = nowMs;
        gameReady_ = (nowMs - readyCandidateMs_) >= 80;
    }
    return gameReady_;
}

void ClickteamBridge::scheduleMonitorSweep(int64_t baseMs, int dwellMs) {
    // Hit "flip down" (y=599, 82px strip) -> "flip up" (y=691, 82px strip) -> "flip down" (y=599) -> center.
    // Skipping y=599 leaves Clickteam's monitor anti-flutter latch permanently locked after closing.
    inputQueue_.push_back(PendingInput{ kFlipX, kFlipDownY, 0, baseMs });
    inputQueue_.push_back(PendingInput{ kFlipX, kFlipDownY, 0, baseMs + 50 });
    inputQueue_.push_back(PendingInput{ kFlipX, kFlipUpY,   0, baseMs + 110 });
    inputQueue_.push_back(PendingInput{ kFlipX, kFlipUpY,   0, baseMs + 110 + dwellMs / 2 });
    inputQueue_.push_back(PendingInput{ kFlipX, kFlipDownY, 0, baseMs + 110 + dwellMs });
    inputQueue_.push_back(PendingInput{ kFlipX, kFlipDownY, 0, baseMs + 170 + dwellMs });
    inputQueue_.push_back(PendingInput{ 640,    kSafePanY,  0, baseMs + 230 + dwellMs });
}

void ClickteamBridge::queueAction(int lx, int ly, int kind, int delayMs) {
    inputQueue_.push_back(PendingInput{ lx, ly, kind, lastTickMs_ + delayMs });
}

void ClickteamBridge::queueClick(int lx, int ly, int delayMs) {
    // Respect FNAF 1's internal click cooldown (~250-350 ms) between consecutive button clicks.
    int64_t startMs = std::max<int64_t>(lastTickMs_ + delayMs, lastClickEndMs_ + 320);
    inputQueue_.push_back(PendingInput{ lx, ly, 0, startMs });
    inputQueue_.push_back(PendingInput{ lx, ly, 2, startMs + 30 });
    inputQueue_.push_back(PendingInput{ lx, ly, 3, startMs + 90 });
    lastClickEndMs_ = startMs + 90;
}

void ClickteamBridge::tick(int64_t nowMs) {
    lastTickMs_ = nowMs;
    if (paused_) {
        if (void* dlg = findNativePauseDialog()) {
            if (IsWindowVisible(static_cast<HWND>(dlg))) {
                ShowWindow(static_cast<HWND>(dlg), SW_HIDE);
            }
        }
        if (pendingNativePause_ && nowMs >= nextNativePauseTryMs_) {
            int32_t pauseCnt = 0;
            int32_t transState = 0;
            uint32_t rhPtr = 0;
            if (queryNativePauseState(pauseCnt, transState, rhPtr) && pauseCnt > 0) {
                pendingNativePause_ = false;
            } else {
                requestNativePause();
                nextNativePauseTryMs_ = nowMs + 120;
            }
        }
        return;
    }
    if (!updateGameReady(nowMs)) {
        // Window is away or still restoring: keep queued clicks for later, but never leave a button/key held.
        releaseMouseButton();
        for (const auto& ev : inputQueue_) {
            if (ev.kind == 5) postKeyEvent(static_cast<uint32_t>(ev.lx), false);
        }
        return;
    }
    if (inputQueue_.empty()) return;

    std::stable_sort(inputQueue_.begin(), inputQueue_.end(),
                     [](const PendingInput& a, const PendingInput& b) { return a.atMs < b.atMs; });
    // If we woke late, shift the schedule forward rather than collapsing hover, press, and release into one frame.
    int64_t late = nowMs - inputQueue_.front().atMs;
    if (late > 20) {
        for (auto& ev : inputQueue_) ev.atMs += late;
        if (lastClickEndMs_ > lastClickDoneMs_) lastClickEndMs_ += late;
    }
    size_t sent = 0;
    for (; sent < inputQueue_.size() && inputQueue_[sent].atMs <= nowMs; ++sent) {
        const PendingInput& ev = inputQueue_[sent];
        if (ev.kind == 4 || ev.kind == 5) {
            postKeyEvent(static_cast<uint32_t>(ev.lx), ev.kind == 4);
        } else {
            postMouseEvent(ev.lx, ev.ly, ev.kind);
            if (ev.kind == 3) lastClickDoneMs_ = nowMs;
        }
    }
    inputQueue_.erase(inputQueue_.begin(), inputQueue_.begin() + static_cast<std::ptrdiff_t>(sent));
}

bool ClickteamBridge::isGameForeground() const {
    return wantFocusUntilMs_ > lastTickMs_ || isGameProcessForeground();
}

bool ClickteamBridge::isGameProcessForeground() const {
    if (pid_ == 0) return false;
    HWND fg = GetForegroundWindow();
    if (!fg) return false;
    DWORD fgPid = 0;
    GetWindowThreadProcessId(fg, &fgPid);
    return fgPid == pid_;
}

void ClickteamBridge::ensureGameForeground() {
    if (paused_ || !hwnd_ || !IsWindow(static_cast<HWND>(hwnd_))) return;
    HWND h = static_cast<HWND>(topWindow());
    if (!IsIconic(h) && isGameProcessForeground()) return;
    focusGameWindow();
}

bool ClickteamBridge::sendLook(int side) {
    if (!isConnected()) return false;
    if (hasDesiredMonitor_ && desiredMonitorOpen_) return true;
    ensureGameForeground();
    centeringActive_ = false;
    centeringDeadlineMs_ = 0;
    if (side != 0) {
        needInitialCenter_ = false;
    }
    int targetPanX = (side < 0) ? 40 : (side > 0) ? 1240 : 640;
    // Never yank the cursor immediately while a button click is in flight or window is settling.
    if (!gameReady_ || mouseButtonDown_ || lastTickMs_ < lastClickEndMs_ + 20) {
        int64_t moveAt = std::max<int64_t>(lastTickMs_, lastClickEndMs_ + 20);
        if (side < 0) {
            inputQueue_.push_back(PendingInput{ 40, kSafePanY, 0, moveAt });
        } else if (side > 0) {
            inputQueue_.push_back(PendingInput{ 1240, kSafePanY, 0, moveAt });
        } else {
            if (lastCrfX_ < 740) {
                centeringActive_ = true;
                centeringDeadlineMs_ = moveAt + 750;
                inputQueue_.push_back(PendingInput{ 1120, kSafePanY, 0, moveAt });
                inputQueue_.push_back(PendingInput{ 640, kSafePanY, 0, moveAt + 750 });
            } else if (lastCrfX_ > 860) {
                centeringActive_ = true;
                centeringDeadlineMs_ = moveAt + 750;
                inputQueue_.push_back(PendingInput{ 160, kSafePanY, 0, moveAt });
                inputQueue_.push_back(PendingInput{ 640, kSafePanY, 0, moveAt + 750 });
            } else {
                inputQueue_.push_back(PendingInput{ 640, kSafePanY, 0, moveAt });
            }
        }
        return true;
    }
    // Clear stale non-button moves (e.g., camera park moves) before panning.
    inputQueue_.clear();
    if (side < 0) {
        postMouseEvent(40, kSafePanY, 0);
    } else if (side > 0) {
        postMouseEvent(1240, kSafePanY, 0);
    } else {
        // (640, kSafePanY) is a dead zone that stops panning; pan opposite until crfX reaches 740..860.
        if (lastCrfX_ < 740) {
            centeringActive_ = true;
            centeringDeadlineMs_ = lastTickMs_ + 750;
            postMouseEvent(1120, kSafePanY, 0);
            queueAction(640, kSafePanY, 0, 750);
        } else if (lastCrfX_ > 860) {
            centeringActive_ = true;
            centeringDeadlineMs_ = lastTickMs_ + 750;
            postMouseEvent(160, kSafePanY, 0);
            queueAction(640, kSafePanY, 0, 750);
        } else {
            postMouseEvent(targetPanX, kSafePanY, 0);
        }
    }
    return true;
}

bool ClickteamBridge::sendToggleDoor(int side) {
    if (!isConnected()) return false;
    if (hasDesiredMonitor_ && desiredMonitorOpen_) return true;
    ensureGameForeground();
    needInitialCenter_ = false;
    centeringActive_ = false;
    centeringDeadlineMs_ = 0;
    int lx = side < 0 ? 54 : 1228;
    int ly = side < 0 ? 307 : 323;
    int panX = side < 0 ? 40 : 1240;
    int64_t panAt = std::max<int64_t>(lastTickMs_, lastClickEndMs_ + 20);
    int delayMs = (lastGood_.lookSide == side) ? 40 : 480;
    int64_t startMs = std::max<int64_t>(panAt + delayMs, lastClickEndMs_ + 320);
    inputQueue_.push_back(PendingInput{ panX, kSafePanY, 0, panAt });
    inputQueue_.push_back(PendingInput{ lx, ly, 0, startMs });
    inputQueue_.push_back(PendingInput{ lx, ly, 2, startMs + 30 });
    inputQueue_.push_back(PendingInput{ lx, ly, 3, startMs + 90 });
    lastClickEndMs_ = startMs + 90;
    return true;
}

bool ClickteamBridge::sendSetLight(int side, bool on) {
    if (!isConnected()) return false;
    if (hasDesiredMonitor_ && desiredMonitorOpen_) return true;
    ensureGameForeground();
    needInitialCenter_ = false;
    centeringActive_ = false;
    centeringDeadlineMs_ = 0;
    hasDesiredLight_ = true;
    desiredLightSide_ = side;
    desiredLightOn_ = on;
    lightRetries_ = 0;

    bool curOn = (side < 0) ? lastGood_.lightLeft : lastGood_.lightRight;
    if (on == curOn) {
        // Keep desired state armed so if an in-flight ON click lands right after key-up,
        // readSnapshot() immediately clicks the light back OFF.
        lightCheckAtMs_ = std::max<int64_t>(lastTickMs_, lastClickEndMs_) + 260;
        return true;
    }
    int lx = side < 0 ? 54 : 1228;
    int ly = side < 0 ? 449 : 454;
    int panX = side < 0 ? 40 : 1240;
    int64_t panAt = std::max<int64_t>(lastTickMs_, lastClickEndMs_ + 20);
    int delayMs = (lastGood_.lookSide == side) ? 40 : 480;
    int64_t startMs = std::max<int64_t>(panAt + delayMs, lastClickEndMs_ + 320);
    inputQueue_.push_back(PendingInput{ panX, kSafePanY, 0, panAt });
    inputQueue_.push_back(PendingInput{ lx, ly, 0, startMs });
    inputQueue_.push_back(PendingInput{ lx, ly, 2, startMs + 30 });
    inputQueue_.push_back(PendingInput{ lx, ly, 3, startMs + 90 });
    lastClickEndMs_ = startMs + 90;
    lightCheckAtMs_ = lastClickEndMs_ + 280;
    return true;
}

bool ClickteamBridge::sendSetMonitor(bool open) {
    if (!isConnected()) return false;
    if (open && lastGood_.viewing > 0 && !hasDesiredMonitor_) return true;
    if (!open && lastGood_.viewing <= 0 && !hasDesiredMonitor_) return true;
    ensureGameForeground();
    cancelPendingQueue();
    needInitialCenter_ = false;
    centeringActive_ = false;
    centeringDeadlineMs_ = 0;
    if (open) {
        hasDesiredLight_ = false;
        lightRetries_ = 0;
    }
    hasDesiredMonitor_ = true;
    desiredMonitorOpen_ = open;
    monitorRetries_ = 0;
    int64_t baseMs = std::max(lastTickMs_, monitorCooldownUntilMs_);
    scheduleMonitorSweep(baseMs, 120);
    monitorCheckAtMs_ = baseMs + 850;
    HWND hw = static_cast<HWND>(hwnd_);
    int cw = 0, ch = 0, fg = 0;
    if (hw && IsWindow(hw)) {
        RECT crc{};
        if (GetClientRect(hw, &crc)) {
            cw = crc.right - crc.left;
            ch = crc.bottom - crc.top;
        }
        fg = isGameProcessForeground() ? 1 : 0;
    }
    char mbuf[224];
    std::snprintf(mbuf, sizeof(mbuf),
                  "sendSetMonitor: open=%d curViewing=%d client=%dx%d fg=%d scaleFlags=(0x%02X,0x%02X)",
                  open ? 1 : 0, lastGood_.viewing, cw, ch, fg,
                  static_cast<unsigned>(lastAppGaFlags_),
                  static_cast<unsigned>(lastRhMouseFlags_));
    logLine(mbuf);
    return true;
}

bool ClickteamBridge::sendSelectCamera(int camIndex) {
    if (!isConnected()) return false;
    ensureGameForeground();
    int lx = 0, ly = 0;
    cameraButtonLogicalPos(camIndex, lx, ly);
    // Cancel stale queued camera clicks so rapid switching lands directly on the latest requested camera.
    if (!hasDesiredMonitor_ && !mouseButtonDown_) {
        cancelPendingQueue();
    }
    int64_t delayMs = (lastGood_.viewing <= 0) ? 620 : 0;
    int64_t minStart = std::max<int64_t>(lastTickMs_ + delayMs, monitorCooldownUntilMs_);
    int64_t startMs = std::max<int64_t>(minStart, lastClickEndMs_ + 320);
    inputQueue_.push_back(PendingInput{ lx, ly, 0, startMs });
    inputQueue_.push_back(PendingInput{ lx, ly, 2, startMs + 30 });
    inputQueue_.push_back(PendingInput{ lx, ly, 3, startMs + 90 });
    // Park cursor safely at center after click so Cam 6/7/4B never drift into pan edges or flip bar.
    inputQueue_.push_back(PendingInput{ 640, kSafePanY, 0, startMs + 120 });
    lastClickEndMs_ = startMs + 90;
    char cbuf[128];
    std::snprintf(cbuf, sizeof(cbuf), "sendSelectCamera: idx=%d pos=(%d,%d) curViewing=%d",
                  camIndex, lx, ly, lastGood_.viewing);
    logLine(cbuf);
    return true;
}

bool ClickteamBridge::sendMuteCall() {
    if (!isConnected()) return false;
    ensureGameForeground();
    auto it = lastObjects_.find("mute call");
    bool muteVis = (it != lastObjects_.end()) && it->second.visible;
    int32_t muteAlt0 = (it != lastObjects_.end()) ? it->second.altVal0 : -1;
    int objX = (it != lastObjects_.end()) ? it->second.x : -1;
    int objY = (it != lastObjects_.end()) ? it->second.y : -1;
    // "mute call" is on HUD layer 3 (Follow the frame = OFF), fixed logical center (87, 37) in 1280x720.
    // Never subtract lastScrollX_!
    char cbuf[192];
    std::snprintf(cbuf, sizeof(cbuf),
                  "sendMuteCall: vis=%d alt0=%d obj=(%d,%d) scrollX=%d -> click=(87,37)",
                  muteVis ? 1 : 0, muteAlt0, objX, objY, lastScrollX_);
    logLine(cbuf);

    pendingMuteCall_ = true;
    sawMuteVisWhilePending_ = muteVis;
    muteRetries_ = 0;
    muteNextTryMs_ = lastTickMs_ + 450;

    if (muteVis) {
        queueClick(87, 37, 0);
        inputQueue_.push_back(PendingInput{ 640, kSafePanY, 0, lastClickEndMs_ + 30 });
    }
    return true;
}

bool ClickteamBridge::sendHonkNose() {
    if (!isConnected()) return false;
    ensureGameForeground();
    auto it = lastObjects_.find("Active 26");
    bool objFound = (it != lastObjects_.end() && it->second.x > 0 && it->second.y > 0);
    int wx = 678;
    int wy = 240;
    if (objFound) {
        computeObjectCenter(it->second.x, it->second.y,
                            it->second.xSpot, it->second.ySpot,
                            it->second.width, it->second.height,
                            wx, wy);
    }
    int lx = std::clamp(wx - lastScrollX_, 10, 1270);
    int ly = std::clamp(wy, 10, 710);
    char nbuf[160];
    std::snprintf(nbuf, sizeof(nbuf),
                  "sendHonkNose: objFound=%d wx=%d wy=%d scrollX=%d click=(%d,%d)",
                  objFound ? 1 : 0, wx, wy, lastScrollX_, lx, ly);
    logLine(nbuf);
    queueClick(lx, ly, 0);
    inputQueue_.push_back(PendingInput{ 640, kSafePanY, 0, lastClickEndMs_ + 30 });
    return true;
}

bool ClickteamBridge::sendClickContinue() {
    if (!isConnected()) return false;
    ensureGameForeground();
    queueClick(640, 360, 0);
    return true;
}

bool ClickteamBridge::sendTitleOption(LaunchIntent intent) {
    if (!isConnected()) return false;
    int target = titleOptionTarget(intent);
    if (target < 0) return false;
    ensureGameForeground();
    cancelPendingQueue();
    hasDesiredTitleOption_ = true;
    desiredTitleIntent_ = intent;
    desiredTitleTarget_ = target;
    titleStepAttempts_ = 0;
    titleKeyMovesSent_ = 0;
    titleStepNextMs_ = lastTickMs_;
    char buf[160];
    std::snprintf(buf, sizeof(buf), "sendTitleOption: armed intent=%d target=%d",
                  static_cast<int>(intent), target);
    logLine(buf);
    return true;
}

void ClickteamBridge::setCustomNightLevels(int freddy, int bonnie, int chica, int foxy) {
    desiredCustomAi_[0] = std::clamp(freddy, 0, 20);
    desiredCustomAi_[1] = std::clamp(bonnie, 0, 20);
    desiredCustomAi_[2] = std::clamp(chica, 0, 20);
    desiredCustomAi_[3] = std::clamp(foxy, 0, 20);
    hasCustomAiTargets_ = true;
    char buf[160];
    std::snprintf(buf, sizeof(buf),
                  "setCustomNightLevels: freddy=%d bonnie=%d chica=%d foxy=%d",
                  desiredCustomAi_[0], desiredCustomAi_[1], desiredCustomAi_[2], desiredCustomAi_[3]);
    logLine(buf);
}

bool ClickteamBridge::sendCustomNightStart() {
    if (!isConnected()) return false;
    ensureGameForeground();
    cancelPendingQueue();
    pendingCustomNightStart_ = true;
    customStepAttempts_ = 0;
    customStepNextMs_ = lastTickMs_;
    char buf[160];
    std::snprintf(buf, sizeof(buf),
                  "sendCustomNightStart: armed hasTargets=%d target=[%d,%d,%d,%d]",
                  hasCustomAiTargets_ ? 1 : 0,
                  desiredCustomAi_[0], desiredCustomAi_[1], desiredCustomAi_[2], desiredCustomAi_[3]);
    logLine(buf);
    return true;
}

bool ClickteamBridge::queryNativePauseState(int32_t& outPauseCount,
                                            int32_t& outTransitionState,
                                            uint32_t& outRhPtr) const {
    outPauseCount = 0;
    outTransitionState = 0;
    outRhPtr = 0;
    if (!procHandle_ || modBase_ < 0x10000) return false;
    uint32_t pApp = 0;
    if (!readVal(modBase_ + rvaRunApp_, pApp) || pApp < 0x10000) return false;
    readVal(pApp + kAppTransitionState, outTransitionState);
    uint32_t pFrame = 0;
    if (readVal(pApp + kAppFramePtr, pFrame) && pFrame >= 0x10000) {
        if (readVal(pFrame + kFrameRunHdr, outRhPtr) && outRhPtr >= 0x10000) {
            readVal(outRhPtr + kRhPauseCount, outPauseCount);
        }
    }
    if (outRhPtr < 0x10000 && rvaRunApp_ == kRvaRunApp) {
        uint32_t globalRh = 0;
        if (readVal(modBase_ + kRvaRunHeader, globalRh) && globalRh >= 0x10000) {
            outRhPtr = globalRh;
            readVal(outRhPtr + kRhPauseCount, outPauseCount);
        }
    }
    return true;
}

void* ClickteamBridge::findNativePauseDialog() const {
    if (pid_ == 0) return nullptr;
    if (hwnd_ && IsWindow(static_cast<HWND>(hwnd_))) {
        HWND popup = GetLastActivePopup(static_cast<HWND>(hwnd_));
        if (popup && popup != static_cast<HWND>(hwnd_) && IsWindow(popup)) {
            wchar_t cls[32] = {};
            GetClassNameW(popup, cls, 32);
            if (_wcsicmp(cls, L"#32770") == 0) {
                return popup;
            }
        }
    }
    PauseDlgSearchCtx ctx{ static_cast<DWORD>(pid_), nullptr };
    EnumWindows(enumPauseDlgCb, reinterpret_cast<LPARAM>(&ctx));
    return ctx.found;
}

bool ClickteamBridge::requestNativePause() {
    if (!procHandle_) return false;
    int32_t pauseCnt = 0;
    int32_t transState = 0;
    uint32_t rhPtr = 0;
    if (queryNativePauseState(pauseCnt, transState, rhPtr)) {
        if (pauseCnt > 0) {
            pendingNativePause_ = false;
            return true;
        }
        if (rhPtr < 0x10000 || transState == 2 || transState == 4) {
            // Frame fade transition in progress: defer WM_COMMAND 0x03F4 to tick() once fade completes.
            pendingNativePause_ = true;
            return false;
        }
    }
    HWND hMain = (hwnd_ && IsWindow(static_cast<HWND>(hwnd_))) ? static_cast<HWND>(hwnd_) : nullptr;
    if (!hMain && modBase_ >= 0x10000 && rvaRunApp_ == kRvaRunApp) {
        uint32_t rawMain = 0;
        if (readVal(modBase_ + kRvaMainWin, rawMain) && rawMain != 0) {
            HWND cand = reinterpret_cast<HWND>(static_cast<uintptr_t>(rawMain));
            if (IsWindow(cand)) hMain = cand;
        }
    }
    if (!hMain && pid_ != 0) {
        hMain = static_cast<HWND>(findMainWindowForPid(pid_));
    }
    if (!hMain || IsHungAppWindow(hMain)) {
        pendingNativePause_ = true;
        return false;
    }
    PostMessageW(hMain, WM_COMMAND, kWmCommandPause, 0);
    for (int i = 0; i < 8; ++i) {
        Sleep(5);
        int32_t verifyCnt = 0, verifyTrans = 0;
        uint32_t verifyRh = 0;
        if (queryNativePauseState(verifyCnt, verifyTrans, verifyRh) && verifyCnt > 0) {
            if (void* dlg = findNativePauseDialog()) {
                ShowWindow(static_cast<HWND>(dlg), SW_HIDE);
            }
            pendingNativePause_ = false;
            char okBuf[128];
            std::snprintf(okBuf, sizeof(okBuf),
                          "setPaused(1): native pause active rhPauseCount=%d", verifyCnt);
            logLine(okBuf);
            return true;
        }
    }
    pendingNativePause_ = true;
    return false;
}

bool ClickteamBridge::dismissNativePauseDialog() {
    bool closedAny = false;
    for (int attempt = 0; attempt < 3; ++attempt) {
        HWND dlg = static_cast<HWND>(findNativePauseDialog());
        if (dlg && IsWindow(dlg)) {
            PostMessageW(dlg, WM_COMMAND, IDOK, 0);
            closedAny = true;
        }
        int32_t pauseCnt = 0, transState = 0;
        uint32_t rhPtr = 0;
        for (int i = 0; i < 6; ++i) {
            if (!queryNativePauseState(pauseCnt, transState, rhPtr) || pauseCnt <= 0) {
                return true;
            }
            Sleep(5);
        }
    }
    return closedAny;
}

void ClickteamBridge::setPaused(bool paused) {
    if (paused_ == paused) return;
    paused_ = paused;
    char pbuf[128];
    std::snprintf(pbuf, sizeof(pbuf), "setPaused: paused=%d pid=%u", paused_ ? 1 : 0, pid_);
    logLine(pbuf);
    if (paused_) {
        pausedAtMs_ = lastTickMs_;
        wantFocusUntilMs_ = 0;
        releaseMouseButton();
        cancelPendingQueue();
        pendingNativePause_ = true;
        nextNativePauseTryMs_ = lastTickMs_ + 100;
        requestNativePause();
    } else {
        pendingNativePause_ = false;
        nextNativePauseTryMs_ = 0;
        gameReady_ = false;
        readyCandidateMs_ = 0;
        dismissNativePauseDialog();
        if (pausedAtMs_ > 0 && lastTickMs_ > pausedAtMs_) {
            int64_t shift = lastTickMs_ - pausedAtMs_;
            auto resumeTimer = [&](int64_t& at) { if (at > pausedAtMs_) at += shift; };
            for (auto& ev : inputQueue_) ev.atMs += shift;
            resumeTimer(lastClickEndMs_);
            resumeTimer(monitorCheckAtMs_);
            resumeTimer(monitorCooldownUntilMs_);
            resumeTimer(lightCheckAtMs_);
            resumeTimer(centeringDeadlineMs_);
            resumeTimer(muteNextTryMs_);
            resumeTimer(customStepNextMs_);
        }
        pausedAtMs_ = 0;
    }
}

void ClickteamBridge::returnToMenu() {
    char rbuf[96];
    std::snprintf(rbuf, sizeof(rbuf), "returnToMenu: pid=%u", pid_);
    logLine(rbuf);
    cancelPendingQueue();
    if (paused_) {
        setPaused(false);
    } else {
        dismissNativePauseDialog();
    }
    if (hwnd_ && IsWindow(static_cast<HWND>(hwnd_))) {
        PostMessageW(static_cast<HWND>(topWindow()), WM_CLOSE, 0, 0);
    }
    if (procHandle_) {
        HANDLE hProc = static_cast<HANDLE>(procHandle_);
        DWORD exitCode = 0;
        bool stillAlive = (GetExitCodeProcess(hProc, &exitCode) && exitCode == STILL_ACTIVE);
        if (stillAlive) {
            DWORD waitRes = WaitForSingleObject(hProc, 800);
            if (waitRes == WAIT_FAILED) {
                // Handle may lack SYNCHRONIZE; poll briefly.
                for (int i = 0; i < 16; ++i) {
                    Sleep(50);
                    if (!GetExitCodeProcess(hProc, &exitCode) || exitCode != STILL_ACTIVE) {
                        stillAlive = false;
                        break;
                    }
                }
            } else if (waitRes != WAIT_TIMEOUT) {
                stillAlive = false;
            }
        }
        if (stillAlive && pid_ != 0) {
            logLine("returnToMenu: game still alive after WM_CLOSE, terminating cleanly");
            HANDLE hTerm = OpenProcess(PROCESS_TERMINATE | SYNCHRONIZE, FALSE, pid_);
            if (hTerm) {
                TerminateProcess(hTerm, 0);
                WaitForSingleObject(hTerm, 500);
                CloseHandle(hTerm);
            }
        }
    }
    detach();
    lastGood_ = NightSnapshot{};
}

void ClickteamBridge::focusGameWindow() {
    if (!hwnd_ || !IsWindow(static_cast<HWND>(hwnd_))) {
        if (pid_ != 0) hwnd_ = findMainWindowForPid(pid_);
    }
    if (!hwnd_ || !IsWindow(static_cast<HWND>(hwnd_))) return;
    HWND h = static_cast<HWND>(topWindow());
    if (IsHungAppWindow(h)) {
        logLine("focusGameWindow: skipped SetForegroundWindow on hung window");
        return;
    }
    bool iconic = (IsIconic(h) != FALSE);
    if (!iconic && isGameProcessForeground()) {
        if (!IsZoomed(h)) {
            ShowWindowAsync(h, SW_SHOWMAXIMIZED);
        }
        wantFocusUntilMs_ = 0;
        logLine("focusGameWindow: already foreground (same pid)");
        return;
    }
    // Non-blocking focus handoff: avoids tying our input queue to the game's via AttachThreadInput.
    ShowWindowAsync(h, SW_SHOWMAXIMIZED);
    INPUT nudge{};
    nudge.type = INPUT_MOUSE;
    SendInput(1, &nudge, sizeof(INPUT));
    BOOL ok = SetForegroundWindow(h);
    BringWindowToTop(h);
    if (wantFocusUntilMs_ <= lastTickMs_) {
        wantFocusUntilMs_ = lastTickMs_ + 3500;
    }
    nextFocusTryMs_ = lastTickMs_ + 400;
    char fbuf[160];
    std::snprintf(fbuf, sizeof(fbuf),
                  "focusGameWindow: accepted=%d iconic=%d samePid=%d hwnd=0x%p",
                  ok ? 1 : 0, iconic ? 1 : 0, isGameProcessForeground() ? 1 : 0, h);
    logLine(fbuf);
}

std::string ClickteamBridge::probeReport() {
    std::string out;
    if (!attach()) {
        return "FiveNightsatFreddys.exe is not currently running.\n";
    }
    char buf[512];
    std::snprintf(buf, sizeof(buf),
                  "PID=%u modBase=0x%08X HWND=0x%p\n",
                  pid_, modBase_, hwnd_);
    out += buf;

    uint32_t pApp = 0, pFrame = 0, rhPtr = 0;
    int32_t curFrame = -1, maxObj = 0;
    readVal(modBase_ + rvaRunApp_, pApp);
    if (pApp >= 0x10000) {
        readVal(pApp + kAppFramePtr, pFrame);
        readVal(pApp + kAppCurFrame, curFrame);
    }
    if (pFrame >= 0x10000) {
        readVal(pFrame + kFrameRunHdr, rhPtr);
    }
    if (rhPtr >= 0x10000) {
        readVal(rhPtr + kRhMaxObjects, maxObj);
    }
    std::snprintf(buf, sizeof(buf),
                  "CRunApp=0x%08X CRunFrame=0x%08X rhPtr=0x%08X frame=%d maxObj=%d\n",
                  pApp, pFrame, rhPtr, curFrame, maxObj);
    out += buf;

    NightSnapshot snap;
    if (readSnapshot(snap, 0)) {
        std::snprintf(buf, sizeof(buf),
                      "oilNameOffset=0x%X mode=%d mappedObjects=%zu\n"
                      "Snapshot: frame=%d night=%d hour=%d power=%d%% usage=%d viewing=%d look=%d fox=%d crv=%d "
                      "lDoor=%d rDoor=%d lLight=%d rLight=%d call=%d\n",
                      oilNameOffset_, oilNameMode_, lastObjects_.size(),
                      snap.frame, snap.nightNumber, snap.hour, snap.powerPercent,
                      snap.usageBars, snap.viewing, snap.lookSide, snap.foxProgress, snap.controlRoomView,
                      snap.leftDoor, snap.rightDoor, snap.lightLeft ? 1 : 0, snap.lightRight ? 1 : 0,
                      snap.callActive ? 1 : 0);
        out += buf;

        if (snap.frame == 3) {
            static const char* kProbeNames[] = {
                "control room follow", "left door", "right door",
                "light on left", "light on right", "mute call",
                "you", "bonnie", "chica", "freddy bear"
            };
            for (const char* nm : kProbeNames) {
                auto it = lastObjects_.find(nm);
                if (it != lastObjects_.end()) {
                    std::snprintf(buf, sizeof(buf),
                                  "  obj '%s': addr=0x%08X type=%d x=%d y=%d vis=%d cnt=%d alt0=%d\n",
                                  nm, it->second.addr, static_cast<int>(it->second.type),
                                  it->second.x, it->second.y, it->second.visible ? 1 : 0,
                                  it->second.counterVal, it->second.altVal0);
                    out += buf;
                } else {
                    std::snprintf(buf, sizeof(buf), "  obj '%s': (not mapped)\n", nm);
                    out += buf;
                }
            }
        }
    }
    return out;
}

} // namespace fa
