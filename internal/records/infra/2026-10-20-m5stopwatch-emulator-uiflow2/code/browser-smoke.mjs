// Usage: node browser-smoke.mjs <url> <screenshot-path>
// Requires a compatible Playwright installation and Chromium executable.
import { chromium } from 'playwright';

const [url, screenshotPath] = process.argv.slice(2);
if (!url || !screenshotPath) throw new Error('url and screenshot path required');

const browser = await chromium.launch({ headless: true });
const page = await browser.newPage({ viewport: { width: 1300, height: 760 }, deviceScaleFactor: 2 });
const errors = [];
page.on('pageerror', error => errors.push(error.message));
await page.goto(url, { waitUntil: 'domcontentloaded' });
const started = Date.now();
await page.waitForFunction(() => (window.__frames || 0) >= 2, null, { timeout: 180000 });
const firstFramesS = (Date.now() - started) / 1000;
await page.waitForTimeout(3000);
const result = await page.evaluate(firstFramesS => ({
  first_frames_s: firstFramesS,
  status: document.getElementById('status')?.textContent,
  frames: window.__frames || 0,
  sha256: window.__fwSha || null,
  log: document.getElementById('log')?.textContent || ''
}), firstFramesS);
result.page_errors = errors;
await page.screenshot({ path: screenshotPath });
console.log(JSON.stringify(result, null, 2));
await browser.close();
