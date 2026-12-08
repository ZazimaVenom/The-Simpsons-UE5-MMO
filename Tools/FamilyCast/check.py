"""Audit the exported atlases with Pillow, without changing any files."""
from pathlib import Path
from PIL import Image
import hashlib
from itertools import product
from math import floor


def audit():
    art = Path(__file__).resolve().parents[2] / "ArtSource"
    seen = set()
    for name in ("Bart", "Homer", "Marge", "Lisa", "Maggie"):
        file = art / f"Trip_{name}.png"
        with Image.open(file) as sheet:
            assert sheet.mode == "RGBA" and sheet.size == (1536, 1152), file
            boxes = []
            for j, i in product(range(3), range(4)):
                x, y = i * 384, j * 384
                tile = sheet.crop((x, y, x + 384, y + 384))
                digest = hashlib.sha256(tile.tobytes()).digest()
                assert digest not in seen, (file, i, j, "duplicate pose")
                seen.add(digest)
                alpha = tile.getchannel("A")
                left, top, right, bottom = alpha.getbbox()
                boxes.append((left, top, 384 - right, 384 - bottom))
                assert min(boxes[-1]) >= 6, (file, i, j, "edge bleed", boxes[-1])
                assert 300 <= bottom - top <= 360, (file, i, j, "height")
                assert alpha.histogram()[255] >= 18000, (file, i, j, "too few opaque pixels")
                if j * 4 + i < 10:
                    assert abs(bottom - floor(384 * 0.9)) <= 5, (file, i, j, "foot alignment", bottom)
        print(f"{name:<7} 12 unique poses, clear border >= {min(map(min, boxes))} px")


if __name__ == "__main__":
    audit()
