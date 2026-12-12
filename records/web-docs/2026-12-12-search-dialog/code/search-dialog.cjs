const assert = require('node:assert/strict');
const { chromium } = require('playwright');

async function main() {
  const browser = await chromium.launch({ channel: 'chrome' });
  const page = await browser.newPage();
  const output = { browser: browser.version(), utc: new Date().toISOString() };
  try {
    for (const mode of ['native', 'explicit']) {
      await page.setContent(`
        <button id="open">Find</button>
        <dialog><input type="search"><a href="#section">Go</a></dialog>
        <div style="height:150vh"></div><h2 id="section">Section</h2>
        <div style="height:100vh"></div>
      `);
      await page.evaluate(explicit => {
        const dialog = document.querySelector('dialog');
        document.querySelector('#open').onclick = () => dialog.showModal();
        if (explicit) {
          dialog.onkeydown = event => {
            if (event.code === 'Escape' && !event.isComposing) {
              event.preventDefault();
              dialog.close();
            }
          };
          dialog.querySelector('a').onclick = () => dialog.close();
        }
      }, mode === 'explicit');
      await page.click('#open');
      await page.fill('input', 'example');
      await page.keyboard.press('Escape');
      output[mode] = await page.evaluate(() => ({
        open: document.querySelector('dialog').open,
        focusReturned: document.activeElement.id === 'open',
        inputCleared: !document.querySelector('input').value,
      }));
    }
    assert(output.native.open && output.native.inputCleared);
    assert(!output.explicit.open && output.explicit.focusReturned);
    await page.click('#open');
    await page.click('dialog a');
    await page.waitForFunction(() => location.hash === '#section' &&
      !document.querySelector('dialog').open && document.querySelector('h2').getBoundingClientRect().top < 2);
    output.anchorVisible = true;
    console.log(JSON.stringify(output, null, 2));
  } finally {
    await browser.close();
  }
}
main();
