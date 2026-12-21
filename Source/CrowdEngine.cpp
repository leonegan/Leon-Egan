#include "CrowdEngine.h"

namespace
{
    float smoothstep (float a, float b, float x)
    {
        const float t = juce::jlimit (0.0f, 1.0f, (x - a) / (b - a));
        return t * t * (3.0f - 2.0f * t);
    }
}

void CrowdEngine::prepare (double sampleRate, int maxBlock)
{
    sr = sampleRate;
    busBuf.setSize (NumBuses * 2, juce::jmax (1, maxBlock));

    juce::dsp::ProcessSpec spec { sr, (juce::uint32) juce::jmax (1, maxBlock), 2 };
    midVerb.prepare (spec);
    farVerb.prepare (spec);


    farLowpass.prepare (spec);
    farLowpass.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
    currentVenue = -1;
    applyVenue (settings.venue);
    closeHighpass.prepare (spec);
    closeHighpass.setType (juce::dsp::StateVariableTPTFilterType::highpass);
    closeHighpass.setCutoffFrequency (110.0f);
    for (auto* f : { &wallA, &wallB })
    {
        f->prepare ({ sr, (juce::uint32) juce::jmax (1, maxBlock), 4 });   // mid + far buses
        f->setType (juce::dsp::StateVariableTPTFilterType::lowpass);
        f->setResonance (0.6f);
    }

    layers.clear();
    layers.push_back ({ SampleLibrary::Bed,      Far });
    layers.push_back ({ SampleLibrary::Bed,      Mid });
    layers.push_back ({ SampleLibrary::Cheer,    Far });
    layers.push_back ({ SampleLibrary::Cheer,    Mid });
    layers.push_back ({ SampleLibrary::Applause, Mid });
    layers.push_back ({ SampleLibrary::Bed,      Close });   // smokers chatting right next to you

    pendingBurst.clear();
    pendingBurst.reserve (64);
    reset();
}

void CrowdEngine::applyVenue (int v)
{
    if (v == currentVenue) return;
    currentVenue = v;
    juce::dsp::Reverb::Parameters mp, fp;
    mp.width = fp.width = 1.0f;
    float farCut = 3200.0f;
    switch (v)
    {
        case Venue::Warehouse:   // concrete: long and bright
            mp.roomSize = 0.80f; mp.damping = 0.30f; mp.wetLevel = 0.42f; mp.dryLevel = 0.65f;
            fp.roomSize = 0.92f; fp.damping = 0.30f; fp.wetLevel = 0.85f; fp.dryLevel = 0.20f;
            farCut = 4000.0f; venueScale = 1.25f; break;
        case Venue::Festival:    // open air: almost no room, lots of distance
            mp.roomSize = 0.30f; mp.damping = 0.70f; mp.wetLevel = 0.08f; mp.dryLevel = 0.90f;
            fp.roomSize = 0.40f; fp.damping = 0.80f; fp.wetLevel = 0.18f; fp.dryLevel = 0.80f;
            farCut = 2200.0f; venueScale = 1.5f; break;
        case Venue::Basement:    // low ceiling: short, thick, everyone is close
            mp.roomSize = 0.25f; mp.damping = 0.75f; mp.wetLevel = 0.35f; mp.dryLevel = 0.85f;
            fp.roomSize = 0.35f; fp.damping = 0.80f; fp.wetLevel = 0.55f; fp.dryLevel = 0.50f;
            farCut = 2600.0f; venueScale = 0.8f; break;
        case Venue::SmokingArea: // outside; the dancefloor is behind the wall
            mp.roomSize = 0.55f; mp.damping = 0.60f; mp.wetLevel = 0.40f; mp.dryLevel = 0.60f;
            fp.roomSize = 0.75f; fp.damping = 0.65f; fp.wetLevel = 0.70f; fp.dryLevel = 0.35f;
            farCut = 2400.0f; venueScale = 0.75f; break;
        default:                 // club
            mp.roomSize = 0.45f; mp.damping = 0.55f; mp.wetLevel = 0.30f; mp.dryLevel = 0.75f;
            fp.roomSize = 0.72f; fp.damping = 0.65f; fp.wetLevel = 0.75f; fp.dryLevel = 0.30f;
            venueScale = 1.0f; break;
    }
    midVerb.setParameters (mp);
    farVerb.setParameters (fp);
    farLowpass.setCutoffFrequency (farCut);
}

