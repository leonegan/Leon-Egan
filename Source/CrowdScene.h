#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <vector>

// Animated club: stick-figure crowd (no faces) dancing under club lights.
// Reacts to the song state: idle sway -> build bounce + claps -> drop jump.
class CrowdScene : public juce::Component
{
public:
    struct Frame
    {
        double timeSec = 0.0;     // free-running clock
        double beat = 0.0;        // beat position (ppq), drives the dancing
        float intensity = 0.15f;  // 0..1 crowd energy
        float buildEnergy = 0.0f; // 0..1
        int status = 0;           // 0 idle, 1 building, 2 drop, 3 riding
        float crowdSize = 600.0f; // 200..1500
        float sinceDrop = 99.0f;  // seconds
    };

    CrowdScene();
    void setFrame (const Frame& f) { frame = f; repaint(); }
    void paint (juce::Graphics& g) override;

    // Draw the scene anywhere (used for the cover image too)
    void paintScene (juce::Graphics& g, juce::Rectangle<float> area, const Frame& f) const;

private:
    struct Person
    {
        float x;          // 0..1 across the floor
        float depth;      // 0 = front row, 1 = back
        float phase;      // personal timing offset
        float height;     // body size variation
        float energy;     // how wild this person is
        int style;        // 0 bouncer, 1 jumper, 2 hands-up, 3 swayer
    };

    void drawLights (juce::Graphics&, juce::Rectangle<float>, const Frame&) const;
    void drawPerson (juce::Graphics&, const Person&, juce::Rectangle<float>, const Frame&,
                     juce::Colour rim) const;

    std::vector<Person> people;
    Frame frame;
};
