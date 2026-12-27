# synthetic converted folder: random textures / meshes, checks against the converter's own osk-textail
import sys,os,struct,random,subprocess,shutil
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)));sys.dont_write_bytecode=True
import amiga_daten as A
random.seed(5);S='/tmp/amitesv-test/src';D='/tmp/amitesv-test/dst';shutil.rmtree('/tmp/amitesv-test',True);os.makedirs(S);os.makedirs(D)
def tex(w,h,fmt,cls,flags=0):
    eb={1:8,3:16,6:0}[fmt];off=[];d=b'';l=0
    while True:
        a,b=max(1,w>>l),max(1,h>>l);off.append(len(d));d+=random.randbytes((max(1,(a+3)//4)*max(1,(b+3)//4)*eb) if eb else a*b*4);l+=1
        if min(a,b)==1:break
    d1=d
    if flags&1:d=d*6
    return struct.pack('<4sHHHHBBBBHHII',b'OSKT',1,flags,w,h,l,fmt,0,cls,w,h,128,len(d))+struct.pack('<16I',*(off+[0]*(16-l)))+struct.pack('<I',len(d1))+b'\0'*32+d
def mesh(ms):
    h=bytearray(112);h[:4]=b'OSKM';struct.pack_into('<H',h,18,len(ms));struct.pack_into('<I',h,92,112)
    return bytes(h)+b''.join(struct.pack('<5QIB',*m)+b'\0'*(112-45) for m in ms)
def pak(p,ents):
    es=sorted(ents);out=bytearray(64);toc=[];names=b''
    for k,t,n,b in es:
        out+=b'\0'*(-len(out)%64);toc.append((k,len(out),len(b),len(b),t,0,len(names)));names+=n.encode()+b'\0';out+=b
    out+=b'\0'*(-len(out)%64);o=len(out)
    for e in toc:out+=struct.pack('<QQIIHHI',*e)
    no=len(out);out+=names
    struct.pack_into('<4sHHIIQQQI',out,0,b'OSKP',1,64,len(toc),0,o,no,len(names),0);open(p,'wb').write(out)
K=lambda:random.getrandbits(63)|1
T={}
def t(pk,name,*a):
    k=K();T[name]=k;P.setdefault(pk,[]).append((k,2,name,tex(*a)));return k
P={}
d1=t('textures.osk','textures/a.dds',512,512,1,2);n1=t('textures.osk','textures/a_n.dds',512,512,3,7)
d2=t('textures.osk','textures/b.dds',256,128,1,2);d3=t('textures.osk','textures/c.dds',1024,64,6,1);ui=t('textures.osk','textures/ui.dds',512,512,1,6)
lod=t('textures.osk','textures/lod.dds',1024,1024,1,5);w_n=t('textures.osk','textures/water_n.dds',512,512,1,7);cube=t('textures.osk','textures/cube.dds',256,256,1,0,1)
sk_n=t('textures.osk','textures/named_n.dds',512,512,1,7);un=t('textures.osk','textures/unused.dds',512,512,1,2)
pt=t('particles_tex.osk','textures/p.dds',1024,1024,3,0)
P['particles_tex.osk'].append(P['textures.osk'][2]);P['textures.osk'][2]=P['textures.osk'][2][:3]+(tex(256,128,1,2),)  # b twice, another
P['actors_npc_tex.osk']=[P['textures.osk'][0]]  # a twice, the same
P['meshes.osk']=[(K(),1,'meshes/weapons/a.nif',mesh([(d1,n1,0,cube,sk_n,0,1),(d2,0,0,0,0,0,0),(d3,w_n,0,0,0,1<<14,6),(ui,0,lod,0,0,0,0)])),(K(),1,'meshes/else/z.nif',mesh([(un,0,0,0,0,0,0)]))]
P['sky.osk']=[(K(),0,'sky',struct.pack('<4Q',1,2,sk_n,3))]
for f in A.CUT:P.setdefault(f,[(K(),0,'x',b'12345678')])
for f in ('atsolid.osk','lodsnow.osk','actorlod.osk'):P[f]=[(K(),0,'x',b'abcdefgh'*8)]
mk=[e[0] for e in P['meshes.osk']]
P['actorlod.osk']=[(k^1<<40,18,'l',struct.pack('<4sHHQQ',b'OSAL',1,48,k,0)+b'\0'*24) for k in mk]  # of a kept mesh and of one left out
for f,e in P.items():pak(S+'/'+f,e)
def tail(d):subprocess.run([os.environ.get('OSK_TEXTAIL','osk-textail')]+sys.argv[1:]+['--out',d+'/tt.osk',d+'/textures.osk',d+'/particles_tex.osk',d+'/actors_npc_tex.osk'],check=True,capture_output=True)
tail(S);os.rename(S+'/tt.osk',S+'/textures_tail.osk');open(S+'/actors_placements.csv','w').write('world,x,y,cell,meshes\n')
os.environ['AMIGA_DATEN_LOG']='1'
sel=A.select(S);A.write(S,D,sel,lambda s:None);tail(D)
def ents(p):
    h,E,_=A.load(p);b=open(p,'rb').read();return {e[0]:(e,b[e[1]:e[1]+e[2]]) for e in E}
assert list(ents(D+'/actorlod.osk'))==[mk[0]^1<<40]
e=ents(D+'/textures.osk');inv={v:k for k,v in T.items()}
print(sorted((inv[k],struct.unpack_from('<HHB',b,8)) for k,(x,b) in e.items()));
s=ents(S+'/textures.osk');assert T['textures/a.dds'] not in e and T['textures/b.dds'] not in e
for q in('particles_tex','actors_npc_tex'):e.update(ents(D+'/'+q+'.osk'));s.update(ents(S+'/'+q+'.osk'))
for n in('textures/a.dds','textures/c.dds','textures/b.dds'):
    b=e[T[n]][1];o=s[T[n]][1];assert o.endswith(b[128:]) and struct.unpack_from('<I',b,24)[0]==len(b)-128==struct.unpack_from('<I',b,92)[0]
a,=ents(D+'/textures_tail.osk').values();b,=ents(D+'/tt.osk').values()
def rows(x):
    x=x[1];n,eo,do,ds=struct.unpack_from('<4I',x,8);r={}
    for i in range(n):
        q=bytearray(x[eo+i*48:eo+i*48+48]);to,ts=struct.unpack_from('<II',q,20);r[bytes(q[:8])]=(bytes(q[8:20]+q[24:]),x[do+to:do+to+ts])
    return r
y=rows(b);y.pop(struct.pack('<Q',d2))  # its tail was of the copy that is gone: it loads whole
assert rows(a)==y,'tails';print('tail rows equal to osk-textail:',len(rows(a)))
