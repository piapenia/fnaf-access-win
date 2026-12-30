#include "speech.h"
#include "prefs.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <objbase.h>
#include <sapi.h>

#include <algorithm>
#include <chrono>
#include <cstring>
#include <cwctype>
#include <future>
#include <mutex>
#include <utility>

namespace fa {

int64_t nowMs() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

std::wstring SpeechBackend::utf8ToWide(const std::string& s) {
    if (s.empty()) return {};
    int needed = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    if (needed <= 0) return {};
    std::wstring out(static_cast<size_t>(needed), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), out.data(), needed);
    return out;
}

size_t SpeechBackend::countUtf8Codepoints(const std::string& s) {
    size_t count = 0;
    for (unsigned char b : s) {
        if ((b & 0xC0u) != 0x80u) {
            ++count;
        }
    }
    return count;
}

static std::wstring exeDir() {
    return getExecutableDirWide();
}

static HMODULE loadBesideExe(const wchar_t* dllName) {
    std::wstring full = exeDir() + L"\\" + dllName;
    HMODULE h = LoadLibraryW(full.c_str());
    if (h) return h;
    return LoadLibraryW(dllName);
}

struct PinnedTolkApi {
    HMODULE mod = nullptr;
    void (*load)() = nullptr;
    void (*unload)() = nullptr;
    void (*trySAPI)(bool) = nullptr;
    void (*preferSAPI)(bool) = nullptr;
    bool (*output)(const wchar_t*, bool) = nullptr;
    bool (*braille)(const wchar_t*) = nullptr;
    bool (*silence)() = nullptr;
    bool (*isSpeaking)() = nullptr;
    const wchar_t* (*detect)() = nullptr;
    bool ready = false;
};

// Pin tolk.dll once for the lifetime of the process: static-Prism builds of tolk.dll spawn
// background WinRT/COM worker threads during Tolk_Load() that crash if Tolk_Unload()/FreeLibrary()
// and Tolk_Load() are cycled at runtime (e.g. when toggling Voice Engine in Options).
static const PinnedTolkApi& getPinnedTolk() {
    static PinnedTolkApi sApi;
    static std::once_flag sOnce;
    std::call_once(sOnce, []() {
        HMODULE t = loadBesideExe(L"tolk.dll");
        if (!t) return;
        sApi.load = reinterpret_cast<decltype(sApi.load)>(reinterpret_cast<void*>(GetProcAddress(t, "Tolk_Load")));
        sApi.unload = reinterpret_cast<decltype(sApi.unload)>(reinterpret_cast<void*>(GetProcAddress(t, "Tolk_Unload")));
        sApi.trySAPI = reinterpret_cast<decltype(sApi.trySAPI)>(reinterpret_cast<void*>(GetProcAddress(t, "Tolk_TrySAPI")));
        sApi.preferSAPI = reinterpret_cast<decltype(sApi.preferSAPI)>(reinterpret_cast<void*>(GetProcAddress(t, "Tolk_PreferSAPI")));
        sApi.output = reinterpret_cast<decltype(sApi.output)>(reinterpret_cast<void*>(GetProcAddress(t, "Tolk_Output")));
        sApi.braille = reinterpret_cast<decltype(sApi.braille)>(reinterpret_cast<void*>(GetProcAddress(t, "Tolk_Braille")));
        sApi.silence = reinterpret_cast<decltype(sApi.silence)>(reinterpret_cast<void*>(GetProcAddress(t, "Tolk_Silence")));
        sApi.isSpeaking = reinterpret_cast<decltype(sApi.isSpeaking)>(reinterpret_cast<void*>(GetProcAddress(t, "Tolk_IsSpeaking")));
        sApi.detect = reinterpret_cast<decltype(sApi.detect)>(reinterpret_cast<void*>(GetProcAddress(t, "Tolk_DetectScreenReader")));
        if (sApi.load && sApi.output && sApi.silence) {
            // Keep Tolk dedicated to real screen readers (NVDA, JAWS, Narrator, etc.); when no screen reader
            // is active, our own lazy ISpVoice fallback speaks while honoring user SAPI rate & volume sliders.
            if (sApi.trySAPI) sApi.trySAPI(false);
            if (sApi.preferSAPI) sApi.preferSAPI(false);
            sApi.load();
            sApi.mod = t;
            sApi.ready = true;
        } else {
            FreeLibrary(t);
            sApi = PinnedTolkApi{};
        }
    });
    return sApi;
}

