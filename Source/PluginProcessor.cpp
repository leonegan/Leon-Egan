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
    pSize     = apvts.getRawParameterValue ("crowd");
    pVenue    = apvts.getRawParameterValue ("venue");
    pListen   = apvts.getRawParameterValue ("listen");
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
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "venue", 1 }, "Venue",
                                                  StringArray { "Club", "Warehouse", "Festival Stage", "Basement" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "listen", 1 }, "Listen",
                                                  StringArray { "Original", "In Venue" }, 1));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "crowd", 1 }, "Crowd Size", NormalisableRange<float> (0.0f, 1.0f), 0.3f, pct));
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
    dryBuf.setSize (2, samplesPerBlock);
    venueMix.reset (sampleRate, 0.03);
    venueMix.setCurrentAndTargetValue (pListen->load() > 0.5f ? 1.0f : 0.0f);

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
        dryBuf.setSize (2, n, false, false, true);
        club.ensureSize (n);
    }

    for (int ch = 0; ch < 2; ++ch)
        dryBuf.copyFrom (ch, 0, buffer, juce::jmin (ch, numCh - 1), 0, n);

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
    const int venue = juce::jlimit (0, Venue::NumVenues - 1, (int) pVenue->load());
    cs.crowd = pSize->load();
    cs.venue = venue;
    club.setVenue (venue);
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

    // ORIGINAL / IN VENUE: crossfade to the untouched track (everything keeps running underneath)
    venueMix.setTargetValue (pListen->load() > 0.5f ? 1.0f : 0.0f);
    if (venueMix.isSmoothing() || venueMix.getTargetValue() < 0.5f)
        for (int i = 0; i < n; ++i)
        {
            const float w = venueMix.getNextValue();
            for (int ch = 0; ch < numCh; ++ch)
                buffer.setSample (ch, i, dryBuf.getSample (juce::jmin (ch, 1), i) * (1.0f - w) + buffer.getSample (ch, i) * w);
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

//==============================================================================
namespace
{
    struct FactoryPreset { const char* name; int venue; float crowd, hype, sens, room, crowdVol; };
    const FactoryPreset factoryPresets[] = {
        { "Club Night",              Venue::Club,      0.35f, 0.65f, 0.5f, 0.60f, -6.0f },
        { "Packed Club",             Venue::Club,      0.90f, 0.85f, 0.5f, 0.65f, -4.0f },
        { "Sweaty Basement",         Venue::Basement,  0.85f, 0.90f, 0.5f, 0.75f, -4.0f },
        { "Warehouse Rave",          Venue::Warehouse, 0.65f, 0.85f, 0.5f, 0.70f, -5.0f },
        { "Festival Main Stage",     Venue::Festival,  0.75f, 0.85f, 0.5f, 0.70f, -4.0f },
        { "Festival Sunset (chill)", Venue::Festival,  0.40f, 0.40f, 0.5f, 0.55f, -8.0f },
    };
    constexpr int numFactory = (int) (sizeof (factoryPresets) / sizeof (factoryPresets[0]));
}

juce::File DropCrowdProcessor::getUserPresetFolder()
{
    return juce::File::getSpecialLocation (juce::File::userMusicDirectory)
        .getChildFile ("DropCrowd").getChildFile ("Presets");
}

juce::StringArray DropCrowdProcessor::getPresetNames() const
{
    juce::StringArray names;
    for (auto& p : factoryPresets) names.add (p.name);
    for (auto& f : getUserPresetFolder().findChildFiles (juce::File::findFiles, false, "*.dcpreset"))
        names.add (f.getFileNameWithoutExtension());
    return names;
}

int DropCrowdProcessor::getNumFactoryPresets() const { return numFactory; }

void DropCrowdProcessor::setParam (const juce::String& id, float plainValue)
{
    if (auto* p = apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (plainValue));
        p->endChangeGesture();
    }
}

void DropCrowdProcessor::loadPreset (const juce::String& name)
{
    for (auto& p : factoryPresets)
        if (name == p.name)
        {
            setParam ("venue", (float) p.venue);
            setParam ("crowd", p.crowd);
            setParam ("hype", p.hype);
            setParam ("sens", p.sens);
            setParam ("room", p.room);
            setParam ("crowdVol", p.crowdVol);
            currentPreset = name;
            return;
        }

    auto file = getUserPresetFolder().getChildFile (name + ".dcpreset");
    if (auto xml = juce::XmlDocument::parse (file))
    {
        for (auto* e : xml->getChildIterator())
            if (e->hasTagName ("PARAM"))
            {
                const auto id = e->getStringAttribute ("id");
                if (id == "build" || id == "drop") continue;
                if (auto* p = apvts.getParameter (id))
                {
                    p->beginChangeGesture();
                    p->setValueNotifyingHost ((float) e->getDoubleAttribute ("value"));   // stored 0..1
                    p->endChangeGesture();
                }
            }
        currentPreset = name;
    }
}

bool DropCrowdProcessor::saveUserPreset (const juce::String& rawName)
{
    const auto name = juce::File::createLegalFileName (rawName.trim());
    if (name.isEmpty()) return false;
    auto folder = getUserPresetFolder();
    folder.createDirectory();
    juce::XmlElement xml ("DropCrowdPreset");
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
        {
            if (rp->getParameterID() == "build" || rp->getParameterID() == "drop") continue;
            auto* e = xml.createNewChildElement ("PARAM");
            e->setAttribute ("id", rp->getParameterID());
            e->setAttribute ("value", rp->getValue());
        }
    currentPreset = name;
    return xml.writeTo (folder.getChildFile (name + ".dcpreset"));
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
