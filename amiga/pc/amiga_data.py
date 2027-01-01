# The Riverwood data for AmiTESV, cut out of what OpenSK-Vita's converter made from your own Skyrim.
# Runs with the converter's own Python (nothing else is needed): python amiga_data.py [--whole] [converted folder [new folder]]
# With --whole it is the whole game: every place, person and sound stays, only the textures get smaller and the unused ones go.
# Which entries are kept: rules by name and place (steps 1, 3 and 5), the short list keys.txt (keys that test walks read
# and no rule names), and whatever all these name in turn (step 4).
import array, bisect, collections, csv, json, os, re, shutil, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
CUT = ['voices_quests', 'voices_generic', 'textures', 'meshes', 'music', 'world_tamriel', 'actors_npc', 'actors_npc_tex',
       'meshes_lodblk', 'voices', 'sounds', 'navmesh', 'worlds', 'collision', 'actors_static_tex', 'interiors']
CUT = [c + '.osk' for c in CUT]
SOUND = ('voices_generic.osk', 'voices_quests.osk', 'voices_dlc.osk', 'music.osk', 'sounds.osk', 'voices.osk')
SHRINK = ['menu_textures.osk', 'chargen_tex.osk', 'particles_tex.osk', 'magicfx_tex.osk', 'wardrobe_tex.osk', 'snow_tex.osk']  # kept whole, textures made smaller
LOAD_ART = 12       # models of the loading screens (the game picks one of those that are there)
MAX_TEX = 256       # longest side of a texture; menus, atlases of the distance and cube maps stay as they are
MOUNTED = ['chargen_tex', 'textures', 'menu_textures', 'menu_lock_tex', 'menu_books_tex', 'menu_notes_tex', 'stars_tex', 'skyfx',
           'snow_tex', 'worldmap', 'particles_tex', 'magicfx_tex', 'actors_npc_tex', 'actors_npc_fix_tex', 'actors_static_tex', 'wardrobe_tex',
           'player_skin']
MOUNTED = {f + '.osk': i for i, f in enumerate(MOUNTED)}  # the order the game opens them in: of two copies the last is used
OPTIONAL = ('voices_generic.osk', 'voices_quests.osk')
WHOLE_ONLY = ('voices_dlc.osk',)  # what people say in the add-ons
PART = ['anims.osk', 'doors.osk', 'menu_meshes.osk', 'actorlod.osk']  # kept but for what far places need
TEXTURES = ['textures.osk', 'actors_npc_tex.osk', 'actors_static_tex.osk']  # what --whole writes anew, besides SHRINK
WHOLE = 'whole.txt'  # tells the game that the data are not for Riverwood only (app.c, stage_only)
PATCH = ('textures_tail.osk', 'atsolid.osk', 'lodsnow.osk')
NEED = CUT + PART[:1] + PART[3:] + list(PATCH) + ['records.osk', 'scripts.osk', 'actors.osk', 'hud.osk', 'menus.osk', 'hudmenu.oswf',
                            'actors_placements.csv']
ACTORS = 'dragon|dwarven|falmer|giant|mammoth|chaurus|draugr|werewolf|vampire|hagraven|spriggan|troll|ice|sabre|horker|' \
         'frost|atronach|wisp|skeleton|dremora|slaughter|alduin|paarthurnax|odahviing|charus|eyeofmagnus'
SKIP = {  # never needed in Riverwood, whoever names it
    'music.osk': r'music/(town/mus_town_|tavern/mus_tavern_0[345]|combat/mus_combat_(boss|04|06)|explore/mus_explore_(day_09|night_06)|'
                 r'special/mus_(maintheme|intro|special_cart))',  # the longest pieces; each kind of music keeps others
    'voices.osk': r'(?!.*(guard|soldier)/).*/(voicepowers|dialoguewh)[^/]*$',  # words of shouts, people of Whiterun
    'sounds.osk': r'sound/fx/(amb[rt]?/(dungeon|glacier|ship|civilwar)|voc/dragonshout|obj/eyeofmagnus|mag/flamesdragon)',
    'anims.osk': r'meshes/actors/(dragon|dwarven|falmer|giant|mammoth|chaurus|draugr|werewolf|hagraven|spriggan|troll|icewraith|'
                 r'horker|atronach|wisp|witchlight|slaughterfish)',
}


