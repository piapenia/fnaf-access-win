#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace fa {

struct DeathEntry {
    int64_t whenMs = 0;
    std::string who;    // "BONNIE", "CHICA", "FREDDY", "FREDDY_DARK", "FOXY", "GOLDEN", "UNKNOWN"
    int night = 1;
    int hour = 0;       // 0 = 12 AM, 1..5 = 1..5 AM
    int power = 0;      // 0..100
    int flags = 0;      // FOXY: bit 0 = monitor up, bit 1 = silent 25s timeout (didn't look at 2A)
};

// Direct C++20 port of org.fnafaccess.DeathLog with JSON localization.
class DeathLog {
public:
    static constexpr size_t kMaxEntries = 30;

    explicit DeathLog(std::string filePath = "");

    void setPath(const std::string& filePath) { path_ = filePath; }
    const std::string& path() const { return path_; }

    void add(const std::string& who, int night, int hour, int power, int flags, int64_t whenMs = 0);
    std::vector<DeathEntry> entries() const;
    void clear();

    static std::string whoName(const std::string& who, const std::string& lang);
    static std::string cause(const DeathEntry& entry, const std::string& lang);
    static std::string nightName(int night, const std::string& lang);
    static std::string hourText(int hour, const std::string& lang);
    static std::string whenText(int64_t whenMs, const std::string& lang);
    static std::string line(const DeathEntry& entry, const std::string& lang);

private:
    std::string path_;
};

} // namespace fa
