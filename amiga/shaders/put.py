import os,struct,shutil,re
from blake3 import blake3
sh=lambda st,s:struct.pack('<II',st,len(s))+s
B='/tmp/w/sh6/';P='/tmp/w/pkg/shaders/';n=bad=0
for k in sorted(set(open(B+'miss').read().split())|set(open(B+'miss1').read().split())):
    d=B+'run/'+k+'/'
    if not os.path.isdir(d): bad+=1;continue
    v,f=(open(B+'s/'+k+e,'rb').read() for e in('.vert','.frag'));h=blake3(sh(0,v)+sh(4,f)).hexdigest()
    ps=[x for x in os.listdir(d) if x.endswith('.v3dp')]
    if len(ps)!=1: bad+=1;print('fehlt',k);continue
    b=open(d+ps[0],'rb').read()
    assert b[:4]==b'V3DP' and b[40:72].hex()==h,k
    for e in('.v3dp','.v3dw'):
        s=d+ps[0][:-5]+e
        if os.path.exists(s): shutil.copyfile(s,P+h[:24]+e)
    for st,t in((0,v),(4,f)): open(P+blake3(sh(st,t)).hexdigest()[:24]+'.v3ds','wb').write(b'v3ds 1\n')
    n+=1
print(n,'ok',bad,'offen',len(os.listdir(P)),sum(os.path.getsize(P+x) for x in os.listdir(P)))
