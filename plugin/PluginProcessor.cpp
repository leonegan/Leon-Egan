#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "WavExport.h"
#include <keydrop/Shifter.h>

namespace {
std::shared_ptr<LoadedSample> readSample(juce::AudioFormatManager& formats, const juce::File& f, juce::String& error) {
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(f));
    if (reader == nullptr) { error = "Can't read this file type"; return nullptr; }
    if (reader->sampleRate <= 0 || reader->lengthInSamples <= 0) { error = "This file is empty"; return nullptr; }

    auto s = std::make_shared<LoadedSample>();
    s->file = f;
    s->sampleRate = reader->sampleRate;
    auto maxLen = (juce::int64) (KeyDropProcessor::kMaxSeconds * reader->sampleRate);
    auto len = (int) std::min(reader->lengthInSamples, maxLen);
    s->truncated = reader->lengthInSamples > maxLen;
    int chans = (int) juce::jlimit(1u, 2u, reader->numChannels);
    s->audio.setSize(chans, len);
    reader->read(&s->audio, 0, len, 0, true, chans > 1);

    s->mono.assign((size_t) len, 0.0f);
    for (int c = 0; c < chans; ++c) {
        auto* d = s->audio.getReadPointer(c);
        for (int i = 0; i < len; ++i) s->mono[(size_t) i] += d[i] / (float) chans;
    }
    return s;
}

std::shared_ptr<juce::AudioBuffer<float>> renderShift(const LoadedSample& s, double semis, bool formants) {
    auto out = std::make_shared<juce::AudioBuffer<float>>(s.audio.getNumChannels(), s.audio.getNumSamples());
    if (std::abs(semis) < 1e-6) {
        out->makeCopyOf(s.audio);
        return out;
    }
    std::vector<std::vector<float>> in((size_t) s.audio.getNumChannels());
    for (int c = 0; c < s.audio.getNumChannels(); ++c)
        in[(size_t) c].assign(s.audio.getReadPointer(c), s.audio.getReadPointer(c) + s.audio.getNumSamples());
    auto shifted = keydrop::shift(in, s.sampleRate, semis, formants);
    for (int c = 0; c < out->getNumChannels(); ++c)
        out->copyFrom(c, 0, shifted[(size_t) c].data(), out->getNumSamples());
    return out;
}
} // namespace

KeyDropProcessor::KeyDropProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)) {
    formats.registerBasicFormats();
}

KeyDropProcessor::~KeyDropProcessor() {
    stopTimer();
    pool.removeAllJobs(true, 10000);
}

// ---------------------------------------------------------------- loading + analysis
void KeyDropProcessor::loadFile(const juce::File& f) {
    typeOverride.reset();
    semitones = 0;
    fixTuning = false;
    setPreviewing(false);
    const int gen = ++analysisGeneration;
    analysing = true;
    status = "Analysing " + f.getFileName() + "...";
    sendChangeMessage();

    juce::WeakReference<KeyDropProcessor> safe(this);
    pool.addJob([safe, gen, f, fm = &formats] {
        juce::String error;
        auto s = readSample(*fm, f, error);
        keydrop::Analysis a;
        if (s != nullptr) a = keydrop::analyze(s->mono, s->sampleRate);
        juce::MessageManager::callAsync([safe, gen, s, a, error] {
            auto* p = safe.get();
            if (p == nullptr || gen != p->analysisGeneration) return;
            p->analysing = false;
            if (s == nullptr) { p->status = error; p->sendChangeMessage(); return; }
            p->sample = s;
            p->analysis = a;
            p->preserveFormants = a.type == keydrop::SampleType::Note;
            p->status = s->truncated ? "Long file: using the first 60 seconds" : "";
            p->setPlaybackBuffer(renderShift(*s, 0, false));
            p->sendChangeMessage();
        });
    });
}

