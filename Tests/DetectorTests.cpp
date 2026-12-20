// Detector tests. No JUCE needed. Usage: DetectorTests <test_song.wav>
// Expects the song from tools/make_test_song.py: drops at 45.0 s and 90.0 s,
// builds 30-45 s and 82.5-90 s.
#include "../Source/DropDetector.h"
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <vector>
#include <string>

static bool readWav16 (const char* path, std::vector<float>& L, std::vector<float>& R, int& sr)
{
    FILE* f = std::fopen (path, "rb");
    if (! f) return false;
    char id[4]; uint32_t sz;
    std::fread (id, 1, 4, f); std::fread (&sz, 4, 1, f); std::fread (id, 1, 4, f);
    int ch = 0, bits = 0;
    while (std::fread (id, 1, 4, f) == 4 && std::fread (&sz, 4, 1, f) == 1)
    {
        if (std::memcmp (id, "fmt ", 4) == 0)
        {
            std::vector<uint8_t> b (sz); std::fread (b.data(), 1, sz, f);
            ch = b[2] | (b[3] << 8);
            sr = (int) (b[4] | (b[5] << 8) | (b[6] << 16) | ((uint32_t) b[7] << 24));
            bits = b[14] | (b[15] << 8);
        }
        else if (std::memcmp (id, "data", 4) == 0)
        {
            if (bits != 16) { std::fclose (f); return false; }
            std::vector<int16_t> d (sz / 2); std::fread (d.data(), 2, d.size(), f);
            size_t frames = d.size() / (size_t) ch;
            L.resize (frames); R.resize (frames);
            for (size_t i = 0; i < frames; ++i)
            {
                L[i] = d[i * ch] / 32768.0f;
                R[i] = d[i * ch + (ch > 1 ? 1 : 0)] / 32768.0f;
            }
            break;
        }
        else std::fseek (f, sz, SEEK_CUR);
    }
    std::fclose (f);
    return ! L.empty();
}

static int failures = 0;
static void check (bool ok, const std::string& what)
{
    std::printf ("%s  %s\n", ok ? "PASS" : "FAIL", what.c_str());
    if (! ok) ++failures;
}

int main (int argc, char** argv)
{
    if (argc < 2) { std::printf ("usage: DetectorTests song.wav\n"); return 2; }
    std::vector<float> L, R; int sr = 0;
    if (! readWav16 (argv[1], L, R, sr)) { std::printf ("could not read %s\n", argv[1]); return 2; }

    for (float sens : { 0.3f, 0.5f, 0.8f })
    {
        DropDetector d;
        d.prepare (sr);
        d.setTempo (128.0);
        d.setSensitivity (sens);
        std::vector<double> drops;
        double maxBuildInBuild = 0, maxBuildInGroove = 0;
        const int block = 512;
        for (size_t i = 0; i < L.size(); i += block)
        {
            int n = (int) std::min<size_t> (block, L.size() - i);
            if (d.process (&L[i], &R[i], n)) drops.push_back ((double) i / sr);
            double t = (double) i / sr;
            if (t > 40 && t < 45) maxBuildInBuild = std::max (maxBuildInBuild, (double) d.getBuildEnergy());
            if (t > 5 && t < 14) maxBuildInGroove = std::max (maxBuildInGroove, (double) d.getBuildEnergy());
        }
        std::string tag = " [sens " + std::to_string (sens).substr (0, 3) + "]";
        std::string list;
        for (double t : drops) list += std::to_string (t).substr (0, 5) + "s ";
        std::printf ("drops found:%s %s\n", tag.c_str(), list.c_str());
        std::printf ("build energy: in build %.2f, in groove %.2f\n", maxBuildInBuild, maxBuildInGroove);

        check (drops.size() == 2, "exactly two drops" + tag);
        if (drops.size() >= 1) check (drops[0] >= 45.0 && drops[0] < 45.4, "first drop within 400 ms" + tag);
        if (drops.size() >= 2) check (drops[1] >= 90.0 && drops[1] < 90.4, "second drop within 400 ms" + tag);
        check (maxBuildInBuild > 0.5, "crowd rises during build" + tag);
        check (maxBuildInGroove < 0.05, "no build in normal groove" + tag);
    }

    // Steady loop only (no breaks): must never fire.
    {
        DropDetector d; d.prepare (sr); d.setSensitivity (1.0f);
        int count = 0;
        const size_t end = (size_t) (15.0 * sr);   // first 8 bars = groove only
        for (int rep = 0; rep < 4; ++rep)
            for (size_t i = (size_t) (0.5 * sr); i + 512 < end; i += 512)
                if (d.process (&L[i], &R[i], 512)) ++count;
        check (count == 0, "no false drops in a looping groove (max sensitivity)");
    }

    std::printf (failures == 0 ? "\nALL TESTS PASSED\n" : "\n%d TEST(S) FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
