#include "audio.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <mmsystem.h>

#include <algorithm>
#include <cmath>
#include <thread>

namespace fa {

static inline int16_t clamp16(double v) {
    if (v > 32767.0) return 32767;
    if (v < -32768.0) return -32768;
    return static_cast<int16_t>(v);
}

std::vector<int16_t> AudioCues::buildMenuBlip(float volume) {
    volume = std::clamp(volume, 0.0f, 1.0f);
    const int frames = 1984; // ~45 ms
    std::vector<int16_t> pcm(static_cast<size_t>(frames) * 2, 0);
    const double pi2 = 6.283185307179586;
    for (int i = 0; i < frames; ++i) {
        double env = std::min(1.0, static_cast<double>(std::min(i, frames - i)) / 180.0);
        double s = std::sin(pi2 * 880.0 * static_cast<double>(i) / kSampleRate) * env * 12000.0 * volume;
        int16_t sample = clamp16(s);
        pcm[static_cast<size_t>(i) * 2] = sample;
        pcm[static_cast<size_t>(i) * 2 + 1] = sample;
    }
    return pcm;
}

std::vector<int16_t> AudioCues::buildBoundaryBlip(float volume) {
    volume = std::clamp(volume, 0.0f, 1.0f);
    const int frames = 2646; // ~60 ms
    std::vector<int16_t> pcm(static_cast<size_t>(frames) * 2, 0);
    const double pi2 = 6.283185307179586;
    for (int i = 0; i < frames; ++i) {
        double env = std::min(1.0, static_cast<double>(std::min(i, frames - i)) / 200.0);
        double s = std::sin(pi2 * 392.0 * static_cast<double>(i) / kSampleRate) * env * 10500.0 * volume;
        int16_t sample = clamp16(s);
        pcm[static_cast<size_t>(i) * 2] = sample;
        pcm[static_cast<size_t>(i) * 2 + 1] = sample;
    }
    return pcm;
}

std::vector<int16_t> AudioCues::buildFoxyBeeps(int count, float volume) {
    // Exact acoustic replica of GameActivity.lambda$jniBeep$5 in FNAF Access v2.0:
    // - 1200 Hz square wave ((i * 2400) / 44100) % 2 == 0 ? 1 : -1
    // - 5733 samples on (~130 ms), 7717 samples period (~175 ms)
    // - 200-sample linear fade-in/out (~4.5 ms)
    // - Left-panned stereo: L = 1.0, R = 0.35
    count = std::clamp(count, 1, 10);
    volume = std::clamp(volume, 0.0f, 1.0f);
    const int period = 7717;
    const int toneLen = 5733;
    const int totalFrames = count * period;
    std::vector<int16_t> pcm(static_cast<size_t>(totalFrames) * 2, 0);
    for (int b = 0; b < count; ++b) {
        int base = b * period;
        for (int i = 0; i < toneLen; ++i) {
            double sq = (((i * 2400) / kSampleRate) % 2 == 0) ? 1.0 : -1.0;
            double env = std::min(1.0, static_cast<double>(std::min(i, toneLen - i)) / 200.0);
            double amp = sq * env * 21000.0 * volume;
            size_t idx = static_cast<size_t>(base + i) * 2;
            pcm[idx] = clamp16(amp * 1.0);
            pcm[idx + 1] = clamp16(amp * 0.35);
        }
    }
    return pcm;
}

void AudioCues::playPcmAsync(std::vector<int16_t> pcm) {
    if (pcm.empty()) return;
    std::thread([data = std::move(pcm)]() {
        WAVEFORMATEX wf = {};
        wf.wFormatTag = WAVE_FORMAT_PCM;
        wf.nChannels = 2;
        wf.nSamplesPerSec = kSampleRate;
        wf.wBitsPerSample = 16;
        wf.nBlockAlign = (wf.nChannels * wf.wBitsPerSample) / 8;
        wf.nAvgBytesPerSec = wf.nSamplesPerSec * wf.nBlockAlign;

        HANDLE done = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        HWAVEOUT hwo = nullptr;
        MMRESULT mr = waveOutOpen(&hwo, WAVE_MAPPER, &wf, reinterpret_cast<DWORD_PTR>(done), 0, CALLBACK_EVENT);
        if (mr != MMSYSERR_NOERROR || !hwo) {
            if (done) CloseHandle(done);
            return;
        }

        WAVEHDR hdr = {};
        hdr.lpData = reinterpret_cast<LPSTR>(const_cast<int16_t*>(data.data()));
        hdr.dwBufferLength = static_cast<DWORD>(data.size() * sizeof(int16_t));
        if (waveOutPrepareHeader(hwo, &hdr, sizeof(hdr)) == MMSYSERR_NOERROR) {
            ResetEvent(done);
            if (waveOutWrite(hwo, &hdr, sizeof(hdr)) == MMSYSERR_NOERROR) {
                DWORD durationMs = static_cast<DWORD>((data.size() / 2) * 1000 / kSampleRate);
                WaitForSingleObject(done, durationMs + 500);
            }
            waveOutUnprepareHeader(hwo, &hdr, sizeof(hdr));
        }
        waveOutClose(hwo);
        if (done) CloseHandle(done);
    }).detach();
}

void AudioCues::playMenuBlip(float volume) {
    if (volume <= 0.01f) return;
    playPcmAsync(buildMenuBlip(volume));
}

void AudioCues::playBoundaryBlip(float volume) {
    if (volume <= 0.01f) return;
    playPcmAsync(buildBoundaryBlip(volume));
}

void AudioCues::playFoxyBeeps(int count, float volume) {
    if (volume <= 0.01f) return;
    playPcmAsync(buildFoxyBeeps(count, volume));
}

namespace {

static constexpr double kTwoPi = 6.283185307179586;

static inline double nextNoise(uint32_t& state) {
    state = state * 1664525u + 1013904223u;
    return (static_cast<double>(state >> 8) / 8388608.0) - 1.0;
}

static inline void panStereo(std::vector<int16_t>& pcm, int frame, double sample, double panL, double panR) {
    size_t idx = static_cast<size_t>(frame) * 2;
    pcm[idx] = clamp16(sample * panL);
    pcm[idx + 1] = clamp16(sample * panR);
}

} // namespace

std::vector<int16_t> AudioCues::buildDoorSlam(bool leftSide, float volume) {
    volume = std::clamp(volume, 0.0f, 1.0f);
    const int frames = (kSampleRate * 180) / 1000; // ~180 ms
    std::vector<int16_t> pcm(static_cast<size_t>(frames) * 2, 0);
    const double panL = leftSide ? 0.95 : 0.25;
    const double panR = leftSide ? 0.25 : 0.95;
    uint32_t rng = leftSide ? 0x13579BDFu : 0x2468ACE1u;
    double lp = 0.0;
    double phase = 0.0;
    for (int i = 0; i < frames; ++i) {
        double t = static_cast<double>(i) / frames;
        double freq = 140.0 + (55.0 - 140.0) * t;
        phase += kTwoPi * freq / kSampleRate;
        double n = nextNoise(rng);
        lp = lp * 0.72 + n * 0.28;
        double thudEnv = std::exp(-t * 6.5) * std::min(1.0, static_cast<double>(i) / 80.0);
        double noiseEnv = std::exp(-t * 14.0);
        double s = (std::sin(phase) * 0.75 * thudEnv + lp * 0.9 * noiseEnv) * 19000.0 * volume;
        panStereo(pcm, i, s, panL, panR);
    }
    return pcm;
}

std::vector<int16_t> AudioCues::buildDoorOpen(bool leftSide, float volume) {
    volume = std::clamp(volume, 0.0f, 1.0f);
    const int frames = (kSampleRate * 140) / 1000; // ~140 ms
    std::vector<int16_t> pcm(static_cast<size_t>(frames) * 2, 0);
    const double panL = leftSide ? 0.85 : 0.25;
    const double panR = leftSide ? 0.25 : 0.85;
    uint32_t rng = leftSide ? 0x51515151u : 0x73737373u;
    double lp = 0.0;
    double phase = 0.0;
    for (int i = 0; i < frames; ++i) {
        double t = static_cast<double>(i) / frames;
        double freq = 180.0 + (340.0 - 180.0) * t;
        phase += kTwoPi * freq / kSampleRate;
        double n = nextNoise(rng);
        lp = lp * 0.80 + n * 0.20;
        double env = std::min(1.0, static_cast<double>(std::min(i, frames - i)) / 300.0);
        double s = (std::sin(phase) * 0.65 + lp * 0.45) * env * 13000.0 * volume;
        panStereo(pcm, i, s, panL, panR);
    }
    return pcm;
}

std::vector<int16_t> AudioCues::buildLightBuzz(bool leftSide, float volume) {
    volume = std::clamp(volume, 0.0f, 1.0f);
    const int frames = (kSampleRate * 160) / 1000; // ~160 ms
    std::vector<int16_t> pcm(static_cast<size_t>(frames) * 2, 0);
    const double panL = leftSide ? 0.90 : 0.25;
    const double panR = leftSide ? 0.25 : 0.90;
    for (int i = 0; i < frames; ++i) {
        double ts = static_cast<double>(i) / kSampleRate;
        double env = std::min(1.0, static_cast<double>(std::min(i, frames - i)) / 350.0);
        double hum = std::sin(kTwoPi * 60.0 * ts) * 0.45
                   + std::sin(kTwoPi * 120.0 * ts) * 0.35
                   + std::sin(kTwoPi * 240.0 * ts) * 0.20;
        double s = hum * env * 9500.0 * volume;
        panStereo(pcm, i, s, panL, panR);
    }
    return pcm;
}

std::vector<int16_t> AudioCues::buildThreatSting(bool leftSide, float volume) {
    volume = std::clamp(volume, 0.0f, 1.0f);
    const int frames = (kSampleRate * 320) / 1000; // ~320 ms
    std::vector<int16_t> pcm(static_cast<size_t>(frames) * 2, 0);
    const double panL = leftSide ? 0.95 : 0.25;
    const double panR = leftSide ? 0.25 : 0.95;
    for (int i = 0; i < frames; ++i) {
        double t = static_cast<double>(i) / frames;
        double ts = static_cast<double>(i) / kSampleRate;
        double attack = std::min(1.0, static_cast<double>(i) / 300.0);
        double decay = std::exp(-t * 3.8);
        double wave = std::sin(kTwoPi * 110.0 * ts) * 0.45
                    + std::sin(kTwoPi * 155.0 * ts) * 0.35
                    + std::sin(kTwoPi * 233.0 * ts) * 0.30;
        double s = std::tanh(wave * 1.4) * attack * decay * 19500.0 * volume;
        panStereo(pcm, i, s, panL, panR);
    }
    return pcm;
}

std::vector<int16_t> AudioCues::buildMonitorFlip(bool opening, float volume) {
    volume = std::clamp(volume, 0.0f, 1.0f);
    const int frames = (kSampleRate * 110) / 1000; // ~110 ms
    std::vector<int16_t> pcm(static_cast<size_t>(frames) * 2, 0);
    const double f0 = opening ? 260.0 : 740.0;
    const double f1 = opening ? 780.0 : 240.0;
    double phase = 0.0;
    for (int i = 0; i < frames; ++i) {
        double t = static_cast<double>(i) / frames;
        double freq = f0 + (f1 - f0) * t;
        phase += kTwoPi * freq / kSampleRate;
        double env = std::min(1.0, static_cast<double>(std::min(i, frames - i)) / 240.0);
        double s = std::sin(phase) * env * 11500.0 * volume;
        panStereo(pcm, i, s, 0.9, 0.9);
    }
    return pcm;
}

std::vector<int16_t> AudioCues::buildCameraSwitch(float volume) {
    volume = std::clamp(volume, 0.0f, 1.0f);
    const int frames = (kSampleRate * 75) / 1000; // ~75 ms
    std::vector<int16_t> pcm(static_cast<size_t>(frames) * 2, 0);
    uint32_t rng = 0xCAFEBABEu;
    for (int i = 0; i < frames; ++i) {
        double t = static_cast<double>(i) / frames;
        double ts = static_cast<double>(i) / kSampleRate;
        double env = std::min(1.0, static_cast<double>(std::min(i, frames - i)) / 150.0);
        double click = (i < frames / 3) ? std::sin(kTwoPi * 1100.0 * ts) * std::exp(-t * 18.0) : 0.0;
        double staticBurst = nextNoise(rng) * 0.45 * std::exp(-t * 5.0);
        double s = (click * 0.65 + staticBurst) * env * 12000.0 * volume;
        panStereo(pcm, i, s, 0.85, 0.85);
    }
    return pcm;
}

std::vector<int16_t> AudioCues::buildNoseHonk(float volume) {
    volume = std::clamp(volume, 0.0f, 1.0f);
    const int frames = (kSampleRate * 140) / 1000; // ~140 ms
    std::vector<int16_t> pcm(static_cast<size_t>(frames) * 2, 0);
    for (int i = 0; i < frames; ++i) {
        double t = static_cast<double>(i) / frames;
        double ts = static_cast<double>(i) / kSampleRate;
        double env = std::min(1.0, static_cast<double>(std::min(i, frames - i)) / 250.0) * (1.0 - 0.35 * t);
        double s = (std::sin(kTwoPi * 520.0 * ts) * 0.70 + std::sin(kTwoPi * 1040.0 * ts) * 0.30)
                 * env * 14500.0 * volume;
        panStereo(pcm, i, s, 0.9, 0.9);
    }
    return pcm;
}

std::vector<int16_t> AudioCues::buildPowerOut(float volume) {
    volume = std::clamp(volume, 0.0f, 1.0f);
    const int frames = (kSampleRate * 550) / 1000; // ~550 ms
    std::vector<int16_t> pcm(static_cast<size_t>(frames) * 2, 0);
    double phase = 0.0;
    for (int i = 0; i < frames; ++i) {
        double t = static_cast<double>(i) / frames;
        double freq = 420.0 + (65.0 - 420.0) * std::pow(t, 0.75);
        phase += kTwoPi * freq / kSampleRate;
        double env = std::min(1.0, static_cast<double>(i) / 400.0) * (1.0 - t * 0.85);
        double s = (std::sin(phase) * 0.7 + std::sin(phase * 2.0) * 0.25) * env * 16000.0 * volume;
        panStereo(pcm, i, s, 0.95, 0.95);
    }
    return pcm;
}

std::vector<int16_t> AudioCues::buildWinChime(float volume) {
    volume = std::clamp(volume, 0.0f, 1.0f);
    const int noteFrames = (kSampleRate * 235) / 1000;
    const int frames = noteFrames * 4; // ~940 ms
    std::vector<int16_t> pcm(static_cast<size_t>(frames) * 2, 0);
    const double freqs[4] = { 659.25, 523.25, 587.33, 392.00 }; // E5, C5, D5, G4
    for (int n = 0; n < 4; ++n) {
        int base = n * noteFrames;
        for (int i = 0; i < noteFrames; ++i) {
            double t = static_cast<double>(i) / noteFrames;
            double ts = static_cast<double>(i) / kSampleRate;
            double env = std::min(1.0, static_cast<double>(i) / 300.0) * std::exp(-t * 2.8);
            double s = (std::sin(kTwoPi * freqs[n] * ts) * 0.75 + std::sin(kTwoPi * freqs[n] * 2.0 * ts) * 0.2)
                     * env * 14500.0 * volume;
            panStereo(pcm, base + i, s, 0.9, 0.9);
        }
    }
    return pcm;
}

std::vector<int16_t> AudioCues::buildFoxyBang(float volume) {
    volume = std::clamp(volume, 0.0f, 1.0f);
    const int frames = (kSampleRate * 420) / 1000; // ~420 ms triple knock
    std::vector<int16_t> pcm(static_cast<size_t>(frames) * 2, 0);
    const int knockOffsets[3] = { 0, (kSampleRate * 130) / 1000, (kSampleRate * 260) / 1000 };
    const int knockLen = (kSampleRate * 100) / 1000;
    uint32_t rng = 0xDEADBEEFu;
    for (int k = 0; k < 3; ++k) {
        double phase = 0.0;
        double lp = 0.0;
        for (int i = 0; i < knockLen && (knockOffsets[k] + i) < frames; ++i) {
            double t = static_cast<double>(i) / knockLen;
            double freq = 165.0 + (62.0 - 165.0) * t;
            phase += kTwoPi * freq / kSampleRate;
            lp = lp * 0.68 + nextNoise(rng) * 0.32;
            double env = std::exp(-t * 7.5) * std::min(1.0, static_cast<double>(i) / 60.0);
            double s = (std::sin(phase) * 0.75 + lp * 0.85) * env * 21500.0 * volume;
            panStereo(pcm, knockOffsets[k] + i, s, 1.0, 0.25);
        }
    }
    return pcm;
}

void AudioCues::playDoorSlam(bool leftSide, float volume) {
    if (volume <= 0.01f) return;
    playPcmAsync(buildDoorSlam(leftSide, volume));
}

void AudioCues::playDoorOpen(bool leftSide, float volume) {
    if (volume <= 0.01f) return;
    playPcmAsync(buildDoorOpen(leftSide, volume));
}

void AudioCues::playLightBuzz(bool leftSide, float volume) {
    if (volume <= 0.01f) return;
    playPcmAsync(buildLightBuzz(leftSide, volume));
}

void AudioCues::playThreatSting(bool leftSide, float volume) {
    if (volume <= 0.01f) return;
    playPcmAsync(buildThreatSting(leftSide, volume));
}

void AudioCues::playMonitorFlip(bool opening, float volume) {
    if (volume <= 0.01f) return;
    playPcmAsync(buildMonitorFlip(opening, volume));
}

void AudioCues::playCameraSwitch(float volume) {
    if (volume <= 0.01f) return;
    playPcmAsync(buildCameraSwitch(volume));
}

void AudioCues::playNoseHonk(float volume) {
    if (volume <= 0.01f) return;
    playPcmAsync(buildNoseHonk(volume));
}

void AudioCues::playPowerOut(float volume) {
    if (volume <= 0.01f) return;
    playPcmAsync(buildPowerOut(volume));
}

void AudioCues::playWinChime(float volume) {
    if (volume <= 0.01f) return;
    playPcmAsync(buildWinChime(volume));
}

void AudioCues::playFoxyBang(float volume) {
    if (volume <= 0.01f) return;
    playPcmAsync(buildFoxyBang(volume));
}

} // namespace fa
