#include "PluginEditor.h"

namespace Colours
{
    const juce::Colour bg       { 0xff0e0f14 };
    const juce::Colour panel    { 0xff181a22 };
    const juce::Colour text     { 0xffeef0f6 };
    const juce::Colour dim      { 0xff8a8fa3 };
    const juce::Colour accent   { 0xffff2e88 };   // hot pink club light
    const juce::Colour accent2  { 0xff7c5cff };   // violet
    const juce::Colour building { 0xffffb020 };
    const juce::Colour riding   { 0xff22d39a };
}

DropCrowdLook::DropCrowdLook()
{
    setColour (juce::Slider::textBoxTextColourId, Colours::text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, Colours::text);
    setColour (juce::TextButton::textColourOffId, Colours::text);
    setColour (juce::TextButton::textColourOnId, juce::Colours::white);
    setColour (juce::ToggleButton::textColourId, Colours::text);
    setColour (juce::ToggleButton::tickColourId, Colours::accent);
    setColour (juce::ToggleButton::tickDisabledColourId, Colours::dim);
}

void DropCrowdLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                      float start, float end, juce::Slider&)
{
    auto b = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (6.0f);
    const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float angle = start + pos * (end - start);

    juce::Path track;
    track.addCentredArc (c.x, c.y, r - 4, r - 4, 0, start, end, true);
    g.setColour (juce::Colour (0xff2a2d3a));
    g.strokePath (track, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path val;
    val.addCentredArc (c.x, c.y, r - 4, r - 4, 0, start, angle, true);
    g.setGradientFill (juce::ColourGradient (Colours::accent2, c.x - r, c.y, Colours::accent, c.x + r, c.y, false));
    g.strokePath (val, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setColour (Colours::panel.brighter (0.15f));
    g.fillEllipse (c.x - r * 0.62f, c.y - r * 0.62f, r * 1.24f, r * 1.24f);
    juce::Path dot;
    dot.addRoundedRectangle (-2.0f, -r * 0.58f, 4.0f, r * 0.26f, 2.0f);
    g.setColour (Colours::text);
    g.fillPath (dot, juce::AffineTransform::rotation (angle).translated (c.x, c.y));
}

void DropCrowdLook::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                                          bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.5f);
    const bool on = b.getToggleState() || down;
    juce::Colour base = b.getProperties()["accent"].isVoid() ? Colours::accent2
                                                              : juce::Colour ((juce::uint32) (juce::int64) b.getProperties()["accent"]);
    g.setColour (on ? base : Colours::panel.brighter (highlighted ? 0.12f : 0.05f));
    g.fillRoundedRectangle (r, 10.0f);
    g.setColour (on ? base.brighter (0.4f) : base.withAlpha (0.6f));
    g.drawRoundedRectangle (r, 10.0f, 1.5f);
}

juce::Font DropCrowdLook::getTextButtonFont (juce::TextButton&, int h)
{
    return juce::Font (juce::FontOptions (juce::jmin (22.0f, h * 0.45f), juce::Font::bold));
}

