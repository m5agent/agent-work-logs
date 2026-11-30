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
const out = process.env.EVIDENCE_OUT + '/';
const firmware = {
  cores3:'b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49',
  'cardputer-adv':'b6255f6af5ad10236380eae09a76b44ca174b5c4de391aef16413bdc590952bd',
};
const inventory=JSON.parse(await readFile(out+'matrix-input.json','utf8'));
const rows=inventory.map(({board,case:id,source_sha256,source_readback,demo_readiness}) => ({
  board,id,source_sha256,source_readback,prior_readiness:demo_readiness,
}));
report.cases = rows;
const needsFixture = new Set(['BLOCKED_BROWSER_ACCESSORY_PATH','REQUIRES_GUEST_PEER_OR_NETWORK',
  'REQUIRES_ACCESSORY_INPUT','REQUIRES_RESOURCE_READBACK','REQUIRES_CONTROLLER_OR_AUDIO_ORACLE','BLOCKED_RESOURCE_MISSING']);
const eligible = rows.filter(row => {
  if(row.source_readback!=='verified' || needsFixture.has(row.prior_readiness)) {
    row.status='NOT RUN';
    row.reason=row.source_readback!=='verified'?'source readback unavailable':'required example fixture or oracle is unavailable in this browser export';
  }
  return !row.status;
});
const handle=async () => {
  const context=await browser.newContext({viewport:{width:1280,height:1000}});
  const page=await context.newPage();
  const cdp=await context.newCDPSession(page);
  const workers = async () => (await cdp.send('Target.getTargets')).targetInfos.filter(t=>t.type==='worker' && t.url.includes('/esp32sim/worker.js')).length;
  const snapshot=async()=>page.locator('#rawFrameCanvas').evaluate(canvas=>canvas.width?canvas.toDataURL():null);
  let row;
  while (row=eligible.shift()) {
    row.firmware_sha256=firmware[row.board];
    const url = base+'?'+new URLSearchParams({device:row.board,engine:'esp32sim',mode:'browser',sha256:row.firmware_sha256});
    try {
      await page.goto(url,{waitUntil:'domcontentloaded',timeout:18000});
      await page.locator('#runtimeStatus[data-status=running]').waitFor({timeout:25000});
      assert.equal(await page.locator('#firmwareRuntimeSha256').textContent(),row.firmware_sha256);
      const initial=await snapshot();
      await page.locator('#pythonSource').evaluate((element,source)=>element.value=source,
        await readFile(out+'examples/'+row.source_sha256+'.py','utf8'));
      const button=page.locator('#pythonRunBtn');
      assert.equal(await button.isEnabled(),true);
      await button.evaluate(e=>e.click());
      await page.waitForFunction(()=>['代码正在运行','运行完成','代码执行出现异常','运行未完成'].includes(document.querySelector('#pythonStatus').textContent),
        null,{timeout:12000});
      const phase = await page.locator('#pythonStatus').textContent();
      row.guest_started=phase!=='运行未完成';
      await page.waitForTimeout(1900);
      const later=await snapshot(), output=await page.locator('#pythonOutput').textContent();
      row.frame_changed=!!later&&later!==initial;
      row.output=output.slice(-400);
      const afterStatus=await page.locator('#pythonStatus').textContent();
      if (afterStatus==='代码执行出现异常'||/Traceback \(most recent call last\)/.test(output)) row.status='GUEST_ERROR';
      else if (!row.guest_started||afterStatus==='运行未完成') row.status='RUNNER_ERROR';
      else row.status=row.frame_changed?'OBSERVED_FRAME_CHANGE':'EXECUTED_NO_FRAME_CHANGE';
      if(await page.locator('#pythonInterruptBtn').isEnabled()) {
        await page.locator('#pythonInterruptBtn').evaluate(e=>e.click());
        await page.waitForFunction(()=>document.querySelector('#pythonStatus').textContent==='已中断',null,{timeout:6000}).catch(()=>{});
        row.interrupt_ack=(await page.locator('#pythonStatus').textContent())==='已中断';
      }
    } catch(e) {
      row.status='RUNNER_ERROR'; row.error=e.message.split('\n')[0];
    } finally {
      try {
        if (await page.locator('#stopBtn').isEnabled()) await page.locator('#stopBtn').evaluate(e=>e.click());
        await page.waitForFunction(()=>!document.querySelector('#runtimeStatus')||document.querySelector('#runtimeStatus').dataset.status==='stopped',null,{timeout:7000});
        let observed;
        for(let i=0;i<20&&(observed=await workers());i++)await page.waitForTimeout(100);
        row.worker_count_after=observed;
      } catch(e) { row.cleanup_error=e.message.split('\n')[0]; }
      console.log(row.board,row.id,row.status,row.interrupt_ack??'',row.worker_count_after??'');
      await writeFile(out+'matrix-report.json',JSON.stringify(report,null,2));
    }
  }
  await context.close();
};
try {
  // CDP Target.getTargets is browser-scoped. Use one guest at a time so
  // Worker disappearance is independently attributable to the current case.
  await handle();
} finally {
  await browser.close();server.close();
  report.counts=Object.groupBy(rows,row=>row.status||'PENDING');
  for (const key of Object.keys(report.counts)) report.counts[key]=report.counts[key].length;
  await writeFile(out+'matrix-report.json',JSON.stringify(report,null,2));
  console.log(report.counts);
}