void CrowdEngine::reset()
{
    for (auto& v : voices) v.active = false;
    for (auto& l : layers) { l.level = 0.0f; l.voiceA = l.voiceB = -1; l.samplesToNextSwap = 0; }
    midVerb.reset(); farVerb.reset(); farLowpass.reset(); closeHighpass.reset(); wallA.reset(); wallB.reset();
    pendingBurst.clear();
    intensity = 0.15f; dropBoost = 0.0f; sinceDrop = 1.0e9; activeGain = active ? 1.0f : 0.0f;
}

void CrowdEngine::setBeatInfo (double newBpm, double ppq, bool hasPpq)
{
    bpm = (newBpm > 40.0 && newBpm < 300.0) ? newBpm : 128.0;
    havePpq = hasPpq;
    lastPpq = ppq;
}

void CrowdEngine::triggerDrop()
{
    dropBoost = 1.0f;
    sinceDrop = 0.0;
    intensity = juce::jmax (intensity, 0.85f);

    const float s = settings.crowd;
    const int n = juce::jlimit (2, 16, (int) (3 + 6 * s + 4 * settings.hype));
    pendingBurst.clear();
    for (int i = 0; i < n; ++i)
    {
        const float r = rand01();
        pendingBurst.push_back ((int) (r * r * 1.4 * sr));   // most right away, some trailing
    }

    // The roar: start cheer recordings from their beginning (natural swell onset).
    const int roarMid = startVoice (SampleLibrary::Cheer, Mid, 1.0f + 0.5f * settings.hype, 0.0f, (int) (0.02 * sr), false, 0.0);
    const int roarFar = startVoice (SampleLibrary::Cheer, Far, 1.3f, -0.5f, (int) (0.05 * sr), false, 0.0);
    juce::ignoreUnused (roarMid, roarFar);
    if (settings.hype > 0.3f)
        startVoice (SampleLibrary::Applause, Far, 0.5f * settings.hype, 0.0f, (int) (0.1 * sr), false, 0.0);
}

