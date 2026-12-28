"""Mittaa aktiivisten kehysten tehosuhteet. Syöte WAV-kansio, esim. FSD50K/CC0."""
from pathlib import Path
import sys
import numpy as np
from scipy.io.wavfile import read


def bands(path):
    sr, samples = read(path)
    if sr < 24000:
        return None
    x = samples.astype(float)
    if x.ndim > 1:
        x = x.mean(axis=1)
    n = round(.04 * sr)
    if x.size < n:
        return None
    frames = np.lib.stride_tricks.sliding_window_view(x, n)[::n // 2]
    power = np.abs(np.fft.rfft(frames * np.hanning(n))) ** 2
    freq = np.fft.rfftfreq(n, 1 / sr)
    p = np.array([power[:, (freq >= lo) & (freq < hi)].sum(axis=1)
                  for lo, hi in [(500, 4000), (4000, 8000), (8000, 12000)]])
    active = p[0] > .01 * p[0].max()
    if not active.any():
        return None
    energy = p[:, active].sum(axis=1)
    return 10 * np.log10(np.maximum(1e-12, energy[1:] / energy[0]))


if __name__ == '__main__':
    for directory in sys.argv[1:]:
        data = [v for f in Path(directory).glob('*.wav') if (v := bands(f)) is not None]
        if data:
            print(directory, len(data), '4–8 ja 8–12 kHz suhteessa 0,5–4 kHz:iin, dB (Q1, mediaani, Q3)')
            print(np.percentile(data, [25, 50, 75], axis=0).round(1))
