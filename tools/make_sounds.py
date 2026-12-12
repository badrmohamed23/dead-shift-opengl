# Generates all of the game's sound effects as .wav files (nothing is downloaded).
# Usage: python make_sounds.py <output folder>
#
# Every sound is built from a few basic pieces: filtered noise, sine waves,
# envelopes (fade in / fade out) and a simple reverb.
import sys
import wave
import numpy as np
from scipy.signal import butter, sosfilt, fftconvolve

RATE = 44100
out = sys.argv[1]
rng = np.random.default_rng(3)


# ---------------------------------------------------------------- helpers
def save(name, samples, peak=0.8):
    samples = samples / (np.max(np.abs(samples)) + 1e-9) * peak   # normalise loudness
    fade = min(len(samples), 300)                                  # tiny fade so it never clicks
    samples[-fade:] *= np.linspace(1, 0, fade)
    with wave.open(f"{out}/{name}.wav", "wb") as f:
        f.setnchannels(1)
        f.setsampwidth(2)
        f.setframerate(RATE)
        f.writeframes((samples * 32000).astype(np.int16).tobytes())

def time(seconds):
    return np.arange(int(RATE * seconds)) / RATE

def noise(seconds):
    return rng.uniform(-1, 1, int(RATE * seconds))

def lowpass(x, freq, order=2):
    return sosfilt(butter(order, freq, "low", fs=RATE, output="sos"), x)

def highpass(x, freq, order=2):
    return sosfilt(butter(order, freq, "high", fs=RATE, output="sos"), x)

def bandpass(x, low, high, order=2):
    return sosfilt(butter(order, [low, high], "band", fs=RATE, output="sos"), x)

def decay(t, speed):
    return np.exp(-t * speed)

def place(total, sound, start):
    """Adds 'sound' into the array 'total' starting at 'start' seconds."""
    i = int(start * RATE)
    end = min(len(total), i + len(sound))
    total[i:end] += sound[:end - i]
    return total

def reverb(x, seconds=0.8, amount=0.25, brightness=3000):
    """Simple room reverb: mixes in a copy blurred by a decaying noise tail."""
    t = time(seconds)
    tail = lowpass(noise(seconds), brightness) * decay(t, 6.0 / seconds)
    wet = np.append(fftconvolve(x, tail), 0.0)   # same length as dry below
    wet = wet / (np.max(np.abs(wet)) + 1e-9) * np.max(np.abs(x))
    dry = np.concatenate([x, np.zeros(len(t))])
    return dry + amount * wet

def thump(seconds, freq, speed):
    """Low body thud: a sine that drops in pitch quickly."""
    t = time(seconds)
    pitch = freq * (1 + 1.5 * decay(t, 40))
    return np.sin(2 * np.pi * np.cumsum(pitch) / RATE) * decay(t, speed)


# ---------------------------------------------------------------- player
# footsteps: 4 slightly different steps (heel thud + shoe scuff) so walking doesn't repeat
for i in range(4):
    heel = lowpass(noise(0.12), 260 + 60 * i, 4) * decay(time(0.12), 45) * 2.5
    heel += 0.5 * thump(0.12, 70 + 8 * i, 50)
    scuff = bandpass(noise(0.16), 1200, 4500) * decay(time(0.16), 30) * 0.15
    step = place(np.zeros(int(RATE * 0.2)), heel, 0.0)
    step = place(step, scuff, 0.015)
    save(f"step{i + 1}", reverb(step, 0.3, 0.12, 1500), 0.5)

# bumping into a wall: soft muffled thud
save("bump", reverb(lowpass(noise(0.2), 180, 4) * decay(time(0.2), 25) + 0.6 * thump(0.2, 55, 25), 0.4, 0.2), 0.6)

# UI click (view buttons, lamp colour): short, soft tick
t = time(0.05)
save("click", lowpass(np.sin(2 * np.pi * 1500 * t) * decay(t, 140) + 0.3 * noise(0.05) * decay(t, 300), 6000), 0.4)

