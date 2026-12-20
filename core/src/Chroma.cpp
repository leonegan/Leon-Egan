#include <keydrop/Chroma.h>
#include "Fft.h"
#include <algorithm>
#include <cmath>

namespace keydrop {
using detail::cpx;

ChromaResult chroma(const std::vector<float>& mono, double sr) {
    ChromaResult res;
    const size_t N = sr > 60000 ? 16384 : 8192;
    const size_t hop = N / 2;
    const size_t end = std::min(mono.size(), size_t(30.0 * sr));
    if (end < 256) return res;

    std::vector<double> window(N);
    for (size_t i = 0; i < N; ++i) window[i] = 0.5 - 0.5 * std::cos(2 * M_PI * i / (N - 1));

    std::array<double, 12> acc{};
    std::array<double, 12> bassAcc{};
    std::vector<cpx> X(N);
    std::vector<double> mag(N / 2);
    const size_t lo = size_t(50.0 * N / sr), hi = std::min(N / 2 - 2, size_t(5000.0 * N / sr));

    for (size_t s = 0; s < end; s += hop) {
        for (size_t i = 0; i < N; ++i) X[i] = (s + i < end) ? mono[s + i] * window[i] : 0.0;
        detail::fft(X);
        double frameMax = 0;
        for (size_t k = 0; k < N / 2; ++k) { mag[k] = std::abs(X[k]); frameMax = std::max(frameMax, mag[k]); }
        if (frameMax < 1e-3) continue;
        for (size_t k = std::max<size_t>(lo, 1); k <= hi; ++k) {
            if (mag[k] < frameMax * 0.02 || mag[k] < mag[k - 1] || mag[k] < mag[k + 1]) continue;
            // Parabolic interpolation on log magnitude for the true peak frequency.
            double a = std::log(mag[k - 1] + 1e-12), b = std::log(mag[k] + 1e-12), c = std::log(mag[k + 1] + 1e-12);
            double den = a - 2 * b + c;
            double off = std::abs(den) > 1e-12 ? 0.5 * (a - c) / den : 0.0;
            double hz = (k + off) * sr / N;
            double midi = 69 + 12 * std::log2(hz / 440.0);
            int pc = ((int(std::lround(midi)) % 12) + 12) % 12;
            double w = mag[k];
            acc[pc] += w;
            if (hz < 260) bassAcc[pc] += w;
        }
    }
    double mx = *std::max_element(acc.begin(), acc.end());
    if (mx <= 0) return res;
    for (int i = 0; i < 12; ++i) {
        res.pcp[i] = acc[i] / mx;
        if (res.pcp[i] >= 0.5) ++res.strongBins;
    }
    auto bi = std::max_element(bassAcc.begin(), bassAcc.end());
    if (*bi > mx * 0.1) res.bassPc = int(bi - bassAcc.begin());
    return res;
}
} // namespace keydrop
