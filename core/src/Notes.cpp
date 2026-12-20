#include <keydrop/Notes.h>
#include <cmath>

namespace keydrop {
static double hzToMidiExact(double hz) { return 69.0 + 12.0 * std::log2(hz / 440.0); }

int freqToMidi(double hz) { return int(std::lround(hzToMidiExact(hz))); }
double centsOff(double hz) { double m = hzToMidiExact(hz); return (m - std::round(m)) * 100.0; }
double midiToFreq(double midi) { return 440.0 * std::pow(2.0, (midi - 69.0) / 12.0); }

std::string noteName(int pc) {
    static const char* names[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
    return names[((pc % 12) + 12) % 12];
}
std::string noteNameWithOctave(int midi) {
    int octave = int(std::floor(midi / 12.0)) - 1;
    return noteName(midi) + std::to_string(octave);
}
} // namespace keydrop
