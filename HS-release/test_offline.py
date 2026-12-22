"""In-memory BL616 ROM. No serial module or hardware."""
import unittest, struct, tempfile
from pathlib import Path
import firmware_only as fw
fw.log=lambda *x:None
class Mock:
    def __init__(self,b):
        self.data=bytearray(b)
        self.responses=b''
        self.ops=[]
        self.corrupt=False
        self.fail_erase=False
        self.ident=bytes.fromhex('c8601600')
        self.boot=bytes.fromhex('01001606')+bytes(14)
        self.unstable=False
        self.reads=0
    def reset_input_buffer(self):self.responses=b''
    def read(self,n):
        val,self.responses=self.responses[:n],self.responses[n:]
        return val
    def write(self,b):
        if b==b'\x55'*1200:
            self.responses=b'OK'
            return len(b)
        op,checksum,n=struct.unpack('<BBH',b[:4])
        p=b[4:]
        assert len(p)==n and checksum==sum(b[2:])%256 and not self.responses
        result=None
        self.responses=b'OK'
        if op==16:result=self.boot
        elif op==0x36:result=self.ident
        elif op==0x3b:assert n in (4,88)
        elif op==0x32:
            a,size=struct.unpack('<II',p)
            if a==0:self.reads+=1
            result=bytes(self.data[a:a+size])
            if self.unstable and self.reads==2 and a==0:result=bytes(size)
        elif op==0x30:
            a,e=struct.unpack('<II',p)
            assert 0x10000==a<=e<0x210000 and (e+1)%4096==0
            self.ops.append((op,a,e+1))
            if self.fail_erase:self.responses=b'FL\x01\x00'
            else:
                self.responses=b'PDOK'
                self.data[a:e+1]=b'\xff'*(e+1-a)
        elif op==0x31:
            a=int.from_bytes(p[:4],'little')
            assert 0x10000<=a and a+n-4<=0x210000
            self.ops.append((op,a,a+n-4))
            self.data[a:a+n-4]=p[4:]
        elif op==0x3a:
            if self.corrupt:self.data[0x3e9000]^=1
        else:raise AssertionError('unapproved op')
        if result is not None:self.responses+=struct.pack('<H',len(result))+result
        return len(b)
class Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.stock=fw.original()
        cls.images={t:(fw.HERE/(t+'.bin')).read_bytes() for t in fw.IMAGES}
    def setUp(self):
        self.mock=Mock(self.stock)
        self.img=self.images['A2-HS']
    def go(self,tag='A2-HS',save=lambda d:None):
        fw.Link(self.mock).run(tag,self.images[tag],self.stock,save)
    def test_stock_to_each_and_switch(self):
        for tags in [('A2-HS','A3-HS','A2-HS'),('A3-HS',)]:
            self.mock=Mock(self.stock)
            for t in tags:
                before=bytes(self.mock.data)
                saved=[]
                self.mock.ops=[]
                self.go(t,saved.append)
                self.assertEqual(saved,[before])
                img=self.images[t]
                end=((len(img)+4095)//4096)*4096+65536
                self.assertEqual(self.mock.ops[0],(48,65536,end))
                self.assertEqual(self.mock.ops[-1][2],65536+len(img))
                self.assertEqual(self.mock.data[:65536],before[:65536])
                self.assertEqual(self.mock.data[end:],before[end:])
                self.assertEqual(self.mock.data[65536:65536+len(img)],img)
                self.assertTrue(all(x==255 for x in self.mock.data[65536+len(img):end]))
    def test_bad_input(self):
        for b in [b'',self.img[:-1],self.img+b'\0',self.images['A3-HS'],bytes(0x210000)]:
            with self.assertRaises(ValueError):fw.plan('A2-HS',b,self.stock)
    def test_mismatch(self):
        for i in (0,0xe000,0xf000,0x10000,0x15000,0x3f8000):
            self.mock=Mock(self.stock)
            self.mock.data[i]^=1
            with self.assertRaises(ValueError):self.go()
            self.assertFalse(self.mock.ops)
    def test_wrong_id_security_unstable(self):
        for k,v in [('boot',b'\xff'*18),('ident',bytes(4)),('unstable',True)]:
            self.mock=Mock(self.stock)
            setattr(self.mock,k,v)
            with self.assertRaises(ValueError):self.go()
            self.assertFalse(self.mock.ops)
    def test_backup_error(self):
        def fail(d):raise OSError()
        with self.assertRaises(OSError):self.go(save=fail)
        self.assertFalse(self.mock.ops)
    def test_erase_failure(self):
        self.mock.fail_erase=True
        with self.assertRaises(ValueError):self.go()
        self.assertEqual(len(self.mock.ops),1)
    def test_outside_corruption(self):
        self.mock.corrupt=True
        with self.assertRaisesRegex(ValueError,'full verification failed'):self.go()
    def test_refuse_commands(self):
        link=fw.Link(self.mock)
        for op in (0x3c,0x40,0x41,0x50,0x21,0x30,0x31,0x3a):
            with self.assertRaises(ValueError):link.request(op)
        link.limit=0x20000
        link.image=self.img
        for a,e in [(0,0x1ffff),(65536,0x20000),(65536,0x210000)]:
            with self.assertRaises(ValueError):link.request(48,fw.le(a,e))
        link.next_addr=65536
        for a in [0,0x210000,0x10001]:
            with self.assertRaises(ValueError):link.request(49,fw.le(a)+self.img[:2048])
        self.assertFalse(self.mock.ops)
    def test_no_repeat(self):
        self.go()
        count=len(self.mock.ops)
        with self.assertRaises(ValueError):self.go()
        self.assertEqual(len(self.mock.ops),count)
if __name__=='__main__':unittest.main(verbosity=2)
