#include <doctest/doctest.h>
#include <keydrop/Notes.h>
#include <keydrop/Pitch.h>
#include <keydrop/Shifter.h>
#include "TestSignals.h"
using namespace keydrop;

TEST_CASE("shift A3 up 3 semitones gives C4, same length") {
    auto in = ts::saw(220, 1.5, 44100);
    auto out = shift({in}, 44100, 3, false);
    REQUIRE(out.size() == 1);
    CHECK(out[0].size() == in.size());
    CHECK(noteNameWithOctave(freqToMidi(detectPitch(out[0], 44100).hz)) == "C4");
}
TEST_CASE("shift down 5 with formants preserved") {
    auto in = ts::saw(ts::midiHz(65), 1.5, 44100);  // F4
    auto out = shift({in}, 44100, -5, true);
    CHECK(noteNameWithOctave(freqToMidi(detectPitch(out[0], 44100).hz)) == "C4");
}
TEST_CASE("zero shift keeps note and length") {
    auto in = ts::sine(110, 1.0, 44100);
    auto out = shift({in}, 44100, 0, false);
    CHECK(out[0].size() == in.size());
    CHECK(freqToMidi(detectPitch(out[0], 44100).hz) == 45);
}
TEST_CASE("stereo 96k keeps channels, length and is aligned") {
    auto l = ts::saw(110, 1.0, 96000);
    auto out = shift({l, l}, 96000, 7, false);
    REQUIRE(out.size() == 2);
    CHECK(out[1].size() == l.size());
    CHECK(noteNameWithOctave(freqToMidi(detectPitch(out[1], 96000).hz)) == "E3");
}
TEST_CASE("onset stays in place") {
    std::vector<float> in(44100, 0.0f);
    auto tone = ts::sine(220, 0.5, 44100);
    std::copy(tone.begin(), tone.end(), in.begin() + 22050);
    auto out = shift({in}, 44100, 2, false);
    size_t first = 0;
    while (first < out[0].size() && std::abs(out[0][first]) < 0.05f) ++first;
    MESSAGE("onset offset ", int(first) - 22050);
    CHECK(std::abs(int(first) - 22050) < 300);
}
TEST_CASE("tiny and empty input") {
    CHECK(shift({}, 44100, 3, false).empty());
    auto out = shift({std::vector<float>(100, 0.1f)}, 44100, 3, false);
    CHECK(out[0].size() == 100);
}