class Stop(Exception):
    pass


def u64(b):
    a = array.array('Q')
    a.frombytes(b[:len(b) - len(b) % 8])
    if sys.byteorder == 'big':
        a.byteswap()
    return a


def load(p):
    """header, entries (key, place, size, ., type, ., name), names"""
    with open(p, 'rb') as f:
        h = f.read(64)
        _m, _v, _hs, n, _fl, toc, no, ns, _b = struct.unpack('<IHHIIQQQI', h[:44])
        f.seek(toc)
        entries = list(struct.iter_unpack('<QQIIHHI', f.read(n * 32)))
        names = b''
        if no:
            f.seek(no)
            names = f.read(ns)
    out = []
    for e in entries:
        s = ''
        if e[6] != 0xffffffff and names:
            s = names[e[6]:names.index(b'\0', e[6])].decode('latin1').lower().replace('\\', '/')
        out.append(s)
    return h, entries, out


def texture_drop(b):
    """how many of the largest levels go; 0 = leave the texture alone"""
    magic, _v, flags, w, h, mips, fmt, layout, cls = struct.unpack_from('<4sHHHHBBBB', b)
    if magic != b'OSKT' or flags & 1 or layout != 0 or cls in (5, 6) or w & w - 1 or h & h - 1:
        return 0
    n = 0
    while n + 1 < mips and max(w, h) >> n > MAX_TEX:
        n += 1
    return n


def shrink_texture(b):
    """the texture without its largest levels: they are stored one after the other, the largest first"""
    n = texture_drop(b)
    if not n:
        return b
    h = bytearray(b[:128])
    w, t, mips = *struct.unpack_from('<HH', b, 8), b[12]
    start, size = struct.unpack_from('<II', b, 20)
    off = struct.unpack_from('<16I', b, 28)
    struct.pack_into('<HHB', h, 8, max(1, w >> n), max(1, t >> n), mips - n)
    struct.pack_into('<II', h, 20, 128, size - off[n])
    struct.pack_into('<16I', h, 28, *([o - off[n] for o in off[n:mips]] + [0] * (16 - mips + n)))
    struct.pack_into('<I', h, 92, size - off[n])
    return bytes(h) + b[start + off[n]:start + size]


def materials(b):
    """per material: the textures the Amiga draws with, and the others it names (engine/asset/resource.c, OSK_AMIGA)"""
    if b[:4] != b'OSKM':
        return
    count, at = struct.unpack_from('<H', b, 18)[0], struct.unpack_from('<I', b, 92)[0]
    for i in range(count):
        diffuse, normal, glow, env, mask, flags, cls = struct.unpack_from('<5QIB', b, at + i * 112)
        used, other = {diffuse, glow}, {normal, env, mask}
        if cls in (6, 11) or flags & 1 << 14 or cls == 8 and flags & 1 << 16:
            used.add(normal)
        if flags & 3 << 21:
            used.add(mask)
        elif cls == 9:
            used.add(env)
        yield used, other - used


def check(src):
    if not os.path.isdir(src):
        raise Stop('This folder does not exist: ' + src)
    miss = [f for f in NEED if f not in OPTIONAL and not os.path.isfile(os.path.join(src, f))]
    if miss:
        raise Stop('Files are missing in ' + src + '\n' + ', '.join(miss[:8]) + (' ...' if len(miss) > 8 else '') +
                   '\nPlease start the conversion again and let it run to its end.')


