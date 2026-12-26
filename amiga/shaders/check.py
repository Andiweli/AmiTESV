import sys,os,struct
from blake3 import blake3
sh=lambda st,s:struct.pack('<II',st,len(s))+s
P='/tmp/w/pkg/shaders/'
miss=[]
seen={}
for n in sorted(os.listdir('s')):
    if n.endswith('.vert'):
        k=n[:-5];v=open('s/'+n,'rb').read();f=open('s/'+k+'.frag','rb').read()
        h=blake3(sh(0,v)+sh(4,f)).hexdigest()[:24]
        if not os.path.exists(P+h+'.v3dp') and h not in seen: miss.append(k);seen[h]=k
print(len(miss));open('miss','w').write('\n'.join(miss)+'\n')
import re
keys={'%08x'%int(x,16) for x in re.findall(r'gles: program (0x[0-9a-f]+)',open('/tmp/w/real.log').read())}
print(sorted(keys&set(miss)))
