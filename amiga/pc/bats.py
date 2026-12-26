# writes the two .bat files with Windows line ends: python bats.py folder
import os, sys
T = '@echo off\nchcp 65001 >nul\ncd /d "%%~dp0"\nif not exist "python\\python.exe" (\n  echo Bitte den Inhalt des Ordners PC in den Ordner des Konverters kopieren,\n' \
    '  echo dorthin, wo "Install OpenSK-Vita.bat" liegt.\n  pause\n  exit /b 1\n)\n"python\\python.exe" -X utf8 "amiga\\%s" %%*\necho.\npause\n'
for n, s in (('1 Nur bei deutschem Skyrim.bat', 'deutsch.py'), ('2 Amiga-Daten erzeugen.bat', 'amiga_daten.py')):
    with open(os.path.join(sys.argv[1], n), 'wb') as f:
        f.write((T % s).replace('\n', '\r\n').encode('ascii'))
