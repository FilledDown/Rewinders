# Packs the recorded sounds and the music into art/sounds.bin, which the game carries inside Rewinders.exe.
# Every file is re-encoded as Ogg Vorbis at 44.1 kHz and levelled, so nothing is much louder than anything else.
# Needs: pip install soundfile numpy.   Run: python art/sounds.py
import io, os, struct
import numpy as np
import soundfile as sf

HERE = os.path.dirname(os.path.abspath(__file__))
SFX, MUSIC = os.path.join(HERE, "sounds", "sfx"), os.path.join(HERE, "sounds", "music")
R = 44100

def nums(stem, n, start=0, width=3): return [f"{stem}{i + start:0{width}d}" for i in range(n)]
# Which game sound each recording plays. Several files for one sound means the game picks one at random each time.
ONE_SHOTS = {
    "PUNCH": nums("impactPunch_medium_", 5),
    "SMASH": nums("impactPunch_heavy_", 5),
    "BLOCK": nums("impactPlate_medium_", 5),
    "PARRY": nums("impactBell_heavy_", 3),
    "STEP": nums("footstep_concrete_", 5),
    "LAND": nums("impactSoft_heavy_", 5),
    "BOOM": nums("lowFrequency_explosion_", 2),
    "SWING": [f"cloth{i}" for i in range(1, 5)],
    "CLICK": nums("select_", 3, 1),
    "HOVER": ["tick_001", "tick_002", "tick_004"],
    "FLAP": ["tick_001", "tick_002"],
    "COINS": ["handleCoins", "handleCoins2"],
    "CASH": ["jingles_SAX16"],
    "CHIPS": [f"chips-stack-{i}" for i in range(1, 4)],
    "DRY": ["switch_001"],
    "TINK": nums("impactGlass_light_", 5),
    "THUD": nums("impactGeneric_light_", 5),
    "WIN": ["jingles_HIT15"],
    "LOSE": ["jingles_HIT09"],
    "EPIC": ["jingles_HIT11"],
    "DONE": ["jingles_NES12"],
    "OPEN": ["maximize_006", "maximize_008"],
    "SHUT": ["minimize_006", "minimize_008"],
    "OK": ["confirmation_002"],
    "NOPE": ["error_004"],
}
# Music: menu, match, the last 45 seconds, and the shop. Levelled to the same loudness.
TRACKS = {"MENU": "electric_city_1.mp3", "MUSIC": "electric_city_2.mp3", "RUSH": "final_hour.ogg", "SHOP": "8bit_bossa.mp3"}

def load(path):
    x, sr = sf.read(path, dtype="float32", always_2d=True)
    if sr != R:  # linear resampling is fine for short effects
        t = np.arange(int(len(x) * R / sr)) * sr / R
        x = np.stack([np.interp(t, np.arange(len(x)), x[:, c]) for c in range(x.shape[1])], 1).astype(np.float32)
    return x

def encode(x, quality):
    b = io.BytesIO()
    x = np.ascontiguousarray(np.clip(x, -1, 1))
    with sf.SoundFile(b, "w", R, x.shape[1], format="OGG", subtype="VORBIS", compression_level=quality) as o:
        for i in range(0, len(x), 8192): o.write(x[i:i + 8192])  # in blocks: one big write overflows libsndfile's stack on Windows
    return b.getvalue()

def main():
    out = []
    for name, files in ONE_SHOTS.items():
        for f in files:
            x = load(os.path.join(SFX, f + ".ogg")).mean(1, keepdims=True)  # effects are mono: the game places them in space
            x = x[np.argmax(np.abs(x[:, 0]) > 0.003):]  # trim silence at the front so hits land on the frame
            x = x / max(1e-6, np.abs(x).max()) * 0.9
            out.append((name, encode(x, 0.5)))
    for name, f in TRACKS.items():
        x = load(os.path.join(MUSIC, f))
        if x.shape[1] == 1: x = np.repeat(x, 2, 1)
        x = x * (0.16 / max(1e-6, np.sqrt(np.mean(x ** 2))))  # same loudness for every track
        x = np.tanh(x * 1.1) / 1.1
        out.append((name, encode(x, 0.6)))
    with open(os.path.join(HERE, "sounds.bin"), "wb") as o:
        o.write(b"RWSN" + struct.pack("<I", len(out)))
        for name, data in out:
            o.write(name.encode().ljust(16, b"\0") + struct.pack("<I", len(data)) + data)
    print(f"{len(out)} sounds, {os.path.getsize(os.path.join(HERE, 'sounds.bin')) / 1e6:.1f} MB")

if __name__ == "__main__":
    main()
