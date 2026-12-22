const H=require('node-hid'),ds=H.devices().filter(d=>d.vendorId===1356&&d.productId===3302&&d.usage===5&&d.usagePage===1)
console.log(new Date(),ds.length)
if(ds.length===1){
const h=new H.HID(ds[0].path)
for(const id of [248,249,250])try{
 const b=Buffer.from(h.getFeatureReport(id,64))
 if(b[0]!==id)throw Error()
 if(id===248)console.log('version',b.subarray(1).toString().split('\0')[0].replace(/([0-9a-f]{10,})/ig,'***'))
 if(id===249)console.log('status',b.length,b[14]===213&&b[15]>=2?{mode:b[16],connected:b[17],age:b.readUInt32LE(44)}:'legacy')
 if(id===250&&b[1]===168)console.log('motion',{connected:b[3]&1,fresh:!!(b[3]&16),age:b.readUInt32LE(30)})
}catch{console.log(id,'unavailable')}
h.close()}
