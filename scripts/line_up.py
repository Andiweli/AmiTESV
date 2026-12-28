#!/usr/bin/env python3
"""The same line-up before the camera of the original game and of the real Vita, in pairs (docs/audit/SIDE_BY_SIDE.md).

  scripts/line_up.py vita [PART..]        writes build/line_up/PART.txt, a script for the Vita (at most 3 minutes each) ..
  scripts/line_up.py original [PART..]    plays it in the original on this computer (no window, no sound): build/line_up/PART/
  scripts/line_up.py sheet PART RUN       .. and puts both on one sheet, build/line_up/PART.png. RUN: the run's folder in
                                          bench/hardware (its pictures are in ~/OpenSK-Vita-shots/RUN), or a folder of pictures
  scripts/line_up.py list                 the parts and who is in them

The pictures show the game's own work: they stay on this computer."""
import glob
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import side_by_side as sbs  # noqa: E402

OUT = os.path.join(ROOT, "build", "line_up")
SHOTS = os.path.expanduser("~/OpenSK-Vita-shots")
Y = -14000  # open tundra west of Whiterun. Everybody comes 500 units further east than the one before, so that nobody lies in the
GROUND = (-5753, -5708, -5759, -5775, -5734, -5712, -5681, -5726, -5694, -5591, -5622, -5617)  # picture of the next; the ground there, from x = -8000 on
CLEAR, HOUR = "81a", 13  # SkyrimClear


class Scene:
    """one list of steps, written down for either game"""

    def __init__(self, forms):
        self.f, self.steps, self.names, self.secs, self.turn = forms, [], [], 0.0, -1

    def form(self, name):
        return "%x" % self.f[name.lower()]

    def add(self, *step):
        self.steps.append(step)

    def con(self, *lines):
        self.add("con", list(lines))

    def wait(self, s):
        self.secs += s
        self.add("wait", s)

    def shot(self, name):
        self.secs += 0.3
        self.names.append(name)
        self.add("shot", name)

    def stand(self, pitch=4, back=0):
        """facing north: the original's placeatme puts them there, wherever one looks"""
        i = self.turn % len(GROUND)
        self.add("stand", -8000 + 500 * i, Y - back, GROUND[i] + 20, 0, pitch)

    def next(self, pitch=4):
        self.turn += 1
        self.stand(pitch), self.wait(0.5)

    def held(self, on):
        self.add("held", on)


def creature(label, base, far=250):
    """stands, attacks (or runs), lies dead. Nobody fights until it is told to."""
    def f(s):
        s.next(4 if far < 500 else 0), s.con("player.placeatme %s 1 %d 0" % (s.form(base), far)), s.wait(3), s.shot(label)
        s.con("tcai"), s.wait(1.6), s.shot(label + " 1"), s.wait(1.0), s.shot(label + " 2"), s.wait(1.4), s.shot(label + " 3")
        s.con("tcai", "killall"), s.wait(2.2), s.shot(label + " dead")
    f.label = label
    return f


def summon(label, spell):
    """comes, stands there, goes"""
    def f(s):
        s.next(), s.add("summon", s.form(spell)), s.wait(0.5), s.shot(label + " comes"), s.wait(3), s.shot(label)
        s.con("killall"), s.wait(0.7), s.shot(label + " goes"), s.wait(3)
    f.label = label
    return f


def spell(label, form, stream=False, pitch=10, at=None):
    """in the hand, on its way, where it strikes"""
    def f(s):
        s.next(4 if at else pitch)
        if at:
            s.con("player.placeatme %s 1 350 0" % s.form(at)), s.wait(1.5)
        s.add("spell", s.form(form)), s.wait(1.2)
        s.held(True), s.wait(1.4), s.shot(label + (" stream" if stream else " hand"))
        if stream:
            s.wait(1), s.shot(label + " stream 2")
        s.held(False)
        for i, t in enumerate((0.25, 0.4, 0.8, 1.5)):
            s.wait(t), s.shot(f"{label} {i + 1}")
        if at:
            s.con("killall")
    f.label = label
    return f


