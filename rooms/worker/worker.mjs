// v3.7 signalling only. No account secrets, ICE addresses or game input in logs or disk.
const LIMIT = 30000;
const reply = (text, status=200) => new Response(text, {status, headers:{
  "Content-Type":"text/plain", "Cache-Control":"no-store"
}});
const token = /^[a-f0-9]{48}$/;
const invite = /^GZ5([GH])-[a-zA-Z0-9_-]{43,5995}$/;

export default {
  async fetch(req, env) {
    const path = new URL(req.url).pathname;
    if (path === "/health") return reply("ok");
    if (path !== "/v1/rooms" || req.method !== "POST") return reply("ERR BAD",404);
    const length = Number(req.headers.get("content-length"));
    if (!(length>0 && length<=LIMIT)) return reply("ERR BAD",413);
    const body = await req.text();
    if (body.length !== length || /[^ -~]/.test(body)) return reply("ERR BAD");
    const fields = body.split(" ");
    if (!token.test(fields[1])) return reply("ERR BAD");
    // Public matchmaking runs in a separate Worker with no relay secrets.
    const direct = env.PUBLIC_DIRECT === "1";
    if (direct && (env.CF_TURN_KEY_ID || env.CF_TURN_TOKEN || env.ROOM_ACCESS)) return reply("ERR ACCESS");
    if (!direct && !/^[!-~]{16,128}$/.test(env.ROOM_ACCESS || "")) return reply("ERR ACCESS");
    if (fields[0] === "OPEN") {
      if (fields.length !== 4 || fields[3] !== (direct ? "-" : env.ROOM_ACCESS)) return reply("ERR ACCESS");
      fields.pop();
    }
    const registry = env.PARTIES.get(env.PARTIES.idFromName(direct ? "public-v38" : "v37"));
    return registry.fetch("https://private/",{method:"POST",body:fields.join(" "),
      headers:{"X-Client":req.headers.get("CF-Connecting-IP") || "local"}});
  }
};

export async function getTurn(env, send=fetch) {
  if (env.PUBLIC_DIRECT==="1" || (!env.CF_TURN_KEY_ID && !env.CF_TURN_TOKEN)) return "";
  try {
    if (!/^[a-zA-Z0-9_-]{1,128}$/.test(env.CF_TURN_KEY_ID || "") || !env.CF_TURN_TOKEN)
      return "\nDIRECT";
    const res = await send("https://rtc.live.cloudflare.com/v1/turn/keys/"+
      env.CF_TURN_KEY_ID+"/credentials/generate-ice-servers", {
      method:"POST",redirect:"error",signal:AbortSignal.timeout(3000),
      headers:{"Authorization":"Bearer "+env.CF_TURN_TOKEN,"Content-Type":"application/json"},
      body:JSON.stringify({ttl:3600})
    });
    if (!res.ok) return "\nDIRECT";
    const {iceServers} = await res.json();
    for (const item of [iceServers].flat()) {
      if (![item.urls].flat().includes("turn:turn.cloudflare.com:3478?transport=udp")) continue;
      if (typeof item.username==="string" && /^[!-~]{1,128}$/.test(item.username) &&
          typeof item.credential==="string" && /^[!-~]{1,200}$/.test(item.credential))
        return "\nTURN turn.cloudflare.com 3478 "+item.username+" "+item.credential;
    }
  } catch { /* The lobby can still use direct ICE. */ }
  return "\nDIRECT";
}

