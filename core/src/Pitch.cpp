#include <keydrop/Pitch.h>
#include "Fft.h"
#include <algorithm>
#include <cmath>

namespace keydrop {
using detail::cpx;

namespace {
constexpr double kMinHz = 30.0, kMaxHz = 1500.0, kThreshold = 0.15, kMaxSeconds = 20.0;
}

PitchResult detectPitch(const std::vector<float>& mono, double sr, double skipSeconds) {
    PitchResult res;
    const size_t W = size_t(std::ceil(sr / kMinHz)) + 2;  // integration window == max lag
    const size_t frameLen = 2 * W;
    const size_t minTau = std::max<size_t>(2, size_t(sr / kMaxHz));
    const size_t hop = std::max<size_t>(256, size_t(sr * 0.01));
    const size_t start = std::min(mono.size(), size_t(skipSeconds * sr));
    const size_t end = std::min(mono.size(), start + size_t(kMaxSeconds * sr));
    if (end <= start || end - start < frameLen / 2) return res;

    // Peak frame RMS, for the audibility gate.
    std::vector<size_t> frameStarts;
    for (size_t s = start; s + W <= end; s += hop) frameStarts.push_back(s);
    if (frameStarts.empty()) return res;
    std::vector<double> rms(frameStarts.size());
    double peakRms = 0;
    for (size_t f = 0; f < frameStarts.size(); ++f) {
        double e = 0;
        for (size_t j = 0; j < W; ++j) { double x = mono[frameStarts[f] + j]; e += x * x; }
        rms[f] = std::sqrt(e / W);
        peakRms = std::max(peakRms, rms[f]);
    }
    if (peakRms < 1e-5) return res;

    const size_t N = detail::nextPow2(3 * W);
    std::vector<cpx> A(N), X(N);
    std::vector<double> buf(frameLen), prefix(frameLen + 1), d(W), cmndf(W);
    std::vector<double> voiced, aperiodicity;
    size_t audible = 0;
    res.track.assign(frameStarts.size(), 0.0);

    for (size_t f = 0; f < frameStarts.size(); ++f) {
        if (rms[f] < peakRms * 0.01) continue;  // quieter than -40 dB of the loudest frame
        ++audible;
        for (size_t j = 0; j < frameLen; ++j) {
            size_t idx = frameStarts[f] + j;
            buf[j] = idx < mono.size() ? mono[idx] : 0.0;
        }
        std::fill(A.begin(), A.end(), cpx(0));
        std::fill(X.begin(), X.end(), cpx(0));
        for (size_t j = 0; j < W; ++j) A[j] = buf[j];
        for (size_t j = 0; j < frameLen; ++j) X[j] = buf[j];
        detail::fft(A); detail::fft(X);
        for (size_t k = 0; k < N; ++k) X[k] = std::conj(A[k]) * X[k];
        detail::fft(X, true);  // X[tau].real() = sum_j a[j] x[j+tau]

        prefix[0] = 0;
        for (size_t j = 0; j < frameLen; ++j) prefix[j + 1] = prefix[j] + buf[j] * buf[j];
        const double e0 = prefix[W];
        d[0] = 0;
        double running = 0;
        cmndf[0] = 1;
        for (size_t tau = 1; tau < W; ++tau) {
            double eTau = prefix[tau + W] - prefix[tau];
            d[tau] = std::max(0.0, e0 + eTau - 2 * X[tau].real());
            running += d[tau];
            cmndf[tau] = running > 0 ? d[tau] * tau / running : 1;
        }

        size_t best = 0;
        for (size_t tau = minTau; tau + 1 < W; ++tau) {
            if (cmndf[tau] < kThreshold) {
                while (tau + 1 < W && cmndf[tau + 1] < cmndf[tau]) ++tau;
                best = tau;
                break;
            }
        }
        if (!best) continue;
        double tauF = double(best);
        if (best > 1 && best + 1 < W) {
            double a = cmndf[best - 1], b = cmndf[best], c = cmndf[best + 1];
            double den = a - 2 * b + c;
            if (std::abs(den) > 1e-12) tauF += 0.5 * (a - c) / den;
        }
        double hz = sr / tauF;
        res.track[f] = hz;
        voiced.push_back(hz);
        aperiodicity.push_back(cmndf[best]);
    }

    if (audible == 0 || voiced.empty()) return res;
    std::vector<double> sorted = voiced;
    std::nth_element(sorted.begin(), sorted.begin() + sorted.size() / 2, sorted.end());
    res.hz = sorted[sorted.size() / 2];

    size_t stable = 0;
    double ap = 0;
    for (size_t i = 0; i < voiced.size(); ++i) {
        if (std::abs(1200 * std::log2(voiced[i] / res.hz)) < 50) ++stable;
        ap += aperiodicity[i];
    }
    ap /= double(voiced.size());
    res.voicedRatio = double(voiced.size()) / double(audible);
    res.stableFraction = double(stable) / double(voiced.size());
    // Few frames -> less trust.
    double amount = std::min(1.0, double(voiced.size()) / 10.0);
    res.confidence = std::clamp((1.0 - ap / kThreshold * 0.5) * res.voicedRatio * res.stableFraction * amount, 0.0, 1.0);
    return res;
}
} // namespace keydrop
