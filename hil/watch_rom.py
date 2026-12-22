"""Enumerate the BL616 ROM USB port without opening it. Requires pyserial."""
from pathlib import Path
import sys,time,datetime
base=Path(__file__).resolve().parent
from serial.tools import list_ports
def log(*s):
    line=datetime.datetime.now(datetime.timezone.utc).isoformat()+' '+' '.join(map(str,s))
    print(line,flush=True)
    with (base/'a2-hs-watch.log').open('a',encoding='utf8') as out:print(line,file=out)
log('listening 349B:6160, enumeration only')
for _ in range(2400):
    ports=[p.device for p in list_ports.comports() if (p.vid,p.pid)==(0x349b,0x6160)]
    if ports:
        log('ROM',ports)
        sys.exit(0 if len(ports)==1 else 1)
    time.sleep(.25)
log('no ROM')
sys.exit(2)
