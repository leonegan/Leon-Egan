#pragma once
#include <string>

namespace keydrop {
int freqToMidi(double hz);                 // nearest MIDI note
double centsOff(double hz);                // -50..+50 vs nearest note
double midiToFreq(double midi);
std::string noteName(int pitchClass);      // 0 = C
std::string noteNameWithOctave(int midi);  // 60 = C4
} // namespace keydrop
