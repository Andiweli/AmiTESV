# writes the two .bat files with Windows line ends: python bats.py folder
import os, sys
T = '@echo off\nchcp 65001 >nul\ncd /d "%%~dp0"\nif not exist "python\\python.exe" (\n  echo Please copy what is in the folder PC into the folder of the converter,\n' \
    '  echo where "Install OpenSK-Vita.bat" is.\n  pause\n  exit /b 1\n)\n"python\\python.exe" -X utf8 "amiga\\%s" %%*\necho.\npause\n'
for n, s in (('1 Only for a German Skyrim.bat', 'german.py'), ('2 Make the Amiga data.bat', 'amiga_data.py')):
    with open(os.path.join(sys.argv[1], n), 'wb') as f:
        f.write((T % s).replace('\n', '\r\n').encode('ascii'))
