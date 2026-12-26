# The Riverwood data for ouyaRim on the Amiga, cut out of what OpenSK-Vita's converter 1.0.0 made from your own Skyrim.
# Runs with the converter's own Python (nothing else is needed): python amiga_daten.py [converted folder [new folder]]
# Which entries are kept: rules by name and place (steps 1-3), the short list schluessel.txt (keys that test walks read
# and no rule names), and whatever all these name in turn (step 4).
import array, bisect, collections, csv, json, os, re, shutil, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
CUT = ['voices_quests', 'voices_generic', 'textures', 'meshes', 'music', 'world_tamriel', 'actors_npc', 'actors_npc_tex',
       'meshes_lodblk', 'voices', 'sounds', 'navmesh', 'worlds', 'collision', 'actors_static_tex', 'interiors']
CUT = [c + '.osk' for c in CUT]
SOUND = ('voices_generic.osk', 'voices_quests.osk', 'music.osk', 'sounds.osk', 'voices.osk')
OPTIONAL = ('voices_generic.osk', 'voices_quests.osk')
PATCH = ('textures_tail.osk', 'atsolid.osk', 'lodsnow.osk', 'actorlod.osk')
NEED = CUT + list(PATCH) + ['records.osk', 'scripts.osk', 'anims.osk', 'actors.osk', 'hud.osk', 'menus.osk', 'hudmenu.oswf',
                            'actors_placements.csv']
ACTORS = 'dragon|dwarven|falmer|giant|mammoth|chaurus|draugr|werewolf|vampire|hagraven|spriggan|troll|ice|sabre|horker|' \
         'frost|atronach|wisp|skeleton|dremora|slaughter|alduin|paarthurnax|odahviing'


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


def check(src):
    if not os.path.isdir(src):
        raise Stop('Diesen Ordner gibt es nicht: ' + src)
    miss = [f for f in NEED if f not in OPTIONAL and not os.path.isfile(os.path.join(src, f))]
    if miss:
        raise Stop('In ' + src + '\nfehlen Dateien: ' + ', '.join(miss[:8]) + (' ...' if len(miss) > 8 else '') +
                   '\nBitte zuerst "Install OpenSK-Vita.bat" starten und "Convert" bis zum Ende laufen lassen.')


def select(src):
    paks = sorted(f for f in os.listdir(src) if f.endswith('.osk') and open(os.path.join(src, f), 'rb').read(4) == b'OSKP')
    cut = [f for f in CUT if f in paks]
    H, E, N = {}, {}, {}
    where, byname = collections.defaultdict(list), collections.defaultdict(list)
    for f in paks:
        H[f], E[f], N[f] = load(os.path.join(src, f))
        for i, e in enumerate(E[f]):
            where[e[0]].append((f, i))
            if N[f][i]:
                byname[N[f][i]].append((f, i))
    known = {k for k, w in where.items() if any(f not in SOUND for f, _ in w)}
    keep, todo = set(), []

    def add(f, i):
        if (f, i) in keep:
            return
        for w in where[E[f][i][0]]:  # a key in several paks: every copy, the one mounted last is used
            if w[0] in cut and w not in keep:
                keep.add(w)
                todo.append(w)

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
    with open(os.path.join(HERE, 'schluessel.txt')) as t:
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
    files = {f: open(os.path.join(src, f), 'rb') for f in cut}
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
    return cut, H, E, keep, known, files


def write(src, dst, sel, say=print):
    cut, H, E, keep, known, files = sel
    moved, total = {}, 0
    names = [f for f in sorted(os.listdir(src)) if f.endswith(('.osk', '.oswf', '.oswz'))]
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
                    w.write(files[f].read(e[2]))
                    toc.append((e[0], o) + e[2:6] + (0xffffffff,))
                    moved[e[0], e[1]] = o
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
            say('  %3d von %d  %s' % (n + 1, len(names), f))
    for f in PATCH:  # these name their source by key and place in the file: the new places
        with open(os.path.join(src, f), 'rb') as t:
            b = bytearray(t.read())
        for o in (0, 4):
            a = u64(bytes(b[o:]))
            for j in range(len(a) - 1):
                if a[j] in known and (a[j], a[j + 1]) in moved:
                    struct.pack_into('<Q', b, o + j * 8 + 8, moved[a[j], a[j + 1]])
        with open(os.path.join(dst, f), 'wb') as t:
            t.write(b)
        total += len(b)
    return total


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
    src = os.path.abspath(argv[0] if argv else converted_folder())
    dst = os.path.abspath(argv[1] if len(argv) > 1 else os.path.join(HERE, '..', 'Daten'))
    print('ouyaRim für den Amiga: Daten für Flusswald\n\nUmgewandeltes Skyrim: %s\nNeuer Ordner:         %s\n' % (src, dst))
    check(src)
    try:
        with open(os.path.join(src, 'opensk_manifest.txt'), encoding='utf-8', errors='replace') as f:
            if 'converters 5d2192e1' not in f.read(400):
                print('Achtung: Diese Daten stammen nicht vom Konverter 1.0.0. Das ist nicht getestet.\n')
    except OSError:
        print('Achtung: Die Umwandlung scheint nicht vollständig zu sein (opensk_manifest.txt fehlt).\n')
    if os.path.normcase(os.path.realpath(src)) == os.path.normcase(os.path.realpath(dst)):
        raise Stop('Der neue Ordner darf nicht der alte sein.')
    if os.path.isdir(dst) and os.listdir(dst):
        raise Stop('Der Ordner "Daten" ist schon da und nicht leer:\n' + dst + '\nBitte zuerst löschen oder umbenennen.')
    os.makedirs(dst, exist_ok=True)
    if shutil.disk_usage(dst).free < 2 << 30:
        raise Stop('Es sind weniger als 2 GB frei.')
    print('Suche heraus, was Flusswald braucht (ein bis zwei Minuten) ...', flush=True)
    sel = select(src)
    print('Schreibe die Dateien ...', flush=True)
    total = write(src, dst, sel, lambda s: print(s, flush=True))
    print('\nFertig: %d MB. Kopiere den Ordner "Daten" jetzt in den Ordner ouyaRim-Flusswald auf dem Amiga.' % (total // 1000000))
    print('Diese Daten stammen aus deinem Skyrim. Bitte nicht weitergeben.')


if __name__ == '__main__':
    if hasattr(sys.stdout, 'reconfigure'):
        sys.stdout.reconfigure(errors='replace')
    try:
        main(sys.argv[1:])
    except Stop as e:
        print('\n' + str(e))
        sys.exit(1)
    except OSError as e:
        print('\nEine Datei liess sich nicht lesen oder schreiben:\n%s' % e)
        sys.exit(1)
