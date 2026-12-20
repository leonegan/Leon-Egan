"""Generate a simple 128 BPM EDM-style test song with a clear build-up and drop.

Structure (bars of 4 beats @128 BPM, 1 bar = 1.875 s):
  0-8   intro groove (kick + bass + hats)
  8-16  breakdown (pads, no bass)
  16-24 build (riser noise + snare roll speeding up, no bass)
  24-40 DROP (kick + sub + saw lead)
  40-44 short breakdown
  44-48 mini build
  48-56 second drop
Usage: python make_test_song.py out.wav
"""
import sys
import numpy as np
import soundfile as sf

SR = 44100
BPM = 128
BEAT = 60 / BPM
BAR = BEAT * 4
rng = np.random.default_rng(7)


def t_of(n):
    return np.arange(n) / SR


def kick():
    n = int(0.35 * SR)
    t = t_of(n)
    f = 45 + 110 * np.exp(-t * 30)
    ph = 2 * np.pi * np.cumsum(f) / SR
    return np.sin(ph) * np.exp(-t * 7) * 0.9


def snare():
    n = int(0.18 * SR)
    t = t_of(n)
    noise = rng.standard_normal(n)
    return (noise * 0.5 + np.sin(2 * np.pi * 190 * t) * 0.4) * np.exp(-t * 22) * 0.5


def hat():
    n = int(0.05 * SR)
    noise = rng.standard_normal(n)
    noise = np.diff(noise, prepend=0)
    return noise * np.exp(-t_of(n) * 80) * 0.12


def saw(freq, n):
    t = t_of(n)
    out = np.zeros(n)
    for det in (-0.12, 0, 0.12):
        f = freq * 2 ** (det / 12)
        out += 2 * ((t * f) % 1.0) - 1
    return out / 3


def lowpass(x, fc):
    a = np.exp(-2 * np.pi * fc / SR)
    from scipy.signal import lfilter
    return lfilter([1 - a], [1, -a], x)


def place(buf, sample, t0, gain=1.0):
    i = int(t0 * SR)
    j = min(len(buf), i + len(sample))
    if i < len(buf):
        buf[i:j] += sample[: j - i] * gain


def main(path):
    total_bars = 56
    n = int(total_bars * BAR * SR) + SR
    mix = np.zeros(n)
    K, S, H = kick(), snare(), hat()
    roots = [55.0, 43.65, 49.0, 41.2]  # A1 F1 G1 E1

    def groove(b0, b1, lead=False, sub=True):
        for b in range(b0, b1):
            for beat in range(4):
                tb = b * BAR + beat * BEAT
                place(mix, K, tb)
                place(mix, H, tb + BEAT / 2)
                if beat in (1, 3):
                    place(mix, S, tb, 0.8)
            root = roots[(b // 2) % 4]
            if sub:
                for beat in range(4):
                    tb = b * BAR + beat * BEAT + BEAT / 2
                    nn = int(BEAT / 2 * SR)
                    s = np.sin(2 * np.pi * root * t_of(nn)) * np.minimum(1, t_of(nn) * 40) * 0.55
                    place(mix, s, tb)
            if lead:
                nn = int(BAR * SR)
                ld = lowpass(saw(root * 8, nn), 3000) * 0.22
                gate = (np.floor(t_of(nn) / (BEAT / 4)) % 4 != 3).astype(float)
                place(mix, ld * gate, b * BAR)

    def pads(b0, b1, gain=0.18):
        nn = int((b1 - b0) * BAR * SR)
        chord = sum(saw(f, nn) for f in (220, 261.6, 329.6))
        place(mix, lowpass(chord, 900) * gain, b0 * BAR)

    def build(b0, b1):
        dur = (b1 - b0) * BAR
        nn = int(dur * SR)
        t = t_of(nn)
        prog = t / dur
        noise = rng.standard_normal(nn)
        # riser: noise high-passed-ish, getting louder
        hp = noise - lowpass(noise, 3000)
        riser = hp * (0.02 + 0.35 * prog ** 2)
        place(mix, riser, b0 * BAR)
        pads(b0, b1, 0.12)
        # snare roll: 1/4 -> 1/8 -> 1/16 -> 1/32
        tb = b0 * BAR
        while tb < b1 * BAR - 1e-6:
            p = (tb - b0 * BAR) / dur
            step = BEAT if p < 0.25 else BEAT / 2 if p < 0.5 else BEAT / 4 if p < 0.75 else BEAT / 8
            place(mix, S, tb, 0.3 + 0.6 * p)
            tb += step

    groove(0, 8, lead=False)
    pads(8, 16)
    build(16, 24)
    groove(24, 40, lead=True)
    pads(40, 44)
    build(44, 48)
    groove(48, 56, lead=True)

    mix = mix / np.max(np.abs(mix)) * 0.8
    stereo = np.stack([mix, mix], axis=1)
    sf.write(path, stereo.astype(np.float32), SR, subtype="PCM_16")
    print(f"wrote {path}: {len(mix)/SR:.1f}s, drops at {24*BAR:.2f}s and {48*BAR:.2f}s")


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else "test_song.wav")