// A single actor assigns seats synchronously before any external await. Room state
// is deliberately ephemeral. Existing P2P links survive a registry restart.
export class PartyRegistry {
  constructor(state,env) {
    this.env=env;
    this.rooms=new Map();
    this.sessions=new Map();
    this.quota=new Map();
    this.sweep=0;
  }
  remove(m) {
    const r=m.room;
    if (m.pos===0) {
      this.rooms.delete(r.code);
      for (const p of r.people.values()) this.sessions.delete(p.key);
      r.people.clear();
    } else {
      r.people.delete(m.pos);
      this.sessions.delete(m.key);
    }
  }
  expire(now) {
    if (now<this.sweep) return;
    this.sweep=now+1000;
    for (const [ip,q] of this.quota) if (q.until<=now) this.quota.delete(ip);
    for (const member of this.sessions.values())
      if (now-member.last>=45000) this.remove(member);
  }
  async fetch(req) {
    const [op,key,...args]=(await req.text()).split(" ");
    const ip=req.headers.get("X-Client");
    const now=Date.now();
    this.expire(now);
    let q=this.quota.get(ip);
    if (!q || q.until<=now) {
      if (this.quota.size>=1024) return reply("ERR RATE");
      q={until:now+60000,requests:0,opens:0,hosts:0};
      this.quota.set(ip,q);
    }
    if (++q.requests>1800) return reply("ERR RATE");
    let m=this.sessions.get(key);
    if (op==="OPEN") {
      const code=args[0];
      if (m && code!==(m.pos?m.room.code:"-")) return reply("ERR BAD");
      if (!m) {
        if (++q.opens>24) return reply("ERR RATE");
        let room=this.rooms.get(code), pos=0;
        if (code==="-") {
          if (this.rooms.size>=32 || ++q.hosts>8) return reply("ERR BUSY");
          let number;
          do {
            number=String(100000+crypto.getRandomValues(new Uint32Array(1))[0]%900000);
          } while(this.rooms.has(number));
          room={code:number,people:new Map(),locked:false};
          this.rooms.set(number,room);
        } else {
          if (!room) return reply("ERR MISSING");
          if (room.locked || now-room.people.get(0).last>15000) return reply("ERR LOCKED");
          if (room.people.size>=5) return reply("ERR FULL");
          while (room.people.has(pos)) pos++;
        }
        m={room,key,pos,last:now,seq:0,tag:crypto.randomUUID().replaceAll("-","").slice(0,16),
           offer:"",answer:"",sent:false,turn:getTurn(this.env)};
        room.people.set(pos,m);
        this.sessions.set(key,m);
      }
      const turn=await m.turn;
      if (this.sessions.get(key)!==m) return reply("ERR EXPIRED");
      const stun=this.env.LOCAL_TEST==="1"?"":"\nSTUN stun.cloudflare.com 3478";
      return reply("OK "+m.room.code+" "+m.pos+stun+turn);
    }
    if (!m) return reply("ERR EXPIRED");
    if (op==="LEAVE" && !args.length) { this.remove(m);return reply("OK"); }
    if (!/^\d{1,10}$/.test(args[0])) return reply("ERR BAD");
    const [seq,flag,...pairs]=args;
    if (Number(seq)<=m.seq) return reply("ERR STALE");
    if (op==="GUEST" && m.pos && args.length===2) {
      if (flag==="ACK" && m.answer) m.sent=true;
      else if (flag!=="-") {
        if (invite.exec(flag)?.[1]!=="G" || (m.offer && flag!==m.offer)) return reply("ERR BAD");
        m.offer=flag;
      }
      m.last=now;m.seq=Number(seq);
      return reply("OK "+(!m.sent && m.answer || "-"));
    }
    if (op!=="HOST" || m.pos || !["0","1"].includes(flag) || pairs.length>12 || pairs.length%3)
      return reply("ERR BAD");
    const changes=[],used=new Set();
    for(let i=0;i<pairs.length;i+=3) {
      const [index,tag,answer]=pairs.slice(i,i+3);
      if (!/^[1-4]$/.test(index)||used.has(index)) return reply("ERR BAD");
      used.add(index);
      const guest=m.room.people.get(Number(index));
      if (!guest || guest.tag!==tag) continue;
      if (answer!=="DROP" && (!guest.offer || invite.exec(answer)?.[1]!=="H" ||
          (guest.answer && guest.answer!==answer))) return reply("ERR BAD");
      changes.push([guest,answer]);
    }
    m.last=now;m.seq=Number(seq);m.room.locked=flag==="1";
    for(const [guest,answer] of changes) {
      if (answer==="DROP") this.remove(guest);
      else guest.answer=answer;
    }
    let result="OK";
    for(const g of m.room.people.values()) if(g.pos)
      result+="\n"+g.pos+" "+g.tag+" "+(g.answer?"ACK":g.offer||"-");
    return reply(result);
  }
}
