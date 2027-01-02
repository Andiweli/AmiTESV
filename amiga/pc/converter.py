# AmiTESV-Converter: makes the folder "Data" for the Amiga out of the user's own Skyrim (2011 or Special Edition, Steam), from the
# first to the last step. OpenSK-Vita's converter does the first half (scripts/convert_all.py), amiga_data.py the second.
import filecmp, json, os, shutil, subprocess, sys, time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path[:0] = [HERE, os.path.join(ROOT, 'scripts')]
import amiga_data
import convert_all
import film
import opensk_install as inst

WORK, DATA, NEW = (os.path.join(ROOT, n) for n in ('Work', 'Data', 'Data-new-only'))
ANSWERS = os.path.join(ROOT, 'answers.json')  # of a run that has not come to its end: the next one goes on with them
OLD_NAMES = {'Arbeit': WORK, 'Daten': DATA, 'Daten-nur-neue': NEW}  # up to 1.1.3a
OLD_FILES = ('AmiTESV-Konverter starten.bat', 'LiesMich.txt', 'amiga/konverter.py', 'amiga/amiga_daten.py', 'amiga/schluessel.txt')
STEPS = {
    'records': 'Items, people, quests', 'scripts': 'Scripts', 'questai': 'What people do', 'env': 'Weather and sky',
    'world': 'The world, first pass', 'anims': 'Movements', 'horses': 'Horses', 'werewolf': 'Werewolf', 'killmoves': 'Killing blows',
    'tails': 'Tails of Khajiit and Argonians', 'actors': 'People and animals', 'player': 'The player', 'doors': 'Doors',
    'meshes': 'Models and textures', 'world2': 'The world, second pass', 'waters': 'Rivers and lakes', 'lodblk': 'Distant land',
    'collision': 'Solid shapes', 'navmesh': 'Paths', 'chargen': 'Character creation', 'wardrobe': 'Clothes and armour', 'audio': 'Sounds and music',
    'voices': 'Voices', 'effects': 'Snow, fire, magic', 'ui': 'Menus', 'worldmap': 'World map',
    'lodsnow': 'Snow in the distance', 'occmesh': 'Hidden things', 'actorlod': 'People in the distance', 'textail': 'Small textures',
    'relayout': 'Arranging the files', 'film': 'The film with the logo', 'atsolid': 'Leaves and grass', 'pvs': 'What is in view in the cities', 'physics': 'Movable things'}


class Stop(Exception):
    pass


def ask(text, answers, default=1):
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
    """'' when p is Skyrim's Data folder with all that is needed, else what is wrong with it"""
    ok, why = inst.check_skyrim(p)
    return '' if ok else 'That does not work: ' + why


def find_skyrim():
    good = []
    for p in inst.skyrim_candidates():
        if not skyrim_problem(p) and not any(os.path.samefile(p, q) for q in good):
            good.append(p)
    good.sort(key=convert_all.special_edition)  # the game of 2011 first
    if len(good) > 1:
        return good[ask('There is more than one Skyrim here. Which one?\nOn the Amiga they look the same: the pictures get smaller anyway.',
                        [inst.with_edition(p) for p in good]) - 1]
    if good:
        return good[0]
    p = ask_folder('Skyrim was not found by itself. Where is its folder "Data"?\n'
                   'Usually: C:\\Program Files (x86)\\Steam\\steamapps\\common\\Skyrim\\Data')
    while True:
        if os.path.isfile(os.path.join(p, 'Data', 'Skyrim.esm')):
            p = os.path.join(p, 'Data')
        e = skyrim_problem(p)
        if not e:
            return p
        p = ask_folder(e)


def find_language(data):
    have = convert_all.found_languages(data)
    if not have:
        raise Stop('The texts are missing in the folder "Strings" of Skyrim. Please let Steam verify the integrity of the game files.')
    spoken = convert_all.voice_language(data) if convert_all.special_edition(data) else ''  # it brings the texts of all, the voices of one
    return have[0] if len(have) == 1 else have[ask(
        'Which language for menus and texts? The voices of your Skyrim are in %s.' % spoken if spoken else 'Which language?', have) - 1]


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


def convert(data, lang, addons, voices):
    """the first half, into Work; what an interrupted run has finished stays"""
    job = [sys.executable, '-X', 'utf8', os.path.join(ROOT, 'scripts', 'convert_all.py'), '--data', data, '--out', WORK, '--lang', lang,
           '--dlc', 'auto' if addons else 'none', '--skip', 'film']  # (the film is made below, as the Amiga can play it)
    if not voices:
        job += ['--no-extra-voices', '--redo', 'voices']  # takes no time, and what an earlier run made of them goes
    t0, last, log, begun, kept, step = time.time(), [], '', 0, 0, None  # step: begun, but perhaps there is nothing to do for it
    p = subprocess.Popen(job, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, bufsize=1, encoding='utf-8', errors='replace',
                         env=inst.child_env())
    try:
        for line in p.stdout:
            line = line.rstrip('\r\n')
            w = line.split(' ')
            if line.startswith('@@ STAGE'):
                begun += 1  # (several run at the same time, so they do not begin in the order of their own numbers)
                step = w
            elif line.startswith('@@ SKIP'):
                kept, step = kept + 1, None
            elif step:
                print('  %s  Step %d of %s: %s' % (inst.hms(time.time() - t0), begun, step[3], STEPS.get(step[4], ' '.join(step[5:]))), flush=True)
                if step[4] == 'pvs':
                    print('           (This one ends last: some minutes on the graphics card, an hour or more without a suitable one.\n'
                          '           The game runs without it, a little slower in the cities. If it takes too long, close this window:\n'
                          '           the next start can finish without it.)', flush=True)
                step = None
            if not line.startswith('@@ '):
                last = (last + [line])[-12:]
            elif w[1] == 'FAIL':
                log = ' '.join(w[3:])
        bad = p.wait()
    except KeyboardInterrupt:
        p.wait()  # it has had the key as well, and puts away what is half done
        raise
    if bad or not inst.read_manifest(WORK)[1]:
        raise Stop('The conversion did not finish.\n\n' + '\n'.join(last) + ('\n\nThere is more in: ' + log if log else '') +
                   '\n\nThe next start goes on from here.')
    if kept:
        print('  %d of %d steps were done already.' % (kept, begun))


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


