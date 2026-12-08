"""Check the baked WAV set using Python's standard library only."""
import argparse
import hashlib
import json
import wave
from pathlib import Path


def check(folder, cartridge_only=False):
    manifest = json.loads((folder / "AudioManifest.json").read_text(encoding="utf-8"))
    records = manifest["files"]
    expected = {r["file"] for r in records}
    if len(records) != 246 or len(expected) != len(records):
        raise ValueError("Expected 246 distinct audio filenames")
    if sum(r["command"] == 6 for r in records) != 16:
        raise ValueError("Expected 16 music cues")
    music_count = 16
    if not cartridge_only:
        nxt = json.loads((folder / "NxtManifest.json").read_text(encoding="utf-8"))["files"]
        stems = {r["file"] for r in nxt}
        if len(nxt)!=4 or stems!={"NXT_Menu.wav","NXT_Confirm.wav","NXT_Switch.wav","NXT_Welcome.wav"}:
            raise ValueError("NXT audio list is incomplete")
        if [r["file"] for r in nxt if r["loop"]] != ["NXT_Menu.wav"]:
            raise ValueError("NXT loop flags")
        night_manifest = Path(__file__).resolve().parents[1] / "NightScore" / "manifest.json"
        night = json.loads(night_manifest.read_text(encoding="utf-8"))["files"]
        loops = {"Night_Theme.wav", "Night_Jazz.wav"}
        shots = {"Night_Win.wav", "Night_Miss.wav"} | {f"Night_Note{i}.wav" for i in range(4)}
        if len(night)!=8 or {r["file"] for r in night} != loops | shots:
            raise ValueError("After Dark cue list is incomplete")
        if any(r["loop"] is not (r["file"] in loops) for r in night):
            raise ValueError("After Dark loop flags")
        expected |= stems | loops | shots
        records = records + nxt + night
        music_count += sum(r["loop"] for r in nxt + night)
        if len(expected) != len(records):
            raise ValueError("Overlapping audio manifests")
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
    print(f"Verified {music_count} music cues, {len(records) - music_count} sound effects, "
          f"{sum(r['frames'] for r in records) / 32000:.2f} seconds of stereo PCM.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("folder", type=Path, nargs="?", default=Path(__file__).resolve().parents[2] / "AudioSource")
    parser.add_argument("--cartridge-only", action="store_true", help="Check a separate render_audio.py output folder")
    args = parser.parse_args()
    check(args.folder, args.cartridge_only)
