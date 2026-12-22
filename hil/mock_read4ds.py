import read4ds as app
import tempfile
from pathlib import Path
import struct
class Mock:
    def __init__(self,protected=False):
        self.buf=b''
        self.protected=protected
        self.count=0
    def reset_input_buffer(self): self.buf=b''
    def read(self,n):
        b,self.buf=self.buf[:n],self.buf[n:]
        return b
    def write(self,b):
        assert b[0] in (16,59,54,50)
        assert b[1]==sum(b[2:])%256 and len(b)==4+int.from_bytes(b[2:4],'little')
        self.buf=b'OK'
        if b[0]==59:return
        if b[0]==16:d=bytes(4)+bytes([self.protected])+bytes(13)
        elif b[0]==54:d=bytes.fromhex('c8401600')
        else:
            a,n=struct.unpack('<II',b[4:])
            assert self.count%app.SIZE==a
            self.count+=n
            d=bytes(range(256))*(n//256)
        self.buf+=struct.pack('<H',len(d))+d
with tempfile.TemporaryDirectory() as work:
    app.root=Path(work)/'mock'
    app.root.mkdir()
    print('SYNTHETIC ONLY')
    mock=Mock(True)
    try:app.backup(mock)
    except ValueError as e: assert str(e).startswith('security enabled')
    else:raise AssertionError()
    assert mock.count==0
    mock=Mock()
    app.backup(mock)
    assert mock.count==2*app.SIZE
    print('PASS')
