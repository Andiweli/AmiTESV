#!/bin/bash
# The Windows folder AmiTESV-Converter: package.sh outdir released-converter-dir version
# Its base is OpenSK-Vita's released Windows converter (without its Vita program and installer menu) of the version whose
# scripts/ and tools/ are in this tree.
set -e
R=$(cd "$(dirname "$0")/../.." && pwd); D=$1/AmiTESV-Converter; B=$2; V=$3
[ -n "$V" ] && [ -f "$B/bin/osk-mesh.exe" ] || { echo "package.sh outdir released-converter-dir version"; exit 1; }
rm -rf "$D"; mkdir -p "$D"/{scripts,amiga}
cp -r "$B"/{bin,lists,licenses,python} "$D/"
cp "$B/LICENSE" "$D/licenses/OpenSK-Vita.txt"
cp "$R"/scripts/{convert_all,opensk_install,pak_missing}.py "$D/scripts/"
cp "$R"/amiga/pc/{converter.py,amiga_data.py,film.py,keys.txt} "$D/amiga/"
echo "$V (converters of OpenSK-Vita $(head -1 "$B/VERSION" | tr -d '\r'))" > "$D/VERSION"
printf '%s\r\n' '@echo off' 'chcp 65001 >nul' 'title AmiTESV-Converter' 'cd /d "%~dp0"' \
  '"%~dp0python\python.exe" -X utf8 "%~dp0amiga\converter.py" %*' 'echo.' 'pause' > "$D/AmiTESV-Converter.bat"
sed 's/$/\r/' "$R/amiga/pc/ReadMe-Converter.txt" > "$D/ReadMe.txt"
# everything the conversion starts or reads by name must be there
for f in $(grep -ohE '/scripts/[a-z_]+\.py' "$D"/scripts/convert_all.py | sort -u) \
  $(grep -oE '\.lists \+ "/[a-z_0-9]+\.txt|list_of\("[a-z_0-9]+\.txt' "$D/scripts/convert_all.py" | sed 's/.*"\/*/\/lists\//' | sort -u) \
  $(grep -oE '\bt\("osk-[a-z]+' "$D/scripts/convert_all.py" | sed 's/.*"\(.*\)/\/bin\/\1.exe/' | sort -u); do
  [ -f "$D$f" ] || { echo "missing: $f"; exit 1; }
done
(cd "$D" && find . -type f ! -name SHA256SUMS -print0 | LC_ALL=C sort -z | xargs -0 sha256sum > SHA256SUMS)
(cd "$1" && rm -f "AmiTESV-Converter-$V.zip" && zip -qrX "AmiTESV-Converter-$V.zip" AmiTESV-Converter)
ls -la "$1/AmiTESV-Converter-$V.zip"
