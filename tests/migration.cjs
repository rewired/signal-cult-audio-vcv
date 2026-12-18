/* Run with Node 24 and Playwright. The page itself has no runtime dependencies. */
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const {pathToFileURL} = require('node:url');
const {zstdCompressSync, zstdDecompressSync} = require('node:zlib');
const {chromium} = require('playwright');

function entry(name, data) {
  const header = Buffer.alloc(512);
  header.write(name);
  header.write(data.length.toString(8).padStart(11, '0'), 124);
  header.fill(32, 148, 156);
  header[156] = 48;
  const sum = header.reduce((a, b) => a + b, 0);
  header.write(sum.toString(8).padStart(6, '0') + '\0 ', 148);
  return Buffer.concat([header, data, Buffer.alloc((512 - data.length % 512) % 512)]);
}
function archive(src) {
  return Buffer.concat([entry('patch.json', Buffer.from(src)),
    entry('modules/123/audio.bin', Buffer.alloc(300000, 42)), Buffer.alloc(1024)]);
}

(async () => {
  const browser = await chromium.launch({executablePath: process.env.BROWSER_EXE});
  try {
    const page = await browser.newPage({offline: true});
    await page.goto(pathToFileURL(path.resolve(__dirname, '../docs/Signal Cult Migration.html')).href);
    const preset = '{"plugin":"DriftLab","model":"Drift","id":911111111111111110,"data":{"plugin":"SignalCult","x":15.0}}';
    const patch = '{"modules":[' + preset + ',{"plugin":"SignalCult","model":"Monitor"}],"cables":[]}';
    const converted = patch.replace('DriftLab','SignalCultAudio').replace('SignalCult","model','SignalCultVideo","model');
    const inputs = [
      ['test.vcvm', Buffer.from(preset)], ['plain.vcv', Buffer.from(patch)],
      ['archive.vcv', zstdCompressSync(archive(patch))],
      ['unchanged.vcv', Buffer.from(converted)], ['bad.vcv', Buffer.from('bad')]
    ];
    await page.setInputFiles('#files', inputs.map(([name, buffer]) => ({name, buffer, mimeType:'application/octet-stream'})));
    await page.waitForFunction(() => !document.querySelector('#files').disabled);
    const links = page.locator('#results a');
    assert.equal(await links.count(), 3);
    for (let i=0; i<3; i++) {
      const [download] = await Promise.all([page.waitForEvent('download'), links.nth(i).click()]);
      const data = fs.readFileSync(await download.path());
      if (i===0) assert.equal(data.toString(), preset.replace('DriftLab','SignalCultAudio'));
      if (i===1) assert.equal(data.toString(), converted);
      if (i===2) assert.deepEqual(zstdDecompressSync(data), archive(converted));
    }
    console.log('Offline patch, preset, archive, unchanged and invalid file checks passed');
  } finally { await browser.close(); }
})().catch(error => { console.error(error); process.exitCode = 1; });
