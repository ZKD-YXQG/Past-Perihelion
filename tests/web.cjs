const assert=require('node:assert/strict'),path=require('node:path');
const {pathToFileURL}=require('node:url');
const {chromium}=require(process.env.PLAYWRIGHT_CORE||'playwright-core');
(async()=>{const browser=await chromium.launch({executablePath:process.env.CHROME_BIN||undefined,headless:true});
try {
 async function run(hz) {
  const page=await browser.newPage({viewport:{width:960,height:640}}),errors=[],external=[];
  page.on('pageerror',e=>errors.push(e.stack));
  page.on('request',r=>{if(/^https?:/.test(r.url()))external.push(r.url())});
  await page.addInitScript(()=>{window.__frames=[];window.requestAnimationFrame=cb=>window.__frames.push(cb)});
  await page.goto(pathToFileURL(path.resolve(__dirname,'../web/index.html')).href);
  const tick=ts=>page.evaluate(t=>window.__frames.splice(0).forEach(cb=>cb(t)),ts);
  await tick(0);const start=await page.evaluate(()=>time);
  for(let i=1;i<=hz;i++)await tick(1000*i/hz);
  const end=await page.evaluate(()=>time);assert.ok(end>start);
  const click=id=>page.locator(id).evaluate(el=>el.click());
  await click('#btnPause');await tick(1020);assert.equal(await page.evaluate(()=>time),end);
  await click('#btnPause');await page.evaluate(()=>document.dispatchEvent(new Event('visibilitychange')));
  await tick(120000);assert.equal(await page.evaluate(()=>time),end);
  await page.locator('#speedSlider').evaluate(el=>{el.value='200';el.dispatchEvent(new Event('input'))});
  assert.equal(await page.locator('#speedVal').innerText(),'2.00x');await click('#btnReset');
  assert.equal(await page.locator('#speedSlider').inputValue(),'30'); const all=page.locator('#categoryFilters button').first(); await all.evaluate(el=>el.click()); assert.equal(await page.evaluate(()=>visibleCategories.size),0); await all.evaluate(el=>el.click()); assert.ok(await page.evaluate(()=>visibleCategories.size>0));assert.deepEqual(errors,[]);assert.deepEqual(external,[]);
  await page.close();return end-start;
 } const d=[];for(const hz of [30,60,120])d.push(await run(hz));
 assert.ok(d.every(x=>Math.abs(x-d[0])<1e-8));console.log('PASS 30/60/120 Hz:',d,'; pause/resume, background return, speed/reset, offline');
}finally{await browser.close()}})().catch(e=>{console.error(e);process.exitCode=1});
