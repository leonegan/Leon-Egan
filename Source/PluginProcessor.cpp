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
    pTime     = apvts.getRawParameterValue ("time");
    pSource   = apvts.getRawParameterValue ("source");
    pMatch    = apvts.getRawParameterValue ("match");
}

juce::AudioProcessorValueTreeState::ParameterLayout DropCrowdProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    auto pct = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100)) + "%"; });
    auto db = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return v <= -59.9f ? String ("-inf") : String (v, 1) + " dB"; });

    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "mode", 1 }, "Mode", StringArray { "Auto", "Manual" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "venue", 1 }, "Venue",
                                                  StringArray { "Club", "Warehouse", "Festival Stage", "Basement", "Smoking Area" }, 0));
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
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "time", 1 }, "Time Of Night",
                                                  StringArray { "10 PM", "1 AM", "4 AM" }, 1));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "source", 1 }, "Play",
                                                  StringArray { "Your Track", "Reference" }, 0));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "match", 1 }, "Match Reference Level", true));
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

    sourceMix.reset (sampleRate, 0.03);
    sourceMix.setCurrentAndTargetValue (pSource->load() > 0.5f ? 1.0f : 0.0f);
    refGain.reset (sampleRate, 0.3);
    refGain.setCurrentAndTargetValue (1.0f);
    refBuf.setSize (2, samplesPerBlock);
    ownAnalyzer.prepare (sampleRate);
}

//==============================================================================
void DropCrowdProcessor::installReference (std::shared_ptr<const ReferenceTrack> r)
{
    std::lock_guard<std::mutex> lock (installMutex);
    // keep the old one alive a while longer so the audio thread never frees memory
    retiredReference = std::atomic_exchange (&reference, std::move (r));
}

void DropCrowdProcessor::clearReference()
{
    installReference (nullptr);
    apvts.state.setProperty ("refPath", "", nullptr);
}

