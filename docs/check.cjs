const {chromium}=require('playwright'),assert=require('node:assert/strict'),path=require('node:path');
const url=process.env.MANUAL_URL||require('node:url').pathToFileURL(path.resolve('Drift.html')).href;
(async()=>{
const browser=await chromium.launch({executablePath:process.env.BROWSER_EXE,headless:true,args:['--disable-background-networking']});
try {
 const p=await browser.newPage({viewport:{width:1440,height:940},acceptDownloads:true}); p.setDefaultTimeout(15000);
 const errors=[];p.on('pageerror',e=>{errors.push(e.message);console.log(e.message)});p.on('request',r=>{if(/^https?:/.test(r.url())&&!r.url().startsWith(new URL('../',url).href))errors.push(r.url())});
 const go=async(key)=>{await p.goto(url+'#'+key);await p.waitForFunction(k=>pages[page]===k.split('/')[0],key);await p.waitForTimeout(100)};
 p.on('response',r=>{if(r.status()>=400)errors.push([r.status(),r.url().slice(0,150)])});
 await p.goto(url);await p.evaluate(()=>document.fonts.ready);
 assert.equal(await p.locator('html').getAttribute('lang'),'en');
 assert.equal(await p.evaluate(()=>titles[7]),'Melody lab');
 const captures=await p.evaluate(async()=>{
  const images=['dark','light'].flatMap(theme=>pages.slice(0,6).map(id=>SC_MANUAL_ASSETS[id+'-'+theme]));
  const results=[];
  for(const [i,src] of images.entries()){
   const img=new Image();img.src=src;await img.decode();
   const c=document.createElement('canvas').getContext('2d');
   c.canvas.width=img.width;c.canvas.height=img.height;c.drawImage(img,0,0);
   const active=[];
   for(let tab=0;tab<6;tab++){
    const [r,g]=c.getImageData(652+50*tab,702,1,1).data;
    if(g-r>100)active.push(tab);
   }
   results.push(active);
  }
  return results;
 });
 assert.deepEqual(captures,Array.from({length:12},(_,i)=>[i%6]));
 await p.screenshot({path:'build/book.png'});
 for(let page of ['all','edit','play','bank','key','form']){
  await go(page);
  await p.click('#next');await p.click('#prev');await p.click('[data-action=light]');
  await p.click('[data-action=pins]');await p.click('[data-action=pins]');
  await p.click('[data-action=zoom]');await p.click('#scale');await p.click('#dismiss');
  assert(await p.locator('article .figure img').evaluate(i=>i.naturalWidth===1250));
  const n=await p.locator('.pin').count();console.log(page,n);
  for(const size of [1440,390]){
   await p.setViewportSize({width:size,height:940});
   for(const zoomed of [false,true]){
    const misses=await p.evaluate(async zoomed=>{
     const board=document.querySelector('article .figure'),v=board.parentElement;
     const rollId=SCManual.getState().pages.find(p=>p.id==='all').pointIds[4];
     await board.querySelector('img').decode();
     board.style.width=zoomed?'960px':'750px';
     v.scrollIntoView({block:'center'});
     const errors=[];
     function at(x,y,id){
      let r=board.querySelector('.panel-area').getBoundingClientRect();
      v.scrollLeft=x*r.width/750-v.clientWidth/2;
      r=board.querySelector('.panel-area').getBoundingClientRect();
      const hit=document.elementFromPoint(r.left+x*r.width/750,r.top+y*r.height/380)?.closest('.hot,.hotspot');
      if(!hit||Number(hit.dataset.value??SCManual.getState().active.pointIds[hit.dataset.index])!==id)errors.push([x,y,id,hit?.title]);
     }
     // Probe absolute panel positions independently of button geometry.
     for(const [x,y,id] of [[36,15,82],[187,15,17],[238,15,17],[289,15,17],[340,15,83],[412,15,18],[520,71,rollId],[466,72,3],[470,26,79],[514,26,80],[560,17,67],[51,198,59],[107,368,22],[360,368,23]])at(x,y,id);
     for(let i=0;i<8;i++){
      const y=66+38*i;
      at(91,y,68+i);at(122,y,7+i);at(122,y-13,25);
      for(const [j,id] of [20,76,21,77,78].entries())at(595+32*j,y,id);
     }
     for(const button of board.querySelectorAll('.hot,.hotspot')){
      let r=board.querySelector('.panel-area').getBoundingClientRect(),box=button.getBoundingClientRect();
      v.scrollLeft+=box.left+box.width/2-v.getBoundingClientRect().left-v.clientWidth/2;
      box=button.getBoundingClientRect();
      const hit=document.elementFromPoint(box.left+box.width/2,box.top+box.height*(Number(button.dataset.value??SCManual.getState().active.pointIds[button.dataset.index])===25?.1:.5))?.closest('.hot,.hotspot');
      if(hit!==button)errors.push([button.title,hit?.title]);
     }
     v.scrollLeft=0;
     board.style.width='';
     return errors;
    },zoomed);
    assert.deepEqual(misses,[],page+' / '+size+' / '+zoomed+' '+JSON.stringify(misses));
   }
  }
  await p.setViewportSize({width:1440,height:940});
  await p.evaluate(()=>document.querySelectorAll('.hotspot[data-action=control],article .hot').forEach(x=>x.click()));
 }
 for(const query of ['chord progression','motif reply','chain','hmnz','humanize','cyc chance','cycle chance','mutate','mutation','chance','follow','variation','degrees','rotate','length','direction','morph','ratchet','swing','velocity','spread','octave jump','phase shift','zigzag','rebound','clusters','scatter','return']){
  await p.fill('#search',query);
  assert(await p.locator('#results a').count()>0,query);
 }
 await p.fill('#search','motif reply');await p.locator('#results a').first().click();
 await p.waitForURL('**#form/58');
 const formDownload=p.waitForEvent('download');await p.locator('.try button').first().click();
 assert.equal((await formDownload).suggestedFilename(),'Drift - Call and Response.vcv');
 await p.getByRole('button',{name:/Try FORM in the lab/}).click();await p.waitForURL('**#lab');await p.waitForSelector('#listen');
 await p.fill('#search','morph');await p.locator('#results a').first().click();await p.waitForSelector('.guide');
 await go('lab');await p.click('#listen');await p.waitForTimeout(330);assert(await p.evaluate(()=>seq>=2));await p.click('#listen');
 await p.locator('.step').nth(3).click();await p.click('#roll');
 await p.screenshot({path:'build/lab.png'});
 let d=p.waitForEvent('download');await p.click('#save');await (await d).saveAs('build/export.vcv');
 const raw=require('fs').readFileSync('build/export.vcv','utf8');
 assert.doesNotMatch(raw,/"(?:width|size|opacity)"\s*:\s*\d+(?=\s*[,}])/);
 const saved=JSON.parse(raw).modules[0];
 assert.equal(saved.data.scenes.length,8);assert(saved.data.scenes.every(s=>s.length===1322));
 assert(saved.data.scenes[0][39]);assert.equal(saved.data.scenes[0][8],+await p.inputValue('#lab-seed'));
 assert.equal(saved.params.find(x=>x.id===0).value,0);
 assert.equal(saved.params.find(x=>x.id===308).value,1);
 await p.selectOption('#span','3');assert.equal(await p.locator('.step').count(),32);
 await p.selectOption('#reply','4');await p.selectOption('#role','3');
 await p.click('#bass');await p.click('#mute');assert.equal(await p.innerText('#mute'),'Unmute');
 await p.click('#lead');assert.equal(await p.inputValue('#role'),'3');assert.equal(await p.inputValue('#reply'),'4');
 await p.selectOption('#scene','2');assert.equal(await p.innerText('#chain'),'Chain off');
 await p.click('#chain');assert.equal(await p.innerText('#chord'),'C');
 await p.selectOption('[aria-label="Part 1 Bars"]','1');
 await p.locator('#lab-bpm').fill('200');
 await p.click('#listen');await p.waitForFunction(()=>document.querySelector('#chord').textContent==='Am');
 assert.equal(await p.innerText('#tones'),'A · C · E');
 await p.click('#restart');assert.equal(await p.innerText('#chord'),'C');
 await p.click('#listen');await p.click('#loop');
 for(let i=2;i<=4;i++)for(let field of ['Scene','Degree'])await p.selectOption('[aria-label="Part '+i+' '+field+'"]','0');
 await p.click('#listen');await p.waitForFunction(()=>document.querySelector('#chain').textContent==='Chain off');
 await p.click('#listen');
 await go('patch');
 for(const width of [1800,1440,1080,390]){
  await p.setViewportSize({width,height:940});
  const visible=await p.locator('.patchbox img').evaluate(async img=>{
   await img.decode();
   const box=img.parentElement.getBoundingClientRect(),r=img.getBoundingClientRect();
   return img.naturalWidth===1250 && r.top+r.height*430/img.naturalHeight<=box.bottom+1 && r.top+r.height*240/img.naturalHeight>=box.top-2;
  });
  assert(visible,'First patch must show both rows at '+width);
  const cards=await p.locator('.patches .card').evaluateAll(nodes=>nodes.map(el=>{
   const {x,y,width,height}=el.getBoundingClientRect();
   return {x,y,width,height,player:el.querySelector('audio').getBoundingClientRect().top};
  }));
  assert.equal(cards.length,4);
  if(width>680){
   assert.equal(cards[0].x,cards[2].x);assert.equal(cards[1].x,cards[3].x);
   assert(cards[1].x>cards[0].x && cards[2].y>cards[0].y);
   for(const j of [0,2])assert.equal(cards[j].player,cards[j+1].player);
   assert(cards.every(c=>c.width===cards[0].width && c.height===cards[0].height));
  }else assert(cards.every((c,j)=>c.x===cards[0].x && (!j||c.y>cards[j-1].y)));
  const offsets=await p.locator('.patches .card').evaluateAll(cards=>cards.map(card=>card.getBoundingClientRect().bottom-card.querySelector('button').getBoundingClientRect().bottom));
  assert(Math.max(...offsets)-Math.min(...offsets)<2);
 }
 await p.setViewportSize({width:1440,height:940});
 for(let i=0;i<4;i++){let d=p.waitForEvent('download');await p.locator('.card button').nth(i).click();assert.equal((await d).suggestedFilename(),['Drift - Four Scenes.vcv','Drift - Stereo Canon.vcv','Drift - Call and Response.vcv','Drift - Black Vespers.vcv'][i])}
 const demos=['scenes','canon','response'];
 for(const [i,key] of demos.entries()){
  await go('patch');
  await p.click('#mix'+i+' a[href="#'+key+'"]');
  await p.waitForSelector('#preview audio');
  assert.equal(await p.locator('.voice').count(),7);
  const duration=[40,48,38.4][i];
  await p.locator('audio').evaluate(a=>{a.muted=true});
  await p.click('#preview input');
  for(let j=0;j<8;j++){
   await p.locator('.parts button').nth(j).click();
   await p.waitForFunction(([t,d])=>{const a=document.querySelector('audio');return a.loop && !a.paused && Math.abs(a.duration-d)<.01 && a.currentTime>t && a.currentTime<t+2},[j*duration/8,duration]);
  }
  for(const [selector,ext] of [['button','vcv'],['a','flac']]){
   const event=p.waitForEvent('download');await p.click('#preview '+selector);
   const file=await event,fs=require('node:fs');
   assert.equal(file.suggestedFilename(),'Drift - '+['Four Scenes','Stereo Canon','Call and Response'][i]+'.'+ext);
   const got=fs.readFileSync(await file.path()),original=fs.readFileSync(path.join(file.suggestedFilename().endsWith('.vcv')?'examples':'docs/drift/media',file.suggestedFilename()));
   if(ext==='vcv')assert.deepEqual(JSON.parse(got),JSON.parse(original));
   else assert(got.equals(original));
  }
  await p.screenshot({path:'build/'+key+'-guide.png'});
 }
 await go('patch');
 await p.screenshot({path:'build/album.png',fullPage:true});
 await p.click('#mix3 a[href="#vespers"]');
 await p.waitForSelector('.parts button');
 assert.equal(await p.locator('.voice').count(),6);
 assert.equal(await p.locator('.score span').count(),184);
 await p.locator('audio').evaluate(a=>{a.muted=true});
 await p.click('#listen input');
 for(let i of [0,4,7]){
  await p.locator('.parts button').nth(i).click();
  await p.waitForFunction(t=>{const a=document.querySelector('audio');return a.loop && !a.paused && a.duration===60 && a.currentTime>t && a.currentTime<t+2},i*7.5);
 }
 await p.screenshot({path:'build/vespers.png'});
 for(const [selector,ext] of [['button','vcv'],['a','flac']]){
  const event=p.waitForEvent('download');await p.click('#listen '+selector);
  const file=await event,fs=require('node:fs');
  assert.equal(file.suggestedFilename(),'Drift - Black Vespers.'+ext);
  const got=fs.readFileSync(await file.path()),original=fs.readFileSync(path.join(file.suggestedFilename().endsWith('.vcv')?'examples':'docs/drift/media',file.suggestedFilename()));
  if(ext==='vcv')assert.deepEqual(JSON.parse(got),JSON.parse(original));
  else assert(got.equals(original));
 }
 await go('patch');
 for(const width of [1440,390]){
  await p.setViewportSize({width,height:900});
  const relay=p.locator('.fullSong[href="#relay"]'),mercy=p.locator('.fullSong[href="#mercy"]');
  const box=await relay.boundingBox(),next=await mercy.boundingBox();
  assert(box.width===next.width&&box.x===next.x&&box.y+box.height<next.y);
  await relay.screenshot({path:'build/relay-card-'+width+'.png'});
 }
 await p.setViewportSize({width:1440,height:940});
 await go('vespers');await p.click('.fullSong');
 await p.waitForSelector('#songGrid');
 await p.locator('audio').evaluate(a=>{a.muted=true});
 for(let i=0;i<8;i++){
  await p.locator('.songParts button').nth(i).click();
  await p.waitForFunction(t=>{const a=document.querySelector('audio');return !a.paused && a.duration===240 && a.currentTime>t && a.currentTime<t+2},30*i);
  await p.evaluate(()=>document.querySelector('audio').pause());
  assert.equal(await p.innerText('#songBar'),'Bar '+(8*i+1)+' / 64');
 }

 await p.click('#barNext');assert.equal(await p.innerText('#songBar'),'Bar 58 / 64');
 await p.click('#barBack');assert.equal(await p.locator('#songGrid .now').count(),7);
 await p.screenshot({path:'build/song-guide.png'});
 for(const sel of ['#songPatch','#songAudio','a[download$=".mid"]']){
  const event=p.waitForEvent('download',{timeout:15000});await p.click(sel);
  const file=await event,fs=require('node:fs');
  const got=fs.readFileSync(await file.path()),original=fs.readFileSync(path.join(file.suggestedFilename().endsWith('.vcv')?'examples':'docs/drift/media',file.suggestedFilename()));
  if(sel==='#songPatch')assert.deepEqual(JSON.parse(got),JSON.parse(original));
  else assert(got.equals(original));
 }
 await go('patch');await p.click('a.fullSong[href="#druckkammer"]');
 await p.waitForSelector('#techGrid');await p.evaluate(()=>document.querySelector('audio').muted=true);
 for(let i=0;i<8;i++){
  await p.locator('.songParts button').nth(i).click();
  await p.waitForFunction(t=>{const a=document.querySelector('audio');return !a.paused && Math.abs(a.duration-236.3077)<.01 && a.currentTime>t && a.currentTime<t+1},i*3840/130);
  await p.evaluate(()=>document.querySelector('audio').pause());
  assert.equal(await p.innerText('#techBar'),'Bar '+(16*i+1)+' / 128');
 }
 await p.click('#techRepeat');
 await p.waitForFunction(()=>{const a=document.querySelector('audio');return a.loop && !a.paused && Math.abs(a.duration-29.53846)<.01});
 await p.evaluate(()=>document.querySelector('audio').pause());
 assert.equal(await p.innerText('#techBar'),'Bar 81 / 128');
 assert.equal(await p.locator('#techGrid .now').count(),8);
 await p.click('#techNext');assert.equal(await p.innerText('#techBar'),'Bar 82 / 128');
 await p.click('#techPrev');await p.selectOption('#techMode',{index:1});
 assert((await p.innerText('#techGrid')).includes('Acid'));
 await p.screenshot({path:'build/tech-guide.png'});
 await p.click('#techRepeat');
 await p.waitForFunction(()=>{const a=document.querySelector('audio');return !a.loop && a.currentTime>147 && a.currentTime<150});
 await p.evaluate(()=>document.querySelector('audio').pause());
 for(const sel of ['#techPatch','#techFull','#techCut']){
  const event=p.waitForEvent('download',{timeout:15000});await p.click(sel);
  const file=await event,fs=require('node:fs');
  const got=fs.readFileSync(await file.path()),original=fs.readFileSync(path.join(file.suggestedFilename().endsWith('.vcv')?'examples':'docs/drift/media',file.suggestedFilename()));
  if(sel==='#techPatch')assert.deepEqual(JSON.parse(got),JSON.parse(original));
  else assert(got.equals(original));
 }
 await go('patch');await p.click('a.fullSong[href="#mercy"]');
 await p.click('#mcParts button:nth-child(2)');await p.click('#mcChords button:nth-child(3)');
 await p.waitForFunction(()=>document.querySelector('#mcBar').textContent.includes('Bar 11 ')&&document.querySelector('#mcNotes').textContent.includes('Bass A1')&&!document.querySelector('audio').paused);
 await p.click('#mcA');await p.click('#mcF');
 assert(await p.evaluate(()=>document.querySelector('audio').paused&&ctx.state!=='closed'));
 await p.screenshot({path:'build/mercy-guide.png'});
 for(let i=0;i<3;i++){
  await p.locator('#timingPlay button').nth(i).click();
  await p.waitForSelector('#timingGrid .selected');
  const chords=await p.locator('#timingGrid button').evaluateAll(bs=>bs.map(b=>b.lastChild.textContent));
  assert.equal(chords.length,8);
  assert.equal(chords.filter((v,k)=>!k||chords[k-1]!==v).length,[8,4,1][i]);
 }
 await p.screenshot({path:'build/timing.png'});
 for(let i=0;i<2;i++){
  await p.locator('#leadingPlay button').nth(i).click();
  await p.waitForSelector('#leadingGrid .selected');
  assert((await p.innerText('#motionTotal')).includes(i?'11 semitones':'23 semitones'));
 }
 await p.screenshot({path:'build/leading.png'});
 for(const sel of ['#mercyPatch','#mercyFile']){
  const event=p.waitForEvent('download');await p.click(sel);
  const file=await event,fs=require('node:fs');
  const got=fs.readFileSync(await file.path()),original=fs.readFileSync(path.join(sel==='#mercyPatch'?'examples':'docs/drift/media',file.suggestedFilename()));
  if(sel==='#mercyPatch')assert.deepEqual(JSON.parse(got),JSON.parse(original));
  else assert(got.equals(original));
 }
 const control=async id=>p.locator(await p.evaluate(id=>{
  const i=SCManual.getState().active.pointIds.indexOf(id);
  return 'article '+(i<0?'.hotspot[data-action=control][data-value="'+id+'"]':'.hot[data-index="'+i+'"]')
 },id)).first();
 await go('all/59');assert.equal(await p.innerText('.guide h2'),'CHORD IN');
 for(const id of [19,60,61,62,63,59,24,64,65,66,82,68,69,70,71,72,73,74,75]){
  await (await control(id)).click();
  assert.equal(await p.innerText('.guide h2'),await p.evaluate(k=>points[k][0],id));
  if(id===64||id===66){
   assert((await p.innerText('.guide h2')).includes(id===64?'Weight':'Humanize'));
   for(const button of await p.locator('.jackListen button').all()){
    await button.click();await p.waitForFunction(()=>ctx&&ctx.state==='running');
   }
   await p.screenshot({path:'build/input-'+id+'.png'});
  }
 }
 for(const [id,title] of [[19,'Clock input'],[60,'Reset'],[67,'Clock output'],[20,'Volts per octave'],[77,'End of sequence'],[78,'Velocity']]){
  await (await control(id)).click();
  assert((await p.innerText('.guide h2')).includes(title));
 }
 await (await control(79)).click();
 await p.click('.guide a[href="#range"]');
 await p.waitForSelector('#rangeGrid');
 await p.waitForFunction(()=>{const r=document.getElementById('range').getBoundingClientRect();return r.top>=0&&r.bottom<innerHeight});
 assert.match(await p.innerText('#rangeStatus'),/8 of 8/);
 await p.selectOption('#regHigh','-17');
 await p.locator('#rangePlay button').last().click();
 await p.waitForSelector('#rangeGrid .selected');
 assert.match(await p.innerText('#rangeGrid'),/Rest/);
 await p.selectOption('#regLow','0');
 assert.match(await p.innerText('#rangeStatus'),/above HIGH/);
 await go('edit/81');await p.waitForSelector('#changed');
 for(const width of [1440,390]){
  await p.setViewportSize({width,height:940});
  if(width===1440)await p.evaluate(()=>{
   const cards=[...document.querySelectorAll('.feelDeck section')];
   for(const selector of ['h4','label:first-child','label:nth-child(2)','label:nth-child(3),#artReadout','summary']){
    const y=cards.map(c=>c.querySelector(selector).getBoundingClientRect().top);
    if(Math.max(...y)-Math.min(...y)>1)throw Error(selector+' misaligned '+y);
   }
  });
  await p.locator('.feelLab').screenshot({path:'build/feel-'+width+'.png'});
  assert.equal(await p.locator('.feelLab details[open]').count(),0);
  assert(await p.evaluate(()=>document.documentElement.scrollWidth<=innerWidth));
 }
 await p.setViewportSize({width:1440,height:940});
 await p.selectOption('#feel0','0');await p.click('#changed');
 assert.match(await p.innerText('#feelResult'),/rest · rest · rest · rest/);
 await p.click('#straight');assert.match(await p.innerText('#feelResult'),/hit · hit · hit · hit/);
 await p.selectOption('#feel0','100');
 for(const [rule,sequence] of [['FIRST','1000'],['LAST','0001'],['EVERY 2','0101'],['PREV','1111'],['FILL','0000']]){
  await p.selectOption('#rule',rule);await p.click('#changed');
  assert((await p.innerText('#feelResult')).endsWith([...sequence].map(n=>n==='1'?'hit':'rest').join(' · ')));
 }
 await p.check('#fillGate');await p.click('#changed');assert.match(await p.innerText('#feelResult'),/rest · rest · rest · hit/);
 await p.click('#feelStop');
 await go('edit/85');await p.selectOption('#feel0','100');
 await p.selectOption('#dynamics','2');await p.selectOption('#flam','30');
 await p.click('#changed');assert.match(await p.innerText('#artReadout'),/3.60 V → 30 ms → 9.0 V/);
 await p.selectOption('#dynamics','5');await p.click('#changed');
 assert.match(await p.innerText('#artReadout'),/1.12 V → 30 ms → 2.8 V/);
 await p.click('#feelStop');
 await go('edit/86');await p.waitForSelector('#phrasing[open]');
 await p.selectOption('#feel0','100');await p.selectOption('#count0','3');
 assert.match(await p.innerText('#hitPreview'),/3 · 3 · 3 · 3/);
 await p.selectOption('#count1','6');await p.selectOption('#spacing','Faster');
 await p.selectOption('#glide','100');await p.check('#legato');await p.click('#changed');
 await p.waitForFunction(()=>ctx&&ctx.state==='running');await p.click('#feelStop');
 await go('edit/phrase');await p.click('#phraseSteps button:nth-child(3)');
 assert.match(await p.innerText('#phraseReason'),/Leave space/);
 await p.uncheck('#makeSpace');assert.equal(await p.locator('#phraseSteps .silent').count(),0);
 await p.selectOption('#landOn','Rest');assert.match(await p.innerText('#phraseReason'),/Land on rest/);
 await p.click('#hearB');await p.waitForFunction(()=>ctx&&ctx.state==='running');await p.click('#phraseStop');
 await p.locator('#phraseLab').screenshot({path:'build/phrase-lab.png'});
 await go('play/87');await p.waitForSelector('#relayPatch');
 await p.click('nav a[href="#relay"]');await p.waitForSelector('h1:text-is("Velvet Relay")');
 assert.equal(await p.innerText('h1'),'Velvet Relay');
 await p.fill('#search','velvet');await p.click('#results a[href="#relay"]');
 await p.waitForSelector('#relayFile');await p.click('#openGroove');
 await p.waitForFunction(()=>{const a=document.querySelector('#relay audio');return a.currentTime>6.7&&!a.paused});
 for(const sel of ['#relayPatch','#relayFile']){
  const event=p.waitForEvent('download');await p.click(sel);
  const file=await event,fs=require('node:fs');
  const got=fs.readFileSync(await file.path()),original=fs.readFileSync(path.join(sel==='#relayPatch'?'examples':'docs/drift/media',file.suggestedFilename()));
  if(sel==='#relayPatch')assert.deepEqual(JSON.parse(got),JSON.parse(original));
  else assert(got.equals(original));
 }
 await p.locator('#relay').screenshot({path:'build/relay-tutorial.png'});
 await go('ensemble');
 for(let i=0;i<16;i++){
  await p.selectOption('#arpPath',String(i));
  assert.equal(await p.locator('#arpChart i').count(),16);
 }
 await p.selectOption('#arpSpan','3');await p.click('#arpPlay');await p.waitForSelector('#arpChart .now');await p.click('#arpStop');
 await p.locator('#arpLab').screenshot({path:'build/arp-lab.png'});
 for(const key of ['silence','saints','beton']){
  await go(key);
  assert.equal(await p.locator('.songSections button').count(),8);
  await p.locator('.songSections button').nth(3).click();
  await p.waitForFunction(()=>{const a=document.querySelector('#record audio');return a.currentTime>45&&!a.paused});
  await p.waitForFunction(()=>document.querySelector('.songSections button:nth-child(4)').classList.contains('selected'));
  await p.locator('#record').screenshot({path:'build/'+key+'.png'});
  for(const sel of ['#recordAudio','#recordPatch']){
   const ev=p.waitForEvent('download');await p.click(sel);const f=await ev,fs=require('node:fs');
   const actual=fs.readFileSync(await f.path()),original=fs.readFileSync(path.join(sel==='#recordAudio'?'docs/drift/media':'examples',f.suggestedFilename()));
   if(sel==='#recordAudio')assert(actual.equals(original));else assert.deepEqual(JSON.parse(actual),JSON.parse(original));
  }
 }
 await go('walk');for(let b of await p.locator('.pills button').all()){await b.click();assert.equal(await p.locator('.walk span').count(),16)}
 await go('cv');await p.locator('input[type=range]').first().press('ArrowRight');
 await go('ref');assert.equal(await p.locator('details.entry').count(),103);
 await p.setViewportSize({width:390,height:844});
 for(let key of ['edit','play','bank','key','form','patch','lab',...demos,'vespers','blacker','druckkammer','mercy','relay','silence','saints','beton','ensemble','walk','cv','ref','all']){
  await go(key);
  let w=await p.evaluate(()=>document.documentElement.scrollWidth);if(w>390)errors.push([key,w]);
 }
 await p.screenshot({path:'build/mobile.png'});
 console.log('Browser errors',errors);assert.equal(errors.length,0);
}finally{await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1});
