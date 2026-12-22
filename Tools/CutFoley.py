"""Cut and master the CC0 raw masters listed in Docs/FieldAudio.md.

Run from the project root with Python and numpy. No network access.
"""
from pathlib import Path
import struct
import wave
import zlib
import numpy as np


ROOT = Path("Saved/Tools/CC0")
RATE = 48000
SHOTS = [
    ("I_20", 3012437143, [.77, 10.60]),    # .30-30 brush rifle
    ("C_25", 3025653832, [.79, 4.02, 7.52]),
    ("X_39", 4121599887, [1.40, 6.44, 10.66]),
    ("G_25", 3286368460, [.19, 2.98, 6.83]),
    ("O_19", 1605781699, [1.20, 21.32]),
]
METAL = [
    ("A_3", 3470993957, [1.15]), ("A_4", 3298429988, [.93, 2.99]),
    ("I_2", 4171683137, [.88]), ("I_4", 1392521255, [.52]),
    ("X_15", 1119097276, [.68]),
]


def read(name, crc):
    data = (ROOT / (name + ".wav")).read_bytes()
    if zlib.crc32(data) != crc:
        raise ValueError("Check raw master " + name)
    ptr = 12
    while ptr + 8 <= len(data):
        chunk, size = struct.unpack_from("<4sI", data, ptr)
        ptr += 8
        if chunk == b"fmt ":
            assert struct.unpack_from("<HHI", data, ptr) == (1, 2, 192000)
            assert struct.unpack_from("<H", data, ptr+14)[0] == 24
        if chunk == b"data":
            b = np.frombuffer(data, np.uint8, count=size, offset=ptr).reshape(-1, 3).astype(np.int32)
            return ((b[:, 0] << 8) + (b[:, 1] << 16) + (b[:, 2] << 24)).reshape(-1, 2) / 2147483648.
        ptr += size + size % 2
    raise ValueError("Missing PCM")


def cut(audio, at, shot):
    # Pick the least overloaded capsule for the transient. Retain room for
    # the receiver's own spatialization instead of printing a stereo delay.
    offset = int((at-.05)*192000)
    region = audio[offset:offset+19200]
    ch = np.argmin(np.sum(np.abs(region) > .98, axis=0))
    peak = np.max(np.abs(region[:, ch]))
    onset = offset + np.argmax(np.abs(region[:, ch]) > peak*(.115 if shot else .06))
    count = 21600 if shot else 9600
    start = onset - (72 if shot else 200)
    raw = audio[start:start + count*4, ch]
    assert len(raw) == count*4
    # Windowed sinc antialias filtering before 4:1 decimation.
    lp = np.blackman(193)*np.sinc(.216*np.arange(-96, 97))
    x = np.convolve(raw, lp/lp.sum(), mode="same")[::4]
    # Subsonic roll-off and a gentle presence lift for the steel contacts.
    f = np.fft.rfftfreq(len(x), 1/RATE)
    eq = (f*f/(f*f+(58 if shot else 155)**2))**.5
    eq *= 1 + (.30 if shot else .54)*np.exp(-((f-3470)/2150)**2)
    y = np.fft.irfft(np.fft.rfft(x)*eq)
    y *= np.linspace(0., 1., len(x)).clip(0, .00045)/.00045
    fade = 4100 if shot else 930
    y[-fade:] *= np.cos(np.linspace(0, np.pi/2, fade))**2
    y /= max(np.max(np.abs(y)), 1.e-8)
    # Leave the fracture in the near mic. Don't normalize quiet reflections.
    y = np.tanh(y*(1.07 if shot else 1.75))
    return (y*(28900/np.max(abs(y)))).round().astype("<i2")


def valley(audio, at, ch):
    # Time zero is the wavefront at each mic. Only keep returns. Fade
    # before the next take or any receiver movement at the range.
    start = int((at-.03)*192000)
    start += np.argmax(np.abs(audio[start:start+15000,ch]) > .11)
    raw = audio[start:start+144000,ch]
    lp = np.blackman(193)*np.sinc(.066*np.arange(-96,97))
    x = np.convolve(raw, lp/lp.sum(), mode="same")[::4]
    hz = np.fft.rfftfreq(len(x), 1/RATE)
    x = np.fft.irfft(np.fft.rfft(x)*hz**2/(hz**2+97**2))
    t = np.arange(len(x))/RATE
    x *= np.clip((t-.028)/.024,0,1)**2*np.clip((.749-t)/.23,0,1)**2
    x = np.tanh(x * (.147/max(.0001,np.std(x[3600:10000]))))
    return (x*27900).round().astype("<i2")


def main():
    path = Path("Content/Sounds/MercyField.wav")
    path.parent.mkdir(exist_ok=True)
    parts = []
    for group in (SHOTS, METAL):
        for name, crc, contacts in group:
            samples = read(name, crc)
            for t in contacts:
                clip = cut(samples, t, group is SHOTS)
                parts.append(clip)
                assert clip[0] == clip[-1] == 0
    for name, crc, start in (("I_15",1363294616,.573), ("I_16",3543314989,.663)):
        take = read(name, crc)
        parts.extend(valley(take,start,ch) for ch in (0,1))
    with wave.open(str(path), "wb") as bank:
        bank.setparams((1, 2, RATE, 0, 'NONE', 'PCM'))
        bank.writeframes(np.concatenate(parts).tobytes())
    print(len(parts), "contacts,", path.stat().st_size, "bytes")


if __name__ == '__main__':
    main()
