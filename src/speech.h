#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>

namespace fa {

enum class Priority : int {
    Low = 0,
    Normal = 1,
    High = 2,
    Critical = 3,
};

struct RecentEntry {
    std::string text;
    int64_t timeMs = 0;
};

enum class BackendKind {
    None,
    Tolk,
    NvdaDirect,
    Sapi5,
};

// Low-level Windows speech backend: Tolk (preferred), NVDA Controller Client x64, SAPI 5 fallback.
class SpeechBackend {
public:
    SpeechBackend();
    ~SpeechBackend();

    SpeechBackend(const SpeechBackend&) = delete;
    SpeechBackend& operator=(const SpeechBackend&) = delete;

    bool init(bool preferTolk = true);
    bool initWithMode(int mode); // 0 = Auto (Tolk/NVDA/SAPI5), 1 = force SAPI 5
    void applySapiSettings(float rate, float volume);
    void shutdown();

    bool speak(const std::string& utf8Text, bool interrupt);
    bool braille(const std::string& utf8Text);
    void stop();

    BackendKind kind() const { return kind_; }
    std::string name() const;
    bool isNvdaRunning() const;

    static std::wstring utf8ToWide(const std::string& s);

private:
    void* tolkModule_ = nullptr;
    void* nvdaModule_ = nullptr;
    void* sapiVoice_ = nullptr;
    bool comInitialized_ = false;
    float sapiRate_ = 1.4f;
    float sapiVolume_ = 1.0f;
    BackendKind kind_ = BackendKind::None;

    // Tolk function pointers
    void (*tolkLoad_)() = nullptr;
    void (*tolkUnload_)() = nullptr;
    void (*tolkTrySAPI_)(bool) = nullptr;
    void (*tolkPreferSAPI_)(bool) = nullptr;
    bool (*tolkOutput_)(const wchar_t*, bool) = nullptr;
    bool (*tolkBraille_)(const wchar_t*) = nullptr;
    bool (*tolkSilence_)() = nullptr;
    const wchar_t* (*tolkDetect_)() = nullptr;

    // NVDA Controller Client x64 function pointers
    unsigned long (*nvdaTest_)() = nullptr;
    unsigned long (*nvdaSpeak_)(const wchar_t*) = nullptr;
    unsigned long (*nvdaBraille_)(const wchar_t*) = nullptr;
    unsigned long (*nvdaCancel_)() = nullptr;
};

// Mirrors fa::SpeechManager from FNAF Access v2.0 (Android libmain.so).
class SpeechManager {
public:
    explicit SpeechManager(SpeechBackend* backend = nullptr);

    void setBackend(SpeechBackend* backend) { backend_ = backend; }
    void setEnabled(bool enabled) { enabled_ = enabled; }
    bool isEnabled() const { return enabled_; }
    void setAllowEqualOrHigherInterrupt(bool allow) { allowEqualOrHigherInterrupt_ = allow; }
    void setCooldownMs(int64_t ms) { cooldownMs_ = ms; }

    // Returns true if utterance was dispatched to the backend.
    bool say(const std::string& category,
             const std::string& text,
             Priority priority,
             int64_t nowMs,
             bool force = false);

    void stop();
    bool repeatLast(int64_t nowMs);
    bool isSpeaking(int64_t nowMs) const;

    static int64_t estimateDurationMs(const std::string& utf8Text);

    const std::string& lastText() const { return lastText_; }
    const std::string& lastCategory() const { return lastCategory_; }
    Priority lastPriority() const { return lastPriority_; }
    int64_t speakingUntilMs() const { return speakingUntilMs_; }

    void resetHistory();

private:
    SpeechBackend* backend_ = nullptr;
    bool enabled_ = true;
    bool allowEqualOrHigherInterrupt_ = true;
    int64_t cooldownMs_ = 1500;
    bool speaking_ = false;
    int64_t speakingUntilMs_ = 0;
    Priority currentPriority_ = Priority::Low;
    std::string currentCategory_;
    std::string lastText_;
    std::string lastCategory_;
    Priority lastPriority_ = Priority::Low;
    std::unordered_map<std::string, RecentEntry> recent_;
};

int64_t nowMs();

} // namespace fa
