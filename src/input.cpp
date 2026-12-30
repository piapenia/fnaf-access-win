#include "input.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace fa {

static constexpr uint16_t kDPadUp = 0x0001;
static constexpr uint16_t kDPadDown = 0x0002;
static constexpr uint16_t kDPadLeft = 0x0004;
static constexpr uint16_t kDPadRight = 0x0008;
static constexpr uint16_t kBtnStart = 0x0010;
static constexpr uint16_t kBtnBack = 0x0020;
static constexpr uint16_t kBtnL3 = 0x0040;
static constexpr uint16_t kBtnR3 = 0x0080;
static constexpr uint16_t kBtnLB = 0x0100;
static constexpr uint16_t kBtnRB = 0x0200;
static constexpr uint16_t kBtnA = 0x1000;
static constexpr uint16_t kBtnB = 0x2000;
static constexpr uint16_t kBtnX = 0x4000;
static constexpr uint16_t kBtnY = 0x8000;

static constexpr int16_t kStickDeadzone = 16000;
static constexpr int64_t kRepeatDelayMs = 380;
static constexpr int64_t kRepeatRateMs = 140;

static InputManager* gActiveInput = nullptr;

static bool isNvdaModifierDown() {
    return ((GetAsyncKeyState(VK_INSERT) & 0x8000) != 0) ||
           ((GetAsyncKeyState(VK_CAPITAL) & 0x8000) != 0);
}

static bool isTargetForegroundWindow(HWND fg, DWORD targetPid) {
    if (!fg || targetPid == 0) return false;
    DWORD fgPid = 0;
    GetWindowThreadProcessId(fg, &fgPid);
    if (fgPid == targetPid) return true;

    // If Windows DWM temporarily wrapped a slow game window in a "Ghost" window, resolve the underlying HWND.
    using HungFromGhostFn = HWND(WINAPI*)(HWND);
    static HungFromGhostFn sHungFromGhost = []() -> HungFromGhostFn {
        HMODULE u32 = GetModuleHandleW(L"user32.dll");
        if (!u32) return nullptr;
        return reinterpret_cast<HungFromGhostFn>(
            reinterpret_cast<void*>(GetProcAddress(u32, "HungWindowFromGhostWindow")));
    }();
    if (sHungFromGhost) {
        HWND realHwnd = sHungFromGhost(fg);
        if (realHwnd) {
            DWORD realPid = 0;
            GetWindowThreadProcessId(realHwnd, &realPid);
            if (realPid == targetPid) return true;
        }
    }
    return false;
}

static LRESULT CALLBACK lowLevelKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode == HC_ACTION && gActiveInput) {
        const auto* kb = reinterpret_cast<const KBDLLHOOKSTRUCT*>(lParam);
        // Never touch injected keys sent by ourselves or assistive tech.
        if ((kb->flags & LLKHF_INJECTED) == 0) {
            bool isDown = (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN);
            bool isUp = (wParam == WM_KEYUP || wParam == WM_SYSKEYUP);
            if (isDown || isUp) {
                bool isExtended = (kb->flags & LLKHF_EXTENDED) != 0;
                bool isAltDown = (kb->flags & LLKHF_ALTDOWN) != 0;
                if (gActiveInput->processHookKey(kb->vkCode, isDown, isExtended, isAltDown)) {
                    return 1; // swallow so Clickteam doesn't react to Escape or stray keys
                }
            }
        }
    }
    return CallNextHookEx(nullptr, nCode, wParam, lParam);
}

InputManager::InputManager() {
    wakeEvent_ = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    rebuildHandledVkTables();
}

InputManager::~InputManager() {
    shutdown();
    if (wakeEvent_) {
        CloseHandle(static_cast<HANDLE>(wakeEvent_));
        wakeEvent_ = nullptr;
    }
}

bool InputManager::init() {
    shutdown();
    HMODULE m = LoadLibraryW(L"xinput1_4.dll");
    if (!m) m = LoadLibraryW(L"xinput1_3.dll");
    if (!m) m = LoadLibraryW(L"xinput9_1_0.dll");
    if (!m) return false;
    getState_ = reinterpret_cast<decltype(getState_)>(reinterpret_cast<void*>(GetProcAddress(m, "XInputGetState")));
    setState_ = reinterpret_cast<decltype(setState_)>(reinterpret_cast<void*>(GetProcAddress(m, "XInputSetState")));
    if (!getState_) {
        FreeLibrary(m);
        return false;
    }
    xinputModule_ = m;
    return true;
}

