# AmiTESV-Konverter: makes the folder "Daten" for the Amiga out of the user's own Skyrim (2011, Steam), from the first to the
# last step. OpenSK-Vita's converter does the first half (scripts/convert_all.py), amiga_daten.py the second.
import filecmp, os, shutil, subprocess, sys, time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path[:0] = [HERE, os.path.join(ROOT, 'scripts')]
import amiga_daten
import convert_all
import opensk_install as inst

WORK, DATA, NEW = (os.path.join(ROOT, n) for n in ('Arbeit', 'Daten', 'Daten-nur-neue'))
LANGUAGES = {'English': 'Englisch', 'German': 'Deutsch', 'French': 'Französisch', 'Italian': 'Italienisch', 'Spanish': 'Spanisch',
             'Polish': 'Polnisch', 'Czech': 'Tschechisch', 'Russian': 'Russisch', 'Chinese': 'Chinesisch', 'Japanese': 'Japanisch'}
STEPS = {
    'records': 'Gegenstände, Personen, Aufgaben', 'scripts': 'Skripte', 'questai': 'Verhalten der Personen', 'env': 'Wetter und Himmel',
    'world': 'Die Welt, erster Durchgang', 'anims': 'Bewegungen', 'horses': 'Pferde', 'werewolf': 'Werwolf', 'killmoves': 'Letzte Schläge',
    'tails': 'Schwänze der Khajiit und Argonier', 'actors': 'Personen und Tiere', 'player': 'Der Spieler', 'doors': 'Türen',
    'meshes': 'Modelle und Texturen', 'world2': 'Die Welt, zweiter Durchgang', 'waters': 'Flüsse und Seen', 'lodblk': 'Fernes Land',
    'collision': 'Feste Körper', 'navmesh': 'Wege', 'chargen': 'Charaktererstellung', 'wardrobe': 'Kleidung und Rüstungen', 'audio': 'Geräusche und Musik',
    'voices': 'Stimmen (dauert am längsten)', 'effects': 'Schnee, Feuer, Zauber', 'ui': 'Menüs', 'worldmap': 'Weltkarte',
    'lodsnow': 'Schnee in der Ferne', 'occmesh': 'Verdeckte Dinge', 'actorlod': 'Personen in der Ferne', 'textail': 'Kleine Texturen',
    'relayout': 'Dateien ordnen', 'atsolid': 'Blätter und Gras', 'pvs': 'Sicht in den Städten', 'physics': 'Bewegliche Dinge'}


class Stop(Exception):
    pass


def ask(text, answers, default):
    """a question with numbered answers: the number of the one chosen, from 1"""
    print('\n' + text)
    for i, a in enumerate(answers, 1):
        print('  %d = %s' % (i, a))
    while True:
        s = input('Zahl eingeben, nur Enter = %d: ' % default).strip()
        if not s:
            return default
        if s.isdigit() and 1 <= int(s) <= len(answers):
            return int(s)
        print('Bitte eine Zahl von 1 bis %d.' % len(answers))


def ask_folder(text):
    print('\n' + text + '\nDu kannst den Ordner mit der Maus in dieses Fenster ziehen. Nur Enter = abbrechen.')
    s = input('Ordner: ').strip()
    if not s:
        raise Stop('Abgebrochen.')
    return inst.clean_path(s)


def skyrim_problem(p):
    """'' when p is the 2011 game's Data folder, else what is wrong with it"""
    if inst.check_skyrim(p)[0]:
        return ''
    if any(os.path.isfile(os.path.join(p, *f)) for f in (('SkyrimSE.exe',), ('..', 'SkyrimSE.exe'))):
        return 'Das ist die Special Edition. Der Konverter braucht das Skyrim von 2011.'
    if not os.path.isfile(os.path.join(p, 'Skyrim.esm')):
        return 'In diesem Ordner liegt keine Skyrim.esm. Gebraucht wird der Ordner "Data" von Skyrim.'
    miss = [f for f in inst.NEEDED_GAME_FILES if not os.path.isfile(os.path.join(p, f))]
    return 'Es fehlen Dateien von Skyrim: ' + ', '.join(miss or ['Skyrim - Voices.bsa'])


