#pragma once
#include <cmath>
#include <random>
#include <vector>

namespace ts {
constexpr double kPi = 3.14159265358979323846;

inline double midiHz(int midi) { return 440.0 * std::pow(2.0, (midi - 69) / 12.0); }

inline std::vector<float> sine(double hz, double secs, double sr, float amp = 0.5f) {
    std::vector<float> out(size_t(secs * sr));
    for (size_t i = 0; i < out.size(); ++i) out[i] = amp * float(std::sin(2 * kPi * hz * i / sr));
    return out;
}

// Band-limited saw (additive), like a synth bass.
inline std::vector<float> saw(double hz, double secs, double sr, float amp = 0.5f) {
    std::vector<float> out(size_t(secs * sr), 0.0f);
    for (int k = 1; k * hz < sr * 0.45 && k <= 40; ++k)
        for (size_t i = 0; i < out.size(); ++i)
            out[i] += amp * float(std::sin(2 * kPi * k * hz * i / sr) / k) * 0.6f;
    return out;
}

// Piano-ish tones (a few harmonics each) stacked.
inline std::vector<float> chord(const std::vector<double>& hzs, double secs, double sr) {
    std::vector<float> out(size_t(secs * sr), 0.0f);
    for (double hz : hzs)
        for (int k = 1; k <= 5; ++k)
            for (size_t i = 0; i < out.size(); ++i)
                out[i] += float(0.15 * std::sin(2 * kPi * k * hz * i / sr) / (k * k));
    return out;
}

// Notes played one after another.
inline std::vector<float> melody(const std::vector<int>& midis, double noteSecs, double sr) {
    std::vector<float> out;
    for (int m : midis) {
        auto n = chord({midiHz(m)}, noteSecs, sr);
        for (size_t i = 0; i < n.size(); ++i) n[i] *= float(std::exp(-2.0 * i / sr));
        out.insert(out.end(), n.begin(), n.end());
    }
    return out;
}

// Sine with exponential pitch drop and amplitude decay (808 / tonal kick).
inline std::vector<float> kick808(double startHz, double endHz, double secs, double sr,
                                  double dropSecs = 0.04) {
    std::vector<float> out(size_t(secs * sr));
    double phase = 0;
    for (size_t i = 0; i < out.size(); ++i) {
        double t = i / sr;
        double hz = endHz + (startHz - endHz) * std::exp(-t / dropSecs);
        phase += 2 * kPi * hz / sr;
        out[i] = float(0.8 * std::sin(phase) * std::exp(-t * 3.0));
    }
    return out;
}

inline std::vector<float> noise(double secs, double sr) {
    std::mt19937 rng(42);
    std::uniform_real_distribution<float> d(-0.5f, 0.5f);
    std::vector<float> out(size_t(secs * sr));
    for (auto& s : out) s = d(rng);
    return out;
}

// Short noisy click with fast decay (non-tonal kick).
inline std::vector<float> clickKick(double sr) {
    auto n = noise(0.25, sr);
    for (size_t i = 0; i < n.size(); ++i) n[i] *= float(std::exp(-40.0 * i / sr));
    return n;
}
} // namespace ts
