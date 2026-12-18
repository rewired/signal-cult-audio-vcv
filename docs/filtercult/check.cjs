const {chromium}=require('playwright'),assert=require('node:assert')
;(async()=>{
 const b=await chromium.launch()
 try{
 const p=await b.newPage({viewport:{width:1366,height:900}})
 p.setDefaultTimeout(4000)
 const errors=[]
 p.on('pageerror',e=>errors.push(e.message))
 await p.goto(process.env.FILTER_MANUAL_URL||require('node:url').pathToFileURL(process.cwd()+'/FilterCult.html').href)
 await p.evaluate(()=>document.fonts.ready)
 await p.screenshot({path:'build/manual.png'})
 await p.click('#light');await p.click('#next')
 assert.equal(await p.textContent('#info h2'),'Change Type')
 assert.equal(await p.getAttribute('html','lang'),'en')
 await p.click('.hot[aria-label="CV & outer rings"]')
 assert.match(await p.textContent('#info'),/Ctrl \+ Shift \+ right-click/)
 for(const phrase of ['Ctrl+right-click','Ctrl + Shift + right-click','Ctrl+Alt+right click']){
  await p.fill('input[type=search]',phrase)
  assert.equal(await p.locator('.results button').count(),3)
 }
 await p.locator('.results button').last().click()
 await p.waitForSelector('#voices:visible')
 await p.fill('input[type=search]','Karplus')
 await p.click('.results button')
 assert.equal(await p.textContent('#description h2'),'Karplus-Strong')
 await p.click('#dry');await p.click('#wet')
 await p.evaluate(async()=>{
  for(let i=0;i<71;i++){
    choose(i)
    const trace=document.querySelector('#trace')
    if(!document.querySelector('#models .selected')||!trace.parentNode.getAttribute('aria-label').includes(document.querySelector('#description h2').textContent))throw Error(i)
    if(trace.getAttribute('d').split(' L').length!==411||trace.getBBox().width!==410||trace.getBBox().y<4||trace.getBBox().y+trace.getBBox().height>136)throw Error('curve '+i)
  }
  choose(7)
  const lp=document.querySelector('#trace').getAttribute('d')
  document.querySelector('#dry').click()
  if(lp!==document.querySelector('#trace').getAttribute('d'))throw Error('dry')
  document.querySelector('#forward').click()
  if(lp===document.querySelector('#trace').getAttribute('d'))throw Error('next')
  choose(7)
  for(const src of [...clips,document.querySelector('#notes audio').src]){
    const a=new Audio(src)
    await new Promise((ok,no)=>{a.oncanplay=ok;a.onerror=no})
  }
 })
 await p.screenshot({path:'build/lab.png'})
 for(const w of [1366,390]){
  await p.setViewportSize({width:w,height:844})
  for(const id of await p.locator('section').evaluateAll(xs=>xs.map(x=>x.id))){
   await p.evaluate(id=>{location.hash=id;route()},id)
   assert(await p.evaluate(()=>document.documentElement.scrollWidth<=innerWidth),id+w)
   if(w===390&&id==='tour')await p.screenshot({path:'build/mobile.png'})
  }
 }
 assert.deepEqual(errors,[])
 console.log('OK: 71 models, 73 audio files, desktop and mobile')
 }finally{await b.close()}
})()
