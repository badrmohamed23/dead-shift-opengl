# Cuts your own music/voice files into the clips the game uses (sounds/my_*.wav).
# Usage: python tools/trim_music.py <folder with the downloaded mp3 files>
# The my_*.wav files are personal copies: they are ignored by git and not submitted.
import sys, glob, os
import numpy as np
import soundfile as sf

folder = sys.argv[1]

#   output          part of the file name        start   end (seconds, None = to the end)  loudness
CLIPS = [
    ("my_tul8te",   "lyt_lyalyna",               159.0,  171.0, 0.20),   # Layalina from 2:39
    ("my_walkman",  "Elshab7",                    61.0,  73.0, 0.18),   # from 1:01
    ("my_surprise", "Best of Doakes",              0.0,    2.5, 0.20),
    ("my_tonight",  "Tonight's The Night",        13.0,   24.0, 0.16),
    ("my_theme",    "Dexter Main Title",           0.0,   None, 0.10),   # background music
    ("my_horror",   "24 Blood Theme",              0.0,   None, 0.16),   # horror mode
]

for name, part, start, end, loudness in CLIPS:
    found = [f for f in glob.glob(os.path.join(folder, "*.mp3")) if part in os.path.basename(f)]
    if not found:
        print("missing:", part)
        continue
    audio, rate = sf.read(found[0], dtype="float32", always_2d=True)
    audio = audio[int(start * rate): None if end is None else int(end * rate)].copy()
    level = np.sqrt(np.mean(audio ** 2)) + 1e-9
    audio *= min(loudness / level, 0.98 / (np.abs(audio).max() + 1e-9))   # even volume, no clipping
    fade_in, fade_out = int(0.03 * rate), int(min(0.6, len(audio) / rate / 4) * rate)
    audio[:fade_in] *= np.linspace(0, 1, fade_in)[:, None]
    audio[-fade_out:] *= np.linspace(1, 0, fade_out)[:, None]
    sf.write(f"sounds/{name}.wav", audio, rate, subtype="PCM_16")
    print(f"{name}: {len(audio) / rate:.1f} s")
