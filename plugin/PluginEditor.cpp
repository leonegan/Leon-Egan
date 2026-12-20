#include "PluginEditor.h"

namespace {
const juce::Colour kBg { 0xff1e2227 }, kPanel { 0xff2a2f36 }, kAccent { 0xffff8c2a }, kText { 0xffe8e8e8 },
                   kDim { 0xff9aa3ad }, kGood { 0xff5ccf7a }, kMid { 0xffe6c44a }, kBad { 0xffe5604f };
const keydrop::SampleType kTypes[5] = { keydrop::SampleType::Kick, keydrop::SampleType::Bass, keydrop::SampleType::Note,
                                        keydrop::SampleType::Chord, keydrop::SampleType::Loop };
const juce::StringArray kExtensions { ".wav", ".aif", ".aiff", ".mp3", ".flac", ".ogg" };

juce::String signedInt(int v) { return (v > 0 ? "+" : "") + juce::String(v); }
} // namespace

// ---------------------------------------------------------------- DropZone
void DropZone::setSample(std::shared_ptr<const LoadedSample> s) { sample = std::move(s); rebuildPeaks(); }

void DropZone::rebuildPeaks() {
    peaks.clear();
    const int w = getWidth();
    if (sample == nullptr || w <= 0 || sample->mono.empty()) { repaint(); return; }
    peaks.assign((size_t) w, 0.0f);
    const size_t n = sample->mono.size();
    float mx = 1e-6f;
    for (int x = 0; x < w; ++x) {
        size_t a = n * (size_t) x / (size_t) w, b = std::max(a + 1, n * (size_t) (x + 1) / (size_t) w);
        float p = 0;
        for (size_t i = a; i < std::min(b, n); ++i) p = std::max(p, std::abs(sample->mono[i]));
        peaks[(size_t) x] = p;
        mx = std::max(mx, p);
    }
    for (auto& p : peaks) p /= mx;
    repaint();
}

void DropZone::paint(juce::Graphics& g) {
    auto r = getLocalBounds().toFloat().reduced(1);
    g.setColour(highlight ? kPanel.brighter(0.15f) : kPanel);
    g.fillRoundedRectangle(r, 8);
    g.setColour(highlight ? kAccent : kDim.withAlpha(0.5f));
    g.drawRoundedRectangle(r, 8, highlight ? 2.0f : 1.0f);

    if (!peaks.empty()) {
        g.setColour(kAccent.withAlpha(0.8f));
        const float mid = r.getCentreY(), h = r.getHeight() * 0.42f;
        for (size_t x = 0; x < peaks.size(); ++x)
            g.drawVerticalLine((int) x, mid - peaks[x] * h, mid + peaks[x] * h + 1);
        const auto name = sample->file.getFileName();
        g.setFont(juce::FontOptions(13.0f));
        auto tag = r.reduced(8, 6).withHeight(20.0f).withWidth(juce::jmin(r.getWidth() - 16.0f, 20.0f + 7.5f * (float) name.length()));
        g.setColour(kBg.withAlpha(0.85f));
        g.fillRoundedRectangle(tag, 4);
        g.setColour(kText);
        g.drawText(name, tag.reduced(6, 0), juce::Justification::centredLeft, true);
    } else {
        g.setColour(kText);
        g.setFont(juce::FontOptions(18.0f));
        g.drawText("Drop a sample here  (or click)", r, juce::Justification::centred);
    }
}

// ---------------------------------------------------------------- DragHandle
void DragHandle::paint(juce::Graphics& g) {
    auto r = getLocalBounds().toFloat().reduced(1);
    g.setColour(isEnabled() ? kAccent : kPanel);
    g.fillRoundedRectangle(r, 6);
    g.setColour(isEnabled() ? juce::Colours::black : kDim);
    g.setFont(juce::FontOptions(15.0f, juce::Font::bold));
    g.drawText(juce::String::fromUTF8("\xe2\xa0\xbf  Drag sample out"), r, juce::Justification::centred);
}

void DragHandle::mouseDrag(const juce::MouseEvent& e) {
    if (dragging || !isEnabled() || e.getDistanceFromDragStart() < 5 || !makeFile) return;
    dragging = true;
    auto f = makeFile();
    if (f.existsAsFile())
        juce::DragAndDropContainer::performExternalDragDropOfFiles({ f.getFullPathName() }, false, this);
}

