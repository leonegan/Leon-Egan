#include <doctest/doctest.h>
#include <keydrop/Chroma.h>
#include <keydrop/Harmony.h>
#include "TestSignals.h"
using namespace keydrop;
using ts::midiHz;

static const double SR = 44100;

static ChordResult chordOf(std::vector<int> midis) {
    std::vector<double> hz;
    for (int m : midis) hz.push_back(midiHz(m));
    auto c = chroma(ts::chord(hz, 1.5, SR), SR);
    return detectChord(c.pcp, c.bassPc);
}

TEST_CASE("chords") {
    CHECK(chordOf({57, 60, 64, 67}).name == "A min7");  // A3 C4 E4 G4
    CHECK(chordOf({48, 52, 55}).name == "C maj");
    CHECK(chordOf({53, 57, 60}).name == "F maj");
    CHECK(chordOf({50, 53, 57}).name == "D min");
    CHECK(chordOf({43, 47, 50, 53}).name == "G 7");
    CHECK(chordOf({48, 52, 55, 59}).name == "C maj7");
    CHECK(chordOf({48, 52, 55}).confidence > 0.6);
}

TEST_CASE("chroma of a sine") {
    auto c = chroma(ts::sine(440, 1.0, SR), SR);
    CHECK(c.pcp[9] == doctest::Approx(1.0));
    CHECK(c.strongBins == 1);
    CHECK(c.bassPc == -1);  // 440 Hz is above the bass range
}

TEST_CASE("key of a C major melody") {
    auto c = chroma(ts::melody({60, 62, 64, 65, 67, 69, 71, 72, 67, 64, 60}, 0.4, SR), SR);
    auto k = detectKey(c.pcp);
    bool ok = k.name == "C major" || (k.name == "A minor" && k.alt == "C major");
    CHECK_MESSAGE(ok, k.name << " / " << k.alt);
}

TEST_CASE("key of an A minor melody") {
    auto c = chroma(ts::melody({57, 60, 64, 57, 59, 60, 62, 64, 57, 64, 57}, 0.4, SR), SR);
    auto k = detectKey(c.pcp);
    bool ok = k.name == "A minor" || (k.name == "C major" && k.alt == "A minor");
    CHECK_MESSAGE(ok, k.name << " / " << k.alt);
}

TEST_CASE("silence") {
    auto c = chroma(std::vector<float>(44100, 0.0f), SR);
    CHECK(c.strongBins == 0);
    CHECK(detectChord(c.pcp).confidence == 0);
    CHECK(detectKey(c.pcp).confidence == 0);
}