int CrowdEngine::startVoice (SampleLibrary::Category cat, int bus, float gain, float pitchSemis,
                             int fadeInSamples, bool loopBed, double startFraction, int layerSlot)
{
    const int idx = library.pick (cat, rng);
    if (idx < 0) return -1;
    const auto& smp = library.get (cat, idx);

    // Find a free voice, otherwise steal the oldest one-shot.
    int slot = -1, oldest = -1, oldestAge = -1;
    for (int i = 0; i < maxVoices; ++i)
    {
        if (! voices[(size_t) i].active) { slot = i; break; }
        if (! voices[(size_t) i].loopBed && voices[(size_t) i].age > oldestAge) { oldest = i; oldestAge = voices[(size_t) i].age; }
    }
    if (slot < 0) slot = oldest;
    if (slot < 0) return -1;

    auto& v = voices[(size_t) slot];
    v.buf = &smp.buffer;
    v.rate = smp.sampleRate / sr * std::pow (2.0, pitchSemis / 12.0);
    const int len = smp.buffer.getNumSamples();
    v.pos = juce::jlimit (0.0, (double) len - 2.0, startFraction * len);
    v.gain = gain;
    v.bus = bus;
    v.loopBed = loopBed;
    v.layerSlot = layerSlot;
    v.age = 0;
    v.fadeIn = juce::jmax (1, fadeInSamples);
    v.endAt = (int) ((len - 1 - v.pos) / v.rate);   // output samples until source ends
    v.fadeOut = loopBed ? 0 : juce::jmin ((int) (0.4 * sr), v.endAt / 3);
    v.active = true;

    // Placement around the listener (constant-power pan)
    const float spread = bus == Close ? 1.0f : bus == Mid ? 0.75f : 0.5f;
    const float p = (rand01() * 2.0f - 1.0f) * spread;          // -1..1
    const float angle = (p + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
    v.panL = std::cos (angle);
    v.panR = std::sin (angle);
    return slot;
}

void CrowdEngine::updateLayers (int numSamples)
{
    const float s = settings.crowd;
    const float I = intensity;

    for (size_t li = 0; li < layers.size(); ++li)
    {
        auto& L = layers[li];
        switch (li)
        {
            case 0: L.target = (0.14f + 0.14f * s) * (1.0f - 0.45f * I) * settings.chatter; break;   // far chatter
            case 1: L.target = (0.10f + 0.04f * s) * (1.0f - 0.65f * I) * settings.chatter; break;   // mid chatter
            case 2: L.target = smoothstep (0.18f, 0.85f, I) * (0.45f + 0.45f * s) * venueScale; break;       // far roar
            case 3: L.target = smoothstep (0.45f, 1.0f, I) * (0.45f + 0.35f * s) * venueScale; break;        // mid roar
            case 4: L.target = 0.35f * dropBoost * settings.hype + 0.12f * buildEnergy; break;  // applause
            case 5: L.target = settings.venue == Venue::SmokingArea
                               ? (0.16f + 0.22f * s) * (1.0f - 0.3f * I) * juce::jmin (1.4f, settings.chatter) : 0.0f; break;
            default: break;
        }

        // smooth level (≈0.4 s up, 1.2 s down)
        const float tau = L.target > L.level ? 0.4f : 1.2f;
        const float k = 1.0f - std::exp (-(float) numSamples / (tau * (float) sr));
        L.level += (L.target - L.level) * k;

        // Keep a voice playing; crossfade to a new random spot periodically.
        const bool needVoice = L.level > 0.003f;
        L.samplesToNextSwap -= numSamples;
        auto voiceAlive = [this, li] (int idx)
        {
            return idx >= 0 && voices[(size_t) idx].active && voices[(size_t) idx].layerSlot == (int) li;
        };

        const bool aliveA = voiceAlive (L.voiceA);
        const int xfade = (int) (1.5 * sr);
        const bool nearEnd = aliveA && (voices[(size_t) L.voiceA].endAt - voices[(size_t) L.voiceA].age) < xfade;

        if (needVoice && (! aliveA || nearEnd || L.samplesToNextSwap <= 0))
        {
            if (aliveA)
            {
                auto& old = voices[(size_t) L.voiceA];
                old.fadeOut = xfade;
                old.endAt = juce::jmin (old.endAt, old.age + xfade);
            }
            const float pitch = (rand01() - 0.5f) * 1.0f;
            L.voiceB = L.voiceA;
            L.voiceA = startVoice (L.cat, L.bus, 0.85f + 0.3f * rand01(), pitch, aliveA ? xfade : (int) (0.3 * sr),
                                   true, 0.05 + 0.6 * rand01(), (int) li);
            L.samplesToNextSwap = (int) ((7.0 + 12.0 * rand01()) * sr);
        }
    }
}

void CrowdEngine::scheduleOneShots (int numSamples)
{
    const float s = settings.crowd;
    const float I = intensity;
    const float dt = (float) numSamples / (float) sr;
    const float perSecond = (0.08f + 1.2f * I * I) * (0.6f + 0.8f * s) * (0.4f + 0.8f * settings.hype) * venueScale;
    float expected = perSecond * dt;

    while (expected > 0.0f)
    {
        if (rand01() >= expected) break;
        expected -= 1.0f;

        const float r = rand01();
        // outside, most of the shouting is inside the club; only a few smokers near you
        const float closeShare = settings.venue == Venue::SmokingArea ? 0.10f : 0.22f;
        const int bus = r < closeShare ? Close : r < 0.65f ? Mid : Far;
        const float whistleChance = juce::jmin (0.6f, (0.08f + 0.25f * I * settings.hype) * settings.whistles);
        const auto cat = rand01() < whistleChance ? SampleLibrary::Whistle : SampleLibrary::Shout;
        const float g = bus == Close ? 0.45f + 0.35f * rand01()
                      : bus == Mid   ? 0.30f + 0.25f * rand01()
                                     : 0.25f + 0.20f * rand01();
        startVoice (cat, bus, g, (rand01() - 0.5f) * 3.0f, (int) (0.15 * sr), false, 0.0);
    }
}

void CrowdEngine::fireClaps (int offset)
{
    const float s = settings.crowd;
    const float amount = juce::jlimit (0.0f, 1.0f, (buildEnergy - 0.2f) / 0.5f);
    const int n = (int) ((5.0f + 20.0f * s) * amount);
    for (int i = 0; i < n; ++i)
    {
        const float r = rand01();
        const int bus = r < 0.15f ? Close : r < 0.6f ? Mid : Far;
        const float g = (bus == Close ? 0.35f : bus == Mid ? 0.22f : 0.18f) * (0.6f + 0.4f * rand01());
        const int v = startVoice (SampleLibrary::ClapHit, bus, g, (rand01() - 0.5f) * 4.0f, 8, false, 0.0);
        if (v >= 0)
        {
            // people are never perfectly in time: 0-35 ms late
            const int jitter = offset + (int) (rand01() * rand01() * 0.035 * sr);
            voices[(size_t) v].age = -jitter;
        }
    }
}

void CrowdEngine::render (juce::AudioBuffer<float>& out, int numSamples)
{
    const double dt = numSamples / sr;
    sinceDrop += dt;

    // ---- intensity model ----
    const float idle = 0.10f + 0.08f * settings.hype;
    const float building = idle + 0.42f * buildEnergy * (0.6f + 0.4f * settings.hype);
    const float ride = riding ? 0.50f + 0.25f * settings.hype : 0.0f;
    if (sinceDrop > 1.8)
        dropBoost *= std::exp (-(float) dt / 3.0f);
    const float target = juce::jmax (idle, building, ride, dropBoost);
    const float tau = target > intensity ? 0.15f : 2.5f;
    intensity += (target - intensity) * (1.0f - std::exp (-(float) dt / tau));

    const float actTarget = active ? 1.0f : 0.0f;
    const float actStart = activeGain;
    activeGain += (actTarget - activeGain) * (1.0f - std::exp (-(float) dt / 0.4f));

    if (active)
    {
        updateLayers (numSamples);
        scheduleOneShots (numSamples);

        // drop burst one-shots
        for (size_t i = 0; i < pendingBurst.size();)
        {
            if (pendingBurst[i] < numSamples)
            {
                const float r = rand01();
                const int bus = r < 0.35f ? Close : r < 0.75f ? Mid : Far;
                const auto cat = rand01() < 0.2f ? SampleLibrary::Whistle : SampleLibrary::Shout;
                const int v = startVoice (cat, bus, (bus == Close ? 0.6f : 0.4f) + 0.3f * rand01(),
                                          (rand01() - 0.5f) * 3.0f, (int) (0.05 * sr), false, 0.0);
                if (v >= 0) voices[(size_t) v].age = -pendingBurst[i];
                pendingBurst[i] = pendingBurst.back();
                pendingBurst.pop_back();
            }
            else
            {
                pendingBurst[i] -= numSamples;
                ++i;
            }
        }

        // claps on the beat while building
        if (settings.clapsOnBeat && buildEnergy > 0.2f && ! riding && sinceDrop > 2.0)
        {
            const double beatsPerSample = bpm / 60.0 / sr;
            double phase;
            if (havePpq) phase = lastPpq;
            else { phase = internalBeatPhase; }
            const double next = std::ceil (phase);
            const int off = (int) ((next - phase) / beatsPerSample);
            if (off < numSamples) fireClaps (off);
        }
    }
    internalBeatPhase += numSamples * (bpm / 60.0 / sr);

    // ---- render voices into the three distance buses ----
    busBuf.clear (0, numSamples);
    for (auto& v : voices)
    {
        if (! v.active) continue;
        const auto& src = *v.buf;
        const int srcLen = src.getNumSamples();
        const float* sL = src.getReadPointer (0);
        const float* sR = src.getReadPointer (1);
        float* oL = busBuf.getWritePointer (v.bus * 2);
        float* oR = busBuf.getWritePointer (v.bus * 2 + 1);
        const float layerGain = v.loopBed && v.layerSlot >= 0 ? layers[(size_t) v.layerSlot].level : 1.0f;

        for (int i = 0; i < numSamples; ++i)
        {
            if (v.age < 0) { ++v.age; continue; }          // waiting (timing jitter)
            const int ip = (int) v.pos;
            if (ip >= srcLen - 1 || v.age >= v.endAt) { v.active = false; break; }

            float env = 1.0f;
            if (v.age < v.fadeIn) env = (float) v.age / (float) v.fadeIn;
            if (v.fadeOut > 0)
            {
                const int left = v.endAt - v.age;
                if (left < v.fadeOut) env *= (float) left / (float) v.fadeOut;
            }

            const float frac = (float) (v.pos - ip);
            const float l = sL[ip] + frac * (sL[ip + 1] - sL[ip]);
            const float r = sR[ip] + frac * (sR[ip + 1] - sR[ip]);
            const float g = v.gain * env * layerGain;

            if (v.loopBed)
            {   // keep the recording's own stereo image (already a crowd)
                oL[i] += l * g;
                oR[i] += r * g;
            }
            else
            {   // one person: mono, placed somewhere around you
                const float m = 0.5f * (l + r) * g;
                oL[i] += m * v.panL;
                oR[i] += m * v.panR;
            }
            v.pos += v.rate;
            ++v.age;
        }
    }

    // ---- bus processing ----
    {
        float* chans[2] = { busBuf.getWritePointer (Close * 2), busBuf.getWritePointer (Close * 2 + 1) };
        juce::dsp::AudioBlock<float> b (chans, 2, (size_t) numSamples);
        closeHighpass.process (juce::dsp::ProcessContextReplacing<float> (b));
    }
    {
        float* chans[2] = { busBuf.getWritePointer (Mid * 2), busBuf.getWritePointer (Mid * 2 + 1) };
        juce::dsp::AudioBlock<float> b (chans, 2, (size_t) numSamples);
        midVerb.process (juce::dsp::ProcessContextReplacing<float> (b));
    }
    {
        float* chans[2] = { busBuf.getWritePointer (Far * 2), busBuf.getWritePointer (Far * 2 + 1) };
        juce::dsp::AudioBlock<float> b (chans, 2, (size_t) numSamples);
        farLowpass.process (juce::dsp::ProcessContextReplacing<float> (b));
        farVerb.process (juce::dsp::ProcessContextReplacing<float> (b));
    }
    if (settings.venue == Venue::SmokingArea)
    {   // the dancefloor crowd is behind the wall: muffled, until the door opens
        const float shut = std::log (650.0f), open = std::log (9000.0f);
        const float c = std::exp (shut + (open - shut) * std::pow (settings.door, 0.7f));
        wallA.setCutoffFrequency (c);
        wallB.setCutoffFrequency (c);
        float* chans[4] = { busBuf.getWritePointer (Mid * 2), busBuf.getWritePointer (Mid * 2 + 1),
                            busBuf.getWritePointer (Far * 2), busBuf.getWritePointer (Far * 2 + 1) };
        juce::dsp::AudioBlock<float> b (chans, 4, (size_t) numSamples);
        wallA.process (juce::dsp::ProcessContextReplacing<float> (b));
        wallB.process (juce::dsp::ProcessContextReplacing<float> (b));
        const float g = juce::Decibels::decibelsToGain (-4.0f + 4.0f * settings.door);
        for (int ch = 0; ch < 4; ++ch) juce::FloatVectorOperations::multiply (chans[ch], g, numSamples);
    }

    // ---- sum to output ----
    for (int ch = 0; ch < juce::jmin (2, out.getNumChannels()); ++ch)
    {
        out.copyFrom (ch, 0, busBuf, Close * 2 + ch, 0, numSamples);
        out.addFrom (ch, 0, busBuf, Mid * 2 + ch, 0, numSamples);
        out.addFrom (ch, 0, busBuf, Far * 2 + ch, 0, numSamples);
        out.applyGainRamp (ch, 0, numSamples, actStart, activeGain);
    }
}
