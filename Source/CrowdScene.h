#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <vector>
#include "Venue.h"

// Animated venue: a crowd of human silhouettes (no faces) dancing under the
// venue's lights. Reacts to the song: idle sway -> build bounce + claps -> drop jump.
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
        float crowd = 0.3f;       // 0..1 how full the venue is
        int venue = Venue::Club;
        float sinceDrop = 99.0f;  // seconds
        int timeOfNight = 1;      // 0 = 10 PM, 1 = 1 AM, 2 = 4 AM
        float door = 0.0f;        // smoking area: door to the dancefloor (0 shut .. 1 open)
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
        float build;      // 0 slim .. 1 broad
        float energy;     // how wild this person is
        int style;        // 0 bouncer, 1 jumper, 2 hands-up, 3 swayer
        int hair;         // 0 short, 1 long, 2 ponytail, 3 cap, 4 bun
    };

    void drawClub (juce::Graphics&, juce::Rectangle<float>, const Frame&) const;
    void drawWarehouse (juce::Graphics&, juce::Rectangle<float>, const Frame&) const;
    void drawFestival (juce::Graphics&, juce::Rectangle<float>, const Frame&) const;
    void drawBasement (juce::Graphics&, juce::Rectangle<float>, const Frame&) const;
    void drawSmokingArea (juce::Graphics&, juce::Rectangle<float>, const Frame&) const;
    void drawBeams (juce::Graphics&, juce::Rectangle<float>, const Frame&, int count, float topY,
                    float spread, float alphaScale) const;
    // Laser show from one source point: fans open/close, sweep on the bar, chase on the drop
    void drawLasers (juce::Graphics&, juce::Rectangle<float>, const Frame&, juce::Point<float> origin,
                     float baseAngle, float maxFan, int count, juce::Colour c1, juce::Colour c2, float seed) const;
    void drawDJ (juce::Graphics&, float cx, float top, float scale, const Frame&) const;
    void drawPerson (juce::Graphics&, const Person&, juce::Rectangle<float>, const Frame&,
                     juce::Colour rim, float venueScale, float horizon) const;

    std::vector<Person> people;
    Frame frame;
};