void KeyDropProcessor::startAnalysis(std::optional<keydrop::SampleType> forced) {
    if (sample == nullptr) return;
    const int gen = ++analysisGeneration;
    analysing = true;
    sendChangeMessage();
    juce::WeakReference<KeyDropProcessor> safe(this);
    auto s = sample;
    pool.addJob([safe, gen, s, forced] {
        auto a = forced ? keydrop::analyzeAs(s->mono, s->sampleRate, *forced) : keydrop::analyze(s->mono, s->sampleRate);
        juce::MessageManager::callAsync([safe, gen, a] {
            auto* p = safe.get();
            if (p == nullptr || gen != p->analysisGeneration) return;
            p->analysing = false;
            p->analysis = a;
            p->scheduleRender();  // cents for "fix tuning" may have changed
            p->sendChangeMessage();
        });
    });
}

void KeyDropProcessor::setTypeOverride(keydrop::SampleType t) {
    typeOverride = t;
    startAnalysis(t);
}

// ---------------------------------------------------------------- re-keying
void KeyDropProcessor::setSemitones(int s) {
    s = juce::jlimit(-12, 12, s);
    if (s == semitones) return;
    semitones = s;
    scheduleRender();
    sendChangeMessage();
}
void KeyDropProcessor::setFixTuning(bool on) { fixTuning = on; scheduleRender(); sendChangeMessage(); }
void KeyDropProcessor::setPreserveFormants(bool on) { preserveFormants = on; scheduleRender(); sendChangeMessage(); }

double KeyDropProcessor::totalShiftSemitones() const {
    double cents = (fixTuning && analysis.midi >= 0) ? analysis.cents : 0.0;
    return semitones - cents / 100.0;
}

juce::String KeyDropProcessor::targetLabel() const {
    if (analysis.pitchClass < 0)
        return semitones == 0 ? juce::String() : (semitones > 0 ? "+" : "") + juce::String(semitones) + "st";
    return keydrop::transposedLabel(analysis, semitones);
}

juce::String KeyDropProcessor::exportName() const {
    return keydrop::exportFileName(sample ? sample->file.getFileName() : "Sample", targetLabel());
}

void KeyDropProcessor::scheduleRender() {
    if (sample == nullptr) return;
    renderPending = true;
    startTimer(250);
}

void KeyDropProcessor::timerCallback() {
    stopTimer();
    startRender();
}

void KeyDropProcessor::startRender() {
    if (sample == nullptr || !renderPending) return;
    if (renderRunning) return;  // picked up when the current render finishes
    renderPending = false;
    renderRunning = true;
    const int gen = ++renderGeneration;
    juce::WeakReference<KeyDropProcessor> safe(this);
    auto s = sample;
    double semis = totalShiftSemitones();
    bool formants = preserveFormants;
    sendChangeMessage();
    pool.addJob([safe, gen, s, semis, formants] {
        auto out = renderShift(*s, semis, formants);
        juce::MessageManager::callAsync([safe, gen, out] {
            auto* p = safe.get();
            if (p == nullptr) return;
            p->renderRunning = false;
            if (gen == p->renderGeneration && !p->renderPending) p->setPlaybackBuffer(out);
            if (p->renderPending) p->startRender();
            p->sendChangeMessage();
        });
    });
}

std::shared_ptr<juce::AudioBuffer<float>> KeyDropProcessor::renderSync() const {
    return renderShift(*sample, totalShiftSemitones(), preserveFormants);
}

void KeyDropProcessor::setPlaybackBuffer(std::shared_ptr<juce::AudioBuffer<float>> b) {
    const juce::SpinLock::ScopedLockType lock(playbackLock);
    playback = std::move(b);
    playbackSampleRate = sample ? sample->sampleRate : 44100.0;
}

juce::File KeyDropProcessor::exportRendered() {
    if (sample == nullptr) return {};
    std::shared_ptr<juce::AudioBuffer<float>> buf;
    if (isRendering()) {
        buf = renderSync();
    } else {
        const juce::SpinLock::ScopedLockType lock(playbackLock);
        buf = playback;
    }
    if (buf == nullptr) buf = renderSync();
    auto file = keydrop::exportFolder().getChildFile(exportName());
    if (!keydrop::writeWav24(file, *buf, sample->sampleRate)) return {};
    return file;
}