void InputManager::shutdown() {
    uninstallKeyboardHook();
    if (vibeActive_ && setState_ && connectedController_ >= 0) {
        XInputVibration stop{0, 0};
        setState_(static_cast<unsigned long>(connectedController_), &stop);
        vibeActive_ = false;
    }
    if (xinputModule_) {
        FreeLibrary(static_cast<HMODULE>(xinputModule_));
        xinputModule_ = nullptr;
    }
    getState_ = nullptr;
    setState_ = nullptr;
    connectedController_ = -1;
}

void InputManager::rebuildHandledVkTables() {
    for (int i = 0; i < 256; ++i) {
        nightHandledVk_[i].store(false, std::memory_order_relaxed);
        pauseHandledVk_[i].store(false, std::memory_order_relaxed);
    }

    auto markNight = [&](uint32_t vk) {
        if (vk > 0 && vk < 256 && !isReservedRebindVk(vk)) {
            nightHandledVk_[vk].store(true, std::memory_order_relaxed);
        }
    };
    auto markPause = [&](uint32_t vk) {
        if (vk > 0 && vk < 256 && !isReservedRebindVk(vk)) {
            pauseHandledVk_[vk].store(true, std::memory_order_relaxed);
        }
    };

    // Configured Night bindings
    for (const auto& spec : keybindSpecs()) {
        markNight(keys_.*(spec.field));
    }
    // Non-rebindable fixed Night keys (Escape, Enter for non-office prompts, top-row direct cameras)
    markNight(VK_ESCAPE);
    markNight(VK_RETURN);
    for (uint32_t vk = '0'; vk <= '9'; ++vk) markNight(vk);
    markNight(VK_OEM_MINUS);
    markNight(VK_OEM_4);

    // PauseMenu keys captured ONLY when game window still holds foreground
    markPause(VK_UP);
    markPause(VK_DOWN);
    markPause(VK_LEFT);
    markPause(VK_RIGHT);
    markPause('W');
    markPause('S');
    markPause('A');
    markPause('D');
    markPause(VK_RETURN);
    markPause(VK_SPACE);
    markPause(VK_ESCAPE);
    markPause('R');
    markPause('P');
    markPause(VK_F1);
    markPause(keys_.help);
    markPause(keys_.pause);
}

void InputManager::setKeyBindings(const KeyBindings& keys) {
    keys_ = keys;
    rebuildHandledVkTables();
}

void InputManager::setKeyCaptureMode(bool enabled) {
    keyCaptureMode_ = enabled;
    hasCapturedVk_ = false;
    capturedVk_ = 0;
}

bool InputManager::consumeCapturedKey(uint32_t& outVk) {
    if (!hasCapturedVk_) return false;
    outVk = capturedVk_;
    hasCapturedVk_ = false;
    capturedVk_ = 0;
    return true;
}

void InputManager::setLogPath(const std::string& path) {
    logPath_ = path;
}

void InputManager::logLine(const std::string& msg) const {
    if (logPath_.empty()) return;
    appendDebugLogLineUtf8(logPath_, msg, true);
}

void InputManager::syncAsyncKeySnapshot() {
    for (int vk = 0; vk < 256; ++vk) {
        bool down = (GetAsyncKeyState(vk) & 0x8000) != 0;
        prevAsyncKeyDown_[vk] = down;
        // Swallowed keys never reach GetAsyncKeyState, so remember them as held ourselves across mode switches.
        hookKeyDown_[vk] = down || hookSwallowed_[vk].load(std::memory_order_relaxed);
        asyncPendingDownAtMs_[vk] = 0;
        fallbackFiredDown_[vk] = false;
    }
    hookLCtrlDown_.store((GetAsyncKeyState(VK_LCONTROL) & 0x8000) != 0, std::memory_order_relaxed);
    hookRCtrlDown_.store((GetAsyncKeyState(VK_RCONTROL) & 0x8000) != 0, std::memory_order_relaxed);
}

void InputManager::setMode(InputMode mode) {
    if (mode_ == mode) return;
    mode_ = mode;
    int modeInt = (mode == InputMode::Night) ? 1 : (mode == InputMode::PauseMenu ? 2 : 0);
    inputModeAtomic_.store(modeInt);
    heldDir_ = 0;
    prevLtDown_ = false;
    prevRtDown_ = false;
    wasTargetForeground_ = false;
    syncAsyncKeySnapshot();
    keyQueue_.clear();
    {
        std::lock_guard<std::mutex> lk(hookQueueMutex_);
        hookRawQueue_.clear();
    }
    if (mode_ == InputMode::Menu) {
        uninstallKeyboardHook();
    } else if (hookTargetPid_ != 0) {
        installKeyboardHook();
    }
}

