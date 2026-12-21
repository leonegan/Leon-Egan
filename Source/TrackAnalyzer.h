#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <cmath>

// Measures a track so two tracks can be compared side by side:
//   - loudness (approx. integrated LUFS, K-weighted, gated)
//   - drop loudness (the loud parts: top 10% of 400 ms blocks)
//   - punch (peak to loudness ratio)
//   - tone balance in 5 bands (relative to the whole track)
//   - stereo width and mono-safe bass
// Cheap enough to run on the audio thread.
class TrackAnalyzer
{
public:
    enum Band { Sub = 0, Low, Mid, High, Air, NumBands };
    static const char* bandName (int b)
    {
        static const char* n[] = { "SUB", "LOW", "MID", "HIGH", "AIR" };
        return n[juce::jlimit (0, NumBands - 1, b)];
    }

    struct Results
    {
        bool valid = false;
        float seconds = 0.0f;          // audio measured (non-silent)
        float lufs = -70.0f;           // whole track
        float dropLufs = -70.0f;       // the loud parts
        float peakDb = -100.0f;
        float punch = 0.0f;            // peak - drop loudness (dB); higher = punchier
        std::array<float, NumBands> bandDb {};   // band energy relative to total (dB)
        float widthPct = 0.0f;         // side vs mid energy (0 = mono)
        float bassWidthPct = 0.0f;     // stereo-ness below 150 Hz (should be ~0 for clubs)
    };

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        using C = juce::IIRCoefficients;
        // K-weighting (approximate): high shelf +4 dB around 1.5 kHz, highpass 60 Hz
        kShelfL.setCoefficients (C::makeHighShelf (sr, 1500.0, 0.7, juce::Decibels::decibelsToGain (4.0)));
        kShelfR.setCoefficients (C::makeHighShelf (sr, 1500.0, 0.7, juce::Decibels::decibelsToGain (4.0)));
        kHpL.setCoefficients (C::makeHighPass (sr, 60.0, 0.5));
        kHpR.setCoefficients (C::makeHighPass (sr, 60.0, 0.5));
        // band splits on the mid (mono) signal
        subLp.setCoefficients (C::makeLowPass (sr, 60.0));
        lowHp.setCoefficients (C::makeHighPass (sr, 60.0));
        lowLp.setCoefficients (C::makeLowPass (sr, 250.0));
        midHp.setCoefficients (C::makeHighPass (sr, 250.0));
        midLp.setCoefficients (C::makeLowPass (sr, 2000.0));
        highHp.setCoefficients (C::makeHighPass (sr, 2000.0));
        highLp.setCoefficients (C::makeLowPass (sr, 8000.0));
        airHp.setCoefficients (C::makeHighPass (sr, 8000.0));
        bassSideLp.setCoefficients (C::makeLowPass (sr, 150.0));
        bassMidLp.setCoefficients (C::makeLowPass (sr, 150.0));
        blockLen = juce::jmax (1, (int) (0.4 * sr));
        reset();
    }

    void reset()
    {
        for (auto* f : { &kShelfL, &kShelfR, &kHpL, &kHpR, &subLp, &lowHp, &lowLp, &midHp, &midLp,
                         &highHp, &highLp, &airHp, &bassSideLp, &bassMidLp })
            f->reset();
        hist.fill (0);
        blockPos = 0; blockK = 0.0;
        bandBlock.fill (0.0); bandSum.fill (0.0); bandBlocksUsed = 0;
        midBlock = sideBlock = bassM = bassS = 0.0;
        midSum = sideSum = bassMSum = bassSSum = 0.0;
        peak = 0.0f;
        totalBlocks = 0;
    }

    void process (const float* L, const float* R, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            const float l = L[i], r = R[i];
            peak = juce::jmax (peak, std::abs (l), std::abs (r));

            const float kl = kHpL.processSingleSampleRaw (kShelfL.processSingleSampleRaw (l));
            const float kr = kHpR.processSingleSampleRaw (kShelfR.processSingleSampleRaw (r));
            blockK += (double) kl * kl + (double) kr * kr;

            const float m = 0.5f * (l + r), s = 0.5f * (l - r);
            const float b0 = subLp.processSingleSampleRaw (m);
            const float b1 = lowLp.processSingleSampleRaw (lowHp.processSingleSampleRaw (m));
            const float b2 = midLp.processSingleSampleRaw (midHp.processSingleSampleRaw (m));
            const float b3 = highLp.processSingleSampleRaw (highHp.processSingleSampleRaw (m));
            const float b4 = airHp.processSingleSampleRaw (m);
            bandBlock[0] += b0 * b0; bandBlock[1] += b1 * b1; bandBlock[2] += b2 * b2;
            bandBlock[3] += b3 * b3; bandBlock[4] += b4 * b4;
            midBlock += (double) m * m; sideBlock += (double) s * s;
            const float bm = bassMidLp.processSingleSampleRaw (m), bs = bassSideLp.processSingleSampleRaw (s);
            bassM += (double) bm * bm; bassS += (double) bs * bs;

            if (++blockPos >= blockLen) endBlock();
        }
    }

    Results results() const
    {
        Results r;
        int count = 0;
        double sum = 0.0;
        for (int b = 0; b < numBins; ++b)
            if (hist[(size_t) b] > 0) { count += hist[(size_t) b]; sum += hist[(size_t) b] * std::pow (10.0, binLufs (b) / 10.0); }
        if (count < 5) return r;   // < 2 s of sound
        r.valid = true;
        r.seconds = (float) count * 0.4f;

        // relative gate (-10 LU below the absolute-gated loudness), as in EBU R128
        const double ungated = 10.0 * std::log10 (sum / count);
        int c2 = 0; double s2 = 0.0;
        for (int b = 0; b < numBins; ++b)
            if (hist[(size_t) b] > 0 && binLufs (b) > ungated - 10.0)
            { c2 += hist[(size_t) b]; s2 += hist[(size_t) b] * std::pow (10.0, binLufs (b) / 10.0); }
        r.lufs = c2 > 0 ? (float) (10.0 * std::log10 (s2 / c2)) : (float) ungated;

        // drop loudness: the loudest 10% of the blocks
        const int want = juce::jmax (1, c2 / 10);
        int got = 0; double s3 = 0.0;
        for (int b = numBins - 1; b >= 0 && got < want; --b)
        {
            const int take = juce::jmin (hist[(size_t) b], want - got);
            got += take; s3 += take * std::pow (10.0, binLufs (b) / 10.0);
        }
        r.dropLufs = got > 0 ? (float) (10.0 * std::log10 (s3 / got)) : r.lufs;
        r.peakDb = juce::Decibels::gainToDecibels (peak, -100.0f);
        r.punch = r.peakDb - r.dropLufs;

        double total = 0.0;
        for (auto v : bandSum) total += v;
        for (int b = 0; b < NumBands; ++b)
            r.bandDb[(size_t) b] = total > 0.0 ? (float) (10.0 * std::log10 (juce::jmax (1.0e-12, bandSum[(size_t) b] / total))) : -60.0f;
        r.widthPct = midSum + sideSum > 0.0 ? (float) (100.0 * sideSum / (midSum + sideSum)) : 0.0f;
        r.bassWidthPct = bassMSum + bassSSum > 0.0 ? (float) (100.0 * bassSSum / (bassMSum + bassSSum)) : 0.0f;
        return r;
    }

