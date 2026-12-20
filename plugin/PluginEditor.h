#pragma once
#include "PluginProcessor.h"
#include <juce_audio_utils/juce_audio_utils.h>

// Waveform + drop target hint. Click to browse.
class DropZone : public juce::Component {
public:
    std::function<void()> onClick;
    void setSample(std::shared_ptr<const LoadedSample> s);
    void setHighlight(bool h) { highlight = h; repaint(); }
    void paint(juce::Graphics&) override;
    void resized() override { rebuildPeaks(); }
    void mouseUp(const juce::MouseEvent&) override { if (onClick) onClick(); }

private:
    void rebuildPeaks();
    std::shared_ptr<const LoadedSample> sample;
    std::vector<float> peaks;
    bool highlight = false;
};

// Grab handle that drags the re-keyed WAV out to the host.
class DragHandle : public juce::Component, public juce::SettableTooltipClient {
public:
    std::function<juce::File()> makeFile;
    void paint(juce::Graphics&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override { dragging = false; }

private:
    bool dragging = false;
};

class KeyDropEditor : public juce::AudioProcessorEditor,
                      public juce::FileDragAndDropTarget,
                      private juce::ChangeListener,
                      private juce::Timer {
public:
    explicit KeyDropEditor(KeyDropProcessor&);
    ~KeyDropEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void fileDragEnter(const juce::StringArray&, int, int) override { dropZone.setHighlight(true); }
    void fileDragExit(const juce::StringArray&) override { dropZone.setHighlight(false); }
    void filesDropped(const juce::StringArray& files, int, int) override;

private:
    void changeListenerCallback(juce::ChangeBroadcaster*) override { refresh(); }
    void timerCallback() override;
    void refresh();
    void browse();

    KeyDropProcessor& proc;
    DropZone dropZone;
    std::array<juce::TextButton, 5> typeButtons;
    juce::Label resultLabel, confidenceLabel, altLabel, tuningLabel, statusLabel;
    juce::Label fromLabel, toLabel;
    juce::Slider keySlider;
    juce::TextButton otherWayButton;
    juce::ToggleButton fixTuningToggle { "Fix tuning" }, formantToggle { "Keep vocal tone" };
    juce::TextButton previewButton { "Preview" }, saveButton { "Save + show file" };
    DragHandle dragHandle;
    std::unique_ptr<juce::FileChooser> chooser;
    std::shared_ptr<const LoadedSample> shownSample;
    juce::TooltipWindow tooltips { this, 600 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KeyDropEditor)
};
