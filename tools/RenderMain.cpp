// Offline renderer: runs a WAV through DropCrowd exactly as a DAW would.
// Usage: DropCrowdRender in.wav out.wav [--bpm 128] [--mode auto|manual]
//        [--venue 0-3] [--crowd 0..1] [--original] [--hype 0.65] [--room 0.6] [--crowd-db -6]
//        [--build START END] [--drop TIME]   (manual button presses, seconds)
#include "../Source/PluginProcessor.h"

namespace
{
    struct FakePlayHead : juce::AudioPlayHead
    {
        double bpm = 128.0, seconds = 0.0;
        juce::Optional<PositionInfo> getPosition() const override
        {
            PositionInfo p;
            p.setBpm (bpm);
            p.setIsPlaying (true);
            p.setTimeInSeconds (seconds);
            p.setPpqPosition (seconds * bpm / 60.0);
            return p;
        }
    };

    void setParam (DropCrowdProcessor& p, const char* id, float plainValue)
    {
        auto* param = p.apvts.getParameter (id);
        param->setValueNotifyingHost (param->convertTo0to1 (plainValue));
    }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    juce::StringArray args;
    for (int i = 1; i < argc; ++i) args.add (argv[i]);
    if (args.size() < 2) { std::puts ("usage: DropCrowdRender in.wav out.wav [options]"); return 2; }

    auto opt = [&] (const char* name, double def) {
        const int i = args.indexOf (name);
        return i >= 0 && i + 1 < args.size() ? args[i + 1].getDoubleValue() : def;
    };