# switching rooms: airy whoosh with a soft low hit at the end
t = time(1.2)
sweep = np.zeros_like(t)
for k in range(0, len(t), 2205):             # move a band-pass filter up through the noise
    part = slice(k, k + 2205)
    centre = 300 + 2200 * (k / len(t))
    sweep[part] = bandpass(noise(0.05)[:len(t[part])], centre * 0.7, centre * 1.3)
whoosh = sweep * np.sin(np.pi * t / 1.2) ** 2 * 1.5
whoosh = place(whoosh, 0.7 * thump(0.6, 45, 7), 0.75)
save("whoosh", reverb(lowpass(whoosh, 5000), 1.2, 0.3), 0.6)


# ---------------------------------------------------------------- horror
# horror on: deep cinematic hit + dissonant string-like cluster that swells
t = time(4.0)
boom = thump(4.0, 38, 1.5) + lowpass(noise(4.0), 120, 4) * decay(t, 3) * 2
cluster = np.zeros_like(t)
for f in (110, 116.5, 155.6, 164.8, 233):    # notes a semitone apart sound uneasy
    vibrato = 1 + 0.004 * np.sin(2 * np.pi * 5.5 * t + f)
    cluster += np.sin(2 * np.pi * np.cumsum(f * vibrato) / RATE)
cluster = lowpass(cluster, 1800) * np.minimum(t / 0.8, 1) * decay(t, 0.6) * 0.35
save("horror_on", reverb(boom + cluster, 2.0, 0.4, 2000), 0.9)

# horror off: the tension releases (falling soft tone)
t = time(1.5)
fall = np.sin(2 * np.pi * np.cumsum(220 * (1 - 0.5 * t / 1.5)) / RATE) * decay(t, 2.5)
save("horror_off", reverb(lowpass(fall + 0.3 * noise(1.5) * decay(t, 4), 1500), 1.2, 0.35), 0.5)

# horror music: an original track in the mood of Dexter - a slow, sly Latin groove
# (Miami: clave, congas, upright bass) in D minor with an uneasy plucked melody,
# cold strings and a heartbeat. 8 bars at 96 bpm = 20 s, and it loops.
BEAT = 60 / 96
LOOP = 32 * BEAT
music = np.zeros(int(RATE * LOOP))

def hit(sound, beat, volume=1.0):
    """Puts a sound on a beat. Anything past the end wraps to the start, so the loop is seamless."""
    i = int(beat * BEAT * RATE)
    index = (np.arange(len(sound)) + i) % len(music)
    np.add.at(music, index, sound * volume)

def note(midi):
    return 440 * 2 ** ((midi - 69) / 12)

def pluck(f, seconds=0.7):
    """Pizzicato / marimba-like note: bright at first, then dies quickly."""
    t = time(seconds)
    return (np.sin(2 * np.pi * f * t) * decay(t, 7) + 0.5 * np.sin(2 * np.pi * 2 * f * t) * decay(t, 14)
            + 0.25 * np.sin(2 * np.pi * 3.98 * f * t) * decay(t, 30))

def bass(f, seconds=0.8):
    t = time(seconds)
    w = np.sin(2 * np.pi * f * t) + 0.4 * np.sin(4 * np.pi * f * t) + 0.15 * np.sin(6 * np.pi * f * t)
    return lowpass(w, 700) * decay(t, 3.5) * np.minimum(t / 0.01, 1)

def strings(midis, seconds):
    t = time(seconds)
    w = np.zeros_like(t)
    for m in midis:
        for detune in (0.997, 1.003):
            phase = note(m) * detune * t + 0.0015 * note(m) * np.sin(2 * np.pi * 5 * t) / 5
            w += 2 * (phase % 1) - 1
    swell = np.minimum(t / 1.2, 1) * np.minimum((seconds - t) / 1.0, 1)
    return lowpass(w, 1400) * swell

