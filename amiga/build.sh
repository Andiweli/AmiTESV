#!/bin/bash
# Cross build for AmigaOS 3.x: amiga/build.sh outdir [pattern of files to compile]
# NULLGL=1: without a graphics library, to run the program in an emulator that has no such chip (amiga/test)
# needs m68k-amigaos-gcc (clib2) in PATH and OGLES3 = the ogles3.library SDK folder
R=$(cd "$(dirname "$0")/.." && pwd); C=$R/android/app/src/main/cpp; O=$C/opensk; E=$O/engine
D=$(mkdir -p "$1" && cd "$1" && pwd)
export D C R CPU="-m68020 -m68881 -mcrt=clib2"
export F="-std=gnu11 -O2 -fno-strict-aliasing -fno-math-errno -fsigned-char -fomit-frame-pointer -DOSK_ANDROID=1 -DOSK_DEVICE=1 -DOSK_VITA=1 -DOSK_AMIGA=1 -I$R/amiga/include -I$C/android/include -I$C/android -I$E -I$O/shared/include -I$O/third_party/shadowforge -I$OGLES3/include -include $R/amiga/include/osk_android.h -Werror=incompatible-pointer-types -Werror=int-conversion $XF${NULLGL:+ -DOSK_AMIGA_NULLGL}"
{ sed "s#^#$C/#" $R/amiga/sources.txt; ls $R/amiga/*.c; [ -n "$NULLGL" ] && ls $R/amiga/test/*.c; } | grep -E "${2:-.}" > $D/list
xargs -P4 -I{} sh -c 'o=$D/$(echo {}|sed "s#$R/##;s#.*/cpp/##"|tr / _); rm -f "$o.o"; $R/amiga/cc.sh {} $o.o $CPU $F 2> $o.log || echo FAIL {}' < $D/list | sort | tee $D/fail
[ -s $D/fail ] && exit 1
m68k-amigaos-gcc $CPU $D/*.o -L$OGLES3/lib -logles3 -lm -Wl,-Map=$D/AmiTESV.map -o $D/AmiTESV 2> $D/link.log || { grep -oE "undefined reference to.*|multiple definition.*|error:.*" $D/link.log | sort | uniq -c; exit 1; }
# address and name of every function, the static ones too, for amiga/pc/read_profile.py
{ m68k-amigaos-nm $D/AmiTESV | awk '$2 == "T" { print $1, $3 }'
  awk '$1 == ".text" && $4 ~ /\.o$/ { print $2, $4 }' $D/AmiTESV.map | sort -u | while read -r a o; do
    [ -f "$o" ] && m68k-amigaos-nm $o | awk -v a=$((a)) '$2 == "t" { print a, $1, $3 }'
  done | python3 -c 'import sys
for l in sys.stdin: a, o, n = l.split(); print("%08x" % (int(a) + int(o, 16)), n)'
} | sort > $D/AmiTESV.sym
ls -la $D/AmiTESV
