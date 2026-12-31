// Offline raster export. Pass a folder containing node_modules/puppeteer.
import {createRequire} from 'node:module';
import {readFile,writeFile} from 'node:fs/promises';
import {createHash} from 'node:crypto';
import {fileURLToPath} from 'node:url';
import path from 'node:path';
const here=path.join(path.dirname(fileURLToPath(import.meta.url)),'generated');
const manifest={renderer:'Puppeteer', node:process.version, sources:{}, render:{xiaoCanvas:'svg-declared', deviceScaleFactor:1.5, outputs:{}}, files:{}};
if(!process.argv[2]) throw new Error('Usage: node export-png.mjs <npm-tools-root>');
const require=createRequire(path.join(path.resolve(process.argv[2]),'package.json'));
const puppeteer=require('puppeteer');
manifest.puppeteer=require('puppeteer/package.json').version;
let previous={files:{}};
try { previous=JSON.parse(await readFile(path.join(here,'png-generation.json'),'utf8')); } catch {}
const sha256=bytes=>createHash('sha256').update(bytes).digest('hex');
for(const name of ['generate-plan.py','render-board.py','generate-xiao-addon.py','xiao-controller-addon.yml','export-png.mjs','../bench-harness.yml']) {
  const bytes=await readFile(path.resolve(here,'..',name));
  manifest.sources[name]=createHash('sha256').update(bytes).digest('hex');
}
const browser=await puppeteer.launch({headless:true});
manifest.browser=await browser.version();
try {
  const page=await browser.newPage();
  await page.setRequestInterception(true);
  page.on('request',req=>req.url().startsWith('data:')?req.continue():req.abort());
  for(const name of ['board-overview','board-ground-power','board-digital','board-sensor-button','xiao-controller-addon']) {
    const svg=await readFile(path.join(here,name+'.svg'),'utf8');
    const svgHash=sha256(Buffer.from(svg));
    const pngPath=path.join(here,name+'.png');
    let pngBytes;
    try { pngBytes=await readFile(pngPath); } catch {}
    const viewportMatches=name!=='xiao-controller-addon'
      || (previous.render?.xiaoCanvas==='svg-declared' && previous.render?.deviceScaleFactor===1.5);
    const unchanged=viewportMatches
      && previous.files[name+'.svg']===svgHash
      && pngBytes && previous.files[name+'.png']===sha256(pngBytes);
    if(!unchanged) {
      // Match the SVG's declared canvas so a taller or wider drawing is not
      // clipped by a stale, diagram-specific viewport size.
      const canvas=svg.match(/<svg\b[^>]*\bwidth="(\d+)"[^>]*\bheight="(\d+)"/);
      if(!canvas) throw new Error(`Cannot read SVG canvas dimensions: ${name}.svg`);
      await page.setViewport({width:Number(canvas[1]),height:Number(canvas[2]),deviceScaleFactor:1.5});
      await page.setContent('<html><body style="margin:0">'+svg+'</body></html>');
      await page.evaluate(()=>document.fonts.ready);
      await page.screenshot({path:pngPath});
      pngBytes=await readFile(pngPath);
      manifest.render.outputs[name+'.png']={renderer:'Puppeteer', puppeteer:manifest.puppeteer, browser:manifest.browser};
    } else {
      // Preserve the recorded renderer when an unchanged PNG was created by
      // another local Chromium tool; otherwise identify this export accurately.
      manifest.render.outputs[name+'.png']=previous.render?.outputs?.[name+'.png']
        || {renderer:'Puppeteer', puppeteer:manifest.puppeteer, browser:manifest.browser};
    }
    manifest.files[name+'.svg']=svgHash;
    manifest.files[name+'.png']=sha256(pngBytes);
    console.log(name+'.png'+(unchanged?' (unchanged)':''));
  }
  await writeFile(path.join(here,'png-generation.json'),JSON.stringify(manifest,null,2)+'\n');
} finally {await browser.close();}
