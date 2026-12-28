#!/usr/bin/env python3
# The precompiled shaders of the package (folder "shaders"): without them ogles3.library starts its 19 MB compiler during play.
#   make.py WORK OUT COMPILER...
# WORK keeps the sources and what is compiled already; COMPILER is run in a folder with name.vert and name.frag, followed by
# those two names, and must leave name-name.v3dp (and .v3dw): v3dglslc3 of ogles3.library, on a PC through vamos, e.g.
#   vamos -C 68040 -H disable -m 262144 -s 512 -V w:/path/of/v3dglslc3 -- w:v3dglslc3 -o "" (3 to 7 s for each program)
# keys.txt lists the programs the game can ask for; it goes into the package too (gles_core.c, nearest_there). A program is
# named by the hash of its whole text: after a change of the shaders in gles_core.c only the changed ones are compiled again
# (what OUT already has stays), and what nothing asks for any more goes.
import os
import re
import shutil
import struct
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

from blake3 import blake3

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, '..', '..', 'android', 'app', 'src', 'main', 'cpp', 'android')


def between(text, a, b):
    return text[text.index(a):text.index(b)]


def sources(work):
    """Lets the C code of the game write the text of every program to WORK/s."""
    with open(os.path.join(SRC, 'gles_core.c')) as f:
        core = f.read()
    with open(os.path.join(SRC, 'gles.h')) as f:
        head = f.read()
    body = between(core, 'static const struct { u32 f; const char *n; } k_def[]', 'p->id = glCreateProgram();')
    body = body.replace('const GLuint v =', '(void)').replace('const GLuint f =', '(void)')
    code = '\n'.join([
        '#include <stdio.h>', '#include <string.h>', '#include <stdint.h>',
        'typedef uint32_t u32; typedef uint64_t u64; typedef unsigned GLuint; typedef unsigned GLenum;',
        '#define OSK_ARRAY_COUNT(a) (sizeof(a) / sizeof(*(a)))', '#define GL_VERTEX_SHADER 1', '#define GL_FRAGMENT_SHADER 2',
        re.search(r'enum \{ K_LIT.*?\};', head, re.S).group(0), '\n'.join(re.findall(r'^#define PF_.*$', head, re.M)),
        between(core, 'static const char k_vs_head[]', 'static GlProg s_prog[400]'),
        'static GLuint compile(GLenum t, const char *a, const char *b, const char *c, const char *d, u32 key) {',
        '    char n[99]; sprintf(n, "s/%08x.%s", key, t == 1 ? "vert" : "frag");',
        '    FILE *f = fopen(n, "wb"); fputs(a, f); fputs(b, f); fputs(c, f); fputs(d, f); fclose(f); return 0; }',
        'static void one(u32 key) {', body, '}',
        'int main(int c, char **v) { for (int i = 1; i < c; i++) { u32 k; sscanf(v[i], "%x", &k); one(k); } return 0; }'])
    os.makedirs(os.path.join(work, 's'), exist_ok=True)
    with open(os.path.join(work, 'dump.c'), 'w') as f:
        f.write(code)
    subprocess.check_call(['gcc', '-w', '-o', 'dump', 'dump.c'], cwd=work)
    with open(os.path.join(HERE, 'keys.txt')) as f:
        keys = f.read().split()
    subprocess.check_call([os.path.join(work, 'dump'), *keys], cwd=work)
    return ['%08x' % int(k, 16) for k in keys]


def stage(kind, text):
    return struct.pack('<II', kind, len(text)) + text


def digest(data):
    return blake3(data).hexdigest()


def main():
    work, out, compiler = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2]), sys.argv[3:]
    os.makedirs(out, exist_ok=True)
    programs = {}
    for key in sources(work):
        text = []
        for ext in ('.vert', '.frag'):
            with open(os.path.join(work, 's', key + ext), 'rb') as f:
                text.append(f.read())
        v, f = stage(0, text[0]), stage(4, text[1])
        programs.setdefault(digest(v + f), (key, digest(v), digest(f)))

    def build(item):
        name, (key, v, f) = item
        if os.path.isfile(os.path.join(out, name[:24] + '.v3dp')) and all(os.path.isfile(os.path.join(out, s[:24] + '.v3ds')) for s in (v, f)):
            return None
        d = os.path.join(work, 'run', name[:24])
        done = os.path.join(d, key + '-' + key + '.v3dp')
        if not os.path.isfile(done):
            shutil.rmtree(d, ignore_errors=True)
            os.makedirs(d)
            for ext in ('.vert', '.frag'):
                shutil.copyfile(os.path.join(work, 's', key + ext), os.path.join(d, key + ext))
            with open(os.path.join(d, 'log'), 'wb') as log:
                subprocess.call([*compiler, key + '.vert', key + '.frag'], cwd=d, stdout=log, stderr=log)
        if not os.path.isfile(done):
            return key
        with open(done, 'rb') as p:
            h = p.read(72)
        if h[:4] != b'V3DP' or h[40:72].hex() != name:
            return key
        for ext in ('.v3dp', '.v3dw'):
            if os.path.isfile(done[:-5] + ext):
                shutil.copyfile(done[:-5] + ext, os.path.join(out, name[:24] + ext))
        for s in (v, f):
            with open(os.path.join(out, s[:24] + '.v3ds'), 'wb') as p:
                p.write(b'v3ds 1\n')
        return None

    with ThreadPoolExecutor(os.cpu_count()) as pool:
        bad = [k for k in pool.map(build, programs.items()) if k]
    used = {n[:24] for name, (_, v, f) in programs.items() for n in (name, v, f)}
    for n in os.listdir(out):
        if n.split('.')[0] not in used and n.split('.')[-1] in ('v3dp', 'v3dw', 'v3ds'):
            os.remove(os.path.join(out, n))
    shutil.copyfile(os.path.join(HERE, 'keys.txt'), os.path.join(out, 'keys.txt'))
    print(f'{len(programs) - len(bad)} programs' + (f', failed: {" ".join(bad)}' if bad else ''))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
