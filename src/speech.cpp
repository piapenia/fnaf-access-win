#include "speech.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <objbase.h>
#include <sapi.h>

#include <chrono>
#include <cstring>
#include <future>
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

static std::wstring exeDir() {
    wchar_t buf[MAX_PATH] = {};
    DWORD len = GetModuleFileNameW(nullptr, buf, MAX_PATH);
    if (len == 0) return L".";
    std::wstring p(buf, len);
    size_t pos = p.find_last_of(L"\\/");
    return pos == std::wstring::npos ? L"." : p.substr(0, pos);
}

static HMODULE loadBesideExe(const wchar_t* dllName) {
    std::wstring full = exeDir() + L"\\" + dllName;
    HMODULE h = LoadLibraryW(full.c_str());
    if (h) return h;
    return LoadLibraryW(dllName);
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
    SetEvent(static_cast<HANDLE>(wakeEvent_));
    worker_.join();
    CloseHandle(static_cast<HANDLE>(wakeEvent_));
    wakeEvent_ = nullptr;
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
        // Keep pumping messages: SAPI lives in this thread's single-threaded COM apartment.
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
                it = it->speech ? jobs_.erase(it) : it + 1;
            }
        }
        jobs_.push_back(Job{speech, std::move(fn)});
    }
    SetEvent(static_cast<HANDLE>(wakeEvent_));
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
    if (mode != 1) return init(true);
    ensureWorker();
    bool ok = false;
    runSync([&]() {
        shutdownNow();
        ok = initSapiNow() || initNow(true); // auto mode if SAPI 5 isn't available
    });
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
    if (!worker_.joinable()) return;
    runSync([this]() { shutdownNow(); });
    stopWorker();
}

bool SpeechBackend::speak(const std::string& utf8Text, bool interrupt) {
    if (utf8Text.empty() || kind_ == BackendKind::None || !worker_.joinable()) return false;
    std::wstring w = utf8ToWide(utf8Text);
    if (w.empty()) return false;
    post(true, interrupt, [this, w = std::move(w), interrupt]() { speakNow(w, interrupt); });
    return true;
}

bool SpeechBackend::braille(const std::string& utf8Text) {
    if (utf8Text.empty() || kind_ == BackendKind::None || !worker_.joinable()) return false;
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

    // 1. Try direct NVDA Controller Client x64 when NVDA is actually running.
    //    (We also support Tolk for multi-screen-reader compatibility.)
    if (preferTolk) {
        HMODULE t = loadBesideExe(L"tolk.dll");
        if (t) {
            tolkLoad_ = reinterpret_cast<decltype(tolkLoad_)>(reinterpret_cast<void*>(GetProcAddress(t, "Tolk_Load")));
            tolkUnload_ = reinterpret_cast<decltype(tolkUnload_)>(reinterpret_cast<void*>(GetProcAddress(t, "Tolk_Unload")));
            tolkTrySAPI_ = reinterpret_cast<decltype(tolkTrySAPI_)>(reinterpret_cast<void*>(GetProcAddress(t, "Tolk_TrySAPI")));
            tolkPreferSAPI_ = reinterpret_cast<decltype(tolkPreferSAPI_)>(reinterpret_cast<void*>(GetProcAddress(t, "Tolk_PreferSAPI")));
            tolkOutput_ = reinterpret_cast<decltype(tolkOutput_)>(reinterpret_cast<void*>(GetProcAddress(t, "Tolk_Output")));
            tolkBraille_ = reinterpret_cast<decltype(tolkBraille_)>(reinterpret_cast<void*>(GetProcAddress(t, "Tolk_Braille")));
            tolkSilence_ = reinterpret_cast<decltype(tolkSilence_)>(reinterpret_cast<void*>(GetProcAddress(t, "Tolk_Silence")));
            tolkDetect_ = reinterpret_cast<decltype(tolkDetect_)>(reinterpret_cast<void*>(GetProcAddress(t, "Tolk_DetectScreenReader")));
            if (tolkLoad_ && tolkOutput_ && tolkSilence_) {
                if (tolkTrySAPI_) tolkTrySAPI_(true);
                if (tolkPreferSAPI_) tolkPreferSAPI_(false);
                tolkLoad_();
                tolkModule_ = t;
                kind_ = BackendKind::Tolk;
                return true;
            }
            FreeLibrary(t);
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
                kind_ = BackendKind::NvdaDirect;
                return true;
            }
        } else {
            FreeLibrary(n);
        }
    }

    // 3. Fallback to Windows SAPI 5.
    return initSapiNow();
}

