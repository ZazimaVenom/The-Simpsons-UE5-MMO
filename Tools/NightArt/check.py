"""Read-only Night_Icons atlas smoke checks. Run with Python 3 and Pillow."""
from hashlib import sha256
from pathlib import Path
from sys import argv
from PIL import Image

path = Path(argv[1]) if len(argv) > 1 else Path(__file__).resolve().parents[2] / "ArtSource" / "Night_Icons.png"
with Image.open(path) as sheet:
    if sheet.size != (2048, 1280) or sheet.mode != "RGBA":
        raise SystemExit(f"Unexpected format {sheet.mode} {sheet.size}")
    hashes = set()
    min_margin = 256
    for i in range(40):
        x, y = i % 8 * 256, i // 8 * 256
        sprite = sheet.crop((x, y, x+256, y+256))
        a = sprite.getchannel("A")
        if not a.getbbox() or a.getextrema()[1] < 160:
            raise SystemExit(f"Missing or too faint at cell {i}")
        l, t, r, b = a.getbbox()
        margin = min(l, t, 256-r, 256-b)
        if margin < 6:
            raise SystemExit(f"Insufficient transparency at cell {i} ({margin}px)")
        min_margin = min(min_margin, margin)
        if i in (8, 29, 32, 33, 34, 35) and a.getpixel((128, 128)):
            raise SystemExit(f"Doughnut aperture is covered at cell {i}")
        digest = sha256(sprite.tobytes()).digest()
        if digest in hashes:
            raise SystemExit(f"Duplicate at cell {i}")
        hashes.add(digest)
print(f"{len(hashes)} unique sprites, {min_margin}px minimum gutter, all six doughnut pivots clear.")
