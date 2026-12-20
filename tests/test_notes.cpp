#include <doctest/doctest.h>
#include <keydrop/Notes.h>
using namespace keydrop;

TEST_CASE("note maths") {
    CHECK(freqToMidi(440.0) == 69);
    CHECK(freqToMidi(261.63) == 60);
    CHECK(centsOff(445.0) == doctest::Approx(19.56).epsilon(0.01));
    CHECK(noteNameWithOctave(60) == "C4");
    CHECK(noteNameWithOctave(69) == "A4");
    CHECK(noteName(10) == "Bb");
    CHECK(noteName(-1) == "B");
}
