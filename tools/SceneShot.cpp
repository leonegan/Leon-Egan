// Renders the club scene to PNGs: state snapshots, an animated preview, and the cover.
// Usage: DropCrowdSceneShot <out_dir>
#include "../Source/CrowdScene.h"
#include <juce_graphics/juce_graphics.h>

static void save (const juce::Image& img, const juce::File& f)
{
    f.deleteFile();
    juce::FileOutputStream os (f);
    juce::PNGImageFormat().writeImageToStream (img, os);
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File out = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "scene");
    out.createDirectory();
    CrowdScene scene;
    // venue from env var DC_VENUE (0 club, 1 warehouse, 2 festival, 3 basement)
    const int venue = juce::SystemStats::getEnvironmentVariable ("DC_VENUE", "0").getIntValue();

    // Mode 2: render frames from a state CSV written by DropCrowdRender --state-csv
    if (argc > 3 && juce::String (argv[2]) == "--from-csv")
    {
        juce::StringArray lines;
        juce::File::getCurrentWorkingDirectory().getChildFile (argv[3]).readLines (lines);
        const float size = argc > 4 ? (float) juce::String (argv[4]).getDoubleValue() : 0.6f;
        int idx = 0;
        for (auto& line : lines)
        {
            auto v = juce::StringArray::fromTokens (line, ",", "");
            if (v.size() < 6) continue;
            CrowdScene::Frame f;
            f.timeSec = v[0].getDoubleValue(); f.beat = v[1].getDoubleValue(); f.status = v[2].getIntValue();
            f.intensity = (float) v[3].getDoubleValue(); f.buildEnergy = (float) v[4].getDoubleValue();
            f.sinceDrop = (float) v[5].getDoubleValue(); f.crowd = size; f.venue = venue;
            if (v.size() >= 8) { f.venue = v[6].getIntValue(); f.crowd = (float) v[7].getDoubleValue(); }
            if (v.size() >= 10) { f.door = (float) v[8].getDoubleValue(); f.timeOfNight = v[9].getIntValue(); }
            juce::Image img (juce::Image::RGB, 820, 290, true);
            juce::Graphics g (img);
            scene.paintScene (g, img.getBounds().toFloat(), f);
            save (img, out.getChildFile (juce::String::formatted ("f%05d.png", idx++)));
        }
        return 0;
    }

    struct Shot { const char* name; int status; float intensity, energy, sinceDrop; double beat; };
    const Shot shots[] = {
        { "1-idle",     0, 0.15f, 0.0f, 99.0f, 10.30 },
        { "2-building", 1, 0.45f, 0.8f, 99.0f, 20.95 },
        { "3-drop",     2, 1.00f, 0.0f, 0.6f,  40.45 },
        { "4-riding",   3, 0.70f, 0.0f, 8.0f,  60.40 },
    };
    for (auto& s : shots)
    {
        juce::Image img (juce::Image::RGB, 820, 290, true);
        juce::Graphics g (img);
        CrowdScene::Frame f;
        f.timeSec = s.beat * 0.47; f.beat = s.beat; f.status = s.status;
        f.intensity = s.intensity; f.buildEnergy = s.energy; f.sinceDrop = s.sinceDrop; f.crowd = 0.6f; f.venue = venue;
        f.timeOfNight = juce::SystemStats::getEnvironmentVariable ("DC_TIME", "1").getIntValue();
        f.door = (float) juce::SystemStats::getEnvironmentVariable ("DC_DOOR", "0").getDoubleValue();
        scene.paintScene (g, img.getBounds().toFloat(), f);
        save (img, out.getChildFile (juce::String (s.name) + ".png"));
    }

    // animation frames (for a preview video): 16 s @ 30 fps, build -> drop -> ride
    auto frames = out.getChildFile ("frames");
    frames.createDirectory();
    for (int i = 0; i < 16 * 30; ++i)
    {
        const double t = i / 30.0;
        const double bpm = 128.0;
        CrowdScene::Frame f;
        f.timeSec = t; f.beat = t * bpm / 60.0; f.crowd = 0.6f; f.venue = venue;
        const double dropT = 8.0;
        if (t < dropT) { f.status = t > 1.0 ? 1 : 0; f.buildEnergy = (float) juce::jlimit (0.0, 1.0, (t - 1.0) / 7.0); f.intensity = 0.15f + 0.4f * f.buildEnergy; }
        else { f.sinceDrop = (float) (t - dropT); f.status = f.sinceDrop < 2.0f ? 2 : 3; f.intensity = (float) juce::jmax (0.7, 1.0 - (t - dropT - 1.8) / 10.0); }
        juce::Image img (juce::Image::RGB, 820, 290, true);
        juce::Graphics g (img);
        scene.paintScene (g, img.getBounds().toFloat(), f);
        save (img, frames.getChildFile (juce::String::formatted ("f%04d.png", i)));
    }

    // Cover art 1500x1500
    {
        juce::Image img (juce::Image::RGB, 1500, 1500, true);
        juce::Graphics g (img);
        CrowdScene::Frame f;
        f.timeSec = 31.0; f.beat = 80.45; f.status = 2; f.intensity = 1.0f; f.sinceDrop = 1.2f; f.crowd = 1.0f; f.venue = venue;
        g.fillAll (juce::Colours::black);
        scene.paintScene (g, { 0.0f, 260.0f, 1500.0f, 1240.0f }, f);
        juce::ColourGradient top (juce::Colours::black, 0, 0, juce::Colours::transparentBlack, 0, 520, false);
        g.setGradientFill (top);
        g.fillRect (0, 0, 1500, 520);
        g.setColour (juce::Colours::white);
        g.setFont (juce::Font (juce::FontOptions (190.0f, juce::Font::bold)));
        g.drawText ("DROPCROWD", 0, 90, 1500, 200, juce::Justification::centred);
        g.setColour (juce::Colour (0xffff2e88));
        g.setFont (juce::Font (juce::FontOptions (54.0f, juce::Font::bold)));
        g.drawText ("CLUB SOUND SYSTEM  +  REAL CROWD", 0, 290, 1500, 70, juce::Justification::centred);
        save (img, out.getChildFile ("cover.png"));
    }
    return 0;
}
