#!/bin/sh
# cc.sh source object flags...: compiles, and has every 32-bit multiplication followed by "not.l d; not.l d".
# Emu68 up to 1.1.0-beta.1 leaves the product's upper half in its 64-bit register, and "lsr.l dn,d" then shifts it down into
# the result (michalsc/Emu68 issue 347): a hash becomes a wild index. The two instructions change nothing on a real 68k.
s=$1 o=$2; shift 2
m68k-amigaos-gcc "$@" -S "$s" -o "$o.s" || exit 1
awk '{ print }
/^[ \t]*mul[su]\.l[ \t]/ { d = $0; sub(/[ \t]*(\||;).*$/, "", d); sub(/[ \t]+$/, "", d); d = substr(d, length(d) - 1);
  if (d !~ /^d[0-7]$/) { print "cc.sh: " $0 > "/dev/stderr"; bad = 1 }
  print "\tnot.l " d "\n\tnot.l " d }
END { exit bad }' "$o.s" > "$o.n.s" || exit 1
m68k-amigaos-gcc $CPU -c "$o.n.s" -o "$o" || exit 1
rm -f "$o.s" "$o.n.s"
