// Only the fixed public release and client update files of this game.
// No browser cookies, caller-controlled headers or redirects go to GitHub.
export function upstream(path){
  if(path==='/latest')return 'https://api.github.com/repos/sgihe1145/gouzu/releases/latest'
  const m=/^\/packages-(v\d{1,4}\.\d{1,4}(?:\.\d{1,4})?)\/builds\/\1\/gouzu-\1-(SHA256SUMS\.txt|arm64\.apk|setup\.exe)$/.exec(path)
  return m?'https://raw.githubusercontent.com/sgihe1145/gouzu'+path:null
}
export default {
  async fetch(req,env){
    const {pathname:path}=new URL(req.url)
    if(req.method!=='GET')return new Response('',{status:405})
    if(path==='/health'||path==='/v39/party')return env.RAID.fetch(req)
    const url=upstream(path)
    if(!url)return new Response('',{status:404})
    const meta=path==='/latest'
    const res=await fetch(url,{redirect:'manual',headers:{'User-Agent':'Gouzu-updates'},cf:{cacheEverything:true,cacheTtlByStatus:{'200-299':meta?45:900,'300-599':-1}}})
    if(res.status!==200)return new Response('',{status:502})
    return new Response(res.body,{headers:{'Content-Type':meta?'application/json':path.endsWith('.txt')?'text/plain':'application/octet-stream','Cache-Control':meta?'no-store':'public, max-age=300','X-Content-Type-Options':'nosniff'}})
  }
}
