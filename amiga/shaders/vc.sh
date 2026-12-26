d=/tmp/w/sh6/run/$1; mkdir -p $d; cp /tmp/w/vs2/v3dglslc3 /tmp/w/sh6/s/$1.vert /tmp/w/sh6/s/$1.frag $d/; cd $d
timeout 200 /tmp/w/va/bin/vamos -C 68040 -H disable -m 262144 -s 512 -V w:$d -- w:v3dglslc3 -o w: w:$1.vert w:$1.frag > log 2>&1; echo "$1 rc=$? $(ls $d | grep -c v3dp)"; rm -f v3dglslc3
