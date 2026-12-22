require('./hil')
const H=require('node-hid'),fs=require('fs'),{performance:p}=require('perf_hooks')
const file=__dirname+'/run-'+Date.now()+'.jsonl'
function log(event,data={}){let line=JSON.stringify({utc:new Date(),event,...data});fs.appendFileSync(file,line+'\n');console.log(line)}
const seconds=Number(process.argv[2]||60),start=p.now()
if(!Number.isFinite(seconds)||seconds<=0||seconds>86400)throw Error('seconds 1..86400')
let device,last,missing,state,total=0,gaps=[],losses=0,returns=0,opened=0
function flush(){
 const a=gaps.sort((x,y)=>x-y),q=r=>a[Math.ceil(r*a.length)-1]
 log('interval_ms',{n:a.length,p50:q(.5),p95:q(.95),p99:q(.99),max:q(1),over20:a.filter(x=>x>20).length,total})
 gaps=[]
}
function close(){if(device){try{device.close()}catch{}device=null;last=null}}
function finish(){flush();close();log('end',{elapsed_ms:p.now()-start,total,opened,losses,returns});process.exit(total?0:2)}
process.on('SIGINT',finish)
setTimeout(finish,seconds*1000)
setInterval(flush,10000)
function scan(){
 if(device){
 if(last && !missing && p.now()-last>500){missing=last;losses++;log('stream_gap',{last_ms:last})}
 return
 }
 try{
 const matches=H.devices().filter(d=>d.usagePage===1&&[4,5].includes(d.usage)&&/^(57e:2069|57e:2009|54c:ce6|54c:df2|1209:db05|45e:28e)$/.test(d.vendorId.toString(16)+':'+d.productId.toString(16)))
 if(matches.length!==1){if(state!==matches.length)log('candidate_count',{n:matches.length});state=matches.length;return}
 let d=matches[0],h=device=new H.HID(d.path);state='open';opened++
 log('open',{vid:d.vendorId,pid:d.productId,rev:d.release,iface:d.interface})
 let since=p.now()
 h.on('error',()=>{if(device!==h)return;if(last&&!missing){missing=last;losses++}log('read_error');close()})
 h.on('data',b=>{
 if(device!==h||!b.length)return
 const now=p.now()
 if(!last)log('first',{length:b.length,report:b[0],after_open_ms:now-since})
 if(last)gaps.push(now-last)
 if(!missing&&last&&now-last>500){losses++;missing=last}
 if(missing){returns++;log('stream_return',{gap_ms:now-missing});missing=null}
 total++;last=now
 })
 }catch{log('scan_or_open_error');close()}
}
log('start',{seconds});scan();setInterval(scan,500)
