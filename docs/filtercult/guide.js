const $=s=>document.querySelector(s), all=s=>Array.from(document.querySelectorAll(s)), num=i=>String(i+1).padStart(2,'0')
const spots=[
[20,100,410,135,'Response curve','Drag right in the graph to raise the cutoff. Drag up to increase resonance.','Hold Shift for fine adjustments.','plot'],
[168,50,114,24,'Change Type','The center button opens the filter browser. The arrows step through types in numerical order.','Each selection in the browser takes effect immediately.','browser'],
[330,50,101,24,'Hz / Note','Click to switch between frequency and the nearest note with its offset in cents.','For a chord, click a voice dot first.','notes'],
[23,78,404,17,'Status & voices','This row shows the type number, spectrum colors and live values. Colored dots appear when several voices are active.','Double-click a dot for visual solo. Double-click SUM to show all voices again.','voices'],
[41,251,37,105,'IN L / R','Patch a mono signal into IN L. When IN R is empty, the left signal feeds both sides. For stereo, connect both inputs.','Use polyphonic CV to spread a mono signal across multiple voices.','start'],
[81,251,43,51,'TYPE','Drag to select one of 71 filters. Click to open the browser.','CV at TYPE can change which filter is active.','lab'],
[127,251,43,51,'CUTOFF','Sets the cutoff frequency or tuning. With NOTE connected, use it to transpose incoming notes.','The outer ring starts at 1 V/octave.','notes'],
[173,251,43,51,'RES','Emphasizes frequencies near the cutoff. On resonators, feedback affects how long the sound rings out.','Try Modern LP 24 and slowly raise RES.','plot'],
[219,251,43,51,'DRIVE','Pushes the signal harder into the filter. Distortion depends on the model and the input level.','Compare the models in the Feedback drive group.','lab'],
[265,251,43,51,'SHAPE','The label above the CV jack shows what this control does. A dash means the control is inactive.','On Variable LP / Notch / HP, sweep continuously between the three responses.','lab'],
[311,251,43,51,'DETAIL','The second model-specific control sets the Y axis on Vowel XY and the decay time on Modal Resonator.','Try two LFOs at different rates on the two axes of Vowel XY.','lab'],
[357,251,43,51,'MIX','Blends linearly from the original signal at 0% to the filtered signal at 100%.','The response curve includes MIX.','plot'],
[81,309,319,45,'CV & outer rings','Each jack modulates the control above it. Drag the outer ring to set depth and direction. Aim at a colored voice dot for shortcuts.','Ctrl + right-click or Ctrl + Shift + right-click toggles one voice. Ctrl + Alt + right-click inverts visibility for all voices.','voices'],
[9,251,31,51,'NOTE','Connect the V/OCT output of MIDI-CV here. NOTE tracks pitch at 1 V/octave.','With CUTOFF at its default, 0 V gives you C4.','notes'],
[9,309,31,45,'GATE','Controls the gate models and Spectral Freeze. With NOTE connected, GATE articulates each voice.','Karplus-Strong generates its own pluck when the audio inputs are empty.','notes'],
[406,251,36,103,'OUT L / R','Both outputs remain polyphonic. Voice visibility only affects the display.','Use VCV Sum to combine voices and adjust the level.','voices']]
let index=0
function show(i){
 index=(i+spots.length)%spots.length
 const [x,y,w,h,title,body,tip,link]=spots[index]
 all('.hot').forEach((el,j)=>el.classList.toggle('hit',index===j))
 $('#info').innerHTML='<div class="cap">Panel tour / '+num(index)+'</div><h2>'+title+'</h2><p>'+body+'</p><div class="tip">'+tip+'</div><p><a href="#'+link+'">'+$('#'+link).dataset.name+' →</a></p>'
 $('#count').textContent=num(index)+' / '+spots.length
}
spots.forEach(([x,y,w,h,title],i)=>{
 const b=document.createElement('button')
 b.className='hot'; b.title=title; b.setAttribute('aria-label',title)
 b.style.cssText='left:'+x/4.5+'%;top:'+y/3.8+'%;width:'+w/4.5+'%;height:'+h/3.8+'%'
 b.innerHTML='<span class="pin">'+(i+1)+'</span>'
 b.onclick=()=>show(i)
 $('.board').append(b)
})
show(0)
$('#prev').onclick=()=>show(index-1)
$('#next').onclick=()=>show(index+1)
const panel=$('.board img'), dark=panel.src
for(const theme of ['dark','light'])$('#'+theme).onclick=()=>{
 panel.src=theme==='dark'?dark:panel.dataset.light
 for(const t of ['dark','light'])$('#'+t).classList.toggle('selected',t===theme)
}
$('#pins').onclick=e=>{
 let on=!$('.board').classList.toggle('plain')
 e.target.textContent='Markers '+(on?'✓':'–')
 e.target.setAttribute('aria-pressed',on)
}
$('#zoom').onclick=e=>e.target.textContent=$('.viewport').classList.toggle('zoom')?'Zoom −':'Zoom +'
const hints=[
'LP rolls off highs, HP removes lows and BP passes a band. Compare LP12 and LP24 with the same cutoff sweep.',
'Higher numbers give steeper slopes. Listen for the highs that remain above the cutoff.',
'Raise the cutoff slowly. Steeper slopes remove more of the fundamental below the cutoff.',
'Sweep CUTOFF through noise. Play the band that stands out like a melody.',
'A notch removes a band of frequencies. Sweep it slowly through a harmonically rich chord.',
'Bands sets the number of bands. Spread sets their spacing. On Dual Cut, Width sets the width of the passband.',
'Stages changes the number of stages. Reduce Wet or MIX to blend the phase-shifted signal with the original.',
'Move the formants with SHAPE. On Vowel XY, DETAIL moves the second axis. Try two slow LFOs.',
'Use these models for precise adjustments. On BP and Notch, Width controls the size of the affected band.',
'Compare feedback saturation. In Rack, gradually increase RES and DRIVE and listen to the peaks.',
'Damping shortens the ringing of a comb filter. On Sample & Hold, SHAPE selects the filter position and Jitter varies the sampling interval.',
'Compare the low-pass models on a bass line with high resonance. Listen for how much of the fundamental remains.',
'Raise DRIVE on the Driven models. On Variable LP / Notch / HP, SHAPE sweeps from low-pass through notch to high-pass.',
'GATE opens at 1 V. SHAPE controls decay. Compare brightness and volume after each pulse.',
'These models approximate the sound of circuits without calibration against hardware.',
'Short impulses excite the resonator. Play it with NOTE and listen to the decay.',
'Try shallow modulation on SHAPE and DETAIL.']
const extras=[
'SHAPE sweeps from low-pass to high-pass. DETAIL sets saturation.',
'SHAPE sweeps from low-pass to high-pass. Bias shifts the operating point.',
'SHAPE sweeps through band-pass to high-pass. DETAIL adjusts the nonlinearity.',
'SHAPE adjusts dispersion in the feedback path. DETAIL controls damping.',
'Material spreads eight partials apart. Decay extends the ringing.',
'Damping softens the string. Pluck sets the internal excitation strength when the audio inputs are empty.',
'Shift sets the direction and amount of frequency shift. Delay sets the delay time.',
'With GATE unpatched, SHAPE freezes the spectrum above 75%. A connected gate takes over. Tilt changes the spectral balance.',
'Follow sets the direction and depth of envelope modulation. Release sets the return time.',
'Chaos sets modulation depth and Speed sets the rate.',
'Spread controls resonance spacing. Balance weights the branches.',
'SHAPE blends between lower and upper sidebands. Shift sets the frequency offset.']
const groups=[...new Set(rows.map(r=>r[1]))], sound=$('#sound')
let mode=7, dryMode=false
sound.volume=.45
function playClip(){
 const playing=!sound.paused
 sound.src=clips[dryMode?71:mode]
 if(playing)sound.play().catch(()=>{})
 $('#dry').classList.toggle('selected',dryMode)
 $('#wet').classList.toggle('selected',!dryMode)
}
$('#dry').onclick=()=>{dryMode=true;playClip()}
$('#wet').onclick=()=>{dryMode=false;playClip()}
$('#repeat').onchange=e=>sound.loop=e.target.checked
groups.forEach(g=>$('#family').add(new Option(g,g)))
function choose(i){
 mode=(Number(i)+71)%71
 const [,g,title,a,b]=rows.find(r=>+r[0]===mode)
 $('#response').setAttribute('aria-label','Response curve for '+title+' from 20 Hz to 20 kHz')
 $('#trace').setAttribute('d','M'+curves[mode].map((db,x)=>(20+x)+','+(32-db/50).toFixed(2)).join(' L'))
 $('#family').value=g
 $('#models').replaceChildren()
 for(const [id,group,name] of rows)if(group===g){
  let btn=document.createElement('button')
  btn.textContent=num(+id)+'  '+name
  if(+id===mode)btn.className='selected'
  btn.onclick=()=>choose(id)
  $('#models').append(btn)
 }
 $('#description').innerHTML='<div class="cap">Type '+num(mode)+' / '+g+'</div><h2>'+title+'</h2><p>'+hints[groups.indexOf(g)]+' '+(extras[mode-59]||'')+'</p><div class="tip">SHAPE &nbsp; <b>'+(a||'–')+'</b><br>DETAIL &nbsp; <b>'+(b||'–')+'</b></div>'
 dryMode=false;playClip()
}
$('#family').onchange=e=>choose(rows.find(r=>r[1]===e.target.value)[0])
$('#back').onclick=()=>choose(mode-1)
$('#forward').onclick=()=>choose(mode+1)
choose(7)
const pages=all('section'),search=$('input[type=search]'),results=$('.results')
const link=p=>'<a href="#'+p.id+'">'+p.dataset.name+'</a>'
pages.forEach((p,i)=>{
 if(p.dataset.group)$('nav').insertAdjacentHTML('beforeend','<h4>'+p.dataset.group+'</h4>')
 $('nav').insertAdjacentHTML('beforeend',link(p).replace('>', '><span>'+num(i)+'</span>'))
 p.insertAdjacentHTML('afterbegin','<div class="cap">'+num(i)+' &nbsp; / &nbsp; '+p.dataset.name+'</div>')
})
function route(){
 let i=Math.max(0,pages.findIndex(p=>p.id===location.hash.slice(1)))
 pages.forEach((p,j)=>{p.hidden=i!==j;all('nav a')[j].classList.toggle('current',i===j)})
 $('.next').innerHTML='<span>'+(i?'← '+link(pages[i-1]):'')+'</span><span>'+link(pages[(i+1)%pages.length])+' →</span>'
 all('audio').forEach(a=>a.pause())
 $('aside').classList.remove('open')
 window.scrollTo(0,0)
}
window.onhashchange=route
$('nav').onclick=()=>$('aside').classList.remove('open')
$('#menu').onclick=()=>$('aside').classList.add('open')
$('.close').onclick=()=>$('aside').classList.remove('open')
document.onkeydown=e=>{if(e.key==='Escape')$('aside').classList.remove('open')}
const normalizeSearch=text=>text.toLowerCase().replace(/\s*\+\s*/g,'+').replace(/right[ -]?click/g,'rightclick')
search.oninput=()=>{
 const q=normalizeSearch(search.value.trim())
 results.replaceChildren();$('nav').hidden=!!q
 if(!q)return
 function add(title,text,id,fn){
  if(!normalizeSearch(title+' '+text).includes(q))return
  const b=document.createElement('button')
  b.innerHTML='<small>'+$('#'+id).dataset.name+'</small>'+title
  b.onclick=()=>{search.value='';search.oninput();location.hash=id;route();if(fn)fn()}
  results.append(b)
 }
 rows.forEach(([m,g,title,a,b])=>add(num(+m)+' '+title,[g,a,b,extras[m-59]].join(' '),'lab',()=>choose(m)))
 spots.forEach((s,i)=>add(s[4],s.slice(5,7).join(' '),'tour',()=>show(i)))
 pages.forEach(p=>add(p.dataset.name,p.id==='tour'?p.querySelector('.lead').textContent:p.textContent,p.id))
 if(!results.children.length)results.textContent='No matches'
}
route()