def raised(s):
    """a dead one gets up, and is ashes when it dies again"""
    s.next(16), s.con("player.placeatme %s 1 220 0" % s.form("EncBandit01Melee1HTankNordM")), s.wait(1.5), s.con("killall"), s.wait(3), s.shot("body")
    s.add("spell", s.form("RaiseZombie")), s.wait(1.2), s.held(True), s.wait(1.6), s.held(False), s.wait(1), s.shot("raised 1"), s.wait(3), s.shot("raised 2")
    s.con("killall"), s.wait(1.2), s.shot("ashes 1"), s.wait(3), s.shot("ashes 2")


raised.label = "raised"


def dressed(s):
    """a follower as she comes, in what she is given, and in her own again; a rich man robbed when dead"""
    s.next(), s.con("prid a2c94", "enable", "moveto player"), s.stand(4, 170), s.wait(3), s.shot("lydia")
    gear = [s.form(x) for x in ("ArmorDaedricCuirass", "ArmorDaedricHelmet", "ArmorDaedricBoots", "ArmorDaedricGauntlets", "DaedricGreatsword")]
    s.con("prid a2c94", *["additem %s 1" % g for g in gear]), s.wait(3), s.shot("lydia given")
    s.con("prid a2c94", *["removeitem %s 1" % g for g in gear]), s.wait(3), s.shot("lydia own")
    s.next(), s.con("prid %s" % NAZEEM, "moveto player"), s.stand(14, 170), s.wait(3), s.shot("nazeem")
    s.con("prid %s" % NAZEEM, "kill"), s.wait(4), s.shot("nazeem dead"), s.con("prid %s" % NAZEEM, "removeallitems"), s.wait(2), s.shot("nazeem robbed")


dressed.label = "dressed"
NAZEEM = "1a6a0"  # NazeemREF, set from the ids below

PARTS = {
    "animals": [creature("chicken", "EncChicken", 130), creature("cow", "EncCow"), creature("deer", "EncDeer"), creature("elk", "EncElk"), creature("fox", "EncFox", 170),
                creature("goat", "EncGoatWild"), creature("hare", "EncHare", 130), creature("horse", "EncHorseBrown"), creature("dog", "EncDog", 200), creature("mammoth", "EncMammothWild", 600),
                creature("horker", "EncHorker"), creature("mudcrab", "EncMudcrabMedium", 170)],
    "beasts": [creature("wolf", "EncWolf", 220), creature("bear", "EncBear"), creature("sabrecat", "EncSabreCat"), creature("skeever", "EncSkeever", 170), creature("spider", "EncFrostbiteSpider"),
               creature("troll", "EncTroll"), creature("giant", "EncGiant01", 500), creature("draugr", "EncDraugr01Melee1HHeadM00"), creature("skeleton", "EncSkeleton01Melee1H"),
               creature("falmer", "EncFalmer01MeleeA"), creature("chaurus", "EncChaurus"), creature("icewraith", "EncIceWraith")],
    "fighters": [creature("bandit", "EncBandit01Melee1HTankNordM"), creature("bandit2h", "EncBandit01Melee2HBerserkNordM"), creature("dremora", "EncDremoraMelee01"), creature("werewolf", "EncWerewolf06"),
                 creature("dwarvenspider", "EncDwarvenSpider02"), creature("sphere", "EncDwarvenSphere02"), creature("centurion", "EncDwarvenCenturion01", 400), creature("frostatronach", "EncAtronachFrost", 300),
                 creature("dragon", "EncDragon01Fire", 900)],
    "casters": [creature("flameatronach", "EncAtronachFlame"), creature("stormatronach", "EncAtronachStorm", 300), creature("spriggan", "EncSpriggan"), creature("hagraven", "EncHagraven"),
                creature("wispmother", "EncWispMother", 300), creature("dragonpriest", "EncDragonPriest", 300), creature("vampire", "EncVampire00NordF"), creature("warlock", "EncWarlock01TemplateFire"),
                creature("shaman", "EncFalmer01Shaman"), creature("dremoramage", "EncDremoraWarlock01"), creature("archer", "EncDremoraMissile01")],
    "summons": [summon("familiar", "ConjureFamiliar"), summon("flame", "ConjureFlameAtronach"), summon("frost", "ConjureFrostAtronach"), summon("storm", "ConjureStormAtronach"),
                summon("dremora", "ConjureDremoraLord"), raised, dressed],
    "spells": [spell("firebolt", "Firebolt"), spell("fireball", "Fireball"), spell("icespike", "IceSpike"), spell("icestorm", "IceStorm", pitch=2), spell("lightning", "LightningBolt"),
               spell("chain", "ChainLightning", at="EncBandit01Melee1HTankNordM"), spell("paralyze", "Paralyze", at="EncBandit01Melee1HTankNordM"),
               spell("soultrap", "SoulTrap", at="EncBandit01Melee1HTankNordM"), spell("fury", "Fury", at="EncBandit01Melee1HTankNordM"),
               spell("firerune", "FireRune", pitch=20)],
    "streams": [spell("flames", "Flames", True), spell("frostbite", "Frostbite", True), spell("sparks", "Sparks", True), spell("ward", "WardLesser", True, 0), spell("healing", "Healing", True, 0),
                spell("oakflesh", "Oakflesh", pitch=20), spell("candlelight", "Candlelight", pitch=0), spell("magelight", "Magelight")],
}


