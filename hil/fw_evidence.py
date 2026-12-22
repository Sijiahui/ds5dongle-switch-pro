"""Disassemble selected read-only evidence for the exact images audited in compat.py.
Capstone 5.0.6 does not decode all T-Head instructions. Show unknown words as data.
"""
from compat import audit, P, sys, zipfile, u
from capstone import Cs,CS_ARCH_RISCV,CS_MODE_RISCV32,CS_MODE_RISCVC
cs=Cs(CS_ARCH_RISCV,CS_MODE_RISCV32|CS_MODE_RISCVC)
cs.skipdata=True
folder=P(sys.argv[1])
audit(folder)
# offsets relative to FW start, not to flash origin
for tag,button,led,usb in [('stock',0x35698,0x53612,0x613d6),('A2',0x2fa74,0x50fe6,0x31a36),('A3',0x2fc76,0x51176,0x31bc8)]:
    if tag=='stock': b=(folder/'Haute42-3.27-1.bin').read_bytes()[65536:0x210000]
    else:b=zipfile.ZipFile('packages/'+tag+'.zip').read('firmware/lctech616/ds5dongle-lctech616.bin')
    print('\n',tag,'DS audio OUT endpoint literal',hex(b.find(bytes.fromhex('090501098801040000'))))
    for label,i,n in [('GPIO2',button,62),('GPIO27',led,90),('USB',usb,80)]:
        print(label,'relative',hex(i))
        for a,size,op,arg in cs.disasm_lite(b[i:i+n],i):
            print(f'{a:06x} {b[a:a+size].hex():8} {op} {arg}')
