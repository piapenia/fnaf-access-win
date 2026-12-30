#pragma once

#include "prefs.h"

#include <cstdint>
#include <string>

namespace fa {

// Decoupled interface so the menu prototype can run standalone or connect to Steam FNAF 1.
class IGameBridge {
public:
    virtual ~IGameBridge() = default;

    virtual void refresh() {}
    virtual bool isSteamGameInstalled() const = 0;
    virtual std::string steamExePath() const = 0;
    virtual bool isGameRunning() const = 0;
    virtual uint32_t gameProcessId() const = 0;
    virtual SaveProgress saveProgress() const = 0;
    virtual bool launchSteamGame(int nightNumber, bool customNight, int freddyAi, int bonnieAi, int chicaAi, int foxyAi, std::string& outStatus) = 0;
};

class SteamProcessBridge : public IGameBridge {
public:
    explicit SteamProcessBridge(const Prefs& prefs);

    void refresh() override;
    static std::string extractFileName(const std::string& path);
    static bool isSteamLibraryExePath(const std::string& exePath, const std::string& defaultSteamExe = "");
    static bool isSteamClientInstalled();

    bool isSteamGameInstalled() const override { return !exePath_.empty(); }
    std::string steamExePath() const override { return exePath_; }
    bool isGameRunning() const override { return pid_ != 0; }
    uint32_t gameProcessId() const override { return pid_; }
    SaveProgress saveProgress() const override { return save_; }

    bool launchSteamGame(int nightNumber,
                         bool customNight,
                         int freddyAi,
                         int bonnieAi,
                         int chicaAi,
                         int foxyAi,
                         std::string& outStatus) override;

private:
    const Prefs& prefs_;
    std::string exePath_;
    uint32_t pid_ = 0;
    SaveProgress save_;
};

} // namespace fa
