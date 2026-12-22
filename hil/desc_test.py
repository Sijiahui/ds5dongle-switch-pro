"""Run only the isolated Pro2 USB descriptors on this host. CC = Zig compiler path."""
import sys,zipfile,subprocess,tempfile,io
from pathlib import Path
cc=str(Path(sys.argv[1]).resolve())
main=r"""
#include <stdio.h>
#include <assert.h>
int main(void){
 for(int hs=0;hs<2;hs++)for(int other=0;other<2;other++){
  const uint8_t *p=pro2_config_descriptor(hs,other);
  assert(p[1]==(other?7:2) && p[2]==80 && p[4]==2);
  unsigned seen=0;
  for(unsigned i=0;i<80;i+=p[i]){
   assert(p[i]>=2 && i+p[i]<=80);
   if(p[i+1]!=5)continue;
   assert(p[i]==7);
   int ep=p[i+2],type=p[i+3],size=p[i+4]+256*p[i+5],n=ep&15;
   assert(n>=1 && n<=4 && !(seen&(1<<n)));
   seen|=1<<n;
   if(ep==0x84 || ep==1)assert(type==3 && size==64 && p[i+6]==(hs?6:4));
   else assert((ep==0x82||ep==3) && type==2 && size==(hs?512:64));
  }
  assert(seen==30);
  printf("hs=%d other=%d HID=64 interval=%d bulk=%d PASS\n",hs,other,hs?6:4,hs?512:64);
 }
 return 0;
}
"""
for tag in ['A2','A3']:
    print('snapshot',tag,flush=True)
    z=zipfile.ZipFile('packages/'+tag+'.zip')
    snap=zipfile.ZipFile(io.BytesIO(z.read('source-snapshot.zip')))
    s=snap.read('src/pro2.c').decode()
    body=s[s.index('static const uint8_t hid[]='):s.index('const uint8_t *pro2_os_properties')]
    with tempfile.TemporaryDirectory() as d:
        for n in snap.namelist():
            if n.startswith('src/') and n.endswith('.h'):Path(d,Path(n).name).write_bytes(snap.read(n))
        Path(d,'desc.c').write_text('#include <string.h>\n#include "pro2.h"\n'+body+main,encoding='utf8')
        exe=Path(d,'check.exe')
        subprocess.run([cc,'cc','-std=c11','desc.c','-o',str(exe)],cwd=d,check=True)
        subprocess.run([str(exe)],cwd=d,check=True)
