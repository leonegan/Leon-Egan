#include "CrowdScene.h"
#include <algorithm>
#include <cmath>

using juce::Colour;
using juce::Point;

namespace
{
    constexpr float pi = juce::MathConstants<float>::pi;
    float frac (double x) { return (float) (x - std::floor (x)); }
    float lerp (float a, float b, float t) { return a + (b - a) * t; }
    float clamp01 (float x) { return juce::jlimit (0.0f, 1.0f, x); }

    // Each venue has its own lighting colours
    const Colour palettes[Venue::NumVenues][4] = {
        { Colour (0xffff2e88), Colour (0xff7c5cff), Colour (0xff22d3ee), Colour (0xffffb020) },  // club
        { Colour (0xffff2a2a), Colour (0xfff4f1ea), Colour (0xffb3121f), Colour (0xffffd9b0) },  // warehouse
        { Colour (0xff22d3ee), Colour (0xffff3fa4), Colour (0xffffc83d), Colour (0xff8b5cff) },  // festival
        { Colour (0xffff3030), Colour (0xffff8a1f), Colour (0xffd4145a), Colour (0xffff5e3a) },  // basement
        { Colour (0xffffb35c), Colour (0xffffd08a), Colour (0xffff8f4a), Colour (0xffffc46b) },  // smoking area (warm bulbs)
    };

    Colour paletteAt (int venue, float t)
    {
        const auto* p = palettes[juce::jlimit (0, Venue::NumVenues - 1, venue)];
        const float x = frac (t) * 4.0f;
        const int i = (int) x;
        return p[i % 4].interpolatedWith (p[(i + 1) % 4], x - (float) i);
    }

    // Two-bone IK: joint between a and b with bones l1, l2; picks the bend on side `side` (x direction)
    Point<float> solveJoint (Point<float> a, Point<float> b, float l1, float l2, float side)
    {
        auto d = b - a;
        float dist = juce::jlimit (0.001f, l1 + l2 - 0.001f, d.getDistanceFromOrigin());
        const float base = std::atan2 (d.y, d.x);
        const float cosA = juce::jlimit (-1.0f, 1.0f, (l1 * l1 + dist * dist - l2 * l2) / (2.0f * l1 * dist));
        const float ang = std::acos (cosA);
        const Point<float> j1 (a.x + l1 * std::cos (base + ang), a.y + l1 * std::sin (base + ang));
        const Point<float> j2 (a.x + l1 * std::cos (base - ang), a.y + l1 * std::sin (base - ang));
        return (j1.x - a.x) * side > (j2.x - a.x) * side ? j1 : j2;
    }

    struct VenueLook { float scale, horizon; int minPeople, maxPeople; float strobe; };
    VenueLook lookFor (int v)
    {
        switch (v)
        {
            case Venue::Warehouse: return { 0.85f, 0.48f, 70, 190, 1.0f };
            case Venue::Festival:  return { 0.62f, 0.52f, 110, 220, 0.6f };
            case Venue::Basement:  return { 1.22f, 0.40f, 22, 60, 0.9f };
            case Venue::SmokingArea: return { 1.15f, 0.50f, 8, 30, 0.0f };
            default:               return { 1.0f, 0.46f, 35, 130, 0.75f };
        }
    }
}

CrowdScene::CrowdScene()
{
    setOpaque (true);
    juce::Random r (2026);
    for (int i = 0; i < 220; ++i)
    {
        Person p;
        p.x = r.nextFloat();
        p.depth = std::pow (r.nextFloat(), 0.8f);
        p.phase = r.nextFloat();
        p.height = 0.9f + 0.2f * r.nextFloat();
        p.build = r.nextFloat();
        p.energy = 0.55f + 0.45f * r.nextFloat();
        const float s = r.nextFloat();
        p.style = s < 0.35f ? 0 : s < 0.65f ? 1 : s < 0.85f ? 2 : 3;
        p.hair = r.nextInt (5);
        people.push_back (p);
    }
}

void CrowdScene::paint (juce::Graphics& g)
{
    paintScene (g, getLocalBounds().toFloat(), frame);
}

