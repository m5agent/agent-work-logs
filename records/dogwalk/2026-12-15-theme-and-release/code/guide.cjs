const { chromium }=require('playwright');
const assert=require('node:assert/strict');
const fs=require('node:fs');
const path=require('node:path');
const {pathToFileURL}=require('node:url');
(async()=>{
 const target=process.argv[2];
 const url=target.startsWith('https://')?target:pathToFileURL(path.resolve(target,'docs')).href+'/';
 const browser=await chromium.launch({executablePath:process.env.CHROME||'/Applications/Google Chrome.app/Contents/MacOS/Google Chrome',headless:true});
 const samples=new Set;
 try{
 for(const width of [320,390,710,1280]){
   const page=await browser.newPage({viewport:{width,height:900},permissions:['clipboard-read','clipboard-write']});
   page.setDefaultTimeout(6000);
   const faults=[];
   page.on('pageerror',e=>faults.push(e.message));
   await page.goto(url+'index.html');
   const check=async()=>assert.equal(await page.evaluate(()=>document.documentElement.scrollWidth),width,page.url());
   await check();
   await page.locator('nav a[href="theme.html"]').click();
   await page.waitForSelector('#agent');
   await page.waitForLoadState('load');
   await page.waitForFunction(()=>document.styleSheets.length === 2 && document.querySelector('#contrast').textContent.length > 0);
   await check();
   for(const snippet of await page.locator('[data-example]').allTextContents()) samples.add(JSON.stringify(JSON.parse(snippet)));
   async function copy(id){
      const expected=await page.locator('#'+id).textContent();
      await page.locator('button[data-copy="'+id+'"]').click();
      const pasted=await page.evaluate(()=>navigator.clipboard.readText());
      assert.equal(pasted,expected);
      samples.add(JSON.stringify(JSON.parse(pasted)));
   }
   for(const name of ['mint','sakura','night']){
      await page.locator('button[data-preset="'+name+'"]').click();
      await copy('palette-json');
      assert.equal(await page.locator('#contrast').getAttribute('data-warning'),'false');
   }
   await page.locator('#text').fill('#070b14');
   assert.equal(await page.locator('#contrast').getAttribute('data-warning'),'true');
   await page.locator('#text').fill('#fafafa');
   await copy('palette-json');
   await copy('dual'); await copy('advanced');
   await check();
   assert.deepEqual(faults,[]);
   console.log('Chrome '+width+'px: home -> guide, presets 3/3, custom colors, low contrast warning, clipboard round trips, overflow 0');
   if(process.argv[4] && (width===390||width===1280)){
     await page.locator('button[data-preset="mint"]').click();
     await page.evaluate(()=>window.scrollTo(0,0));
     await page.waitForTimeout(850);
     await page.screenshot({path:path.join(process.argv[4],'guide-'+width+'.png')});
   }
   await page.close();
 }
 fs.writeFileSync(process.argv[3], Array.from(samples).join('\n')+'\n');
 console.log('Unique JSON samples '+samples.size);
 }finally{await browser.close();}
})().catch(e=>{console.error(e);process.exitCode=1})
