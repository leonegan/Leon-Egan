#pragma once

#include <juce_dsp/juce_dsp.h>
#include <cmath>
#include <vector>
#include "Venue.h"

// Makes the track sound like it is coming out of the venue's PA, heard from the
// middle of the dancefloor:
//   - big, weighty sub (club subs) and a slight low-mid scoop
//   - PA "glue" compression and a touch of speaker drive
//   - less top end (air absorption, you're not right at the speaker)
//   - narrower stereo (club PAs are mostly mono)
//   - wall slaps (early reflections) and a short club room tail
// amount 0 = untouched track, 1 = full club.
class ClubSystem
{
public:
    void prepare (double sampleRate, int maxBlock)
    {
        sr = sampleRate;
        juce::dsp::ProcessSpec spec { sr, (juce::uint32) maxBlock, 2 };
        sub.prepare (spec); scoop.prepare (spec); air.prepare (spec);
        comp.prepare (spec);
        comp.setThreshold (-16.0f); comp.setRatio (2.5f); comp.setAttack (12.0f); comp.setRelease (140.0f);
        verb.prepare (spec);
        delayLen = (int) (0.2 * sr) + 1;
        delay.assign ((size_t) delayLen * 2, 0.0f);
        writePos = 0;
        lastAmount = -1.0f;
    }

    void reset()
    {
        sub.reset(); scoop.reset(); air.reset(); comp.reset(); verb.reset();
        std::fill (delay.begin(), delay.end(), 0.0f);
    }

    void setVenue (int v)
    {
        if (v == venue) return;
        venue = v;
        ac = Venue::acoustics (v);
        lastAmount = -1.0f;   // force new filters/reverb
    }

    void process (juce::AudioBuffer<float>& buf, int numSamples, float amount)
    {
        if (buf.getNumChannels() < 2 || amount < 0.001f) return;
        updateCoefficients (amount);

        float* L = buf.getWritePointer (0);
        float* R = buf.getWritePointer (1);
        juce::dsp::AudioBlock<float> block (buf);
        auto b = block.getSubsetChannelBlock (0, 2).getSubBlock (0, (size_t) numSamples);
        juce::dsp::ProcessContextReplacing<float> ctx (b);

        sub.process (ctx);
        scoop.process (ctx);

        // PA glue compression, blended in by amount
        tmp.makeCopyOf (buf, true);
        comp.process (ctx);
        for (int ch = 0; ch < 2; ++ch)
        {
            auto* w = buf.getWritePointer (ch);
            const auto* d = tmp.getReadPointer (ch);
            for (int i = 0; i < numSamples; ++i)
                w[i] = d[i] + amount * (w[i] - d[i]);
        }

        air.process (ctx);

        const float drive = 1.0f + ac.driveAmt * amount;
        const float norm = 1.0f / std::tanh (drive);
        const float side = 1.0f - (1.0f - ac.sideKeep) * amount;
        // wall slaps / delay towers: L/R alternate so they feel around you
        const float* tapMs = ac.tapMs;
        const float* tapG = ac.tapGain;

        for (int i = 0; i < numSamples; ++i)
        {
            // speaker drive (gentle saturation; only the loud peaks get rounded)
            float l = std::tanh (L[i] * drive) * norm;
            float r = std::tanh (R[i] * drive) * norm;
            l = L[i] + amount * (l - L[i]);
            r = R[i] + amount * (r - R[i]);

            // narrow the image
            const float m = 0.5f * (l + r), s = 0.5f * (l - r) * side;
            l = m + s; r = m - s;

            delay[(size_t) writePos * 2] = l;
            delay[(size_t) writePos * 2 + 1] = r;
            float el = 0.0f, er = 0.0f;
            for (int t = 0; t < 4; ++t)
            {
                const int d = (int) (tapMs[t] * 0.001f * (float) sr);
                const int rp = (writePos - d + delayLen) % delayLen;
                const float g = tapG[t] * amount;
                // cross-feed: left wall reflects the right speaker and vice versa
                if (t % 2 == 0) { el += delay[(size_t) rp * 2 + 1] * g; er += delay[(size_t) rp * 2] * g * 0.6f; }
                else            { er += delay[(size_t) rp * 2] * g;     el += delay[(size_t) rp * 2 + 1] * g * 0.6f; }
            }
            writePos = (writePos + 1) % delayLen;
            L[i] = l + el;
            R[i] = r + er;
        }

        verb.process (ctx);

        // keep perceived level roughly the same as the dry track
        buf.applyGain (0, 0, numSamples, juce::Decibels::decibelsToGain (-2.5f * amount));
        buf.applyGain (1, 0, numSamples, juce::Decibels::decibelsToGain (-2.5f * amount));
    }

    void ensureSize (int maxBlock) { tmp.setSize (2, maxBlock, false, false, true); }

private:
    using Filter = juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Coefficients<float>>;

    void updateCoefficients (float a)
    {
        if (std::abs (a - lastAmount) < 0.005f) return;
        lastAmount = a;
        using C = juce::dsp::IIR::Coefficients<float>;
        *sub.state   = *C::makeLowShelf  (sr, 75.0,  0.8f, juce::Decibels::decibelsToGain (ac.subDb * a));
        *scoop.state = *C::makePeakFilter (sr, 380.0, 0.9f, juce::Decibels::decibelsToGain (ac.scoopDb * a));
        *air.state   = *C::makeHighShelf (sr, 7000.0, 0.7f, juce::Decibels::decibelsToGain (ac.airDb * a));
        juce::dsp::Reverb::Parameters p;
        p.roomSize = ac.roomSize; p.damping = ac.damping; p.width = ac.width;
        p.wetLevel = ac.wet * a; p.dryLevel = 1.0f;
        verb.setParameters (p);
    }

    double sr = 44100.0;
    Filter sub, scoop, air;
    juce::dsp::Compressor<float> comp;
    juce::dsp::Reverb verb;
    juce::AudioBuffer<float> tmp;
    std::vector<float> delay;
    int delayLen = 1, writePos = 0;
    float lastAmount = -1.0f;
    int venue = Venue::Club;
    Venue::Acoustics ac = Venue::acoustics (Venue::Club);
};
