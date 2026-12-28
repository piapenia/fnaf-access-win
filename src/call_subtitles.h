#pragma once

#include <string>
#include <vector>

namespace fa {

struct CallCue {
    int offsetMs;
    const char* key;
};

// Synchronized WAV-verified timings covering Night 1-5 phone calls.
// Nights 6 and 7 return an empty list (no phone call).
const std::vector<CallCue>& callSubtitlesForNight(int nightNumber);

// Localized text for a single phone call cue.
std::string callCueText(int nightNumber, size_t cueIndex, const std::string& lang);

// Full continuous transcript for the given night's call.
std::string callFullTranscript(int nightNumber, const std::string& lang);

// Full call broken into screen-reader-friendly paragraphs for the Help menu.
std::vector<std::string> callParagraphsForNight(int nightNumber, const std::string& lang);

// Concise spoken summary for the current night's phone call.
std::string callSummaryForNight(int nightNumber, const std::string& lang);

} // namespace fa
