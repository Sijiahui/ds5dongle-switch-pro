const fs=require('fs'),z=require('zlib'),crypto=require('crypto')
for(const path of process.argv.slice(2)){
 const b=fs.readFileSync(path)
 console.log('bytes',b.length,'sha256',crypto.createHash('sha256').update(b).digest('hex'))
 for(const offset of b.length<=4096?[0]:[0xe000,0xf000]){
 const t=b.subarray(offset,offset+4096),u=i=>t.readUInt32LE(i),hex=n=>'0x'+n.toString(16)
 const n=t.readUInt16LE(6),end=16+n*36
 console.log(hex(offset),t.subarray(0,4).toString(),n)
 if(t.toString('ascii',0,4)!=='BFPT'||end+4>t.length||z.crc32(t.subarray(0,12))!==u(12)||z.crc32(t.subarray(16,end))!==u(end)){console.log('invalid');process.exitCode=1;continue}
 console.log('CRC OK, age',u(8),'name addr0 size0 addr1 size1')
 for(let i=16;i<end;i+=36)console.log(t.toString('ascii',i+3,i+12).split('\0')[0].replace(/[^a-z0-9_]/gi,''),...[12,20,16,24].map(j=>hex(u(i+j))))
 }
}
