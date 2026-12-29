#!/usr/bin/env python3
# The blocks of distant objects (.bto) with a part whose texture has holes: writes engine/asset/lod_holes.inc.
#   lod_holes.py DATA lod_holes.inc          DATA: a folder with meshes_lodblk.osk, textures.osk, textures_tail.osk (little endian)
# The converted blocks do not say that the game cuts these holes out: they came out black. One triangle in 25 has any, and testing
# every pixel of a mountain costs a tiled GPU a lot, so the game asks this list first (asset/resource.c, lod_holes_patch).
import os
import struct
import sys

import numpy as np


def pak(path):
    f = open(path, 'rb')
    n, _, toc, no, ns = struct.unpack('<IIQQQ', f.read(40)[8:])
    f.seek(toc)
    ents = list(struct.iter_unpack('<QQIIHHI', f.read(n * 32)))
    f.seek(no)
    names = f.read(ns) if no else b''
    return f, {e[0]: (e[1], e[2], names[e[6]:names.index(b'\0', e[6])].decode('latin1') if names and e[6] != 0xffffffff else '') for e in ents}


def holes(b):
    """Which texels of an OSKT texture's largest level are cut out (None: its format has no alpha)."""
    w, h, _, fmt, linear = struct.unpack_from('<HHBBB', b, 8)
    data, mip0 = struct.unpack_from('<I', b, 20)[0], struct.unpack_from('<I', b, 28)[0]
    if fmt not in (2, 3):
        return None
    bw, bh = (w + 3) // 4, (h + 3) // 4
    blocks = np.frombuffer(b, np.uint8, bw * bh * 16, data + mip0).reshape(-1, 16)
    bits = np.zeros(len(blocks), np.uint64)
    for i in range(8 if fmt == 2 else 6):
        bits |= blocks[:, i + (0 if fmt == 2 else 2)].astype(np.uint64) << np.uint64(8 * i)
    if fmt == 2:
        alpha = np.stack([(bits >> np.uint64(4 * k) & np.uint64(15)).astype(int) * 17 for k in range(16)], 1)
    else:
        a0, a1 = blocks[:, 0].astype(int), blocks[:, 1].astype(int)
        more = np.stack([a0, a1] + [((7 - k) * a0 + k * a1) // 7 for k in range(1, 7)], 1)
        less = np.stack([a0, a1] + [((5 - k) * a0 + k * a1) // 5 for k in range(1, 5)] + [a0 * 0, a0 * 0 + 255], 1)
        pal = np.where((a0 > a1)[:, None], more, less)
        alpha = np.stack([pal[np.arange(len(pal)), (bits >> np.uint64(3 * k) & np.uint64(7)).astype(int)] for k in range(16)], 1)
    x, y = np.meshgrid(np.arange(bw), np.arange(bh))
    if linear:
        at = y * bw + x
    else:  # Morton order, y in the low bit; the longer side goes on above it
        k = min(bw, bh).bit_length() - 1
        at = (x if bw > bh else y) >> k << 2 * k
        for i in range(k):
            at = at | (y >> i & 1) << 2 * i | (x >> i & 1) << 2 * i + 1
    out = alpha[at]
    return out.reshape(bh, bw, 4, 4).swapaxes(1, 2).reshape(bh * 4, bw * 4) < 128


def main():
    data, out = sys.argv[1:]
    f, blocks = pak(os.path.join(data, 'meshes_lodblk.osk'))
    tex = {}
    for p in ('textures.osk', 'textures_tail.osk'):
        g, t = pak(os.path.join(data, p))
        for k, v in t.items():
            tex.setdefault(k, (g, v))
    cut = {}
    at = np.random.RandomState(1).rand(48, 2)
    at[at.sum(1) > 1] = 1 - at[at.sum(1) > 1]
    at = np.vstack([at, [[0, 0], [1, 0], [0, 1], [.33, .33]]])
    found, all_tris, cut_tris, n = [], 0, 0, 0
    for key, (off, size, name) in blocks.items():
        if not name.endswith('.bto'):
            continue
        n += 1
        f.seek(off)
        b = f.read(size)
        nv, ni, ns, _, stride = struct.unpack_from('<IIHHH', b, 8)
        so, mo, vo, io = struct.unpack_from('<4I', b, 88)
        idx = np.frombuffer(b, '<u2', ni, io)
        uv = np.frombuffer(b, np.uint8, nv * stride, vo).reshape(nv, stride)[:, 12:16].copy().view('<f2').astype(np.float32)
        hit = 0
        for s in range(ns):
            first, _, i0, ic, mat = struct.unpack_from('<IIIIH', b, so + 36 * s)
            k = struct.unpack_from('<Q', b, mo + 112 * mat)[0]
            u = struct.unpack_from('<4f', b, mo + 112 * mat + 48)
            if k not in cut:
                g, v = tex.get(k, (None, None))
                if g:
                    g.seek(v[0])
                cut[k] = holes(g.read(v[1])) if g else None
            if cut[k] is None:
                continue
            q = uv[idx[i0:i0 + ic].reshape(-1, 3).astype(int) + first] * np.array(u[2:]) + np.array(u[:2])
            p = q[:, 0, None] + at[None, :, 0, None] * (q[:, 1] - q[:, 0])[:, None] + at[None, :, 1, None] * (q[:, 2] - q[:, 0])[:, None]
            h, w = cut[k].shape
            open_ = cut[k][np.floor(p[..., 1] * h).astype(int) % h, np.floor(p[..., 0] * w).astype(int) % w].mean(1) > 0.04
            all_tris += len(q)
            cut_tris += int(open_.sum())
            hit += int(open_.sum())
        if hit:
            found.append(key & 0xffffffff)
    assert len(set(found)) == len(found)
    found.sort()
    with open(out, 'w') as o:
        o.write('/* made by amiga/pc/lod_holes.py: the lower half of the keys of the distant blocks with holes, sorted */\n')
        for i in range(0, len(found), 12):
            o.write(' '.join('0x%08x,' % k for k in found[i:i + 12]) + '\n')
    print(f'{len(found)} of {n} blocks, {cut_tris} of {all_tris} triangles')


main()