void CrowdScene::paintScene (juce::Graphics& g, juce::Rectangle<float> area, const Frame& f) const
{
    g.saveState();
    g.reduceClipRegion (area.toNearestInt());

    switch (f.venue)
    {
        case Venue::Warehouse: drawWarehouse (g, area, f); break;
        case Venue::Festival:  drawFestival (g, area, f); break;
        case Venue::Basement:  drawBasement (g, area, f); break;
        case Venue::SmokingArea: drawSmokingArea (g, area, f); break;
        default:               drawClub (g, area, f); break;
    }

    const auto look = lookFor (f.venue);
    const float horizon = area.getY() + area.getHeight() * look.horizon;
    const int visible = (int) lerp ((float) look.minPeople, (float) look.maxPeople, clamp01 (f.crowd));

    std::vector<const Person*> order;
    order.reserve ((size_t) visible);
    for (int i = 0; i < visible && i < (int) people.size(); ++i) order.push_back (&people[(size_t) i]);
    std::sort (order.begin(), order.end(), [] (const Person* a, const Person* b) { return a->depth > b->depth; });

    const float beatPulse = std::pow (1.0f - frac (f.beat), 4.0f);
    // Outside, people stand around talking and smoking; a few cheer when the drop leaks out
    Frame pf = f;
    if (f.venue == Venue::SmokingArea)
    {
        pf.intensity = f.intensity * 0.35f;
        pf.buildEnergy = 0.0f;
        pf.status = f.sinceDrop < 4.0f && f.door > 0.3f ? 3 : 0;
    }
    for (auto* p : order)
    {
        const float hue = (float) (f.timeSec * 0.05) + p->x * 0.6f;
        auto rim = paletteAt (f.venue, hue).withMultipliedBrightness (0.55f + 0.4f * pf.intensity + 0.3f * beatPulse * pf.intensity);
        drawPerson (g, *p, area, pf, rim, look.scale, horizon);

        // cigarette smoke drifting up from some of them
        if (f.venue == Venue::SmokingArea && p->phase < 0.55f)
        {
            const float sc = area.getHeight() / 300.0f * look.scale * lerp (0.40f, 1.25f, 1.0f - p->depth);
            const float px = area.getX() + p->x * area.getWidth() + 7.0f * sc;
            const float feet = lerp (horizon + area.getHeight() * 0.06f, area.getBottom() + 30.0f * sc, 1.0f - p->depth);
            const float py = feet - 72.0f * sc;
            for (int k = 0; k < 5; ++k)
            {
                const float life = frac (f.timeSec * 0.35 + p->phase * 3.0 + k * 0.2);
                const float rx = std::sin ((float) f.timeSec * 1.1f + k + p->phase * 9.0f) * 6.0f * sc * life;
                const float rad = (2.0f + 9.0f * life) * sc;
                g.setColour (Colour (0xffd8d4cc).withAlpha (0.16f * (1.0f - life)));
                g.fillEllipse (px + rx - rad, py - life * 40.0f * sc - rad, rad * 2.0f, rad * 2.0f);
            }
        }
    }

    // Basement: steam rising off the crowd
    if (f.venue == Venue::Basement)
    {
        juce::ColourGradient steam (Colour (0x00ff6a3a), area.getX(), area.getBottom(),
                                    Colour (0xffff6a3a).withAlpha (0.10f + 0.12f * f.intensity), area.getX(), area.getY(), false);
        g.setGradientFill (steam);
        g.fillRect (area);
    }

    // Strobe
    float strobe = 0.0f;
    if (f.sinceDrop < 3.0f)
        strobe = std::pow (1.0f - frac (f.beat * 2.0), 10.0f) * (1.0f - f.sinceDrop / 3.0f) * look.strobe;
    else if (f.status == 1 && f.buildEnergy > 0.75f)
        strobe = std::pow (1.0f - frac (f.beat * 4.0), 14.0f) * (f.buildEnergy - 0.75f) * 1.2f * look.strobe;
    else if (f.venue == Venue::Warehouse && f.status == 3)
        strobe = std::pow (1.0f - frac (f.beat), 16.0f) * 0.25f * f.intensity;
    if (strobe > 0.01f)
    {
        g.setColour (juce::Colours::white.withAlpha (clamp01 (strobe)));
        g.fillRect (area);
    }

    // Time of night
    if (f.timeOfNight == 0 && f.venue != Venue::SmokingArea)
    {   // 10 PM: some house lights still on, room not full yet
        g.setColour (Colour (0xff9fb4ff).withAlpha (0.07f));
        g.fillRect (area);
    }
    else if (f.timeOfNight == 2)
    {   // 4 AM: thick haze hanging in the air
        juce::ColourGradient haze (Colour (0xffc8c0d8).withAlpha (0.20f), area.getX(), area.getY(),
                                   Colour (0x00c8c0d8), area.getX(), area.getBottom(), false);
        g.setGradientFill (haze);
        g.fillRect (area);
    }
    {
        const float s = area.getHeight() / 300.0f;
        auto badge = juce::Rectangle<float> (area.getX() + 10 * s, area.getY() + 10 * s, 74 * s, 22 * s);
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillRoundedRectangle (badge, 6 * s);
        g.setColour (juce::Colours::white.withAlpha (0.9f));
        g.setFont (juce::Font (juce::FontOptions (13.0f * s, juce::Font::bold)));
        g.drawText (Venue::timeName (f.timeOfNight), badge, juce::Justification::centred);
    }

    juce::ColourGradient vig (juce::Colours::transparentBlack, area.getCentreX(), area.getCentreY(),
                              juce::Colours::black.withAlpha (0.55f), area.getX(), area.getY(), true);
    g.setGradientFill (vig);
    g.fillRect (area);
    g.restoreState();
}

//==============================================================================
void CrowdScene::drawBeams (juce::Graphics& g, juce::Rectangle<float> a, const Frame& f, int count, float topY,
                            float spreadMul, float alphaScale) const
{
    const float I = f.intensity, t = (float) f.timeSec;
    const float beatPulse = std::pow (1.0f - frac (f.beat), 3.0f);
    for (int i = 0; i < count; ++i)
    {
        const float fx = a.getX() + a.getWidth() * (0.08f + 0.84f * (count > 1 ? (float) i / (count - 1) : 0.5f));
        // Moving head: eases to a new position each bar (like a programmed show),
        // drifts slowly in between, and does fast mirrored sweeps after the drop.
        const double bar = f.beat / 4.0;
        const float barN = (float) std::floor (bar), inBar = frac (bar);
        const float ease = inBar < 0.25f ? 0.5f - 0.5f * std::cos (pi * inBar / 0.25f) : 1.0f;
        auto posFor = [i] (float b) { return std::sin (b * 2.3f + i * 1.9f) * 0.5f + std::sin (b * 0.7f + i) * 0.2f; };
        float ang = lerp (posFor (barN - 1.0f), posFor (barN), ease) * (0.5f + 0.3f * I);
        ang += std::sin (t * 0.4f + i) * 0.06f;
        if (f.sinceDrop < 6.0f || (f.status == 3 && I > 0.8f))
            ang = std::sin ((float) f.beat * pi * 0.5f + (i % 2 ? pi : 0.0f)) * 0.6f;   // mirrored chase
        ang += (i % 2 ? 0.08f : -0.08f);
        const float len = a.getHeight() * 1.3f;
        const float spread = (0.05f + 0.03f * (i % 3)) * spreadMul;
        const float ex = fx + std::sin (ang) * len, ey = topY + std::cos (ang) * len;
        const float dx = std::cos (ang) * len * spread, dy = -std::sin (ang) * len * spread;
        juce::Path beam;
        beam.startNewSubPath (fx, topY);
        beam.lineTo (ex - dx, ey - dy);
        beam.lineTo (ex + dx, ey + dy);
        beam.closeSubPath();
        const auto c = paletteAt (f.venue, t * 0.08f + i * 0.25f);
        const float alpha = (0.05f + 0.30f * I) * (0.7f + 0.3f * beatPulse) * alphaScale;
        g.setGradientFill (juce::ColourGradient (c.withAlpha (alpha), fx, topY, c.withAlpha (0.0f), ex, ey, false));
        g.fillPath (beam);
        g.setColour (c.brighter (0.5f).withAlpha (0.5f + 0.5f * I));
        g.fillEllipse (fx - 3.5f, topY - 3.5f, 7.0f, 7.0f);
    }
}

