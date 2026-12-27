"""Reads Profile.bin (amiga/measure_amiga.c): where the time went.
usage: read_profile.py Profile.bin AmiTESV.sym     (from amiga/build.sh, of the very program that wrote the file)"""
import bisect, collections, struct, sys

d = open(sys.argv[1], "rb").read()
syms = [(int(a, 16), s.lstrip("_")) for a, s in (l.split() for l in open(sys.argv[2]))]
syms.sort()
at = [s[0] for s in syms]
by = {s[1]: s[0] for s in syms}
magic, n, longs, total, vec, game, _, _ = struct.unpack(">8I", d[:32])
assert magic == 0x414D5331, "not a Profile.bin"
move, pos = vec - by["am_vec"], 32
end = by["etext"]
others = []  # address of a library's function, its name
for _ in range(2):
    count = struct.unpack_from(">I", d, pos)[0]
    pos += 4
    for _ in range(count):
        name, base, k = struct.unpack_from(">32sII", d, pos)
        pos += 40
        name = name.split(b"\0")[0].decode("latin-1")
        for i, t in enumerate(struct.unpack_from(">%dI" % k, d, pos)):
            if t:
                others.append((t, "%s -%d" % (name, 6 * (i + 1))))
        pos += 4 * k
others.sort()
oat = [o[0] for o in others]


def name_of(a):
    if 0 <= a - move < end:
        return syms[bisect.bisect_right(at, a - move) - 1][1]
    i = bisect.bisect_right(oat, a) - 1
    if i >= 0 and a - oat[i] < 0x40000:
        return "[%s]" % others[i][1]
    return "[elsewhere]"


tasks, self_, callers, incl, marks = (collections.Counter() for _ in range(5))
frames = collections.defaultdict(set)
play = 0
for i in range(n):
    r = struct.unpack_from(">%dI" % longs, d, pos + i * longs * 4)
    pc, task, mark = r[:3]
    state = ("play", "loading", "menu")[min(mark & 15, 2)]
    marks[state] += 1
    frames[state].add(mark >> 4)
    if state != "play":
        continue
    play += 1
    tasks["game" if task == game else hex(task)] += 1
    if task != game:
        continue
    me = name_of(pc)
    self_[me] += 1
    chain = [me]
    for v in r[3:]:  # whatever on the stack points into the program right after some call: near enough to a call chain
        if v & 1 or not 0 <= v - move < end:
            continue
        s = name_of(v)
        if s != chain[-1]:
            chain.append(s)
    callers[(me, chain[1] if len(chain) > 1 else "?")] += 1
    for s in set(chain):
        incl[s] += 1
print("%d samples kept of %d" % (n, total))
for s in marks:
    print("  %-8s %6.1f s, %5d frames, %5.1f ms a frame" % (s, marks[s] / 50, len(frames[s]), marks[s] * 20 / max(1, len(frames[s]))))
ms = 20 / max(1, len(frames["play"]))  # a sample in ms per frame of play
for title, c, k in (("tasks", tasks, 12), ("the game itself, by function", self_, 70), ("with what it calls (from the stack, rough)", incl, 90), ("function < caller", callers, 60)):
    print("\n%s, ms a frame in play" % title)
    for s, v in c.most_common(k):
        print("%7.2f  %s" % (v * ms, " < ".join(s) if isinstance(s, tuple) else s))
