#pragma once
#include <vector>

namespace keydrop {
struct PitchResult {
    double hz = 0;              // median f0 of voiced frames (0 if none)
    double confidence = 0;      // 0..1
    double voicedRatio = 0;     // voiced frames / audible frames
    double stableFraction = 0;  // voiced frames within 50 cents of hz
    std::vector<double> track;  // per-frame f0, 0 = unvoiced/quiet
};

// Monophonic pitch via YIN (30-1500 Hz). Frames before skipSeconds are ignored.
PitchResult detectPitch(const std::vector<float>& mono, double sr, double skipSeconds = 0.0);
} // namespace keydrop