void InputManager::setHookTargetPid(uint32_t pid) {
    hookTargetPid_ = pid;
    hookTargetPidAtomic_.store(pid);
    loggedFirstHookKey_.store(false);
    wasTargetForeground_ = false;
    syncAsyncKeySnapshot();
    if (pid == 0) {
        uninstallKeyboardHook();
    } else if (mode_ == InputMode::Night || mode_ == InputMode::PauseMenu) {
        installKeyboardHook();
    }
}

void InputManager::hookThreadMain() {
    // Force Win32 message queue creation immediately on this dedicated hook thread.
    MSG msg{};
    PeekMessageW(&msg, nullptr, WM_USER, WM_USER, PM_NOREMOVE);
    for (auto& held : hookSwallowed_) held.store(false, std::memory_order_relaxed);
    screenReaderInsertDown_.store(false, std::memory_order_relaxed);
    screenReaderCapsDown_.store(false, std::memory_order_relaxed);
    hookThreadId_.store(GetCurrentThreadId());

    HHOOK hh = SetWindowsHookExW(WH_KEYBOARD_LL, lowLevelKeyboardProc, GetModuleHandleW(nullptr), 0);
    if (!hh) {
        DWORD err = GetLastError();
        hookInstalled_.store(false);
        char buf[128];
        std::snprintf(buf, sizeof(buf), "input hook thread: FAILED err=%lu", err);
        logLine(buf);
        hookThreadId_.store(0);
        return;
    }

    hookInstalled_.store(true);
    logLine("input hook thread: installed OK");

    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (msg.message == WM_QUIT) break;
    }

    UnhookWindowsHookEx(hh);
    hookInstalled_.store(false);
    hookThreadId_.store(0);
    logLine("input hook thread: stopped");
}

void InputManager::installKeyboardHook() {
    if (hookThread_.joinable() && hookInstalled_.load()) return;
    if (hookThread_.joinable()) {
        uninstallKeyboardHook();
    }
    if (hookTargetPid_ == 0) return;

    gActiveInput = this;
    hookInstalled_.store(false);
    hookThreadId_.store(0);
    hookThread_ = std::thread([this]() { hookThreadMain(); });

    // Wait briefly (max 150 ms) so hookInstalled_ is settled immediately.
    for (int i = 0; i < 30; ++i) {
        if (hookInstalled_.load()) break;
        if (i > 2 && hookThreadId_.load() == 0 && !hookInstalled_.load()) {
            // Either still initializing or failed fast
            Sleep(5);
            continue;
        }
        Sleep(5);
    }
}

void InputManager::uninstallKeyboardHook() {
    uint32_t tid = hookThreadId_.load();
    if (tid != 0) {
        PostThreadMessageW(tid, WM_QUIT, 0, 0);
    }
    if (hookThread_.joinable()) {
        hookThread_.join();
    }
    hookInstalled_.store(false);
    hookThreadId_.store(0);
    for (auto& held : hookSwallowed_) held.store(false, std::memory_order_relaxed);
    screenReaderInsertDown_.store(false, std::memory_order_relaxed);
    screenReaderCapsDown_.store(false, std::memory_order_relaxed);
    if (gActiveInput == this) {
        gActiveInput = nullptr;
    }
}

void InputManager::queueHookEvent(uint32_t vk, bool isDown) {
    lastHookKeyMs_.store(static_cast<int64_t>(GetTickCount64()));
    {
        std::lock_guard<std::mutex> lk(hookQueueMutex_);
        hookRawQueue_.emplace_back(vk, isDown);
    }
    if (wakeEvent_) SetEvent(static_cast<HANDLE>(wakeEvent_));
}

