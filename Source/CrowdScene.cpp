#include "CrowdScene.h"
#include <algorithm>
#include <cmath>

namespace
{
    constexpr float pi = juce::MathConstants<float>::pi;
    float frac (double x) { return (float) (x - std::floor (x)); }
    float lerp (float a, float b, float t) { return a + (b - a) * t; }
    float clamp01 (float x) { return juce::jlimit (0.0f, 1.0f, x); }

    const juce::Colour palette[] = {
        juce::Colour (0xffff2e88),   // pink
        juce::Colour (0xff7c5cff),   // violet
        juce::Colour (0xff22d3ee),   // cyan
        juce::Colour (0xffffb020),   // amber
    };

    juce::Colour paletteAt (float t)
    {
        const float x = frac (t) * 4.0f;
        const int i = (int) x;
        return palette[i % 4].interpolatedWith (palette[(i + 1) % 4], x - (float) i);
    }
}

CrowdScene::CrowdScene()
{
    setOpaque (true);
    juce::Random r (2026);
    for (int i = 0; i < 130; ++i)
    {
        Person p;
        p.x = r.nextFloat();
        p.depth = std::pow (r.nextFloat(), 0.8f);
        p.phase = r.nextFloat();
        p.height = 0.88f + 0.24f * r.nextFloat();
        p.energy = 0.55f + 0.45f * r.nextFloat();
        const float s = r.nextFloat();
        p.style = s < 0.35f ? 0 : s < 0.65f ? 1 : s < 0.85f ? 2 : 3;
        people.push_back (p);
    }
    // the order people appear in as the crowd grows is the creation order;
    // drawing is back-to-front, done at paint time.
}

void CrowdScene::paint (juce::Graphics& g)
{
    paintScene (g, getLocalBounds().toFloat(), frame);
}

void CrowdScene::paintScene (juce::Graphics& g, juce::Rectangle<float> area, const Frame& f) const
{
    g.saveState();
    g.reduceClipRegion (area.toNearestInt());

    drawLights (g, area, f);

    // How many people are visible
    const float sizeN = clamp01 ((f.crowdSize - 200.0f) / 1300.0f);
    const int visible = (int) lerp (35.0f, 130.0f, sizeN);

    std::vector<const Person*> order;
    order.reserve ((size_t) visible);
    for (int i = 0; i < visible && i < (int) people.size(); ++i) order.push_back (&people[(size_t) i]);
    std::sort (order.begin(), order.end(), [] (const Person* a, const Person* b) { return a->depth > b->depth; });

    const float beatPulse = std::pow (1.0f - frac (f.beat), 4.0f);
    for (auto* p : order)
    {
        const float hue = (float) (f.timeSec * 0.05) + p->x * 0.6f;
        auto rim = paletteAt (hue).withMultipliedBrightness (0.6f + 0.4f * f.intensity + 0.3f * beatPulse * f.intensity);
        drawPerson (g, *p, area, f, rim);
    }

    // Strobe: flashes on the beat right after the drop, softer late in the build.
    float strobe = 0.0f;
    if (f.sinceDrop < 3.0f)
        strobe = std::pow (1.0f - frac (f.beat * 2.0), 10.0f) * (1.0f - f.sinceDrop / 3.0f) * 0.75f;
    else if (f.status == 1 && f.buildEnergy > 0.75f)
        strobe = std::pow (1.0f - frac (f.beat * 4.0), 14.0f) * (f.buildEnergy - 0.75f) * 1.2f;
    if (strobe > 0.01f)
    {
        g.setColour (juce::Colours::white.withAlpha (clamp01 (strobe)));
        g.fillRect (area);
    }

    // Vignette
    juce::ColourGradient vig (juce::Colours::transparentBlack, area.getCentreX(), area.getCentreY(),
                              juce::Colours::black.withAlpha (0.55f), area.getX(), area.getY(), true);
    g.setGradientFill (vig);
    g.fillRect (area);
    g.restoreState();
}

