#include "WavExport.h"

namespace keydrop {
juce::String exportFileName(const juce::String& originalName, const juce::String& keyLabel) {
    auto base = juce::File::createLegalFileName(juce::File(originalName).getFileNameWithoutExtension());
    if (base.isEmpty()) base = "Sample";
    auto key = juce::File::createLegalFileName(keyLabel.removeCharacters(" "));
    return key.isEmpty() ? base + ".wav" : base + "_" + key + ".wav";
}

bool writeWav24(const juce::File& file, const juce::AudioBuffer<float>& audio, double sampleRate) {
    file.getParentDirectory().createDirectory();
    file.deleteFile();
    std::unique_ptr<juce::OutputStream> stream(file.createOutputStream());
    if (stream == nullptr) return false;
    juce::WavAudioFormat wav;
    auto writer = wav.createWriterFor(stream.get(), sampleRate, (unsigned) audio.getNumChannels(), 24, {}, 0);
    if (writer == nullptr) return false;
    stream.release();  // writer owns it now
    std::unique_ptr<juce::AudioFormatWriter> w(writer);
    return w->writeFromAudioSampleBuffer(audio, 0, audio.getNumSamples());
}

juce::File exportFolder() {
    auto dir = juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("KeyDrop");
    dir.createDirectory();
    return dir;
}
} // namespace keydrop
