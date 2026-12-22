const s=require('child_process').execFileSync('pnputil.exe',['/enum-devices','/connected']).toString()
console.log(new Date(),s.match(/(?:USB|HID)\\VID_[0-9a-f]{4}&PID_[0-9a-f]{4}(?:&(?:MI_|COL)[0-9a-f]{2})*/gi))
