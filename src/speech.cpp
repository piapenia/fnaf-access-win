#include "speech.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <objbase.h>
#include <sapi.h>

#include <chrono>
#include <cstring>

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

bool SpeechBackend::init(bool preferTolk) {
    shutdown();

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
    HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (SUCCEEDED(hr) || hr == S_FALSE) {
        comInitialized_ = SUCCEEDED(hr);
    }
    ISpVoice* voice = nullptr;
    hr = CoCreateInstance(CLSID_SpVoice, nullptr, CLSCTX_ALL, IID_ISpVoice, reinterpret_cast<void**>(&voice));
    if (SUCCEEDED(hr) && voice) {
        sapiVoice_ = voice;
        kind_ = BackendKind::Sapi5;
        applySapiSettings(sapiRate_, sapiVolume_);
        return true;
    }

    return kind_ != BackendKind::None;
}

bool SpeechBackend::initWithMode(int mode) {
    if (mode != 1) {
        return init(true);
    }
    shutdown();
    HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (SUCCEEDED(hr) || hr == S_FALSE) {
        comInitialized_ = SUCCEEDED(hr);
    }
    ISpVoice* voice = nullptr;
    hr = CoCreateInstance(CLSID_SpVoice, nullptr, CLSCTX_ALL, IID_ISpVoice, reinterpret_cast<void**>(&voice));
    if (SUCCEEDED(hr) && voice) {
        sapiVoice_ = voice;
        kind_ = BackendKind::Sapi5;
        applySapiSettings(sapiRate_, sapiVolume_);
        return true;
    }
    // Fallback to auto mode if SAPI 5 isn't available.
    return init(true);
}

void SpeechBackend::applySapiSettings(float rate, float volume) {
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

void SpeechBackend::shutdown() {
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

bool SpeechBackend::isNvdaRunning() const {
    if (nvdaTest_) {
        return nvdaTest_() == 0;
    }
    if (tolkDetect_) {
        const wchar_t* sr = tolkDetect_();
        return sr && std::wcscmp(sr, L"NVDA") == 0;
    }
    return false;
}

std::string SpeechBackend::name() const {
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

bool SpeechBackend::speak(const std::string& utf8Text, bool interrupt) {
    if (utf8Text.empty()) return false;
    std::wstring w = utf8ToWide(utf8Text);
    if (w.empty()) return false;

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

bool SpeechBackend::braille(const std::string& utf8Text) {
    if (utf8Text.empty()) return false;
    std::wstring w = utf8ToWide(utf8Text);
    if (w.empty()) return false;
    if (kind_ == BackendKind::Tolk && tolkBraille_) {
        return tolkBraille_(w.c_str());
    }
    if (kind_ == BackendKind::NvdaDirect && nvdaBraille_ && nvdaTest_ && nvdaTest_() == 0) {
        return nvdaBraille_(w.c_str()) == 0;
    }
    return false;
}

void SpeechBackend::stop() {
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
