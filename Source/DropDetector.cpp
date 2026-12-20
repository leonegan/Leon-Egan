#include "DropDetector.h"

namespace
{
    constexpr float kFloorEnergy = 1.0e-4f;   // -40 dB: below this there is "no bass"
    float lerp (float a, float b, float t) { return a + (b - a) * t; }
}

void DropDetector::prepare (double sampleRate)
{
    sr = sampleRate > 0 ? sampleRate : 44100.0;
    hopRate = 100.0;
    hopSize = std::max (16, (int) std::round (sr / hopRate));
    hopRate = sr / hopSize;

    lowA.setCutoff (120.0, sr);   lowB.setCutoff (120.0, sr);
    highA.setCutoff (4000.0, sr); highB.setCutoff (4000.0, sr);

    lowFast.setTime (0.05, hopRate);
    lowMed.setTime (0.35, hopRate);
    highFast.setTime (0.30, hopRate);
    fullShort.setTime (0.40, hopRate);
    fullLong.setTime (8.0, hopRate);
    reset();
}

void DropDetector::reset()
{
    lowA.z = lowB.z = highA.z = highB.z = 0.0f;
    accLow = accHigh = accFull = 0.0;
    hopCount = 0;
    lowFast.v = lowMed.v = highFast.v = fullShort.v = fullLong.v = 0.0f;
    lowRef = 0.0f;
    std::fill (std::begin (lowHist), std::end (lowHist), 0.0f);
    lowHistPos = 0;
    state = State::Idle;
    timeSec = 0.0;
    bassLessSince = 0.0;
    lastDropTime = -1000.0;
    bassBackSince = -1.0;
    breakMaxFullDb = -120.0f;
    breakMinFullDb = breakMinHighDb = 0.0f;
    buildTarget = buildEnergy = 0.0f;
    trackLevelDb = -120.0f;
}

bool DropDetector::process (const float* left, const float* right, int numSamples)
{
    dropFlag = false;
    for (int i = 0; i < numSamples; ++i)
    {
        const float x = 0.5f * (left[i] + (right != nullptr ? right[i] : left[i]));
        const float lo = lowB.lp (lowA.lp (x));
        const float hi = x - highB.lp (highA.lp (x));
        accLow += (double) lo * lo;
        accHigh += (double) hi * hi;
        accFull += (double) x * x;

        if (++hopCount >= hopSize)
        {
            analyseHop();
            hopCount = 0;
            accLow = accHigh = accFull = 0.0;
        }
    }
    return dropFlag;
}

void DropDetector::analyseHop()
{
    const float n = (float) hopSize;
    const float lowE = (float) accLow / n;
    const float highE = (float) accHigh / n;
    const float fullE = (float) accFull / n;
    timeSec += 1.0 / hopRate;

    const float lf = lowFast.push (lowE);
    const float lm = lowMed.push (lowE);
    const float hf = highFast.push (highE);
    const float fs = fullShort.push (fullE);
    fullLong.push (fullE);
    trackLevelDb = toDb (fs);

    // Reference "normal bass" level: rises quickly, forgets slowly (~30 s half-life).
    if (lm > lowRef) lowRef += (lm - lowRef) * 0.03f;
    else             lowRef *= 0.99977f;

    // Recent minimum of the medium low-band level (last 2 s).
    lowHist[lowHistPos] = lm;
    lowHistPos = (lowHistPos + 1) % lowHistLen;
    float recentMin = lowHist[0];
    for (float v : lowHist) recentMin = std::min (recentMin, v);

    const float bassLessRatio = lerp (0.08f, 0.30f, sensitivity);       // -11 dB .. -5 dB
    const float bassThresh = std::max (lowRef * bassLessRatio, kFloorEnergy);
    const bool bassLess = lm < bassThresh;

    // ---- Drop check (before updating the break timers) ----
    if (bassLessSince >= 0.0)
    {
        const double breakLen = timeSec - bassLessSince;
        const double minBreak = beatsToSeconds (lerp (16.0f, 4.0f, sensitivity));
        const float jumpDb = lerp (14.0f, 6.0f, sensitivity);
        const float jumpRatio = std::pow (10.0f, jumpDb / 10.0f);
        const float needed = std::max ({ lowRef * 0.35f, recentMin * jumpRatio, kFloorEnergy * 4.0f });
        const bool cooled = (timeSec - lastDropTime) > beatsToSeconds (8.0);
        const bool hadMusic = breakMaxFullDb > -45.0f;

        if (lf > needed && breakLen >= minBreak && cooled && hadMusic)
        {
            dropFlag = true;
            lastDropTime = timeSec;
            state = State::Riding;
            bassLessSince = -1.0;
            bassBackSince = timeSec;
            buildTarget = 0.0f;
            buildEnergy = 0.0f;
            return;
        }
    }

    // ---- Break / build tracking ----
    if (bassLess)
    {
        bassBackSince = -1.0;
        if (bassLessSince < 0.0)
        {
            bassLessSince = timeSec;
            breakMinFullDb = toDb (fs);
            breakMinHighDb = toDb (hf);
            breakMaxFullDb = toDb (fs);
        }

        const double breakLen = timeSec - bassLessSince;
        const float fullDb = toDb (fs), highDb = toDb (hf);
        breakMinFullDb = std::min (breakMinFullDb, fullDb);
        breakMinHighDb = std::min (breakMinHighDb, highDb);
        breakMaxFullDb = std::max (breakMaxFullDb, fullDb);

        if (breakLen > beatsToSeconds (1.0) && fullDb > -55.0f)
        {
            const float rise = (fullDb - breakMinFullDb) / 18.0f + (highDb - breakMinHighDb) / 28.0f;
            const float anticipation = (float) std::min (1.0, breakLen / beatsToSeconds (64.0)) * 0.25f;
            buildTarget = std::clamp ((rise * 0.5f + anticipation) * lerp (0.6f, 1.4f, sensitivity), 0.0f, 1.0f);
            state = buildTarget > 0.12f ? State::Building : State::Idle;
        }
        else if (fullDb <= -55.0f)
        {
            buildTarget = 0.0f;
            state = State::Idle;
        }
    }
    else
    {
        if (bassBackSince < 0.0) bassBackSince = timeSec;
        // Bass back for a while without a drop: break is over.
        if (timeSec - bassBackSince > 0.3)
        {
            bassLessSince = -1.0;
            buildTarget = 0.0f;
            if (state == State::Building) state = State::Idle;
        }
    }

    // Smooth the build energy: rise ~0.8 s, fall ~1.5 s
    const float k = buildTarget > buildEnergy ? 1.0f / (0.8f * (float) hopRate) : 1.0f / (1.5f * (float) hopRate);
    buildEnergy += (buildTarget - buildEnergy) * k;
}