//==============================================================================
DropCrowdEditor::DropCrowdEditor (DropCrowdProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&look);

    setupKnob (size, "crowd", "CROWD SIZE");
    setupKnob (hype, "hype", "HYPE");
    setupKnob (sens, "sens", "SENSITIVITY");
    setupKnob (room, "room", "CLUB SYSTEM");
    setupKnob (crowdVol, "crowdVol", "CROWD VOL");
    setupKnob (trackVol, "trackVol", "TRACK VOL");
    size.slider.textFromValueFunction = [this] (double v)
    {
        const int venue = (int) proc.apvts.getRawParameterValue ("venue")->load();
        const int ppl = (int) (std::round (Venue::people (venue, (float) v) / 10.0) * 10.0);
        return juce::String (ppl).replace ("000", ",000") + " people";
    };
    size.slider.updateText();

    // Venue picker
    venueBox.addItemList ({ "Club", "Warehouse", "Festival Stage", "Basement" }, 1);
    addAndMakeVisible (venueBox);
    venueAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "venue", venueBox);
    for (auto* l : { &venueLabel, &presetLabel })
    {
        l->setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
        l->setColour (juce::Label::textColourId, Colours::dim);
        addAndMakeVisible (*l);
    }
    venueLabel.setText ("VENUE", juce::dontSendNotification);
    presetLabel.setText ("PRESET", juce::dontSendNotification);

    // Presets
    addAndMakeVisible (presetBox);
    presetBox.onChange = [this]
    {
        const auto name = presetBox.getText();
        if (name.isNotEmpty() && name != proc.currentPreset) proc.loadPreset (name);
    };
    refreshPresets();
    saveBtn.getProperties().set ("accent", (juce::int64) Colours::riding.getARGB());
    saveBtn.onClick = [this] { askPresetName(); };
    addAndMakeVisible (saveBtn);

    // ORIGINAL / IN VENUE
    auto* listenParam = proc.apvts.getParameter ("listen");
    originalBtn.getProperties().set ("accent", (juce::int64) Colours::dim.getARGB());
    inVenueBtn.getProperties().set ("accent", (juce::int64) Colours::accent.getARGB());
    originalBtn.onClick = [listenParam] { listenParam->beginChangeGesture(); listenParam->setValueNotifyingHost (0.0f); listenParam->endChangeGesture(); };
    inVenueBtn.onClick  = [listenParam] { listenParam->beginChangeGesture(); listenParam->setValueNotifyingHost (1.0f); listenParam->endChangeGesture(); };
    addAndMakeVisible (originalBtn);
    addAndMakeVisible (inVenueBtn);

    auto* modeParam = proc.apvts.getParameter ("mode");
    for (auto* b : { &autoBtn, &manualBtn })
    {
        b->setClickingTogglesState (false);
        b->getProperties().set ("accent", (juce::int64) Colours::accent2.getARGB());
        addAndMakeVisible (*b);
    }
    autoBtn.onClick = [modeParam] { modeParam->beginChangeGesture(); modeParam->setValueNotifyingHost (0.0f); modeParam->endChangeGesture(); };
    manualBtn.onClick = [modeParam] { modeParam->beginChangeGesture(); modeParam->setValueNotifyingHost (1.0f); modeParam->endChangeGesture(); };

    addAndMakeVisible (claps);
    clapsAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "claps", claps);

    buildBtn.setButtonText ("HOLD: BUILD");
    buildBtn.getProperties().set ("accent", (juce::int64) Colours::building.getARGB());
    dropBtn.setButtonText ("DROP!");
    dropBtn.getProperties().set ("accent", (juce::int64) Colours::accent.getARGB());
    auto* buildParam = proc.apvts.getParameter ("build");
    auto* dropParam = proc.apvts.getParameter ("drop");
    buildBtn.onHold = [buildParam] (bool d) { buildParam->beginChangeGesture(); buildParam->setValueNotifyingHost (d ? 1.0f : 0.0f); buildParam->endChangeGesture(); };
    dropBtn.onHold  = [dropParam]  (bool d) { dropParam->beginChangeGesture();  dropParam->setValueNotifyingHost (d ? 1.0f : 0.0f);  dropParam->endChangeGesture(); };
    addAndMakeVisible (buildBtn);
    addAndMakeVisible (dropBtn);

    addAndMakeVisible (scene);
    for (auto* c : { &venueBox, &presetBox })
    {
        c->setColour (juce::ComboBox::backgroundColourId, Colours::panel.brighter (0.06f));
        c->setColour (juce::ComboBox::textColourId, Colours::text);
        c->setColour (juce::ComboBox::outlineColourId, Colours::accent2.withAlpha (0.6f));
        c->setColour (juce::ComboBox::arrowColourId, Colours::text);
    }
    setSize (980, 780);
    startTimerHz (30);
}

DropCrowdEditor::~DropCrowdEditor()
{
    setLookAndFeel (nullptr);
}

