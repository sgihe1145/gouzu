const WS = require('ws')
const {randomBytes} = require('node:crypto')
const ip = process.argv[2]
const url = ip ? 'wss://' + ip + '/v39/party' : 'ws://127.0.0.1:8789/v39/party'
const peers = []
const timer = setTimeout(() => {throw Error('relay timeout')}, 8000)
function join(room) {
  const seat = peers.length
  const s = new WS(url, ip ? {
    createConnection: (options) => require('node:tls').connect({host:'127.0.0.1',port:443,
      checkServerIdentity:(_,cert)=>require('node:tls').checkServerIdentity(ip,cert)})} : {})
  peers.push(s)
  s.on('open',()=>s.send('G39 '+randomBytes(24).toString('hex')+' '+room))
  s.on('message',(data,binary)=>{
    if (s.readyState!==WS.OPEN) return
    if (!binary) {
      const [status,code,id] = String(data).split(' ')
      if(status==='LEFT') return
      if(status!=='OK'||Number(id)!==seat||(seat&&code!==room)) throw Error('join failed')
      if(seat<4) join(code)
      else { const b=Buffer.alloc(22); b[0]=73; s.send(b) }
    } else if(seat===0 && data[0]===4 && data[1]===73) {
      const b=Buffer.alloc(21); b[0]=83; b[5]=4; s.send(b)
    } else if(seat===4 && data[0]===83 && data[5]===4) {
      clearTimeout(timer)
      console.log(ip?'TLS_5P_OK':'LOCAL_5P_OK')
      peers[0].send('LEAVE')
      for(const peer of peers) peer.close()
    } else throw Error('routing failed')
  })
}
join('-')
