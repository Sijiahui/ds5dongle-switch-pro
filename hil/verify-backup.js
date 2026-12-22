const fs=require('fs'),path=require('path'),crypto=require('crypto'),assert=require('assert')
const base=process.argv[2]
const data=[1,2].map(i=>{
 const name='Haute42-3.27-'+i+'.bin',file=path.join(base,name)
 const bytes=fs.readFileSync(file)
 assert.strictEqual(bytes.length,4194304)
 const hash=crypto.createHash('sha256').update(bytes).digest('hex')
 assert.strictEqual(fs.readFileSync(file+'.sha256','ascii').trim(),hash+'  '+name)
 console.log(new Date().toISOString(),name,bytes.length,hash,'sidecar OK')
 return bytes
})
assert(data[0].equals(data[1]))
console.log('identical, all bytes')
for(const offset of [0,0x10000]){
 const b=data[0].subarray(offset,offset+4096)
 console.log('header',offset.toString(16),b.subarray(0,4).toString('hex'),'FCFG',b.indexOf('FCFG'))
}
console.log('table sectors match',data[0].subarray(0xe000,0xf000).equals(data[0].subarray(0xf000,0x10000)))
for(const dir of process.argv.slice(3)){
 const t=fs.readFileSync(path.join(dir,'partition.bin'))
 const diffs=[...t.keys()].filter(i=>data[0][0xe000+i]!==t[i])
 console.log(dir,'table bytes',t.length,'differences',diffs.length,'offsets',diffs.slice(0,20))
 const file=path.join(dir,'boot2_bl616_isp_release_v8.1.8.bin')
 if(fs.existsSync(file)){
  const boot=fs.readFileSync(file)
  console.log('boot2 file bytes',boot.length,'exact match at 0',data[0].subarray(0,boot.length).equals(boot))
 }
}
