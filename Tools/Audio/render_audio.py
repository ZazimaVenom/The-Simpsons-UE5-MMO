"""Rebuild the supplied US cartridge's music and effects using its own SPC700 driver.

Dependencies: Python 3.9+, NumPy and a compatible libgme shared library.
The raw cartridge and generated SPC states are never written to the project.
"""
from argparse import ArgumentParser
from pathlib import Path
import ctypes as ct
import ctypes.util
import hashlib
import json
import struct
import wave
import zipfile

import numpy as np

ROM_HASH = "f0d98e9061d0f6a193bb856de8a592f336dada97c41966e8d03119ba97465413"
SAMPLE_RATE = 32000
DRIVER = 0x6FBDA
AUXILIARY_SAMPLES = 0xB3A00
BANKS = (0x70CC0, 0x7AD19, 0x81A02, 0x8888E, 0x90020, 0x47730)
# Selected render windows. Several atmospheric tracks have independent,
# differently timed channels and no common short loop point.
MUSIC_SECONDS = (
    (196.44, 66.86),
    (48.64, 27.20, 20.40, 16.32, 13.60, 10.88, 2.72, 2.72, 27.6),
    (75.2,),
    (112.64, 107.52),
    (8.40, 143.92),
    (),
)


def cartridge(path):
    if zipfile.is_zipfile(path):
        with zipfile.ZipFile(path) as z:
            entries = [i for i in z.infolist() if i.filename.lower().endswith((".sfc", ".smc"))
                       and i.file_size in (1048576, 1049088)]
            if len(entries) != 1:
                raise ValueError("Select the original ZIP or the unmodified US .sfc.")
            rom = z.read(entries[0])
    else:
        rom = path.read_bytes()
    if len(rom) == 1049088:
        rom = rom[512:]
    if hashlib.sha256(rom).hexdigest() != ROM_HASH:
        raise ValueError("Unexpected ROM SHA-256. This bank map applies to the supplied US revision only.")
    return rom


def word(buf, at):
    return struct.unpack_from("<H", buf, at)[0]


def load_bank(rom, bank_id):
    ram = bytearray(0x10000)
    # The opening bank reuses the earlier sample transfer at $16:BA00.
    for offset in ([DRIVER, AUXILIARY_SAMPLES, BANKS[bank_id]] if bank_id == 4
                   else [DRIVER, BANKS[bank_id]]):
        while True:
            count, target = struct.unpack_from("<HH", rom, offset)
            offset += 4
            if not count:
                if target != 0x700:
                    raise ValueError("Unexpected SPC700 entry point")
                break
            if target + count > len(ram) or offset + count > len(rom):
                raise ValueError("Truncated APU transfer record")
            ram[target:target+count] = rom[offset:offset+count]
            offset += count
    return ram


def make_spc(source, command, index):
    # The game would normally send commands from the console CPU. Spin up
    # the real driver and dispatch INIT and one individual cue in its place.
    ram = bytearray(source)
    if ram[0x715:0x718] != bytes.fromhex("8f 00 0b"):
        raise ValueError("Unknown driver prologue")
    dispatch = 0x179E
    init = ram[dispatch+2:dispatch+4]
    start = ram[dispatch+command:dispatch+command+2]
    if word(init, 0) != 0x0B54 or word(start, 0) not in (0x0BD0, 0x1735):
        raise ValueError("Unknown command table")
    # Redirect to the unused inter-bank upload handler for one call.
    # CALL INIT, MOV A,#index, MOV Y,#0, CALL cue, replay MOV $0b,#0, JMP $0718.
    patch = b"\x3f" + init + bytes([0xE8, index, 0x8D, 0, 0x3F]) + start + bytes.fromhex("8f 00 0b 5f 18 07")
    ram[0x715:0x718] = bytes.fromhex("5f 55 07")
    ram[0x755:0x755+len(patch)] = patch
    state = bytearray(0x10200)
    header = b"SNES-SPC700 Sound File Data v0.30" + bytes.fromhex("1a 1a 1b 1e 00 07 00 00 00 00 ff")
    state[:len(header)] = header
    state[0x100:0x10100] = ram
    return bytes(state)


