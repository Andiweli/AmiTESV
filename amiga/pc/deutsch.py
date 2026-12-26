# Lets OpenSK-Vita's converter 1.0.0 take a German Skyrim: German voices (a program in front of ffmpeg that corrects the
# header of 32 kHz xWMA) and the menus' own words (osk-hud with --lang). Later converters have both.
import os, shutil, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
FILES = (('ffmpeg.exe', 'bin/ffmpeg.exe'), ('osk-hud.exe', 'bin/osk-hud.exe'), ('convert_all.py', 'scripts/convert_all.py'))


def main():
    version = os.path.join(ROOT, 'VERSION')
    if not os.path.isfile(version) or not open(version).read().startswith('1.0.0 '):
        return 'Dieser Ordner gehört nicht zum Konverter OpenSK-Vita 1.0.0.\nBitte den Inhalt von "PC" dorthin kopieren, ' \
               'wo "Install OpenSK-Vita.bat" liegt.'
    sys.path.insert(0, os.path.join(ROOT, 'scripts'))
    import convert_all
    own = os.path.normcase(os.path.join(ROOT, 'bin', 'ffmpeg.exe'))
    real = [c for c in convert_all.ffmpeg_candidates() if c and os.path.isfile(c) and os.path.normcase(os.path.abspath(c)) != own]
    if not real:
        return 'ffmpeg fehlt noch. Bitte ein Fenster "Eingabeaufforderung" öffnen und eingeben:\n\n' \
               '  winget install Gyan.FFmpeg\n\nDanach diese Datei noch einmal starten.'
    for src, dst in FILES:
        dst = os.path.join(ROOT, *dst.split('/'))
        if os.path.isfile(dst) and not os.path.isfile(dst + '.original'):
            shutil.copyfile(dst, dst + '.original')
        shutil.copyfile(os.path.join(HERE, 'deutsch', src), dst)
    with open(os.path.join(ROOT, 'bin', 'ffmpeg-real.txt'), 'w', encoding='utf-8') as f:
        f.write(os.path.abspath(real[0]))
    print('Der Konverter ist jetzt für ein deutsches Skyrim vorbereitet.\nffmpeg: %s\n\n'
          'Weiter mit "Install OpenSK-Vita.bat" und dort "Convert".' % real[0])


if __name__ == '__main__':
    if hasattr(sys.stdout, 'reconfigure'):
        sys.stdout.reconfigure(errors='replace')
    e = main()
    if e:
        print(e)
        sys.exit(1)
