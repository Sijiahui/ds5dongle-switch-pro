const H=require('node-hid'),fs=require('fs'),{performance:p}=require('perf_hooks')
const file=__dirname+'/'+Date.now()+'.jsonl'
function log(event,data={}){let line=JSON.stringify({utc:new Date(),event,...data});fs.appendFileSync(file,line+'\n');console.log(line)}
const id=d=>[d.vendorId,d.productId].map(n=>n.toString(16).padStart(4,'0')).join(':')
function list(){return H.devices().map(d=>({id:id(d),iface:d.interface,page:d.usagePage,usage:d.usage,rev:d.release}))}
log('inventory',{devices:list()})
