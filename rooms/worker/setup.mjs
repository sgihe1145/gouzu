// Run with Node.js 22.16+ or Node 24 after installing the pinned Wrangler CLI.
import {randomBytes} from 'node:crypto';
import {spawnSync} from 'node:child_process';
import {existsSync, mkdirSync, readFileSync, writeFileSync} from 'node:fs';
import {fileURLToPath} from 'node:url';
import {createRequire} from 'node:module';
const dir=fileURLToPath(new URL('.',import.meta.url));
process.chdir(dir);
const require=createRequire(import.meta.url);
const wrangler=require.resolve('wrangler/package.json').replace(/package[.]json$/, 'bin/wrangler.js');
function command(args, capture=false) {
  const r=spawnSync(process.execPath,[wrangler,...args],{
    stdio:capture?['inherit','pipe','inherit']:'inherit',encoding:'utf8',
    env:{...process.env,WRANGLER_SEND_METRICS:'false',WRANGLER_HIDE_BANNER:'true',NO_COLOR:'1'}
  });
  if (r.status!==0) throw new Error("Wrangler "+args[0]+" failed");
  return r.stdout;
}
if (process.argv[2]==='--check') {
  command(['deploy','--dry-run']);
  process.exit(0);
}
if (process.argv[2]!=='--deploy') throw new Error('Specify --check or --deploy');
mkdirSync('private',{recursive:true,mode:0o700});
if (!existsSync('private/name.txt')) {
  writeFileSync('private/name.txt','gouzu-v37-'+randomBytes(6).toString('hex'),{mode:0o600,flag:'wx'});
}
const name=readFileSync('private/name.txt','utf8').trim();
if (!/^gouzu-v37-[a-f0-9]{12}$/.test(name)) throw new Error('Unexpected project name');
if (!existsSync('private/access.json')) {
  writeFileSync('private/access.json',JSON.stringify({ROOM_ACCESS:randomBytes(20).toString('hex')}),{mode:0o600,flag:'wx'});
}
const {ROOM_ACCESS:access}=JSON.parse(readFileSync('private/access.json','utf8'));
if(!/^[a-f0-9]{40}$/.test(access)) throw new Error('Invalid access key');
const out=command(['deploy','--name',name,'--secrets-file','private/access.json','--keep-vars'],true);
const origin=out.match(new RegExp('https://'+name+'[.][a-z0-9-]+[.]workers[.]dev\\b','i'))?.[0];
if(!origin) throw new Error('No workers.dev URL in deployment. Check the dashboard for '+name);
console.log('已发布至 '+origin+'，正在核对房间服务。');
async function send(body){
  const res=await fetch(origin+'/v1/rooms',{method:'POST',redirect:'error',body,signal:AbortSignal.timeout(8000)});
  if (!res.ok) throw new Error('HTTP '+res.status);
  return res.text();
}
for(let n=0;n<8;n++){
  const id=randomBytes(24).toString('hex');
  try {
    const response=await send('OPEN '+id+' - '+access);
    if(!/^OK [0-9]{6} 0\n/.test(response))throw new Error('Room did not open');
    if(await send('LEAVE '+id)!=='OK')throw new Error('Room did not close');
    writeFileSync('private/connect.txt',origin+' '+access+'\n',{mode:0o600});
    console.log('建房和关闭房间检查通过。复制 private/connect.txt 中的一整行，在游戏内导入服务地址。');
    process.exit(0);
  } catch {
    await new Promise(done=>setTimeout(done,2500));
  }
}
throw new Error('Published but could not verify. Check workers.dev access before sharing.');
