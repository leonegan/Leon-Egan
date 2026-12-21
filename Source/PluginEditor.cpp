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
        const int t = (int) proc.apvts.getRawParameterValue ("time")->load();
        const float ppl0 = Venue::people (venue, (float) v) * Venue::timeLook (t).fullness;
        const int ppl = (int) (std::round (ppl0 / 10.0) * 10.0);
        return juce::String (ppl).replace ("000", ",000") + " people";
    };
    size.slider.updateText();

    // Venue picker
    venueBox.addItemList ({ "Club", "Warehouse", "Festival Stage", "Basement", "Smoking Area" }, 1);
    addAndMakeVisible (venueBox);
    venueAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "venue", venueBox);
    timeBox.addItemList ({ "10 PM", "1 AM", "4 AM" }, 1);
    addAndMakeVisible (timeBox);
    timeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "time", timeBox);
    timeLabel.setText ("TIME", juce::dontSendNotification);
    for (auto* l : { &venueLabel, &presetLabel, &timeLabel })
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

    // YOUR TRACK / REFERENCE
    auto* sourceParam = proc.apvts.getParameter ("source");
    yourBtn.getProperties().set ("accent", (juce::int64) Colours::riding.getARGB());
    refBtn.getProperties().set ("accent", (juce::int64) Colours::building.getARGB());
    yourBtn.onClick = [sourceParam] { sourceParam->beginChangeGesture(); sourceParam->setValueNotifyingHost (0.0f); sourceParam->endChangeGesture(); };
    refBtn.onClick  = [this, sourceParam]
    {
        if (proc.getReference() == nullptr && ! proc.referenceLoading.load()) { chooseReference(); return; }
        sourceParam->beginChangeGesture(); sourceParam->setValueNotifyingHost (1.0f); sourceParam->endChangeGesture();
    };
    loadRefBtn.getProperties().set ("accent", (juce::int64) Colours::accent2.getARGB());
    loadRefBtn.onClick = [this] { chooseReference(); };
    remeasureBtn.getProperties().set ("accent", (juce::int64) Colours::dim.getARGB());
    remeasureBtn.onClick = [this] { proc.resetOwnAnalysis(); };
    for (auto* b : { &yourBtn, &refBtn, &loadRefBtn, &remeasureBtn }) addAndMakeVisible (*b);
    addAndMakeVisible (matchToggle);
    matchAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "match", matchToggle);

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
    for (auto* c : { &venueBox, &presetBox, &timeBox })
    {
        c->setColour (juce::ComboBox::backgroundColourId, Colours::panel.brighter (0.06f));
        c->setColour (juce::ComboBox::textColourId, Colours::text);
        c->setColour (juce::ComboBox::outlineColourId, Colours::accent2.withAlpha (0.6f));
        c->setColour (juce::ComboBox::arrowColourId, Colours::text);
    }
    setSize (980, 920);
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

void DropCrowdEditor::chooseReference()
{
    chooser = std::make_unique<juce::FileChooser> ("Pick a pro track to compare with",
                                                   juce::File::getSpecialLocation (juce::File::userMusicDirectory),
                                                   "*.wav;*.aif;*.aiff;*.mp3;*.flac;*.m4a;*.ogg");
    juce::Component::SafePointer<DropCrowdEditor> safe (this);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [safe] (const juce::FileChooser& fc)
    {
        if (safe == nullptr) return;
        const auto f = fc.getResult();
        if (! f.existsAsFile()) return;
        safe->proc.loadReference (f, true);
        auto* sp = safe->proc.apvts.getParameter ("source");
        sp->beginChangeGesture(); sp->setValueNotifyingHost (1.0f); sp->endChangeGesture();
    });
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
    const int timeNow = (int) proc.apvts.getRawParameterValue ("time")->load();
    if (venueNow != lastVenue || timeNow != lastTime)
    {
        lastVenue = venueNow;
        lastTime = timeNow;
        size.slider.updateText();
        room.label.setText (venueNow == Venue::Festival ? "STAGE SYSTEM" : venueNow == Venue::Club ? "CLUB SYSTEM"
                            : venueNow == Venue::Warehouse ? "RIG SYSTEM" : venueNow == Venue::SmokingArea ? "THROUGH THE WALL"
                            : "ROOM SYSTEM", juce::dontSendNotification);
    }
    const bool refOn = proc.apvts.getRawParameterValue ("source")->load() > 0.5f;
    yourBtn.setToggleState (! refOn, juce::dontSendNotification);
    refBtn.setToggleState (refOn, juce::dontSendNotification);
    if (++compareTick >= 10) { compareTick = 0; repaint (compareArea); }
    if (presetBox.getText() != proc.currentPreset)
        presetBox.setText (proc.currentPreset, juce::dontSendNotification);
    CrowdScene::Frame fr;
    fr.timeSec = sceneClock;
    fr.beat = proc.uiBeat.load();
    fr.intensity = proc.uiIntensity.load();
    fr.buildEnergy = proc.uiEnergy.load();
    fr.status = proc.uiStatus.load();
    fr.crowd = proc.apvts.getRawParameterValue ("crowd")->load() * Venue::timeLook (timeNow).fullness;
    fr.venue = venueNow;
    fr.timeOfNight = timeNow;
    fr.door = proc.uiDoor.load();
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

    paintCompare (g, compareArea);
}