void CrowdScene::drawLights (juce::Graphics& g, juce::Rectangle<float> a, const Frame& f) const
{
    const float I = f.intensity;
    const float t = (float) f.timeSec;
    const float beatPulse = std::pow (1.0f - frac (f.beat), 3.0f);
    const float horizon = a.getY() + a.getHeight() * 0.46f;

    // Room
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff120a24), a.getX(), a.getY(),
                                             juce::Colour (0xff050508), a.getX(), a.getBottom(), false));
    g.fillRect (a);

    // LED wall behind the DJ
    auto wall = juce::Rectangle<float> (a.getX() + a.getWidth() * 0.2f, a.getY() + a.getHeight() * 0.08f,
                                        a.getWidth() * 0.6f, horizon - a.getY() - a.getHeight() * 0.12f);
    const int cols = 24, rows = 6;
    for (int cx = 0; cx < cols; ++cx)
        for (int ry = 0; ry < rows; ++ry)
        {
            const float v = 0.5f + 0.5f * std::sin (t * (1.0f + 2.5f * I) + cx * 0.45f - ry * 0.7f + (float) f.beat * pi * 0.5f);
            const auto c = paletteAt (t * 0.07f + cx * 0.02f).withAlpha ((0.10f + 0.45f * I) * v * (0.6f + 0.4f * beatPulse));
            g.setColour (c);
            const float cw = wall.getWidth() / cols, ch = wall.getHeight() / rows;
            g.fillRect (wall.getX() + cx * cw + 1, wall.getY() + ry * ch + 1, cw - 2, ch - 2);
        }

    // DJ booth silhouette
    auto booth = juce::Rectangle<float> (a.getCentreX() - a.getWidth() * 0.12f, horizon - a.getHeight() * 0.10f,
                                         a.getWidth() * 0.24f, a.getHeight() * 0.10f);
    g.setColour (juce::Colour (0xff0a0a10));
    g.fillRect (booth);
    g.setColour (paletteAt (t * 0.1f).withAlpha (0.8f));
    g.fillRect (booth.withHeight (2.5f));
    {   // the DJ (stick figure, no face)
        const float s = a.getHeight() / 300.0f;
        const float cx = booth.getCentreX(), top = booth.getY();
        const float bob = std::abs (std::sin ((float) f.beat * pi)) * 2.0f * s;
        g.setColour (juce::Colour (0xff0a0a10));
        g.fillEllipse (cx - 6 * s, top - 34 * s + bob, 12 * s, 12 * s);
        g.drawLine (cx, top - 22 * s + bob, cx, top, 4.0f * s);
        const float armUp = f.sinceDrop < 2.0f ? 1.0f : 0.0f;
        g.drawLine (cx, top - 18 * s + bob, cx - 12 * s, top - (8 + 22 * armUp) * s, 3.0f * s);
        g.drawLine (cx, top - 18 * s + bob, cx + 12 * s, top - 6 * s + bob, 3.0f * s);
    }

    // Truss
    g.setColour (juce::Colour (0xff1c1c26));
    g.fillRect (a.getX(), a.getY() + a.getHeight() * 0.04f, a.getWidth(), 4.0f);

    // Moving-head beams
    const int fixtures = 7;
    for (int i = 0; i < fixtures; ++i)
    {
        const float fx = a.getX() + a.getWidth() * (0.08f + 0.84f * i / (fixtures - 1));
        const float fy = a.getY() + a.getHeight() * 0.05f;
        const float speed = 0.35f + 0.9f * I;
        const float ang = std::sin (t * speed + i * 1.7f) * (0.35f + 0.25f * I) + (i % 2 ? 0.1f : -0.1f);
        const float len = a.getHeight() * 1.2f;
        const float spread = 0.06f + 0.03f * (i % 3);
        const float ex = fx + std::sin (ang) * len, ey = fy + std::cos (ang) * len;
        const float dx = std::cos (ang) * len * spread, dy = -std::sin (ang) * len * spread;

        juce::Path beam;
        beam.startNewSubPath (fx, fy);
        beam.lineTo (ex - dx, ey - dy);
        beam.lineTo (ex + dx, ey + dy);
        beam.closeSubPath();
        const auto c = paletteAt (t * 0.08f + i * 0.25f);
        const float alpha = (0.05f + 0.30f * I) * (0.7f + 0.3f * beatPulse);
        g.setGradientFill (juce::ColourGradient (c.withAlpha (alpha), fx, fy, c.withAlpha (0.0f), ex, ey, false));
        g.fillPath (beam);
        g.setColour (c.brighter (0.5f).withAlpha (0.5f + 0.5f * I));
        g.fillEllipse (fx - 4, fy - 4, 8, 8);
    }

    // Lasers when it gets wild
    if (I > 0.55f)
    {
        const float la = (I - 0.55f) / 0.45f;
        const float ox = a.getCentreX(), oy = wall.getY();
        for (int k = 0; k < 14; ++k)
        {
            const float ang = -1.1f + 2.2f * k / 13.0f + std::sin (t * 1.3f) * 0.25f;
            const float ex = ox + std::sin (ang) * a.getWidth(), ey = oy + std::cos (ang) * a.getHeight() * 0.9f;
            g.setColour ((k % 2 ? juce::Colour (0xff39ff6a) : juce::Colour (0xffff3b3b)).withAlpha (0.35f * la));
            g.drawLine (ox, oy, ex, ey, 1.2f);
        }
    }

    // Haze over the floor
    const auto hazeTop = horizon - a.getHeight() * 0.1f;
    juce::ColourGradient haze (juce::Colours::transparentBlack, a.getCentreX(), hazeTop,
                               juce::Colours::transparentBlack, a.getCentreX(), a.getBottom(), false);
    haze.addColour (0.25, paletteAt (t * 0.05f).withAlpha (0.10f + 0.20f * I));
    g.setGradientFill (haze);
    g.fillRect (a.getX(), horizon - a.getHeight() * 0.1f, a.getWidth(), a.getBottom() - horizon + a.getHeight() * 0.1f);
}

