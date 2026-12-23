import test from 'node:test';
import assert from 'node:assert/strict';
import {decodeHostTrace,decodePro2Trace,decodeHdTrace} from '../web/config.js';
test('FD completion fixture from synthetic USB replay',()=>{
  const b=Buffer.from('d1010101010000000100010200000328000b070c08070228000b070c0807021e0016010820070114000701080907010a00030d100c07010000000000000000','hex');
  const x=decodePro2Trace(b);
  assert.equal(x.submitFailures,1);
  assert.equal(x.lastUsbEvent,'configured');
  assert.deepEqual(x.recentBulk.map(r=>[r.command,r.subcommand,r.requestBytes,r.responseBytes,r.stage]),
    [[3,13,16,12,'complete'],[7,1,8,9,'complete'],[22,1,8,32,'complete'],[11,7,12,8,'complete']]);
  assert.deepEqual(x.first0B07,x.recentBulk[3]);
  assert.equal(x.first0B07.elapsedMsCapped255,2);
  assert.equal(decodePro2Trace(b.slice(1)),null);
  b[1]=2;assert.equal(decodePro2Trace(b),null);
});
test('FC v1 is still readable, legacy device has no FD data',()=>{
  const b=new Uint8Array(63);assert.equal(decodePro2Trace(b),null);
  b.set([0xc8,1,6,7,1,1,9,1]);b[16]=3;b[58]=64;b[59]=31;
  assert.equal(decodeHostTrace(b).uptimeMs,8000);
  assert.equal(decodeHostTrace(b).replies,3);
});
test('F4 separates host gain from local testing and rejects legacy data',()=>{
  const b=new Uint8Array(63);
  assert.equal(decodeHdTrace(b),null);
  b.set([0xd4,1,3,200,200,150,60,58]);
  b.set([2,1,3,0,4,0,5,0,1,0,2,0,27,0x76,64,0x95],16);
  b[60]=200;b[62]=39;
  const d=decodeHdTrace(b);
  assert.equal(d.nativeY,true);
  assert.equal(d.configuredGain,2);
  assert.equal(d.nonzeroHostGain,2);
  assert.equal(d.localGain,1.5);
  assert.equal(d.nonzeroLocalGain,null);
  assert.deepEqual(d.blocks,{stop:258,single:3,double:4,triple:5});
  assert.deepEqual(d.firstRejected,{length:27,formats:[7,6]});
  assert.deepEqual(d.lastRejected,{length:64,formats:[9,5]});
  assert.equal(decodeHdTrace(b.slice(1)),null);
});
test('R5 wake status is readable without a saved host session',async()=>{
  const {decodeWakeTrace}=await import('../web/config.js');
  const b=Buffer.alloc(63);
  assert.equal(decodeWakeTrace(b.subarray(1)),null);
  for(const [code,name] of ['none','missing-address','started-suspend','start-failed','started-usb-loss'].entries()){
    b[62]=192+code;
    assert.deepEqual(decodeWakeTrace(b),{enabled:true,addressKnown:true,lastAttempt:name});
  }
  b[62]=0;
  assert.deepEqual(decodeWakeTrace(b),{enabled:false,addressKnown:false,lastAttempt:'none'});
});
