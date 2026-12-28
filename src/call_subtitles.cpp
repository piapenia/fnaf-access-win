#include "call_subtitles.h"
#include "locale.h"

namespace fa {

const std::vector<CallCue>& callSubtitlesForNight(int nightNumber) {
    static const std::vector<CallCue> kEmpty;

    static const std::vector<CallCue> kNight1 = {
        { 18900,  "sub.n1.0" },
        { 27500,  "sub.n1.1" },
        { 42400,  "sub.n1.2" },
        { 53100,  "sub.n1.3" },
        { 64600,  "sub.n1.4" },
        { 75000,  "sub.n1.5" },
        { 86400,  "sub.n1.6" },
        { 99000,  "sub.n1.7" },
        { 114000, "sub.n1.8" },
        { 126000, "sub.n1.9" },
        { 138000, "sub.n1.10" },
        { 149000, "sub.n1.11" },
        { 163500, "sub.n1.12" },
        { 176000, "sub.n1.13" },
        { 188000, "sub.n1.14" },
        { 196500, "sub.n1.15" },
    };

    static const std::vector<CallCue> kNight2 = {
        { 18700, "sub.n2.0" },
        { 25700, "sub.n2.1" },
        { 32900, "sub.n2.2" },
        { 40100, "sub.n2.3" },
        { 48800, "sub.n2.4" },
        { 56000, "sub.n2.5" },
        { 64000, "sub.n2.6" },
        { 72000, "sub.n2.7" },
        { 80200, "sub.n2.8" },
        { 88000, "sub.n2.9" },
        { 94700, "sub.n2.10" },
    };

    static const std::vector<CallCue> kNight3 = {
        { 19700, "sub.n3.0" },
        { 25100, "sub.n3.1" },
        { 31000, "sub.n3.2" },
        { 37000, "sub.n3.3" },
        { 43000, "sub.n3.4" },
        { 49600, "sub.n3.5" },
        { 56200, "sub.n3.6" },
        { 61600, "sub.n3.7" },
        { 65500, "sub.n3.8" },
        { 69000, "sub.n3.9" },
    };

    static const std::vector<CallCue> kNight4 = {
        { 17600, "sub.n4.0" },
        { 22500, "sub.n4.1" },
        { 27000, "sub.n4.2" },
        { 31000, "sub.n4.3" },
        { 35500, "sub.n4.4" },
        { 40000, "sub.n4.5" },
        { 45000, "sub.n4.6" },
        { 49500, "sub.n4.7" },
        { 54000, "sub.n4.8" },
        { 58500, "sub.n4.9" },
    };

    static const std::vector<CallCue> kNight5 = {
        { 17000, "sub.n5.0" },
        { 24000, "sub.n5.1" },
        { 31000, "sub.n5.2" },
    };

    switch (nightNumber) {
    case 1: return kNight1;
    case 2: return kNight2;
    case 3: return kNight3;
    case 4: return kNight4;
    case 5: return kNight5;
    default: return kEmpty;
    }
}

std::string callCueText(int nightNumber, size_t cueIndex, const std::string& lang) {
    const auto& cues = callSubtitlesForNight(nightNumber);
    if (cueIndex >= cues.size()) return {};
    return tr(lang, cues[cueIndex].key);
}

std::string callFullTranscript(int nightNumber, const std::string& lang) {
    const auto& cues = callSubtitlesForNight(nightNumber);
    if (cues.empty()) {
        return tr(lang, "sub.none");
    }
    std::string out = trf(lang, "sub.header.full", {{"n", std::to_string(nightNumber)}});
    for (size_t i = 0; i < cues.size(); ++i) {
        if (i > 0) out += " ";
        out += tr(lang, cues[i].key);
    }
    return out;
}

std::vector<std::string> callParagraphsForNight(int nightNumber, const std::string& lang) {
    const auto& cues = callSubtitlesForNight(nightNumber);
    if (cues.empty()) {
        return { tr(lang, "sub.none") };
    }
    std::vector<std::string> out;
    out.reserve(cues.size() + 1);
    out.push_back(trf(lang, "sub.header.paragraphs", {{"n", std::to_string(nightNumber)}}));
    for (const auto& c : cues) {
        out.push_back(tr(lang, c.key));
    }
    return out;
}

std::string callSummaryForNight(int nightNumber, const std::string& lang) {
    switch (nightNumber) {
    case 1: return tr(lang, "sub.summary.1");
    case 2: return tr(lang, "sub.summary.2");
    case 3: return tr(lang, "sub.summary.3");
    case 4: return tr(lang, "sub.summary.4");
    case 5: return tr(lang, "sub.summary.5");
    default: return tr(lang, "sub.none");
    }
}

} // namespace fa