def find_skyrim():
    good = [p for p in inst.skyrim_candidates() if not skyrim_problem(p)]
    if good:
        return good[0]
    p = ask_folder('Skyrim wurde nicht von selbst gefunden. Wo liegt der Ordner "Data" von Skyrim (2011)?\n'
                   'Meistens: C:\\Program Files (x86)\\Steam\\steamapps\\common\\Skyrim\\Data')
    while True:
        if os.path.isfile(os.path.join(p, 'Data', 'Skyrim.esm')):
            p = os.path.join(p, 'Data')
        e = skyrim_problem(p)
        if not e:
            return p
        p = ask_folder(e)


def find_language(data):
    have = [x for x in LANGUAGES if convert_all.has_strings(data, x)]
    if not have:
        raise Stop('Im Ordner "Strings" von Skyrim fehlen die Texte. Bitte in Steam die Spieldateien überprüfen lassen.')
    if len(have) == 1:
        return have[0]
    return have[ask('Welche Sprache?', [LANGUAGES[x] for x in have], have.index('German') + 1 if 'German' in have else 1) - 1]


def need_programs():
    b = os.path.join(ROOT, 'bin')
    miss = [t + inst.EXE for t in convert_all.CONVERTERS if not os.path.isfile(os.path.join(b, t + inst.EXE))]
    if miss:
        raise Stop('Im Ordner "bin" fehlen Programme: ' + ', '.join(miss) + '\n\n'
                   'Meistens hat sie der Virenschutz weggenommen. Unter "Windows-Sicherheit", "Viren- & Bedrohungsschutz",\n'
                   '"Schutzverlauf" kannst du sie wiederherstellen. Danach den Konverter noch einmal starten.')


def need_ffmpeg():
    if inst.find_ffmpeg():
        return
    if inst.winget() and ask('Für Musik und Stimmen fehlt das Programm ffmpeg. Soll Windows es jetzt laden und einrichten?',
                             ['Ja', 'Nein, abbrechen'], 1) == 1:
        print('ffmpeg wird eingerichtet, das kann ein paar Minuten dauern ...', flush=True)
        if inst.install_ffmpeg_winget()[0]:
            return
    raise Stop('ffmpeg fehlt. Bitte ein Fenster "Eingabeaufforderung" öffnen und eingeben:\n\n'
               '  winget install Gyan.FFmpeg\n\nDanach den Konverter noch einmal starten.')


def convert(data, lang, voices):
    """the first half, into Arbeit; what an interrupted run has finished stays"""
    job = [sys.executable, '-X', 'utf8', os.path.join(ROOT, 'scripts', 'convert_all.py'), '--data', data, '--out', WORK, '--lang', lang]
    if not voices:
        job += ['--no-extra-voices', '--redo', 'voices']  # takes no time, and what an earlier run made of them goes
    t0, last, log = time.time(), [], ''
    p = subprocess.Popen(job, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, bufsize=1, encoding='utf-8', errors='replace',
                         env=inst.child_env())
    for line in p.stdout:
        line = line.rstrip('\r\n')
        w = line.split(' ')
        if not line.startswith('@@ '):
            last = (last + [line])[-12:]
        elif w[1] == 'STAGE':
            print('  %s  Schritt %s von %s: %s' % (inst.hms(time.time() - t0), w[2], w[3], STEPS.get(w[4], w[4])), flush=True)
        elif w[1] == 'FAIL':
            log = ' '.join(w[3:])
    if p.wait() or not inst.read_manifest(WORK)[1]:
        raise Stop('Die Umwandlung ist nicht fertig geworden.\n\n' + '\n'.join(last) + ('\n\nMehr dazu steht in: ' + log if log else '') +
                   '\n\nBeim nächsten Start geht es an dieser Stelle weiter.')


def link(src, dst):
    try:
        os.link(src, dst)
    except OSError:
        shutil.copyfile(src, dst)


