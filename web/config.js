// Byte offsets come from the packed config_body in src/config.h (version 2).
export function decodeHostTrace(bytes) {
  if(bytes.length!==63||bytes[0]!==0xc8||bytes[1]!==1)return null;
  const view=new DataView(bytes.buffer,bytes.byteOffset,bytes.byteLength);
  return {mode:bytes[2],commandCount:bytes[3],configured:!!(bytes[4]&1),connected:!!bytes[5],
    reportMode:bytes[6],streaming:!!bytes[7],hostPackets:view.getUint32(8,true),
    inputSubmitted:view.getUint32(12,true),replies:view.getUint32(16,true),
    sensorSamples:view.getUint32(20,true),
    recentCommands:Array.from({length:Math.min(bytes[3],8)},(_,i)=>Array.from(bytes.slice(24+i*3,27+i*3))),
    lastInput:Array.from(bytes.slice(48,58)),uptimeMs:view.getUint32(58,true)};
}
// Additional R1 data from the same flash record as FC. Last five in wire order.
export function decodePro2Trace(b) {
  if (b.length!==63 || b[0]!==0xd1 || b[1]!==1) return null;
  const stages=[null,'queued','queueFull','noReply','ready','writeFailed','submitted','complete','cancelled'];
  const events=[null,'configured','reset','suspend','resume','disconnect'];
  const word=i=>b[i]+256*b[i+1];
  function transaction(i) {
    if (!b[i+6]) return null;
    return {receivedMs:word(i),command:b[i+2],subcommand:b[i+3],requestBytes:b[i+4],
      responseBytes:b[i+5],stage:stages[b[i+6]]||'unknown',elapsedMsCapped255:b[i+7]};
  }
  return {configuredNow:!!(b[2]&1),configurations:b[3],resets:b[4],suspends:b[5],
    resumes:b[6],disconnects:b[7],submitFailures:b[8],queueDrops:b[9],
    lastUsbEvent:events[b[10]],lastUsbEventMs:word(11),priorSaveFailures:b[13],features:b[14],
    first0B07:transaction(15),first0B07NonzeroTransport:!!(b[2]&2),first0B07NonzeroByte4:!!(b[2]&4),
    recentBulk:Array.from({length:5},(_,i)=>transaction(23+i*8)).filter(Boolean).reverse()};
}
// FE v1 contains no other payloads. The first query length is in FD.
export function decodeFollowTrace(b,detail) {
  if(b.length!==63 || b[0]!==0xd2 || b[1]!==1)return null;
  const tx=i=>{
    if(!b[i+6])return null;
    const tmp=new Uint8Array(63);tmp.set([0xd1,1]);tmp.set(b.slice(i,i+8),15);
    return decodePro2Trace(tmp).first0B07;
  };
  const included=detail?.first0B07?.requestBytes===12 &&
     !detail.first0B07NonzeroTransport && !detail.first0B07NonzeroByte4;
  return {count0B07:b[2],first0B07Payload:included?Array.from(b.slice(3,7)):null,
    following:Array.from({length:6},(_,i)=>tx(7+8*i)).filter(Boolean),firstFailure:tx(55)};
}
// F5 v1 is only requested from the R3 Pro2 vendor collection.
export function decodeGameTrace(b,detail){
  if(b.length!==63||b[0]!==0xd3||b[1]!==1)return null;
  const u=i=>b[i]+256*b[i+1];
  const axes=i=>[u(i)&4095,u(i+1)>>4,u(i+3)&4095,u(i+4)>>4];
  const slot=new Uint8Array(63);slot.set([0xd1,1]);slot.set(b.slice(12,20),15);
  const enabled=detail?.features;
  return {first0907:decodePro2Trace(slot).first0B07,count0907:b[11],
    features:{current:enabled,mask:b[3],ever:b[4],seen0C:[1,2,3,4,5,6].filter(s=>b[62]&(1<<s)),
      lastChanges:[9,7,5].filter(i=>b[i]).map(i=>({sub:b[i],requested:b[i+1]})),
      firstRumbleEnableMs:(b[4]&32)?u(60):null},
    sticks:{order:['LX','LY','RX','RY'],ds:(b[2]&1)?{min:Array.from(b.slice(20,24)),max:Array.from(b.slice(24,28))}:null,
      usb:(b[2]&6)?{min:axes(28),max:axes(34),ids:[...(b[2]&2?[9]:[]),...(b[2]&4?[5]:[])]}:null},
    hd2:{report02:u(40),disabled:u(42),rejected:u(44),accepted:u(46),overwritten:u(48),
      nonzeroLeftWindows:u(50),nonzeroRightWindows:u(52),btAllSent:u(54),btAllFailed:u(56),
      lastLength:b[58],lastFormats:[b[59]>>4,b[59]&15]}};
}
export const fields = [
 ['haptics_gain','触觉强度',1,1,2,.05,'float'],
 ['controller_mode','USB 输出模式',12,0,6,1,['DualSense','DualSense Edge','自动识别 DS / Edge','Switch Pro','Switch Pro + USB 麦克风（实验）','Xbox 360 / XInput','Switch 2 Pro（实验，无耳麦音频）']],
 ['polling_rate_mode','DS 模式上报率',10,0,2,1,['250 Hz','500 Hz','实时']],
 ['inactive_time','空闲断开（分钟，0 为关闭）',8,0,60],
 ['speaker_volume','扬声器音量',5,0,127],['headset_volume','耳机音量',6,0,127],
 ['speaker_gain','扬声器增益',7,0,7],['audio_buffer_length','音频缓冲深度',11,16,128],
 ['disable_led','板载 LED 一分钟后熄灭',9,0,1,1,'bool'],
 ['enable_usb_sn','启用 USB 序列号',13,0,1,1,'bool'],
 ['ps_shortcut_enabled','PS 键电脑快捷键（DS 模式）',14,0,1,1,'bool'],
 ['disable_mic','禁用麦克风',15,0,1,1,'bool'],['disable_speaker','禁用扬声器',16,0,1,1,'bool'],
 ['enable_wake','唤醒（DS：USB 远程唤醒，Pro2：NS2 蓝牙唤醒）',17,0,1,1,'bool'],
 ['trigger_reduce','自适应扳机功率降低',18,0,10],['lock_volume','锁定音量',19,0,1,1,'bool'],
 ['usb_stealth','蓝牙连接前隐藏 USB',21,0,1,1,'bool'],
 ['tp_mode','触摸板模式（DS 模式）',25,0,4,1,['关闭','方向键','左鼠标 / 右方向','左方向 / 右鼠标','分区']],
 ['tp_mode_enabled_mask','触摸板可轮换模式位掩码',26,1,31],
 ['tp_mouse_sensitivity','触摸板鼠标灵敏度',27,1,32],
 ['audio_haptic','音频转触觉（DS / Xbox）',28,0,2,1,['关闭','自动（游戏优先）','强制']]
];
export function decode(bytes) {
 if (bytes.length < 29 || bytes[0] !== 2) throw Error('配置布局不受支持：需要 version 2、至少 29 字节；未写入设备。');
 const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
 return Object.fromEntries(fields.map(([key,,offset,,,,type]) => [key,type==='float'?view.getFloat32(offset,true):bytes[offset]]));
}
export function encode(original, values) {
 decode(original);
 const bytes = original.slice(); const view = new DataView(bytes.buffer);
 for (const [key,label,offset,min,max,step=1,type] of fields) {
   const value = Number(values[key]);
   if (!Number.isFinite(value) || value < min || value > max || (type !== 'float' && !Number.isInteger(value))) throw Error(`${label}：请输入 ${min}–${max} 内的有效值`);
   if(type==='float') view.setFloat32(offset,value,true); else bytes[offset]=value;
 }
 return bytes;
}
export function featurePayload(view,id) {
 const bytes=new Uint8Array(view.buffer,view.byteOffset,view.byteLength);
 if(bytes[0]!==id) throw Error(`设备报告格式不符（预期 0x${id.toString(16)}）`);
 return bytes.slice(1);
}
export function supportsConfig(device) {
 return device.collections?.some(c=>c.featureReports?.some(r=>r.reportId===0xf7));
}

