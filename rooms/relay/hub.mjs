// One TLS WebSocket per player. No arbitrary destinations or player-supplied URLs.
// Rooms are ephemeral. A seat can be resumed only by its original random key.
export class Hub {
  rooms=new Map()
  keys=new Map()
  ips=new Map()
  remove(p) {
    if (!this.keys.delete(p.key)) return
    const r=p.room
    r.seats[p.id]=null
    if (p.id===0) {
      this.rooms.delete(r.code)
      for(const other of r.seats) if(other) this.remove(other)
    } else r.seats[0]?.client?.send('LEFT '+p.id)
    p.client?.fail('EXPIRED')
  }
  expire(now=Date.now()) {
    for(const p of this.keys.values()) if(now-p.last>18000) this.remove(p)
    for(const [ip,q] of this.ips) if(now>=q.until) this.ips.delete(ip)
  }
  connect(ip,send,close) {
    let now=Date.now()
    this.expire(now)
    let q=this.ips.get(ip)
    if(!q && this.ips.size<2048){
      q={until:now+60000,n:0,hosts:0}
      this.ips.set(ip,q)
    }
    let p=null,done=false,credit=150000,updated=now
    const c={
      send(data){ if(!done)try{send(data)}catch{c.end()} },
      end(){done=true;if(p?.client===c)p.client=null},
      fail(reason){if(!done){c.send('ERR '+reason);c.end();try{close()}catch{}}},
      receive:data=>{
        if(done)return
        const t=Date.now()
        // A five-player host emits four frames per update. TCP can release a
        // backlog at once. Refill continuously at 150 messages/s, cap at 150.
        credit=Math.min(150000,credit+150*Math.max(0,t-updated))
        updated=Math.max(updated,t)
        if(credit<1000)return c.fail('RATE')
        credit-=1000
        if(!p){
          if(data==='CHECK'){c.send('PONG');c.end();close();return}
          if(typeof data!=='string'||data.length>64)return c.fail('BAD')
          const match=/^G39 ([a-f0-9]{48}) (-|[1-9][0-9]{5})$/.exec(data)
          if(!match)return c.fail('BAD')
          const [,key,code]=match
          let old=this.keys.get(key)
          if(old){
            if(code!==old.room.code && !(code==='-'&&!old.id))return c.fail('ACCESS')
            old.client?.fail('EXPIRED')
            p=old
          }else{
            let room,id
            if(code==='-'){
              if(++q.hosts>8||this.rooms.size>=32)return c.fail('BUSY')
              let n
              do n=String(100000+crypto.getRandomValues(new Uint32Array(1))[0]%900000)
              while(this.rooms.has(n))
              room={code:n,seats:Array(5).fill(null),locked:false}
              this.rooms.set(n,room)
              id=0
            }else{
              room=this.rooms.get(code)
              if(!room)return c.fail('MISSING')
              if(room.locked||!room.seats[0]?.client)return c.fail('LOCKED')
              id=room.seats.indexOf(null)
              if(id<1)return c.fail('FULL')
            }
            p={id,room,key}
            room.seats[id]=p
            this.keys.set(key,p)
          }
          p.client=c;p.last=t
          c.send('OK '+p.room.code+' '+p.id)
          if(!p.id){
            for(let i=1;i<5;i++)if(!p.room.seats[i])c.send('LEFT '+i)
          }
          return
        }
        if(p.client!==c)return c.end()
        p.last=t
        const r=p.room
        if(typeof data==='string'){
          if(data==='PING')return c.send('PONG')
          if(data==='LEAVE')return this.remove(p)
          if(!p.id){
            if(data==='LOCK'||data==='BACK'){
              r.locked=data==='LOCK'
              if(r.locked)c.send('LOCKED')
              return
            }
            if(/^DROP [1-4]$/.test(data)){
              const other=r.seats[Number(data[5])]
              if(other)this.remove(other)
              return
            }
          }
          return c.fail('BAD')
        }
        const b=new Uint8Array(data)
        if(p.id){
          if(b.length!==22||b[0]!==73)return c.fail('BAD')
          const input=new Uint8Array(23)
          input[0]=p.id;input.set(b,1)
          r.seats[0]?.client?.send(input)
        }else{
          if(b.length<21||b.length>1160||b[0]!==83||b[5]<1||b[5]>4)return c.fail('BAD')
          r.seats[b[5]]?.client?.send(b)
        }
      }
    }
    if(!q||++q.n>40)c.fail('RATE')
    return c
  }
}
