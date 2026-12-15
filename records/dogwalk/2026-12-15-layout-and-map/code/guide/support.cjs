const {chromium}=require('playwright');
const assert=require('node:assert/strict');
const {pathToFileURL}=require('node:url');
const path=require('node:path'),fs=require('node:fs');
(async()=>{
 const root=path.resolve(process.argv[2],'docs');
 const browser=await chromium.launch({executablePath:process.env.CHROME||'/Applications/Google Chrome.app/Contents/MacOS/Google Chrome',headless:true});
 try {
  for(const width of [320,390,1280]){
   const page=await browser.newPage({viewport:{width,height:844}});
   await page.goto(pathToFileURL(path.join(root,'support.html')).href);
   page.setDefaultTimeout(4000);
   for(const summary of await page.locator('details summary').all()) {
    if(!(await summary.evaluate(s=>s.parentElement.open)))await summary.click();
   }
   assert.equal(await page.locator('details[open]').count(),7);
   assert.equal(await page.locator('details a[href="theme.html"]').count(),1);
   assert.match(await page.innerText('main'),/未加密/);
   assert.equal(await page.evaluate(()=>document.documentElement.scrollWidth),width,'support width');
   await page.locator('nav a[href="privacy.html"]').click();
   const privacy=await page.innerText('main');
   for(const token of ['散步日记分享','底图','附近','天气提示默认开启','备份排除标记','未加密','活动能量','精确坐标']) {
    assert.ok(privacy.includes(token)&&fs.readFileSync(path.join(root,'privacy-policy.md'),'utf8').includes(token));
   }
   assert.equal(await page.locator('main h2').count(),10);
   assert.equal(await page.evaluate(()=>document.documentElement.scrollWidth),width,'privacy width');
   await page.locator('nav a[href="support.html"]').click();
   if(fs.existsSync(path.join(root,'theme.html'))){
    await page.locator('details').nth(3).locator('summary').click();
    await page.locator('details a[href="theme.html"]').click();
    assert.ok((await page.innerText('main')).includes('JSON'));
   }
   console.log('BROWSER width='+width+' supportFAQs=7 privacySections=10 guideOpened='+page.url().endsWith('theme.html')+' overflow=false');
   await page.close();
  }
 } finally { await browser.close(); }
})().catch(error=>{console.error(error);process.exit(1);});
