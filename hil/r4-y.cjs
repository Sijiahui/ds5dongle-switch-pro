// Passive mode 6 listener. Ask tester to hold BOTH sticks UP then DOWN.
const H=require('node-hid'),fs=require('fs')
const log=o=>{const s=JSON.stringify({utc:new Date(),...o});fs.appendFileSync(__dirname+'/r4-y.jsonl',s+'\n');console.log(s)}
const until=Date.now()+240000
let n=0,streak=0,dir=0,order=[],done=false,h
function stop(reason){
 if(done)return;done=true
 if(h)h.close()
 log({reason,n,order,pass:order.join(',')==='low,high'})
}
function start(){
 if(Date.now()>until)return stop('timeout')
 const list=H.devices().filter(d=>d.vendorId===0x57e&&d.productId===0x2069&&d.usagePage===1&&d.usage===5)
 if(!list.length)return setTimeout(start,350)
 if(list.length!==1)return stop('ambiguous')
 h=new H.HID(list[0].path)
 const t=setTimeout(()=>stop('timeout'),until-Date.now())
 h.on('error',()=>{clearTimeout(t);stop('disconnected')})
 h.on('data',b=>{
  if(done||b.length<12||b[0]!==9)return
  const ly=(b[7]>>4)|(b[8]<<4),ry=(b[10]>>4)|(b[11]<<4)
  n++
  const d=Math.max(ly,ry)<800?'low':Math.min(ly,ry)>3295?'high':0
  if(d!==dir){dir=d;streak=0}
  if(d&&++streak===12&&order.at(-1)!==d){
    order.push(d);log({n,ly,ry,d})
    if(order.length===2){clearTimeout(t);stop('both directions')}
  }
 })
 log({event:'listening',expected:'up then down'})
}
start()
