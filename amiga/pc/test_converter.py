# Runs the converter's questions and what it does with the finished files, with a made-up Skyrim and stand-ins for the conversion
# itself and for making the files smaller (test_data.py tests that).
#   test_converter.py folder-with-scripts   (this repository, or the released converter)
import os, shutil, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
REL = os.path.abspath(sys.argv[1])
T = tempfile.mkdtemp()
STANDIN = '''
import sys
if __name__ == "__main__":
    import os
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import convert_all as c
    a = sys.argv[1:]
    out = a[a.index("--out") + 1]
    os.makedirs(out + "/.stages", exist_ok=True)
    print(" ".join(a), file=open(out + "/../args.txt", "w"))
    stop = os.environ.get("T_STOP")
    print("@@ BEGIN 3\\n@@ STAGE 1 3 records x\\n== x\\n@@ DONE records 1\\n@@ STAGE 3 3 pvs x y\\n== y\\n@@ STAGE 2 3 env x\\n@@ SKIP env")
    def put(f, s):
        open(out + "/" + f + ".tmp", "w").write(s); os.replace(out + "/" + f + ".tmp", out + "/" + f)
    os.makedirs(out + "/logs", exist_ok=True)
    open(out + "/logs/env.log", "w").write(c.LEFT_OUT + "textures/x.dds: damaged\\n" if os.environ.get("T_BAD") else "")
    files = {"a.osk": "same", "b.osk": os.environ.get("T_B", "one"), "title.oswf": "t"}
    if os.environ.get("T_OLD"): files["old.osk"] = "x"
    for f, s in files.items():
        if not os.path.isfile(out + "/" + f) or open(out + "/" + f).read() != s: put(f, s)
    for s in c.STAGES:
        if s != "pvs" or not stop: open(out + "/.stages/" + s + ".done", "w").write("format %d\\n" % c.STAGE_FORMAT.get(s, 1))
    put("left.txt", "no")
    put("opensk_manifest.txt", "complete yes\\n" + "".join("file %s %d\\n" % (f, len(s)) for f, s in files.items()))
    if stop: print("went wrong\\n@@ FAIL pvs LOG\\n@@ END fail"); sys.exit(1)
    print("@@ END ok"); sys.exit(0)
'''


SMALLER = '''
import os, shutil
class Stop(Exception):
    pass
def check(src):
    pass
def select(src, whole):
    print("whole" if whole else "riverwood")
    return [None] * 5 + [{}]
def write(src, dst, sel, say, whole):
    for f in os.listdir(src):
        if f.endswith((".osk", ".oswf")):
            shutil.copy(src + "/" + f, dst)
    return 1000000
'''


def game(name, se):
    d = os.path.join(T, name, 'Data')
    os.makedirs(d + '/Strings')
    import convert_all
    open(d + ('/Skyrim - Meshes0.bsa' if se else '/Skyrim - Meshes.bsa'), 'w').close()
    for f in convert_all.needed_game_files(d) + ['Skyrim - Voices_de0.bsa' if se else 'Skyrim - Voices.bsa', 'Dawnguard.esm', 'Dawnguard.bsa',
                                                 'Strings/Skyrim_German.STRINGS'] + (['Strings/Skyrim_French.STRINGS'] if se else []):
        open(os.path.join(d, f), 'w').close()
    return d


def run(keys, want, **env):
    p = subprocess.run([sys.executable, T + '/c/amiga/converter.py'], input=keys, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                       env=dict(os.environ, HOME=T, FFMPEG=sys.executable, **env))
    for w in want:
        assert w in p.stdout, (w, p.stdout)
    assert 'Traceback' not in p.stdout, p.stdout
    return p.stdout


os.makedirs(T + '/c/bin')
os.makedirs(T + '/c/amiga')
shutil.copytree(REL + '/scripts', T + '/c/scripts')
for f in ('converter.py', 'film.py'):
    shutil.copy(os.path.join(HERE, f), T + '/c/amiga/')
with open(T + '/c/amiga/amiga_data.py', 'w') as f:
    f.write(SMALLER)
sys.path.insert(0, REL + '/scripts')
import convert_all
for t in convert_all.CONVERTERS:
    open(T + '/c/bin/' + t, 'w').close()
with open(T + '/c/scripts/convert_all.py') as f:
    real = f.read()
with open(T + '/c/scripts/convert_all.py', 'w') as f:
    f.write(STANDIN + real)
old, se = game('old', False), game('se', True)
c = T + '/c/'
args = lambda: open(c + 'args.txt').read()

run('\n', ['not found by itself', 'Stopped.'])
run(os.path.dirname(old) + '\n\n\n\n', ['Dawnguard', 'about 3.4 GB', 'Step 1 of 3: Items', 'Step 2 of 3: What', '1 of 3 steps were done already', 'whole\n',
                                       'no Video', 'Done: 1 MB'], T_OLD='1')
assert sorted(os.listdir(c + 'Data')) == ['a.osk', 'b.osk', 'old.osk', 'title.oswf']
assert '--dlc auto' in args() and '--lang German' in args() and '--skip film' in args() and '--no-extra' not in args()
os.remove(c + 'Work/old.osk')
out = run(se + '\n\n1\n2\n2\n', ['Special Edition', 'are in German', '1 = German', '2 = French', 'about 2.8 GB', 'Data-new-only', 'can delete these files', 'old.osk'], T_B='two')
assert 'Weather' not in out  # nothing to do for it
assert '--lang German' in args() and '--dlc none' in args() and '--no-extra-voices' in args()
assert os.listdir(c + 'Data-new-only') == ['b.osk'] and open(c + 'Data/b.osk').read() == 'two' and not os.path.exists(c + 'Data/old.osk')
assert 'could be read' not in run(old + '\n\n\n\n', ['same as before'], T_B='two')
run(old + '\n\n\n\n', ['1 picture of your Skyrim is left out', 'textures/x.dds: damaged', 'verify', 'Done: 1 MB'], T_B='two', T_BAD='1')
assert not os.path.exists(c + 'Data-new-only')
shutil.rmtree(c + 'Work')
run(old + '\n\n\n\n', ['did not finish', 'went wrong', 'LOG'], T_STOP='1')
assert os.path.isfile(c + 'answers.json')
run('2\n', ['tables of what is in view', 'Part 2', 'Done: 1 MB'])
run(old + '\n\n\n\n', ['did not finish'], T_STOP='1')  # the answers went with the end before
out = run('1\n', ['tables of what is in view', 'Part 1', 'Done: 1 MB'])
assert 'Your Skyrim has add-ons' not in out and not os.path.exists(c + 'answers.json')
run(old + '\n2\n', ['did not finish'], T_STOP='1')
assert '--dlc none' in args() and '--no-extra-voices' not in args()
os.remove(c + 'Work/.stages/records.done')
out = run('1\n', ['was stopped before its end', 'German', 'riverwood', 'Done: 1 MB'])
assert 'Your Skyrim has add-ons' not in out
os.remove(c + 'bin/osk-mesh')
run('', ['osk-mesh', 'virus scanner'])
shutil.rmtree(T)
print('ok')