def riverwood(src, paks, cut, part, E, N, where, byname, known, skip, keep, todo, add, files):
    """puts into keep what the place, its people and all these name need"""
    # 1 the place, its sounds and things
    near = lambda x, y, r: abs(x - 5) <= r and abs(y + 11) <= r
    for f in cut:
        for i, s in enumerate(N[f]):
            m = re.match(r'(cell|cellx|terrain):tamriel:(-?\d+),(-?\d+)$', s)
            if m and near(int(m[2]), int(m[3]), 6 if m[1] == 'terrain' else 4):
                add(f, i)
            m = re.match(r'nav:0000003c:(-?\d+),(-?\d+)$', s)
            if m and near(int(m[1]), int(m[2]), 7):
                add(f, i)
            if re.match(r'nav:interior:000(133c[6-9a]|1cb84)$', s) or re.match(r'cellx?:interior:riverwood', s):
                add(f, i)
            if re.match(r'(grass|water|world|treelod):', s):
                add(f, i)
            if f == 'meshes.osk' and (
                    re.match(r'meshes/(weapons|armor|clothes|furniture|plants|effects|water|sky|actors|magic|critters)/', s) or
                    s.startswith('meshes/clutter/') and E[f][i][2] < 60000):
                add(f, i)
            if f == 'sounds.osk' and not re.match(r'sound/fx/(qst|trp)/', s) and not re.match(r'sound/fx/npc/(' + ACTORS + ')', s):
                add(f, i)
            if f == 'music.osk' and (re.match(r'music/(town|tavern|reward|stinger|reveal|combat|special)/', s) or
                                     s.startswith('music/explore/forestpine') or s.startswith('music/mus_levelup')):
                add(f, i)
            if f == 'voices.osk' and not re.search(r'/(mq\d|dialoguewhiterun|whiterun|dialoguecw|cw|dialoguehelgen|c0\d|dragon)[^/]*$', s):
                add(f, i)
            if f == 'voices_quests.osk' and re.search(r'/(ms13|freeformri|dialogueriverw)', s):
                add(f, i)
    for f in paks:  # copies of what a whole pak holds: which one is used depends on the order they are mounted in
        if f not in cut and f not in SOUND:
            for e in E[f]:
                for g, j in where[e[0]]:
                    if g in cut and e[4] in (1, 2):
                        add(g, j)
    # 2 what test walks read besides
    with open(os.path.join(HERE, 'keys.txt')) as t:
        for l in t:
            for w in where.get(int(l, 16), ()):
                if w[0] in cut:
                    add(*w)
    # 3 who lives there and passes by
    with open(os.path.join(src, 'actors_placements.csv'), encoding='latin1', newline='') as t:
        for r in csv.DictReader(t):
            if int(r['world'] or '0', 16) == 0x3c and abs(float(r['x']) - 21600) < 20000 and abs(float(r['y']) + 45000) < 20000 or \
                    r['cell'].lower() in ('000133c6', '000133c7', '000133c8', '000133c9', '000133ca', '0001cb84'):
                for m in r['meshes'].lower().replace('\\', '/').split(';'):
                    tint = m.replace('facegeom', 'facetint').replace('meshes/', 'textures/', 1).replace('.nif', '.dds')
                    for s in (m, tint):
                        for w in byname.get(s, ()):
                            if w[0] in cut:
                                add(*w)
    # 4 what all these name in turn, and the solid shapes of the kept models
    while todo:
        f, i = todo.pop()
        e, s = E[f][i], N[f][i]
        if s.startswith('meshes/'):
            for w in byname[s]:
                if w[0] == 'collision.osk':
                    add(*w)
        if e[4] in (2, 11) or re.match(r'(grass|water|world|treelod|nav):', s) or f == 'sounds.osk':
            continue
        files[f].seek(e[1])
        b = files[f].read(e[2])
        for o in (0, 4):
            for k in known.intersection(u64(b[o:])):
                for w in where[k]:
                    if w[0] in cut:
                        add(*w)
    kept = {N[f][i] for f, i in keep if f == 'meshes.osk'}
    for i, s in enumerate(N['collision.osk']):  # variants "name@number.nif"
        if re.sub(r'@[0-9a-f]{8}', '', s) in kept:
            add('collision.osk', i)
    # 5 whole paks but for what far places need
    for f in part[:-1]:
        keep.update((f, i) for i in range(len(E[f])) if (f, i) not in skip)
    far = lambda s: byname[s] and not any(w in keep or w[0] not in cut + part for w in byname[s])
    keep -= {('doors.osk', i) for i, s in enumerate(N.get('doors.osk', ())) if '.nif#' in s and far(s.split('#')[0])}
    art = [i for i, s in enumerate(N.get('menu_meshes.osk', ())) if '/loadscreenart/' in s]
    keep -= {('menu_meshes.osk', i) for n, i in enumerate(sorted(art, key=lambda i: E['menu_meshes.osk'][i][2])) if n >= LOAD_ART}
    left = {E[f][i][0] for f, i in keep} | {e[0] for f in paks if f not in cut + part for e in E[f]}
    with open(os.path.join(src, 'actorlod.osk'), 'rb') as t:  # one entry a mesh, which its header names
        for i, e in enumerate(E['actorlod.osk']):
            t.seek(e[1] + 8)
            if struct.unpack('<Q', t.read(8))[0] in left:
                keep.add(('actorlod.osk', i))