wood = np.sin(2 * np.pi * 2300 * time(0.06)) * decay(time(0.06), 90)
conga_hi = thump(0.2, 290, 22)
conga_lo = thump(0.25, 190, 18)
shaker = highpass(noise(0.07), 6000) * decay(time(0.07), 55)

chords = [(62, 65, 69), (62, 65, 69), (58, 62, 65), (57, 61, 64)]        # Dm  Dm  Bb  A (two bars each)
roots = [38, 38, 34, 33]
# melody per two-bar chord: (beat, note)
melody = [
    [(0, 74), (0.75, 77), (1.5, 76), (2.5, 74), (3, 73), (4, 74), (5.5, 69)],
    [(0, 74), (0.75, 77), (1.5, 76), (2.5, 77), (3, 81), (4, 80), (5.5, 81)],
    [(0, 77), (0.75, 74), (1.5, 70), (2.5, 74), (3, 77), (4, 76), (5.5, 70)],
    [(0, 73), (0.75, 76), (1.5, 79), (2.5, 82), (3, 81), (4, 76), (5.5, 73), (6.5, 68)],
]
for c in range(4):
    start = c * 8
    hit(strings([m - 12 for m in chords[c]], 8 * BEAT + 0.4), start, 0.035)
    for b, m in melody[c]:
        hit(pluck(note(m)), start + b, 0.32)
        hit(pluck(note(m)), start + b + 0.75, 0.09)                      # echo
    for bar in (start, start + 4):
        hit(bass(note(roots[c])), bar, 0.55)                             # tumbao: the anticipated bass
        hit(bass(note(roots[c] + 7)), bar + 1.5, 0.4)
        hit(bass(note(roots[c] + 12)), bar + 3, 0.45)
        for b in (1.5, 3.5):
            hit(conga_hi, bar + b, 0.22)
        hit(conga_lo, bar + 3, 0.2)
        hit(conga_lo, bar + 3.75, 0.14)
        for k in range(8):
            hit(shaker, bar + k / 2, 0.05 if k % 2 else 0.09)
    for b in (0, 1.5, 3, 5, 6):                                          # 3-2 son clave
        hit(wood, start + b, 0.14)
for b in range(0, 32, 2):                                                # heartbeat underneath
    hit(thump(0.25, 48, 22), b, 0.55)
    hit(thump(0.25, 44, 22), b + 0.35, 0.35)
hit(strings([86, 87], 4 * BEAT), 28, 0.02)                               # high dissonance before the loop
save("horror_loop", music, 0.75)


# ---------------------------------------------------------------- ambience
# room tone: fridge-like electrical hum and soft air noise (loops every 10 s)
t = time(10.0)
hum = (np.sin(2 * np.pi * 50 * t) + 0.5 * np.sin(2 * np.pi * 100 * t) + 0.2 * np.sin(2 * np.pi * 150 * t))
hum *= 0.8 + 0.2 * np.sin(2 * np.pi * t / 5)
air = lowpass(noise(10.0), 500, 2) * 1.5
save("ambient", 0.3 * hum + air, 0.35)


# ---------------------------------------------------------------- objects
# AC: the plastic grille clunks open, then the hidden box scrapes out
t = time(3.0)
s = np.zeros_like(t)
s = place(s, bandpass(noise(0.08), 400, 3000) * decay(time(0.08), 60) * 2, 0.05)       # clunk
scrape_t = time(0.9)
scrape = bandpass(noise(0.9), 800, 2500) * (0.6 + 0.4 * np.sin(2 * np.pi * 23 * scrape_t)) * np.sin(np.pi * scrape_t / 0.9)
s = place(s, scrape * 0.6, 0.25)
s = place(s, lowpass(noise(0.1), 500) * decay(time(0.1), 40) * 2, 1.15)                # box stops
s = place(s, scrape[::-1] * 0.5, 1.9)                                                  # slides back in
s = place(s, bandpass(noise(0.08), 400, 3000) * decay(time(0.08), 60) * 2, 2.8)        # grille closes
save("obj_ac", reverb(s, 0.5, 0.2), 0.7)

