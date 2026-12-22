const data=require('child_process').execFileSync('pnputil.exe',['/enum-devices','/connected']).toString()
for(const s of data.split(/\r?\n\r?\n/))if(s.includes('VID_349B'))console.log(new Date(),s.replace(/6160\\[^\s]*/gi,'6160').replace(/[^\x20-\x7e\n]/g,''))
