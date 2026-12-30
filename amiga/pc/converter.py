# AmiTESV-Converter: makes the folder "Data" for the Amiga out of the user's own Skyrim (2011, Steam), from the first to the
# last step. OpenSK-Vita's converter does the first half (scripts/convert_all.py), amiga_data.py the second.
import filecmp, os, shutil, subprocess, sys, time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path[:0] = [HERE, os.path.join(ROOT, 'scripts')]
import amiga_data
import convert_all
import film
import opensk_install as inst

WORK, DATA, NEW = (os.path.join(ROOT, n) for n in ('Work', 'Data', 'Data-new-only'))
OLD_NAMES = {'Arbeit': WORK, 'Daten': DATA, 'Daten-nur-neue': NEW}  # up to 1.1.3a
OLD_FILES = ('AmiTESV-Konverter starten.bat', 'LiesMich.txt', 'amiga/konverter.py', 'amiga/amiga_daten.py', 'amiga/schluessel.txt')
LANGUAGES = ('English', 'German', 'French', 'Italian', 'Spanish', 'Polish', 'Czech', 'Russian', 'Chinese', 'Japanese')
STEPS = {
    'records': 'Items, people, quests', 'scripts': 'Scripts', 'questai': 'What people do', 'env': 'Weather and sky',
    'world': 'The world, first pass', 'anims': 'Movements', 'horses': 'Horses', 'werewolf': 'Werewolf', 'killmoves': 'Killing blows',
    'tails': 'Tails of Khajiit and Argonians', 'actors': 'People and animals', 'player': 'The player', 'doors': 'Doors',
    'meshes': 'Models and textures', 'world2': 'The world, second pass', 'waters': 'Rivers and lakes', 'lodblk': 'Distant land',
    'collision': 'Solid shapes', 'navmesh': 'Paths', 'chargen': 'Character creation', 'wardrobe': 'Clothes and armour', 'audio': 'Sounds and music',
    'voices': 'Voices (takes longest)', 'effects': 'Snow, fire, magic', 'ui': 'Menus', 'worldmap': 'World map',
    'lodsnow': 'Snow in the distance', 'occmesh': 'Hidden things', 'actorlod': 'People in the distance', 'textail': 'Small textures',
    'relayout': 'Arranging the files', 'atsolid': 'Leaves and grass', 'pvs': 'What is in view in the cities', 'physics': 'Movable things'}


class Stop(Exception):
    pass


def ask(text, answers, default):
    """a question with numbered answers: the number of the one chosen, from 1"""
    print('\n' + text)
    for i, a in enumerate(answers, 1):
        print('  %d = %s' % (i, a))
    while True:
        s = input('Type a number, just Enter = %d: ' % default).strip()
        if not s:
            return default
        if s.isdigit() and 1 <= int(s) <= len(answers):
            return int(s)
        print('Please type a number from 1 to %d.' % len(answers))


def ask_folder(text):
    print('\n' + text + '\nYou can drag the folder into this window with the mouse. Just Enter = stop.')
    s = input('Folder: ').strip()
    if not s:
        raise Stop('Stopped.')
    return inst.clean_path(s)


def skyrim_problem(p):
    """'' when p is the 2011 game's Data folder, else what is wrong with it"""
    if inst.check_skyrim(p)[0]:
        return ''
    if any(os.path.isfile(os.path.join(p, *f)) for f in (('SkyrimSE.exe',), ('..', 'SkyrimSE.exe'))):
        return 'This is the Special Edition. The converter needs the Skyrim of 2011.'
    if not os.path.isfile(os.path.join(p, 'Skyrim.esm')):
        return 'There is no Skyrim.esm in this folder. The converter needs the folder "Data" of Skyrim.'
    miss = [f for f in inst.NEEDED_GAME_FILES if not os.path.isfile(os.path.join(p, f))]
    return 'Files of Skyrim are missing: ' + ', '.join(miss or ['Skyrim - Voices.bsa'])


def find_skyrim():
    good = [p for p in inst.skyrim_candidates() if not skyrim_problem(p)]
    if good:
        return good[0]
    p = ask_folder('Skyrim was not found by itself. Where is the folder "Data" of Skyrim (2011)?\n'
                   'Usually: C:\\Program Files (x86)\\Steam\\steamapps\\common\\Skyrim\\Data')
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
        raise Stop('The texts are missing in the folder "Strings" of Skyrim. Please let Steam verify the integrity of the game files.')
    if len(have) == 1:
        return have[0]
    return have[ask('Which language?', have, have.index('German') + 1 if 'German' in have else 1) - 1]


def need_programs():
    b = os.path.join(ROOT, 'bin')
    miss = [t + inst.EXE for t in convert_all.CONVERTERS if not os.path.isfile(os.path.join(b, t + inst.EXE))]
    if miss:
        raise Stop('Programs are missing in the folder "bin": ' + ', '.join(miss) + '\n\n'
                   'Your virus scanner has probably removed them. You can restore them in "Windows Security",\n'
                   '"Virus & threat protection", "Protection history". Then start the converter again.')


def need_ffmpeg():
    if inst.find_ffmpeg():
        return
    if inst.winget() and ask('Music and voices need the program ffmpeg, which is missing. Shall Windows download and install it now?',
                             ['Yes', 'No, stop'], 1) == 1:
        print('Installing ffmpeg, this can take a few minutes ...', flush=True)
        if inst.install_ffmpeg_winget()[0]:
            return
    raise Stop('ffmpeg is missing. Please open a "Command Prompt" window and type:\n\n'
               '  winget install Gyan.FFmpeg\n\nThen start the converter again.')


