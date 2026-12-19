# T69: python3 mkmidi.py notes.mid; writes a type-0 SMF that exercises note/controller paths of ams
import struct, sys
ev = []  # (tick, bytes)
t = 0
def add(dt, *b):
    global t; t += dt; ev.append((t, bytes(b)))
PPQ = 480  # 120 bpm: 1 tick = ~1.04 ms
add(0, 0xB0, 1, 0); add(0, 0xE0, 0, 64)
# arpeggio over the full range, extreme and mid velocities
for i, n in enumerate([0, 12, 24, 36, 43, 48, 55, 60, 67, 72, 79, 84, 96, 108, 120, 127]):
    v = [1, 127, 64, 100][i % 4]
    add(0, 0x90, n, v); add(110, 0x80, n, 0)
# chord held, more notes than any poly, retrigger same note
for n in [48, 52, 55, 60, 64, 67, 72, 76, 79, 84]:
    add(10, 0x90, n, 90)
add(0, 0x90, 60, 120)          # same note again while held
add(200, 0xB0, 64, 127)        # sustain on
for n in [48, 52, 55, 60, 64, 67, 72, 76, 79, 84]:
    add(5, 0x80, n, 0)
add(150, 0xB0, 64, 0)          # sustain off -> releases
# pitch bend sweep and mod wheel / volume sweeps under a note
add(0, 0x90, 57, 100)
for k in range(0, 16384, 1024):
    add(15, 0xE0, k & 0x7F, k >> 7)
add(15, 0xE0, 0x7F, 0x7F)
for c in (1, 7, 10, 74):
    for val in (0, 32, 64, 96, 127):
        add(10, 0xB0, c, val)
add(0, 0xE0, 0, 64); add(50, 0x80, 57, 0)
# note on with velocity 0 (= note off), other channels
add(0, 0x91, 62, 80); add(80, 0x91, 62, 0)
add(0, 0x99, 36, 127); add(60, 0x89, 36, 0)
# program changes (presets), then notes again
for p in (0, 1, 2, 127):
    add(40, 0xC0, p); add(0, 0x90, 60, 100); add(100, 0x80, 60, 0)
# fast repeated notes
for i in range(30):
    add(0, 0x90, 40 + (i % 24), 100); add(20, 0x80, 40 + (i % 24), 0)
add(0, 0xB0, 123, 0)           # all notes off
data = b''; last = 0
def vlq(x):
    out = [x & 0x7F]; x >>= 7
    while x: out.insert(0, (x & 0x7F) | 0x80); x >>= 7
    return bytes(out)
for tk, b in ev:
    data += vlq(tk - last) + b; last = tk
data += b'\x00\xff\x2f\x00'
open(sys.argv[1], 'wb').write(b'MThd' + struct.pack('>IHHH', 6, 0, 1, PPQ) + b'MTrk' + struct.pack('>I', len(data)) + data)
print('ticks', last)
