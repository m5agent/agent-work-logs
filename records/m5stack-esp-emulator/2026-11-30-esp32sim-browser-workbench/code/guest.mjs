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
try {
  const presets = [
    ['cores3','b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49'],
    ['cardputer-adv','b6255f6af5ad10236380eae09a76b44ca174b5c4de391aef16413bdc590952bd'],
  ];
  for (const [board,sha256] of presets) {
    const context = await browser.newContext({viewport:{width:1280,height:1000}});
    const page = await context.newPage();
    const cdp = await context.newCDPSession(page);
    const entry = {board,sha256,errors:[]}; report.cases.push(entry);
    page.on('pageerror',e=>entry.errors.push(e.message));
    const child = base+'?'+new URLSearchParams({device:board,engine:'esp32sim',mode:'browser',sha256});
    try {
      const start = performance.now();
      await page.goto(parent+'?'+new URLSearchParams({child}));
      const locator = page.frameLocator('iframe');
      await locator.locator('#runtimeStatus[data-status=running]').waitFor({timeout:90000});
      entry.readyMs = Math.round(performance.now()-start);
      const frame = page.frames().find(frame=>frame.url().startsWith(base));
      entry.parentIsolation = await page.evaluate(() => [crossOriginIsolated, typeof SharedArrayBuffer]);
      entry.childIsolation = await frame.evaluate(() => [crossOriginIsolated, typeof SharedArrayBuffer]);
      assert.deepEqual(entry.childIsolation,[false,'undefined']);
      assert.equal(await locator.locator('#firmwareRuntimeSha256').textContent(),sha256);
      assert.match(await locator.locator('#serialOutput').textContent(),/M5_UIFLOW_WORKBENCH_READY/);
      await locator.locator('#rawFrameCanvas').waitFor({state:'attached'});
      entry.standalone = await locator.locator('#openStandalone').getAttribute('href');
      assert.equal(new URL(entry.standalone).searchParams.get('sha256'),sha256);
      const button = locator.locator('#pythonRunBtn');
      const editor = locator.locator('#pythonSource');
      entry.defaultRuns = [];
      for (let n=0;n<2;n++) {
        await button.evaluate(e=>e.click());
        await frame.waitForFunction(()=>document.querySelector('#pythonStatus').textContent === '运行完成'
          && document.querySelector('#pythonOutput').textContent.includes('Hello, UIFlow!'),null,{timeout:18000});
        entry.defaultRuns.push(await locator.locator('#pythonOutput').textContent());
      }
      await editor.evaluate(e=>e.value="print('M5 browser guest ✓')");
      await button.evaluate(e=>e.click());
      await frame.waitForFunction(() => document.querySelector('#pythonOutput').textContent === 'M5 browser guest ✓\r\n',null,{timeout:18000});
      entry.stdout = await locator.locator('#pythonOutput').textContent();
      await editor.evaluate(e=>e.value="import time\nprint('M5_LOOP')\nwhile True:\n    time.sleep_ms(25)");
      await button.evaluate(e=>e.click());
      await frame.waitForFunction(() => document.querySelector('#pythonOutput').textContent.includes('M5_LOOP'),null,{timeout:18000});
      await locator.locator('#pythonInterruptBtn').evaluate(e=>e.click());
      await frame.waitForFunction(() => document.querySelector('#pythonStatus').textContent === '已中断',null,{timeout:18000});
      entry.interrupted = /KeyboardInterrupt/.test(await locator.locator('#pythonOutput').textContent());
      assert.equal(entry.interrupted,true);
      await editor.evaluate(e=>e.value="print('M5_RERUN')");
      await button.evaluate(e=>e.click());
      await frame.waitForFunction(() => document.querySelector('#pythonOutput').textContent.includes('M5_RERUN'),null,{timeout:18000});
      entry.rerun = await locator.locator('#pythonOutput').textContent();
      const targets = async()=> (await cdp.send('Target.getTargets')).targetInfos.filter(t=>t.type==='worker' && t.url.includes('/esp32sim/worker.js')).length;
      entry.workersBefore = await targets();
      assert.equal(entry.workersBefore,1);
      await locator.locator('#stopBtn').click();
      await locator.locator('#runtimeStatus[data-status=stopped]').waitFor();
      for(let n=0;n<30&&(await targets());n++)await new Promise(resolve=>setTimeout(resolve,100));
      entry.workersAfter = await targets();
      assert.equal(entry.workersAfter,0);
      const popupPromise=page.waitForEvent('popup');
      await locator.locator('#openStandalone').click();
      const popup=await popupPromise;
      await popup.locator('#runtimeStatus[data-status=running]').waitFor({timeout:45000});
      assert.equal(await popup.locator('#firmwareRuntimeSha256').textContent(),sha256);
      await popup.locator('#stopBtn').click();
      await popup.locator('#runtimeStatus[data-status=stopped]').waitFor();
      await popup.close();
      entry.standaloneGuest=true;
      entry.status='PASS';
    } catch (e) {
      entry.status='FAIL';
      entry.error=e.message;
      entry.diagnostic = await page.frameLocator('iframe').locator('#runProgress, #errorBanner, #pythonStatus, #runtimeStatus').allTextContents();
      entry.serial = (await page.frameLocator('iframe').locator('#serialOutput').textContent()).slice(-4000);
    } finally { await context.close(); }
    console.log(JSON.stringify(entry,null,2));
  }
} finally {
  await browser.close();
  server.close();
  await writeFile(process.env.EVIDENCE_OUT + '/guest-report.json',JSON.stringify(report,null,2));
}
if (report.cases.some(row=>row.status!=='PASS')) process.exitCode=1;