bool SpeechBackend::initSapiNow() {
    HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (SUCCEEDED(hr)) comInitialized_ = true;
    ISpVoice* voice = nullptr;
    hr = CoCreateInstance(CLSID_SpVoice, nullptr, CLSCTX_ALL, IID_ISpVoice, reinterpret_cast<void**>(&voice));
    if (FAILED(hr) || !voice) return false;
    sapiVoice_ = voice;
    kind_ = BackendKind::Sapi5;
    applySapiSettingsNow(sapiRate_, sapiVolume_);
    return true;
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
    if (tolkModule_) {
        if (tolkUnload_) tolkUnload_();
        FreeLibrary(static_cast<HMODULE>(tolkModule_));
        tolkModule_ = nullptr;
    }
    if (nvdaModule_) {
        FreeLibrary(static_cast<HMODULE>(nvdaModule_));
        nvdaModule_ = nullptr;
    }
    if (sapiVoice_) {
        static_cast<ISpVoice*>(sapiVoice_)->Release();
        sapiVoice_ = nullptr;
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
    tolkDetect_ = nullptr;
    nvdaTest_ = nullptr;
    nvdaSpeak_ = nullptr;
    nvdaBraille_ = nullptr;
    nvdaCancel_ = nullptr;
    kind_ = BackendKind::None;
}

bool SpeechBackend::isNvdaRunningNow() const {
    if (nvdaTest_) {
        return nvdaTest_() == 0;
    }
    if (tolkDetect_) {
        const wchar_t* sr = tolkDetect_();
        return sr && std::wcscmp(sr, L"NVDA") == 0;
    }
    return false;
}

std::string SpeechBackend::nameNow() const {
    switch (kind_) {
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
        return "Tolk";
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
    if (kind_ == BackendKind::Tolk && tolkOutput_) {
        return tolkOutput_(w.c_str(), interrupt);
    }
    if (kind_ == BackendKind::NvdaDirect && nvdaSpeak_) {
        if (nvdaTest_ && nvdaTest_() == 0) {
            if (interrupt && nvdaCancel_) nvdaCancel_();
            nvdaSpeak_(w.c_str());
            if (nvdaBraille_) nvdaBraille_(w.c_str());
            return true;
        }
        // Fallback if NVDA stopped mid-session
        if (sapiVoice_) {
            DWORD flags = SPF_ASYNC | (interrupt ? SPF_PURGEBEFORESPEAK : 0);
            return SUCCEEDED(static_cast<ISpVoice*>(sapiVoice_)->Speak(w.c_str(), flags, nullptr));
        }
        return false;
    }
    if (kind_ == BackendKind::Sapi5 && sapiVoice_) {
        DWORD flags = SPF_ASYNC | (interrupt ? SPF_PURGEBEFORESPEAK : 0);
        return SUCCEEDED(static_cast<ISpVoice*>(sapiVoice_)->Speak(w.c_str(), flags, nullptr));
    }
    return false;
}

bool SpeechBackend::brailleNow(const std::wstring& w) {
    if (kind_ == BackendKind::Tolk && tolkBraille_) {
        return tolkBraille_(w.c_str());
    }
    if (kind_ == BackendKind::NvdaDirect && nvdaBraille_ && nvdaTest_ && nvdaTest_() == 0) {
        return nvdaBraille_(w.c_str()) == 0;
    }
    return false;
}

void SpeechBackend::stopNow() {
    if (kind_ == BackendKind::Tolk && tolkSilence_) {
        tolkSilence_();
    } else if (kind_ == BackendKind::NvdaDirect && nvdaCancel_ && nvdaTest_ && nvdaTest_() == 0) {
        nvdaCancel_();
    } else if (kind_ == BackendKind::Sapi5 && sapiVoice_) {
        static_cast<ISpVoice*>(sapiVoice_)->Speak(L"", SPF_ASYNC | SPF_PURGEBEFORESPEAK, nullptr);
    }
}

SpeechManager::SpeechManager(SpeechBackend* backend) : backend_(backend) {}

int64_t SpeechManager::estimateDurationMs(const std::string& utf8Text) {
    // Matches fa::SpeechManager::estimateDurationMs: (len * 1000) / 15 + 300
    return (static_cast<int64_t>(utf8Text.size()) * 1000) / 15 + 300;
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
