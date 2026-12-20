#include "PluginProcessor.h"
#include "PluginEditor.h"

DropCrowdProcessor::DropCrowdProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "DropCrowd", createLayout()),
      crowd (shared->library)
{
    pMode     = apvts.getRawParameterValue ("mode");
    pSize     = apvts.getRawParameterValue ("size");
    pHype     = apvts.getRawParameterValue ("hype");
    pSens     = apvts.getRawParameterValue ("sens");
    pRoom     = apvts.getRawParameterValue ("room");
    pCrowdVol = apvts.getRawParameterValue ("crowdVol");
    pTrackVol = apvts.getRawParameterValue ("trackVol");
    pClaps    = apvts.getRawParameterValue ("claps");
    pBuild    = apvts.getRawParameterValue ("build");
    pDrop     = apvts.getRawParameterValue ("drop");
}

juce::AudioProcessorValueTreeState::ParameterLayout DropCrowdProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    auto pct = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100)) + "%"; });
    auto db = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return v <= -59.9f ? String ("-inf") : String (v, 1) + " dB"; });

    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "mode", 1 }, "Mode", StringArray { "Auto", "Manual" }, 0));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "size", 1 }, "Crowd Size", NormalisableRange<float> (200.0f, 1500.0f, 10.0f), 600.0f,
                                                 AudioParameterFloatAttributes().withLabel ("people")));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "hype", 1 }, "Hype", NormalisableRange<float> (0.0f, 1.0f), 0.65f, pct));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "sens", 1 }, "Sensitivity", NormalisableRange<float> (0.0f, 1.0f), 0.5f, pct));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "room", 1 }, "Club System", NormalisableRange<float> (0.0f, 1.0f), 0.6f, pct));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "crowdVol", 1 }, "Crowd Volume", NormalisableRange<float> (-60.0f, 6.0f, 0.1f, 2.5f), -6.0f, db));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "trackVol", 1 }, "Track Volume", NormalisableRange<float> (-60.0f, 6.0f, 0.1f, 2.5f), 0.0f, db));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "claps", 1 }, "Claps On Beat", true));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "build", 1 }, "Build (hold)", false));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "drop", 1 }, "Drop!", false));
    return l;
}

bool DropCrowdProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono()) return false;
    return layouts.getMainInputChannelSet() == out;
}

void DropCrowdProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    detector.prepare (sampleRate);
    crowd.prepare (sampleRate, samplesPerBlock);
    crowdBuf.setSize (2, samplesPerBlock);

    club.prepare (sampleRate, samplesPerBlock);
    club.ensureSize (samplesPerBlock);
    limiter.prepare ({ sampleRate, (juce::uint32) samplesPerBlock, (juce::uint32) juce::jmax (1, getTotalNumOutputChannels()) });
    limiter.setThreshold (-0.5f);
    limiter.setRelease (80.0f);

    trackGain.reset (sampleRate, 0.05);
    crowdGain.reset (sampleRate, 0.05);
    roomAmt.reset (sampleRate, 0.1);
    trackGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pTrackVol->load(), -60.0f));
    crowdGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pCrowdVol->load(), -60.0f));
    roomAmt.setCurrentAndTargetValue (pRoom->load());
}

void DropCrowdProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int numCh = buffer.getNumChannels();
    if (n == 0 || numCh == 0) return;
    if (crowdBuf.getNumSamples() < n)   // host sent a bigger block than promised
    {
        crowdBuf.setSize (2, n, false, false, true);
        club.ensureSize (n);
    }

    const double dt = n / sr;
    clock += dt;

    // ---- host tempo / transport ----
    double bpm = 128.0, ppq = 0.0;
    bool hasPpq = false, hostPlaying = false, hostKnowsPlaying = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            if (auto p = pos->getPpqPosition()) { ppq = *p; hasPpq = true; }
            hostPlaying = pos->getIsPlaying();
            hostKnowsPlaying = true;
        }

    const bool manual = pMode->load() > 0.5f;
    detector.setTempo (bpm);
    detector.setSensitivity (pSens->load());

    // ---- listen to the track ----
    const float* L = buffer.getReadPointer (0);
    const float* R = buffer.getReadPointer (numCh > 1 ? 1 : 0);
    const bool autoDrop = detector.process (L, R, n);
    if (buffer.getMagnitude (0, n) > 0.0003f) lastInputTime = clock;

    // ---- manual buttons (work in both modes) ----
    const bool buildHeld = pBuild->load() > 0.5f;
    const bool dropBtn = pDrop->load() > 0.5f;
    const bool manualDrop = dropBtn && ! lastDropButton;
    lastDropButton = dropBtn;

    if (buildHeld) { manualBuild = juce::jmin (1.0f, manualBuild + (float) dt / 8.0f); manualRiding = false; }
    else             manualBuild = juce::jmax (0.0f, manualBuild - (float) dt / 2.0f);

    bool dropNow = manualDrop;
    if (! manual && autoDrop) dropNow = true;
    if (manualDrop) { manualRiding = true; manualBuild = 0.0f; }

    float energy = manualBuild;
    bool riding = manualRiding;
    if (! manual)
    {
        energy = juce::jmax (energy, detector.getBuildEnergy());
        riding = riding || detector.getState() == DropDetector::State::Riding;
        if (detector.getState() == DropDetector::State::Building) manualRiding = false;
    }

    CrowdEngine::Settings cs;
    cs.crowdSize = pSize->load();
    cs.hype = pHype->load();
    cs.clapsOnBeat = pClaps->load() > 0.5f;
    crowd.setSettings (cs);
    crowd.setBeatInfo (bpm, ppq, hasPpq && hostPlaying);
    crowd.setBuildEnergy (energy);
    crowd.setRiding (riding);
    if (dropNow) { crowd.triggerDrop(); dropFlashUntil = clock + 2.0; lastDropClock = clock; }

    // Crowd plays while the song plays; fades out when you stop.
    const bool recentAudio = clock - lastInputTime < 1.5;
    crowd.setActive (hostKnowsPlaying ? (hostPlaying || recentAudio || manualDrop || buildHeld) : true);

    crowd.render (crowdBuf, n);

    // ---- track "from the club speakers" ----
    roomAmt.setTargetValue (pRoom->load());
    const float room = roomAmt.skip (n);
    club.process (buffer, n, room);

    // ---- mix ----
    trackGain.setTargetValue (juce::Decibels::decibelsToGain (pTrackVol->load(), -60.0f));
    crowdGain.setTargetValue (juce::Decibels::decibelsToGain (pCrowdVol->load(), -60.0f));
    for (int i = 0; i < n; ++i)
    {
        const float tg = trackGain.getNextValue();
        const float cg = crowdGain.getNextValue();
        for (int ch = 0; ch < numCh; ++ch)
        {
            const float c = crowdBuf.getSample (juce::jmin (ch, 1), i);
            const float x = buffer.getSample (ch, i) * tg + (numCh == 1 ? 0.5f * (c + crowdBuf.getSample (1, i)) : c) * cg;
            buffer.setSample (ch, i, x);
        }
    }

    // Safety: never let the plugin clip your master.
    {
        juce::dsp::AudioBlock<float> block (buffer);
        limiter.process (juce::dsp::ProcessContextReplacing<float> (block));
    }

    // ---- status for the screen ----
    Status st = Status::Idle;
    if (clock < dropFlashUntil) st = Status::Drop;
    else if (riding) st = Status::Riding;
    else if (energy > 0.12f) st = Status::Building;
    uiStatus.store ((int) st);
    uiEnergy.store (energy);
    uiIntensity.store (crowd.getIntensity());
    freeBeat += dt * bpm / 60.0;
    uiBeat.store (hasPpq && hostPlaying ? ppq : freeBeat);
    uiSinceDrop.store ((float) juce::jmin (99.0, clock - lastDropClock));
}

juce::AudioProcessorEditor* DropCrowdProcessor::createEditor()
{
    return new DropCrowdEditor (*this);
}

void DropCrowdProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void DropCrowdProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DropCrowdProcessor();
}