# Walkman: button clack, then a short lo-fi tune with a slightly wobbly tape sound
t = time(3.0)
tune = np.zeros_like(t)
tune = place(tune, bandpass(noise(0.03), 1500, 6000) * decay(time(0.03), 150), 0.0)    # play button
notes = [(0.15, 220.0), (0.15, 277.2), (0.15, 329.6),      # A minor-ish chords and melody
         (0.9, 196.0), (0.9, 246.9), (0.9, 293.7),
         (1.65, 174.6), (1.65, 220.0), (1.65, 261.6),
         (2.4, 164.8), (2.4, 207.7), (2.4, 246.9)]
melody = [(0.15, 659.3), (0.52, 587.3), (0.9, 523.3), (1.27, 493.9), (1.65, 523.3), (2.02, 440.0), (2.4, 493.9)]
wow = 1 + 0.006 * np.sin(2 * np.pi * 0.8 * t)                                        # tape wobble
for start, f in notes + melody:
    nt = time(0.8)
    w = wow[int(start * RATE):int(start * RATE) + len(nt)]
    w = np.pad(w, (0, len(nt) - len(w)), constant_values=1)
    key = (np.sin(2 * np.pi * np.cumsum(f * w) / RATE) + 0.3 * np.sin(4 * np.pi * np.cumsum(f * w) / RATE))
    tune = place(tune, key * decay(nt, 4) * (0.6 if (start, f) in melody else 0.35), start)
for b in (0.15, 0.9, 1.65, 2.4):                                                   # soft bass drum
    tune = place(tune, thump(0.3, 60, 15), b)
tune = lowpass(tune, 3500) + 0.02 * highpass(noise(3.0), 4000)                     # tape hiss
save("obj_walkman", reverb(tune, 0.6, 0.15), 0.6)

# Shisha: the coal crackles, then water bubbles
t = time(3.0)
s = 0.15 * bandpass(noise(3.0), 200, 900)                                         # soft gurgle
for k in range(45):
    start = rng.uniform(0.2, 2.7)
    bt = time(0.06)
    f = rng.uniform(250, 600)
    bubble = np.sin(2 * np.pi * np.cumsum(f * (1 + 3 * bt / 0.06)) / RATE) * decay(bt, 60)
    s = place(s, bubble * rng.uniform(0.3, 1.0), start)
for k in range(25):                                                                # coal crackles
    s = place(s, highpass(noise(0.01), 3000) * rng.uniform(0.1, 0.4), rng.uniform(0, 3))
save("obj_shisha", reverb(lowpass(s, 4000), 0.4, 0.15), 0.6)

# Tul8te: an original Egyptian pop hook (maqsum darbuka, claps, bass, synth lead)
# at 100 bpm, 6 s = as long as his interaction.
TBEAT = 60 / 100
song = np.zeros(int(RATE * 6.0))
dum = thump(0.3, 85, 14)
tek = bandpass(noise(0.08), 1800, 7000) * decay(time(0.08), 60)
clap = bandpass(noise(0.12), 900, 3000) * decay(time(0.12), 35)

def lead(midi, seconds):
    t = time(seconds)
    f = 440 * 2 ** ((midi - 69) / 12) * (1 + 0.006 * np.sin(2 * np.pi * 6 * t) * np.minimum(t / 0.2, 1))
    phase = np.cumsum(f) / RATE
    w = 2 * (phase % 1) - 1 + 0.6 * np.sin(2 * np.pi * phase)
    return lowpass(w, 2600) * np.minimum(t / 0.02, 1) * np.minimum((seconds - t) / 0.06, 1)

for bar in (0, 4):
    for b, sound, v in ((0, dum, 0.9), (0.5, tek, 0.45), (1.5, tek, 0.45), (2, dum, 0.8), (3, tek, 0.5),
                        (0.75, tek, 0.15), (2.5, tek, 0.15), (3.5, tek, 0.2), (1, clap, 0.35), (3, clap, 0.35)):
        place(song, sound * v, (bar + b) * TBEAT)
