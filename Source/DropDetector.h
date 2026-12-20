#pragma once

#include <cmath>
#include <algorithm>
#include <iterator>

// Listens to a stereo track and decides where the song is:
//   Idle      - normal section / intro
//   Building  - bass taken out and energy rising (risers, snare rolls)
//   Drop      - bass slams back in after a build (one-shot event)
//   Riding    - inside the drop
// Pure C++ (no JUCE) so it can be unit-tested anywhere. Real-time safe.
class DropDetector
{
public:
    enum class State { Idle, Building, Riding };

    void prepare (double sampleRate);
    void reset();

    // sensitivity 0..1 (0.5 = default)
    void setSensitivity (float s)          { sensitivity = std::clamp (s, 0.0f, 1.0f); }
    void setTempo (double bpm)             { tempoBpm = (bpm > 40.0 && bpm < 300.0) ? bpm : 128.0; }

    // Feed audio. Returns true if a drop happened inside this block.
    bool process (const float* left, const float* right, int numSamples);

    State getState() const                 { return state; }
    float getBuildEnergy() const           { return buildEnergy; }   // 0..1
    float getTrackLevel() const            { return trackLevelDb; }  // short-term dBFS

private:
    struct OnePole
    {
        float a = 0.0f, z = 0.0f;
        void setCutoff (double fc, double sr) { a = (float) std::exp (-2.0 * 3.14159265358979 * fc / sr); }
        float lp (float x) { z = x + a * (z - x); return z; }
    };

    struct Smoother
    {
        float coef = 0.0f, v = 0.0f;
        void setTime (double seconds, double hopRate) { coef = (float) std::exp (-1.0 / (seconds * hopRate)); }
        float push (float x) { v = x + coef * (v - x); return v; }
    };

    void analyseHop();
    static float toDb (float energy) { return 10.0f * std::log10 (energy + 1.0e-12f); }
    double beatsToSeconds (double beats) const { return beats * 60.0 / tempoBpm; }

    double sr = 44100.0;
    double hopRate = 100.0;
    int hopSize = 441;
    int hopCount = 0;

    OnePole lowA, lowB;          // 2x one-pole low-pass (~120 Hz)
    OnePole highA, highB;        // used as low-pass to build a high-pass (~4 kHz)
    double accLow = 0, accHigh = 0, accFull = 0;

    Smoother lowFast, lowMed, highFast, fullShort, fullLong;
    float lowRef = 0.0f;         // "what normal bass sounds like in this song"

    // Recent low-band minimum (for detecting a jump)
    static constexpr int lowHistLen = 200; // 2 s of hops
    float lowHist[lowHistLen] {};
    int lowHistPos = 0;

    State state = State::Idle;
    double timeSec = 0.0;
    double bassLessSince = -1.0; // time bass went away
    double lastDropTime = -1000.0;
    double bassBackSince = -1.0;
    float breakMaxFullDb = -120.0f;
    float breakMinFullDb = 0.0f, breakMinHighDb = 0.0f;
    float buildTarget = 0.0f;
    float buildEnergy = 0.0f;
    float trackLevelDb = -120.0f;
    bool dropFlag = false;

    float sensitivity = 0.5f;
    double tempoBpm = 128.0;
};
