"""Create a quiet, original 8-second WAV for testing Lou playback."""
from pathlib import Path
import math
import struct
import sys
import wave

output = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parents[1] / "samples" / "Prueba Lou.wav"
output.parent.mkdir(parents=True, exist_ok=True)
rate = 44100
notes = [261.63, 329.63, 392.00, 523.25, 392.00, 329.63, 293.66, 261.63]
with wave.open(str(output), "wb") as audio:
    audio.setparams((1, 2, rate, 0, "NONE", "not compressed"))
    frames = bytearray()
    for frequency in notes:
        for i in range(rate):
            t = i / rate
            envelope = min(1.0, t / 0.03, (1.0 - t) / 0.15)
            sample = 0.12 * envelope * (math.sin(2 * math.pi * frequency * t)
                    + 0.22 * math.sin(4 * math.pi * frequency * t))
            frames.extend(struct.pack("<h", int(32767 * sample)))
    audio.writeframes(frames)
print(output)