def tell_left_out():
    """the pictures the conversion could not read and went on without"""
    bad = convert_all.left_out(WORK)
    if bad:
        print('\nNot everything could be read: %d picture%s left out. The game runs without, but something may look plain.\n  %s%s\n'
              'Usually a file of Skyrim is damaged, or a mod has changed it. To put it right, let Steam verify the integrity of the\n'
              'game files, delete the folder "Work" and start the converter again.' %
              (len(bad), ' of your Skyrim is' if len(bad) == 1 else 's of your Skyrim are', '\n  '.join(bad[:5]), '\n  ...' if len(bad) > 5 else ''))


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


def last_answers():
    try:
        with open(ANSWERS, encoding='utf-8') as f:
            a = json.load(f)
        if not skyrim_problem(a['data']) and a['lang'] in convert_all.found_languages(a['data']):
            return {k: a[k] for k in ('data', 'lang', 'whole', 'addons', 'voices')}
    except (OSError, ValueError, KeyError, TypeError):
        pass
    return None


def questions():
    data = find_skyrim()
    lang = find_language(data)
    there = [name for _, name in convert_all.dlcs_there(data)]
    whole = ask('What do you want on the Amiga?', ['The whole game (%s)' % ('about 8.7 GB, without the add-ons 6.5 GB' if there else 'about 6.5 GB'),
                                                   'Only Riverwood (about 1 GB)']) == 1
    addons = whole and bool(there) and ask('Your Skyrim has add-ons: %s. Do you want them on the Amiga, too?\n'
                                           'They take about 2.2 GB. A saved game made with them needs them from then on.' % ', '.join(there),
                                           ['Yes', 'No']) == 1
    voices = not whole or ask('Do you want the voices of all other people, too? They take about %s GB.\n'
                              'Without them most people outside Riverwood and Whiterun are silent, but the subtitles are there.' %
                              ('3.4' if addons else '2.8'), ['Yes', 'No']) == 1
    return {'data': data, 'lang': lang, 'whole': whole, 'addons': addons, 'voices': voices}


def main():
    print('AmiTESV-Converter %s\n' % inst.release_version())
    print('It makes the folder "Data" for AmiTESV on the Amiga from your own Skyrim.\nYour Skyrim is only read, never changed.')
    take_over()
    need_programs()
    a = last_answers()
    files = inst.manifest_state(WORK)[0]
    if a and files and inst.optional_pending(WORK):
        ready = ask('The last run has made everything but the tables of what is in view in the walled cities. The game runs\n'
                    'without them, a little slower in the cities.', ['Go on and make them, too', 'Finish without them']) == 2
    else:
        ready = False
        if a and ask('The last run was stopped before its end: %s, %s.' % (inst.with_edition(a['data']), a['lang']),
                     ['Go on with it', 'Answer the questions again']) == 2:
            a = None
    a = a or questions()
    data, lang, whole, addons, voices = (a[k] for k in ('data', 'lang', 'whole', 'addons', 'voices'))
    need_ffmpeg()
    print('\nSkyrim:   %s\nLanguage: %s\nAdd-ons:  %s' % (
        inst.with_edition(data), lang, ', '.join(name for _, name in convert_all.dlcs_there(data)) if addons else 'none'))
    free = shutil.disk_usage(ROOT).free >> 30
    have = sum(os.path.getsize(os.path.join(d, f)) for d, _, names in os.walk(WORK) for f in names) >> 30  # of an earlier run
    size, data_size = 10 if addons else 8, 2 if not whole else 9 if addons else 7  # of Work and of Data
    need = max(data_size + 1, 0 if ready else size + 11 - have)  # (what part 1 needs besides is gone when part 2 begins)
    if free < need:
        raise Stop('Only %d GB are free on this drive, %d are needed. Please move the whole folder of the converter\n'
                   'to a drive with more space.' % (free, need))
    with open(ANSWERS, 'w', encoding='utf-8') as f:
        json.dump(a, f)
    if not ready:
        print('\nPart 1 of 2: converting Skyrim, from a few minutes to half an hour. Several steps run at the same time.\n'
              'You can close this window at any time, the next start goes on where it stopped.\n', flush=True)
        convert(data, lang, addons, voices)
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
    os.remove(ANSWERS)
    tell_left_out()
    print('\nDone: %d MB in\n  %s\n\nCopy the folder "Data" into the folder AmiTESV on the Amiga, next to the program.' % (total // 1000000, DATA))
    print('You can delete the folder "Work" (about %d GB) when everything is on the Amiga. With it, a later run only makes what is new.\n'
          'This data comes from your Skyrim. Please do not share it.' % size)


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
