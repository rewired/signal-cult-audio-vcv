const $=s=>document.querySelector(s), all=s=>Array.from(document.querySelectorAll(s)), num=i=>String(i+1).padStart(2,'0')
const spots=[
[20,100,410,135,'Response curve','Drag right in the graph to raise the cutoff. Drag up to increase resonance.','Hold Shift for fine adjustments.','plot'],
[168,50,114,24,'Change Type','The center button opens the filter browser. The arrows step through types in numerical order.','Each selection in the browser takes effect immediately.','browser'],
[330,50,101,24,'Hz / Note','Click to switch between frequency and the nearest note with its offset in cents.','For a chord, click a voice dot first.','notes'],
[23,78,404,17,'Status & voices','This row shows the type number, spectrum colors and live values. Colored dots appear when several voices are active.','Double-click a dot for visual solo. Double-click SUM to show all voices again.','voices'],
[41,251,37,105,'IN L / R','Patch a mono signal into IN L. When IN R is empty, the left signal feeds both sides. For stereo, connect both inputs.','Use polyphonic CV to spread a mono signal across multiple voices.','start'],
[81,251,43,51,'TYPE','Drag to select one of 71 filters. Click to open the browser.','TYPE CV starts at zero depth. Raise Influence to step through models. At +100%, each volt advances seven positions, limited to the last type.','lab'],
[127,251,43,51,'CUTOFF','Sets the cutoff frequency or tuning. With NOTE connected, use it to transpose incoming notes.','The outer ring starts at 1 V/octave.','notes'],
[173,251,43,51,'RES','Emphasizes frequencies near the cutoff. On resonators, feedback affects how long the sound rings out.','Try Modern LP 24 and slowly raise RES.','plot'],
[219,251,43,51,'DRIVE','Pushes the signal harder into the filter. Distortion depends on the model and the input level.','Compare the models in the Feedback drive group.','lab'],
[265,251,43,51,'SHAPE','The label above the CV jack shows what this control does. A dash means the control is inactive.','On Variable LP / Notch / HP, sweep continuously between the three responses.','lab'],
[311,251,43,51,'DETAIL','The second model-specific control sets the Y axis on Vowel XY and the decay time on Modal Resonator.','Try two LFOs at different rates on the two axes of Vowel XY.','lab'],
[357,251,43,51,'MIX','Blends linearly from the original signal at 0% to the filtered signal at 100%.','The response curve includes MIX.','plot'],
[81,309,319,45,'CV & outer rings','Each jack modulates the control above it. Drag the outer ring to set depth and direction. Aim at a colored voice dot for shortcuts.','Ctrl + right-click or Ctrl + Shift + right-click toggles one voice. Ctrl + Alt + right-click inverts visibility for all voices.','voices'],
[9,251,31,51,'NOTE','Connect the V/OCT output of MIDI-CV here. NOTE tracks pitch at 1 V/octave.','At the default CUTOFF and without extra cutoff CV, 0 V sets a nominal C4 (261.63 Hz).','notes'],
[9,309,31,45,'GATE','The gate opens at 1 V and closes below 0.1 V. With no cable it stays high. Gate models and Spectral Freeze handle it directly. With NOTE patched, other models gate the filter input, leaving the dry signal and ringing tails audible.','Karplus-Strong generates its own pluck when the audio inputs are empty.','notes'],
[406,251,36,103,'OUT L / R','Both outputs follow the widest input, including CV, from 1 to 16 voices. Each voice is limited to ±12 V. With IN R empty, both jacks carry the left result. Voice visibility only affects the display.','Use VCV Sum to combine voices and adjust the level.','voices']]
const pages=SC_MANUAL_CONFIG.pages
const tour=pages.find(p=>p.id==='tour')
tour.points=spots.map(([x,y,w,h,title,body,tip,link])=>[
 x,y,w,h,title,body+'<br><br>'+tip+' <a href="#'+link+'">'+pages.find(p=>p.id===link).name+' →</a>'
])
SCManual.registerPageHook('tour',()=>{
 const controls=document.createElement('div')
 controls.className='group'
 controls.innerHTML='<button id="prev">← Back</button><button id="next">Next →</button>'
 $('.plate').append(controls)
 const step=delta=>$('.item[data-index="'+((SCManual.getState().point+delta+spots.length)%spots.length)+'"]').click()
 $('#prev').onclick=()=>step(-1)
 $('#next').onclick=()=>step(1)
})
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
'CMOS Buzz draws on the filter in the EDP Wasp synthesizer of the late 1970s. It used digital CMOS inverters as analog amplifiers. SHAPE sweeps from low-pass to high-pass. <br><b>Try it in Rack</b><br>Raise RES and turn DETAIL (Bias) away from center to make the saturation asymmetric. Listen for a raspy edge as you sweep CUTOFF.',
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
const groups=[...new Set(rows.map(r=>r[1]))]
let sound
let mode=7, dryMode=false

function playClip(){
 const playing=!sound.paused
 sound.src=clips[dryMode?71:mode]
 if(playing)sound.play().catch(()=>{})
 $('#dry').classList.toggle('selected',dryMode)
 $('#wet').classList.toggle('selected',!dryMode)
}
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

pages.find(p=>p.id==='lab').searchItems=rows.map(([m,g,title,a,b])=>({
 label:num(+m)+' '+title,keywords:[g,a,b,extras[m-59]].join(' '),path:m
}))
SCManual.registerPageHook('lab',({path})=>{
 sound=$('#sound')
 sound.volume=.45
 $('#dry').onclick=()=>{dryMode=true;playClip()}
 $('#wet').onclick=()=>{dryMode=false;playClip()}
 $('#repeat').onchange=e=>sound.loop=e.target.checked
 groups.forEach(g=>$('#family').add(new Option(g,g)))
 $('#family').onchange=e=>choose(rows.find(r=>r[1]===e.target.value)[0])
 $('#back').onclick=()=>choose(mode-1)
 $('#forward').onclick=()=>choose(mode+1)

 const requested=Number(path[0])
 choose(Number.isInteger(requested)&&requested>=0&&requested<rows.length?requested:mode)
})