// ---------------------------------------------------------------- Editor
KeyDropEditor::KeyDropEditor(KeyDropProcessor& p) : AudioProcessorEditor(&p), proc(p) {
    setSize(560, 430);

    addAndMakeVisible(dropZone);
    dropZone.onClick = [this] { browse(); };

    const char* names[5] = { "Kick", "Bass", "Note", "Chord", "Loop" };
    for (int i = 0; i < 5; ++i) {
        auto& b = typeButtons[(size_t) i];
        b.setButtonText(names[i]);
        b.setClickingTogglesState(false);
        b.setColour(juce::TextButton::buttonOnColourId, kAccent);
        b.setColour(juce::TextButton::textColourOnId, juce::Colours::black);
        b.setTooltip("Wrong type? Click to detect as " + juce::String(names[i]));
        b.onClick = [this, i] { proc.setTypeOverride(kTypes[i]); };
        addAndMakeVisible(b);
    }

    resultLabel.setFont(juce::FontOptions(38.0f, juce::Font::bold));
    resultLabel.setJustificationType(juce::Justification::centredLeft);
    confidenceLabel.setFont(juce::FontOptions(18.0f, juce::Font::bold));
    confidenceLabel.setJustificationType(juce::Justification::centredRight);
    for (auto* l : { &altLabel, &tuningLabel, &statusLabel }) {
        l->setFont(juce::FontOptions(14.0f));
        l->setColour(juce::Label::textColourId, kDim);
    }
    for (auto* l : { &resultLabel, &confidenceLabel, &altLabel, &tuningLabel, &statusLabel, &fromLabel, &toLabel })
        addAndMakeVisible(l);

    fromLabel.setFont(juce::FontOptions(22.0f, juce::Font::bold));
    fromLabel.setJustificationType(juce::Justification::centred);
    toLabel.setFont(juce::FontOptions(22.0f, juce::Font::bold));
    toLabel.setColour(juce::Label::textColourId, kAccent);

    keySlider.setSliderStyle(juce::Slider::LinearHorizontal);
    keySlider.setRange(-12, 12, 1);
    keySlider.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
    keySlider.setDoubleClickReturnValue(true, 0);
    keySlider.setColour(juce::Slider::thumbColourId, kAccent);
    keySlider.setColour(juce::Slider::trackColourId, kAccent.withAlpha(0.5f));
    keySlider.onValueChange = [this] { proc.setSemitones((int) keySlider.getValue()); };
    addAndMakeVisible(keySlider);

    otherWayButton.setTooltip("Same key, one octave the other way");
    otherWayButton.onClick = [this] {
        int s = proc.getSemitones();
        if (s != 0) proc.setSemitones(s > 0 ? s - 12 : s + 12);
    };
    addAndMakeVisible(otherWayButton);

    fixTuningToggle.onClick = [this] { proc.setFixTuning(fixTuningToggle.getToggleState()); };
    formantToggle.onClick = [this] { proc.setPreserveFormants(formantToggle.getToggleState()); };
    formantToggle.setTooltip("Keeps voices sounding natural when shifted (no chipmunk effect)");
    addAndMakeVisible(fixTuningToggle);
    addAndMakeVisible(formantToggle);

    previewButton.onClick = [this] { proc.setPreviewing(!proc.isPreviewing()); };
    addAndMakeVisible(previewButton);

    saveButton.onClick = [this] {
        auto f = proc.exportRendered();
        if (f.existsAsFile()) f.revealToUser();
        else statusLabel.setText("Couldn't save the file", juce::dontSendNotification);
    };
    addAndMakeVisible(saveButton);

    dragHandle.makeFile = [this] { return proc.exportRendered(); };
    dragHandle.setTooltip("Drag onto an FL Studio channel or the playlist");
    addAndMakeVisible(dragHandle);

    proc.addChangeListener(this);
    startTimerHz(10);
    refresh();
}

KeyDropEditor::~KeyDropEditor() { proc.removeChangeListener(this); }

void KeyDropEditor::paint(juce::Graphics& g) {
    g.fillAll(kBg);
    g.setColour(kText);
    g.setFont(juce::FontOptions(20.0f, juce::Font::bold));
    g.drawText("KeyDrop", 16, 8, 200, 26, juce::Justification::centredLeft);
    g.setColour(kDim);
    g.setFont(juce::FontOptions(13.0f));
    g.drawText("Key", 16, 272, 40, 20, juce::Justification::centredLeft);
}

void KeyDropEditor::resized() {
    auto r = getLocalBounds().reduced(16);
    r.removeFromTop(30);
    dropZone.setBounds(r.removeFromTop(90));
    r.removeFromTop(10);

    auto types = r.removeFromTop(28);
    const int bw = types.getWidth() / 5;
    for (auto& b : typeButtons) b.setBounds(types.removeFromLeft(bw).reduced(2, 0));
    r.removeFromTop(6);

    auto res = r.removeFromTop(50);
    confidenceLabel.setBounds(res.removeFromRight(150));
    resultLabel.setBounds(res);
    auto info = r.removeFromTop(20);
    tuningLabel.setBounds(info.removeFromRight(200));
    altLabel.setBounds(info);
    r.removeFromTop(14);

    auto key = r.removeFromTop(36);
    key.removeFromLeft(36);
    fromLabel.setBounds(key.removeFromLeft(56));
    otherWayButton.setBounds(key.removeFromRight(70).reduced(2, 4));
    toLabel.setBounds(key.removeFromRight(150));
    keySlider.setBounds(key);
    r.removeFromTop(6);

    auto toggles = r.removeFromTop(26);
    fixTuningToggle.setBounds(toggles.removeFromLeft(220));
    formantToggle.setBounds(toggles.removeFromLeft(200));
    r.removeFromTop(12);

    auto actions = r.removeFromTop(40);
    previewButton.setBounds(actions.removeFromLeft(110).reduced(2));
    saveButton.setBounds(actions.removeFromLeft(140).reduced(2));
    dragHandle.setBounds(actions.reduced(2));
    statusLabel.setBounds(r.removeFromTop(22));
}