private:
    static constexpr int numBins = 160;   // -80 .. 0 LUFS in 0.5 dB steps
    static double binLufs (int b) { return -80.0 + 0.5 * (b + 0.5); }

    void endBlock()
    {
        const double ms = blockK / blockLen;   // sum of both channels (R128 channel weights = 1)
        const double lufs = -0.691 + 10.0 * std::log10 (juce::jmax (1.0e-12, ms));
        if (lufs > -70.0)
        {
            const int b = juce::jlimit (0, numBins - 1, (int) ((lufs + 80.0) / 0.5));
            ++hist[(size_t) b];
            // tone and width only from the music, not the silence
            for (int i = 0; i < NumBands; ++i) bandSum[(size_t) i] += bandBlock[(size_t) i];
            midSum += midBlock; sideSum += sideBlock; bassMSum += bassM; bassSSum += bassS;
        }
        ++totalBlocks;
        blockPos = 0; blockK = 0.0;
        bandBlock.fill (0.0);
        midBlock = sideBlock = bassM = bassS = 0.0;
    }

    double sr = 44100.0;
    juce::IIRFilter kShelfL, kShelfR, kHpL, kHpR;
    juce::IIRFilter subLp, lowHp, lowLp, midHp, midLp, highHp, highLp, airHp, bassSideLp, bassMidLp;
    std::array<int, numBins> hist {};
    std::array<double, NumBands> bandBlock {}, bandSum {};
    int bandBlocksUsed = 0;
    double midBlock = 0, sideBlock = 0, bassM = 0, bassS = 0;
    double midSum = 0, sideSum = 0, bassMSum = 0, bassSSum = 0;
    int blockLen = 1, blockPos = 0, totalBlocks = 0;
    double blockK = 0.0;
    float peak = 0.0f;
};
