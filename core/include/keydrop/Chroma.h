#pragma once
#include <array>
#include <vector>

namespace keydrop {
struct ChromaResult {
    std::array<double, 12> pcp{};  // pitch-class profile, max = 1 (all 0 for silence)
    int bassPc = -1;               // pitch class of the strongest low (< 260 Hz) peak, -1 if none
    int strongBins = 0;            // bins >= 0.5
};

// Pitch-class profile from spectral peaks between 50 and 5000 Hz (first 30 s).
ChromaResult chroma(const std::vector<float>& mono, double sr);
} // namespace keydrop
