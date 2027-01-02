import assert from 'node:assert/strict'
import {test} from 'node:test'
import {Hub} from '../../rooms/relay/hub.mjs'
test('room seats, routing, lock, reconnect, kick and cleanup',()=>{
 const h=new Hub()
 function player(n,code='-'){
   const log=[]
   const c=h.connect('demo',x=>log.push(x),()=>{})
   c.receive('G39 '+String(n).padStart(48,'0')+' '+code)
   return Object.assign(c,{log})
 }
 const host=player(1),code=host.log[0].split(' ')[1]
 assert.match(code,/^\d{6}$/)
 const guests=[2,3,4,5].map(i=>player(i,code))
 assert.equal(player(6,code).log[0],'ERR FULL')
 const input=new Uint8Array(22);input[0]=73
 guests[2].receive(input)
 assert.deepEqual([...host.log.at(-1)],[3,...input])
 const state=new Uint8Array(21);state[0]=83;state[5]=4
 host.receive(state)
 assert.deepEqual(guests[3].log.at(-1),state)
 assert.equal(guests[0].log.length,1)
 host.receive('LOCK')
 host.receive('DROP 3')
 assert.equal(player(9,code).log[0],'ERR LOCKED')
 guests[1].end()
 const resume=player(3,code)
 assert.equal(resume.log[0],'OK '+code+' 2')
 host.receive('BACK')
 const other=player(7,code)
 assert.equal(other.log[0],'OK '+code+' 3')
 other.receive(state)
 assert.equal(other.log.at(-1),'ERR BAD')
 host.receive('LEAVE')
 assert.equal(h.keys.size,0)
 assert.equal(h.rooms.size,0)
 assert.equal(player(9,code).log[0],'ERR MISSING')
})
test('rate limits and inactive peers',()=>{
 const h=new Hub()
 for(let i=0;i<41;i++){
  const log=[]
  h.connect('test',d=>log.push(d),()=>{}).receive('G39 '+String(i).padStart(48,'0')+' -')
  assert.equal(i===40?'ERR RATE':i>=8?'ERR BUSY':'OK',log[0].split(/ (?=\d)/)[0])
 }
 h.expire(Date.now()+20000)
 assert.equal(h.rooms.size,0)
})
test('probe does not consume a seat and cross-room messages are isolated',()=>{
 const h=new Hub(),messages=[]
 const client=()=>h.connect('test',x=>messages.push(x),()=>{})
 client().receive('CHECK')
 assert.deepEqual(messages,['PONG'])
 assert.equal(h.keys.size,0)
 const a=client(),b=client()
 a.receive('G39 '+'a'.repeat(48)+' -')
 const code=messages[1].split(' ')[1]
 b.receive('G39 '+'b'.repeat(48)+' -')
 client().receive('G39 '+'b'.repeat(48)+' '+code)
 assert.equal(messages.at(-1),'ERR ACCESS')
 assert.equal(h.keys.size,2)
 const g=client()
 g.receive('G39 '+'c'.repeat(48)+' '+code)
 g.receive('LOCK')
 assert.equal(messages.at(-1),'ERR BAD')
 assert.equal(h.rooms.get(code).locked,false)
})
test('a delayed burst from a full room can recover, sustained floods still stop',t=>{
 let now=1234000
 t.mock.method(Date,'now',()=>now)
 const hub=new Hub(), log=[]
 const host=hub.connect('host',data=>log.push(data),()=>{})
 host.receive('G39 '+'d'.repeat(48)+' -')
 const snapshot=new Uint8Array(21)
 snapshot[0]=83
 for(let step=0;step<60;step++){
   // Flush queued traffic after a 480 ms stall, then resume at ~118/s.
   now=1234000+Math.max(480,step*34)
   for(let seat=1;seat<5;seat++){
     snapshot[5]=seat
     host.receive(snapshot)
   }
 }
 host.receive('PING')
 assert.equal(log.at(-1),'PONG')
 for(let i=0;i<151;i++)host.receive(snapshot)
 assert.equal(log.at(-1),'ERR RATE')
})