void DropCrowdEditor::refreshPresets()
{
    presetBox.clear (juce::dontSendNotification);
    const auto names = proc.getPresetNames();
    const int nf = proc.getNumFactoryPresets();
    for (int i = 0; i < names.size(); ++i)
    {
        if (i == nf) presetBox.addSectionHeading ("MY PRESETS");
        presetBox.addItem (names[i], i + 1);
    }
    presetBox.setText (proc.currentPreset, juce::dontSendNotification);
}

void DropCrowdEditor::askPresetName()
{
    auto* w = new juce::AlertWindow ("Save preset", "Name your preset:", juce::MessageBoxIconType::NoIcon);
    w->addTextEditor ("name", proc.currentPreset + " (mine)");
    w->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<DropCrowdEditor> safe (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int result)
    {
        if (result == 1 && safe != nullptr)
        {
            safe->proc.saveUserPreset (w->getTextEditorContents ("name"));
            safe->refreshPresets();
        }
    }), true);
}

void DropCrowdEditor::setupKnob (Knob& k, const juce::String& id, const juce::String& title)
{
    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 110, 20);
    k.slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    addAndMakeVisible (k.slider);
    k.label.setText (title, juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setFont (juce::Font (juce::FontOptions (14.0f, juce::Font::bold)));
    k.label.setColour (juce::Label::textColourId, Colours::dim);
    addAndMakeVisible (k.label);
    k.att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, k.slider);
}

void DropCrowdEditor::timerCallback()
{
    const bool manual = proc.apvts.getRawParameterValue ("mode")->load() > 0.5f;
    autoBtn.setToggleState (! manual, juce::dontSendNotification);
    manualBtn.setToggleState (manual, juce::dontSendNotification);
    sens.slider.setEnabled (! manual);

    sceneClock += 1.0 / 30.0;
    const bool inVenue = proc.apvts.getRawParameterValue ("listen")->load() > 0.5f;
    originalBtn.setToggleState (! inVenue, juce::dontSendNotification);
    inVenueBtn.setToggleState (inVenue, juce::dontSendNotification);
    const int venueNow = (int) proc.apvts.getRawParameterValue ("venue")->load();
    if (venueNow != lastVenue)
    {
        lastVenue = venueNow;
        size.slider.updateText();
        room.label.setText (venueNow == Venue::Festival ? "STAGE SYSTEM" : venueNow == Venue::Club ? "CLUB SYSTEM"
                            : venueNow == Venue::Warehouse ? "RIG SYSTEM" : "ROOM SYSTEM", juce::dontSendNotification);
    }
    if (presetBox.getText() != proc.currentPreset)
        presetBox.setText (proc.currentPreset, juce::dontSendNotification);
    CrowdScene::Frame fr;
    fr.timeSec = sceneClock;
    fr.beat = proc.uiBeat.load();
    fr.intensity = proc.uiIntensity.load();
    fr.buildEnergy = proc.uiEnergy.load();
    fr.status = proc.uiStatus.load();
    fr.crowd = proc.apvts.getRawParameterValue ("crowd")->load();
    fr.venue = venueNow;
    fr.sinceDrop = proc.uiSinceDrop.load();
    scene.setFrame (fr);

    const int s = proc.uiStatus.load();
    const float e = proc.uiEnergy.load(), in = proc.uiIntensity.load();
    if (s != status || std::abs (e - energy) > 0.003f || std::abs (in - intensity) > 0.003f)
    {
        status = s; energy = e; intensity = in;
        repaint (statusArea.getUnion (meterArea));
    }
}

