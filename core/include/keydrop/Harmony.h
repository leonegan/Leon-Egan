#pragma once
#include <array>
#include <string>

namespace keydrop {
struct ChordResult {
    int root = -1;
    std::string quality;  // "maj", "min", "7", "maj7", "min7", "dim", "aug", "sus2", "sus4", "add9"
    std::string name;     // e.g. "A min7"
    double confidence = 0;
};

struct KeyResult {
    int tonic = -1;
    bool minor = false;
    std::string name;  // e.g. "C major"
    std::string alt;   // close second key (often the relative key), or ""
    double confidence = 0;
};

ChordResult detectChord(const std::array<double, 12>& pcp, int bassPc = -1);
KeyResult detectKey(const std::array<double, 12>& pcp);
} // namespace keydrop