class Renderer:
    def __init__(self, library):
        name = library or ctypes.util.find_library("gme")
        if not name:
            raise OSError("libgme not found. Specify its full DLL or shared library path with --libgme.")
        self.gme = ct.CDLL(str(name))
        for key, args in {
            "gme_open_data": [ct.c_void_p, ct.c_long, ct.POINTER(ct.c_void_p), ct.c_int],
            "gme_start_track": [ct.c_void_p, ct.c_int],
            "gme_play": [ct.c_void_p, ct.c_int, ct.c_void_p],
            "gme_warning": [ct.c_void_p],
            "gme_ignore_silence": [ct.c_void_p, ct.c_int],
            "gme_delete": [ct.c_void_p],
        }.items():
            fn = getattr(self.gme, key)
            fn.argtypes = args
            fn.restype = None if key in ("gme_ignore_silence", "gme_delete") else ct.c_char_p

    @staticmethod
    def check(error):
        if error:
            raise RuntimeError(error.decode(errors="replace"))

    def render(self, spc, seconds):
        handle = ct.c_void_p()
        self.check(self.gme.gme_open_data(spc, len(spc), ct.byref(handle), SAMPLE_RATE))
        try:
            self.gme.gme_ignore_silence(handle, 1)
            self.check(self.gme.gme_start_track(handle, 0))
            pcm = np.empty((round(SAMPLE_RATE*seconds), 2), dtype=np.int16)
            self.check(self.gme.gme_play(handle, pcm.size, pcm.ctypes.data))
            self.check(self.gme.gme_warning(handle))
            return pcm
        finally:
            self.gme.gme_delete(handle)


def finish(pcm, is_song):
    if not is_song:
        active = np.flatnonzero(np.any((pcm > 5) | (pcm < -5), axis=1))
        if not active.size:
            return None
        if active[-1] >= len(pcm)-320:
            raise ValueError("Effect tail requires a longer render window")
        pcm = pcm[max(0, active[0]-96):active[-1]+641].copy()
    # Prevent a click if UE wraps a cue during a sustained note.
    n = min(len(pcm)//2, 320 if is_song else 48)
    env = np.linspace(0, 1, n).reshape(-1, 1)
    pcm[:n] = np.rint(pcm[:n]*env)
    pcm[-n:] = np.rint(pcm[-n:]*env[::-1])
    return pcm


def write_file(path, pcm):
    with wave.open(str(path), "wb") as dst:
        dst.setnchannels(2)
        dst.setsampwidth(2)
        dst.setframerate(SAMPLE_RATE)
        dst.writeframes(pcm.astype("<i2", copy=False).tobytes())
    with wave.open(str(path), "rb") as check:
        if (check.getparams()[:4] != (2, 2, SAMPLE_RATE, len(pcm))
                or len(check.readframes(len(pcm))) != len(pcm)*4):
            raise ValueError(f"Invalid WAV output {path}")
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    base = Path(__file__).resolve().parents[2]
    ap = ArgumentParser(description=__doc__)
    ap.add_argument("game", type=Path, help="Original ZIP or unmodified USA .sfc")
    ap.add_argument("--output", type=Path, default=base / "AudioSource")
    ap.add_argument("--libgme", help="Path to a trusted libgme shared library")
    args = ap.parse_args()
    rom = cartridge(args.game)
    engine = Renderer(args.libgme)
    args.output.mkdir(exist_ok=True, parents=True)
    manifest = {"cartridge_sha256": ROM_HASH, "sample_rate": SAMPLE_RATE, "channels": 2,
                "format": "signed 16-bit PCM", "files": [], "silent_slots": []}
    for bank_id, bank_offset in enumerate(BANKS):
        ram = load_bank(rom, bank_id)
        music_count = (word(ram, 0x17F8) - word(ram, 0x17FA)) // 2
        sfx_count = (word(ram, 0x17E2) - word(ram, 0x17EE)) // 2
        if music_count != len(MUSIC_SECONDS[bank_id]) or sfx_count not in range(1, 100):
            raise ValueError("Unexpected pointer table length")
        print(f"Bank {bank_id:02d} at 0x{bank_offset:06X} contains {music_count} sequences and {sfx_count} effects", flush=True)
        for command, count, prefix in ((6, music_count, "Music"), (4, sfx_count, "Sfx")):
            for idx in range(count):
                name = f"{prefix}_B{bank_id:02d}_{idx:02d}"
                seconds = MUSIC_SECONDS[bank_id][idx] if command == 6 else 12.0
                rendered = engine.render(make_spc(ram, command, idx), seconds)
                pcm = finish(rendered, command == 6)
                if pcm is None:
                    manifest["silent_slots"].append(name)
                    continue
                path = args.output / (name + ".wav")
                digest = write_file(path, pcm)
                manifest["files"].append({"file": path.name, "rom_bank": f"0x{bank_offset:06X}",
                    "command": command, "slot": idx, "frames": len(pcm), "sha256": digest})
    (args.output / "AudioManifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    print(f"Verified {len(manifest['files'])} WAV files. Silent slots omitted: {manifest['silent_slots']}")


if __name__ == "__main__":
    main()