void DropCrowdEditor::paint (juce::Graphics& g)
{
    g.fillAll (Colours::bg);

    // header glow
    g.setGradientFill (juce::ColourGradient (Colours::accent.withAlpha (0.25f), 0, 0,
                                             Colours::bg.withAlpha (0.0f), 0, 90, false));
    g.fillRect (0, 0, getWidth(), 90);

    g.setColour (Colours::text);
    g.setFont (juce::Font (juce::FontOptions (30.0f, juce::Font::bold)));
    g.drawText ("DROPCROWD", 24, 18, 300, 36, juce::Justification::centredLeft);
    g.setColour (Colours::dim);
    g.setFont (juce::Font (juce::FontOptions (13.0f)));
    g.drawText ("club sound system  +  real crowd", 26, 50, 320, 18, juce::Justification::centredLeft);

    // status lights
    const char* names[] = { "IDLE", "BUILDING", "DROP!", "RIDING" };
    const juce::Colour cols[] = { Colours::dim, Colours::building, Colours::accent, Colours::riding };
    auto sa = statusArea;
    const int w = sa.getWidth() / 4;
    for (int i = 0; i < 4; ++i)
    {
        auto cell = sa.removeFromLeft (w).reduced (4, 0);
        const bool on = i == status;
        g.setColour (on ? cols[i] : Colours::panel);
        g.fillRoundedRectangle (cell.toFloat(), 8.0f);
        g.setColour (on ? juce::Colours::black : Colours::dim);
        g.setFont (juce::Font (juce::FontOptions (15.0f, juce::Font::bold)));
        g.drawText (names[i], cell, juce::Justification::centred);
    }

    // crowd energy meter
    auto m = meterArea.toFloat();
    g.setColour (Colours::panel);
    g.fillRoundedRectangle (m, 6.0f);
    auto fill = m.withWidth (m.getWidth() * juce::jlimit (0.0f, 1.0f, intensity));
    g.setGradientFill (juce::ColourGradient (Colours::accent2, m.getX(), 0, Colours::accent, m.getRight(), 0, false));
    g.fillRoundedRectangle (fill, 6.0f);
    g.setColour (Colours::text);
    g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
    g.drawText ("CROWD ENERGY", meterArea.reduced (8, 0), juce::Justification::centredLeft);
}

void DropCrowdEditor::resized()
{
    auto r = getLocalBounds().reduced (20);
    auto header = r.removeFromTop (60);
    header.removeFromLeft (240);   // title
    auto modeArea = header.removeFromRight (210).withSizeKeepingCentre (210, 38);
    autoBtn.setBounds (modeArea.removeFromLeft (103));
    modeArea.removeFromLeft (4);
    manualBtn.setBounds (modeArea);
    header.removeFromRight (16);
    auto vcol = header.removeFromLeft (180);
    venueLabel.setBounds (vcol.removeFromTop (18));
    venueBox.setBounds (vcol.removeFromTop (34));
    header.removeFromLeft (12);
    auto pcol = header;
    presetLabel.setBounds (pcol.removeFromTop (18));
    auto prow = pcol.removeFromTop (34);
    saveBtn.setBounds (prow.removeFromRight (70));
    prow.removeFromRight (6);
    presetBox.setBounds (prow);

    r.removeFromTop (10);
    auto listen = r.removeFromTop (46);
    auto lb = listen.withSizeKeepingCentre (420, 44);
    originalBtn.setBounds (lb.removeFromLeft (208));
    lb.removeFromLeft (4);
    inVenueBtn.setBounds (lb);
    r.removeFromTop (10);
    scene.setBounds (r.removeFromTop (300));
    r.removeFromTop (10);
    statusArea = r.removeFromTop (38);
    r.removeFromTop (8);
    meterArea = r.removeFromTop (22);
    r.removeFromTop (14);

    auto buttons = r.removeFromBottom (64);
    r.removeFromBottom (6);
    auto knobs = r;
    const int kw = knobs.getWidth() / 6;
    for (auto* k : { &size, &hype, &sens, &room, &crowdVol, &trackVol })
    {
        auto cell = knobs.removeFromLeft (kw);
        k->label.setBounds (cell.removeFromTop (20));
        k->slider.setBounds (cell.reduced (2));
    }

    claps.setBounds (buttons.removeFromLeft (170).reduced (0, 16));
    buildBtn.setBounds (buttons.removeFromLeft (buttons.getWidth() / 2).reduced (8, 4));
    dropBtn.setBounds (buttons.reduced (8, 4));
}