void CrowdScene::drawLasers (juce::Graphics& g, juce::Rectangle<float> a, const Frame& f, juce::Point<float> o,
                             float baseAngle, float maxFan, int count, Colour c1, Colour c2, float seed) const
{
    const float I = f.intensity;
    if (I < 0.3f && f.status != 1) return;
    const double bar = f.beat / 4.0;
    const float inBar = frac (bar);
    const float on = clamp01 ((I - 0.3f) / 0.4f + (f.status == 1 ? f.buildEnergy * 0.6f : 0.0f));
    // fan width breathes over 2 bars, tilt sweeps smoothly, everything faster after the drop
    const bool chase = f.sinceDrop < 8.0f || (f.status == 3 && I > 0.8f);
    const float fan = maxFan * (0.35f + 0.65f * (0.5f - 0.5f * std::cos ((float) bar * pi + seed)));
    const float tilt = baseAngle + std::sin ((float) bar * pi * (chase ? 1.0f : 0.5f) + seed) * 0.35f;
    // on the build the lasers flicker in 16ths as it climbs
    float flicker = 1.0f;
    if (f.status == 1 && f.buildEnergy > 0.5f) flicker = frac (f.beat * 4.0) < 0.5f ? 1.0f : 0.25f;
    for (int k = 0; k < count; ++k)
    {
        const float u = count > 1 ? (float) k / (count - 1) - 0.5f : 0.0f;
        float ang = tilt + u * fan;
        if (chase) ang += std::sin ((float) f.beat * pi + k * 0.5f) * 0.08f;     // shimmer
        // in a chase only some beams are on at a time (scan effect)
        float alpha = (0.28f + 0.35f * on) * on * flicker;
        if (chase && ((k + (int) std::floor (f.beat * 2.0)) % 3) != 0) alpha *= 0.25f;
        const float len = a.getWidth() * 1.4f;
        const juce::Point<float> e (o.x + std::sin (ang) * len, o.y + std::cos (ang) * len);
        const auto c = (k % 2 ? c1 : c2);
        g.setColour (c.withAlpha (alpha * 0.35f));
        g.drawLine ({ o, e }, 3.0f);                      // glow
        g.setColour (c.withAlpha (alpha));
        g.drawLine ({ o, e }, 1.0f);                      // core
    }
    g.setColour (c1.withAlpha (0.8f * on));
    g.fillEllipse (o.x - 3.0f, o.y - 3.0f, 6.0f, 6.0f);
    juce::ignoreUnused (inBar);
}

void CrowdScene::drawDJ (juce::Graphics& g, float cx, float top, float s, const Frame& f) const
{
    const float bob = std::abs (std::sin ((float) f.beat * pi)) * 2.0f * s;
    const auto dark = Colour (0xff0a0a10);
    g.setColour (dark);
    g.fillEllipse (cx - 5 * s, top - 36 * s + bob, 10 * s, 12 * s);
    juce::Path torso;
    torso.addRoundedRectangle (cx - 8 * s, top - 24 * s + bob, 16 * s, 24 * s, 4 * s);
    g.fillPath (torso);
    const float armUp = f.sinceDrop < 2.0f ? 1.0f : 0.0f;
    g.drawLine (cx - 7 * s, top - 21 * s + bob, cx - 14 * s, top - (6 + 26 * armUp) * s, 3.5f * s);
    g.drawLine (cx + 7 * s, top - 21 * s + bob, cx + 13 * s, top - 4 * s + bob, 3.5f * s);
}

void CrowdScene::drawClub (juce::Graphics& g, juce::Rectangle<float> a, const Frame& f) const
{
    const float I = f.intensity, t = (float) f.timeSec;
    const float beatPulse = std::pow (1.0f - frac (f.beat), 3.0f);
    const float horizon = a.getY() + a.getHeight() * lookFor (f.venue).horizon;

    g.setGradientFill (juce::ColourGradient (Colour (0xff120a24), a.getX(), a.getY(), Colour (0xff050508), a.getX(), a.getBottom(), false));
    g.fillRect (a);

    auto wall = juce::Rectangle<float> (a.getX() + a.getWidth() * 0.2f, a.getY() + a.getHeight() * 0.08f,
                                        a.getWidth() * 0.6f, horizon - a.getY() - a.getHeight() * 0.12f);
    const int cols = 24, rows = 6;
    for (int cx = 0; cx < cols; ++cx)
        for (int ry = 0; ry < rows; ++ry)
        {
            const float v = 0.5f + 0.5f * std::sin (t * (1.0f + 2.5f * I) + cx * 0.45f - ry * 0.7f + (float) f.beat * pi * 0.5f);
            g.setColour (paletteAt (f.venue, t * 0.07f + cx * 0.02f).withAlpha ((0.10f + 0.45f * I) * v * (0.6f + 0.4f * beatPulse)));
            const float cw = wall.getWidth() / cols, ch = wall.getHeight() / rows;
            g.fillRect (wall.getX() + cx * cw + 1, wall.getY() + ry * ch + 1, cw - 2, ch - 2);
        }

    auto booth = juce::Rectangle<float> (a.getCentreX() - a.getWidth() * 0.12f, horizon - a.getHeight() * 0.10f,
                                         a.getWidth() * 0.24f, a.getHeight() * 0.10f);
    g.setColour (Colour (0xff0a0a10));
    g.fillRect (booth);
    g.setColour (paletteAt (f.venue, t * 0.1f).withAlpha (0.8f));
    g.fillRect (booth.withHeight (2.5f));
    drawDJ (g, booth.getCentreX(), booth.getY(), a.getHeight() / 300.0f, f);

    g.setColour (Colour (0xff1c1c26));
    g.fillRect (a.getX(), a.getY() + a.getHeight() * 0.04f, a.getWidth(), 4.0f);
    drawBeams (g, a, f, 7, a.getY() + a.getHeight() * 0.05f, 1.0f, 1.0f);

    if (I > 0.55f)
    {
        const float la = (I - 0.55f) / 0.45f;
        for (int k = 0; k < 14; ++k)
        {
            const float ang = -1.1f + 2.2f * k / 13.0f + std::sin (t * 1.3f) * 0.25f;
            g.setColour ((k % 2 ? Colour (0xff39ff6a) : Colour (0xffff3b3b)).withAlpha (0.35f * la));
            g.drawLine (a.getCentreX(), wall.getY(), a.getCentreX() + std::sin (ang) * a.getWidth(),
                        wall.getY() + std::cos (ang) * a.getHeight() * 0.9f, 1.2f);
        }
    }

    const auto hazeTop = horizon - a.getHeight() * 0.1f;
    juce::ColourGradient haze (juce::Colours::transparentBlack, a.getCentreX(), hazeTop, juce::Colours::transparentBlack, a.getCentreX(), a.getBottom(), false);
    haze.addColour (0.25, paletteAt (f.venue, t * 0.05f).withAlpha (0.10f + 0.20f * I));
    g.setGradientFill (haze);
    g.fillRect (a.getX(), hazeTop, a.getWidth(), a.getBottom() - hazeTop);
}