void KeyDropProcessor::setPreviewing(bool on) {
    if (on) restartRequested = true;
    previewing = on;
    sendChangeMessage();
}

// ---------------------------------------------------------------- audio
void KeyDropProcessor::prepareToPlay(double sr, int) { hostSampleRate = sr > 0 ? sr : 44100.0; }

bool KeyDropProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void KeyDropProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) {
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    for (const auto m : midi)
        if (m.getMessage().isNoteOn()) { restartRequested = true; previewing = true; }

    if (!previewing.load()) return;
    const juce::SpinLock::ScopedTryLockType lock(playbackLock);
    if (!lock.isLocked() || playback == nullptr || playback->getNumSamples() < 2) return;
    if (restartRequested.exchange(false)) playPos = 0;

    const auto& src = *playback;
    const int n = src.getNumSamples();
    const double ratio = playbackSampleRate / hostSampleRate;
    for (int i = 0; i < buffer.getNumSamples(); ++i) {
        if (playPos >= n - 1) { previewing = false; break; }
        const int idx = (int) playPos;
        const float frac = (float) (playPos - idx);
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch) {
            const float* d = src.getReadPointer(juce::jmin(ch, src.getNumChannels() - 1));
            buffer.setSample(ch, i, d[idx] + frac * (d[idx + 1] - d[idx]));
        }
        playPos += ratio;
    }
}

// ---------------------------------------------------------------- state
void KeyDropProcessor::getStateInformation(juce::MemoryBlock& dest) {
    juce::XmlElement xml("KeyDrop");
    xml.setAttribute("file", sample ? sample->file.getFullPathName() : juce::String());
    xml.setAttribute("semitones", semitones);
    xml.setAttribute("fixTuning", fixTuning);
    xml.setAttribute("formants", preserveFormants);
    xml.setAttribute("type", typeOverride ? (int) *typeOverride : -1);
    copyXmlToBinary(xml, dest);
}

void KeyDropProcessor::setStateInformation(const void* data, int size) {
    auto xml = getXmlFromBinary(data, size);
    if (xml == nullptr || !xml->hasTagName("KeyDrop")) return;
    juce::File f(xml->getStringAttribute("file"));
    const int semis = xml->getIntAttribute("semitones", 0);
    const bool fix = xml->getBoolAttribute("fixTuning", false);
    const bool formants = xml->getBoolAttribute("formants", false);
    const int type = xml->getIntAttribute("type", -1);
    if (!f.existsAsFile()) return;

    // Load synchronously-ish: reuse loadFile, then apply saved settings once it lands.
    juce::WeakReference<KeyDropProcessor> safe(this);
    juce::MessageManager::callAsync([safe, f, semis, fix, formants, type] {
        auto* p = safe.get();
        if (p == nullptr) return;
        p->loadFile(f);
        // Settings applied after analysis: poll briefly via a one-shot listener.
        auto tries = std::make_shared<int>(0);
        auto fn = std::make_shared<std::function<void()>>();
        *fn = [safe, semis, fix, formants, type, tries, fn] {
            auto* q = safe.get();
            if (q == nullptr) return;
            if (q->isAnalysing() && ++*tries < 600) { juce::Timer::callAfterDelay(50, *fn); return; }
            if (type >= 0) q->setTypeOverride((keydrop::SampleType) type);
            q->preserveFormants = formants;
            q->fixTuning = fix;
            q->semitones = semis;
            q->scheduleRender();
            q->sendChangeMessage();
            *fn = nullptr;  // break the self-reference
        };
        juce::Timer::callAfterDelay(50, *fn);
    });
}

juce::AudioProcessorEditor* KeyDropProcessor::createEditor() { return new KeyDropEditor(*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new KeyDropProcessor(); }