    juce::AudioFormatManager fm;
    fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (juce::File::getCurrentWorkingDirectory().getChildFile (args[0])));
    if (! reader) { std::puts ("cannot read input"); return 2; }

    const double sr = reader->sampleRate;
    const int len = (int) reader->lengthInSamples;
    juce::AudioBuffer<float> audio (2, len);
    reader->read (&audio, 0, len, 0, true, true);

    DropCrowdProcessor proc;
    FakePlayHead head;
    head.bpm = opt ("--bpm", 128.0);
    proc.setPlayHead (&head);
    const int block = 512;
    proc.setPlayConfigDetails (2, 2, sr, block);
    proc.prepareToPlay (sr, block);

    const bool manual = args.contains ("--mode") && args[args.indexOf ("--mode") + 1] == "manual";
    setParam (proc, "mode", manual ? 1.0f : 0.0f);
    setParam (proc, "crowd", (float) opt ("--crowd", 0.3));
    setParam (proc, "venue", (float) opt ("--venue", 0));
    setParam (proc, "listen", args.contains ("--original") ? 0.0f : 1.0f);
    setParam (proc, "hype", (float) opt ("--hype", 0.65));
    setParam (proc, "room", (float) opt ("--room", 0.6));
    setParam (proc, "crowdVol", (float) opt ("--crowd-db", -6.0));
    if (args.contains ("--preset"))
        proc.loadPreset (args[args.indexOf ("--preset") + 1]);
    setParam (proc, "trackVol", (float) opt ("--track-db", 0.0));
    setParam (proc, "sens", (float) opt ("--sens", 0.5));
    setParam (proc, "time", (float) opt ("--time", 1));   // 0 = 10 PM, 1 = 1 AM, 2 = 4 AM
    if (args.contains ("--ref"))
    {
        proc.loadReference (juce::File::getCurrentWorkingDirectory().getChildFile (args[args.indexOf ("--ref") + 1]), false);
        if (auto r = proc.getReference())
            std::printf ("reference: %s  loudness %.1f LU  drop %.1f LU  punch %.1f dB\n", r->name.toRawUTF8(),
                         r->analysis.lufs, r->analysis.dropLufs, r->analysis.punch);
        else
            std::printf ("reference did not load\n");
    }
    const double refFrom = opt ("--play-ref-from", -1.0);

    const double buildStart = args.contains ("--build") ? args[args.indexOf ("--build") + 1].getDoubleValue() : -1;
    const double buildEnd   = args.contains ("--build") ? args[args.indexOf ("--build") + 2].getDoubleValue() : -1;
    const double dropAt     = opt ("--drop", -1);

    std::printf ("samples: bed %d, cheer %d, shout %d, whistle %d, applause %d, clap %d\n",
                 proc.getSampleCounts (0), proc.getSampleCounts (1), proc.getSampleCounts (2),
                 proc.getSampleCounts (3), proc.getSampleCounts (4), proc.getSampleCounts (5));

    juce::MidiBuffer midi;
    int lastStatus = -1;
    // Optional: dump the crowd state 30x per second (drives the scene video)
    std::unique_ptr<juce::FileOutputStream> csv;
    if (args.contains ("--state-csv"))
    {
        auto f = juce::File::getCurrentWorkingDirectory().getChildFile (args[args.indexOf ("--state-csv") + 1]);
        f.deleteFile();
        csv = std::make_unique<juce::FileOutputStream> (f);
    }
    double nextFrame = 0.0;
    for (int pos = 0; pos < len; pos += block)
    {
        const int n = juce::jmin (block, len - pos);
        head.seconds = pos / sr;
        if (buildStart >= 0) setParam (proc, "build", (head.seconds >= buildStart && head.seconds < buildEnd) ? 1.0f : 0.0f);
        if (refFrom >= 0) setParam (proc, "source", head.seconds >= refFrom ? 1.0f : 0.0f);
        if (dropAt >= 0) setParam (proc, "drop", (head.seconds >= dropAt && head.seconds < dropAt + 0.2) ? 1.0f : 0.0f);

        juce::AudioBuffer<float> view (audio.getArrayOfWritePointers(), 2, pos, n);
        proc.processBlock (view, midi);

        if (csv != nullptr && head.seconds >= nextFrame)
        {
            nextFrame += 1.0 / 30.0;
            *csv << juce::String (head.seconds, 4) << "," << juce::String (proc.uiBeat.load(), 4) << ","
                 << proc.uiStatus.load() << "," << juce::String (proc.uiIntensity.load(), 4) << ","
                 << juce::String (proc.uiEnergy.load(), 4) << "," << juce::String (proc.uiSinceDrop.load(), 3) << ","
                 << (int) proc.apvts.getRawParameterValue ("venue")->load() << ","
                 << juce::String (proc.apvts.getRawParameterValue ("crowd")->load()
                                  * Venue::timeLook ((int) proc.apvts.getRawParameterValue ("time")->load()).fullness, 3) << ","
                 << juce::String (proc.uiDoor.load(), 3) << ","
                 << (int) proc.apvts.getRawParameterValue ("time")->load() << "\n";
        }
        const int st = proc.uiStatus.load();
        if (st != lastStatus)
        {
            const char* names[] = { "idle", "building", "DROP!", "riding" };
            std::printf ("%7.2fs  %s\n", head.seconds, names[st]);
            lastStatus = st;
        }
    }

    {
        const auto own = proc.getOwnAnalysis();
        if (own.valid)
            std::printf ("your track: loudness %.1f LU  drop %.1f LU  punch %.1f dB  sub %.1f low %.1f mid %.1f high %.1f air %.1f  width %.0f%%  bass width %.0f%%\n",
                         own.lufs, own.dropLufs, own.punch, own.bandDb[0], own.bandDb[1], own.bandDb[2], own.bandDb[3], own.bandDb[4],
                         own.widthPct, own.bassWidthPct);
    }

    // Leave headroom without changing the balance
    const float peak = audio.getMagnitude (0, len);
    if (peak > 0.98f) audio.applyGain (0.98f / peak);

    auto outFile = juce::File::getCurrentWorkingDirectory().getChildFile (args[1]);
    outFile.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> writer (wav.createWriterFor (new juce::FileOutputStream (outFile), sr, 2, 24, {}, 0));
    if (! writer) { std::puts ("cannot write output"); return 2; }
    writer->writeFromAudioSampleBuffer (audio, 0, len);
    std::printf ("wrote %s (peak before trim %.2f)\n", outFile.getFullPathName().toRawUTF8(), peak);
    return 0;
}
