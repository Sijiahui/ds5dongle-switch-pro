"""Offline by default. Only supports the two reviewed HS images and this 4 MiB layout."""
import argparse, hashlib, struct, time, sys, zlib, datetime
from pathlib import Path
from approved import IMAGES

HERE=Path(__file__).resolve().parent
PRIVATE=HERE.parent/'private-backups'
START,STOP,SIZE,CHUNK=0x10000,0x210000,0x400000,2048
PARAMS=bytes.fromhex('040100006699ff039f00b7e904c80001c72052d8060232000b010b013b01bb006b01eb02eb02025000010001010002010201ab01053500000101000038ffa0ff77030240770302f02c01b004b0040500e8801400')
def sha(data):return hashlib.sha256(data).hexdigest()
def need(ok,msg):
    if not ok:raise ValueError(msg)
def word(x,i):return struct.unpack_from('<I',x,i)[0]
def le(*v):return struct.pack('<'+'I'*len(v),*v)
def log(*msg):
    line=datetime.datetime.now(datetime.timezone.utc).isoformat()+' '+' '.join(map(str,msg))
    print(line,flush=True)
    with (HERE/'operations.log').open('a',encoding='utf-8') as f:print(line,file=f)
def verify_header(b):
    need(len(b)>=4096 and b[:4]==b'BFNP' and b[8:12]==b'FCFG' and b[100:104]==b'PCFG','not a BL616 application')
    for start,end in ((12,96),(104,116),(0,252)):
        need(zlib.crc32(b[start:end])==word(b,end),'header CRC')
    need(word(b,124)==4096 and 0<word(b,132)<=STOP-START-4096,'length field')
    return 4096+word(b,132)
def original():
    import json
    private=json.loads((HERE/'local_approval.json').read_text(encoding='utf-8-sig'))
    folder=PRIVATE/private['directory']
    a,b=[(folder/('Haute42-3.27-%d.bin'%i)).read_bytes() for i in (1,2)]
    need(len(a)==SIZE and sha(a)==private['sha256'] and a==b,'original backups missing or changed')
    return a
def current_ok(data,ref):
    need(len(data)==SIZE and data[:START]==ref[:START],'unexpected Boot2, slot or partition tables')
    need(data[0x3f8000:]==ref[0x3f8000:],'factory region differs')
    app=data[START:STOP]
    n=verify_header(app)
    need(app[:n]==ref[START:START+n] or sha(app[:n]) in IMAGES.values(),'unrecognized active application')