export function decodeStatus(bytes) {
 if(bytes.length<13)throw Error('状态报告不完整');
 const v=new DataView(bytes.buffer,bytes.byteOffset,bytes.byteLength);
 const result={rssi:v.getInt8(0),battery:bytes[11]===255?null:bytes[11],batteryState:bytes[12],ota:!!(bytes[1]&0x40),extended:false};
 if(bytes.length>=53&&bytes[13]===0xd5&&bytes[14]>=2){
   Object.assign(result,{extended:true,activeMode:bytes[15],connected:!!bytes[16],reportMode:bytes[17],flags:bytes[18],
     commands:v.getUint32(19,true),reports:v.getUint32(23,true),micFrames:v.getUint32(27,true),
     input:[...bytes.slice(31,41)],micPeak:v.getUint16(41,true),inputAge:v.getUint32(43,true),
     replies:v.getUint32(47,true),capabilities:bytes[51],saveStatus:bytes[52]});
   if(bytes.length>=63&&bytes[53]===0xd9&&bytes[62]===1)result.linkHistory={
     reason:bytes[54]===255?null:bytes[54],battery:bytes[55]===255?null:bytes[55],
     batteryState:bytes[56],disconnects:v.getUint32(57,true),state:bytes[61]};
 }
 return result;
}

