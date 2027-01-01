import assert from "node:assert/strict";
import test from "node:test";
import worker,{PartyRegistry,getTurn} from "../../rooms/worker/worker.mjs";
const access="test-private-only";
function fixture(){
  const registry=new PartyRegistry(null,{});
  const env={ROOM_ACCESS:access,PARTIES:{idFromName:n=>n,get:()=>({
    fetch:(url,init)=>registry.fetch(new Request(url,init))
  })}};
  const call=async body=>{
    const req=new Request("https://service.invalid/v1/rooms",{method:"POST",body,
      headers:{"Content-Length":String(body.length)}});
    const response=await worker.fetch(req,env);
    assert.equal(response.headers.get("cache-control"),"no-store");
    const text=await response.text();
    assert(!text.includes(access));
    return text;
  };
  return {registry,call,env};
}
const h="a".repeat(48),g="b".repeat(48),j="c".repeat(48);
test("closed until configured, idempotent host, guests need access",async()=>{
  const {call,env}=fixture();
  const open="OPEN "+h+" - "+access;
  assert.equal(await call("OPEN "+h+" - -"),"ERR ACCESS");
  const data=await call(open);
  assert.match(data,/^OK [1-9]\d{5} 0\nSTUN stun.cloudflare.com 3478$/);
  assert.equal(await call(open),data);
  assert.equal(await call("OPEN "+g+" "+data.split(" ")[1]+" wrong"),"ERR ACCESS");
  delete env.ROOM_ACCESS;
  assert.equal(await call(open),"ERR ACCESS");
});
test("old host messages and expired seating do not affect a replacement",async()=>{
  const {registry,call}=fixture();
  const code=(await call("OPEN "+h+" - "+access)).split(" ")[1];
  await call("OPEN "+g+" "+code+" "+access);
  const tag=(await call("HOST "+h+" 1 0")).split(/\s+/)[2];
  assert.equal(await call("HOST "+h+" 1 1"),"ERR STALE");
  assert.equal(await call("HOST "+h+" 2 0 1 "+tag+" DROP"),"OK");
  assert.match(await call("OPEN "+j+" "+code+" "+access),/ 1\n/);
  assert.match(await call("HOST "+h+" 3 0 1 "+tag+" DROP"),/^OK\n1 /);
  assert.equal(await call("GUEST "+j+" 1 -"),"OK -");
  registry.expire(Date.now()+46000);
  assert.equal(await call("GUEST "+j+" 2 -"),"ERR EXPIRED");
  assert.equal(registry.rooms.size,0);
});
test("temporary provider routes only, failure falls back to direct ICE",async()=>{
  const env={CF_TURN_KEY_ID:"id",CF_TURN_TOKEN:"private-example"};
  const send=async(url,opts)=>{
    assert.equal(opts.redirect,"error");
    assert.equal(opts.headers.Authorization,"Bearer private-example");
    assert.equal(JSON.parse(opts.body).ttl,3600);
    return Response.json({iceServers:[{urls:["stun:stun.cloudflare.com:3478"]},
      {urls:["turn:turn.cloudflare.com:3478?transport=udp"],username:"temporary",credential:"guestpass"}]});
  };
  assert.equal(await getTurn(env,send),"\nTURN turn.cloudflare.com 3478 temporary guestpass");
  assert.equal(await getTurn(env,async()=>{throw new Error("private");}),"\nDIRECT");
  assert.equal(await getTurn({}),"");
});
test("public lobby uses room number only and never issues TURN credentials",async()=>{
  const {call,env}=fixture();
  env.PUBLIC_DIRECT="1";
  assert.equal(await call("OPEN "+h+" - -"),"ERR ACCESS");
  delete env.ROOM_ACCESS;
  const welcome=await call("OPEN "+h+" - -");
  assert.match(welcome,/^OK [1-9]\d{5} 0\nSTUN stun.cloudflare.com 3478$/);
  assert.match(await call("OPEN "+g+" "+welcome.split(" ")[1]+" -"),/ 1\nSTUN /);
  env.CF_TURN_TOKEN="example";
  assert.equal(await call("OPEN "+j+" - -"),"ERR ACCESS");
  assert.equal(await getTurn(env,()=>{throw Error("unexpected")}),"");
});