void DropCrowdEditor::paintCompare (juce::Graphics& g, juce::Rectangle<int> area)
{
    auto a = area.toFloat();
    g.setColour (Colours::panel);
    g.fillRoundedRectangle (a, 8.0f);

    const auto own = proc.getOwnAnalysis();
    const auto ref = proc.getReference();
    const bool loading = proc.referenceLoading.load();

    auto r = area.reduced (12, 8);
    auto title = r.removeFromTop (20);
    g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
    g.setColour (Colours::text);
    juce::String t = "YOUR TRACK  vs  REFERENCE";
    if (ref != nullptr) t << ":  " << ref->name;
    g.drawText (t, title.withTrimmedRight (130), juce::Justification::centredLeft);
    g.setColour (Colours::dim);
    g.setFont (juce::Font (juce::FontOptions (12.0f)));
    const float matchDb = proc.uiRefGainDb.load();
    if (ref != nullptr && std::abs (matchDb) > 0.05f && proc.apvts.getRawParameterValue ("match")->load() > 0.5f)
        g.drawText ("ref level matched " + juce::String (matchDb, 1) + " dB", title.withTrimmedRight (130), juce::Justification::centredRight);

    if (loading || ref == nullptr)
    {
        g.setColour (Colours::dim);
        g.setFont (juce::Font (juce::FontOptions (15.0f)));
        juce::String msg = loading ? "Loading reference track..."
                         : proc.referenceError.isNotEmpty() ? proc.referenceError
                         : "Press LOAD REF and pick a pro track. Then flip YOUR TRACK / REFERENCE to hear both in the venue.";
        g.drawFittedText (msg, r, juce::Justification::centred, 2);
        return;
    }

    // table: label column + 9 measures
    const char* heads[] = { "LOUDNESS", "DROP", "PUNCH", "SUB", "LOW", "MID", "HIGH", "AIR", "WIDTH" };
    const int cols = 9;
    auto labelCol = r.removeFromLeft (70);
    const float cw = (float) r.getWidth() / cols;
    const int rowH = 18;
    auto rowY = [&] (int row) { return r.getY() + row * rowH; };

    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    g.setColour (Colours::dim);
    for (int c = 0; c < cols; ++c)
        g.drawText (heads[c], juce::Rectangle<float> (r.getX() + c * cw, (float) rowY (0), cw, (float) rowH), juce::Justification::centred);

    auto values = [] (const TrackAnalyzer::Results& x)
    {
        std::array<float, 9> v { x.lufs, x.dropLufs, x.punch, x.bandDb[0], x.bandDb[1], x.bandDb[2], x.bandDb[3], x.bandDb[4], x.widthPct };
        return v;
    };
    auto fmt = [] (int c, float v)
    {
        if (c <= 1) return juce::String (v, 1) + " LU";
        if (c == 8) return juce::String (juce::roundToInt (v)) + "%";
        return juce::String (v, 1) + " dB";
    };

    const auto rv = values (ref->analysis);
    const auto ov = values (own);
    g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
    g.setColour (Colours::riding);
    g.drawText ("YOU", labelCol.withY (rowY (1)).withHeight (rowH), juce::Justification::centredLeft);
    g.setColour (Colours::building);
    g.drawText ("REF", labelCol.withY (rowY (2)).withHeight (rowH), juce::Justification::centredLeft);
    g.setColour (Colours::dim);
    g.drawText ("DIFF", labelCol.withY (rowY (3)).withHeight (rowH), juce::Justification::centredLeft);

    g.setFont (juce::Font (juce::FontOptions (13.0f)));
    for (int c = 0; c < cols; ++c)
    {
        auto cell = [&] (int row) { return juce::Rectangle<float> (r.getX() + c * cw, (float) rowY (row), cw, (float) rowH); };
        g.setColour (Colours::text);
        g.drawText (own.valid ? fmt (c, ov[(size_t) c]) : juce::String ("--"), cell (1), juce::Justification::centred);
        g.drawText (ref->analysis.valid ? fmt (c, rv[(size_t) c]) : juce::String ("--"), cell (2), juce::Justification::centred);
        if (own.valid && ref->analysis.valid)
        {
            const float d = ov[(size_t) c] - rv[(size_t) c];
            const float warn = c == 8 ? 12.0f : 2.0f;
            g.setColour (std::abs (d) < warn * 0.5f ? Colours::riding : std::abs (d) < warn ? Colours::building : Colours::accent);
            g.drawText ((d >= 0 ? "+" : "") + (c == 8 ? juce::String (juce::roundToInt (d)) + "%" : juce::String (d, 1)),
                        cell (3), juce::Justification::centred);
        }
    }

    // one plain-English tip
    juce::String tip;
    if (! own.valid)
        tip = "Switch to YOUR TRACK and play it through once to measure it (at least 6 seconds).";
    else if (ref->analysis.valid)
    {
        int worst = -1; float worstD = 0.0f;
        for (int b = 0; b < TrackAnalyzer::NumBands; ++b)
        {
            const float d = own.bandDb[(size_t) b] - ref->analysis.bandDb[(size_t) b];
            if (std::abs (d) > std::abs (worstD)) { worstD = d; worst = b; }
        }
        if (own.bassWidthPct > 12.0f)
            tip = "Your bass is wide in stereo. Club systems are mostly mono: keep everything under 150 Hz in the centre.";
        else if (worst >= 0 && std::abs (worstD) >= 2.5f)
            tip = juce::String ("Biggest difference: your ") + TrackAnalyzer::bandName (worst) + " is "
                  + juce::String (std::abs (worstD), 1) + " dB " + (worstD > 0 ? "louder" : "quieter") + " than the reference.";
        else if (own.dropLufs < ref->analysis.dropLufs - 3.0f)
            tip = "Your tone is close. The reference is " + juce::String (ref->analysis.dropLufs - own.dropLufs, 1)
                  + " dB louder on the drop: that is mostly mastering (limiter).";
        else if (own.punch < ref->analysis.punch - 3.0f)
            tip = "The reference hits harder (more punch). Try less limiting or a punchier kick.";
        else
            tip = "Close match! Your track sits right next to the reference.";
    }
    g.setColour (Colours::text);
    g.setFont (juce::Font (juce::FontOptions (13.0f)));
    g.drawFittedText (tip, juce::Rectangle<int> (r.getX() - 70, rowY (4) + 2, r.getWidth() + 70, rowH + 2), juce::Justification::centredLeft, 1);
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
    auto vcol = header.removeFromLeft (160);
    venueLabel.setBounds (vcol.removeFromTop (18));
    venueBox.setBounds (vcol.removeFromTop (34));
    header.removeFromLeft (8);
    auto tcol = header.removeFromLeft (86);
    timeLabel.setBounds (tcol.removeFromTop (18));
    timeBox.setBounds (tcol.removeFromTop (34));
    header.removeFromLeft (8);
    auto pcol = header;
    presetLabel.setBounds (pcol.removeFromTop (18));
    auto prow = pcol.removeFromTop (34);
    saveBtn.setBounds (prow.removeFromRight (70));
    prow.removeFromRight (6);
    presetBox.setBounds (prow);

    r.removeFromTop (10);
    auto lb = r.removeFromTop (46).withSizeKeepingCentre (920, 44);
    originalBtn.setBounds (lb.removeFromLeft (150));
    lb.removeFromLeft (4);
    inVenueBtn.setBounds (lb.removeFromLeft (150));
    lb.removeFromLeft (26);
    yourBtn.setBounds (lb.removeFromLeft (150));
    lb.removeFromLeft (4);
    refBtn.setBounds (lb.removeFromLeft (150));
    lb.removeFromLeft (10);
    loadRefBtn.setBounds (lb.removeFromLeft (130));
    lb.removeFromLeft (10);
    matchToggle.setBounds (lb);
    r.removeFromTop (10);
    scene.setBounds (r.removeFromTop (300));
    r.removeFromTop (10);
    statusArea = r.removeFromTop (38);
    r.removeFromTop (8);
    meterArea = r.removeFromTop (22);
    r.removeFromTop (10);
    compareArea = r.removeFromTop (124);
    remeasureBtn.setBounds (compareArea.getRight() - 128, compareArea.getY() + 6, 118, 24);
    r.removeFromTop (12);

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
