#!/usr/bin/env python3
# The water meshes whose pattern flows along their own texture coordinates: writes engine/asset/water_flow.inc.
#   water_flow.py "Skyrim - Meshes.bsa" MESHES.OSK... water_flow.inc          MESHES.OSK: meshes.osk of the converted data
# The original marks them in BSWaterShaderProperty (bit 8 of its water flags, "Vertex UV"); all other water flows in the
# directions of the world that its type (WATR) names. The converter keeps the coordinates but not the mark, so the game asks
# this list (asset/resource.c, water_flow_patch).
import re
import struct
import sys
import zlib

VERTEX_UV = 0x100


def archive(path):
    """name -> content of the .nif files of a BSA (Skyrim, version 104)"""
    f = open(path, 'rb')
    _, _, off, flags, folders, _, _, names, _ = struct.unpack('<4s8I', f.read(36))
    f.seek(off)
    counts = [struct.unpack('<QII', f.read(16))[1] for _ in range(folders)]
    files = []
    for n in counts:
        folder = f.read(f.read(1)[0])[:-1].decode('latin1')
        files += [[folder, *struct.unpack('<QII', f.read(16))[1:]] for _ in range(n)]
    for (folder, size, at), name in zip(files, f.read(names).split(b'\0')):
        if not name.lower().endswith(b'.nif'):
            continue
        back = f.tell()
        f.seek(at)
        b = f.read(size & 0x3fffffff)
        f.seek(back)
        if flags & 0x100:
            b = b[1 + b[0]:]
        if bool(flags & 4) ^ bool(size & 0x40000000):
            b = zlib.decompress(b[4:])
        yield (folder + '\\' + name.decode('latin1')).lower().replace('\\', '/'), b


def water_flags(b):
    """The water flags of every BSWaterShaderProperty of a NIF."""
    p = b.index(b'\n') + 1
    blocks = struct.unpack_from('<I', b, p + 9)[0]
    p += 17
    for _ in range(3):
        p += 1 + b[p]
    types = []
    n = struct.unpack_from('<H', b, p)[0]
    p += 2
    for _ in range(n):
        ln = struct.unpack_from('<I', b, p)[0]
        types.append(b[p + 4:p + 4 + ln])
        p += 4 + ln
    of = struct.unpack_from('<%dH' % blocks, b, p)
    p += 2 * blocks
    size = struct.unpack_from('<%dI' % blocks, b, p)
    p += 4 * blocks
    n = struct.unpack_from('<I', b, p)[0]
    p += 8
    for _ in range(n):
        p += 4 + struct.unpack_from('<I', b, p)[0]
    p += 4 + 4 * struct.unpack_from('<I', b, p)[0]
    for k in range(blocks):
        if types[of[k] & 0x7fff] == b'BSWaterShaderProperty':
            extra = struct.unpack_from('<i', b, p + 4)[0]
            yield struct.unpack_from('<H', b, p + 8 + 4 * extra + 4 + 24)[0]
        p += size[k]


def pak(path):
    """name -> key of the entries of a .osk file"""
    f = open(path, 'rb')
    n, _, toc, no, ns = struct.unpack('<IIQQQ', f.read(40)[8:])
    f.seek(toc)
    entries = list(struct.iter_unpack('<QQIIHHI', f.read(n * 32)))
    f.seek(no)
    names = f.read(ns)
    return {names[e[6]:names.index(b'\0', e[6])].decode('latin1'): e[0] for e in entries if e[6] != 0xffffffff}


def main():
    flows = set()
    for name, b in archive(sys.argv[1]):
        if b'BSWaterShaderProperty' in b[:6000] and any(f & VERTEX_UV for f in water_flags(b)):
            flows.add(name)
    keys = {}
    for path in sys.argv[2:-1]:
        for name, key in pak(path).items():
            if re.sub(r'@[0-9a-f]{8}(?=\.nif$)', '', name) in flows:
                keys[key] = name
    with open(sys.argv[-1], 'w') as f:
        f.write('/* made by amiga/pc/water_flow.py: water that flows along its own texture coordinates; @ = the type of water */\n')
        for key, name in sorted(keys.items()):
            f.write('0x%016xull, /* %s */\n' % (key, name))
    missing = flows - {re.sub(r'@[0-9a-f]{8}(?=\.nif$)', '', n) for n in keys.values()}
    print(len(flows), 'meshes flow along their coordinates,', len(keys), 'entries; not in the data:', sorted(missing))


if __name__ == '__main__':
    main()
