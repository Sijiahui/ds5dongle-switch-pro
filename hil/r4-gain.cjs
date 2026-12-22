// Default read-only. --set-2 updates just the existing R4 mode 6 gain. --pulse is independent.
const H=require('node-hid'), fs=require('fs'),assert=require('node:assert/strict')
const wait=n=>new Promise(r=>setTimeout(r,n))
const log=(event,data)=>{const s=JSON.stringify({utc:new Date(),event,data});console.log(s);fs.appendFileSync(__dirname+'/r4-gain.jsonl',s+'\n')}
async function main(){
 const option=process.argv[2]||'--read'
 assert.ok(['--read','--set-2','--pulse'].includes(option)&&process.argv.length<=3)
 const {decodeHdTrace,decode}=await import('../web/config.js')
 const ds=H.devices().filter(d=>d.vendorId===0x057e&&d.productId===0x2069&&d.usagePage===0xff00&&d.usage===1)
 assert.equal(ds.length,1)
 const h=new H.HID(ds[0].path)
 function get(id){const b=Buffer.from(h.getFeatureReport(id,64));assert.equal(b[0],id);return b}
 function send(...args){const b=Buffer.alloc(64);b.set([246,...args]);assert.equal(h.sendFeatureReport([...b]),64)}
 function cfg(){const b=get(247).subarray(1,30);assert.equal(b.length,29);assert.equal(b[0],2);assert.equal(b[12],6);decode(b);return b}
 function status(){const b=get(249);assert.ok(b.length===64&&b[14]===213&&b[15]>=2&&b[16]===6);return {connected:b[17],save:b[53]}}
 function live(){const s=decodeHdTrace(get(243).subarray(1));assert.ok(s);return s}
 function motion(){const b=get(250);assert.ok(b.length===64&&b[1]===168);return {connected:!!(b[3]&1),fresh:!!(b[3]&16),active:!!(b[3]&8),tests:b.readUInt32LE(54),sent:b.readUInt32LE(38),failed:b.readUInt32LE(46)}}
 try{
   const fw=get(248).subarray(1).toString().split('\0')[0]
   assert.ok(fw.includes('NS2HD-A2-HS-R4'))
   const orig=cfg(),gain=orig.readFloatLE(1),s=status(),pre=live()
   log('before',{fw,option,gain,...s,live:pre})
   assert.ok(orig.equals(cfg())&&gain>=1&&gain<=2&&pre.configuredGain===Math.round(gain*100)/100)
   if(option==='--set-2'&&gain!==2){
     const target=Buffer.from(orig);target.writeFloatLE(2,1)
     send(1,...target)
     if(!target.equals(cfg())||live().configuredGain!==2){send(1,...orig);throw Error('Runtime mismatch, requested original config, save skipped')}
     assert.equal(status().save,0)
     send(2)
     for(let i=0;i<40;i++){await wait(60);const v=status().save;if(v===2)break;assert.notEqual(v,3)}
     assert.equal(status().save,2)
     assert.ok(target.equals(cfg()))
     log('saved',{gain:cfg().readFloatLE(1),other25BytesUnchanged:true,...status(),live:live()})
   }
   if(option==='--pulse'){
     assert.equal(gain,2);assert.equal(s.connected,1)
     const a=motion();log('motionBefore',a)
     assert.ok(a.connected&&a.fresh&&!a.active)
     try{send(16,3,150,0);await wait(225)}finally{send(16,0,0,0)}
     await wait(90)
     const b=motion(),t=live()
     log('after150ms',{motion:b,live:t})
     assert.ok(b.tests>a.tests&&!b.active&&b.sent>a.sent&&a.failed===b.failed)
     assert.ok(t.localWindows>pre.localWindows&&t.nonzeroLocalGain===2&&t.localPeak.every(v=>v>0))
     log('PASS','local synthesis at 2x, both channels, BT TX count increased')
   }
 }finally{h.close()}
}
main().catch(e=>{log('error',e.message.replace(/\\\\.*$/,'[device path omitted]'));process.exitCode=1})