void CrowdScene::drawWarehouse (juce::Graphics& g, juce::Rectangle<float> a, const Frame& f) const
{
    const float I = f.intensity, t = (float) f.timeSec;
    const float beatPulse = std::pow (1.0f - frac (f.beat), 3.0f);
    const float horizon = a.getY() + a.getHeight() * lookFor (f.venue).horizon;
    const float s = a.getHeight() / 300.0f;

    // concrete walls
    g.setGradientFill (juce::ColourGradient (Colour (0xff1a1a1d), a.getX(), a.getY(), Colour (0xff070707), a.getX(), a.getBottom(), false));
    g.fillRect (a);
    g.setColour (Colour (0xff222226));
    for (int i = 0; i < 9; ++i)   // wall panels
        g.drawVerticalLine ((int) (a.getX() + a.getWidth() * i / 8.0f), a.getY() + a.getHeight() * 0.2f, horizon);

    // steel roof trusses
    const float roofY = a.getY() + a.getHeight() * 0.06f, roofY2 = a.getY() + a.getHeight() * 0.18f;
    g.setColour (Colour (0xff2c2c33));
    g.drawLine (a.getX(), roofY, a.getRight(), roofY, 3.0f);
    g.drawLine (a.getX(), roofY2, a.getRight(), roofY2, 3.0f);
    for (int i = 0; i < 20; ++i)
    {
        const float x0 = a.getX() + a.getWidth() * i / 20.0f, x1 = a.getX() + a.getWidth() * (i + 1) / 20.0f;
        g.drawLine (x0, i % 2 ? roofY : roofY2, x1, i % 2 ? roofY2 : roofY, 1.6f);
    }

    // hanging work lamps glowing on the beat
    for (int i = 0; i < 8; ++i)
    {
        const float lx = a.getX() + a.getWidth() * (0.06f + 0.88f * i / 7.0f);
        const float ly = roofY2 + 18 * s;
        g.setColour (Colour (0xff2c2c33));
        g.drawLine (lx, roofY2, lx, ly, 1.0f);
        const auto c = paletteAt (f.venue, 0.25f + (i % 2) * 0.5f);
        const float glow = 0.25f + 0.6f * I * (0.5f + 0.5f * beatPulse);
        g.setGradientFill (juce::ColourGradient (c.withAlpha (glow * 0.35f), lx, ly, c.withAlpha (0.0f), lx + 22 * s, ly, true));
        g.fillEllipse (lx - 22 * s, ly - 22 * s, 44 * s, 44 * s);
        g.setColour (c.withAlpha (0.6f + 0.4f * glow));
        g.fillEllipse (lx - 3 * s, ly - 2 * s, 6 * s, 5 * s);
    }

    // speaker stacks
    for (int side = 0; side < 2; ++side)
    {
        const float sx = side == 0 ? a.getX() + a.getWidth() * 0.03f : a.getRight() - a.getWidth() * 0.13f;
        auto stack = juce::Rectangle<float> (sx, horizon - 70 * s, a.getWidth() * 0.10f, 70 * s);
        g.setColour (Colour (0xff0c0c0e));
        g.fillRect (stack);
        g.setColour (Colour (0xff1e1e22));
        for (int k = 0; k < 3; ++k)
        {
            const float cy = stack.getY() + stack.getHeight() * (0.2f + 0.3f * k);
            const float r = stack.getWidth() * 0.28f * (1.0f + 0.05f * beatPulse * I);
            g.drawEllipse (stack.getCentreX() - r, cy - r, r * 2, r * 2, 2.0f);
        }
    }

    // low stage + DJ
    auto stage = juce::Rectangle<float> (a.getCentreX() - a.getWidth() * 0.15f, horizon - 22 * s, a.getWidth() * 0.30f, 22 * s);
    g.setColour (Colour (0xff0b0b0d));
    g.fillRect (stage);
    g.setColour (Colour (0xffff2a2a).withAlpha (0.5f + 0.5f * beatPulse * I));
    g.fillRect (stage.withHeight (2.0f));
    drawDJ (g, stage.getCentreX(), stage.getY(), s, f);

    drawBeams (g, a, f, 6, roofY2, 0.6f, 1.2f);
    drawLasers (g, a, f, { a.getX() + a.getWidth() * 0.08f, horizon - 72 * s }, 0.9f, 0.9f, 9,
                Colour (0xff39ff6a), Colour (0xff39ff6a), 0.0f);
    drawLasers (g, a, f, { a.getRight() - a.getWidth() * 0.08f, horizon - 72 * s }, -0.9f - pi * 0.0f, 0.9f, 9,
                Colour (0xffff2020), Colour (0xffff2020), 1.7f);
    drawLasers (g, a, f, { a.getCentreX(), roofY2 + 4 * s }, 0.0f, 1.6f, 13,
                Colour (0xff39ff6a), Colour (0xffff2020), 3.1f);

    // thick smoke
    juce::ColourGradient smoke (juce::Colours::transparentBlack, a.getCentreX(), roofY2,
                                juce::Colours::transparentBlack, a.getCentreX(), a.getBottom(), false);
    smoke.addColour (0.45, Colour (0xffd8d0c8).withAlpha (0.10f + 0.16f * I));
    g.setGradientFill (smoke);
    g.fillRect (a.getX(), roofY2, a.getWidth(), a.getBottom() - roofY2);
    juce::ignoreUnused (t);
}

