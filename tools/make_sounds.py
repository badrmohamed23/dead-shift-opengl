# Generates the game's sound effects as .wav files (no downloads needed).
# Usage: python make_sounds.py <output folder>
import sys
import wave
import numpy as np

RATE = 22050
out = sys.argv[1]

def save(name, samples):
    samples = np.clip(samples, -1, 1)
    with wave.open(f"{out}/{name}.wav", "wb") as f:
        f.setnchannels(1)
        f.setsampwidth(2)
        f.setframerate(RATE)
        f.writeframes((samples * 30000).astype(np.int16).tobytes())

def time(seconds):
    return np.arange(int(RATE * seconds)) / RATE

rng = np.random.default_rng(7)

# footstep: short low thud
t = time(0.18)
save("step", (0.6 * np.sin(2 * np.pi * 70 * t) + 0.3 * rng.uniform(-1, 1, t.size)) * np.exp(-t * 30))

# interaction: two-note chime
t = time(0.6)
save("interact", (0.4 * np.sin(2 * np.pi * 660 * t) + 0.3 * np.sin(2 * np.pi * 990 * t)) * np.exp(-t * 6))

# switching rooms: noise sweep (whoosh)
t = time(0.7)
noise = rng.uniform(-1, 1, t.size)
smooth = np.convolve(noise, np.ones(30) / 30, mode="same")
save("whoosh", 2.5 * smooth * np.sin(np.pi * t / 0.7))

# horror on: deep heartbeat thumps with a low drone
t = time(2.0)
beat = np.zeros_like(t)
for start in (0.0, 0.25, 1.0, 1.25):
    tt = np.clip(t - start, 0, None)
    beat += np.where(t >= start, np.sin(2 * np.pi * 50 * tt) * np.exp(-tt * 18), 0)
save("horror", 0.9 * beat + 0.25 * np.sin(2 * np.pi * 41 * t) * np.exp(-t * 0.8))

# hitting a wall: dull bump
t = time(0.25)
save("bump", 0.8 * np.sin(2 * np.pi * 110 * t * (1 - t)) * np.exp(-t * 20))

# changing the lamp colour: click
t = time(0.06)
save("click", rng.uniform(-1, 1, t.size) * np.exp(-t * 80))

# background music: slow dark drone that loops cleanly (10 seconds)
t = time(10.0)
drone = (0.25 * np.sin(2 * np.pi * 55 * t) + 0.15 * np.sin(2 * np.pi * 82.5 * t)
         + 0.08 * np.sin(2 * np.pi * 110.5 * t)) * (0.7 + 0.3 * np.sin(2 * np.pi * t / 5))
save("ambient", drone)
print("sounds saved")
