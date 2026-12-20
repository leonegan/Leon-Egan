#include <keydrop/Analyzer.h>
#include <keydrop/Chroma.h>
#include <keydrop/Harmony.h>
#include <keydrop/Notes.h>
#include <keydrop/Pitch.h>
#include <algorithm>
#include <cmath>

namespace keydrop {
namespace {
constexpr double kKickSkip = 0.03;  // ignore the click / pitch drop

struct Envelope { double peak = 0; double attack = 0; double length = 0; };

// Peak level, time to peak, and time until the level stays below -30 dB of peak.
Envelope envelope(const std::vector<float>& x, double sr) {
    Envelope e;
    const size_t blk = std::max<size_t>(1, size_t(sr * 0.005));
    std::vector<double> lv;
    for (size_t s = 0; s < x.size(); s += blk) {
        double m = 0;
        for (size_t i = s; i < std::min(x.size(), s + blk); ++i) m = std::max(m, double(std::abs(x[i])));
        lv.push_back(m);
    }
    if (lv.empty()) return e;
    auto pk = std::max_element(lv.begin(), lv.end());
    e.peak = *pk;
    e.attack = double(pk - lv.begin()) * blk / sr;
    size_t last = 0;
    for (size_t i = 0; i < lv.size(); ++i) if (lv[i] > e.peak * 0.0316) last = i;
    e.length = double(last + 1) * blk / sr;
    return e;
}

Analysis fromPitch(const PitchResult& p, SampleType t) {
    Analysis a;
    a.type = t;
    if (p.hz <= 0 || p.confidence < 0.3) {
        a.label = "No clear pitch";
        a.confidence = p.confidence;
        if (p.hz > 0) { a.alt = "Best guess: " + noteNameWithOctave(freqToMidi(p.hz)); }
        return a;
    }
    a.hz = p.hz;
    a.midi = freqToMidi(p.hz);
    a.pitchClass = ((a.midi % 12) + 12) % 12;
    a.cents = centsOff(p.hz);
    a.label = noteNameWithOctave(a.midi);
    a.confidence = p.confidence;
    return a;
}

Analysis fromChord(const ChromaResult& c) {
    Analysis a;
    a.type = SampleType::Chord;
    auto ch = detectChord(c.pcp, c.bassPc);
    if (ch.root < 0) { a.label = "No clear chord"; return a; }
    a.pitchClass = ch.root;
    a.quality = ch.quality;
    a.label = ch.name;
    a.confidence = ch.confidence;
    auto k = detectKey(c.pcp);
    if (k.tonic >= 0) a.alt = "Key: " + k.name;
    return a;
}

Analysis fromKey(const ChromaResult& c) {
    Analysis a;
    a.type = SampleType::Loop;
    auto k = detectKey(c.pcp);
    if (k.tonic < 0) { a.label = "No clear key"; return a; }
    a.pitchClass = k.tonic;
    a.quality = k.minor ? "minor" : "major";
    a.label = k.name;
    if (!k.alt.empty()) a.alt = "or " + k.alt;
    a.confidence = k.confidence;
    return a;
}

std::vector<float> slice(const std::vector<float>& x, size_t from, size_t to) {
    return std::vector<float>(x.begin() + std::min(from, x.size()), x.begin() + std::min(to, x.size()));
}
} // namespace

std::string typeName(SampleType t) {
    switch (t) {
        case SampleType::Kick: return "Kick";
        case SampleType::Bass: return "Bass";
        case SampleType::Note: return "Note";
        case SampleType::Chord: return "Chord";
        case SampleType::Loop: return "Loop";
        default: return "Unpitched";
    }
}

Analysis analyzeAs(const std::vector<float>& mono, double sr, SampleType t) {
    switch (t) {
        case SampleType::Kick: return fromPitch(detectPitch(mono, sr, kKickSkip), t);
        case SampleType::Bass:
        case SampleType::Note: return fromPitch(detectPitch(mono, sr), t);
        case SampleType::Chord: return fromChord(chroma(mono, sr));
        case SampleType::Loop: return fromKey(chroma(mono, sr));
        default: { Analysis a; a.label = "Unpitched"; return a; }
    }
}

Analysis analyze(const std::vector<float>& mono, double sr) {
    Analysis silent;
    silent.label = "Silent / no pitch";
    auto env = envelope(mono, sr);
    if (env.peak < 0.001) return silent;  // below -60 dBFS

    const bool percussive = env.attack < 0.02;
    const bool shortHit = percussive && env.length < 0.6;

    auto p = detectPitch(mono, sr, percussive ? kKickSkip : 0.0);
    auto c = chroma(mono, sr);
    const bool steadyPitch = p.hz > 0 && p.voicedRatio > 0.6 && p.stableFraction > 0.7 && p.confidence > 0.3;

    if (shortHit && (p.hz <= 0 || p.hz < 200)) return fromPitch(p, SampleType::Kick);

    if (steadyPitch && c.strongBins <= 2)
        return fromPitch(p, p.hz < 250 ? SampleType::Bass : SampleType::Note);

    // Pitched but moving (melody / vocal phrase): key, unless it's short with chord-like chroma.
    const bool movingPitch = p.hz > 0 && p.voicedRatio > 0.6 && !steadyPitch;
    if (movingPitch && (c.strongBins < 3 || mono.size() > size_t(3 * sr))) return fromKey(c);

    if (c.strongBins >= 3 || p.hz <= 0) {
        if (c.strongBins == 0) { silent.label = "No clear pitch"; return silent; }
        // Chord if both halves agree on the chord, otherwise a loop / progression.
        if (mono.size() > size_t(2 * sr)) {
            size_t h = mono.size() / 2;
            auto a1 = detectChord(chroma(slice(mono, 0, h), sr).pcp);
            auto a2 = detectChord(chroma(slice(mono, h, mono.size()), sr).pcp);
            if (a1.name != a2.name) return fromKey(c);
        }
        return fromChord(c);
    }
    return fromPitch(p, p.hz < 250 ? SampleType::Bass : SampleType::Note);
}

std::string rootName(const Analysis& a, int semitones) {
    if (a.pitchClass < 0) return "";
    return noteName(a.pitchClass + semitones);
}

std::string transposedLabel(const Analysis& a, int semitones) {
    if (a.pitchClass < 0) return a.label;
    switch (a.type) {
        case SampleType::Chord: return noteName(a.pitchClass + semitones) + " " + a.quality;
        case SampleType::Loop: return noteName(a.pitchClass + semitones) + " " + a.quality;
        default: return a.midi >= 0 ? noteNameWithOctave(a.midi + semitones) : noteName(a.pitchClass + semitones);
    }
}
} // namespace keydrop