void CrowdScene::drawFestival (juce::Graphics& g, juce::Rectangle<float> a, const Frame& f) const
{
    const float I = f.intensity, t = (float) f.timeSec;
    const float beatPulse = std::pow (1.0f - frac (f.beat), 3.0f);
    const float horizon = a.getY() + a.getHeight() * lookFor (f.venue).horizon;
    const float s = a.getHeight() / 300.0f;

    // night sky
    juce::ColourGradient sky (Colour (0xff050a1e), a.getX(), a.getY(), Colour (0xff2a1440), a.getX(), horizon, false);
    g.setGradientFill (sky);
    g.fillRect (a);
    juce::Random r (77);
    for (int i = 0; i < 90; ++i)
    {
        const float x = a.getX() + r.nextFloat() * a.getWidth(), y = a.getY() + r.nextFloat() * (horizon - a.getY()) * 0.8f;
        const float tw = 0.4f + 0.6f * (0.5f + 0.5f * std::sin (t * (1.0f + r.nextFloat() * 2.0f) + i));
        g.setColour (juce::Colours::white.withAlpha (0.5f * tw));
        g.fillEllipse (x, y, 1.6f, 1.6f);
    }
    // field
    g.setGradientFill (juce::ColourGradient (Colour (0xff0a0a12), a.getX(), horizon, Colour (0xff040406), a.getX(), a.getBottom(), false));
    g.fillRect (a.getX(), horizon - 10 * s, a.getWidth(), a.getBottom() - horizon + 10 * s);

    // main stage structure
    const float stW = a.getWidth() * 0.56f, stX = a.getCentreX() - stW / 2;
    const float roofTop = a.getY() + a.getHeight() * 0.06f, deck = horizon - 4 * s;
    juce::Path roof;
    roof.startNewSubPath (stX - 20 * s, deck);
    roof.lineTo (stX - 20 * s, roofTop + 30 * s);
    roof.quadraticTo (a.getCentreX(), roofTop - 20 * s, stX + stW + 20 * s, roofTop + 30 * s);
    roof.lineTo (stX + stW + 20 * s, deck);
    roof.closeSubPath();
    g.setColour (Colour (0xff08080c));
    g.fillPath (roof);

    // giant LED screen
    auto screen = juce::Rectangle<float> (stX + stW * 0.12f, roofTop + 36 * s, stW * 0.76f, deck - roofTop - 70 * s);
    const int cols = 36, rows = 10;
    for (int cx = 0; cx < cols; ++cx)
        for (int ry = 0; ry < rows; ++ry)
        {
            const float d = std::hypot (cx - cols / 2.0f, (ry - rows / 2.0f) * 2.0f);
            const float v = 0.5f + 0.5f * std::sin (d * 0.6f - t * (2.0f + 4.0f * I) + (float) f.beat * pi);
            g.setColour (paletteAt (f.venue, t * 0.05f + d * 0.03f).withAlpha ((0.15f + 0.6f * I) * v));
            const float cw = screen.getWidth() / cols, ch = screen.getHeight() / rows;
            g.fillRect (screen.getX() + cx * cw + 0.5f, screen.getY() + ry * ch + 0.5f, cw - 1, ch - 1);
        }
    // side screens
    for (int side = 0; side < 2; ++side)
    {
        auto ss = juce::Rectangle<float> (side == 0 ? stX - a.getWidth() * 0.16f : stX + stW + a.getWidth() * 0.04f,
                                          roofTop + 60 * s, a.getWidth() * 0.12f, 60 * s);
        g.setColour (paletteAt (f.venue, t * 0.04f + side * 0.5f).withAlpha (0.2f + 0.4f * I * (0.6f + 0.4f * beatPulse)));
        g.fillRect (ss);
        g.setColour (Colour (0xff111118));
        g.drawRect (ss, 2.0f);
    }
    drawDJ (g, a.getCentreX(), deck, s * 0.9f, f);

    // beams fanning up into the sky and down over the crowd
    drawBeams (g, a, f, 9, roofTop + 30 * s, 0.8f, 1.0f);
    const float upAlpha = 0.06f + 0.22f * I;
    for (int i = 0; i < 6; ++i)
    {
        const float bx = stX + stW * (0.1f + 0.8f * i / 5.0f);
        const float ang = std::sin (t * 0.6f + i) * 0.5f;
        const float ex = bx + std::sin (ang) * a.getHeight(), ey = roofTop - std::cos (ang) * a.getHeight();
        juce::Path b;
        b.startNewSubPath (bx, roofTop + 30 * s);
        b.lineTo (ex - 12 * s, ey);
        b.lineTo (ex + 12 * s, ey);
        b.closeSubPath();
        const auto c = paletteAt (f.venue, t * 0.06f + i * 0.3f);
        g.setGradientFill (juce::ColourGradient (c.withAlpha (upAlpha), bx, roofTop, c.withAlpha (0.0f), ex, ey, false));
        g.fillPath (b);
    }

    drawLasers (g, a, f, { a.getCentreX(), roofTop + 34 * s }, 0.0f, 1.9f, 17,
                Colour (0xff39ff6a), Colour (0xff22d3ee), 0.5f);
    drawLasers (g, a, f, { stX, roofTop + 40 * s }, 0.6f, 1.0f, 9, Colour (0xffff3fa4), Colour (0xff8b5cff), 2.0f);
    drawLasers (g, a, f, { stX + stW, roofTop + 40 * s }, -0.6f, 1.0f, 9, Colour (0xffff3fa4), Colour (0xff8b5cff), 4.0f);

    // flames on the drop
    if (f.sinceDrop < 4.0f || (f.status == 3 && f.intensity > 0.85f))
    {
        const float burst = std::pow (1.0f - frac (f.beat * 0.5), 2.0f) * clamp01 (1.2f - f.sinceDrop / 4.0f + (f.status == 3 ? 0.3f : 0.0f));
        for (int side = 0; side < 2; ++side)
            for (int k = 0; k < 2; ++k)
            {
                const float fx = side == 0 ? stX - 30 * s + k * 18 * s : stX + stW + 12 * s + k * 18 * s;
                const float h = 90 * s * burst;
                if (h < 2) continue;
                juce::ColourGradient fl (Colour (0xffffe08a).withAlpha (0.9f), fx, deck, Colour (0x00ff4a00), fx, deck - h, false);
                fl.addColour (0.4, Colour (0xffff7a1a).withAlpha (0.8f));
                g.setGradientFill (fl);
                g.fillEllipse (fx - 7 * s, deck - h, 14 * s, h);
            }
    }

    const auto hazeTop = horizon - a.getHeight() * 0.05f;
    juce::ColourGradient haze (juce::Colours::transparentBlack, a.getCentreX(), hazeTop, juce::Colours::transparentBlack, a.getCentreX(), a.getBottom(), false);
    haze.addColour (0.2, paletteAt (f.venue, t * 0.05f).withAlpha (0.08f + 0.15f * I));
    g.setGradientFill (haze);
    g.fillRect (a.getX(), hazeTop, a.getWidth(), a.getBottom() - hazeTop);
}

