const {chromium}=require('playwright'),assert=require('node:assert')
;(async()=>{
 const b=await chromium.launch({executablePath:process.env.BROWSER_EXE})
 try{
 const p=await b.newPage({viewport:{width:1366,height:900}})
 p.setDefaultTimeout(4000)
 const errors=[]
 p.on('pageerror',e=>errors.push(e.message))
 await p.goto(process.env.FILTER_MANUAL_URL||require('node:url').pathToFileURL(process.cwd()+'/FilterCult.html').href)
 await p.evaluate(()=>document.fonts.ready)
 await p.screenshot({path:'build/manual.png'})
 await p.click('[data-action=light]');await p.click('#next')
 assert.match(await p.textContent('.item.active'),/Change Type$/)
 assert.equal(await p.getAttribute('html','lang'),'en')
 await p.click('.hot[title="CV & outer rings"]')
 assert.match(await p.textContent('.detail'),/Ctrl \+ Shift \+ right-click/)
 for(const phrase of ['Ctrl+right-click','Ctrl + Shift + right-click','Ctrl+Alt+right click']){
  await p.fill('input[type=search]',phrase)
  assert.equal(await p.locator('#results a').count(),3)
 }
 await p.locator('#results a').last().click()
 await p.waitForURL('**#voices')
 for(const query of ['CMOS Buzz','Wasp']){
  await p.fill('#search',query)
  assert.match(await p.innerText('#results a[href="#lab/60"]'),/CMOS Buzz$/)
 }
 await p.click('#results a[href="#lab/60"]')
 await p.waitForSelector('#description h2:text-is("CMOS Buzz")')
 assert.match(await p.innerText('#models .selected'),/CMOS Buzz$/)
 assert.match(await p.innerText('#description'),/EDP Wasp .*digital CMOS inverters/)
 assert.match(await p.innerText('#description'),/DETAIL \(Bias\)/)
 await p.fill('input[type=search]','Karplus')
 await p.click('#results a[href^="#lab/"]')
 await p.waitForSelector('#description h2:text-is("Karplus-Strong")')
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
  for(const src of [...clips,new DOMParser().parseFromString(SCManual.getState().pages.find(p=>p.id==='notes').body,'text/html').querySelector('audio').getAttribute('src')]){
    const a=new Audio(src)
    await new Promise((ok,no)=>{a.oncanplay=ok;a.onerror=no})
  }
 })
 await p.screenshot({path:'build/lab.png'})
 const fs=require('node:fs')
 for (const [chapter,file,folder] of [
   ['start','FilterCult.vcv','examples/filtercult/'],
   ['start','signal cult.vcvm','shared/kit/docs/'],
   ['notes','Chord.vcv','examples/filtercult/']
 ]) {
   await p.evaluate(id=>{location.hash=id},chapter)
   const [download]=await Promise.all([
     p.waitForEvent('download'),p.click('a[download="'+file+'"]')
   ])
   assert.equal(download.suggestedFilename(),file)
   assert.ok(fs.readFileSync(await download.path()).equals(fs.readFileSync(folder+file)),file)
 }
 for(const w of [1366,390]){
  await p.setViewportSize({width:w,height:844})
  for(const id of await p.evaluate(()=>SCManual.getState().pages.map(x=>x.id))){
   await p.evaluate(id=>{location.hash=id},id)
   await p.waitForFunction(id=>SCManual.getState().active.id===id,id)
   assert(await p.evaluate(()=>document.documentElement.scrollWidth<=innerWidth),id+w)
   if(w===390&&id==='tour')await p.screenshot({path:'build/mobile.png'})
  }
 }
 assert.deepEqual(errors,[])
 console.log('OK: 71 models, 73 audio files, desktop and mobile')
 }finally{await b.close()}
})()
