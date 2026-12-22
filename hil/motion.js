const H=require('node-hid'),ds=H.devices().filter(d=>d.vendorId===1356&&d.productId===3302&&d.usage===5&&d.usagePage===1)
if(ds.length===1){
const h=new H.HID(ds[0].path),imu=new Set(),sticks=new Set(),buttons=new Set()
let n=0
h.on('data',b=>{if(b.length===64&&b[0]===1){n++;for(const [s,a,z] of [[imu,16,28],[sticks,1,5],[buttons,8,11]])s.add(b.subarray(a,z).toString('hex'))}})
setTimeout(()=>{h.close();console.log(new Date(),n,imu.size,sticks.size,buttons.size)},3000)
}
