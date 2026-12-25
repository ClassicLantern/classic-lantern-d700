#!/usr/bin/env python3
"""make_patch.py D700_0104.bin : builds ../patcher/d700_103_loader_v1.json from build/loader.bin and the official file.
Run build.sh first. The patch only stores new bytes, no Nikon code. GPL-3.0-or-later."""
import sys, os, hashlib, binascii, struct, json
h = os.path.dirname(os.path.abspath(__file__)); raw = open(sys.argv[1], 'rb').read(); sha = lambda b: hashlib.sha256(b).hexdigest()
assert sha(raw) == '03fccd5a4d1e3e4c04803c3deca29af8f407944294544b3eca398b5bad95bdc6', 'not the official D700_0104.bin'
START, SIZE, BASE = 0x80002, 0x700000, 0x40000          # block B in the file; its CPU address
crc = lambda b: binascii.crc_hqx(bytes(b), 0); B = bytearray(raw[START:]); orig = bytes(B)
assert len(B) == SIZE and crc(raw[:START]) == 0 and crc(B) == 0
ld = open(f'{h}/build/loader.bin', 'rb').read(); hook = int(open(f'{h}/build/keys_hook.txt').read(), 16)
MENU, KEYS, CODE = 0x2B1AF0, 0x136644, 0x5D0000         # "Save/load settings" entry; address called by the button task; empty area
u32 = lambda a: struct.unpack('>I', B[a-BASE:a-BASE+4])[0]
assert u32(MENU) == 0x240770 and u32(KEYS) == 0x1377AE and CODE <= hook < CODE + len(ld)
assert set(B[CODE-BASE-0x1000:CODE-BASE+len(ld)+0x1000]) == {0xFF}, 'area not empty'
ch = [(MENU-BASE, struct.pack('>I', CODE)), (KEYS-BASE, struct.pack('>I', hook)), (CODE-BASE, ld)]
for o, b in ch: B[o:o+len(b)] = b
c = struct.pack('>H', crc(B[:-2])); B[-2:] = c; ch.append((SIZE-2, c)); assert crc(B) == 0
json.dump({'format': 'classic-lantern-patch-1', 'camera': 'Nikon D700', 'firmware': 'A 1.04 / B 1.03 (D700_0104.bin)',
  'name': 'Classic Lantern loader v1 (OK button long press)', 'input': {'size': len(raw), 'sha256': sha(raw)},
  'block': {'offset': START, 'size': SIZE, 'sha256': sha(orig), 'file': 'B700_0103.BIN'}, 'output': {'size': SIZE, 'sha256': sha(bytes(B))},
  'note': 'Only firmware B is changed. Offsets are inside the block described in "block". Only new bytes are stored; no Nikon code is included.',
  'changes': [{'offset': o, 'bytes': b.hex()} for o, b in ch]}, open(f'{h}/../patcher/d700_103_loader_v1.json', 'w'), indent=1)
print('changed bytes', sum(x != y for x, y in zip(B, orig)), 'loader', len(ld)); print('patched', sha(bytes(B)))
