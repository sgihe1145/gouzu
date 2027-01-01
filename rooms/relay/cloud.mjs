import {Hub} from './hub.mjs'
export default {
  fetch(req,env){
    const path=new URL(req.url).pathname
    if(path==='/health')return new Response('gouzu-39',{headers:{'cache-control':'no-store'}})
    if(path!=='/v39/party'||req.headers.get('Upgrade')?.toLowerCase()!=='websocket')return new Response('',{status:404})
    const pool=env.HUB.get(env.HUB.idFromName('raid-39'))
    return pool.fetch(req)
  }
}
export class Arena {
  hub=new Hub()
  sockets=new Set()
  fetch(req){
    if(this.sockets.size>=180)return new Response('',{status:503})
    const [client,ws]=Object.values(new WebSocketPair())
    ws.binaryType="arraybuffer"
    ws.accept()
    this.sockets.add(ws)
    const c=this.hub.connect(req.headers.get('CF-Connecting-IP')||'unknown',msg=>ws.send(msg),()=>ws.close(1000))
    let last=Date.now()
    const timer=setInterval(()=>{
      const now=Date.now()
      this.hub.expire(now)
      if(now-last>10000){c.fail('EXPIRED');stop()}
    },5000)
    const stop=()=>{clearInterval(timer);c.end();this.sockets.delete(ws)}
    ws.addEventListener('message',e=>{
      last=Date.now()
      if((e.data.byteLength??e.data.length)>1160)c.fail('BAD')
      else c.receive(e.data)
    })
    ws.addEventListener('close',stop)
    ws.addEventListener('error',stop)
    return new Response(null,{status:101,webSocket:client})
  }
}
