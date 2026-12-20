#include <doctest/doctest.h>
#include <keydrop/Analyzer.h>
#include "TestSignals.h"
using namespace keydrop;
using ts::midiHz;

static const double SR = 44100;

TEST_CASE("808 bass") {
    auto a = analyze(ts::kick808(120, 49, 1.5, SR), SR);
    CHECK(typeName(a.type) == "Bass");
    CHECK(a.label == "G1");
}
TEST_CASE("saw bass") {
    auto a = analyze(ts::saw(midiHz(41), 1.0, SR), SR);  // F2
    CHECK(typeName(a.type) == "Bass");
    CHECK(a.label == "F2");
    CHECK(a.confidence > 0.7);
}
TEST_CASE("tonal kick") {
    auto a = analyze(ts::kick808(160, midiHz(29), 0.4, SR, 0.02), SR);  // F1 tail
    CHECK(typeName(a.type) == "Kick");
    CHECK(a.label == "F1");
}
TEST_CASE("noisy kick has no clear pitch") {
    auto a = analyze(ts::clickKick(SR), SR);
    CHECK(a.confidence < 0.3);
}
TEST_CASE("vocal-like note") {
    auto a = analyze(ts::saw(midiHz(64), 1.0, SR), SR);  // E4
    CHECK(typeName(a.type) == "Note");
    CHECK(a.label == "E4");
}
TEST_CASE("chord") {
    auto a = analyze(ts::chord({midiHz(53), midiHz(56), midiHz(60)}, 2.0, SR), SR);  // F Ab C
    CHECK(typeName(a.type) == "Chord");
    CHECK(a.label == "F min");
    CHECK(a.alt.find("Key:") == 0);
}
TEST_CASE("melody loop") {
    auto a = analyze(ts::melody({60, 62, 64, 65, 67, 69, 71, 72, 67, 64, 60}, 0.4, SR), SR);
    CHECK(typeName(a.type) == "Loop");
    CHECK((a.label == "C major" || a.label == "A minor"));
}
TEST_CASE("forced type") {
    auto a = analyzeAs(ts::chord({midiHz(57), midiHz(60), midiHz(64)}, 2.0, SR), SR, SampleType::Loop);
    CHECK(typeName(a.type) == "Loop");
    CHECK((a.label.find("minor") != std::string::npos || a.label.find("major") != std::string::npos));
}
TEST_CASE("silence and tiny input") {
    auto s = analyze(std::vector<float>(44100, 0.0f), SR);
    CHECK(s.type == SampleType::Unpitched);
    CHECK(s.confidence == 0);
    auto t = analyze(ts::sine(440, 0.02, SR), SR);
    CHECK(t.confidence <= 0.5);
    CHECK(analyze({}, SR).type == SampleType::Unpitched);
}
TEST_CASE("transposed labels") {
    Analysis n; n.type = SampleType::Bass; n.pitchClass = 5; n.midi = 29; n.label = "F1";
    CHECK(transposedLabel(n, 7) == "C2");
    CHECK(transposedLabel(n, -5) == "C1");
    CHECK(rootName(n, 7) == "C");
    Analysis c; c.type = SampleType::Chord; c.pitchClass = 9; c.quality = "min7"; c.label = "A min7";
    CHECK(transposedLabel(c, 3) == "C min7");
    Analysis k; k.type = SampleType::Loop; k.pitchClass = 5; k.quality = "minor"; k.label = "F minor";
    CHECK(transposedLabel(k, -5) == "C minor");
}
