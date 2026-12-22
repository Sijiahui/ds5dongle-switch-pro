const H=require('node-hid'),fs=require('fs'),cp=require('child_process')
// Compile Speed.cs to Speed.exe alongside this file before starting the monitor.
const speedTool=require('node:path').join(__dirname,'Speed.exe')
const file=__dirname+'/a2-boot.log'
function log(s){fs.appendFileSync(file,new Date().toISOString()+' '+s+'\n');console.log(s)}
let last='',n=0
function check(){
 const speed=cp.execFileSync(speedTool).toString().split('\n').slice(1).join(' ').trim()
 const dev=H.devices().filter(d=>['54c:ce6','54c:df2','57e:2009','57e:2069','1209:db05'].includes(d.vendorId.toString(16)+':'+d.productId.toString(16)))
 const key=speed+' '+dev.map(d=>[d.vendorId,d.productId,d.usagePage,d.usage].join('/')).join(',')
 if(key!=last){log(key);last=key}
 if(dev.some(d=>d.vendorId===1356&&d.productId===3302&&d.usage===5&&d.usagePage===1)){
 const data=cp.execFileSync(process.execPath,[__dirname+'/status.js'],{timeout:5000}).toString()
 log(data)
 if(data.includes('NS2HD-A2'))return
 }
 if(++n<280)setTimeout(check,1100)
 else {log('Timed out waiting for NS2HD-A2');process.exitCode=2}
}
check()
