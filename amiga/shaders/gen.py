import re,subprocess,os
R='/tmp/w/a3/android/app/src/main/cpp/android/'
g=open(R+'gles_core.c').read();h=open(R+'gles.h').read()
en=re.search(r'enum \{ K_LIT.*?\};',h,re.S).group(0);pf='\n'.join(re.findall(r'^#define PF_.*$',h,re.M))
src=g[g.index('static const char k_vs_head[]'):g.index('static GlProg s_prog[400]')]
d=g[g.index('static const struct { u32 f; const char *n; } k_def[]'):g.index('p->id = glCreateProgram();')]
c='''#include <stdio.h>
#include <string.h>
#include <stdint.h>
typedef uint32_t u32;typedef uint64_t u64;typedef unsigned GLuint;typedef unsigned GLenum;
#define OSK_ARRAY_COUNT(a) (sizeof(a)/sizeof(*(a)))
#define GL_VERTEX_SHADER 1
#define GL_FRAGMENT_SHADER 2
'''+en+'\n'+pf+'\n'+src+'''
static GLuint compile(GLenum t,const char*a,const char*b,const char*c,const char*d,u32 key){char n[99];sprintf(n,"s/%08x.%s",key,t==1?"vert":"frag");FILE*f=fopen(n,"wb");fputs(a,f);fputs(b,f);fputs(c,f);fputs(d,f);fclose(f);return 0;}
static void one(u32 key){'''+d.replace('const GLuint v =','(void)').replace('const GLuint f =','(void)')+'''}
static u32 L[2000];static int N;static void K(u32 k){for(int i=0;i<N;i++)if(L[i]==k)return;L[N++]=k;one(k);}
int main(int c,char**v){for(int i=1;i<c;i++){u32 k;sscanf(v[i],"%x",&k);K(k);}int seen=N;
u32 fog[3]={PF_FOLD,PF_FOLD|PF_LINFOG,0},pl[3]={0,PF_PL2,PF_PL4},pal[4]={0,PF_PALC,PF_PALA,PF_PALC|PF_PALA},at[2]={0,PF_AT};
for(int a=0;a<2;a++)for(int d=0;d<2;d++)for(int p=0;p<(a?1:4);p++){u32 k=at[a]|(d?PF_ADD:0)|pal[p];K(K_EFFECT|k);K(K_EFFECT|k|PF_FALLOFF);K(K_PARTICLE|k);}
for(int d=0;d<2;d++)for(int p=0;p<4;p++)for(int f=0;f<2;f++)K(K_EFFECT|PF_FAR|(d?PF_ADD:0)|pal[p]|(f?PF_FALLOFF:0)); /* auroras and the like */
for(int n=1;n<=5;n++)for(int p=0;p<3;p++)K(K_TERRAIN|PF_LAYERS(n)|pl[p]);
for(int a=0;a<2;a++)for(int k=0;k<2;k++)K(K_LODLAND|PF_NOVA|at[a]|(k?PF_CUT:0));
K(K_TREELOD|PF_AT);K(K_GRASS|PF_AT);K(K_WATER);K(K_SKY);K(K_PRECIP);K(K_BLOOD);K(K_SKYLAYER);K(K_UI);K(K_SHADOW);K(K_MAPCLOUD);
for(int a=0;a<2;a++){for(int t=0;t<2;t++){u32 b=at[a]|(t?PF_TREE:0);K(b|PF_BATCH|PF_FOLD);for(int p=0;p<3;p++)for(int f=0;f<3;f++)for(int s=0;s<2;s++)K(b|pl[p]|fog[f]|(s?PF_SNOW:0));}
 for(int s=0;s<2;s++){u32 b=at[a]|PF_NOVA|(s?PF_LODSNOW:0);K(b|PF_BATCH|(s?0:PF_FOLD));for(int k=0;k<2;k++)for(int f=0;f<3;f++)K(b|(k?PF_CUT:0)|fog[f]);}}
K(PF_SNOW|PF_BATCH|PF_FOLD);K(PF_GLOW|PF_BATCH);for(int p=0;p<3;p++)K(PF_GLOW|pl[p]);
u32 sk[5]={0,PF_HAIR,PF_TINT,PF_FACE,PF_FACE|PF_DETAIL},bo[3]={0,PF_BONE8,PF_BONE24};
for(int s=0;s<5;s++)for(int a=0;a<2;a++)for(int b=0;b<3;b++)for(int p=0;p<3;p++)for(int f=0;f<2;f++)K(PF_SKIN|sk[s]|at[a]|bo[b]|pl[p]|fog[f]);
for(int s=1;s<5;s++)for(int a=0;a<2;a++)for(int p=0;p<3;p++)for(int f=0;f<2;f++)K(sk[s]|at[a]|pl[p]|fog[f]);
for(int a=0;a<2;a++)for(int p=0;p<3;p++){K(PF_GLOW|at[a]|pl[p]);K(PF_GLOW|PF_SNOW|at[a]|pl[p]);} /* never folded fog: gles_draw.c */
/* 1.1.3: snow on far mountains by their normal map, effect shaders over bodies, bodies with holes */
for(int k=0;k<2;k++)for(int f=0;f<3;f++)for(int p=0;p<2;p++)K(PF_NOVA|PF_LODSNOW|PF_SNOWPX|(k?PF_CUT:0)|fog[f]|(p?0:0));
K(PF_NOVA|PF_LODSNOW|PF_SNOWPX|PF_BATCH|PF_FOLD);K(PF_NOVA|PF_LODSNOW|PF_BATCH|PF_FOLD);K(PF_NOVA|PF_LODSNOW|PF_AT|PF_BATCH|PF_FOLD);
u32 mc[3]={0,PF_AT,PF_HOLES};
for(int b=0;b<4;b++)for(int d=0;d<2;d++)for(int p=0;p<4;p++)for(int c=0;c<3;c++)K(K_MEMBRANE|(b<3?PF_SKIN|bo[b]:0)|(d?PF_ADD:0)|pal[p]|mc[c]);
for(int s=0;s<5;s++)for(int b=0;b<4;b++)for(int f=0;f<2;f++)K(PF_HOLES|sk[s]|(b<3?PF_SKIN|bo[b]:0)|fog[f]);
u32 w[]={@W@};for(unsigned i=0;i<sizeof w/4;i++)K(w[i]);
FILE*kf=fopen("keys.txt","wb");for(int i=0;i<N;i++)fprintf(kf,"%x\\n",L[i]);fclose(kf);
printf("%d %d\\n",seen,N);}
'''
w=re.search(r'k_warm\[\] = \{(.*?)\};',g,re.S).group(1)
c=c.replace('@W@',w)
open('dump.c','w').write(c);os.makedirs('s',exist_ok=True)
subprocess.check_call(['gcc','-w','-o','dump','dump.c'])
keys=re.findall(r'gles: program (0x[0-9a-f]+)',open('/tmp/w/real.log').read())
subprocess.check_call(['./dump']+keys)