def plan(tag,image,ref):
    need(tag in IMAGES and sha(image)==IMAGES[tag],'unapproved image')
    need(verify_header(image)==len(image),'file length')
    need(('LCT616-DS5 3.18H Pro-dev1 r18 NS2HD-'+tag[:2]).encode() in image,'HS identity')
    need(image[:132]==ref[START:START+132] and image[136:252]==ref[START+136:START+252],'incompatible boot settings')
    end=START+((len(image)+4095)//4096)*4096
    need(START<end<=STOP,'sector window')
    return end
def expected(before,image,end):
    return before[:START]+image+b'\xff'*(end-START-len(image))+before[end:]
def store(before):
    path=PRIVATE/('before-'+time.strftime('%Y%m%d-%H%M%S'))
    path.mkdir(parents=True,exist_ok=False)
    file=path/'flash.bin'
    with file.open('xb') as out:
        out.write(before)
        import os
        out.flush()
        os.fsync(out.fileno())
    need(file.read_bytes()==before,'backup disk check failed')
    (path/'SHA256SUMS.txt').write_text(sha(before)+'  flash.bin\n',encoding='ascii')
    log('verified pre-write backup',path.name)
class Link:
    def __init__(self,s):
        self.s=s
        self.pin=None
        self.limit=None
        self.next_addr=None
        self.image=None
    def exact(self,n):
        b=self.s.read(n)
        if len(b)!=n:raise TimeoutError('short ROM response')
        return b
    def request(self,op,p=b''):
        # The only destructive packets allowed are one exact erase and sequential image blocks.
        if op==0x30:
            need(self.limit is not None and self.next_addr is None and START<self.limit<=STOP and
                 self.limit%4096==0 and p==le(START,self.limit-1),'erase refused')
            self.next_addr=START
        elif op==0x31:
            need(self.next_addr is not None and self.limit is not None and len(p)>4,'not armed')
            a=word(p,0)
            need(START<=a==self.next_addr and a+len(p)-4<=self.limit and
                 p[4:]==self.image[a-START:a-START+CHUNK],'write refused')
            self.next_addr+=len(p)-4
        elif op==0x3a:
            need(not p and self.limit is not None and self.next_addr==START+len(self.image),'incomplete write')
            self.limit=None
        elif op==0x32:
            a,n=struct.unpack('<II',p)
            need(n==CHUNK and a+n<=SIZE,'read bounds')
        elif op==0x3b:
            need(self.pin is not None and p in (self.pin,self.pin+PARAMS),'interface setup refused')
        else:need(op in (0x10,0x36) and not p,'unsupported opcode')
        body=struct.pack('<H',len(p))+p
        packet=bytes([op,sum(body)&255])+body
        need(self.s.write(packet)==len(packet),'short send')
        deadline=time.monotonic()+120
        while True:
            ack=self.exact(2)
            if ack==b'PD' and op==0x30 and time.monotonic()<deadline:continue
            if ack==b'FL':raise ValueError('ROM refusal %02x '%op+self.exact(2).hex())
            need(ack==b'OK','ROM did not confirm %02x'%op)
            break
        if op in (0x10,0x36,0x32):
            n=int.from_bytes(self.exact(2),'little')
            need(0<n<=CHUNK and (op!=0x32 or n==CHUNK),'reply size')
            return self.exact(n)
    def setup(self):
        need(sha(PARAMS)=='002c41f38bb652bdaf89136183aaef70ae11abbf85f554a59d7242748f32e1e0','parameter checksum')
        s=self.s
        s.reset_input_buffer()
        s.timeout=.25
        try:info=self.request(0x10)
        except TimeoutError:
            s.write(b'\x55'*1200)
            need(b'OK' in s.read(1024),'sync failed')
            time.sleep(.53)
            s.reset_input_buffer()
            s.timeout=2
            info=self.request(0x10)
        s.timeout=2
        need(len(info)>=18 and info[:6]==bytes.fromhex('010016060000'),'unexpected ROM or protection enabled')
        self.pin=bytes([(word(info,8)>>14)&63,65,1,1])
        self.request(0x3b,self.pin)
        need(self.request(0x36)[:3]==bytes.fromhex('c86016'),'wrong flash')
        self.request(0x3b,self.pin+PARAMS)
    def read_all(self):
        return b''.join(self.request(0x32,le(a,CHUNK)) for a in range(0,SIZE,CHUNK))
    def run(self,tag,image,ref,save):
        end=plan(tag,image,ref)
        self.setup()
        before=self.read_all()
        current_ok(before,ref)
        need(before==self.read_all(),'unstable full read')
        after=expected(before,image,end)
        need(len(after)==SIZE and before!=after,'no change or invalid length')
        save(before)
        log('begin FW-only',tag,hex(START),hex(end-1))
        self.image=image
        self.limit=end
        self.s.timeout=100
        self.request(0x30,le(START,end-1))
        self.s.timeout=3
        for i in range(0,len(image),CHUNK):
            self.request(0x31,le(START+i)+image[i:i+CHUNK])
        self.request(0x3a)
        need(self.read_all()==after,'full verification failed; stay in ROM')
        log('verified all 4 MiB; no reset issued')
def main():
    cli=argparse.ArgumentParser(description=__doc__,allow_abbrev=False)
    cli.add_argument('target',choices=list(IMAGES),nargs='?',default='A2-HS')
    cli.add_argument('--program',action='store_true')
    cli.add_argument('--port')
    args=cli.parse_args()
    ref=original()
    tag=args.target
    image=(HERE/(tag+'.bin')).read_bytes()
    end=plan(tag,image,ref)
    current_ok(ref,ref)
    log('plan',tag,sha(image),'erase bounds',hex(START),hex(end-1))
    if not args.program:
        need(not args.port,'offline mode does not take a serial port')
        current_ok(expected(ref,image,end),ref)
        log('OFFLINE only; no device opened')
        return
    need(args.port and sys.stdin.isatty(),'requires explicit port and interactive terminal')
    phrase='PROGRAM '+tag+' '+args.port+' '+sha(image)[:12]
    need(input('Active firmware will be ERASED. Type exactly '+phrase+': ')==phrase,'cancelled')
    import serial
    from serial.tools import list_ports
    ports=[p.device for p in list_ports.comports() if (p.vid,p.pid)==(0x349b,0x6160)]
    need(ports==[args.port],'expected one matching ROM on specified port')
    with serial.Serial(args.port,2000000,timeout=2,write_timeout=3) as s:
        Link(s).run(tag,image,ref,store)
if __name__=='__main__':
    try:main()
    except (Exception,KeyboardInterrupt) as e:
        log('STOP',type(e).__name__,str(e) if type(e)==ValueError else '')
        sys.exit(1)
