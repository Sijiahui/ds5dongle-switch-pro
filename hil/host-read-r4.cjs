// Read-only. Put next to the HIL package.json, with node-hid installed.
const fs=require('node:fs'), H=require('node-hid')
const file=__dirname+'/r4-'+new Date().toISOString().replace(/[:.]/g,'-')+'.jsonl'
function log(event,data) {
  const line=JSON.stringify({utc:new Date(),event,data})
  fs.appendFileSync(file,line+'\n')
  console.log(line)
}
async function main(){
  const {decodeHostTrace,decodePro2Trace,decodeFollowTrace,decodeGameTrace,decodeHdTrace}=await import('../web/config.js')
  const ds=H.devices().filter(d=>d.vendorId===0x057e&&d.productId===0x2069&&d.usagePage===0xff00&&d.usage===1)
  log('057e:2069 count',ds.length)
  if(ds.length!==1)throw Error('Expected one adapter in mode 6')
  const h=new H.HID(ds[0].path)
  try{
    function get(id){
      const b=Buffer.from(h.getFeatureReport(id,64))
      if(b[0]!==id)throw Error('Wrong report ID')
      return b.subarray(1)
    }
    function trace(id,decoder){
      const b=get(id),name='0x'+id.toString(16)
      log(name,b.toString('hex'))
      if(b.length!==63||!b.equals(get(id)))throw Error('Unstable or short trace '+name)
      const v=decoder(b);log(name+' verified twice',v);return v
    }
    const version=get(248).toString().split('\0')[0]
    log('firmware',version)
    trace(252,decodeHostTrace)
    if(/A2-HS-R[1234]/.test(version)){
      const fd=trace(253,decodePro2Trace)
      if(/A2-HS-R[234]/.test(version))trace(254,b=>decodeFollowTrace(b,fd))
      if(/A2-HS-R[34]/.test(version))trace(245,b=>decodeGameTrace(b,fd))
      if(version.includes('A2-HS-R4')){
        trace(244,decodeHdTrace)
        const live=decodeHdTrace(get(243))
        if(!live)throw Error('Invalid F3')
        log('liveF3',live)
      }
    }
    else log('legacy','No R2 detail requested')
  }finally{h.close()}
}
main().catch(e=>{log('error',e.message.replace(/\\\\.*$/,'[device path omitted]'));process.exitCode=1})
