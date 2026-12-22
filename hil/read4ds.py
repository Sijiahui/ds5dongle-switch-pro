"""BL616 USB ROM backup only. pyserial 3.5. No reset, program, erase or eFuse operations."""
import sys, time, hashlib, struct, datetime, pathlib
root=pathlib.Path(__file__).resolve().parent
import serial
from serial.tools import list_ports
SIZE=4194304
def log(*v):
    line=datetime.datetime.now(datetime.timezone.utc).isoformat()+' '+' '.join(map(str,v))
    print(line,flush=True)
    with (root/'rom.log').open('a',encoding='utf8') as f: print(line,file=f)
def check(ok,msg):
    if not ok: raise ValueError(msg)
def sha(b): return hashlib.sha256(b).hexdigest()
# Volatile ROM flash interface parameters from the Bouffalo BL616 SDK.
params=bytes.fromhex('040100006699ff039f00b7e904c80001c72052d8060232000b010b013b01bb006b01eb02eb02025000010001010002010201ab01053500000101000038ffa0ff77030240770302f02c01b004b0040500e8801400')
def backup(s):
    pin=None
    def exact(n):
        b=s.read(n)
        check(len(b)==n,'short reply')
        return b
    def cmd(op,b=b''):
        if op==0x32:
            addr,n=struct.unpack('<II',b)
            check(0<n<=2048 and addr+n<=SIZE,'read outside bounds')
        elif op==0x3b:
            check(pin is not None and b in (pin,pin+params),'invalid interface parameters')
        else: check(op in (0x10,0x36) and not b,'refused opcode')
        body=struct.pack('<H',len(b))+b
        s.write(bytes([op,sum(body)&255])+body)
        ack=exact(2)
        if ack==b'FL': raise ValueError('ROM error %02x '%op+exact(2).hex())
        check(ack==b'OK','no ACK %02x'%op)
        if op==0x3b:return
        length=int.from_bytes(exact(2),'little')
        check(0<length<=2048,'bad length')
        return exact(length)
    s.reset_input_buffer()
    s.timeout=.25
    try: info=cmd(0x10)
    except ValueError as ex:
        if str(ex)!='short reply':raise
        s.write(b'\x55'*1200)
        check(b'OK' in s.read(1024),'sync failed')
        time.sleep(.53)
        s.reset_input_buffer()
        s.timeout=2
        info=cmd(0x10)
    s.timeout=2
    check(len(info)>=18,'invalid boot info')
    log('ROM',info[:4].hex(),'sign',info[4],'encryption',info[5])
    check(info[4:6]==bytes(2),'security enabled, stopping')
    pin=bytes([(int.from_bytes(info[8:12],'little')>>14)&63,65,1,1])
    cmd(0x3b,pin)
    ident=cmd(0x36)
    log('JEDEC',ident[:3].hex())
    check(len(ident)>=3 and ident[2]==22 and ident[0] not in (0,255),'unexpected flash, stopping')
    cmd(0x3b,pin+params)
    path=root.parent/'private-backups'/time.strftime('%Y%m%d-%H%M%S')
    path.mkdir(parents=True,exist_ok=False)
    files=[]
    for index in (1,2):
        f=path/('Haute42-3.27-%d.bin'%index)
        log('read',index,'start')
        data=bytearray()
        for i in range(0,SIZE,2048):
            chunk=cmd(0x32,struct.pack('<II',i,2048))
            check(len(chunk)==2048,'short flash block')
            data.extend(chunk)
            if len(data)%1048576==0:log(index,len(data))
        check(len(data)==SIZE and len(set(data[:4096]))>8,'invalid image')
        with f.open('xb') as out:out.write(data)
        check(f.read_bytes()==data,'disk mismatch')
        f.with_suffix('.bin.sha256').write_text(sha(data)+'  '+f.name+'\n',encoding='ascii')
        log('readback',index,sha(data),'boot_magic',data[:4].hex())
        files.append(f)
    check(files[0].read_bytes()==files[1].read_bytes(),'images differ')
    log('identical',SIZE,'bytes',path.name)
if __name__=='__main__':
    try:
        check(sha(params)=='002c41f38bb652bdaf89136183aaef70ae11abbf85f554a59d7242748f32e1e0','parameter hash')
        log('waiting for USB ROM',sys.argv[1:])
        for _ in range(2400):
            devices=[p.device for p in list_ports.comports() if (p.vid,p.pid)==(0x349b,0x6160)]
            if devices:break
            time.sleep(.25)
        log('ROM candidates',len(devices))
        check(len(devices)==1 and sys.argv[1:]==devices,'supply matching COM port')
        with serial.Serial(devices[0],2000000,timeout=2,write_timeout=2) as s:backup(s)
    except Exception as e:
        log('STOP',type(e).__name__,str(e) if isinstance(e,ValueError) else '')
        sys.exit(1)