def select(src, whole=False):
    paks = sorted(f for f in os.listdir(src) if f.endswith('.osk') and open(os.path.join(src, f), 'rb').read(4) == b'OSKP')
    cut = [f for f in (TEXTURES if whole else CUT) if f in paks]
    H, E, N = {}, {}, {}
    where, byname = collections.defaultdict(list), collections.defaultdict(list)
    for f in paks:
        H[f], E[f], N[f] = load(os.path.join(src, f))
        for i, e in enumerate(E[f]):
            where[e[0]].append((f, i))
            if N[f][i]:
                byname[N[f][i]].append((f, i))
    skip = {(f, i) for f in SKIP if f in E for i, s in enumerate(N[f]) if re.match(SKIP[f], s)}
    known = {k for k, w in where.items() if any(f not in SOUND for f, _ in w)}
    keep, todo = set(), []

    def add(f, i):
        if (f, i) in keep:
            return
        for w in where[E[f][i][0]]:  # a key in several paks: every copy, the one mounted last is used
            if w[0] in cut and w not in keep and w not in skip:
                keep.add(w)
                todo.append(w)

    files = {f: open(os.path.join(src, f), 'rb') for f in cut}
    part = [] if whole else [f for f in PART if f in paks]
    if whole:
        keep.update((f, i) for f in cut for i in range(len(E[f])))
    else:
        riverwood(src, paks, cut, part, E, N, where, byname, known, skip, keep, todo, add, files)
    # 6 textures that the kept models name but the Amiga never draws with (nearly all normal and environment maps)
    shrink = [f for f in SHRINK if f in paks]
    keep.update((f, i) for f in shrink for i in range(len(E[f])))
    cut = cut + shrink + part
    here = lambda f, i: f not in cut or (f, i) in keep
    allf = dict(files, **{f: open(os.path.join(src, f), 'rb') for f in paks if f not in files})

    def data(f, i):
        allf[f].seek(E[f][i][1])
        return allf[f].read(E[f][i][2])

    used, other, blobs = set(), set(), []
    for f in paks:
        if f in SOUND or f in PATCH:
            continue
        for i, e in enumerate(E[f]):
            if not here(f, i) or e[4] in (2, 8, 9, 10, 11, 12):
                continue
            if e[4] == 1:
                for u, o in materials(data(f, i)):
                    used |= u
                    other |= o
            else:
                blobs.append((f, i))
    other -= used
    named = collections.defaultdict(set)
    for f, i in blobs:
        b = data(f, i)
        for o in (0, 4):
            named[f] |= other.intersection(u64(b[o:]))
    other -= set().union(*named.values())
    drop = {(f, i) for f, i in keep if E[f][i][4] == 2 and E[f][i][0] in other}
    keep -= drop
    if os.environ.get('AMIGA_DATA_LOG'):
        print('left out:', len(drop), 'textures,', sum(E[f][i][2] for f, i in drop) // 1000000, 'MB; named elsewhere:',
              {f: len(v) for f, v in named.items() if v})
    # 7 textures that several files have: only the copy that is used
    copies, same, n = collections.defaultdict(list), {}, 0
    for f in MOUNTED:
        for i, e in enumerate(E.get(f, ())):
            if e[4] == 2 and here(f, i):
                copies[e[0]].append((f, i))
    for k, w in copies.items():
        last = data(*w[-1]) if len(w) > 1 else b''
        for f, i in w[:-1]:
            if data(f, i) == last:
                same[k, E[f][i][1]] = E[w[-1][0]][w[-1][1]][1]
            if f in cut:
                keep.discard((f, i))
                n += E[f][i][2]
    if os.environ.get('AMIGA_DATA_LOG'):
        print('double:', n // 1000000, 'MB before they get smaller')
    return cut, H, E, keep, known, allf, same


def tails(b, moved, whole, same):
    """textures_tail.osk for the new places and sizes, without the textures that are gone"""
    at = struct.unpack_from('<Q', b, struct.unpack_from('<Q', b, 16)[0] + 8)[0]
    n, eo, do, _ds = struct.unpack_from('<4I', b, at + 8)
    rows = []
    for i in range(n):
        r = bytearray(b[at + eo + i * 48:at + eo + i * 48 + 48])
        key, off, _size, to, ts = struct.unpack_from('<QQIII', r)
        off = same.get((key, off), off)
        struct.pack_into('<Q', r, 8, off)
        if (key, off) in moved:
            new, new_size, lost, full = moved[key, off]
            if lost > r[42]:
                continue
            struct.pack_into('<QI', r, 8, new, new_size)
            if lost:
                w, h = struct.unpack_from('<HH', r, 32)
                struct.pack_into('<I', r, 28, full)
                struct.pack_into('<HH', r, 32, max(1, w >> lost), max(1, h >> lost))
                r[38] -= lost
                r[42] -= lost
                struct.pack_into('<I', r, 44, 128)
        elif (key, off) not in whole:
            continue
        rows.append((r, b[at + do + to:at + do + to + ts]))
    d = bytearray()
    for r, t in rows:
        d += b'\0' * (-len(d) % 16)
        struct.pack_into('<I', r, 20, len(d))
        d += t
    head = bytearray(b[at:at + 64])
    end = 64 + 48 * len(rows)
    start = end + -end % 64
    struct.pack_into('<4I', head, 8, len(rows), 64, start, len(d))
    body = bytes(head) + b''.join(bytes(r) for r, _t in rows) + b'\0' * (start - end) + bytes(d)
    return body


def write(src, dst, sel, say=print, whole_game=False):
    cut, H, E, keep, known, files, same = sel
    moved, total = {}, 0
    names = [f for f in sorted(os.listdir(src)) if f.endswith(('.osk', '.oswz')) or
             f.endswith('.oswf') and not os.path.isfile(os.path.join(src, f[:-1] + 'z'))]  # the packed copy of a menu is used
    names = [f for f in names if whole_game or f not in WHOLE_ONLY]
    for n, f in enumerate(names):
        s, d = os.path.join(src, f), os.path.join(dst, f)
        if f in cut:
            toc = []
            with open(d, 'wb') as w:
                w.write(H[f])
                for i in sorted((i for g, i in keep if g == f), key=lambda i: E[f][i][1]):
                    e = E[f][i]
                    w.write(b'\0' * (-w.tell() % 64))
                    o = w.tell()
                    files[f].seek(e[1])
                    b = files[f].read(e[2])
                    lost = texture_drop(b) if e[4] == 2 and e[2] == e[3] else 0
                    if lost:
                        b = shrink_texture(b)
                    w.write(b)
                    toc.append((e[0], o, len(b), len(b) if lost else e[3]) + e[4:6] + (0xffffffff,))
                    moved[e[0], e[1]] = o, len(b), lost, len(b) - 128
                w.write(b'\0' * (-w.tell() % 64))
                o = w.tell()
                for e in sorted(toc):  # the entries stay in the order of their keys
                    w.write(struct.pack('<QQIIHHI', *e))
                h = bytearray(H[f])
                struct.pack_into('<I', h, 8, len(toc))
                struct.pack_into('<QQQ', h, 16, o, 0, 0)
                w.seek(0)
                w.write(h)
        elif f not in PATCH:
            shutil.copyfile(s, d)
        if f not in PATCH:
            total += os.path.getsize(d)
            say('  %3d of %d  %s' % (n + 1, len(names), f))
    whole = {(e[0], e[1]) for f in E if f not in cut for e in E[f]}
    for f in PATCH:  # these name their source by key and place in the file: the new places
        with open(os.path.join(src, f), 'rb') as t:
            b = bytearray(t.read())
        if f == 'textures_tail.osk':
            old, at = bytes(b), struct.unpack_from('<Q', b, 16)[0]
            body, e = tails(old, moved, whole, same), list(struct.unpack_from('<QQIIHHI', old, at))
            e[1:4], e[6] = [64, len(body), len(body)], 0xffffffff
            h = bytearray(old[:64])
            o = 64 + len(body) + -len(body) % 64
            struct.pack_into('<QQQ', h, 16, o, 0, 0)
            b = bytes(h) + body + b'\0' * (o - 64 - len(body)) + struct.pack('<QQIIHHI', *e)
        for o in (0, 4) if f != 'textures_tail.osk' else ():
            a = u64(bytes(b[o:]))
            for j in range(len(a) - 1):
                if a[j] in known and (a[j], a[j + 1]) in moved:
                    struct.pack_into('<Q', b, o + j * 8 + 8, moved[a[j], a[j + 1]][0])
        with open(os.path.join(dst, f), 'wb') as t:
            t.write(b)
        total += len(b)
    total += distant(src, dst)
    manifest(src, dst)
    if whole_game:
        with open(os.path.join(dst, WHOLE), 'w') as t:
            t.write('1\n')
    return total


def distant(src, dst):
    """lod_tex.osk: the normal maps of the distant mountains. The game takes from them where the snow lies on the rock. A file
    of its own, so that data made before only needs this one more."""
    _h, blocks, _n = load(os.path.join(src, 'meshes_lodblk.osk'))
    keys = set()
    with open(os.path.join(src, 'meshes_lodblk.osk'), 'rb') as f:
        for e in blocks:
            f.seek(e[1])
            b = f.read(e[2])
            if b[:4] != b'OSKM':
                continue
            count, at = struct.unpack_from('<H', b, 18)[0], struct.unpack_from('<I', b, 92)[0]
            for i in range(count):
                normal, flags, cls = struct.unpack_from('<8xQ24xIB', b, at + i * 112)
                if cls == 8 and not flags & 1 << 16:  # not the land: textures.osk has its maps
                    keys.add(normal)
    h, entries, _n = load(os.path.join(src, 'textures.osk'))
    toc = []
    with open(os.path.join(src, 'textures.osk'), 'rb') as f, open(os.path.join(dst, 'lod_tex.osk'), 'wb') as w:
        w.write(h)
        for e in entries:  # in the order of their keys
            if e[0] in keys:
                w.write(b'\0' * (-w.tell() % 64))
                toc.append(e[:1] + (w.tell(),) + e[2:6] + (0xffffffff,))
                f.seek(e[1])
                w.write(f.read(e[2]))
        w.write(b'\0' * (-w.tell() % 64))
        o = w.tell()
        for e in toc:
            w.write(struct.pack('<QQIIHHI', *e))
        h = bytearray(h)
        struct.pack_into('<I', h, 8, len(toc))
        struct.pack_into('<QQQ', h, 16, o, 0, 0)
        w.seek(0)
        w.write(h)
    return os.path.getsize(os.path.join(dst, 'lod_tex.osk'))


def manifest(src, dst):
    """the converter's list for the new files: the game looks whether all of them have been copied (engine/app/data_check.c)"""
    try:
        with open(os.path.join(src, 'opensk_manifest.txt'), encoding='utf-8', errors='replace') as f:
            head = [l for l in f if not l.startswith(('file ', 'extra '))]
    except OSError:
        return
    names = [f for f in sorted(os.listdir(dst)) if f.endswith(('.osk', '.oswf', '.oswz'))]
    with open(os.path.join(dst, 'opensk_manifest.txt'), 'w', encoding='utf-8', newline='\n') as f:
        f.writelines(head + ['file %s %d\n' % (n, os.path.getsize(os.path.join(dst, n))) for n in names])


def converted_folder():
    try:
        with open(os.path.join(os.path.expanduser('~'), '.opensk', 'installer.json'), encoding='utf-8') as f:
            p = json.load(f).get('out')
        if p:
            return p
    except (OSError, ValueError, AttributeError):
        pass
    return os.path.join(os.path.expanduser('~'), 'OpenSK-Vita-install')


def main(argv):
    whole = '--whole' in argv
    argv = [a for a in argv if a != '--whole']
    what = 'the whole game' if whole else 'Riverwood'
    src = os.path.abspath(argv[0] if argv else converted_folder())
    dst = os.path.abspath(argv[1] if len(argv) > 1 else os.path.join(HERE, '..', 'Data'))
    print('AmiTESV: data for %s\n\nConverted Skyrim: %s\nNew folder:       %s\n' % (what, src, dst))
    check(src)
    try:
        with open(os.path.join(src, 'opensk_manifest.txt'), encoding='utf-8', errors='replace') as f:
            if 'format records 36\n' not in f.read(3000):
                print('Note: this data does not come from the converter 1.5.0. That is not tested.\n')
    except OSError:
        print('Note: the conversion does not seem to be complete (opensk_manifest.txt is missing).\n')
    if os.path.normcase(os.path.realpath(src)) == os.path.normcase(os.path.realpath(dst)):
        raise Stop('The new folder must not be the old one.')
    if os.path.isdir(dst) and os.listdir(dst):
        raise Stop('The new folder is there already and not empty:\n' + dst + '\nPlease delete or rename it first.')
    os.makedirs(dst, exist_ok=True)
    room = 9 if whole else 2
    if shutil.disk_usage(dst).free < room << 30:
        raise Stop('Less than %d GB are free.' % room)
    print('Finding out what %s needs (one or two minutes) ...' % what, flush=True)
    sel = select(src, whole)
    print('Writing the files ...', flush=True)
    total = write(src, dst, sel, lambda s: print(s, flush=True), whole)
    print('\nDone: %d MB. Now copy the folder "Data" into the folder AmiTESV on the Amiga.' % (total // 1000000))
    print('This data comes from your Skyrim. Please do not share it.')


if __name__ == '__main__':
    if hasattr(sys.stdout, 'reconfigure'):
        sys.stdout.reconfigure(errors='replace')
    try:
        main(sys.argv[1:])
    except Stop as e:
        print('\n' + str(e))
        sys.exit(1)
    except OSError as e:
        print('\nA file could not be read or written:\n%s' % e)
        sys.exit(1)