def build(part, forms):
    s = Scene(forms)
    for f in PARTS[part]:
        f(s)
    return s


def for_vita(s):
    o = ["limit 20", f"go 3c -8000 {Y} {GROUND[0] + 20} 0", "console tgm", f"console set gamehour to {HOUR}", f"console fw {CLEAR}", "console set timescale to 0", "console player.setav magicka 9000",
         "console killall", "console tcai", "view 1", "wait 3"]
    for st in s.steps:
        k = st[0]
        if k == "con":
            o += ["console " + c for c in st[1]]
        elif k == "wait":
            o.append(f"wait {st[1]:g}")
        elif k == "shot":
            o.append("shot " + st[1])
        elif k == "stand":
            o += ["tp %d %d %d 0" % st[1:4], "look %d %d" % (st[4], -st[5])]
        elif k == "spell":
            o += ["console player.addspell " + st[1], "spell 1 " + st[1], "press r"]
        elif k == "summon":
            o += ["console player.addspell " + st[1], "cast " + st[1]]
        elif k == "held":
            o.append("hold r" if st[1] else "hold 0")
    return "\n".join(o + ["quit"]) + "\n"


def for_original(s):
    o = ["start('riverwood')", f"cons(['tgm','fw {CLEAR}','set gamehour to {HOUR}','cow tamriel -2 -4']); wait(12)",
         f"stand(-8000,{Y},{GROUND[0] + 20},0,4); wait(1)", f"cons(['fw {CLEAR}','set gamehour to {HOUR}','set timescale to 0','player.setav magicka 9000','killall','tcai']); wait(2)", "drawn = False"]
    for st in s.steps:
        k = st[0]
        if k == "con":
            o.append(f"cons({st[1]!r})")
        elif k == "wait":
            o.append(f"wait({st[1]:g})")
        elif k == "shot":
            o.append(f"dump({st[1].replace(' ', '_')!r})")
        elif k == "stand":
            o.append("stand(%d,%d,%d,%d,%d)" % st[1:])
        elif k == "spell":
            o += [f"cons(['player.addspell {st[1]}','player.equipspell {st[1]} right'])", "if not drawn: tap('r'); drawn = True"]
        elif k == "summon":
            o.append(f"cons(['player.cast {st[1]} player'])")
        elif k == "held":
            o.append(f"button(0,{st[1]})")
    return "\n".join(o) + "\n"