bool InputManager::processHookKey(uint32_t vk, bool isDown, bool isExtended, bool isAltDown) {
    // Runs on the dedicated WH_KEYBOARD_LL thread: MUST return immediately with zero blocking/RPC!
    int modeInt = inputModeAtomic_.load();
    if (modeInt == 0) return false;
    uint32_t targetPid = hookTargetPidAtomic_.load();
    if (targetPid == 0) return false;

    if (vk == VK_INSERT) screenReaderInsertDown_.store(isDown, std::memory_order_relaxed);
    if (vk == VK_CAPITAL) screenReaderCapsDown_.store(isDown, std::memory_order_relaxed);
    if (vk == VK_LCONTROL) hookLCtrlDown_.store(isDown, std::memory_order_relaxed);
    else if (vk == VK_RCONTROL) hookRCtrlDown_.store(isDown, std::memory_order_relaxed);
    else if (vk == VK_CONTROL) {
        hookLCtrlDown_.store(isDown, std::memory_order_relaxed);
        hookRCtrlDown_.store(isDown, std::memory_order_relaxed);
    }

    if (vk < 256 && hookSwallowed_[vk].load(std::memory_order_relaxed)) {
        // The game never saw this key go down: always finish its key-up regardless of active modifier or focus
        // so held lights never stick and the next press is never dropped as an auto-repeat.
        if (!isDown) {
            hookSwallowed_[vk].store(false, std::memory_order_relaxed);
            queueHookEvent(vk, false);
            return true;
        }
        if (isTargetForegroundWindow(GetForegroundWindow(), targetPid)) {
            queueHookEvent(vk, true);
            return true;
        }
        return false;
    }

    // Only capture when target game window is foreground.
    HWND fg = GetForegroundWindow();
    if (!isTargetForegroundWindow(fg, targetPid)) return false;

    return processHookKeyAssumingTargetForeground(vk, isDown, isExtended, isAltDown);
}

