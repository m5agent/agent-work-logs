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
    if(!options.reference) await page.waitForFunction(()=>{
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
  for(const [mode,digest] of [
    ['polling','fd13a3cd8609d343895f66605c5f6271e4d3793a41acda7ab404a49092fd4e8a'],
    ['callback','09702289a1f1753b424b59e64654d88cf4a49ddc0069d9b97daed525b1e05a11'],
  ]) {
    const firmware='b6255f6af5ad10236380eae09a76b44ca174b5c4de391aef16413bdc590952bd';
    await run('uiflow-'+mode,'cardputer-adv',{sha:firmware,reference:true},async ({page,entry})=>{
      const code=await readFile(out+'examples/'+digest+'.py','utf8');
      assert.equal(await sha(code),digest);
      entry.editorSourceSha256=digest;
      await page.locator('#pythonSource').fill(code);
      await page.locator('#pythonRunBtn').click();
      await page.locator('#pythonInterruptBtn:enabled').waitFor();
      await page.waitForTimeout(450);
      await page.locator('#deviceMount canvas').first().focus();
      for(const key of ['a','b','Enter']){
        await page.keyboard.down(key);await sleep(160);await page.keyboard.up(key);await sleep(130);
      }
      await page.waitForFunction(mode=>{
        const out=document.querySelector('#pythonOutput').textContent;
        return mode==='polling'?out.includes('a\r\nb\r\n'):out.includes('97 a\r\n98 b\r\n');
      },mode,{timeout:7000});
      entry.stdout=await page.locator('#pythonOutput').textContent();
      await page.locator('#pythonInterruptBtn').click();
      await page.waitForFunction(()=>document.querySelector('#pythonStatus').textContent==='已中断');
      entry.interrupted=true;
    });
  }
} finally {
  await browser.close();server.close();
  await writeFile(out+'uiflow-inputs-report.json',JSON.stringify(report,null,2));
}
if(report.cases.some(row=>row.status!=='PASS'))process.exitCode=1;
