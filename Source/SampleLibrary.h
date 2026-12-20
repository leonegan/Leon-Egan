#pragma once

#include <juce_audio_formats/juce_audio_formats.h>
#include <array>
#include <vector>

// Holds every crowd recording, decoded to float at load time (never on the
// audio thread). Categories match the folders in /Samples.
class SampleLibrary
{
public:
    enum Category { Bed = 0, Cheer, Shout, Whistle, Applause, ClapHit, NumCategories };

    struct Sample
    {
        juce::AudioBuffer<float> buffer;   // always 2 channels
        double sampleRate = 44100.0;
        juce::String name;
    };

    SampleLibrary();

    // Load the recordings built into the plugin.
    void loadEmbedded();
    // Optional: load the user's own recordings from folder/<category>/*.wav etc.
    // Returns number of files loaded.
    int loadFromFolder (const juce::File& folder);

    int count (Category c) const { return (int) samples[(size_t) c].size(); }
    const Sample& get (Category c, int index) const { return samples[(size_t) c][(size_t) index]; }

    // Random pick that avoids the last few picks in that category.
    // Audio-thread safe (no allocation). Returns -1 if empty.
    int pick (Category c, juce::Random& rng) const;

    static const char* categoryFolder (Category c);

private:
    void addFromReader (Category c, juce::AudioFormatReader& reader, const juce::String& name);
    void makeClapHits();

    juce::AudioFormatManager formats;
    std::array<std::vector<Sample>, NumCategories> samples;

    static constexpr int historyLen = 4;
    mutable std::array<std::array<int, historyLen>, NumCategories> history {};
    mutable std::array<int, NumCategories> historyPos {};
};
