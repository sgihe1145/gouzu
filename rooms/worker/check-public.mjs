// Smoke test on the deployed public Worker. Only run on a service you own.
import assert from 'node:assert/strict';
import {randomBytes} from 'node:crypto';
const origin=process.argv[2];
assert.match(origin,/^https:\/\/[a-z0-9.-]+$/i);
const access="-";
const [h,...keys]=Array.from({length:7},()=>randomBytes(24).toString('hex'));
async function request(body) {
  const r=await fetch(origin+(body?'/v1/rooms':'/health'),{...(body?{method:'POST',body}:{}),redirect:'error',signal:AbortSignal.timeout(10000)});
  if(!r.ok) throw Error('HTTP '+r.status);
  assert.equal(r.headers.get("cache-control"),"no-store");
  const line=await r.text();
  if(line.includes('TURN ')) throw Error('Unexpected TURN allocation');
  return line;
}
assert.equal(await request(),'ok');
assert.equal(await request('OPEN '+h+' - invalid'),'ERR ACCESS');
console.log('PASS HTTPS health, no-cache, public access policy');
async function enter(k,code){
  const [welcome,...lines]=(await request('OPEN '+k+' '+code+' '+access)).split('\n');
  if(welcome.startsWith('OK '))assert.equal(lines[0],'STUN stun.cloudflare.com 3478');
  return welcome;
}
let welcome=await enter(h,'-');assert.match(welcome,/^OK \d{6} 0$/);
const code=welcome.split(' ')[1];
try {
  assert.equal(await enter(h,'-'),welcome);
  const replies=await Promise.all(keys.slice(0,5).map(k=>enter(k,code)));
  assert.equal(replies.filter(x=>x==='ERR FULL').length,1);
  const seats={};
  replies.forEach((x,i)=>{if(x.startsWith('OK '+code+' '))seats[x.split(' ')[2]]=keys[i]});
  assert.deepEqual(Object.keys(seats),['1','2','3','4']);
  console.log('PASS open, retry, four unique seats, sixth refused');
  for(const i in seats)assert.equal(await request('GUEST '+seats[i]+' 1 GZ5G-'+i.repeat(64)),'OK -');
  const lines=(await request('HOST '+h+' 1 0')).split('\n').slice(1);
  assert.equal(lines.length,4);
  let answer='HOST '+h+' 2 1';
  for(const row of lines){
    let [i,tag,invite]=row.split(' ');
    assert.equal(invite,'GZ5G-'+i.repeat(64));answer+=' '+i+' '+tag+' GZ5H-'+i.repeat(64);
  }
  assert.match(await request(answer),/^OK/);
  for(const i in seats){
    assert.equal(await request('GUEST '+seats[i]+' 2 -'),'OK GZ5H-'+i.repeat(64));
    assert.equal(await request('GUEST '+seats[i]+' 3 ACK'),'OK -');
  }
  console.log('PASS per-seat automatic exchange');
  assert.equal(await request('LEAVE '+seats[1]),'OK');
  assert.equal(await enter(keys[5],code),'ERR LOCKED');
  assert.match(await request('HOST '+h+' 3 0'),/^OK/);
  assert.equal(await enter(keys[5],code),'OK '+code+' 1');
  console.log('PASS fight lock, unlock, seat reuse');
}finally{assert.equal(await request('LEAVE '+h),'OK')}
assert.equal(await request('GUEST '+keys[5]+' 1 -'),'ERR EXPIRED');
console.log('PASS cleanup');