void CrowdScene::drawBasement (juce::Graphics& g, juce::Rectangle<float> a, const Frame& f) const
{
    const float I = f.intensity, t = (float) f.timeSec;
    const float beatPulse = std::pow (1.0f - frac (f.beat), 3.0f);
    const float horizon = a.getY() + a.getHeight() * lookFor (f.venue).horizon;
    const float s = a.getHeight() / 300.0f;

    // brick wall
    g.setColour (Colour (0xff140807));
    g.fillRect (a);
    const float bw = 26 * s, bh = 9 * s;
    for (int row = 0; row * bh < horizon - a.getY(); ++row)
        for (int col = -1; col * bw < a.getWidth(); ++col)
        {
            const float x = a.getX() + col * bw + (row % 2 ? bw * 0.5f : 0.0f), y = a.getY() + row * bh;
            const float v = 0.5f + 0.5f * std::sin ((float) (col * 7 + row * 13));
            g.setColour (Colour (0xff2a100c).withMultipliedBrightness (0.7f + 0.5f * v));
            g.fillRect (x + 1, y + 1, bw - 2, bh - 2);
        }

    // red bulbs on the wall, pulsing with the kick
    for (int i = 0; i < 6; ++i)
    {
        const float lx = a.getX() + a.getWidth() * (0.1f + 0.8f * i / 5.0f), ly = a.getY() + a.getHeight() * 0.27f;
        const auto c = paletteAt (f.venue, i * 0.25f);
        const float glow = 0.3f + 0.7f * I * (0.4f + 0.6f * beatPulse);
        g.setGradientFill (juce::ColourGradient (c.withAlpha (0.55f * glow), lx, ly, c.withAlpha (0.0f), lx + 60 * s, ly, true));
        g.fillEllipse (lx - 60 * s, ly - 60 * s, 120 * s, 120 * s);
        g.setColour (c);
        g.fillEllipse (lx - 2.5f * s, ly - 2.5f * s, 5 * s, 5 * s);
    }

    // low ceiling with pipes
    const float ceil = a.getY() + a.getHeight() * 0.16f;
    g.setColour (Colour (0xff0b0605));
    g.fillRect (a.getX(), a.getY(), a.getWidth(), ceil - a.getY());
    g.setColour (Colour (0xff2b221e));
    g.drawLine (a.getX(), ceil - 6 * s, a.getRight(), ceil - 6 * s, 5 * s);
    g.drawLine (a.getX(), ceil - 16 * s, a.getRight(), ceil - 16 * s, 3 * s);
    for (int i = 0; i < 12; ++i)
        g.fillRect (a.getX() + a.getWidth() * i / 12.0f, ceil - 9 * s, 3 * s, 6 * s);

    // condensation dripping from the ceiling (sweat)
    juce::Random r (9);
    for (int i = 0; i < 26; ++i)
    {
        const float x = a.getX() + r.nextFloat() * a.getWidth();
        const float speed = 0.25f + r.nextFloat() * 0.4f;
        const float fall = frac (t * speed + r.nextFloat());
        const float y = ceil + fall * (a.getBottom() - ceil);
        g.setColour (Colour (0xffffc0a0).withAlpha (0.35f * (1.0f - fall)));
        g.fillEllipse (x, y, 1.6f * s, 3.2f * s);
    }

    // DJ on a table at floor level, right in the crowd
    auto table = juce::Rectangle<float> (a.getCentreX() - 34 * s, horizon - 14 * s, 68 * s, 14 * s);
    g.setColour (Colour (0xff070404));
    g.fillRect (table);
    drawDJ (g, table.getCentreX(), table.getY(), s * 1.1f, f);

    // one small spinning light and a laser when it goes off
    drawBeams (g, a, f, 3, ceil, 0.7f, 0.8f);
    if (I > 0.6f)
    {
        const float la = (I - 0.6f) / 0.4f;
        for (int k = 0; k < 8; ++k)
        {
            const float ang = -0.9f + 1.8f * k / 7.0f + std::sin (t * 2.0f) * 0.3f;
            g.setColour (Colour (0xffff2020).withAlpha (0.35f * la));
            g.drawLine (a.getX() + 10 * s, ceil + 4 * s, a.getX() + 10 * s + std::cos (ang) * a.getWidth(),
                        ceil + 4 * s + std::sin (ang + 0.9f) * a.getHeight() * 0.6f, 1.0f);
        }
    }

    // thick, warm, sweaty haze
    g.setColour (Colour (0xffff5a30).withAlpha (0.06f + 0.10f * I));
    g.fillRect (a.getX(), ceil, a.getWidth(), a.getBottom() - ceil);
}

void CrowdScene::drawSmokingArea (juce::Graphics& g, juce::Rectangle<float> a, const Frame& f) const
{
    const float t = (float) f.timeSec;
    const float kick = std::pow (1.0f - frac (f.beat), 5.0f);
    const float horizon = a.getY() + a.getHeight() * lookFor (f.venue).horizon;
    const float s = a.getHeight() / 300.0f;

    // night sky with a city glow at the bottom
    juce::ColourGradient sky (Colour (0xff070a18), a.getX(), a.getY(), Colour (0xff2a1d33), a.getX(), horizon, false);
    g.setGradientFill (sky);
    g.fillRect (a);
    juce::Random st (77);
    for (int i = 0; i < 40; ++i)
    {
        const float tw = 0.4f + 0.6f * std::abs (std::sin (t * (0.5f + st.nextFloat()) + i));
        g.setColour (juce::Colours::white.withAlpha (0.35f * tw));
        g.fillEllipse (a.getX() + st.nextFloat() * a.getWidth(), a.getY() + st.nextFloat() * a.getHeight() * 0.25f, 1.4f * s, 1.4f * s);
    }

    // back wall of the club (brick), the dancefloor is behind it
    const float wallTop = a.getY() + a.getHeight() * 0.22f;
    g.setColour (Colour (0xff1a1213));
    g.fillRect (a.getX(), wallTop, a.getWidth(), horizon - wallTop + 6 * s);
    const float bw = 24 * s, bh = 8 * s;
    for (int row = 0; wallTop + row * bh < horizon; ++row)
        for (int col = -1; col * bw < a.getWidth(); ++col)
        {
            const float x = a.getX() + col * bw + (row % 2 ? bw * 0.5f : 0.0f), y = wallTop + row * bh;
            const float v = 0.5f + 0.5f * std::sin ((float) (col * 5 + row * 11));
            g.setColour (Colour (0xff2b1c1b).withMultipliedBrightness (0.6f + 0.5f * v));
            g.fillRect (x + 1, y + 1, bw - 2, bh - 2);
        }
    // the whole wall throbs a little with the sub
    g.setColour (Colour (0xff6a2a50).withAlpha (0.10f * kick * (0.4f + f.intensity)));
    g.fillRect (a.getX(), wallTop, a.getWidth(), horizon - wallTop);

    // the door to the dancefloor: light leaks under it; when it opens, the club pours out
    const float dw = 46 * s, dh = 74 * s;
    auto door = juce::Rectangle<float> (a.getX() + a.getWidth() * 0.70f, horizon - dh, dw, dh);
    const auto clubCol = paletteAt (Venue::Club, t * 0.4f);
    g.setColour (Colour (0xff050405));
    g.fillRect (door);
    if (f.door > 0.02f)
    {
        auto inside = door.withWidth (dw * f.door);
        g.setColour (clubCol.withMultipliedBrightness (0.6f + 0.6f * kick));
        g.fillRect (inside);
        juce::Path spill;
        spill.startNewSubPath (door.getX(), door.getBottom());
        spill.lineTo (door.getX() + dw * f.door, door.getBottom());
        spill.lineTo (door.getX() + dw * f.door + 90 * s, a.getBottom());
        spill.lineTo (door.getX() - 70 * s, a.getBottom());
        spill.closeSubPath();
        g.setGradientFill (juce::ColourGradient (clubCol.withAlpha (0.45f * f.door), door.getCentreX(), door.getBottom(),
                                                 clubCol.withAlpha (0.0f), door.getCentreX(), a.getBottom(), false));
        g.fillPath (spill);
        // the open door panel
        g.setColour (Colour (0xff2a2426));
        g.fillRect (door.getX() + dw * f.door - 3 * s, door.getY(), 3 * s + dw * 0.25f * f.door, dh);
    }
    g.setColour (clubCol.withAlpha (0.5f + 0.4f * kick));
    g.fillRect (door.getX(), door.getBottom() - 2 * s, dw, 2 * s);
    g.setColour (Colour (0xff3a3236));
    g.drawRect (door.expanded (2 * s), 2.0f * s);
    // little lit sign above the door
    g.setColour (Colour (0xff22d39a).withAlpha (0.85f));
    g.fillRoundedRectangle (door.getX() + 6 * s, door.getY() - 14 * s, dw - 12 * s, 9 * s, 2 * s);

    // patio heater glowing orange
    const float hx = a.getX() + a.getWidth() * 0.18f;
    g.setColour (Colour (0xff3a3a40));
    g.fillRect (hx - 1.5f * s, horizon - 90 * s, 3 * s, 90 * s);
    g.fillEllipse (hx - 14 * s, horizon - 96 * s, 28 * s, 7 * s);
    const float flick = 0.85f + 0.15f * std::sin (t * 9.0f) * std::sin (t * 5.3f);
    g.setGradientFill (juce::ColourGradient (Colour (0xffff7a2a).withAlpha (0.55f * flick), hx, horizon - 88 * s,
                                             Colour (0x00ff7a2a), hx + 70 * s, horizon - 88 * s, true));
    g.fillEllipse (hx - 70 * s, horizon - 158 * s, 140 * s, 140 * s);

    // festoon bulbs strung across the yard
    for (int strand = 0; strand < 2; ++strand)
    {
        const float y0 = a.getY() + a.getHeight() * (0.08f + 0.07f * strand);
        const float sag = 22 * s;
        juce::Path wire;
        const int nb = 14;
        for (int i = 0; i <= nb; ++i)
        {
            const float u = (float) i / nb;
            const float x = a.getX() + u * a.getWidth();
            const float y = y0 + sag * 4.0f * u * (1.0f - u);
            if (i == 0) wire.startNewSubPath (x, y); else wire.lineTo (x, y);
        }
        g.setColour (Colour (0xff141418));
        g.strokePath (wire, juce::PathStrokeType (1.2f * s));
        for (int i = 0; i <= nb; ++i)
        {
            const float u = (i + 0.5f * strand) / nb;
            const float x = a.getX() + u * a.getWidth();
            const float y = y0 + sag * 4.0f * u * (1.0f - u) + 3 * s;
            const float on = 0.75f + 0.25f * std::sin (t * 0.7f + i * 1.7f);
            g.setGradientFill (juce::ColourGradient (Colour (0xffffc46b).withAlpha (0.35f * on), x, y,
                                                     Colour (0x00ffc46b), x + 16 * s, y, true));
            g.fillEllipse (x - 16 * s, y - 16 * s, 32 * s, 32 * s);
            g.setColour (Colour (0xffffe2a8).withAlpha (on));
            g.fillEllipse (x - 2.2f * s, y - 2.2f * s, 4.4f * s, 5.0f * s);
        }
    }

    // ground: wet concrete with a warm sheen
    juce::ColourGradient ground (Colour (0xff201a1c), a.getX(), horizon, Colour (0xff0b090a), a.getX(), a.getBottom(), false);
    g.setGradientFill (ground);
    g.fillRect (a.getX(), horizon, a.getWidth(), a.getBottom() - horizon);
    // a bench and a bin
    g.setColour (Colour (0xff120e10));
    g.fillRect (a.getX() + a.getWidth() * 0.04f, horizon - 10 * s, 60 * s, 5 * s);
    g.fillRect (a.getX() + a.getWidth() * 0.05f, horizon - 5 * s, 3 * s, 10 * s);
    g.fillRect (a.getX() + a.getWidth() * 0.04f + 54 * s, horizon - 5 * s, 3 * s, 10 * s);
    g.fillRoundedRectangle (a.getX() + a.getWidth() * 0.92f, horizon - 22 * s, 16 * s, 24 * s, 2 * s);
}

