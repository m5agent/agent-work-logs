import assert from 'node:assert/strict';
import {readFile} from 'node:fs/promises';
import {pathToFileURL} from 'node:url';

const {chromium} = await import(pathToFileURL(process.env.OBS_CHECK_PLAYWRIGHT));
const [origin, controlPath, adminPath, sessionId, bootMarker] = process.argv.slice(2);
const [control, admin] = await Promise.all([controlPath, adminPath].map(async file => (await readFile(file, 'utf8')).trim()));
const browser = await chromium.launch({
  executablePath: process.env.PLAYWRIGHT_CHROMIUM_EXECUTABLE || '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome',
  headless: true, args: ['--disable-gpu'],
});
try {
  const context = await browser.newContext({viewport: {width: 1280, height: 900}});
  await context.addInitScript(value => sessionStorage.setItem('m5-service-token', value), control);
  const page = await context.newPage();
  const errors = [], requests = [];
  page.on('pageerror', error => errors.push(error.name));
  page.on('response', response => {
    const request = response.request(), url = new URL(request.url());
    if (url.origin === origin && url.pathname.startsWith('/api/v1/')) {
      const auth = request.headers().authorization;
      requests.push({
        path: url.pathname, status: response.status(), method: request.method(),
        role: auth === `Bearer ${admin}` ? 'admin' : auth === `Bearer ${control}` ? 'control' : auth ? 'other' : 'none',
      });
    }
  });
  assert.equal((await page.goto(origin + '/observatory', {waitUntil: 'domcontentloaded'})).status(), 200);
  const form = page.locator('#observatoryAuth');
  await form.waitFor({state: 'visible', timeout: 15000});
  await form.locator('input').fill(admin);
  await form.locator('button').click();
  await form.waitFor({state: 'hidden', timeout: 15000});
  await page.waitForFunction(({sessionId, bootMarker}) => {
    const probe = globalThis.__observatoryProbe;
    return probe?.store.connected && probe.selectedSessionId === sessionId
      && document.querySelector('#detailSerial').textContent.includes(bootMarker);
  }, {sessionId, bootMarker}, {timeout: 20000});
  await page.reload({waitUntil: 'domcontentloaded'});
  await page.waitForFunction(() => globalThis.__observatoryProbe?.store.connected, {}, {timeout: 15000});
  assert.equal(await form.isVisible(), false);
  assert.deepEqual(errors, []);
  assert.ok(requests.some(r => r.path === '/api/v1/observatory/snapshot' && r.role === 'none' && r.status === 401));
  assert.ok(requests.filter(r => r.path === '/api/v1/observatory/snapshot' && r.role === 'admin' && r.status === 200).length >= 2);
  assert.ok(requests.some(r => r.path === '/api/v1/observatory/events' && r.role === 'admin' && r.status === 200));
  assert.ok(requests.some(r => r.path.endsWith('/serial') && r.role === 'admin' && r.status === 200));
  assert.ok(requests.some(r => r.path === '/api/v1/devices' && r.role === 'control' && r.status === 200));
  assert.ok(requests.every(r => r.method === 'GET'));
  console.log(JSON.stringify({status: 'PASS', browser: browser.version(), auth_before: 401, snapshot_after: 200,
    events: 200, live_serial_marker: bootMarker, reload: 'PASS', api_requests: 'GET only'}));
} finally {
  await browser.close();
}
