#!/usr/bin/env python3
"""Classic Lantern firmware patcher (Nikon D700, firmware A 1.04 / B 1.03).

Usage:
    python3 cl_patch.py D700_0104.bin [patch.json] [output folder]

Takes the OFFICIAL, unmodified D700_0104.bin that you downloaded from Nikon and
checks that it is exactly that file (size and SHA-256). It takes firmware B out
of it, applies the Classic Lantern changes and checks that the result is exactly
the tested build (size and SHA-256). If any check fails, nothing is written.

It writes two files with the same name, in two folders:
    patched/B700_0103.BIN    firmware B with Classic Lantern
    original/B700_0103.BIN   firmware B from Nikon, untouched, to go back

The patch file only contains the new bytes. It contains no Nikon code.
Python 3, no extra packages needed.
"""
import hashlib, json, os, sys

def main():
    if len(sys.argv) < 2:
        print(__doc__); return 2
    src = sys.argv[1]
    here = os.path.dirname(os.path.abspath(__file__))
    pf = sys.argv[2] if len(sys.argv) > 2 else os.path.join(here, "d700_103_loader_v1.json")
    with open(pf) as f: patch = json.load(f)
    if patch.get("format") != "classic-lantern-patch-1" or patch.get("camera") != "Nikon D700":
        print("ERROR: this is not a Classic Lantern patch for the Nikon D700"); return 1
    with open(src, "rb") as f: data = f.read()
    sha = lambda b: hashlib.sha256(bytes(b)).hexdigest()
    if len(data) != patch["input"]["size"] or sha(data) != patch["input"]["sha256"]:
        print("ERROR: this is not the official, unmodified", patch["firmware"], "file.")
        print("       Download it again from Nikon and do not edit it.")
        print("       expected SHA-256", patch["input"]["sha256"])
        print("       got      SHA-256", sha(data))
        return 1
    block = patch["block"]
    orig = data[block["offset"]:block["offset"] + block["size"]]
    if len(orig) != block["size"] or sha(orig) != block["sha256"]:
        print("ERROR: firmware B is not where it should be. Nothing written."); return 1
    new = bytearray(orig)
    for c in patch["changes"]:
        b = bytes.fromhex(c["bytes"]); o = c["offset"]
        new[o:o + len(b)] = b
    if len(new) != patch["output"]["size"] or sha(new) != patch["output"]["sha256"]:
        print("ERROR: the result does not match the tested build. Nothing written."); return 1
    base = sys.argv[3] if len(sys.argv) > 3 else os.path.dirname(os.path.abspath(src))
    for folder, content in (("patched", new), ("original", orig)):
        os.makedirs(os.path.join(base, folder), exist_ok=True)
        out = os.path.join(base, folder, block["file"])
        with open(out, "wb") as f: f.write(content)
        print("written:", out)
        print("SHA-256:", sha(content))
    print("OK:", patch["name"])
    print("Copy patched/" + block["file"] + " to the root of the card and update from MENU, Setup menu, Firmware version.")
    print("Keep original/" + block["file"] + ": it is the way back to the official firmware.")
    return 0

if __name__ == "__main__":
    sys.exit(main())
