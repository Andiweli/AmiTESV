#!/bin/bash
# The Windows folder AmiTESV-Konverter: paket.sh outdir released-converter-dir built-exes-dir version
# Its base is OpenSK-Vita's released Windows converter (without its Vita program and installer menu); the programs of
# built-exes-dir (osk-mesh.exe, osk-records.exe, made from this tree) replace its own.
set -e
R=$(cd "$(dirname "$0")/../.." && pwd); D=$1/AmiTESV-Konverter; B=$2; X=$3; V=$4
rm -rf "$D"; mkdir -p "$D"/{scripts,amiga}
cp -r "$B"/{bin,lists,licenses,python} "$D/"
cp "$B/LICENSE" "$D/licenses/OpenSK-Vita.txt"
for f in osk-mesh osk-records; do cp "$X/$f.exe" "$D/bin/"; done
cp "$R"/scripts/{convert_all,opensk_install,pak_missing}.py "$D/scripts/"
cp "$R"/amiga/pc/{konverter.py,amiga_daten.py,schluessel.txt} "$D/amiga/"
echo "$V" > "$D/VERSION"
printf '%s\r\n' '@echo off' 'chcp 65001 >nul' 'title AmiTESV-Konverter' 'cd /d "%~dp0"' \
  '"%~dp0python\python.exe" -X utf8 "%~dp0amiga\konverter.py" %*' 'echo.' 'pause' > "$D/AmiTESV-Konverter starten.bat"
sed 's/$/\r/' "$R/amiga/pc/LiesMich-Konverter.txt" > "$D/LiesMich.txt"
# everything the conversion starts or reads by name must be there
for f in $(grep -ohE '/scripts/[a-z_]+\.py' "$D"/scripts/convert_all.py | sort -u) \
  $(grep -oE 'self\.lists \+ "/[a-z_0-9]+\.txt' "$D/scripts/convert_all.py" | sed 's/.*"/\/lists/' | sort -u) \
  $(grep -oE 'self\.t\("osk-[a-z]+' "$D/scripts/convert_all.py" | sed 's/.*"\(.*\)/\/bin\/\1.exe/' | sort -u); do
  [ -f "$D$f" ] || { echo "fehlt: $f"; exit 1; }
done
(cd "$D" && find . -type f ! -name SHA256SUMS -print0 | LC_ALL=C sort -z | xargs -0 sha256sum > SHA256SUMS)
(cd "$1" && rm -f "AmiTESV-Konverter-$V.zip" && zip -qrX "AmiTESV-Konverter-$V.zip" AmiTESV-Konverter)
ls -la "$1/AmiTESV-Konverter-$V.zip"
