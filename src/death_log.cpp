#include "death_log.h"

#include <chrono>
#include <cstdio>
#include <ctime>
#include <fstream>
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
    std::ifstream in(path);
    if (!in) return lines;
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
    std::ofstream out(path, std::ios::trunc);
    if (!out) return;
    for (const auto& l : lines) {
        out << l << "\n";
    }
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
    std::remove(path_.c_str());
}

std::string DeathLog::whoName(const std::string& who, bool en) {
    if (who == "FOXY") return "Foxy";
    if (who == "CHICA") return "Chica";
    if (who == "BONNIE") return "Bonnie";
    if (who == "FREDDY") return "Freddy";
    if (who == "FREDDY_DARK") return en ? "Freddy, power out" : "Freddy, sin batería";
    if (who == "GOLDEN") return en ? "Golden Freddy" : "Freddy dorado";
    return en ? "unknown" : "desconocido";
}

std::string DeathLog::cause(const DeathEntry& entry, bool en) {
    if (entry.who == "FOXY") {
        if (entry.flags & 2) {
            return en
                ? "Foxy left Pirate Cove and you didn't look at him on camera 2A: after 25 seconds he went straight to the left door, without running or footsteps. When the cove on 1C is empty, check 2A to make him run, or close the left door."
                : "Foxy salió de Pirate Cove y no lo miraste en la cámara 2A: a los 25 segundos llegó directamente a la puerta izquierda, sin correr y sin pasos. Cuando la cueva de la 1C esté vacía, mira la 2A para hacerlo correr, o cierra la puerta izquierda.";
        }
        if (entry.flags & 1) {
            return en
                ? "Foxy ran into the open left door while your monitor was up. When you hear his steps or the three beeps, close the monitor and the left door right away."
                : "Foxy llegó corriendo a la puerta izquierda abierta mientras tenías el monitor abierto. Al oír sus pasos o los tres pitidos, cierra el monitor y la puerta izquierda enseguida.";
        }
        return en
            ? "Foxy ran into the left door and it was open. When you hear his steps or the three beeps, close the left door. Checking camera 1C now and then slows him down."
            : "Foxy llegó corriendo a la puerta izquierda y estaba abierta. Al oír sus pasos o los tres pitidos, cierra la puerta izquierda. Mirar la cámara 1C de vez en cuando lo frena.";
    }
    if (entry.who == "BONNIE") {
        return en
            ? "Bonnie got in through the left door while you were on the cameras with that door open. Check the left light often and close the door if he is there."
            : "Bonnie entró por la puerta izquierda mientras mirabas las cámaras con esa puerta abierta. Revisa la luz izquierda con frecuencia y ciérrala si está en la puerta.";
    }
    if (entry.who == "CHICA") {
        return en
            ? "Chica got in through the right door while you were on the cameras with that door open. Check the right light often and close the door if she is at the window."
            : "Chica entró por la puerta derecha mientras mirabas las cámaras con esa puerta abierta. Revisa la luz derecha con frecuencia y ciérrala si está en la ventana.";
    }
    if (entry.who == "FREDDY") {
        return en
            ? "Freddy got in through the right door while you were on the cameras. Follow him on cameras 4A and 4B and close the right door when he is at the east hall corner."
            : "Freddy entró por la puerta derecha mientras mirabas las cámaras. Síguelo en las cámaras 4A y 4B y cierra la puerta derecha cuando esté en la esquina del pasillo este.";
    }
    if (entry.who == "FREDDY_DARK") {
        return en
            ? "The power ran out and Freddy got you in the dark. Use doors and lights only when needed."
            : "Se acabó la batería y Freddy te atrapó en la oscuridad. Usa las puertas y las luces sólo cuando haga falta.";
    }
    if (entry.who == "GOLDEN") {
        return en
            ? "You kept looking at Golden Freddy in the office. If he shows up, raise the monitor right away."
            : "Te quedaste mirando a Freddy dorado en la oficina. Si aparece, levanta el monitor enseguida.";
    }
    return "";
}

std::string DeathLog::nightName(int night, bool en) {
    if (night == 7) return en ? "custom night" : "noche personalizada";
    return (en ? "night " : "noche ") + std::to_string(night);
}

std::string DeathLog::hourText(int hour, bool en) {
    int h = (hour == 0) ? 12 : hour;
    if (en) return std::to_string(h) + " AM";
    if (h == 1) return "la 1 AM";
    return "las " + std::to_string(h) + " AM";
}

std::string DeathLog::whenText(int64_t whenMs, bool en) {
    time_t sec = static_cast<time_t>(whenMs / 1000);
    std::tm ev = toLocalTm(sec);
    std::tm now = toLocalTm(static_cast<time_t>(currentEpochMs() / 1000));

    char hhmm[16] = {};
    std::snprintf(hhmm, sizeof(hhmm), "%d:%02d", ev.tm_hour, ev.tm_min);

    int diffDays = dayNumberLocal(now) - dayNumberLocal(ev);
    if (diffDays == 0) {
        return std::string(en ? "today at " : "hoy a las ") + hhmm;
    }
    if (diffDays == 1) {
        return std::string(en ? "yesterday at " : "ayer a las ") + hhmm;
    }
    char dm[16] = {};
    std::snprintf(dm, sizeof(dm), "%d/%d", ev.tm_mday, ev.tm_mon + 1);
    return std::string(dm) + (en ? " at " : " a las ") + hhmm;
}

std::string DeathLog::line(const DeathEntry& entry, bool en) {
    return whoName(entry.who, en) + ", "
        + nightName(entry.night, en)
        + (en ? ", at " : ", a ") + hourText(entry.hour, en)
        + (en ? ", with " : ", con ") + std::to_string(entry.power)
        + (en ? " percent power, " : " por ciento de batería, ")
        + whenText(entry.whenMs, en) + ".";
}

} // namespace fa
