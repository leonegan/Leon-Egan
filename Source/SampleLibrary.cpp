#include "SampleLibrary.h"
#include "BinaryData.h"

SampleLibrary::SampleLibrary()
{
    formats.registerBasicFormats();
    for (auto& h : history) h.fill (-1);
}

const char* SampleLibrary::categoryFolder (Category c)
{
    switch (c)
    {
        case Bed:      return "bed";
        case Cheer:    return "cheer";
        case Shout:    return "shout";
        case Whistle:  return "whistle";
        case Applause: return "applause";
        case ClapHit:  return "clap";
        default:       return "";
    }
}

void SampleLibrary::addFromReader (Category c, juce::AudioFormatReader& reader, const juce::String& name)
{
    const auto len = (int) juce::jmin<juce::int64> (reader.lengthInSamples, (juce::int64) (reader.sampleRate * 90.0));
    if (len < 64) return;

    Sample s;
    s.sampleRate = reader.sampleRate;
    s.name = name;
    s.buffer.setSize (2, len);
    reader.read (&s.buffer, 0, len, 0, true, true);
    if (reader.numChannels == 1)
        s.buffer.copyFrom (1, 0, s.buffer, 0, 0, len);

    // One-shots: common peak. Long crowd beds: common loudness (-20 dB RMS),
    // so the mix logic, not the recording, decides how loud things are.
    if (c == Shout || c == Whistle || c == ClapHit)
    {
        const float peak = s.buffer.getMagnitude (0, len);
        if (peak > 1.0e-4f) s.buffer.applyGain (0.9f / peak);
    }
    else
    {
        const float rms = 0.5f * (s.buffer.getRMSLevel (0, 0, len) + s.buffer.getRMSLevel (1, 0, len));
        if (rms > 1.0e-5f) s.buffer.applyGain (0.1f / rms);
    }

    // Tiny fades so nothing clicks.
    const int f = juce::jmin (256, len / 4);
    s.buffer.applyGainRamp (0, f, 0.0f, 1.0f);
    s.buffer.applyGainRamp (len - f, f, 1.0f, 0.0f);

    samples[(size_t) c].push_back (std::move (s));
}

void SampleLibrary::loadEmbedded()
{
    for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
    {
        const char* resName = BinaryData::namedResourceList[i];
        const juce::String original (BinaryData::getNamedResourceOriginalFilename (resName));
        if (! original.endsWithIgnoreCase (".ogg") && ! original.endsWithIgnoreCase (".wav")
            && ! original.endsWithIgnoreCase (".flac"))
            continue;

        // File names are "<category>__<name>.ogg"
        const auto prefix = original.upToFirstOccurrenceOf ("__", false, false);
        int cat = -1;
        for (int c = 0; c < NumCategories; ++c)
            if (prefix == categoryFolder ((Category) c)) cat = c;
        if (cat < 0) continue;

        int size = 0;
        const char* data = BinaryData::getNamedResource (resName, size);
        auto stream = std::make_unique<juce::MemoryInputStream> (data, (size_t) size, false);
        std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (std::move (stream)));
        if (reader != nullptr)
            addFromReader ((Category) cat, *reader, original);
    }
    makeClapHits();
}

int SampleLibrary::loadFromFolder (const juce::File& folder)
{
    int loaded = 0;
    for (int c = 0; c < NumCategories; ++c)
    {
        auto dir = folder.getChildFile (categoryFolder ((Category) c));
        if (! dir.isDirectory()) continue;
        for (auto& f : dir.findChildFiles (juce::File::findFiles, false, "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3"))
        {
            std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (f));
            if (reader != nullptr)
            {
                addFromReader ((Category) c, *reader, f.getFileName());
                ++loaded;
            }
        }
    }
    return loaded;
}

// Single hand claps, used to build "the crowd claps on the beat".
// A real clap = a few very fast noise bursts through a body resonance.
void SampleLibrary::makeClapHits()
{
    if (count (ClapHit) >= 6) return;
    juce::Random r (1234);
    const double rate = 44100.0;
    for (int v = 0; v < 12; ++v)
    {
        Sample s;
        s.sampleRate = rate;
        s.name = "synth-clap-" + juce::String (v);
        const int len = (int) (0.12 * rate);
        s.buffer.setSize (2, len);
        s.buffer.clear();

        const float centre = 900.0f + 900.0f * r.nextFloat();   // hand size / cupping
        const float q = 1.2f + r.nextFloat();
        // band-pass (RBJ)
        const double w0 = juce::MathConstants<double>::twoPi * centre / rate;
        const double alpha = std::sin (w0) / (2.0 * q);
        const double b0 = alpha, b2 = -alpha, a0 = 1 + alpha, a1 = -2 * std::cos (w0), a2 = 1 - alpha;
        double x1 = 0, x2 = 0, y1 = 0, y2 = 0;

        const int bursts = 2 + r.nextInt (3);
        auto* L = s.buffer.getWritePointer (0);
        for (int i = 0; i < len; ++i)
        {
            const double t = i / rate;
            double env = 0.0;
            for (int b = 0; b < bursts; ++b)
            {
                const double tb = t - b * (0.004 + 0.003 * (v % 3) / 3.0);
                if (tb >= 0) env = std::max (env, std::exp (-tb * (b == bursts - 1 ? 38.0 : 400.0)));
            }
            const double x = (r.nextFloat() * 2.0 - 1.0) * env;
            const double y = (b0 * x + b2 * x2 - a1 * y1 - a2 * y2) / a0;
            x2 = x1; x1 = x; y2 = y1; y1 = y;
            L[i] = (float) (y * 0.6 + x * 0.15);
        }
        s.buffer.copyFrom (1, 0, s.buffer, 0, 0, len);
        const float peak = s.buffer.getMagnitude (0, len);
        if (peak > 0) s.buffer.applyGain (0.9f / peak);
        samples[(size_t) ClapHit].push_back (std::move (s));
    }
}

int SampleLibrary::pick (Category c, juce::Random& rng) const
{
    const int n = count (c);
    if (n == 0) return -1;
    if (n == 1) return 0;

    auto& h = history[(size_t) c];
    const int avoid = juce::jmin (historyLen, n - 1);
    int choice = 0;
    for (int tries = 0; tries < 12; ++tries)
    {
        choice = rng.nextInt (n);
        bool recent = false;
        for (int k = 0; k < avoid; ++k)
        {
            const int idx = (historyPos[(size_t) c] - 1 - k + historyLen) % historyLen;
            if (h[(size_t) idx] == choice) { recent = true; break; }
        }
        if (! recent) break;
    }
    h[(size_t) historyPos[(size_t) c]] = choice;
    historyPos[(size_t) c] = (historyPos[(size_t) c] + 1) % historyLen;
    return choice;
}