def convert(data, lang, voices):
    """the first half, into Work; what an interrupted run has finished stays"""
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
            print('  %s  Step %s of %s: %s' % (inst.hms(time.time() - t0), w[2], w[3], STEPS.get(w[4], w[4])), flush=True)
        elif w[1] == 'FAIL':
            log = ' '.join(w[3:])
    if p.wait() or not inst.read_manifest(WORK)[1]:
        raise Stop('The conversion did not finish.\n\n' + '\n'.join(last) + ('\n\nThere is more in: ' + log if log else '') +
                   '\n\nThe next start goes on from here.')


def intro(data, new):
    """the film with the logo that runs before the title; the game starts without it, too"""
    src = os.path.join(data, 'Video', 'BGS_Logo.bik')
    try:
        if not os.path.isfile(src):
            raise film.Stop('there is no Video\\BGS_Logo.bik in your Skyrim')
        return film.make(inst.find_ffmpeg(), src, os.path.join(new, film.NAME))
    except (film.Stop, OSError) as e:
        print('  The film with the Bethesda logo is left out: %s' % e)
        return 0


def link(src, dst):
    try:
        os.link(src, dst)
    except OSError:
        shutil.copyfile(src, dst)


def take_over():
    """what a converter up to 1.1.3a left in this folder: its data get the new names, its programs go"""
    for name, new in OLD_NAMES.items():
        old = os.path.join(ROOT, name)
        if os.path.isdir(old) and not os.path.exists(new):
            os.rename(old, new)
            print('The folder "%s" is now called "%s".' % (name, os.path.basename(new)))
    for name in OLD_FILES:
        if os.path.isfile(os.path.join(ROOT, name)):
            os.remove(os.path.join(ROOT, name))


def finish(new):
    """the finished folder becomes Data; Data-new-only holds what is not as it was in the Data before"""
    shutil.rmtree(NEW, True)
    if not os.path.isdir(DATA):
        os.rename(new, DATA)
        return
    print('Comparing with the data so far ...', flush=True)
    names = sorted(os.listdir(new))
    changed = [f for f in names if not (os.path.isfile(os.path.join(DATA, f)) and
                                        filecmp.cmp(os.path.join(DATA, f), os.path.join(new, f), False))]
    gone = [f for f in sorted(os.listdir(DATA)) if f not in names]
    shutil.rmtree(DATA)
    os.rename(new, DATA)
    if not changed:
        print('\nThe data is the same as before. There is nothing to copy to the Amiga.')
        return
    os.makedirs(NEW)
    for f in changed:
        link(os.path.join(DATA, f), os.path.join(NEW, f))
    print('\nIs the data so far on your Amiga already? Then it is enough to copy what is in "Data-new-only" (files: %d, together %d MB)\n'
          'into the folder "Data" on the Amiga.' %
          (len(changed), sum(os.path.getsize(os.path.join(DATA, f)) for f in changed) // 1000000))
    if gone:
        print('You can delete these files in the folder "Data" on the Amiga: ' + ', '.join(gone))


def main():
    print('AmiTESV-Converter %s\n' % inst.release_version())
    print('It makes the folder "Data" for AmiTESV on the Amiga from your own Skyrim (2011, Steam).\n'
          'Your Skyrim is only read, never changed.')
    take_over()
    need_programs()
    whole = ask('What do you want on the Amiga?', ['The whole game (about 6.5 GB)', 'Only Riverwood (about 0.7 GB)'], 1) == 1
    voices = not whole or ask('Do you want the voices of all other people, too? They take 2.8 GB.\n'
                              'Without them most people outside Riverwood and Whiterun are silent, but the subtitles are there.',
                              ['Yes', 'No'], 1) == 1
    data = find_skyrim()
    lang = find_language(data)
    need_ffmpeg()
    print('\nSkyrim:  %s (%s)' % (data, lang))
    free = shutil.disk_usage(ROOT).free >> 30
    ready = not inst.manifest_state(WORK)[1]
    done = sum(os.path.getsize(os.path.join(d, f)) for d, _, names in os.walk(WORK) for f in names) >> 30  # of a run that stopped
    need = 8 if ready else max(8, 25 - done)
    if free < need:
        raise Stop('Only %d GB are free on this drive, %d are needed. Please move the whole folder of the converter\n'
                   'to a drive with more space.' % (free, need))
    print('\nPart 1 of 2: converting Skyrim, about half an hour. You can close this window at any time,\n'
          'the next start goes on where it stopped.\n', flush=True)
    convert(data, lang, voices)
    print('\nPart 2 of 2: making it smaller for the Amiga, a few minutes\n', flush=True)
    new = DATA + '-unfinished'
    shutil.rmtree(new, True)
    os.makedirs(new)
    amiga_data.check(WORK)
    sel = amiga_data.select(WORK, whole)
    total = amiga_data.write(WORK, new, sel, lambda s: print(s, flush=True), whole) + intro(data, new)
    for f in sel[5].values():
        f.close()
    finish(new)
    print('\nDone: %d MB in\n  %s\n\nCopy the folder "Data" into the folder AmiTESV on the Amiga, next to the program.' % (total // 1000000, DATA))
    print('You can delete the folder "Work" if you need the space (about 7 GB).\n'
          'This data comes from your Skyrim. Please do not share it.')


if __name__ == '__main__':
    if hasattr(sys.stdout, 'reconfigure'):
        sys.stdout.reconfigure(errors='replace')
    try:
        main()
    except (Stop, amiga_data.Stop) as e:
        print('\n' + str(e))
        sys.exit(1)
    except (KeyboardInterrupt, EOFError):
        print('\nStopped. The next start goes on from here.')
        sys.exit(1)
    except OSError as e:
        print('\nA file could not be read or written:\n%s' % e)
        sys.exit(1)
