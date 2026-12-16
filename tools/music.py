import itertools

import numpy as np
import scipy.signal as s

y = np.fromfile("build/track.raw", np.float32)
if len(y) < 299 * 16000:
    raise SystemExit("Expected the full-length source (at least 299 s).")
print("duration (s)", len(y) / 16000)
# STFT with 10 ms hop. Sum positive changes in log magnitude for onsets.
x = np.lib.stride_tricks.sliding_window_view(y, 1024)[::160]
a = abs(np.fft.rfft(x * np.hanning(1024).astype("f"), axis=1))
bands = np.array([0, 5, 13, 26, 60, 100, 200, 360, 512])
power = np.column_stack([np.sqrt((a[:, p:q] ** 2).mean(1)) for p, q in itertools.pairwise(bands)])
onset = np.maximum(0, np.diff(np.log1p(a * 3), axis=0)).mean(1)
print("segment start (s) / most common lags (10 ms)")
for sec in [0, 30, 60, 90, 120, 150, 180, 210, 240, 270]:
    v = onset[sec * 100 : sec * 100 + 3000]
    corr = s.correlate(v, v)[len(v) - 1 :]
    peaks = s.find_peaks(corr)[0]
    peaks = peaks[(peaks > 25) & (peaks < 400)]
    print(sec, peaks[np.argsort(corr[peaks])[::-1][:8]])
p = power[:29900].reshape(-1, 100, 8).mean(1)
p = (p / np.quantile(p, 0.96, axis=0) * 8).astype(int).clip(0, 9)
for i in range(0, 299, 10):
    print(f"{i:03}", " ".join("".join(" .:-=+*#%@"[n] for n in pp) for pp in p[i : i + 10]))
b = power[:, 0]
b = b - s.medfilt(b, 71)
pk = s.find_peaks(b, distance=28, prominence=np.quantile(b, 0.96))[0]
print(np.round((pk) / 100 + 0.03, 2))
np.save("build/pulse", np.maximum(0, power[:, 0]).astype("f"))
