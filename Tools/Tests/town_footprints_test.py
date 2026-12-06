"""Check the board's C++ projections against the real sprite alpha (no UE required)."""
import json
import os
from pathlib import Path
import subprocess
import tempfile

from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
PUBLIC = ROOT / 'Plugins/SimpsonsGame/Source/SimpsonsGame/Public'
ART = ROOT / 'ArtSource'
PROBE = r"""
#include "TownFootprints.h"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace TownFootprints;
int main()
{
    for (int k = 0; k <= 10; ++k)
    {
        if (k == 0 || k == 10)
        {
            assert(!Contains(k, 75, 40, 0, 0) && Place(k, 75, 40).W == 0);
            continue;
        }
        const auto b = Place(k, 75, 40);
        assert(!Contains(k, 0, 40, 0, 0) && !Contains(k, 75, 0, 0, 0));
        std::printf("%d %d %d %.8f %.8f %.8f %.8f %.8f %.8f", k, Buildings[k-1].Width,
            Buildings[k-1].Height, b.X, b.Y, b.W, b.H, b.Shear, b.Top);
        for (int r = 0; r < 16; ++r)
        {
            unsigned mask = 0;
            for (int c = 0; c < 16; ++c)
            {
                const float u = b.W * (float(c) + .5f) / 16.f;
                const float v = b.H * (float(r) + .5f) / 16.f;
                const float x = b.X + u, y = b.Y + v + b.Shear * u;
                const bool inside = Contains(k, 75, 40, x, y);
                if (inside) mask |= 1u << c;
                // All zoom steps and an anisotropic widget transform.
                for (int i = 0; i <= 7; ++i)
                {
                    const float sx = 1.f + .16f * float(i), sy = i == 7 ? 1.33f : sx;
                    const auto a = Place(k, 75 * sx, 40 * sy);
                    assert(std::abs(a.X - b.X * sx) < .0001f && std::abs(a.Y - b.Y * sy) < .0001f);
                    assert(std::abs(a.W - b.W * sx) < .0001f && std::abs(a.H - b.H * sy) < .0001f);
                    assert(std::abs(a.Shear * sx - b.Shear * sy) < .0001f);
                    assert(inside == Contains(k, 75 * sx, 40 * sy, x * sx, y * sy));
                }
            }
            std::printf(" %u", mask);
        }
        std::puts("");
    }
}
"""


def probe():
    with tempfile.TemporaryDirectory() as temp:
        work = Path(temp)
        source = work / 'probe.cpp'
        source.write_text(PROBE, encoding='ascii')
        binary = work / ('probe.exe' if os.name == 'nt' else 'probe')
        compiler = os.environ.get('CXX') or ('cl' if os.name == 'nt' else 'c++')
        if Path(compiler).stem.lower() in ('cl', 'clang-cl'):
            flags = ['/nologo', '/std:c++20', '/EHsc', '/I' + str(PUBLIC), '/Fe' + str(binary)]
        else:
            flags = ['-std=c++20', '-Wall', '-Wextra', '-Werror', '-I', str(PUBLIC), '-o', str(binary)]
        subprocess.run([compiler, *flags, str(source)], cwd=work, check=True)
        return subprocess.check_output([str(binary)], cwd=work, text=True).splitlines()


def fit(points):
    """Fit an edge to the non-rounded part of the painted plinth."""
    mx = sum(x for x, _ in points) / len(points)
    my = sum(y for _, y in points) / len(points)
    slope = sum((x - mx) * (y - my) for x, y in points) / sum((x - mx)**2 for x, _ in points)
    return slope, my - mx * slope


def inspect(row, crop, pixels):
    values = row.split()
    kind, w, h = map(int, values[:3])
    x0, y0, width, height, shear, top = map(float, values[3:9])
    masks = list(map(int, values[9:]))
    left, upper, right, lower = crop['xyxy']
    assert (kind, w, h) == (crop['kind'], right-left, lower-upper)
    sx, sy = width / w, height / h
    coverage = [0] * 256
    opaque = [0] * 256
    columns = []
    base = []
    for i in range(w):
        hits = []
        for j in range(h):
            cell = ((j*16+8)//h)*16 + (i*16+8)//w
            coverage[cell] += 1
            if pixels[left+i, upper+j][3] >= 128:
                opaque[cell] += 1
                hits.append(j)
        if not hits:
            continue
        x = x0 + i*sx
        y = y0 + shear*i*sx
        # Bound the *entire* opaque pixel, including its sheared lower-right corner.
        lo, hi = y + sy*hits[0], y + sy*(hits[-1]+1) + shear*sx
        columns.append((x, x+sx, lo, hi))
        if kind != 5 or hits[-1] >= 349:  # hanging tyre and leaves are not the tree's base
            base.append((x, hi-shear*sx))
    for cell, count in enumerate(opaque):
        bit = bool(masks[cell//16] & (1 << (cell%16)))
        assert bit == (4*count >= coverage[cell]), ('hit mask', kind, cell)
    assert abs(min(c[2] for c in columns) - top) < .25, ('top', kind)
    # The grass ends at radius 58. Require a margin around every contact pixel.
    radius = max(abs(x) + abs(y)/(40/75) for x, y in base)
    assert radius < 55, ('street overlap', kind, radius)
    if kind == 5:
        assert abs((base[0][0] + base[-1][0])/2) < 1
        assert abs((base[0][1] + base[-1][1])/2) < 1
    else:
        peak = max(range(len(base)), key=lambda i: base[i][1])
        a, b = fit(base[10:peak-12])
        c, d = fit(base[peak+20:-8])
        assert abs(a-40/75) < .015 and abs(c+40/75) < .015, ('street angles', kind, a, c)
        lx, rx = base[0][0], base[-1][0]
        assert abs((lx+rx)/2) < .1 and abs((a*lx+b+c*rx+d)/2) < .25, ('off centre', kind)
    return columns


def clear(rear, front, dx, dy):
    """Sweep through two projected column envelopes, allowing no overlap."""
    i = j = 0
    while i < len(rear) and j < len(front):
        l, r, _, bottom = rear[i]
        u, v, top, _ = front[j]
        if l < v+dx and u+dx < r and bottom >= top+dy:
            return False
        if r < v+dx:
            i += 1
        else:
            j += 1
    return True


if __name__ == '__main__':
    regions = json.loads((ART / 'TownManifest.json').read_text(encoding='utf-8'))['regions']
    rows = probe()
    assert len(rows) == len(regions) == 9
    with Image.open(ART / 'TownBuildings.png') as sheet:
        envelopes = [inspect(row, region, sheet.load()) for row, region in zip(rows, regions)]
    for a, rear in enumerate(envelopes, 1):
        for b, front in enumerate(envelopes, 1):
            for offset in ((75, 40), (-75, 40), (0, 80)):
                assert clear(rear, front, *offset), ('sprite overlap', a, b, offset)
    print('Town footprints passed: 9 atlas crops, 243 neighbour pairs, all zoom steps and 2,304 hit cells.')
