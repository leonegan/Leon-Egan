#pragma once
#include <string>
#include <vector>

namespace keydrop {
enum class SampleType { Kick, Bass, Note, Chord, Loop, Unpitched };

struct Analysis {
    SampleType type = SampleType::Unpitched;
    std::string label;      // "F1", "A min7", "C major", "No clear pitch"
    std::string alt;        // "Key: A minor", "or A minor", ""
    int pitchClass = -1;    // note / chord root / key tonic, -1 if none
    int midi = -1;          // single notes only
    std::string quality;    // chord quality, "major"/"minor" for keys, "" for notes
    double hz = 0;          // single notes only
    double cents = 0;       // single notes only, -50..+50
    double confidence = 0;  // 0..1
};

Analysis analyze(const std::vector<float>& mono, double sr);                  // auto type
Analysis analyzeAs(const std::vector<float>& mono, double sr, SampleType t);  // forced type
std::string typeName(SampleType t);
// Label after moving by `semitones`, e.g. "F1" +7 -> "C2", "A min7" +3 -> "C min7".
std::string transposedLabel(const Analysis& a, int semitones);
// Short root name used on the fader, e.g. "F" or "C#"; "" if no pitch.
std::string rootName(const Analysis& a, int semitones = 0);
} // namespace keydrop