def finish(new):
    """the finished folder becomes Daten; Daten-nur-neue holds what is not as it was in the Daten before"""
    shutil.rmtree(NEW, True)
    if not os.path.isdir(DATA):
        os.rename(new, DATA)
        return
    print('Vergleiche mit den bisherigen Daten ...', flush=True)
    names = sorted(os.listdir(new))
    changed = [f for f in names if not (os.path.isfile(os.path.join(DATA, f)) and
                                        filecmp.cmp(os.path.join(DATA, f), os.path.join(new, f), False))]
    gone = [f for f in sorted(os.listdir(DATA)) if f not in names]
    shutil.rmtree(DATA)
    os.rename(new, DATA)
    if not changed:
        print('\nDie Daten sind dieselben wie vorher. Am Amiga ist nichts zu kopieren.')
        return
    os.makedirs(NEW)
    for f in changed:
        link(os.path.join(DATA, f), os.path.join(NEW, f))
    print('\nHast du die bisherigen Daten schon auf dem Amiga? Dann genügt es, den Inhalt von "Daten-nur-neue" (Dateien: %d, zusammen %d MB)\n'
          'in den Ordner "Daten" auf dem Amiga zu kopieren.' %
          (len(changed), sum(os.path.getsize(os.path.join(DATA, f)) for f in changed) // 1000000))
    if gone:
        print('Diese Dateien kannst du auf dem Amiga im Ordner "Daten" löschen: ' + ', '.join(gone))


def main():
    print('AmiTESV-Konverter %s\n' % inst.release_version())
    print('Er macht aus deinem eigenen Skyrim (2011, Steam) den Ordner "Daten" für AmiTESV auf dem Amiga.\n'
          'Dein Skyrim wird dabei nur gelesen, nie verändert.')
    need_programs()
    whole = ask('Was soll auf den Amiga?', ['Das ganze Spiel (rund 6,5 GB)', 'Nur Flusswald (rund 0,7 GB)'], 1) == 1
    voices = not whole or ask('Sollen auch die Stimmen aller Nebenfiguren mit? Sie brauchen 2,8 GB.\n'
                              'Ohne sie bleiben die meisten Leute außerhalb von Flusswald und Weißlauf stumm, die Untertitel sind da.',
                              ['Ja', 'Nein'], 1) == 1
    data = find_skyrim()
    lang = find_language(data)
    need_ffmpeg()
    print('\nSkyrim:  %s (%s)' % (data, LANGUAGES[lang]))
    free = shutil.disk_usage(ROOT).free >> 30
    ready = not inst.manifest_state(WORK)[1]
    done = sum(os.path.getsize(os.path.join(d, f)) for d, _, names in os.walk(WORK) for f in names) >> 30  # of a run that stopped
    need = 8 if ready else max(8, 25 - done)
    if free < need:
        raise Stop('Auf diesem Laufwerk sind nur %d GB frei, gebraucht werden %d. Bitte den ganzen Ordner des Konverters\n'
                   'auf ein Laufwerk mit mehr Platz legen.' % (free, need))
    print('\nTeil 1 von 2: Skyrim umwandeln, etwa eine halbe Stunde. Du kannst das Fenster jederzeit schließen,\n'
          'beim nächsten Start geht es dort weiter.\n', flush=True)
    convert(data, lang, voices)
    print('\nTeil 2 von 2: für den Amiga verkleinern, einige Minuten\n', flush=True)
    new = DATA + '-in-Arbeit'
    shutil.rmtree(new, True)
    os.makedirs(new)
    amiga_daten.check(WORK)
    sel = amiga_daten.select(WORK, whole)
    total = amiga_daten.write(WORK, new, sel, lambda s: print(s, flush=True), whole)
    for f in sel[5].values():
        f.close()
    finish(new)
    print('\nFertig: %d MB in\n  %s\n\nKopiere den Ordner "Daten" auf dem Amiga in den Ordner AmiTESV, neben das Programm.' % (total // 1000000, DATA))
    print('Den Ordner "Arbeit" kannst du löschen, wenn du den Platz brauchst (rund 7 GB).\n'
          'Diese Daten stammen aus deinem Skyrim. Bitte nicht weitergeben.')


if __name__ == '__main__':
    if hasattr(sys.stdout, 'reconfigure'):
        sys.stdout.reconfigure(errors='replace')
    try:
        main()
    except (Stop, amiga_daten.Stop) as e:
        print('\n' + str(e))
        sys.exit(1)
    except (KeyboardInterrupt, EOFError):
        print('\nAbgebrochen. Beim nächsten Start geht es dort weiter.')
        sys.exit(1)
    except OSError as e:
        print('\nEine Datei ließ sich nicht lesen oder schreiben:\n%s' % e)
        sys.exit(1)