bool KeyDropEditor::isInterestedInFileDrag(const juce::StringArray& files) {
    for (auto& f : files)
        for (auto& ext : kExtensions)
            if (f.endsWithIgnoreCase(ext)) return true;
    return false;
}

void KeyDropEditor::filesDropped(const juce::StringArray& files, int, int) {
    dropZone.setHighlight(false);
    for (auto& f : files)
        for (auto& ext : kExtensions)
            if (f.endsWithIgnoreCase(ext)) { proc.loadFile(juce::File(f)); return; }
}

void KeyDropEditor::browse() {
    chooser = std::make_unique<juce::FileChooser>("Choose a sample", juce::File(), "*.wav;*.aif;*.aiff;*.mp3;*.flac;*.ogg");
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                         [this](const juce::FileChooser& fc) {
                             auto f = fc.getResult();
                             if (f.existsAsFile()) proc.loadFile(f);
                         });
}

void KeyDropEditor::timerCallback() {
    previewButton.setButtonText(proc.isPreviewing() ? juce::String::fromUTF8("\xe2\x96\xa0 Stop")
                                                    : juce::String::fromUTF8("\xe2\x96\xb6 Preview"));
}

void KeyDropEditor::refresh() {
    const auto& a = proc.getAnalysis();
    const bool has = proc.hasSample();
    if (proc.getSample() != shownSample) {
        shownSample = proc.getSample();
        dropZone.setSample(shownSample);
    }

    for (int i = 0; i < 5; ++i) {
        typeButtons[(size_t) i].setEnabled(has);
        typeButtons[(size_t) i].setToggleState(has && a.type == kTypes[i], juce::dontSendNotification);
    }

    if (!has) {
        resultLabel.setText(proc.isAnalysing() ? "..." : "", juce::dontSendNotification);
        confidenceLabel.setText("", juce::dontSendNotification);
        altLabel.setText("", juce::dontSendNotification);
        tuningLabel.setText("", juce::dontSendNotification);
    } else {
        resultLabel.setText(proc.isAnalysing() ? "..." : juce::String(a.label), juce::dontSendNotification);
        const int pct = juce::roundToInt(a.confidence * 100);
        confidenceLabel.setText(proc.isAnalysing() ? "" : juce::String(pct) + "% sure", juce::dontSendNotification);
        confidenceLabel.setColour(juce::Label::textColourId, a.confidence >= 0.7 ? kGood : a.confidence >= 0.4 ? kMid : kBad);
        altLabel.setText(a.alt, juce::dontSendNotification);
        juce::String tuning;
        if (a.midi >= 0) {
            const int c = juce::roundToInt(a.cents);
            tuning = c == 0 ? "In tune" : juce::String(std::abs(c)) + (c > 0 ? " cents sharp" : " cents flat");
            tuning << "  (" << juce::String(a.hz, 1) << " Hz)";
        }
        tuningLabel.setText(tuning, juce::dontSendNotification);
    }

    const int semis = proc.getSemitones();
    keySlider.setValue(semis, juce::dontSendNotification);
    keySlider.setEnabled(has);
    const auto from = juce::String(keydrop::rootName(a));
    fromLabel.setText(from.isEmpty() ? "-" : from, juce::dontSendNotification);
    const auto to = juce::String(keydrop::rootName(a, semis));
    toLabel.setText(juce::String::fromUTF8("\xe2\x86\x92 ") + (to.isEmpty() ? juce::String("-") : to) + "  (" + signedInt(semis) + ")",
                    juce::dontSendNotification);
    otherWayButton.setButtonText(semis == 0 ? "" : "or " + signedInt(semis > 0 ? semis - 12 : semis + 12));
    otherWayButton.setEnabled(has && semis != 0);

    const int c = juce::roundToInt(a.cents);
    fixTuningToggle.setButtonText(a.midi >= 0 && c != 0 ? "Fix tuning (" + signedInt(-c) + juce::String::fromUTF8("\xc2\xa2)") : "Fix tuning");
    fixTuningToggle.setEnabled(has && a.midi >= 0 && c != 0);
    fixTuningToggle.setToggleState(proc.getFixTuning(), juce::dontSendNotification);
    formantToggle.setEnabled(has);
    formantToggle.setToggleState(proc.getPreserveFormants(), juce::dontSendNotification);

    previewButton.setEnabled(has);
    saveButton.setEnabled(has);
    dragHandle.setEnabled(has);
    dragHandle.repaint();

    juce::String st = proc.getStatus();
    if (proc.isAnalysing()) st = "Analysing...";
    else if (proc.isRendering()) st = "Re-keying to " + proc.targetLabel() + "...";
    else if (has && st.isEmpty()) st = "Ready: " + proc.exportName();
    statusLabel.setText(st, juce::dontSendNotification);
}
