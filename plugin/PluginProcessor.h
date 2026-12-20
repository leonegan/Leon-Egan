#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <keydrop/Analyzer.h>
#include <atomic>
#include <memory>

// Loaded sample (immutable once created).
struct LoadedSample {
    juce::File file;
    juce::AudioBuffer<float> audio;
    double sampleRate = 44100;
    std::vector<float> mono;
    bool truncated = false;
};

class KeyDropProcessor : public juce::AudioProcessor,
                         public juce::ChangeBroadcaster,
                         private juce::Timer {
public:
    static constexpr int kMaxSeconds = 60;

    KeyDropProcessor();
    ~KeyDropProcessor() override;

    // ---- UI-facing API (message thread only) ----
    void loadFile(const juce::File& f);
    void setTypeOverride(keydrop::SampleType t);
    void setSemitones(int s);
    void setFixTuning(bool on);
    void setPreserveFormants(bool on);
    void setPreviewing(bool on);

    bool hasSample() const { return sample != nullptr; }
    std::shared_ptr<const LoadedSample> getSample() const { return sample; }
    const keydrop::Analysis& getAnalysis() const { return analysis; }
    bool isAnalysing() const { return analysing; }
    bool isRendering() const { return renderPending || renderRunning; }
    int getSemitones() const { return semitones; }
    bool getFixTuning() const { return fixTuning; }
    bool getPreserveFormants() const { return preserveFormants; }
    bool isPreviewing() const { return previewing.load(); }
    juce::String getStatus() const { return status; }
    double totalShiftSemitones() const;
    juce::String targetLabel() const;     // e.g. "C min7"
    juce::String exportName() const;      // e.g. "Pad_Cmin7.wav"

    // Writes the re-keyed sample (rendering now if needed). Returns the file or {} on failure.
    juce::File exportRendered();

    // ---- AudioProcessor ----
    void prepareToPlay(double sampleRate, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    using AudioProcessor::processBlock;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "KeyDrop"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

private:
    void timerCallback() override;
    void startAnalysis(std::optional<keydrop::SampleType> forced);
    void scheduleRender();
    void startRender();
    std::shared_ptr<juce::AudioBuffer<float>> renderSync() const;
    void setPlaybackBuffer(std::shared_ptr<juce::AudioBuffer<float>> b);

    juce::AudioFormatManager formats;
    juce::ThreadPool pool{2};

    std::shared_ptr<const LoadedSample> sample;
    keydrop::Analysis analysis;
    bool analysing = false;
    std::optional<keydrop::SampleType> typeOverride;
    int semitones = 0;
    bool fixTuning = false;
    bool preserveFormants = false;
    bool renderPending = false, renderRunning = false;
    int renderGeneration = 0;
    int analysisGeneration = 0;
    juce::String status { "Drop a sample here" };

    // Audio-thread playback of the current render.
    juce::SpinLock playbackLock;
    std::shared_ptr<juce::AudioBuffer<float>> playback;
    double playbackSampleRate = 44100;
    double hostSampleRate = 44100;
    double playPos = 0;
    std::atomic<bool> previewing { false };
    std::atomic<bool> restartRequested { false };

    JUCE_DECLARE_WEAK_REFERENCEABLE(KeyDropProcessor)
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KeyDropProcessor)
};