//==============================================================================
void CrowdScene::drawPerson (juce::Graphics& g, const Person& p, juce::Rectangle<float> a, const Frame& f,
                             Colour rim, float venueScale, float horizon) const
{
    const float I = f.intensity;
    const float E = f.buildEnergy;
    const float wild = f.status == 2 || f.status == 3 ? I : 0.0f;
    const float near = 1.0f - p.depth;
    const float s = lerp (0.40f, 1.25f, near) * p.height * a.getHeight() / 300.0f * venueScale;
    const float feetY = lerp (horizon + a.getHeight() * 0.06f, a.getBottom() + 30.0f * s, near);
    const float x = a.getX() + p.x * a.getWidth();
    const float t = (float) f.timeSec;

    const double myBeat = f.beat + (p.phase - 0.5) * 0.12;
    const float bp = frac (myBeat);

    // ---- pose ----
    const float sway = std::sin (t * 1.3f + p.phase * 6.28f) * 3.0f * (1.0f - wild);
    const float bounce = 1.0f - std::abs (std::cos (pi * bp));                   // 0..1 on each beat
    const float bend = juce::jmin (0.16f, (0.02f + 0.05f * E + 0.08f * wild * p.energy) * (0.3f + bounce));
    float jump = 0.0f, armsUp = 0.0f, spread = 0.35f;
    bool clapping = false, drink = false, pump = false;

    if (wild > 0.0f)
    {
        if (p.style == 1 || p.style == 2 || f.sinceDrop < 3.0f)
            jump = std::pow (std::max (0.0f, std::sin (pi * bp)), 1.5f) * 15.0f * wild * p.energy;
        armsUp = p.style == 3 ? 0.4f + 0.3f * wild : 0.75f + 0.25f * std::sin (pi * bp);
        spread = 0.25f + 0.35f * std::abs (std::sin (pi * bp + p.phase));
        pump = p.style == 0;
    }
    else if (f.status == 1 && E > 0.15f)
    {
        clapping = p.phase < E && p.style != 3;
        if (! clapping && p.style == 2) armsUp = 0.5f * E;
    }
    else if (p.style == 2 && frac (p.phase + t * 0.03f) < 0.35f)
        drink = true;

    // ---- skeleton (front view) ----
    const float h = s * p.height;
    const float footY = feetY - jump * s;
    const float legLen = 43.0f * h;
    const float hx = x + sway * s;
    const float hipY = footY - legLen * (0.97f - bend);
    const float torsoLen = 29.0f * h;
    const float nod = (wild > 0 ? 2.0f : 0.8f) * bounce * s;
    const float shoulderY = hipY - torsoLen + bend * 6.0f * s;
    const bool femLook = p.hair == 1 || p.hair == 2 || p.hair == 4;
    const float sw = (8.2f + 3.0f * p.build - (femLook ? 1.4f : 0.0f)) * s;    // half shoulder width
    const float hw = (5.8f + 1.4f * p.build + (femLook ? 1.2f : 0.0f)) * s;    // half hip width
    const float waist = (4.8f + 1.6f * p.build) * s;
    const float headRX = 4.7f * s, headRY = 5.7f * s;
    const Point<float> headC (hx + sway * 0.2f * s, shoulderY - 3.5f * s - headRY + nod);

    const float stance = (4.5f + 2.5f * p.build) * s + bend * 18.0f * s;
    const Point<float> hipL (hx - hw * 0.55f, hipY), hipR (hx + hw * 0.55f, hipY);
    const Point<float> footL (hx - stance, footY), footR (hx + stance, footY);
    const float thigh = 21.5f * h, shin = 21.0f * h;
    const auto kneeL = solveJoint (hipL, footL, thigh, shin, -1.0f);
    const auto kneeR = solveJoint (hipR, footR, thigh, shin, 1.0f);

    const Point<float> shL (hx - sw + 1.5f * s, shoulderY + 1.5f * s), shR (hx + sw - 1.5f * s, shoulderY + 1.5f * s);
    const float upper = 15.5f * h, fore = 15.0f * h;

    auto handTarget = [&] (float side, Point<float> sh)
    {
        if (clapping)
        {
            const float clap = std::pow (1.0f - bp, 6.0f);
            return Point<float> (hx + side * (1.2f * s + (1.0f - clap) * 5.0f * s), headC.y - headRY - 7.0f * s);
        }
        if (drink && side > 0)
            return Point<float> (sh.x + 3.0f * s, sh.y + 11.0f * s);
        float up = armsUp;
        if (pump && side > 0) up *= (frac (myBeat * 0.5) < 0.5f ? 1.0f : 0.45f);
        const float swing = std::sin (t * 2.0f + p.phase * 6.0f + side) * 2.0f * s * (1.0f - up);
        const Point<float> down (sh.x + side * 3.0f * s + swing, sh.y + 28.0f * h);
        const Point<float> upP (sh.x + side * (2.0f + 16.0f * spread) * s, sh.y - 28.0f * h);
        return down + (upP - down) * up;
    };
    const auto handL = handTarget (-1.0f, shL), handR = handTarget (1.0f, shR);
    const auto elbowL = solveJoint (shL, handL, upper, fore, -1.0f);
    const auto elbowR = solveJoint (shR, handR, upper, fore, 1.0f);

    // ---- draw (twice: rim light, then silhouette) ----
    auto drawBody = [&] (Colour c, float grow)
    {
        g.setColour (c);
        auto limb = [&] (Point<float> p0, Point<float> p1, float w)
        {
            g.drawLine ({ p0, p1 }, w + grow * 2.0f);
            g.fillEllipse (p1.x - (w * 0.5f + grow), p1.y - (w * 0.5f + grow), w + grow * 2, w + grow * 2);
        };
        const float thick = 0.85f + 0.3f * p.build;
        // legs (thigh thicker than shin), feet
        limb (hipL, kneeL, 6.4f * s * thick);
        limb (kneeL, footL, 4.6f * s * thick);
        limb (hipR, kneeR, 6.4f * s * thick);
        limb (kneeR, footR, 4.6f * s * thick);
        g.fillEllipse (footL.x - 4.0f * s - grow, footL.y - 1.5f * s - grow, 6.0f * s + grow * 2, 3.0f * s + grow * 2);
        g.fillEllipse (footR.x - 2.0f * s - grow, footR.y - 1.5f * s - grow, 6.0f * s + grow * 2, 3.0f * s + grow * 2);

        // torso: shoulders -> waist -> hips
        juce::Path torso;
        const float wy = hipY - 11.0f * s;
        torso.startNewSubPath (hx - sw - grow, shoulderY + 2.0f * s);
        torso.quadraticTo (hx - sw - grow, shoulderY - 1.5f * s - grow, hx - sw + 3.0f * s, shoulderY - 1.0f * s - grow);
        torso.lineTo (hx + sw - 3.0f * s, shoulderY - 1.0f * s - grow);
        torso.quadraticTo (hx + sw + grow, shoulderY - 1.5f * s - grow, hx + sw + grow, shoulderY + 2.0f * s);
        torso.quadraticTo (hx + waist + 1.0f * s + grow, wy - 6.0f * s, hx + waist + grow, wy);
        torso.quadraticTo (hx + hw + grow, hipY - 3.0f * s, hx + hw + grow, hipY + 3.0f * s + grow);
        torso.lineTo (hx - hw - grow, hipY + 3.0f * s + grow);
        torso.quadraticTo (hx - hw - grow, hipY - 3.0f * s, hx - waist - grow, wy);
        torso.quadraticTo (hx - waist - 1.0f * s - grow, wy - 6.0f * s, hx - sw - grow, shoulderY + 2.0f * s);
        torso.closeSubPath();
        g.fillPath (torso);

        // arms (upper arm thicker), hands
        limb (shL, elbowL, 4.4f * s * thick);
        limb (elbowL, handL, 3.5f * s * thick);
        limb (shR, elbowR, 4.4f * s * thick);
        limb (elbowR, handR, 3.5f * s * thick);
        g.fillEllipse (handL.x - 2.1f * s - grow, handL.y - 2.1f * s - grow, 4.2f * s + grow * 2, 4.2f * s + grow * 2);
        g.fillEllipse (handR.x - 2.1f * s - grow, handR.y - 2.1f * s - grow, 4.2f * s + grow * 2, 4.2f * s + grow * 2);

        // neck + head (no face) + hair
        limb ({ hx, shoulderY }, { headC.x, headC.y + headRY * 0.6f }, 3.4f * s);
        g.fillEllipse (headC.x - headRX - grow, headC.y - headRY - grow, (headRX + grow) * 2, (headRY + grow) * 2);
        switch (p.hair)
        {
            case 1:   // long hair down to the shoulders
            {
                juce::Path hair;
                hair.addRoundedRectangle (headC.x - headRX * 1.15f - grow, headC.y - headRY * 0.6f - grow,
                                          headRX * 2.3f + grow * 2, headRY * 1.9f + grow * 2, 2.5f * s);
                g.fillPath (hair);
                break;
            }
            case 2:   // ponytail
                g.fillEllipse (headC.x + headRX * 0.5f - grow, headC.y - headRY * 0.3f - grow, 3.6f * s + grow * 2, 8.0f * s + grow * 2);
                break;
            case 3:   // cap with brim
                g.fillRoundedRectangle (headC.x - headRX * 1.1f - grow, headC.y - headRY * 0.75f - grow,
                                        headRX * 3.0f + grow * 2, 2.4f * s + grow * 2, 1.0f * s);
                break;
            case 4:   // bun on top
                g.fillEllipse (headC.x - 2.8f * s - grow, headC.y - headRY - 4.2f * s - grow, 5.6f * s + grow * 2, 5.0f * s + grow * 2);
                break;
            default: break;
        }
    };

    drawBody (rim.withAlpha (0.55f + 0.3f * near), juce::jmax (0.8f, 1.1f * s));
    drawBody (Colour (0xff050507).interpolatedWith (rim, 0.07f * (1.0f - near)), 0.0f);
}
