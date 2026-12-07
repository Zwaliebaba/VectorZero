// Renders the mockups that make.py wrote to PNG, at a device scale factor of 2:
//   node Design/Mockups/Overhaul/src/render.js
const { chromium } = require('playwright');
const fs = require('fs');
const path = require('path');

(async () => {
  const here = __dirname;
  const out = path.resolve(here, '..');
  const pages = fs.readFileSync(path.join(here, 'pages.txt'), 'utf8').trim().split('\n').map((line) => line.split(' '));
  const only = process.argv.slice(2);
  const browser = await chromium.launch();
  for (const [name, width, height] of pages) {
    if (only.length && !only.some((o) => name.includes(o))) continue;
    const page = await browser.newPage({ viewport: { width: Number(width), height: Number(height) }, deviceScaleFactor: 2 });
    await page.goto('file://' + path.join(here, name + '.html'));
    await page.waitForTimeout(150);
    await page.screenshot({ path: path.join(out, name + '.png') });
    await page.close();
  }
  await browser.close();
})();
