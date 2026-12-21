#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <atomic>
#include "DropDetector.h"
#include "SampleLibrary.h"
#include "CrowdEngine.h"
#include "ClubSystem.h"
#include "TrackAnalyzer.h"
#include <memory>
#include <mutex>

// One shared, decoded copy of the recordings for every plugin instance.
struct SharedSamples
{
    SharedSamples()
    {
        library.loadEmbedded();
        auto userDir = juce::File::getSpecialLocation (juce::File::userMusicDirectory)
                           .getChildFile ("DropCrowd").getChildFile ("Samples");
        userSamplesLoaded = library.loadFromFolder (userDir);
    }
    SampleLibrary library;
    int userSamplesLoaded = 0;
};

// A pro track loaded for side-by-side comparison (decoded into memory, analysed once)
struct ReferenceTrack
{
    juce::AudioBuffer<float> audio;   // stereo, at the file's sample rate
    double sampleRate = 44100.0;
    juce::String name, path;
    TrackAnalyzer::Results analysis;
};

class DropCrowdProcessor : public juce::AudioProcessor
{
public:
    DropCrowdProcessor();
    ~DropCrowdProcessor() override { loader.removeAllJobs (true, 20000); masterReference.clear(); }

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "DropCrowd"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    // For the screen (read on the message thread)
    enum class Status { Idle = 0, Building, Drop, Riding };
    std::atomic<int> uiStatus { 0 };
    std::atomic<float> uiEnergy { 0.0f };
    std::atomic<float> uiIntensity { 0.0f };
    std::atomic<double> uiBeat { 0.0 };
    std::atomic<float> uiSinceDrop { 99.0f };
    int getSampleCounts (int cat) const { return shared->library.count ((SampleLibrary::Category) cat); }
    int getUserSampleCount() const { return shared->userSamplesLoaded; }

    // Presets: factory ones first, then the user's own (~/Music/DropCrowd/Presets)
    juce::StringArray getPresetNames() const;
    int getNumFactoryPresets() const;
    void loadPreset (const juce::String& name);
    bool saveUserPreset (const juce::String& name);
    static juce::File getUserPresetFolder();
    juce::String currentPreset { "Club Night" };
    void setParam (const juce::String& id, float plainValue);

    // ---- Reference track (A/B against a pro track) ----
    // Loads on a background thread; the screen shows "loading" until it is ready.
    void loadReference (const juce::File& file, bool async = true);
    void clearReference();
    std::shared_ptr<const ReferenceTrack> getReference() const { return std::atomic_load (&reference); }
    std::atomic<bool> referenceLoading { false };
    juce::String referenceError;              // message thread only
    TrackAnalyzer::Results getOwnAnalysis() const { const juce::SpinLock::ScopedLockType l (ownLock); return ownResults; }
    void resetOwnAnalysis() { ownResetRequested.store (true); }
    std::atomic<float> uiRefGainDb { 0.0f };  // level-match gain applied to the reference
    std::atomic<float> uiDoor { 0.0f };       // smoking area door (0 shut .. 1 open)

    // For tests / the offline renderer: force a drop or hold build from code
    void setManualBuild (bool b) { apvts.getParameter ("build")->setValueNotifyingHost (b ? 1.0f : 0.0f); }

private:
    juce::SharedResourcePointer<SharedSamples> shared;
    DropDetector detector;
    CrowdEngine crowd;

    juce::AudioBuffer<float> crowdBuf, dryBuf;
    juce::SmoothedValue<float> venueMix;
    ClubSystem club;
    juce::dsp::Limiter<float> limiter;
    juce::SmoothedValue<float> trackGain, crowdGain, roomAmt;

    double sr = 44100.0;
    float manualBuild = 0.0f;
    bool lastDropButton = false;
    bool manualRiding = false;
    double dropFlashUntil = 0.0, clock = 0.0;
    double lastInputTime = -100.0;
    double freeBeat = 0.0, lastDropClock = -100.0;

    std::atomic<float>* pMode = nullptr;
    std::atomic<float>* pSize = nullptr;
    std::atomic<float>* pVenue = nullptr;
    std::atomic<float>* pListen = nullptr;
    std::atomic<float>* pHype = nullptr;
    std::atomic<float>* pSens = nullptr;
    std::atomic<float>* pRoom = nullptr;
    std::atomic<float>* pCrowdVol = nullptr;
    std::atomic<float>* pTrackVol = nullptr;
    std::atomic<float>* pClaps = nullptr;
    std::atomic<float>* pBuild = nullptr;
    std::atomic<float>* pDrop = nullptr;
    std::atomic<float>* pTime = nullptr;
    std::atomic<float>* pSource = nullptr;
    std::atomic<float>* pMatch = nullptr;

    // reference playback
    std::shared_ptr<const ReferenceTrack> reference, retiredReference;
    std::mutex installMutex;
    void installReference (std::shared_ptr<const ReferenceTrack>);
    double refPos = 0.0;
    juce::SmoothedValue<float> sourceMix, refGain;
    juce::AudioBuffer<float> refBuf;

    // your track, measured while it plays
    TrackAnalyzer ownAnalyzer;
    TrackAnalyzer::Results ownResults;
    mutable juce::SpinLock ownLock;
    std::atomic<bool> ownResetRequested { false };
    double nextOwnSnapshot = 0.0;

    // smoking area door: swings open now and then
    float doorAmt = 0.0f;
    double doorNextOpen = 12.0, doorCloseAt = 0.0;
    juce::Random doorRng { 4242 };

    juce::ThreadPool loader { 1 };   // keep last: finishes any load before the rest is destroyed

    JUCE_DECLARE_WEAK_REFERENCEABLE (DropCrowdProcessor)
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DropCrowdProcessor)
};
