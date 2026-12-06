"""Check the baked WAV set using Python's standard library only."""
import argparse
import hashlib
import json
import wave
from pathlib import Path


def check(folder):
    manifest = json.loads((folder / "AudioManifest.json").read_text(encoding="utf-8"))
    records = manifest["files"]
    expected = {r["file"] for r in records}
    if len(records) != 246 or len(expected) != len(records):
        raise ValueError("Expected 246 distinct audio filenames")
    if sum(r["command"] == 6 for r in records) != 16:
        raise ValueError("Expected 16 music cues")
    actual = {p.name for p in folder.glob("*.wav")}
    if actual != expected:
        raise ValueError(f"Unexpected or missing files: {sorted(actual ^ expected)}")
    for r in records:
        path = folder / r["file"]
        if hashlib.sha256(path.read_bytes()).hexdigest() != r["sha256"]:
            raise ValueError(f"Checksum mismatch in {path}")
        with wave.open(str(path), "rb") as stream:
            if stream.getparams()[:4] != (2, 2, 32000, r["frames"]) or stream.getcomptype() != "NONE":
                raise ValueError(f"Malformed PCM header in {path}")
            if r["frames"] <= 0:
                raise ValueError(f"No frames in {path}")
            pcm = stream.readframes(r["frames"])
            if len(pcm) != 4 * r["frames"] or not pcm.strip(b"\0"):
                raise ValueError(f"Truncated or silent PCM in {path}")
            if pcm[:4] != bytes(4) or pcm[-4:] != bytes(4):
                raise ValueError(f"Nonzero boundary sample in {path}")
    print(f"Verified 16 music cues, 230 sound effects, {sum(r['frames'] for r in records) / 32000:.2f} seconds of stereo PCM.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("folder", type=Path, nargs="?", default=Path(__file__).resolve().parents[2] / "AudioSource")
    check(parser.parse_args().folder)
