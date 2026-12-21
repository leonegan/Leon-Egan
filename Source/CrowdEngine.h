#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <vector>
#include "SampleLibrary.h"
#include "Venue.h"

// Plays a club crowd from real recordings, heard from inside the crowd.
// Three distance layers (close / mid / far), anti-repetition, and a
// simple "intensity" model driven by the song (build energy + drop events).
class CrowdEngine
{
public:
    struct Settings
    {
        float crowd = 0.3f;         // 0..1 (how full the venue is)
        int venue = Venue::Club;
        float hype = 0.6f;          // 0..1
        bool clapsOnBeat = true;
        float chatter = 1.0f;       // time of night: how much talking
        float whistles = 1.0f;      // time of night: screams / whistles
        float door = 0.0f;          // smoking area: 0 door shut .. 1 open
    };

    explicit CrowdEngine (const SampleLibrary& lib) : library (lib) {}

    void prepare (double sampleRate, int maxBlock);
    void reset();

    void setSettings (const Settings& s) { settings = s; applyVenue (s.venue); }

    // Song-state inputs, called once per block before render()
    void setBuildEnergy (float e)            { buildEnergy = juce::jlimit (0.0f, 1.0f, e); }
    void setRiding (bool r)                  { riding = r; }
    void triggerDrop();
    void setActive (bool a)                  { active = a; }    // false = fade crowd out (transport stopped)
    void setBeatInfo (double bpm, double ppq, bool hasPpq);

    // Adds the crowd into out (stereo)
    void render (juce::AudioBuffer<float>& out, int numSamples);

    float getIntensity() const               { return intensity; }

private:
    enum Bus { Close = 0, Mid = 1, Far = 2, NumBuses = 3 };

    struct Voice
    {
        const juce::AudioBuffer<float>* buf = nullptr;
        double pos = 0.0, rate = 1.0;
        float gain = 0.0f, panL = 0.7f, panR = 0.7f;
        int bus = Mid;
        int fadeIn = 0, fadeOut = 0, age = 0, endAt = 0; // in samples
        bool loopBed = false;   // continuous layer voice (bed / roar)
        int layerSlot = -1;
        bool active = false;
    };

    // Continuous layers: each has two voices that crossfade at random points
    struct Layer
    {
        SampleLibrary::Category cat;
        int bus;
        float level = 0.0f;       // current smoothed level
        float target = 0.0f;
        int voiceA = -1, voiceB = -1;
        int samplesToNextSwap = 0;
    };

    int startVoice (SampleLibrary::Category cat, int bus, float gain, float pitchSemis,
                    int fadeInSamples, bool loopBed, double startFraction, int layerSlot = -1);
    void scheduleOneShots (int numSamples);
    void updateLayers (int numSamples);
    void fireClaps (int offset);
    float rand01() { return rng.nextFloat(); }
    void applyVenue (int v);
    int currentVenue = -1;
    float venueScale = 1.0f;   // bigger venues = bigger roar

    const SampleLibrary& library;
    Settings settings;
    double sr = 44100.0;
    juce::Random rng { 0x5eed };

    static constexpr int maxVoices = 96;
    std::array<Voice, maxVoices> voices;
    std::vector<Layer> layers;

    juce::AudioBuffer<float> busBuf;   // 6 channels: close L/R, mid L/R, far L/R
    juce::dsp::Reverb midVerb, farVerb;
    juce::dsp::StateVariableTPTFilter<float> farLowpass, closeHighpass;
    juce::dsp::StateVariableTPTFilter<float> wallA, wallB;   // smoking area: the crowd inside, through the wall

    float buildEnergy = 0.0f;
    bool riding = false;
    bool active = true;
    float activeGain = 1.0f;
    float intensity = 0.15f;         // 0..1 overall excitement
    float dropBoost = 0.0f;          // decays after a drop
    double sinceDrop = 1.0e9;        // seconds

    double bpm = 128.0, lastPpq = 0.0, internalBeatPhase = 0.0;
    bool havePpq = false;
    int clapBeatOffset = -1;         // sample offset of beat in this block, -1 none

    std::vector<int> pendingBurst;   // sample delays for drop-burst one-shots
};
