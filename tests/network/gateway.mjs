import test from 'node:test'
import assert from 'node:assert/strict'
import gateway,{upstream} from '../../rooms/gateway/gateway.mjs'

test('only the public release and consistent versioned app files are mirrored',()=>{
  assert.equal(upstream('/latest'),'https://api.github.com/repos/sgihe1145/gouzu/releases/latest')
  for(const v of ['v3.9','v3.9.2'])for(const suffix of ['setup.exe','arm64.apk','SHA256SUMS.txt']){
    const path='/packages-'+v+'/builds/'+v+'/gouzu-'+v+'-'+suffix
    assert.equal(upstream(path),'https://raw.githubusercontent.com/sgihe1145/gouzu'+path)
  }
  for(const path of ['//example.com','/latest/other','/packages-v3.9/builds/v3.8/gouzu-v3.9-setup.exe',
    '/packages-v3.9/builds/v3.9/gouzu-v3.9-debug.exe','/packages-v3.9/builds/v3.9/gouzu-v3.8-arm64.apk'])
    assert.equal(upstream(path),null)
})
test('WebSocket upgrade and health use the bound room service unchanged',async()=>{
  for(const path of ['/health','/v39/party']){
    const req=new Request('https://example.com'+path,{headers:{Upgrade:'websocket'}})
    const answer={}
    assert.equal(await gateway.fetch(req,{RAID:{fetch(r){assert.equal(r,req);return answer}}}),answer)
  }
  assert.equal((await gateway.fetch(new Request('https://example.com/files'),{})).status,404)
  assert.equal((await gateway.fetch(new Request('https://example.com/latest',{method:'POST'}),{})).status,405)
})
test('upstream requests strip user headers and reject redirects',async(t)=>{
  const req=new Request('https://example.com/latest?foo=bar',{headers:{Cookie:'test',Authorization:'test'}})
  const stub=t.mock.method(globalThis,'fetch',(url,opt)=>{
    assert.equal(url,upstream('/latest'))
    assert.deepEqual(Object.keys(opt.headers),['User-Agent'])
    assert.equal(opt.redirect,'manual')
    return new Response('ok')
  })
  const result=await gateway.fetch(req,{})
  assert.equal(await result.text(),'ok')
  stub.mock.mockImplementation(()=>Response.redirect('https://example.com/elsewhere'))
  assert.equal((await gateway.fetch(req,{})).status,502)
})
