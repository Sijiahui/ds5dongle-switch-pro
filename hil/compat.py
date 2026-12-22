"""Offline 4DS audit. Reads only local backup and ZIPs. No device access or output image."""
import sys, zlib, struct, hashlib, io, pathlib, zipfile
P=pathlib.Path
def sha(b):return hashlib.sha256(b).hexdigest()
def need(v,msg):
    if not v:raise ValueError(msg)
def u(b,i):return struct.unpack_from('<I',b,i)[0]
def crc(b,start,end):
    need(zlib.crc32(b[start:end])==u(b,end),f'CRC failure at {end:#x}')
def image(b):
    need(b[:4]==b'BFNP' and b[8:12]==b'FCFG' and b[100:104]==b'PCFG','header')
    for start,end in [(12,96),(104,116),(0,252)]:crc(b,start,end)
    n=u(b,124)+u(b,132)
    need(u(b,124)==4096 and 4096<n<=len(b),'image bounds')
    return n
def audit(folder):
    f=(folder/'Haute42-3.27-1.bin').read_bytes()
    need(len(f)==4194304 and sha(f)==(folder/'Haute42-3.27-1.bin.sha256').read_text('ascii').split()[0],'unexpected backup')
    need(f==(folder/'Haute42-3.27-2.bin').read_bytes(),'copies')
    pt=f[0xe000:0xf000]
    need(pt==f[0xf000:0x10000] and pt[:4]==b'BFPT','partition copies')
    crc(pt,0,12)
    end=16+36*int.from_bytes(pt[6:8],'little')
    crc(pt,16,end)
    ent=next(pt[i:i+36] for i in range(16,end,36) if pt[i+3:i+6]==b'FW\0')
    slot=ent[2]
    need(slot==0 and u(ent,28)==0,'unexpected active slot or fixed length')
    start,size=u(ent,12),u(ent,20)
    need((start,size,u(ent,16))==(0x10000,0x200000,0x210000),'slot layout')
    raw=f[start:start+size]
    old=image(raw)
    print('stock: FW active index',slot,'table length field',u(ent,28),'base',hex(start),'capacity',size,'BFNP image bytes',old)
    print('stock: table CRC, boot header, flash and clock CRC OK')
    print('stock: dongle_cfg text in PSM',b'dongle_cfg' in f[0x3e9000:0x3f1000])
    src={}
    for tag in ('A2','A3'):
        path='packages/'+tag+'.zip'
        bundle=P(path).read_bytes()
        need(sha(bundle)==next(s[:64] for s in P('SHA256SUMS.txt').read_text(encoding='utf-8-sig').splitlines() if s.endswith('  '+path)),'zip checksum')
        z=zipfile.ZipFile(io.BytesIO(bundle))
        snap=zipfile.ZipFile(io.BytesIO(z.read('source-snapshot.zip')))
        src[tag]={n:snap.read(n) for n in snap.namelist() if n.startswith('src/') or n in ['Makefile','CMakeLists.txt','proj.conf','defconfig','build_windows.bat']}
        base='firmware/lctech616/'
        import configparser
        cfg=configparser.ConfigParser()
        cfg.read_string(z.read(base+'flash_prog_cfg.ini').decode('utf-8-sig'))
        print(tag,'packaged config',[(s,cfg[s].get('address')) for s in cfg.sections() if 'address' in cfg[s]])
        boot=z.read(base+'boot2_bl616_isp_release_v8.1.8.bin')
        need(boot==f[:len(boot)] and z.read(base+'partition.bin')==pt[:end+4],'boot or partition mismatch')
        b=z.read(base+'ds5dongle-lctech616.bin')
        need(image(b)==len(b),'length')
        need(('LCT616-DS5 3.18 Pro-dev1 r18 NS2HD-'+tag).encode() in b,'identity')
        changes=[i for i in range(4096) if b[i]!=raw[i]]
        need(set(changes)<=set(range(132,136))|set(range(252,256)),'header differences')
        limit=start+((len(b)+4095)//4096)*4096
        need(limit<=start+size,'erase range')
        virtual=bytearray(f)
        virtual[start:limit]=bytes([255])*(limit-start)
        virtual[start:start+len(b)]=b
        need(virtual[:start]==f[:start] and virtual[limit:]==f[limit:],'unexpected change')
        need(virtual[start:start+len(b)]==b and image(virtual[start:start+size])==len(b),'virtual image')
        print(tag,sha(b),'length',len(b),'boot2 + PT match, BFNP/FCFG/PCFG CRC OK')
        print(tag,'first 4 KiB differing offsets',list(map(hex,changes)))
        print(tag,'in-memory only: FW',hex(start),'to',hex(start+len(b)-1),'4KiB sectors', (limit-start)//4096,'last byte',hex(limit-1),'unchanged elsewhere; original tail beyond erase',max(0,start+old-limit))
    print('A2 vs A3 source changes',sorted(p for p in set(src['A2'])|set(src['A3']) if src['A2'].get(p)!=src['A3'].get(p)))
    need(all(P(n).read_bytes().replace(b'\r\n',b'\n')==v.replace(b'\r\n',b'\n') for n,v in src['A3'].items() if not n.endswith('/')),'A3 snapshot')
    print('A3 src + build files verified against snapshot')
if __name__=='__main__': audit(P(sys.argv[1]))
