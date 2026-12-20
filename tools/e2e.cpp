// Headless end-to-end check of the KeyDrop processor + editor.
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "WavExport.h"
#include "TestSignals.h"
#include <keydrop/Notes.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <iostream>

using ts::midiHz;

struct Case { juce::String name; std::vector<float> audio; int semis; juce::String expectLabel, expectAfter; };

static juce::File writeTest(const juce::File& dir, const Case& c) {
    juce::AudioBuffer<float> b(2, (int) c.audio.size());
    for (int ch = 0; ch < 2; ++ch) b.copyFrom(ch, 0, c.audio.data(), (int) c.audio.size());
    auto f = dir.getChildFile(c.name + ".wav");
    keydrop::writeWav24(f, b, 44100);
    return f;
}

class Runner : public juce::Timer {
public:
    Runner(juce::File outDir) : dir(outDir) {
        cases = {
            { "808_G", ts::kick808(120, 49, 1.5, 44100), 5, "G1", "C2" },
            { "Bass_F", ts::saw(midiHz(41), 1.0, 44100), 7, "F2", "C3" },
            { "Kick_F", ts::kick808(160, midiHz(29), 0.4, 44100, 0.02), -5, "F1", "C1" },
            { "Vocal_E", ts::saw(midiHz(64), 1.2, 44100), -4, "E4", "C4" },
            { "Chord_Fmin", ts::chord({ midiHz(53), midiHz(56), midiHz(60) }, 2.0, 44100), 7, "F min", "C min" },
            { "Melody_C", ts::melody({ 60, 62, 64, 65, 67, 69, 71, 72, 67, 64, 60 }, 0.4, 44100), 2, "C major", "D major" },
        };
        startTimer(20);
    }
    int failures = 0;

private:
    void timerCallback() override {
        auto* p = proc.get();
        switch (stage) {
            case 0: {
                if (idx >= cases.size()) { stopTimer(); juce::MessageManager::getInstance()->stopDispatchLoop(); return; }
                proc = std::make_unique<KeyDropProcessor>();
                proc->prepareToPlay(48000, 512);
                editor.reset(proc->createEditor());
                proc->loadFile(writeTest(dir, cases[idx]));
                stage = 1;
                return;
            }
            case 1:
                if (p->isAnalysing() || !p->hasSample()) return;
                before = p->getAnalysis();
                p->setSemitones(cases[idx].semis);
                stage = 2;
                ticks = 0;
                return;
            case 2: {
                if (++ticks < 20 || p->isRendering()) return;
                auto out = p->exportRendered();
                std::unique_ptr<juce::AudioFormatReader> r(fm().createReaderFor(out));
                juce::AudioBuffer<float> b((int) r->numChannels, (int) r->lengthInSamples);
                r->read(&b, 0, b.getNumSamples(), 0, true, true);
                std::vector<float> mono(b.getReadPointer(0), b.getReadPointer(0) + b.getNumSamples());
                auto after = keydrop::analyzeAs(mono, r->sampleRate, before.type);
                const auto& c = cases[idx];
                bool ok = before.label == c.expectLabel.toStdString() && after.label == c.expectAfter.toStdString()
                          && b.getNumSamples() == (int) c.audio.size();
                if (!ok) ++failures;
                std::cout << (ok ? "PASS " : "FAIL ") << c.name << ": " << keydrop::typeName(before.type) << " "
                          << before.label << " (" << juce::roundToInt(before.confidence * 100) << "%)  "
                          << (c.semis > 0 ? "+" : "") << c.semis << " -> " << after.label << "  file "
                          << out.getFileName() << "  len " << b.getNumSamples() << "/" << c.audio.size() << "\n";

                // Preview playback through processBlock.
                p->setPreviewing(true);
                juce::AudioBuffer<float> blk(2, 512);
                juce::MidiBuffer midi;
                float peak = 0;
                for (int i = 0; i < 20; ++i) { p->processBlock(blk, midi); peak = std::max(peak, blk.getMagnitude(0, 512)); }
                if (peak < 0.01f) { ++failures; std::cout << "  FAIL preview silent\n"; }

                editor->setVisible(true);
                auto img = editor->createComponentSnapshot(editor->getLocalBounds(), true, 2.0f);
                juce::PNGImageFormat png;
                auto pf = dir.getChildFile("ui_" + c.name + ".png");
                pf.deleteFile();
                juce::FileOutputStream os(pf);
                png.writeImageToStream(img, os);
                editor.reset();
                proc.reset();
                ++idx;
                stage = 0;
                return;
            }
        }
    }
    juce::AudioFormatManager& fm() { static juce::AudioFormatManager m; if (m.getNumKnownFormats() == 0) m.registerBasicFormats(); return m; }

    juce::File dir;
    std::vector<Case> cases;
    size_t idx = 0;
    int stage = 0, ticks = 0;
    keydrop::Analysis before;
    std::unique_ptr<KeyDropProcessor> proc;
    std::unique_ptr<juce::AudioProcessorEditor> editor;
};

int main(int argc, char** argv) {
    juce::ScopedJuceInitialiser_GUI gui;
    juce::File dir(argc > 1 ? juce::String(argv[1]) : juce::File::getCurrentWorkingDirectory().getFullPathName());
    dir.createDirectory();
    Runner runner(dir);
    juce::MessageManager::getInstance()->runDispatchLoop();
    std::cout << (runner.failures == 0 ? "ALL PASSED" : "FAILURES: " + std::to_string(runner.failures)) << "\n";
    return runner.failures == 0 ? 0 : 1;
}
