#pragma once

#include <string>
#include <vector>

namespace fa {

struct CallCue {
    int offsetMs;
    const char* es;
    const char* en;
};

// Synchronized, paraphrased bilingual captions covering the full Night 1-5 phone calls.
// Nights 6 and 7 return an empty list (no phone call).
const std::vector<CallCue>& callSubtitlesForNight(int nightNumber);

// Full continuous transcript for the given night's call (single header, no repeated "Subtítulo:").
std::string callFullTranscript(int nightNumber, bool english);

// Full call broken into screen-reader-friendly paragraphs for the Help menu.
std::vector<std::string> callParagraphsForNight(int nightNumber, bool english);

// Concise spoken summary for the current night's phone call.
std::string callSummaryForNight(int nightNumber, bool english);

} // namespace fa