for b, m in enumerate((45, 45, 45, 52, 41, 41, 43, 43, 45, 45)):        # bass on every beat
    place(song, thump(0.35, 440 * 2 ** ((m - 69) / 12), 9) * 0.6, b * TBEAT)
# (beat, note, length in beats) - E to F to G#, the "Arabic" sound
for b, m, n in ((0, 69, 0.5), (0.5, 72, 0.5), (1, 76, 0.75), (1.75, 77, 0.25), (2, 76, 0.5), (2.5, 74, 0.5),
                (3, 72, 1), (4, 74, 0.5), (4.5, 77, 0.5), (5, 76, 0.75), (5.75, 74, 0.25), (6, 72, 0.5),
                (6.5, 71, 0.25), (6.75, 72, 0.25), (7, 68, 0.5), (7.5, 71, 0.5), (8, 69, 1.8)):
    place(song, lead(m, n * TBEAT) * 0.28, b * TBEAT)
save("obj_tul8te", reverb(song, 0.5, 0.18), 0.75)

# Surgical lamp: heavy switch, then an electrical buzz that warms up
t = time(3.0)
buzz = np.zeros_like(t)
for h in range(1, 12):
    buzz += np.sin(2 * np.pi * 100 * h * t) / h
buzz = lowpass(buzz, 1200) * np.minimum(t / 0.6, 1) * 0.25 * (1 - np.clip((t - 2.6) / 0.4, 0, 1))
s = place(buzz, bandpass(noise(0.05), 300, 4000) * decay(time(0.05), 80) * 3, 0.0)    # switch on
s = place(s, bandpass(noise(0.05), 300, 4000) * decay(time(0.05), 80) * 2, 2.85)      # switch off
save("obj_lamp", reverb(s, 0.6, 0.2), 0.7)

# Katanas: blade scrapes out of the mount and rings (metal "shing")
t = time(3.0)
s = np.zeros_like(t)
scrape_t = time(0.35)
s = place(s, bandpass(noise(0.35), 2500, 8000) * (scrape_t / 0.35) * 0.5, 0.1)
ring_t = time(2.5)
ring = sum(np.sin(2 * np.pi * f * ring_t) * decay(ring_t, d) * a
           for f, d, a in ((1840, 2.0, 1.0), (2950, 2.6, 0.7), (4410, 3.5, 0.5), (6630, 5.0, 0.3)))
s = place(s, ring * 0.5, 0.45)
save("obj_katanas", reverb(s, 1.5, 0.3, 6000), 0.6)

# Syringe: glass tink when it's picked up and when it's put down
t = time(3.0)
s = np.zeros_like(t)
tink_t = time(0.6)
tink = sum(np.sin(2 * np.pi * f * tink_t) * decay(tink_t, d) for f, d in ((3520, 9), (5290, 12), (7930, 16)))
s = place(s, tink * 0.5, 0.1)
s = place(s, tink * 0.35, 2.8)
save("obj_syringe", reverb(s, 0.7, 0.25, 6000), 0.5)

# Garbage bag: someone inside struggles - muffled thumps and plastic rustling
t = time(3.0)
s = np.zeros_like(t)
for start in (0.1, 0.45, 0.6, 1.3, 1.5, 2.1, 2.3, 2.45):
    s = place(s, (lowpass(noise(0.15), 200, 4) * 3 + thump(0.15, 60, 30)) * decay(time(0.15), 25), start)
rustle = highpass(noise(3.0), 2500) * (np.abs(lowpass(noise(3.0), 8)) * 6) ** 2
s += 0.2 * rustle * (t < 2.8)
save("obj_bag", reverb(s, 0.4, 0.2), 0.75)

# silence: stands in for a voice clip you have not added
save("silence", np.zeros(int(RATE * 0.1)))

print("sounds saved")
