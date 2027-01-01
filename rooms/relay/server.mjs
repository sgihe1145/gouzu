// Behind an HTTPS reverse proxy on the same machine. Forward only /v39/party.
import {WebSocketServer} from 'ws'
import {Hub} from './hub.mjs'
const hub=new Hub()
const wss=new WebSocketServer({host:'127.0.0.1',port:Number(process.env.PORT||8789),path:'/v39/party',maxPayload:1160,perMessageDeflate:false})
wss.on('connection',(socket,req)=>{
  const ip=req.headers['x-real-ip']||req.socket.remoteAddress
  const c=hub.connect(ip,msg=>{
    if(socket.bufferedAmount>65536){socket.terminate();return}
    socket.send(msg)
  },()=>socket.close())
  let last=Date.now()
  const expiry=setInterval(()=>{if(Date.now()-last>10000)socket.terminate()},2500)
  socket.on('message',(msg,binary)=>{last=Date.now();c.receive(binary?msg:msg.toString())})
  socket.on('error',()=>socket.terminate())
  socket.on('close',()=>{clearInterval(expiry);c.end()})
})
setInterval(()=>hub.expire(),3000)
