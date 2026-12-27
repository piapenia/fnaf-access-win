#pragma once

#include <cstdint>
#include <vector>

namespace fa {

// Native stereo PCM audio cues (44100 Hz, 16-bit, 2 channels) via Win32 waveOut.
class AudioCues {
public:
    static constexpr int kSampleRate = 44100;

    // Synthesize stereo interleaved 16-bit PCM buffers (public for unit/self-tests).
    static std::vector<int16_t> buildMenuBlip(float volume);
    static std::vector<int16_t> buildBoundaryBlip(float volume);
    static std::vector<int16_t> buildFoxyBeeps(int count, float volume);

    // Practice Simulator procedural stereo SFX (never replaces Steam FNAF 1 audio).
    static std::vector<int16_t> buildDoorSlam(bool leftSide, float volume);
    static std::vector<int16_t> buildDoorOpen(bool leftSide, float volume);
    static std::vector<int16_t> buildLightBuzz(bool leftSide, float volume);
    static std::vector<int16_t> buildThreatSting(bool leftSide, float volume);
    static std::vector<int16_t> buildMonitorFlip(bool opening, float volume);
    static std::vector<int16_t> buildCameraSwitch(float volume);
    static std::vector<int16_t> buildNoseHonk(float volume);
    static std::vector<int16_t> buildPowerOut(float volume);
    static std::vector<int16_t> buildWinChime(float volume);
    static std::vector<int16_t> buildFoxyBang(float volume);

    // Non-blocking playback on detached worker thread.
    static void playMenuBlip(float volume);
    static void playBoundaryBlip(float volume);
    static void playFoxyBeeps(int count, float volume);
    static void playDoorSlam(bool leftSide, float volume);
    static void playDoorOpen(bool leftSide, float volume);
    static void playLightBuzz(bool leftSide, float volume);
    static void playThreatSting(bool leftSide, float volume);
    static void playMonitorFlip(bool opening, float volume);
    static void playCameraSwitch(float volume);
    static void playNoseHonk(float volume);
    static void playPowerOut(float volume);
    static void playWinChime(float volume);
    static void playFoxyBang(float volume);

private:
    static void playPcmAsync(std::vector<int16_t> pcm);
};

} // namespace fa
