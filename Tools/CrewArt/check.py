"""Check the original crew sprites in place. Requires Pillow and Python 3.10+."""
from hashlib import sha256
from pathlib import Path
from sys import argv
from PIL import Image

path = Path(argv[1]) if len(argv) > 1 else Path(__file__).resolve().parents[2] / "ArtSource" / "Crew_Cast.png"
cast = ("Sprinkle", "Sparky", "Buster", "Penny", "Taffy", "Otto Jr.", "Dottie")
colors = ("ff6daa", "21bd79", "ff8c18", "24d4d4", "af56ed", "2985ef", "ed2c4e")
margin = 256
images = set()
with Image.open(path) as atlas:
    if atlas.mode != "RGBA" or atlas.size != (2048, 1792):
        raise SystemExit(f"Expected 2048x1792 RGBA, got {atlas.mode} {atlas.size}")
    for row, name in enumerate(cast):
        contact_widths = []
        for frame in range(8):
            x, y = frame*256, row*256
            spr = atlas.crop((x, y, x+256, y+256))
            alpha = spr.getchannel("A")
            where = f"{name}, frame {frame}"
            if not alpha.getbbox() or alpha.histogram()[255] < 9000:
                raise SystemExit(f"{where} is missing or too faint")
            a,b,c,d = alpha.getbbox()
            pad = min(a,b,256-c,256-d)
            margin = min(pad,margin)
            if pad < 10 or not 239 <= d <= 242:
                raise SystemExit(f"{where} breaks the gutter or baseline at {alpha.getbbox()}")
            shoe = alpha.crop((0,230,256,242)).getbbox()
            contact_widths.append(shoe[2] - shoe[0])
            if not 60 <= shoe[0] <= 140 or not 100 <= shoe[2] <= 200:
                raise SystemExit(f"{where} shifted off the intended foot pivot")
            if not frame:
                swatch = tuple(bytes.fromhex(colors[row] + "ff"))
                histogram = dict((p,n) for n,p in spr.getcolors(65536))
                if histogram.get(swatch,0)<50:
                    raise SystemExit(f"{where} lacks its costume colour. Check row order.")
            sig = sha256(spr.tobytes()).digest()
            if sig in images:
                raise SystemExit(f"{where} repeats an existing drawing")
            images.add(sig)
        if min(contact_widths[1],contact_widths[3]) <= 2*max(contact_widths[2],contact_widths[4]):
            raise SystemExit(f"{name} walk no longer alternates planted and passing feet")
print(f"PASS crew cast, {len(images)} unique poses, {margin}px minimum gutter and {len(cast)} grounded walk cycles.")
