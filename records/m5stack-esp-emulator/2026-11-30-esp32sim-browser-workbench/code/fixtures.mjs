import assert from 'node:assert/strict';
import {createServer} from 'node:http';
import {readFile, writeFile} from 'node:fs/promises';
import {resolve, extname} from 'node:path';
import {chromium} from 'playwright';

const site = resolve(process.env.SITE_EXPORT);
const types = {'.html':'text/html','.js':'application/javascript','.mjs':'application/javascript',
  '.json':'application/json','.css':'text/css','.wasm':'application/wasm'};
const server = createServer(async (req,res) => {
  const url = new URL(req.url,'http://localhost');
  if (url.pathname === '/parent') {
    res.setHeader('Content-Type','text/html');
    res.end('<iframe width="1100" height="900" src="' + url.searchParams.get('child').replaceAll('&','&amp;') + '"></iframe>');
    return;
  }
  let path = url.pathname.slice(5);
  if (!path || path.endsWith('/')) path += 'index.html';
  try {
    const data = await readFile(resolve(site,path));
    res.setHeader('Content-Type',types[extname(path)] || 'application/octet-stream');
    res.end(data);
  } catch { res.writeHead(404);res.end(); }
});
await new Promise(resolve => server.listen(0,'127.0.0.1',resolve));
const port = server.address().port;
const base = 'http://127.0.0.1:' + port + '/sim/';
const parent = 'http://localhost:' + port + '/parent';
const browser = await chromium.launch({channel:'chrome',headless:true});
const report = {browser:browser.version(), cases:[]};
const sha = bytes => import('node:crypto').then(({createHash})=>createHash('sha256').update(bytes).digest('hex'));
const out = process.env.EVIDENCE_OUT + '/';
const archive = process.env.FIRMWARE_ROOT + '/';
const sleep = ms => new Promise(resolve=>setTimeout(resolve,ms));
async function run(name,device, options, verify) {
  const context = await browser.newContext({viewport:{width:1280,height:1000}});
  const page = await context.newPage();
  const cdp = await context.newCDPSession(page);
  const entry = {name,device, errors:[]}; report.cases.push(entry);
  page.on('pageerror',e=>entry.errors.push(e.message));
  await page.addInitScript(()=>{
    window.fixtureMessages = [];
    window.webAudio = {rendered:0,nonzero:0,rates:{}};
    const init=AudioBufferSourceNode.prototype.start;
    AudioBufferSourceNode.prototype.start=function(...args){
      const channel=this.buffer.getChannelData(0);
      window.webAudio.rendered+=channel.length;
      window.webAudio.nonzero+=channel.reduce((n,s)=>n+(s!==0),0);
      const rate=this.buffer.sampleRate;
      window.webAudio.rates[rate]=(window.webAudio.rates[rate]||0)+channel.length;
      return init.apply(this,args);
    };
    const NativeWorker=Worker;
    window.Worker=class FixtureWorker extends NativeWorker {
      constructor(url,...args) {
        super(url,...args);
        if (!String(url).includes('/esp32sim/worker.js')) return;
        this.addEventListener('message',({data})=>{
          if (data.bin && new Uint8Array(data.bin)[0]===2) {
            const pcm=new DataView(data.bin);
            let nonzero=0;
            for(let i=5;i+1<pcm.byteLength;i+=2) nonzero += pcm.getInt16(i,true)!==0;
            window.fixtureMessages.push({audioBytes:pcm.byteLength-5,rate:pcm.getUint32(1,true),nonzero});
          }
        });
      }
      postMessage(data,...args) {
        if (data.op==='text') window.fixtureMessages.push(JSON.parse(data.data));
        if (data.op==='load') window.fixtureMessages.push({load:data.kind,bytes:data.data.byteLength});
        return super.postMessage(data,...args);
      }
    };
  });
  try {
    const url = base+'?'+new URLSearchParams({device,engine:'esp32sim',mode:'browser',autostart:'0',...(options.reference ? {sha256:options.sha} : {})});
    await page.goto(url);
    await page.locator('#startBtn:enabled').waitFor();
    if (options.firmware) {
      assert.equal(await sha(await readFile(options.firmware)), options.sha);
      await page.locator('[name=firmwareSource][value=local]').check();
      await page.locator('#firmwareFile').setInputFiles(options.firmware);
    }
    if (options.audio) await page.locator('#browserAudioOptIn').check();
    await page.locator('#startBtn').click();
    await page.locator('#runtimeStatus[data-status=running]').waitFor({timeout:60000});
    entry.firmwareSha256 = await page.locator('#firmwareInputSha256').textContent();
    assert.equal(entry.firmwareSha256, options.sha);
    const frameHash = async label => {
      const image = await page.locator('#rawFrameCanvas').evaluate(e=>e.toDataURL());
      const data = Buffer.from(image.split(',')[1],'base64');
      if(label)await writeFile(out+name+'-'+label+'.png',data);
      return sha(data);
    };
    if(name!=='mic') await page.waitForFunction(()=>{
      const canvas=document.querySelector('#rawFrameCanvas');
      if (!canvas.width || !canvas.height) return false;
      const pixels=canvas.getContext('2d').getImageData(0,0,canvas.width,canvas.height).data;
      return pixels.some((v,i)=>i%4!==3&&v!==0);
    },null,{timeout:30000});
    await verify({page,entry,frameHash});
    const targets = async()=> (await cdp.send('Target.getTargets')).targetInfos.filter(t=>t.type==='worker' && t.url.includes('/esp32sim/worker.js')).length;
    entry.workersBefore = await targets();
    assert.equal(entry.workersBefore,1);
    await page.locator('#stopBtn').click();
    await page.locator('#runtimeStatus[data-status=stopped]').waitFor();
    for(let n=0;n<30&&(await targets());n++)await sleep(100);
    entry.workersAfter = await targets();
    assert.equal(entry.workersAfter,0);
    entry.status = 'PASS';
  } catch (e) {
    entry.status='FAIL'; entry.error=e.message;
    entry.diagnostic=await page.locator('#runProgress, #errorBanner, #pythonStatus, #runtimeStatus, #browserAudioStatus').allTextContents();
    entry.serial=(await page.locator('#serialOutput').textContent()).slice(-2600);
    if (await page.locator('#stopBtn').isEnabled().catch(()=>false)) await page.locator('#stopBtn').click({timeout:5000}).catch(()=>{});
  } finally { await context.close(); }
  console.log(JSON.stringify(entry,null,2));
}
try {
  if (!process.env.AUDIO_ONLY) for(const [name,digest] of [['display','cc1b3e5868feb075e2ec8a5e7211897e8ae1c9635f5d072442ef007273c2a968'],
                            ['keyboard','f7edb36bb3662506853773399467841a55bef3d3e16cc3469bc821b4ad7638bf']]) {
    await run(name,'cardputer-adv',{firmware:archive+'cardputer-adv/'+name+'/'+name+'.ino.merged.bin',sha:digest},async ({page,entry,frameHash})=>{
      await sleep(900);
      entry.initialFrame = await frameHash('initial');
      if(name==='keyboard') {
        await page.locator('#deviceMount canvas').first().focus();
        for(const code of ['a','b','c','Delete','Enter']){
          await page.keyboard.down(code); await sleep(150); await page.keyboard.up(code); await sleep(330);
          (entry.frameAfter ??= {})[code] = await frameHash(code);
        }
        assert.notEqual(entry.frameAfter.c,entry.frameAfter.Delete);
        assert.equal(entry.frameAfter.b,entry.frameAfter.Delete);
        assert.notEqual(entry.frameAfter.Delete,entry.frameAfter.Enter);
        entry.chord = await page.evaluate(()=>window.fixtureMessages.filter(x=>x.t==='matrix-key').slice(-6,-2));
        assert.deepEqual(entry.chord.map(x=>[x.key,x.down]),[['fn',1],['backspace',1],['backspace',0],['fn',0]]);
      } else {
        await sleep(1300);
        entry.updatedFrame=await frameHash('updated');
        assert.notEqual(entry.updatedFrame,entry.initialFrame);
      }
      assert.doesNotMatch(await page.locator('#serialOutput').textContent(),/Unsupported board type: 136|IntegerDivideByZero/);
    });
  }
  if (!process.env.ADV_ONLY) await run('mic','cores3',{sha:'b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49',reference:true,audio:true},
    async ({page,entry,frameHash})=>{
      const code=await readFile(out+'mic.py','utf8');
      entry.editorSourceSha256=await sha(code);
      await page.locator('#browserMicFile:visible').setInputFiles(out+'mic-input.wav');
      await page.waitForFunction(()=>document.querySelector('#browserAudioStatus').textContent.includes('WAV'));
      await page.locator('#pythonSource').fill(code);
      await page.locator('#pythonRunBtn').click();
      await page.locator('#pythonInterruptBtn:enabled').waitFor({timeout:18000});
      entry.frames={};
      for(let i=0;i<24;i++){
        await sleep(500);
        const hash=await frameHash(); if(!Object.hasOwn(entry.frames,hash)) {
          const label='frame-'+Object.keys(entry.frames).length;
          entry.frames[hash]=label; await frameHash(label);
        }
      }
      await page.locator('#pythonInterruptBtn').click();
      await page.waitForFunction(()=>document.querySelector('#pythonStatus').textContent==='已中断',null,{timeout:8000});
      entry.audio=await page.evaluate(()=>({rendered:window.webAudio,packets:window.fixtureMessages.filter(x=>x.audioBytes).length,
        nonzero:window.fixtureMessages.reduce((n,x)=>n+(x.nonzero||0),0)}));
      entry.interrupted=true;
      assert.ok(entry.audio.rendered.nonzero>0,'WebAudio must receive real nonzero guest PCM');
      assert.ok(Object.keys(entry.frames).length>=3,'Expected distinct record/play/done guest frames');
    });
  if (!process.env.ADV_ONLY) await run('wav','cores3',{firmware:archive+'cores3/wav/wav.ino.merged.bin',sha:'22eb0ffce846a6175de97e2c2f82c02bbef092724874b317297cf5c95751bff5',audio:true},
    async ({page,entry,frameHash})=>{
      await sleep(18000);
      entry.finalFrame=await frameHash('final');
      entry.audio=await page.evaluate(()=>({rendered:window.webAudio,sd:window.fixtureMessages.find(x=>x.load===8),
        nonzero:window.fixtureMessages.reduce((n,x)=>n+(x.nonzero||0),0)}));
      assert.ok(entry.audio.sd,'the verified SD image must reach the worker load operation');
      assert.ok(entry.audio.rendered.nonzero>0,'WebAudio must receive real nonzero guest PCM');
    });
} finally {
  await browser.close();
  server.close();
  await writeFile(out+'fixtures-report.json',JSON.stringify(report,null,2));
}
if(report.cases.some(row=>row.status!=='PASS'))process.exitCode=1;
