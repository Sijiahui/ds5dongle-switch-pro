const cp=require('child_process'),fs=require('fs')
const m=cp.execFileSync('pnputil.exe',['/enum-devices','/connected']).toString().match(/USB\\VID_349B&PID_6160\\\S+/i)
if(m)for(const k of ['HardwareID','CompatibleIDs','Service','DeviceDesc']){
const r=cp.spawnSync('reg.exe',['query','HKLM\\SYSTEM\\CurrentControlSet\\Enum\\'+m[0],'/v',k])
console.log(new Date(),k,r.stdout.toString().split(/\r?\n/).filter(l=>l.includes('REG_')))}
else console.log(new Date(),'absent')
