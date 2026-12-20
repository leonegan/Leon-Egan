#pragma once
#include <vector>

namespace keydrop {
// Offline pitch shift of a whole sample. Length, channel count and sample rate are kept.
// channels[c][i]; semitones may be fractional (cents correction).
std::vector<std::vector<float>> shift(const std::vector<std::vector<float>>& channels, double sr,
                                      double semitones, bool preserveFormants);
} // namespace keydrop
