#include <keydrop/Harmony.h>
#include <keydrop/Notes.h>
#include <algorithm>
#include <cmath>
#include <vector>

namespace keydrop {
namespace {
struct Tmpl { const char* q; std::vector<int> iv; };
const std::vector<Tmpl> kChords = {
    {"maj", {0, 4, 7}},     {"min", {0, 3, 7}},     {"7", {0, 4, 7, 10}},
    {"maj7", {0, 4, 7, 11}}, {"min7", {0, 3, 7, 10}}, {"dim", {0, 3, 6}},
    {"aug", {0, 4, 8}},     {"sus2", {0, 2, 7}},    {"sus4", {0, 5, 7}},
    {"add9", {0, 2, 4, 7}},
};
// Krumhansl-Kessler key profiles.
const double kMajor[12] = {6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88};
const double kMinor[12] = {6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17};

double sum(const std::array<double, 12>& p) { double s = 0; for (double x : p) s += x; return s; }

double pearson(const double* a, const double* b) {
    double ma = 0, mb = 0;
    for (int i = 0; i < 12; ++i) { ma += a[i]; mb += b[i]; }
    ma /= 12; mb /= 12;
    double num = 0, da = 0, db = 0;
    for (int i = 0; i < 12; ++i) { num += (a[i] - ma) * (b[i] - mb); da += (a[i] - ma) * (a[i] - ma); db += (b[i] - mb) * (b[i] - mb); }
    return (da > 0 && db > 0) ? num / std::sqrt(da * db) : 0;
}
} // namespace

ChordResult detectChord(const std::array<double, 12>& pcp, int bassPc) {
    ChordResult best;
    if (sum(pcp) <= 0) return best;
    double norm = 0;
    for (double x : pcp) norm += x * x;
    norm = std::sqrt(norm);

    double bestScore = -1, second = -1;
    for (int root = 0; root < 12; ++root) {
        for (const auto& t : kChords) {
            double dot = 0;
            for (int iv : t.iv) dot += pcp[(root + iv) % 12];
            double score = dot / (norm * std::sqrt(double(t.iv.size())));
            if (root == bassPc) score += 0.03;  // prefer root position
            if (score > bestScore) {
                second = bestScore;
                bestScore = score;
                best.root = root;
                best.quality = t.q;
            } else if (score > second) {
                second = score;
            }
        }
    }
    best.name = noteName(best.root) + " " + best.quality;
    double margin = std::clamp((bestScore - second) / 0.1, 0.0, 1.0);
    best.confidence = std::clamp(std::min(bestScore, 1.0) * (0.6 + 0.4 * margin), 0.0, 1.0);
    return best;
}

KeyResult detectKey(const std::array<double, 12>& pcp) {
    KeyResult res;
    if (sum(pcp) <= 0) return res;
    struct Cand { int tonic; bool minor; double r; };
    std::vector<Cand> c;
    for (int t = 0; t < 12; ++t) {
        double rot[12];
        for (int i = 0; i < 12; ++i) rot[i] = pcp[(t + i) % 12];
        c.push_back({t, false, pearson(rot, kMajor)});
        c.push_back({t, true, pearson(rot, kMinor)});
    }
    std::sort(c.begin(), c.end(), [](const Cand& a, const Cand& b) { return a.r > b.r; });
    auto name = [](const Cand& k) { return noteName(k.tonic) + (k.minor ? " minor" : " major"); };
    res.tonic = c[0].tonic;
    res.minor = c[0].minor;
    res.name = name(c[0]);
    if (c[0].r - c[1].r < 0.05) res.alt = name(c[1]);
    double margin = std::clamp((c[0].r - c[1].r) / 0.1, 0.0, 1.0);
    res.confidence = std::clamp(c[0].r * (0.6 + 0.4 * margin), 0.0, 1.0);
    return res;
}
} // namespace keydrop