SpeechBackend::SpeechBackend() = default;

SpeechBackend::~SpeechBackend() {
    shutdown();
}

void SpeechBackend::ensureWorker() {
    if (worker_.joinable()) return;
    wakeEvent_ = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    quitWorker_ = false;
    worker_ = std::thread([this]() { workerMain(); });
}

void SpeechBackend::stopWorker() {
    if (!worker_.joinable()) return;
    {
        std::lock_guard<std::mutex> lk(jobMutex_);
        quitWorker_ = true;
    }
    if (wakeEvent_) SetEvent(static_cast<HANDLE>(wakeEvent_));
    worker_.join();
    if (wakeEvent_) {
        CloseHandle(static_cast<HANDLE>(wakeEvent_));
        wakeEvent_ = nullptr;
    }
}

void SpeechBackend::workerMain() {
    HANDLE wake = static_cast<HANDLE>(wakeEvent_);
    for (;;) {
        Job job;
        bool quit = false;
        {
            std::lock_guard<std::mutex> lk(jobMutex_);
            if (!jobs_.empty()) {
                job = std::move(jobs_.front());
                jobs_.pop_front();
            } else {
                quit = quitWorker_;
            }
        }
        if (job.run) {
            job.run();
            continue;
        }
        if (quit) return;
        // Pump messages on this dedicated single-threaded COM apartment for SAPI 5.
        MsgWaitForMultipleObjects(1, &wake, FALSE, INFINITE, QS_ALLINPUT);
        MSG msg{};
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
}

void SpeechBackend::post(bool speech, bool dropPendingSpeech, std::function<void()> fn) {
    {
        std::lock_guard<std::mutex> lk(jobMutex_);
        if (dropPendingSpeech) {
            for (auto it = jobs_.begin(); it != jobs_.end();) {
                it = it->speech ? jobs_.erase(it) : (it + 1);
            }
        }
        jobs_.push_back(Job{speech, std::move(fn)});
    }
    if (wakeEvent_) SetEvent(static_cast<HANDLE>(wakeEvent_));
}

void SpeechBackend::runSync(std::function<void()> fn) {
    std::promise<void> done;
    auto finished = done.get_future();
    post(false, false, [&]() {
        fn();
        done.set_value();
    });
    finished.wait();
}

bool SpeechBackend::init(bool preferTolk) {
    ensureWorker();
    bool ok = false;
    runSync([&]() { ok = initNow(preferTolk); });
    return ok;
}

bool SpeechBackend::initWithMode(int mode) {
    if (mode != 1) {
        return init(true);
    }
    ensureWorker();
    bool ok = false;
    runSync([&]() {
        shutdownNow();
        if (ensureSapiVoiceNow()) {
            kind_.store(BackendKind::Sapi5);
            ok = true;
        } else {
            ok = initNow(true);
        }
    });
    return ok;
}

bool SpeechBackend::ensureSapiVoice() {
    ensureWorker();
    bool ok = false;
    runSync([&]() { ok = ensureSapiVoiceNow(); });
    return ok;
}

void SpeechBackend::applySapiSettings(float rate, float volume) {
    if (worker_.joinable()) {
        post(false, false, [this, rate, volume]() { applySapiSettingsNow(rate, volume); });
    } else {
        applySapiSettingsNow(rate, volume);
    }
}

void SpeechBackend::shutdown() {
    if (!worker_.joinable()) {
        shutdownNow();
        return;
    }
    runSync([this]() { shutdownNow(); });
    stopWorker();
}

bool SpeechBackend::speak(const std::string& utf8Text, bool interrupt) {
    if (utf8Text.empty() || kind_.load() == BackendKind::None || !worker_.joinable()) return false;
    std::wstring w = utf8ToWide(utf8Text);
    if (w.empty()) return false;
    post(true, interrupt, [this, w = std::move(w), interrupt]() { speakNow(w, interrupt); });
    return true;
}

bool SpeechBackend::braille(const std::string& utf8Text) {
    if (utf8Text.empty() || kind_.load() == BackendKind::None || !worker_.joinable()) return false;
    std::wstring w = utf8ToWide(utf8Text);
    if (w.empty()) return false;
    post(false, false, [this, w = std::move(w)]() { brailleNow(w); });
    return true;
}

void SpeechBackend::stop() {
    if (!worker_.joinable()) return;
    post(true, true, [this]() { stopNow(); });
}

bool SpeechBackend::isNvdaRunning() {
    if (!worker_.joinable()) return false;
    bool running = false;
    runSync([&]() { running = isNvdaRunningNow(); });
    return running;
}

std::string SpeechBackend::name() {
    if (!worker_.joinable()) return "none";
    std::string n;
    runSync([&]() { n = nameNow(); });
    return n;
}

bool SpeechBackend::initNow(bool preferTolk) {
    shutdownNow();

    // 1. Try Tolk (multi-screen-reader support: NVDA, JAWS, Narrator, etc., pinned process-wide).
    if (preferTolk) {
        const PinnedTolkApi& t = getPinnedTolk();
        if (t.ready) {
            tolkModule_ = t.mod;
            tolkLoad_ = t.load;
            tolkUnload_ = t.unload;
            tolkTrySAPI_ = t.trySAPI;
            tolkPreferSAPI_ = t.preferSAPI;
            tolkOutput_ = t.output;
            tolkBraille_ = t.braille;
            tolkSilence_ = t.silence;
            tolkIsSpeaking_ = t.isSpeaking;
            tolkDetect_ = t.detect;
            kind_.store(BackendKind::Tolk);
            return true;
        }
    }

    // 2. Try direct NVDA Controller Client 64-bit.
    HMODULE n = loadBesideExe(L"nvdaControllerClient64.dll");
    if (n) {
        nvdaTest_ = reinterpret_cast<decltype(nvdaTest_)>(reinterpret_cast<void*>(GetProcAddress(n, "nvdaController_testIfRunning")));
        nvdaSpeak_ = reinterpret_cast<decltype(nvdaSpeak_)>(reinterpret_cast<void*>(GetProcAddress(n, "nvdaController_speakText")));
        nvdaBraille_ = reinterpret_cast<decltype(nvdaBraille_)>(reinterpret_cast<void*>(GetProcAddress(n, "nvdaController_brailleMessage")));
        nvdaCancel_ = reinterpret_cast<decltype(nvdaCancel_)>(reinterpret_cast<void*>(GetProcAddress(n, "nvdaController_cancelSpeech")));
        if (nvdaTest_ && nvdaSpeak_ && nvdaCancel_) {
            nvdaModule_ = n;
            if (nvdaTest_() == 0) {
                kind_.store(BackendKind::NvdaDirect);
                return true;
            }
        } else {
            FreeLibrary(n);
        }
    }

    // 3. Fallback to Windows SAPI 5.
    if (ensureSapiVoiceNow()) {
        kind_.store(BackendKind::Sapi5);
        return true;
    }

    return kind_.load() != BackendKind::None;
}

bool SpeechBackend::ensureSapiVoiceNow() {
    if (sapiVoice_) return true;
    HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (SUCCEEDED(hr) || hr == S_FALSE) {
        if (!comInitialized_ && SUCCEEDED(hr)) {
            comInitialized_ = true;
        }
    }
    ISpVoice* voice = nullptr;
    hr = CoCreateInstance(CLSID_SpVoice, nullptr, CLSCTX_ALL, IID_ISpVoice, reinterpret_cast<void**>(&voice));
    if (SUCCEEDED(hr) && voice) {
        sapiVoice_ = voice;
        sapiReady_.store(true);
        applySapiSettingsNow(sapiRate_, sapiVolume_);
        return true;
    }
    return false;
}

bool SpeechBackend::speakViaSapiNow(const std::wstring& w, bool interrupt) {
    if (!ensureSapiVoiceNow()) return false;
    DWORD flags = SPF_ASYNC | (interrupt ? SPF_PURGEBEFORESPEAK : 0);
    return SUCCEEDED(static_cast<ISpVoice*>(sapiVoice_)->Speak(w.c_str(), flags, nullptr));
}

void SpeechBackend::applySapiSettingsNow(float rate, float volume) {
    if (rate < 0.5f) rate = 0.5f;
    if (rate > 2.5f) rate = 2.5f;
    if (volume < 0.0f) volume = 0.0f;
    if (volume > 1.0f) volume = 1.0f;
    sapiRate_ = rate;
    sapiVolume_ = volume;
    if (!sapiVoice_) return;
    // Map rate 0.5..2.5 (1.0 -> 0) onto SAPI SetRate range [-6, +10].
    long sapiRate = static_cast<long>((rate - 1.0f) * 6.5f + (rate >= 1.0f ? 0.5f : -0.5f));
    if (sapiRate < -10) sapiRate = -10;
    if (sapiRate > 10) sapiRate = 10;
    USHORT sapiVol = static_cast<USHORT>(volume * 100.0f + 0.5f);
    static_cast<ISpVoice*>(sapiVoice_)->SetRate(sapiRate);
    static_cast<ISpVoice*>(sapiVoice_)->SetVolume(sapiVol);
}

void SpeechBackend::shutdownNow() {
    if (sapiVoice_) {
        static_cast<ISpVoice*>(sapiVoice_)->Release();
        sapiVoice_ = nullptr;
    }
    sapiReady_.store(false);
    if (tolkModule_) {
        // Keep tolk.dll pinned across engine switches (do not call Tolk_Unload/FreeLibrary).
        tolkModule_ = nullptr;
    }
    if (nvdaModule_) {
        FreeLibrary(static_cast<HMODULE>(nvdaModule_));
        nvdaModule_ = nullptr;
    }
    if (comInitialized_) {
        CoUninitialize();
        comInitialized_ = false;
    }
    tolkLoad_ = nullptr;
    tolkUnload_ = nullptr;
    tolkTrySAPI_ = nullptr;
    tolkPreferSAPI_ = nullptr;
    tolkOutput_ = nullptr;
    tolkBraille_ = nullptr;
    tolkSilence_ = nullptr;
    tolkIsSpeaking_ = nullptr;
    tolkDetect_ = nullptr;
    nvdaTest_ = nullptr;
    nvdaSpeak_ = nullptr;
    nvdaBraille_ = nullptr;
    nvdaCancel_ = nullptr;
    kind_.store(BackendKind::None);
}

bool SpeechBackend::isNvdaRunningNow() const {
    if (nvdaTest_) {
        return nvdaTest_() == 0;
    }
    if (tolkDetect_) {
        const wchar_t* sr = tolkDetect_();
        if (sr && (_wcsicmp(sr, L"NVDA") == 0 || std::wcsstr(sr, L"NVDA") != nullptr)) {
            return true;
        }
    }
    return false;
}

std::string SpeechBackend::nameNow() const {
    switch (kind_.load()) {
    case BackendKind::Tolk: {
        if (tolkDetect_) {
            const wchar_t* sr = tolkDetect_();
            if (sr && sr[0]) {
                int needed = WideCharToMultiByte(CP_UTF8, 0, sr, -1, nullptr, 0, nullptr, nullptr);
                if (needed > 1) {
                    std::string s(static_cast<size_t>(needed - 1), '\0');
                    WideCharToMultiByte(CP_UTF8, 0, sr, -1, s.data(), needed, nullptr, nullptr);
                    return std::string("Tolk (") + s + ")";
                }
            }
        }
        return sapiVoice_ ? "Tolk (Windows SAPI 5 fallback)" : "Tolk";
    }
    case BackendKind::NvdaDirect:
        return "NVDA Controller Client x64";
    case BackendKind::Sapi5:
        return "Windows SAPI 5";
    case BackendKind::None:
    default:
        return "none";
    }
}

bool SpeechBackend::speakNow(const std::wstring& w, bool interrupt) {
    BackendKind k = kind_.load();
    if (k == BackendKind::Tolk && tolkOutput_) {
        const wchar_t* sr = tolkDetect_ ? tolkDetect_() : nullptr;
        if (sr && sr[0]) {
            if (interrupt && sapiVoice_) {
                static_cast<ISpVoice*>(sapiVoice_)->Speak(L"", SPF_ASYNC | SPF_PURGEBEFORESPEAK, nullptr);
            }
            if (tolkOutput_(w.c_str(), interrupt)) {
                return true;
            }
        }
        return speakViaSapiNow(w, interrupt);
    }
    if (k == BackendKind::NvdaDirect && nvdaSpeak_) {
        if (nvdaTest_ && nvdaTest_() == 0) {
            if (interrupt && sapiVoice_) {
                static_cast<ISpVoice*>(sapiVoice_)->Speak(L"", SPF_ASYNC | SPF_PURGEBEFORESPEAK, nullptr);
            }
            if (interrupt && nvdaCancel_) nvdaCancel_();
            if (nvdaSpeak_(w.c_str()) == 0) {
                if (nvdaBraille_) nvdaBraille_(w.c_str());
                return true;
            }
        }
        // Lazy SAPI 5 fallback if NVDA closed or is restarting mid-session.
        return speakViaSapiNow(w, interrupt);
    }
    if (k == BackendKind::Sapi5) {
        return speakViaSapiNow(w, interrupt);
    }
    return false;
}

bool SpeechBackend::brailleNow(const std::wstring& w) {
    BackendKind k = kind_.load();
    if (k == BackendKind::Tolk && tolkBraille_) {
        return tolkBraille_(w.c_str());
    }
    if (k == BackendKind::NvdaDirect && nvdaBraille_ && nvdaTest_ && nvdaTest_() == 0) {
        return nvdaBraille_(w.c_str()) == 0;
    }
    return false;
}

void SpeechBackend::stopNow() {
    BackendKind k = kind_.load();
    if (k == BackendKind::Tolk && tolkSilence_) {
        tolkSilence_();
    } else if (k == BackendKind::NvdaDirect && nvdaCancel_ && nvdaTest_ && nvdaTest_() == 0) {
        nvdaCancel_();
    }
    if (sapiVoice_) {
        static_cast<ISpVoice*>(sapiVoice_)->Speak(L"", SPF_ASYNC | SPF_PURGEBEFORESPEAK, nullptr);
    }
}

SpeechManager::SpeechManager(SpeechBackend* backend) : backend_(backend) {}

int64_t SpeechManager::estimateDurationMs(const std::string& utf8Text) {
    // Count real UTF-8 codepoints (so Cyrillic, Arabic, CJK, etc. aren't inflated 2x-3x)
    // and cap automatic blocking at kMaxBlockingDurationMs (4000 ms) so reading a long
    // transcript (T) or help text (F1) never silences gameplay events for minutes.
    size_t cp = SpeechBackend::countUtf8Codepoints(utf8Text);
    int64_t est = (static_cast<int64_t>(cp) * 1000) / 15 + 300;
    return std::min<int64_t>(est, kMaxBlockingDurationMs);
}

bool SpeechManager::isSpeaking(int64_t t) const {
    return speaking_ && t < speakingUntilMs_;
}

bool SpeechManager::say(const std::string& category,
                        const std::string& text,
                        Priority priority,
                        int64_t t,
                        bool force) {
    if (!enabled_ || text.empty()) return false;

    // Anti-spam deduplication per category (matches Android SpeechManager::say).
    if (!force && !category.empty()) {
        auto it = recent_.find(category);
        if (it != recent_.end() && it->second.text == text && (t - it->second.timeMs) < cooldownMs_) {
            return false;
        }
    }

    // Priority & same-category interruption rules.
    // Forced user-driven speech (menus, options, explicit queries) must ALWAYS speak immediately.
    if (!force && isSpeaking(t)) {
        bool sameCategory = !category.empty() && (category == currentCategory_);
        if (!sameCategory) {
            if (allowEqualOrHigherInterrupt_) {
                if (static_cast<int>(priority) < static_cast<int>(currentPriority_)) {
                    return false;
                }
            } else {
                if (priority != Priority::Critical || currentPriority_ == Priority::Critical) {
                    return false;
                }
            }
        }
    }

    if (backend_) {
        backend_->speak(text, /*interrupt=*/true);
    }

    speaking_ = true;
    currentPriority_ = priority;
    currentCategory_ = category;
    speakingUntilMs_ = t + estimateDurationMs(text);

    lastText_ = text;
    lastCategory_ = category;
    lastPriority_ = priority;

    if (!category.empty()) {
        recent_[category] = RecentEntry{text, t};
    }
    return true;
}

void SpeechManager::stop() {
    speaking_ = false;
    speakingUntilMs_ = 0;
    if (backend_) {
        backend_->stop();
    }
}

bool SpeechManager::repeatLast(int64_t t) {
    if (lastText_.empty()) return false;
    return say(lastCategory_, lastText_, lastPriority_, t, /*force=*/true);
}

void SpeechManager::resetHistory() {
    speaking_ = false;
    speakingUntilMs_ = 0;
    currentCategory_.clear();
    lastText_.clear();
    lastCategory_.clear();
    recent_.clear();
}

} // namespace fa