def ours_pictures(run):
    """{name: file} of a run on the Vita"""
    d = run if os.path.isdir(run) else os.path.join(ROOT, "bench", "hardware", run)
    log = os.path.join(d, "log.txt")
    if os.path.isfile(log):
        named = re.findall(r"script: picture (\d+) = (.*)", open(log, errors="replace").read())
        shots = os.path.join(SHOTS, os.path.basename(os.path.normpath(d)))
        return {n.strip(): f"{shots}/shot_{i}.bmp" for i, n in named}
    return {os.path.splitext(os.path.basename(p))[0].replace("_", " "): p for p in glob.glob(d + "/*.png") + glob.glob(d + "/*.bmp")}


def sheet(part, run, names):
    from PIL import Image, ImageDraw
    theirs = {os.path.splitext(os.path.basename(p))[0].replace("_", " "): p for p in glob.glob(f"{OUT}/{part}/*.png")}
    ours = ours_pictures(run) if run else {}
    w, h, pairs = 480, 272, 2
    rows = (len(names) + pairs - 1) // pairs
    m = Image.new("RGB", (w * 2 * pairs + 8 * (pairs - 1), rows * h), "white")
    d = ImageDraw.Draw(m)
    for i, n in enumerate(names):
        for side, (what, p) in enumerate((("original", theirs.get(n)), ("ours", ours.get(n)))):
            x, y = (i % pairs) * (2 * w + 8) + side * w, i // pairs * h
            if p and os.path.isfile(p):
                m.paste(Image.open(p).convert("RGB").resize((w, h)), (x, y))
            else:
                d.rectangle((x, y, x + w - 1, y + h - 1), fill="gray")
            t = f"{n}: {what}" + ("" if p and os.path.isfile(p) else ", no picture")
            d.rectangle((x, y, x + 8 + 7 * len(t), y + 14), fill="black"), d.text((x + 4, y + 2), t, fill="yellow")
    m.save(f"{OUT}/{part}.png")
    print(f"{OUT}/{part}.png", f"{len(names)} pairs; original {len(set(names) & set(theirs))}, ours {len(set(names) & set(ours))}")


def main():
    if len(sys.argv) < 2 or sys.argv[1] not in ("vita", "original", "sheet", "list"):
        sys.exit(__doc__)
    what, rest = sys.argv[1], sys.argv[2:]
    parts = [p for p in (rest[:1] if what == "sheet" else rest) or PARTS]
    for p in parts:
        if p not in PARTS:
            sys.exit(f"no part {p}: {', '.join(PARTS)}")
    os.makedirs(OUT, exist_ok=True)
    os.makedirs(sbs.OUT, exist_ok=True)
    forms = sbs.editor_ids(sbs.OUT)
    global NAZEEM
    NAZEEM = "%x" % forms["nazeemref"]
    for p in parts:
        s = build(p, forms)
        if what == "list":
            print(f"{p:9s} {s.secs:4.0f} s, {len(s.names):2d} pictures: {', '.join(f.label for f in PARTS[p])}")
        elif what == "vita":
            open(f"{OUT}/{p}.txt", "w").write(for_vita(s))
            print(f"{OUT}/{p}.txt", f"about {s.secs + 25:.0f} s, {len(s.names)} pictures")
        elif what == "sheet":
            sheet(p, rest[1] if len(rest) > 1 else None, s.names)
        else:
            if sbs.original_runs():
                sys.exit("the original game is running already: one at a time")
            scene = f"{OUT}/{p}.original.py"
            open(scene, "w").write(for_original(s))
            subprocess.run([sbs.TOOLS + "/run.sh", "line_up_" + p, scene], check=True)
            os.makedirs(f"{OUT}/{p}", exist_ok=True)
            for q in glob.glob(f"{OUT}/{p}/*.png"):
                os.remove(q)
            for n in s.names:
                q = f"{sbs.TOOLS}/out/line_up_{p}/{n.replace(' ', '_')}.png"
                if os.path.isfile(q):
                    subprocess.run(["sips", "-Z", "960", q, "--out", f"{OUT}/{p}/{n.replace(' ', '_')}.png"], capture_output=True, check=True)
                    os.remove(q)
            sheet(p, None, s.names)


if __name__ == "__main__":
    main()
