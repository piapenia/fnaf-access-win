#include "death_log.h"
#include "locale.h"
#include "prefs.h"

#include <chrono>
#include <cstdio>
#include <ctime>
#include <sstream>

namespace fa {

namespace {

int64_t currentEpochMs() {
    auto now = std::chrono::system_clock::now();
    return std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();
}

std::tm toLocalTm(time_t t) {
    std::tm out{};
#ifdef _WIN32
    localtime_s(&out, &t);
#else
    localtime_r(&t, &out);
#endif
    return out;
}

int dayNumberLocal(const std::tm& tmVal) {
    std::tm copy = tmVal;
    copy.tm_hour = 0;
    copy.tm_min = 0;
    copy.tm_sec = 0;
    copy.tm_isdst = -1;
    time_t midnight = std::mktime(&copy);
    if (midnight <= 0) return 0;
    return static_cast<int>(midnight / 86400);
}

std::vector<std::string> readRawLines(const std::string& path) {
    std::vector<std::string> lines;
    if (path.empty()) return lines;
    std::string content;
    if (!readFileUtf8Path(path, content)) return lines;
    std::istringstream in(content);
    std::string line;
    while (std::getline(in, line)) {
        while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) {
            line.pop_back();
        }
        if (!line.empty()) lines.push_back(line);
    }
    return lines;
}

void writeRawLines(const std::string& path, const std::vector<std::string>& lines) {
    if (path.empty()) return;
    std::ostringstream out;
    for (const auto& l : lines) {
        out << l << "\n";
    }
    writeFileAtomicUtf8Path(path, out.str());
}

} // namespace

DeathLog::DeathLog(std::string filePath) : path_(std::move(filePath)) {}

void DeathLog::add(const std::string& who, int night, int hour, int power, int flags, int64_t whenMs) {
    if (whenMs <= 0) whenMs = currentEpochMs();
    std::string safeWho = who.empty() ? "UNKNOWN" : who;
    std::ostringstream oss;
    oss << whenMs << '|' << safeWho << '|' << night << '|' << hour << '|' << power << '|' << flags;

    std::vector<std::string> lines = readRawLines(path_);
    lines.insert(lines.begin(), oss.str());
    while (lines.size() > kMaxEntries) {
        lines.pop_back();
    }
    writeRawLines(path_, lines);
}

std::vector<DeathEntry> DeathLog::entries() const {
    std::vector<DeathEntry> out;
    for (const auto& raw : readRawLines(path_)) {
        std::vector<std::string> parts;
        std::stringstream ss(raw);
        std::string tok;
        while (std::getline(ss, tok, '|')) {
            parts.push_back(tok);
        }
        if (parts.size() < 6) continue;
        try {
            DeathEntry e;
            e.whenMs = std::stoll(parts[0]);
            e.who = parts[1];
            e.night = std::stoi(parts[2]);
            e.hour = std::stoi(parts[3]);
            e.power = std::stoi(parts[4]);
            e.flags = std::stoi(parts[5]);
            out.push_back(e);
        } catch (...) {
            // Skip malformed lines cleanly.
        }
    }
    return out;
}

void DeathLog::clear() {
    if (path_.empty()) return;
    deleteFileUtf8Path(path_);
}

std::string DeathLog::whoName(const std::string& who, const std::string& lang) {
    if (who == "FOXY") return "Foxy";
    if (who == "CHICA") return "Chica";
    if (who == "BONNIE") return "Bonnie";
    if (who == "FREDDY") return "Freddy";
    if (who == "FREDDY_DARK") return tr(lang, "death.who.freddy_dark");
    if (who == "GOLDEN") return tr(lang, "death.who.golden");
    return tr(lang, "death.who.unknown");
}

std::string DeathLog::cause(const DeathEntry& entry, const std::string& lang) {
    if (entry.who == "FOXY") {
        if (entry.flags & 2) return tr(lang, "death.cause.foxy_silent");
        if (entry.flags & 1) return tr(lang, "death.cause.foxy_monitor");
        return tr(lang, "death.cause.foxy_open");
    }
    if (entry.who == "BONNIE") return tr(lang, "death.cause.bonnie");
    if (entry.who == "CHICA") return tr(lang, "death.cause.chica");
    if (entry.who == "FREDDY") return tr(lang, "death.cause.freddy");
    if (entry.who == "FREDDY_DARK") return tr(lang, "death.cause.freddy_dark");
    if (entry.who == "GOLDEN") return tr(lang, "death.cause.golden");
    return "";
}

std::string DeathLog::nightName(int night, const std::string& lang) {
    if (night == 7) return tr(lang, "death.night.custom");
    return trf(lang, "death.night.num", {{"n", std::to_string(night)}});
}

std::string DeathLog::hourText(int hour, const std::string& lang) {
    int h = (hour == 0) ? 12 : hour;
    if (h == 1) return tr(lang, "death.hour.1am");
    return trf(lang, "death.hour.am", {{"h", std::to_string(h)}});
}

std::string DeathLog::whenText(int64_t whenMs, const std::string& lang) {
    time_t sec = static_cast<time_t>(whenMs / 1000);
    std::tm ev = toLocalTm(sec);
    std::tm now = toLocalTm(static_cast<time_t>(currentEpochMs() / 1000));

    char hhmm[16] = {};
    std::snprintf(hhmm, sizeof(hhmm), "%d:%02d", ev.tm_hour, ev.tm_min);

    int diffDays = dayNumberLocal(now) - dayNumberLocal(ev);
    if (diffDays == 0) {
        return trf(lang, "death.when.today", {{"time", hhmm}});
    }
    if (diffDays == 1) {
        return trf(lang, "death.when.yesterday", {{"time", hhmm}});
    }
    char dm[16] = {};
    std::snprintf(dm, sizeof(dm), "%d/%d", ev.tm_mday, ev.tm_mon + 1);
    return trf(lang, "death.when.date", {{"date", dm}, {"time", hhmm}});
}

std::string DeathLog::line(const DeathEntry& entry, const std::string& lang) {
    return trf(lang, "death.line", {
        { "who",   whoName(entry.who, lang) },
        { "night", nightName(entry.night, lang) },
        { "hour",  hourText(entry.hour, lang) },
        { "power", std::to_string(entry.power) },
        { "when",  whenText(entry.whenMs, lang) },
    });
}

} // namespace fa
