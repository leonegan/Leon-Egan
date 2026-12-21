#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "CrowdScene.h"

class DropCrowdLook : public juce::LookAndFeel_V4
{
public:
    DropCrowdLook();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float start, float end, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                               bool highlighted, bool down) override;
    juce::Font getTextButtonFont (juce::TextButton&, int h) override;
};

class DropCrowdEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit DropCrowdEditor (DropCrowdProcessor&);
    ~DropCrowdEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
    };
    void setupKnob (Knob&, const juce::String& paramId, const juce::String& title);

    // A button that is "on" only while you hold it down
    struct HoldButton : juce::TextButton
    {
        std::function<void (bool)> onHold;
        void buttonStateChanged() override
        {
            const bool down = isDown();
            if (down != wasDown) { wasDown = down; if (onHold) onHold (down); }
        }
        bool wasDown = false;
    };

    DropCrowdProcessor& proc;
    DropCrowdLook look;

    Knob size, hype, sens, room, crowdVol, trackVol;
    juce::TextButton autoBtn { "AUTO" }, manualBtn { "MANUAL" };
    juce::TextButton originalBtn { "ORIGINAL" }, inVenueBtn { "IN VENUE" };
    juce::ComboBox venueBox, presetBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> venueAtt;
    juce::TextButton saveBtn { "SAVE" };
    juce::Label venueLabel, presetLabel, timeLabel;
    juce::ComboBox timeBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> timeAtt;
    int lastTime = -1;

    // Reference track (side by side with a pro track)
    juce::TextButton yourBtn { "YOUR TRACK" }, refBtn { "REFERENCE" }, loadRefBtn { "LOAD REF..." }, remeasureBtn { "RE-MEASURE" };
    juce::ToggleButton matchToggle { "Match level" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> matchAtt;
    std::unique_ptr<juce::FileChooser> chooser;
    void chooseReference();
    void paintCompare (juce::Graphics&, juce::Rectangle<int>);
    juce::Rectangle<int> compareArea;
    int compareTick = 0;
    void refreshPresets();
    void askPresetName();
    int lastVenue = -1;
    juce::ToggleButton claps { "Claps on beat" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> clapsAtt;
    HoldButton buildBtn, dropBtn;

    int status = 0;
    float energy = 0.0f, intensity = 0.0f;
    juce::Rectangle<int> statusArea, meterArea;
    CrowdScene scene;
    double sceneClock = 0.0;
    juce::Rectangle<int> listenLabelArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DropCrowdEditor)
};