bool InputManager::processHookKeyAssumingTargetForeground(uint32_t vk, bool isDown, bool /*isExtended*/, bool isAltDown) {
    int modeInt = inputModeAtomic_.load();
    if (modeInt == 0) return false;

    if (vk == VK_INSERT) screenReaderInsertDown_.store(isDown, std::memory_order_relaxed);
    if (vk == VK_CAPITAL) screenReaderCapsDown_.store(isDown, std::memory_order_relaxed);

    if (vk < 256 && hookSwallowed_[vk].load(std::memory_order_relaxed)) {
        if (!isDown) hookSwallowed_[vk].store(false, std::memory_order_relaxed);
        queueHookEvent(vk, isDown);
        return true;
    }

    // Never interfere with NVDA modifiers, bare Shift, Windows key, or Alt+Tab / Alt combos.
    if (vk == VK_INSERT || vk == VK_CAPITAL || vk == VK_LWIN || vk == VK_RWIN) return false;
    if (vk == VK_SHIFT || vk == VK_LSHIFT || vk == VK_RSHIFT) return false;
    if (screenReaderInsertDown_.load(std::memory_order_relaxed) ||
        screenReaderCapsDown_.load(std::memory_order_relaxed) ||
        isNvdaModifierDown()) return false;
    if (isAltDown || vk == VK_LMENU || vk == VK_RMENU || vk == VK_MENU) return false;

    int64_t t = static_cast<int64_t>(GetTickCount64());

    // Never touch or enqueue Ctrl: leave it 100% free for NVDA / screen readers.
    // Only track press/release state so Ctrl+P cannot trigger Clickteam's native IDA_ACCEL pause dialog.
    if (vk == VK_CONTROL || vk == VK_LCONTROL || vk == VK_RCONTROL) {
        if (vk == VK_LCONTROL) hookLCtrlDown_.store(isDown, std::memory_order_relaxed);
        else if (vk == VK_RCONTROL) hookRCtrlDown_.store(isDown, std::memory_order_relaxed);
        else {
            hookLCtrlDown_.store(isDown, std::memory_order_relaxed);
            hookRCtrlDown_.store(isDown, std::memory_order_relaxed);
        }
        lastHookKeyMs_.store(t);
        return false;
    }

    if (vk >= 256) return false;
    bool handled = (modeInt == 1)
        ? nightHandledVk_[vk].load(std::memory_order_relaxed)
        : pauseHandledVk_[vk].load(std::memory_order_relaxed);
    if (!handled) {
        // Always block Ctrl+P from reaching Clickteam's built-in IDA_ACCEL native pause shortcut
        // even if the user rebound keys_.pause to another key.
        bool ctrlHeld = hookLCtrlDown_.load(std::memory_order_relaxed) ||
                        hookRCtrlDown_.load(std::memory_order_relaxed) ||
                        ((GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0);
        if (vk == 'P' && ctrlHeld) {
            lastHookKeyMs_.store(t);
            return true;
        }
        return false;
    }

    queueHookEvent(vk, isDown);
    if (!isDown) return false; // its key-down was not swallowed by us, so let the release pass through too
    hookSwallowed_[vk].store(true, std::memory_order_relaxed);
    return true;
}

void InputManager::pollAsyncKeyFallback(int64_t nowMs) {
    if ((mode_ != InputMode::Night && mode_ != InputMode::PauseMenu) || hookTargetPid_ == 0) {
        wasTargetForeground_ = false;
        return;
    }

    HWND fg = GetForegroundWindow();
    if (!fg) {
        wasTargetForeground_ = false;
        std::memset(asyncPendingDownAtMs_, 0, sizeof(asyncPendingDownAtMs_));
        return;
    }
    if (!isTargetForegroundWindow(fg, hookTargetPid_)) {
        wasTargetForeground_ = false;
        screenReaderInsertDown_.store(false, std::memory_order_relaxed);
        screenReaderCapsDown_.store(false, std::memory_order_relaxed);
        std::memset(asyncPendingDownAtMs_, 0, sizeof(asyncPendingDownAtMs_));
        std::memset(prevAsyncKeyDown_, 0, sizeof(prevAsyncKeyDown_));
        std::memset(fallbackFiredDown_, 0, sizeof(fallbackFiredDown_));
        return;
    }

    // Just regained foreground (e.g., resuming from Pause): snapshot held keys so Enter/Space don't fire phantoms.
    if (!wasTargetForeground_) {
        wasTargetForeground_ = true;
        syncAsyncKeySnapshot();
        return;
    }

    if (isNvdaModifierDown() ||
        (GetAsyncKeyState(VK_MENU) & 0x8000) != 0 ||
        (GetAsyncKeyState(VK_LWIN) & 0x8000) != 0 ||
        (GetAsyncKeyState(VK_RWIN) & 0x8000) != 0) {
        return;
    }

    bool hookUp = hookInstalled_.load();
    int64_t tickNow = static_cast<int64_t>(GetTickCount64());
    int64_t sinceHookMs = tickNow - lastHookKeyMs_.load();
    bool isNight = (mode_ == InputMode::Night);

    for (uint32_t vk = 1; vk < 256; ++vk) {
        bool tracked = isNight ? nightHandledVk_[vk].load(std::memory_order_relaxed)
                               : pauseHandledVk_[vk].load(std::memory_order_relaxed);
        if (!tracked) {
            asyncPendingDownAtMs_[vk] = 0;
            continue;
        }
        bool down = (GetAsyncKeyState(static_cast<int>(vk)) & 0x8000) != 0;
        bool prev = prevAsyncKeyDown_[vk];
        if (down && !prev) {
            if (!hookUp) {
                fallbackFiredDown_[vk] = true;
                if (isNight) mapNightKeyDown(vk, false);
                else mapMenuKeyDown(vk, false);
                if ((nowMs - lastFallbackRestartMs_) > 3000) {
                    lastFallbackRestartMs_ = nowMs;
                    ++fallbackRestartCount_;
                    char fbuf[128];
                    std::snprintf(fbuf, sizeof(fbuf),
                                  "input fallback: hook not installed (vk=0x%02X) — retrying install", vk);
                    logLine(fbuf);
                    installKeyboardHook();
                }
            } else {
                // Grace period so a healthy LL hook delivers the event first (avoids race/double-fire).
                asyncPendingDownAtMs_[vk] = nowMs;
            }
        } else if (down && prev && hookUp && asyncPendingDownAtMs_[vk] > 0) {
            if ((nowMs - asyncPendingDownAtMs_[vk]) >= 140 && sinceHookMs >= 140) {
                asyncPendingDownAtMs_[vk] = 0;
                fallbackFiredDown_[vk] = true;
                if (isNight) mapNightKeyDown(vk, false);
                else mapMenuKeyDown(vk, false);
                if ((nowMs - lastFallbackRestartMs_) > 3000) {
                    lastFallbackRestartMs_ = nowMs;
                    ++fallbackRestartCount_;
                    char fbuf[128];
                    std::snprintf(fbuf, sizeof(fbuf),
                                  "input fallback triggered via GetAsyncKeyState vk=0x%02X — restarting hook thread", vk);
                    logLine(fbuf);
                    uninstallKeyboardHook();
                    installKeyboardHook();
                }
            }
        } else if (!down) {
            asyncPendingDownAtMs_[vk] = 0;
            if (prev && fallbackFiredDown_[vk]) {
                fallbackFiredDown_[vk] = false;
                if (isNight) mapNightKeyUp(vk);
            }
        }
        prevAsyncKeyDown_[vk] = down;
    }
}

void InputManager::handleKeyDown(uint32_t vk, bool repeat) {
    if (keyCaptureMode_) {
        if (!repeat) {
            capturedVk_ = vk;
            hasCapturedVk_ = true;
        }
        return;
    }
    if (mode_ == InputMode::Menu || mode_ == InputMode::PauseMenu) {
        mapMenuKeyDown(vk, repeat);
    } else {
        mapNightKeyDown(vk, repeat);
    }
}

void InputManager::handleKeyUp(uint32_t vk) {
    if (mode_ == InputMode::Night) {
        mapNightKeyUp(vk);
    }
}

void InputManager::mapMenuKeyDown(uint32_t vk, bool repeat) {
    // Deliberately avoids NVDA modifiers (VK_INSERT, VK_CAPITAL).
    switch (vk) {
    case VK_UP:
    case 'W':
        keyQueue_.push_back(Action::Up);
        break;
    case VK_DOWN:
    case 'S':
        keyQueue_.push_back(Action::Down);
        break;
    case VK_LEFT:
    case 'A':
        keyQueue_.push_back(Action::Left);
        break;
    case VK_RIGHT:
    case 'D':
        keyQueue_.push_back(Action::Right);
        break;
    case VK_RETURN:
    case VK_SPACE:
        if (!repeat) keyQueue_.push_back(Action::Confirm);
        break;
    case VK_ESCAPE:
        if (!repeat) keyQueue_.push_back(Action::Back);
        break;
    case 'R':
        if (!repeat) keyQueue_.push_back(Action::Repeat);
        break;
    case VK_F1:
        if (!repeat) keyQueue_.push_back(Action::Help);
        break;
    case 'P':
        if (!repeat) keyQueue_.push_back(Action::Pause);
        break;
    default:
        if (mode_ == InputMode::PauseMenu) {
            if (vk == keys_.help && !repeat) {
                keyQueue_.push_back(Action::Help);
                break;
            }
            if (vk == keys_.pause && !repeat) {
                keyQueue_.push_back(Action::Pause);
                break;
            }
        }
        break;
    }
}

void InputManager::mapNightKeyDown(uint32_t vk, bool repeat) {
    // Never swallow/act on NVDA modifiers, bare Shift, or Ctrl (reserved exclusively for NVDA/screen readers).
    if (vk == VK_INSERT || vk == VK_CAPITAL ||
        vk == VK_SHIFT || vk == VK_LSHIFT || vk == VK_RSHIFT ||
        vk == VK_CONTROL || vk == VK_LCONTROL || vk == VK_RCONTROL) return;
    if (isNvdaModifierDown()) return;

    if (repeat) return;

    // 1. Check user-configurable bindings first (single clean key per action).
    if (vk == keys_.lookLeft)      { keyQueue_.push_back(Action::LookLeft); return; }
    if (vk == keys_.lookRight)     { keyQueue_.push_back(Action::LookRight); return; }
    if (vk == keys_.lookCenter)    { keyQueue_.push_back(Action::LookCenter); return; }
    if (vk == keys_.toggleMonitor) { keyQueue_.push_back(Action::ToggleMonitor); return; }
    if (vk == keys_.door)          { keyQueue_.push_back(Action::ContextDoor); return; }
    if (vk == keys_.light)         { keyQueue_.push_back(Action::LightContextDown); return; }
    if (vk == keys_.muteCall)      { keyQueue_.push_back(Action::MuteCall); return; }
    if (vk == keys_.queryTime)     { keyQueue_.push_back(Action::QueryTime); return; }
    if (vk == keys_.queryPower)    { keyQueue_.push_back(Action::QueryPower); return; }
    if (vk == keys_.queryStatus)   { keyQueue_.push_back(Action::QueryStatus); return; }
    if (vk == keys_.describeScene) { keyQueue_.push_back(Action::DescribeScene); return; }
    if (vk == keys_.callTranscript){ keyQueue_.push_back(Action::CallTranscript); return; }
    if (vk == keys_.tacticalHint)  { keyQueue_.push_back(Action::TacticalHint); return; }
    if (vk == keys_.honkNose)      { keyQueue_.push_back(Action::HonkNose); return; }
    if (vk == keys_.repeat)        { keyQueue_.push_back(Action::Repeat); return; }
    if (vk == keys_.help)          { keyQueue_.push_back(Action::Help); return; }
    if (vk == keys_.pause)         { keyQueue_.push_back(Action::Pause); return; }

    // 2. Fixed Escape (close monitor / pause) and Enter (confirm non-office screens only).
    if (vk == VK_ESCAPE) {
        keyQueue_.push_back(Action::Back);
        return;
    }
    if (vk == VK_RETURN) {
        keyQueue_.push_back(Action::Confirm);
        return;
    }

    // 3. Top-row direct camera jumps (1..9, 0, minus / Spanish VK_OEM_4). No numpad duplicates.
    switch (vk) {
    case '1': keyQueue_.push_back(Action::CamDirect1); break;
    case '2': keyQueue_.push_back(Action::CamDirect2); break;
    case '3': keyQueue_.push_back(Action::CamDirect3); break;
    case '4': keyQueue_.push_back(Action::CamDirect4); break;
    case '5': keyQueue_.push_back(Action::CamDirect5); break;
    case '6': keyQueue_.push_back(Action::CamDirect6); break;
    case '7': keyQueue_.push_back(Action::CamDirect7); break;
    case '8': keyQueue_.push_back(Action::CamDirect8); break;
    case '9': keyQueue_.push_back(Action::CamDirect9); break;
    case '0': keyQueue_.push_back(Action::CamDirect10); break;
    case VK_OEM_MINUS:
    case VK_OEM_4:
        keyQueue_.push_back(Action::CamDirect11);
        break;
    default:
        break;
    }
}

void InputManager::mapNightKeyUp(uint32_t vk) {
    if (vk == keys_.light) {
        keyQueue_.push_back(Action::LightContextUp);
    }
}

void InputManager::vibrate(int64_t nowMs, int durationMs, float leftMotor, float rightMotor) {
    if (!vibrationEnabled_ || !setState_ || connectedController_ < 0 || durationMs <= 0) return;
    XInputVibration vib{};
    vib.leftMotorSpeed = static_cast<uint16_t>(std::clamp(leftMotor, 0.0f, 1.0f) * 65535.0f);
    vib.rightMotorSpeed = static_cast<uint16_t>(std::clamp(rightMotor, 0.0f, 1.0f) * 65535.0f);
    setState_(static_cast<unsigned long>(connectedController_), &vib);
    vibeActive_ = true;
    vibeUntilMs_ = nowMs + durationMs;
}

void InputManager::pollMenuGamepad(int64_t nowMs, uint16_t cur, uint16_t pressed, int16_t lx, int16_t ly, std::vector<Action>& out) {
    if (pressed & kBtnA) out.push_back(Action::Confirm);
    if (pressed & kBtnB) out.push_back(Action::Back);
    if (pressed & kBtnY) out.push_back(Action::Repeat);
    if (pressed & kBtnX) out.push_back(Action::Silence);
    if (pressed & kBtnStart) out.push_back(Action::Pause);
    if (pressed & kBtnBack) out.push_back(Action::Help);

    int dir = 0;
    if ((cur & kDPadUp) || ly > kStickDeadzone) dir = 1;
    else if ((cur & kDPadDown) || ly < -kStickDeadzone) dir = 2;
    else if ((cur & kDPadLeft) || lx < -kStickDeadzone) dir = 3;
    else if ((cur & kDPadRight) || lx > kStickDeadzone) dir = 4;

    if (dir == 0) {
        heldDir_ = 0;
    } else if (dir != heldDir_) {
        heldDir_ = dir;
        dirNextRepeatMs_ = nowMs + kRepeatDelayMs;
        if (dir == 1) out.push_back(Action::Up);
        else if (dir == 2) out.push_back(Action::Down);
        else if (dir == 3) out.push_back(Action::Left);
        else if (dir == 4) out.push_back(Action::Right);
    } else if (nowMs >= dirNextRepeatMs_) {
        dirNextRepeatMs_ = nowMs + kRepeatRateMs;
        if (dir == 1) out.push_back(Action::Up);
        else if (dir == 2) out.push_back(Action::Down);
        else if (dir == 3) out.push_back(Action::Left);
        else if (dir == 4) out.push_back(Action::Right);
    }
}

void InputManager::pollNightGamepad(int64_t /*nowMs*/, uint16_t cur, uint16_t pressed, uint16_t released,
                                    uint8_t /*lt*/, uint8_t /*rt*/, int16_t lx, int16_t /*ly*/, std::vector<Action>& out) {
    // Directional left/right (edge-triggered for stepped turns / camera switches).
    int dir = 0;
    if ((cur & kDPadLeft) || lx < -kStickDeadzone) dir = 3;
    else if ((cur & kDPadRight) || lx > kStickDeadzone) dir = 4;

    if (dir != heldDir_) {
        heldDir_ = dir;
        if (dir == 3) out.push_back(Action::LookLeft);
        else if (dir == 4) out.push_back(Action::LookRight);
    }

    if (pressed & kDPadUp) out.push_back(Action::QueryTime);
    if (pressed & kDPadDown) out.push_back(Action::QueryPower);
    if (pressed & kBtnBack) out.push_back(Action::QueryStatus);
    if (pressed & kBtnR3) out.push_back(Action::DescribeScene);
    if (pressed & kBtnL3) out.push_back(Action::MuteCall);
    if (pressed & kBtnStart) out.push_back(Action::Pause);

    if (pressed & kBtnA) out.push_back(Action::ContextDoor);
    if (pressed & kBtnB) out.push_back(Action::CloseMonitor);
    if (pressed & kBtnY) out.push_back(Action::ToggleMonitor);
    if (pressed & kBtnX) out.push_back(Action::LightContextDown);
    if (released & kBtnX) out.push_back(Action::LightContextUp);
}

void InputManager::processDrainedHookEvent(uint32_t vk, bool isDown) {
    bool isRepeat = false;
    if (vk < 256) {
        if (isDown) {
            isRepeat = hookKeyDown_[vk];
            hookKeyDown_[vk] = true;
        } else {
            hookKeyDown_[vk] = false;
        }
        prevAsyncKeyDown_[vk] = isDown;
        asyncPendingDownAtMs_[vk] = 0;
        fallbackFiredDown_[vk] = false;
    }
    if (!loggedFirstHookKey_.exchange(true)) {
        char buf[96];
        std::snprintf(buf, sizeof(buf), "input hook: first key captured vk=0x%X down=%d", vk, isDown ? 1 : 0);
        logLine(buf);
    }
    if (mode_ == InputMode::PauseMenu) {
        if (isDown) mapMenuKeyDown(vk, isRepeat);
        return;
    }
    if (isDown) mapNightKeyDown(vk, isRepeat);
    else mapNightKeyUp(vk);
}

void InputManager::poll(int64_t nowMs, std::vector<Action>& outActions) {
    // 0. Drain raw events pushed by the dedicated WH_KEYBOARD_LL thread.
    std::vector<std::pair<uint32_t, bool>> drained;
    {
        std::lock_guard<std::mutex> lk(hookQueueMutex_);
        if (!hookRawQueue_.empty()) {
            drained.swap(hookRawQueue_);
        }
    }
    for (const auto& ev : drained) {
        processDrainedHookEvent(ev.first, ev.second);
    }

    // 0b. Automatic GetAsyncKeyState fallback if Windows ever drops the LL hook.
    pollAsyncKeyFallback(nowMs);

    // 1. Flush queued keyboard actions.
    if (!keyQueue_.empty()) {
        for (Action a : keyQueue_) outActions.push_back(a);
        keyQueue_.clear();
    }

    // 2. Stop active vibration when duration elapsed.
    if (vibeActive_ && nowMs >= vibeUntilMs_) {
        if (setState_ && connectedController_ >= 0) {
            XInputVibration stop{0, 0};
            setState_(static_cast<unsigned long>(connectedController_), &stop);
        }
        vibeActive_ = false;
    }

    // 3. Poll XInput gamepad.
    if (!getState_) return;
    XInputState st{};
    int found = -1;
    if (connectedController_ >= 0 && getState_(static_cast<unsigned long>(connectedController_), &st) == 0) {
        found = connectedController_;
    } else if (nextPadScanMs_ == 0) {
        // Initial scan across all 4 XInput slots at startup.
        nextPadScanMs_ = nowMs + 500;
        for (unsigned long i = 0; i < 4; ++i) {
            if (getState_(i, &st) == 0) {
                found = static_cast<int>(i);
                break;
            }
        }
    } else if (nowMs >= nextPadScanMs_) {
        // Probing empty XInput slots on Windows stalls HID for 1-3 ms; scan one slot every 500 ms while unplugged.
        nextPadScanMs_ = nowMs + 500;
        if (getState_(static_cast<unsigned long>(nextPadSlot_), &st) == 0) {
            found = nextPadSlot_;
        }
        nextPadSlot_ = (nextPadSlot_ + 1) % 4;
    }
    if (found < 0) {
        connectedController_ = -1;
        prevButtons_ = 0;
        prevLtDown_ = false;
        prevRtDown_ = false;
        heldDir_ = 0;
        return;
    }
    connectedController_ = found;

    uint16_t cur = st.gamepad.buttons;
    uint16_t pressed = static_cast<uint16_t>(cur & ~prevButtons_);
    uint16_t released = static_cast<uint16_t>(~cur & prevButtons_);
    prevButtons_ = cur;

    if (mode_ == InputMode::Menu || mode_ == InputMode::PauseMenu) {
        pollMenuGamepad(nowMs, cur, pressed, st.gamepad.thumbLX, st.gamepad.thumbLY, outActions);
    } else {
        pollNightGamepad(nowMs, cur, pressed, released,
                         st.gamepad.leftTrigger, st.gamepad.rightTrigger,
                         st.gamepad.thumbLX, st.gamepad.thumbLY, outActions);
    }
}

} // namespace fa
