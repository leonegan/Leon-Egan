#pragma once
#include <juce_audio_formats/juce_audio_formats.h>

namespace keydrop {
// "Vocal Chop.wav" + "C min7" -> "Vocal Chop_Cmin7.wav" (safe for file systems).
juce::String exportFileName(const juce::String& originalName, const juce::String& keyLabel);
// Write 24-bit WAV. Returns false on failure.
bool writeWav24(const juce::File& file, const juce::AudioBuffer<float>& audio, double sampleRate);
// ~/Music/KeyDrop (created if needed).
juce::File exportFolder();
} // namespace keydrop