export function decodeMotionStatus(bytes) {
 if(bytes.length<63||bytes[0]!==0xa8||bytes[1]!==1)throw Error('体感诊断报告不受支持，请更新到 r7 固件。');
 const v=new DataView(bytes.buffer,bytes.byteOffset,bytes.byteLength),flags=bytes[2];
 return {connected:!!(flags&1),imuEnabled:!!(flags&2),vibrationEnabled:!!(flags&4),testActive:!!(flags&8),fresh:!!(flags&16),fullReport:!!(flags&32),
   reportMode:bytes[3],testPattern:bytes[4],raw:Array.from({length:6},(_,i)=>v.getInt16(5+i*2,true)),native:Array.from({length:6},(_,i)=>v.getInt16(17+i*2,true)),
   inputAge:v.getUint32(29,true),rumblePackets:v.getUint32(33,true),btPackets:v.getUint32(37,true),rumbleAge:v.getUint32(41,true),
   btFailures:v.getUint32(45,true),samples:v.getUint32(49,true),testRequests:v.getUint32(53,true),commands:v.getUint32(57,true),remaining:v.getUint16(61,true)};
}

// F4 saved checkpoint or F3 live. Missing gain means no matching window yet.
export function decodeHdTrace(b){
  if(b.length!==63||b[0]!==0xd4||b[1]!==1)return null;
  const u=i=>b[i]+256*b[i+1], gain=i=>b[i]?b[i]/100:null;
  const bad=i=>b[i]?{length:b[i],formats:[b[i+1]>>4,b[i+1]&15]}:null;
  return {initSeen:!!(b[2]&1),nativeY:!!(b[2]&2),configuredGain:gain(3),
    hostGain:gain(4),localGain:gain(5),nonzeroHostGain:gain(60),nonzeroLocalGain:gain(61),
    hostPeak:[b[6],b[7]],localPeak:[b[56],b[57]],atLimit:[u(8),u(10)],rawMax:[u(12),u(14)],
    blocks:{stop:u(16),single:u(18),double:u(20),triple:u(22)},
    badLength:u(24),badFormat:u(26),firstRejected:bad(28),lastRejected:bad(30),
    rejectedBlockHeaders:Array.from(b.slice(32,48)),overflow:u(48),superseded:u(50),
    hostWindows:u(52),localWindows:u(54),features:b[62]};
}

// R5 only. FC byte 62 is independent of the previous R4 host snapshot.
export function decodeWakeTrace(bytes) {
  if(bytes.length!==63) return null;
  const value=bytes[62];
  const results=['none','missing-address','started-suspend','start-failed','started-usb-loss'];
  return {enabled:!!(value&128),addressKnown:!!(value&64),lastAttempt:results[value&63]??'unknown'};
}
