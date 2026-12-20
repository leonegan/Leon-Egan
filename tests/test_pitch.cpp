#include <doctest/doctest.h>
#include <keydrop/Notes.h>
#include <keydrop/Pitch.h>
#include <cmath>
#include "TestSignals.h"
using namespace keydrop;

static const double SR = 44100;

TEST_CASE("sine A2") {
    auto r = detectPitch(ts::sine(110, 1.0, SR), SR);
    CHECK(noteNameWithOctave(freqToMidi(r.hz)) == "A2");
    CHECK(std::abs(centsOff(r.hz)) < 5);
    CHECK(r.confidence > 0.8);
}
TEST_CASE("saw bass A1") {
    auto r = detectPitch(ts::saw(55, 1.0, SR), SR);
    CHECK(noteNameWithOctave(freqToMidi(r.hz)) == "A1");
}
TEST_CASE("sine A4 at 48k") {
    auto r = detectPitch(ts::sine(440, 1.0, 48000), 48000);
    CHECK(noteNameWithOctave(freqToMidi(r.hz)) == "A4");
}
TEST_CASE("808 with glide reports the tail") {
    auto r = detectPitch(ts::kick808(120, 49, 0.8, SR), SR, 0.05);
    CHECK(noteNameWithOctave(freqToMidi(r.hz)) == "G1");
}
TEST_CASE("off-tune note reports cents") {
    auto r = detectPitch(ts::sine(ts::midiHz(57) * std::pow(2.0, 18 / 1200.0), 1.0, SR), SR);
    CHECK(freqToMidi(r.hz) == 57);
    CHECK(centsOff(r.hz) == doctest::Approx(18).epsilon(0.2));
}
TEST_CASE("noise has low confidence") {
    auto r = detectPitch(ts::noise(1.0, SR), SR);
    CHECK(r.confidence < 0.3);
}
TEST_CASE("empty and tiny input do not crash") {
    CHECK(detectPitch({}, SR).hz == 0);
    CHECK(detectPitch(ts::sine(440, 0.01, SR), SR).confidence < 0.5);
}
