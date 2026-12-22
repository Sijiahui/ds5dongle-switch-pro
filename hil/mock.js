const H=require('node-hid'),E=require('events')
const fs=require('fs'),append=fs.appendFileSync
fs.appendFileSync=(file,...args)=>append(file.replace(/([\\/])([^\\/]+)$/, '$1mock-$2'),...args)
H.devices=()=>[{vendorId:0x57e,productId:0x2069,usagePage:1,usage:5}]
H.HID=class extends E{
 constructor(){super();let n=0;this.t=setInterval(()=>{if(++n<30||n>110)this.emit('data',Buffer.from([48]))},10)}
 close(){clearInterval(this.t)}
}
process.argv[2]='3'
require('./monitor')