void DropCrowdProcessor::loadReference (const juce::File& file, bool async)
{
    auto job = [this, file]
    {
        juce::AudioFormatManager fm;
        fm.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (file));
        juce::String err;
        std::shared_ptr<ReferenceTrack> r;
        if (reader == nullptr) err = "Can't open that file. Try WAV, AIFF, MP3 or FLAC.";
        else if (reader->lengthInSamples > (juce::int64) (reader->sampleRate * 60 * 12)) err = "That file is over 12 minutes long.";
        else
        {
            r = std::make_shared<ReferenceTrack>();
            r->sampleRate = reader->sampleRate;
            r->name = file.getFileNameWithoutExtension();
            r->path = file.getFullPathName();
            const int len = (int) reader->lengthInSamples;
            r->audio.setSize (2, len);
            reader->read (&r->audio, 0, len, 0, true, true);
            if (reader->numChannels == 1) r->audio.copyFrom (1, 0, r->audio, 0, 0, len);
            TrackAnalyzer a;
            a.prepare (r->sampleRate);
            a.process (r->audio.getReadPointer (0), r->audio.getReadPointer (1), len);
            r->analysis = a.results();
        }
        if (r != nullptr) installReference (r);
        const auto path = file.getFullPathName();
        juce::MessageManager::callAsync ([safe = juce::WeakReference<DropCrowdProcessor> (this), err, path, ok = r != nullptr]
        {
            if (auto* p = safe.get())
            {
                p->referenceError = err;
                if (ok) p->apvts.state.setProperty ("refPath", path, nullptr);
            }
        });
        referenceLoading.store (false);
    };

    referenceLoading.store (true);
    if (async) loader.addJob (job);
    else
    {
        job();
        if (auto r = getReference()) apvts.state.setProperty ("refPath", r->path, nullptr);
    }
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

    if (refBuf.getNumSamples() < n) refBuf.setSize (2, n, false, false, true);

    const double dt = n / sr;
    clock += dt;

    // ---- host tempo / transport ----
    double bpm = 128.0, ppq = 0.0, hostSeconds = -1.0;
    bool hasPpq = false, hostPlaying = false, hostKnowsPlaying = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            if (auto p = pos->getPpqPosition()) { ppq = *p; hasPpq = true; }
            if (auto t = pos->getTimeInSeconds()) hostSeconds = *t;
            hostPlaying = pos->getIsPlaying();
            hostKnowsPlaying = true;
        }

    // ---- your track: measure it for the side-by-side compare ----
    if (ownResetRequested.exchange (false)) { ownAnalyzer.reset(); const juce::SpinLock::ScopedLockType l (ownLock); ownResults = {}; }
    if (pSource->load() < 0.5f && (! hostKnowsPlaying || hostPlaying))
    {
        ownAnalyzer.process (buffer.getReadPointer (0), buffer.getReadPointer (numCh > 1 ? 1 : 0), n);
        if (clock >= nextOwnSnapshot)
        {
            nextOwnSnapshot = clock + 0.5;
            const auto r = ownAnalyzer.results();
            const juce::SpinLock::ScopedLockType l (ownLock);
            ownResults = r;
        }
    }

    // ---- YOUR TRACK / REFERENCE: swap the input for the pro track ----
    sourceMix.setTargetValue (pSource->load() > 0.5f ? 1.0f : 0.0f);
    if (sourceMix.isSmoothing() || sourceMix.getTargetValue() > 0.5f)
    {
        refBuf.clear (0, n);
        auto ref = getReference();
        float matchDb = 0.0f;
        if (ref != nullptr && ref->audio.getNumSamples() > 1)
        {
            const auto& own = ownResults;   // written on this thread only
            if (pMatch->load() > 0.5f && own.valid && own.seconds >= 6.0f && ref->analysis.valid)
                matchDb = juce::jlimit (-20.0f, 6.0f, own.dropLufs - ref->analysis.dropLufs);
            refGain.setTargetValue (juce::Decibels::decibelsToGain (matchDb));

            const int len = ref->audio.getNumSamples();
            const double step = ref->sampleRate / sr;
            const bool play = ! hostKnowsPlaying || hostPlaying;
            if (play)
            {
                // follow the DAW's play position (so scrubbing in FL moves the reference too)
                if (hostKnowsPlaying && hostSeconds >= 0.0)
                {
                    const double want = std::fmod (hostSeconds * ref->sampleRate, (double) len);
                    if (std::abs (want - refPos) > 0.08 * ref->sampleRate) refPos = want;
                }
                const float* rl = ref->audio.getReadPointer (0);
                const float* rr = ref->audio.getReadPointer (1);
                float* ol = refBuf.getWritePointer (0);
                float* orr = refBuf.getWritePointer (1);
                for (int i = 0; i < n; ++i)
                {
                    if (refPos >= len - 1) refPos = 0.0;
                    const int ip = (int) refPos;
                    const float fr = (float) (refPos - ip);
                    const float g = refGain.getNextValue();
                    ol[i] = (rl[ip] + fr * (rl[ip + 1] - rl[ip])) * g;
                    orr[i] = (rr[ip] + fr * (rr[ip + 1] - rr[ip])) * g;
                    refPos += step;
                }
            }
        }
        uiRefGainDb.store (matchDb);
        for (int i = 0; i < n; ++i)
        {
            const float w = sourceMix.getNextValue();
            for (int ch = 0; ch < numCh; ++ch)
                buffer.setSample (ch, i, buffer.getSample (ch, i) * (1.0f - w) + refBuf.getSample (juce::jmin (ch, 1), i) * w);
        }
    }

    for (int ch = 0; ch < 2; ++ch)
        dryBuf.copyFrom (ch, 0, buffer, juce::jmin (ch, numCh - 1), 0, n);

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
    const auto tl = Venue::timeLook (juce::jlimit (0, Venue::NumTimes - 1, (int) pTime->load()));
    cs.crowd = pSize->load() * tl.fullness;
    cs.venue = venue;
    club.setVenue (venue);
    club.setRoomWetScale (tl.roomWet);
    cs.hype = juce::jlimit (0.0f, 1.0f, pHype->load() * tl.hype);
    cs.chatter = tl.chatter;
    cs.whistles = tl.whistles;
    cs.clapsOnBeat = pClaps->load() > 0.5f;

    // Smoking area: someone opens the door to the dancefloor every so often
    if (venue == Venue::SmokingArea)
    {
        if (clock >= doorNextOpen)
        {
            doorCloseAt = clock + 2.5 + 3.0 * doorRng.nextDouble();
            doorNextOpen = doorCloseAt + 10.0 + 20.0 * doorRng.nextDouble();
        }
        const float target = clock < doorCloseAt ? 1.0f : 0.0f;
        const float k = 1.0f - std::exp (-(float) dt / (target > doorAmt ? 0.25f : 0.6f));
        doorAmt += (target - doorAmt) * k;
    }
    else doorAmt = 0.0f;
    cs.door = doorAmt;
    club.setDoor (doorAmt);
    uiDoor.store (doorAmt);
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
        { "Smoking Area",            Venue::SmokingArea, 0.50f, 0.60f, 0.5f, 0.85f, -3.0f },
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
                if (id == "build" || id == "drop" || id == "source") continue;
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
            if (rp->getParameterID() == "build" || rp->getParameterID() == "drop" || rp->getParameterID() == "source") continue;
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
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            const juce::File refFile (apvts.state.getProperty ("refPath").toString());
            auto cur = getReference();
            if (refFile.existsAsFile() && (cur == nullptr || cur->path != refFile.getFullPathName()))
                loadReference (refFile, true);
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DropCrowdProcessor();
}