void CrowdScene::drawPerson (juce::Graphics& g, const Person& p, juce::Rectangle<float> a, const Frame& f,
                             juce::Colour rim) const
{
    const float I = f.intensity;
    const float E = f.buildEnergy;
    const float wild = f.status == 2 || f.status == 3 ? I : 0.0f;  // after the drop
    const float near = 1.0f - p.depth;
    const float scale = lerp (0.42f, 1.25f, near) * p.height * a.getHeight() / 300.0f;
    const float horizon = a.getY() + a.getHeight() * 0.46f;
    const float feetY = lerp (horizon + a.getHeight() * 0.06f, a.getBottom() + 18.0f * scale, near);
    const float x = a.getX() + p.x * a.getWidth();

    // timing: everyone on the beat, but people are a little loose
    const double myBeat = f.beat + (p.phase - 0.5) * 0.12;
    const float bp = frac (myBeat);
    const float t = (float) f.timeSec;

    // ---- pose ----
    float sway = std::sin (t * 1.3f + p.phase * 6.28f) * 3.0f * (1.0f - wild);
    float bob = (1.0f - std::abs (std::cos (pi * bp))) * (1.5f + 5.0f * E + 4.0f * wild * p.energy);
    float jump = 0.0f;
    float armsUp = 0.0f;      // 0 down, 1 straight up
    float armSpread = 0.35f;
    bool clapping = false;

    if (wild > 0.0f)
    {
        if (p.style == 1 || p.style == 2 || f.sinceDrop < 3.0f)
            jump = std::pow (std::max (0.0f, std::sin (pi * bp)), 1.5f) * 16.0f * wild * p.energy;
        armsUp = p.style == 3 ? 0.4f + 0.3f * wild : 0.75f + 0.25f * std::sin (pi * bp);
        armSpread = 0.25f + 0.25f * std::abs (std::sin (pi * bp + p.phase));
        if (p.style == 0) armsUp *= (frac (myBeat * 0.5) < 0.5f ? 1.0f : 0.55f);   // fist pump
    }
    else if (f.status == 1 && E > 0.15f)
    {
        clapping = (p.phase < E) && p.style != 3;
        if (clapping) armsUp = 0.85f;
        else if (p.style == 2) armsUp = 0.5f * E;
    }
    else if (p.style == 2 && frac (p.phase + t * 0.03f) < 0.25f)
    {
        armsUp = 0.35f;   // one hand up, holding a drink
    }

    const float s = scale;
    const float lift = (bob + jump) * s;
    const float hipY = feetY - 34.0f * s - lift * 0.4f;
    const float shoulderY = hipY - 30.0f * s - lift * 0.6f + bob * 0.6f * s;
    const float headR = 6.5f * s;
    const float headY = shoulderY - headR - 3.0f * s;
    const float hx = x + sway * s;

    const float knee = 6.0f * s * (bob / 10.0f + 0.2f);
    const float footSpread = 7.0f * s;

    juce::Path body;
    // legs
    body.startNewSubPath (hx - footSpread, feetY - jump * s);
    body.lineTo (hx - 3.0f * s - knee, hipY + 16.0f * s);
    body.lineTo (hx, hipY);
    body.lineTo (hx + 3.0f * s + knee, hipY + 16.0f * s);
    body.lineTo (hx + footSpread, feetY - jump * s);
    // torso
    body.startNewSubPath (hx, hipY);
    body.lineTo (hx, shoulderY);

    // arms
    auto arm = [&] (float side)
    {
        float handX, handY, elbowX, elbowY;
        if (clapping)
        {
            const float clap = std::pow (1.0f - bp, 6.0f);     // hands meet on the beat
            const float gap = (1.0f - clap) * 8.0f * s;
            handX = hx + side * (1.5f * s + gap * 0.5f);
            handY = headY - 10.0f * s;
            elbowX = hx + side * 12.0f * s;
            elbowY = shoulderY - 6.0f * s;
        }
        else
        {
            const float ang = lerp (0.15f, 2.9f, armsUp);           // from hanging to straight up
            const float spreadAng = side * (armSpread + (1.0f - armsUp) * 0.1f);
            const float len = 26.0f * s;
            const float dirX = std::sin (ang * 0.5f + spreadAng) * side;
            const float dirY = std::cos (ang);
            elbowX = hx + side * 7.0f * s + dirX * len * 0.5f;
            elbowY = shoulderY + dirY * len * 0.5f;
            handX = hx + side * (4.0f + 10.0f * armSpread) * s + dirX * len;
            handY = shoulderY + dirY * len;
        }
        body.startNewSubPath (hx, shoulderY + 2.0f * s);
        body.lineTo (elbowX, elbowY);
        body.lineTo (handX, handY);
    };
    arm (-1.0f);
    arm (1.0f);

    const float w = juce::jmax (1.2f, 4.2f * s);
    const auto dark = juce::Colour (0xff050507);
    // back-light rim, then the silhouette
    g.setColour (rim.withAlpha (0.55f + 0.3f * near));
    g.strokePath (body, juce::PathStrokeType (w + 2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.fillEllipse (hx - headR - 1.1f, headY - headR - 1.1f, (headR + 1.1f) * 2, (headR + 1.1f) * 2);
    g.setColour (dark.interpolatedWith (rim, 0.08f * (1.0f - near)));
    g.strokePath (body, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.fillEllipse (hx - headR, headY - headR, headR * 2, headR * 2);
}
