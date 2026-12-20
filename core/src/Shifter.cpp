#include <keydrop/Shifter.h>
#include <signalsmith-stretch/signalsmith-stretch.h>
#include <algorithm>

namespace keydrop {
std::vector<std::vector<float>> shift(const std::vector<std::vector<float>>& channels, double sr,
                                      double semitones, bool preserveFormants) {
    if (channels.empty()) return {};
    const int nCh = int(channels.size());
    const int n = int(channels[0].size());
    if (n == 0) return channels;

    signalsmith::stretch::SignalsmithStretch<float> st;
    st.presetDefault(nCh, float(sr));
    st.setTransposeSemitones(float(semitones));
    if (preserveFormants) st.setFormantFactor(1.0f, true);

    const int inL = st.inputLatency(), outL = st.outputLatency();

    // Input padded with inL zeros at the end so processing reaches the last sample.
    std::vector<std::vector<float>> in(nCh, std::vector<float>(size_t(n + 2 * inL), 0.0f));
    for (int c = 0; c < nCh; ++c) std::copy(channels[c].begin(), channels[c].end(), in[c].begin() + inL);
    // in = [inL zeros][audio][inL zeros]; seek over the first inL+inL so processing time == audio start.
    std::vector<float*> seekPtr(nCh), procPtr(nCh);
    for (int c = 0; c < nCh; ++c) { seekPtr[c] = in[c].data(); procPtr[c] = in[c].data() + 2 * inL; }
    st.seek(seekPtr.data(), 2 * inL, 1.0);

    std::vector<std::vector<float>> out(nCh, std::vector<float>(size_t(n + outL), 0.0f));
    std::vector<float*> outPtr(nCh), flushPtr(nCh);
    for (int c = 0; c < nCh; ++c) { outPtr[c] = out[c].data(); flushPtr[c] = out[c].data() + n; }
    st.process(procPtr.data(), n, outPtr.data(), n);
    st.flush(flushPtr.data(), outL);

    for (auto& ch : out) ch.erase(ch.begin(), ch.begin() + outL);
    return out;
}
} // namespace keydrop
