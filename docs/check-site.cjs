// Exercise the Pages build at its project subpath with no external requests.
const { chromium } = require('playwright')
const assert = require('node:assert/strict')
const path = require('node:path')
const fs = require('node:fs')
const root = path.resolve('_site')
const base = 'https://rewired.github.io/signal-cult-audio-vcv/'
const version = require('../plugin.json').internalVersion
;(async () => {
 const browser = await chromium.launch({executablePath:process.env.BROWSER_EXE})
 try {
  const page = await browser.newPage()
  const errors = []
  page.on('pageerror', e => errors.push(e.message))
  page.setDefaultTimeout(5000)
  await page.route('**/*', route => {
   const url = route.request().url()
   if (!url.startsWith(base)) return route.abort()
   const name = decodeURIComponent(url.slice(base.length))
   const file = path.resolve(root, !name || name.endsWith('/') ? name+'index.html' : name)
   if (!file.startsWith(root+path.sep) || !fs.existsSync(file)) {
    errors.push(name)
    return route.abort()
   }
   return route.fulfill({path:file})
  })
  for (const width of [1440,390]) {
   await page.setViewportSize({width,height:960})
   await page.goto(base)
   await page.evaluate(async () => {
    await document.fonts.ready
    await Promise.all([...document.images].map(img=>img.decode()))
   })
   for (const image of await page.locator('.panel img').all()) {
    assert(await image.evaluate(img=>{
     const frame=img.parentElement.getBoundingClientRect(), box=img.getBoundingClientRect()
     return frame.width>0 && frame.height>0 && box.left<=frame.left+1 && box.right>=frame.right-1 &&
       box.top<=frame.top+1 && box.bottom>=frame.bottom-1
    }), 'Incomplete panel crop at '+width)
   }
   assert.equal(await page.locator('article').count(),2)
   assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth))
   assert((await page.locator('nav a').last().getAttribute('href')).endsWith('/v'+version))
   await page.screenshot({path:'build/home-'+width+'.png',fullPage:true})
   await page.click('a[href="plate/"]')
   await page.waitForSelector('article .figure img')
   await page.click('header a[href="../"]')
   await page.waitForURL(base)
   for (const [module,chapter] of [['drift','all'],['filtercult','tour']]) {
    await page.click('.panel[href^="'+module+'/"]')
    await page.waitForURL(base+module+'/#'+chapter)
    await page.waitForSelector('article .hot')
    await page.click('header a[href="../"]')
    await page.waitForURL(base)
   }
  }
  for(const width of [390,1440]){
   await page.setViewportSize({width,height:960})
   await page.goto(base+'drift/#all/5')
   await page.waitForSelector('.guide h2')
   assert.equal(await page.innerText('.guide h2'),'Direction')
   const roll=page.locator('article .item').filter({hasText:'ROLL'})
   await roll.click()
   assert.equal(await page.innerText('.guide h2'),'ROLL')
   assert.match(await page.innerText('.guide'),/selected track/)
   const hash=new URL(page.url()).hash
   assert.equal(hash,'#all/92')
   await page.click('article .hotspot[data-value="18"]')
   assert.equal(await page.innerText('.guide h2'),'ALL')
   await page.goto(base+'drift/'+hash)
   await page.waitForSelector('article .hot.active[title="ROLL"]')
   await page.waitForFunction(()=>{
    const target=document.querySelector('article .hot.active').getBoundingClientRect()
    const plate=document.querySelector('article .plate').getBoundingClientRect()
    return target.left>=plate.left && target.right<=plate.right && target.top>=0 && target.bottom<=innerHeight
   })
  }
  // Drift rounds the signed CV delta before adding it, including negative ties.
  await page.goto(base+'drift/#cv')
  await page.waitForSelector('article .controls input')
  for (const [voltage, expected] of [[-1,34],[1,36],[-10,30]]) {
   await page.locator('article .controls input').evaluateAll((fields, v)=>{
    fields[0].value=35
    fields[1].value=5
    fields[2].value=v
    fields[2].dispatchEvent(new Event('input'))
   },voltage)
   assert.equal(await page.locator('article #dot').evaluate(dot=>dot.style.left),expected+'%')
  }
  // The page can fit the viewport even when a short label wraps letter by letter.
  await page.goto(base+'drift/#lab')
  await page.waitForSelector('#trackSize')
  await page.evaluate(()=>document.fonts.ready)
  for(const width of [320,390,761,1051,1440]){
   await page.setViewportSize({width,height:960})
   const issues=await page.evaluate(()=>{
    const problems=[]
    for(const selector of ['.lab a[href="#form"]','#trackSize','#role','#span','#reply']){
     const el=document.querySelector(selector)
     const label=el.closest('label') || el
     const range=document.createRange()
     range.selectNodeContents(label.firstChild)
     const text=range.getBoundingClientRect()
     const field=el.getBoundingClientRect()
     if(range.getClientRects().length!==1 || label.scrollWidth>label.clientWidth+1 ||
        (el!==label && text.right>field.left+1 && text.bottom>field.top+1)) problems.push(selector)
    }
    if(document.documentElement.scrollWidth>innerWidth) problems.push('horizontal overflow')
    return problems
   })
   assert.deepEqual(issues,[], 'Melody Lab at '+width+'px: '+issues.join(', '))
  }
  for(const hash of ['all','lab','edit/phrase','mercy/leading']){
   await page.goto(base+'#'+hash)
   await page.waitForURL(base+'drift/#'+hash)
   await page.waitForSelector('article h1')
  }
  assert.deepEqual(errors,[])
  console.log('Site links, screenshots, layouts and legacy bookmarks passed')
 } finally {await browser.close()}
})()
