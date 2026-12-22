"""Check both HS releases against source archives, controller setup and stock geometry."""
import sys,struct,hashlib,io,zipfile,json,zlib
from pathlib import Path as P
from capstone import Cs,CS_ARCH_RISCV,CS_MODE_RISCV32,CS_MODE_RISCVC
cs=Cs(CS_ARCH_RISCV,CS_MODE_RISCV32|CS_MODE_RISCVC)
cs.skipdata=True
def sha(b):return hashlib.sha256(b).hexdigest()
def check(x,what):
 if not x:raise RuntimeError(what)
def reg(b):
 found=[]
 for i in range(4096,len(b)-64,2):
  w=struct.unpack_from('<I',b,i)[0]
  if w & 0xfff0707f not in (0x20006013,0xdff07013):continue
  ins=list(cs.disasm_lite(b[i:i+64],i))
  if any(m=='ori' and o.endswith(', 0x10') for _,_,m,o in ins[:7]) and any(m=='c.andi' and o.endswith(', 0x10') for _,_,m,o in ins[:15]):
   print('USB_DEV_CTL',hex(i),' '.join(m+' '+o for _,_,m,o in ins[:10]))
   found.append(ins[0][2])
 return found
release=P('HS-release')
private=json.loads((release/'local_approval.json').read_text(encoding='utf-8-sig'))
folder=P('private-backups')/private['directory']
stock=(folder/'Haute42-3.27-1.bin').read_bytes()
check(len(stock)==4194304 and sha(stock)==private['sha256'] and stock==(folder/'Haute42-3.27-2.bin').read_bytes(),'stock checksum')
images={}
for tag in ['A2','A3']:
 root=P('HS-build')/tag
 path='packages/'+tag+'.zip'
 pkg=P(path).read_bytes()
 check(sha(pkg)==next(s[:64] for s in P('SHA256SUMS.txt').read_text(encoding='utf-8-sig').splitlines() if s.endswith('  '+path)),'FS zip hash')
 z=zipfile.ZipFile(io.BytesIO(pkg))
 snap=zipfile.ZipFile(io.BytesIO(z.read('source-snapshot.zip')))
 check(all((root/n).read_bytes()==snap.read(n) for n in snap.namelist() if not n.endswith('/') and (n.startswith(('src/','lib/')) or n in ('CMakeLists.txt','proj.conf','defconfig','Makefile','build_windows.bat'))),'source changed')
 sub='firmware/lctech616/'
 fs=z.read(sub+'ds5dongle-lctech616.bin')
 print(tag,'original zip verified; FS',len(fs),sha(fs))
 check(reg(fs)==['ori'],'unexpected FS')
 data=(root/sub/'ds5dongle-lctech616-hs.bin').read_bytes()
 check(data==(root/'build/build_out/ds5dongle_bl618_bl616.bin').read_bytes(),'artifact mismatch')
 print(tag,'HS',len(data),sha(data))
 check(reg(data)==['andi'],'unexpected HS')
 check(('LCT616-DS5 3.18H Pro-dev1 r18 NS2HD-'+tag).encode() in data,'identity')
 check(len(data)==4096+int.from_bytes(data[132:136],'little') and 4096<len(data)<=0x200000,'length')
 for a,e in [(12,96),(104,116),(0,252)]:
  check(zlib.crc32(data[a:e])==int.from_bytes(data[e:e+4],'little'),'header CRC')
 diff=[i for i in range(4096) if data[i]!=stock[65536+i]]
 print('header changes relative to stock',diff[:30])
 check(set(diff)<=set(range(132,136))|set(range(252,256)),'header change')
 for name,base in [('boot2_bl616_isp_release_v8.1.8.bin',0),('partition.bin',0xe000)]:
  d=(root/sub/name).read_bytes()
  print(name,'match stock',d==stock[base:base+len(d)])
 end=0x10000+((len(data)+4095)//4096)*4096
 print('last application byte',hex(65536+len(data)-1),'last erase byte',hex(end-1))
 images[tag+'-HS']=data
check(images['A2-HS']!=images['A3-HS'],'duplicate')
approved={k:sha(v) for k,v in images.items()}
for tag,b in images.items():(release/(tag+'.bin')).write_bytes(b)
(release/'approved.py').write_text('IMAGES = '+json.dumps(approved,indent=4)+'\n',encoding='ascii')
print('PASS')
