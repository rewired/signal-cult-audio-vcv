const pages=['all','edit','play','bank','key','form','patch','lab','scenes','canon','response','vespers','relay','blacker','druckkammer','mercy','silence','saints','beton','ensemble','walk','cv','ref'];
const titles=[...chapters.map(c=>c[1]),'First patch','Melody lab',...exampleNames,'Velvet Relay','Blacker Vespers','Druckkammer','Mercy Circuit',...records.map(r=>r.title),'Ensemble & arp','Playback directions','CV & outputs','Reference'];
const view=$('#view');
let page=0,light=false,plain=false,zoom=false,selected=0;
// PackOne reads real-valued fields with json_real_value. JSON.stringify
// otherwise turns 15.0 into an integer token and GLUE restores a zero size.
function rackJSON(patch){
 return JSON.stringify(patch,null,2).replace(/("(?:x|y|width|size|angle|skew|opacity|zoom)"\s*:\s*-?\d+)(?=\s*[,}])/g,'$1.0')
}
function download(p,name){
 const link=document.createElement('a'),url=URL.createObjectURL(new Blob([rackJSON(p)],{type:'application/json'}));
 link.href=url;link.download=name+'.vcv';document.body.append(link);link.click();link.remove();setTimeout(()=>URL.revokeObjectURL(url),2000)
}
function go(hash){if(location.hash==='#'+hash)render();else location.hash=hash}
function links(){
 $('#nav').innerHTML=pages.map((key,i)=>`${i===0?'<h4>Explore the panel</h4>':i===6?'<h4>Hands-on</h4>':i===8?'<h4>Example patches</h4>':i===13?'<h4>Full tracks</h4>':i===19?'<h4>Musical tools</h4>':i===20?'<h4>Reference</h4>':''}<a class="${page===i?'current':''}" href="#${key}" ${page===i?'aria-current="page"':''}><span>${String(i+1).padStart(2,'0')}</span>${titles[i]}</a>`).join('')
}
function section(id){
 if(id>=87&&id<=91)return "play/"+id;
 if(id===86)return "edit/86";
 if(id===85)return "edit/85";
 if(id===84)return "edit/84";
 const i=tour.findIndex(a=>a.some(x=>x[0]===id));return pages[i<0?0:i]+'/'+id
}
function hideNav(){$('#side').classList.remove('open');$('#search').value='';$('#results').innerHTML='';$('#nav').hidden=false}
$('#menu').onclick=()=>$('#side').classList.add('open');$('.close').onclick=hideNav;
$('#side').addEventListener('click',e=>{if(e.target.closest('a'))hideNav()});
addEventListener('keydown',e=>{if(e.key==='Escape')hideNav();if(e.key==='/'&&document.activeElement.tagName!=='INPUT'){e.preventDefault();$('#side').classList.add('open');$('#search').focus()}});
const norm=s=>s.toLowerCase().normalize('NFD').replace(/[\u0300-\u036f]/g,'');
$('#search').oninput=e=>{
 const q=norm(e.target.value.trim());$('#nav').hidden=!!q;
 let rows=[...titles.map((x,i)=>[x,pages[i],'Chapter',x]),...points.map((a,i)=>[a[0],section(i),a[1],a.join(' ')]),...walks.map((w,i)=>[w[0],'walk/'+i,'Direction',w.join(' ')]),...extras.map((w,i)=>[w[0],'ref/f'+i,'Help',w.join(' ')])];
 rows.push(...['Arpeggiator','Arp patterns','Breath','Memory','Conversation','Journey','Borrow','Start from','Suggested takes'].map(name=>[name,'ensemble','Ensemble',name]));
 rows.push(...['Keep Take','Land on','Leave Space','Why silent?'].map(name=>[name,'edit/phrase','Phrase exercise',name]));
 let hits=rows.filter(x=>norm(x[3]).includes(q)).sort((a,b)=>Number(norm(b[0]).includes(q))-Number(norm(a[0]).includes(q)));
 $('#results').innerHTML=q?hits.map(x=>`<button data-go="${x[1]}">${x[0]}<small>${x[2]}</small></button>`).join('')||'<p class="caption">No results. Try “Seed” or “Clock”.</p>':'';
 $$('#results button').forEach(b=>b.onclick=()=>{hideNav();go(b.dataset.go)})
}
function title(lead){
 return `<div class="cap">${String(page+1).padStart(2,'0')} &nbsp; / &nbsp; ${page<chapters.length?'Drift &nbsp; · &nbsp; '+chapters[page][0]:'Drift &nbsp; · &nbsp; Hands-on'}</div><h1>${titles[page]}</h1><p class="lead">${lead}</p>`
}
const shortcut=(i)=>`<button onclick="go('${section(i)}')">${points[i][0]}</button>`;
function panel(arg){
 const c=chapters[page],list=tour[page];
 view.innerHTML=(page===0?`<div class="cap">Drift · Eight-track sequencer for VCV Rack 2</div>
 <h1>Turn a few notes into a changing melody.</h1>
 <p class="lead">Drift tells other modules which notes to play and when. Keep the notes you like, vary the rest and add a bass line on another track. In Rack, connect Drift to an instrument to hear it.</p>
 <p>Try it in your browser without installing anything. Press <b>Listen</b> in the Melody Lab, then change the scale from C major to C minor.</p>
 <div class="begin"><a href="#lab">Try the Melody Lab →</a><a href="#patch">First Rack patch →</a></div>
 @@INSTALL@@
 <h2>Tracks &amp; melodies</h2><p>${c[2]}</p>`:title(c[2]))+`<div class="tools"><div class="group">${chapters.map((a,i)=>`<button class="${i===page?'selected':''}" onclick="go('${pages[i]}')">${a[0]}</button>`).join('')}</div>
 <div class="group"><button id="theme"></button><button id="pins"></button><button id="size"></button></div></div>
 <div class="tour"><div style="min-width:0"><div class="viewport"><div class="board"><img alt="Drift in VCV Rack, view ${c[0]}" draggable="false"></div></div><div class="caption">The left input bank is interactive. Click a number, jack or knob to explore it. Use the six buttons along the bottom to switch views.</div></div>
 <section class="guide" aria-live="polite"></section></div>
 <div class="try"><div class="cap">Try this</div><p>${c[3]}</p>${page===3?'<button style="margin-top:8px" onclick="download(patches[0],\'Drift - Four Scenes\')">↓ Four Scenes.vcv</button>':''}</div>
 <h2>Explore the controls</h2><div class="pills">${[...list,...common].map(a=>shortcut(a[0])).join('')}</div>`;
 if(page===1){
  stepExercise();phraseExercise();
  if(arg==='phrase')requestAnimationFrame(()=>$('#phraseLab')?.scrollIntoView({block:'start'}));
 }
 if(page===2){
  relayExercise();
  $('#relay').insertAdjacentHTML('beforebegin','<a class="try fullSong" href="#ensemble"><b>Ensemble &amp; arp →</b> Hear all sixteen patterns and try three octave ranges.</a>');
 }
 if(page===5){
  const exercise=$('.try');exercise.className='try formExercise';
  const chords=(name,notes)=>`<div><span class="cap">${name}</span><div class="chordRow">${notes.map(note=>`<b>${note}</b>`).join('')}</div></div>`;
  exercise.innerHTML=`<div class="cap">FORM · Listening exercise</div>
  <h3>Call and Response</h3>
  <div class="formSteps">
   <div>${chords('Bars 1–4',['C','Am','F','G'])}${chords('Bars 5–8',['Am','F','C','G'])}</div>
   <ol><li>Open the patch and listen for the two chord sequences.</li>
   <li>On track 1, change <b>REPLY</b> from Rise to Mirror.</li>
   <li>Set <b>ROLE</b> to Free to hear the reply without chord shaping.</li></ol>
  </div>
  <div class="formActions"><button id="responseFile">↓ Call and Response.vcv</button><button id="openFormLab">▶ Try FORM in the lab</button><button id="openAtomic">Atomic + CHORD IN →</button></div>`;
  $('#responseFile').onclick=()=>download(patches[2],'Drift - Call and Response');
  $('#openFormLab').onclick=()=>go('lab');
  $('#openAtomic').onclick=()=>go('mercy');
 }
 const b=$('.board');
 function hot([id,x,y,w,h],pin,tab=false){
  const button=document.createElement('button');button.className='hot';let name=tab?chapters[id][0]:points[id][0];
  button.title=name;button.setAttribute('aria-label',name);
  button.style.cssText=`left:${x/7.5}%;top:${y/3.8}%;width:${w/7.5}%;height:${h/3.8}%`;
  if(pin)button.innerHTML=`<span class="pin">${pin}</span>`;
  if(!tab)button.dataset.id=id;
  if(id===25)button.classList.add('ring');
  button.onclick=()=>tab?go(pages[id]):choose(id,button);
  b.append(button)
 }
 list.forEach((v,i)=>hot(v,i+1));
 common.forEach(v=>hot(v));
 hot([18,505,48,30,36]);
 b.lastChild.title="ROLL · New seed for the selected track";
 b.lastChild.setAttribute("aria-label",b.lastChild.title);
 for(let i=0;i<chapters.length;i++)hot([i,388+i*32,358,32,20],null,true);
 if(page){
  fields.forEach(v=>hot(v));
  if(page!==1)hot(trackHeader);
  if(page===4)hot(trackLock);
  hot([0,416,51,23,21],null,true);
  b.lastChild.title='Back to overview';
  b.lastChild.setAttribute('aria-label',b.lastChild.title);
 }
 for(let i=0;i<8;i++){
  const y=66+i*38;
  // The center above each bipolar ring edits the parameter itself.
  if(i)hot([25,106,y-16,32,32]);
  hot([7+i,112,y-10,20,20]);
  b.lastChild.classList.add('dial');
  if(page===0){
   if(i!==0)hot([0,207,y-18,25,36]);
   if(i!==1)hot([1,232,y-18,165,36]);
   if(i!==0)hot([2,397,y-12,46,24]);
  }
  if(i)outputIds.forEach((id,j)=>hot([id,579+32*j,y-17,32,34]));
 }
 function choose(id,source,scrollToGuide=true){
  stopAudio();
  const inputs=[...jackMap.map(([key])=>key),...knobCV.map((_,i)=>68+i)];
  const jack=inputs.indexOf(id);

  selected=id;let pos=list.findIndex(a=>a[0]===id),p=points[id];
  $$('.hot[data-id]').forEach(x=>x.classList.toggle('hit',Number(x.dataset.id)===id&&x===(source||$('.hot[data-id="'+id+'"]'))));
  $('.guide').innerHTML=`<div class="cap">${jack>=0?'Input '+(jack+1)+' / '+inputs.length:pos<0?'Panel · Detail':c[0]+' &nbsp; / &nbsp; Stop '+(pos+1)}</div><h2>${p[0]}</h2><div class="num">${p[1]}</div><p>${p[2]}</p><div class="tip">${p[3]}</div><div class="row"><button id="prev" aria-label="Previous stop">←</button><span>${jack>=0?'<a href="#cv">CV & outputs</a>':pos<0?'Tour':(pos+1)+' / '+list.length}</span><button id="next">${jack>=0?'Next input':pos<0?'Back to tour':pos===list.length-1?'Start over':'Next'} →</button></div>`;
  if(id>=87||[19,59,82,83].includes(id)) $('.guide .tip').insertAdjacentHTML('beforeend','<br><a href="#relay">Velvet Relay tutorial →</a>');
  if([81,86,32].includes(id)) $('.guide .tip').insertAdjacentHTML('beforeend','<br><a href="#edit/86">Try ratchets, legato and glide →</a>');
  if(id===81||id===78||id===85) $('.guide .tip').insertAdjacentHTML('beforeend','<br><a href="#edit/85">Hear accents, ghost notes and flams →</a>');
  if(id===84||id===81||id===82||id===83) $('.guide .tip').insertAdjacentHTML('beforeend','<br><a href="#edit/84">Try step conditions →</a>');
  if(id===79||id===80) $('.guide .tip').insertAdjacentHTML('beforeend','<br><a href="#range">Try LOW and HIGH on the bass →</a>');
  if(id===59) $('.guide .tip').insertAdjacentHTML('beforeend','<br><a href="#mercy/timing">Hear Note, Beat and Bar →</a>');
  if(id===64||id===66){
   const label=id===64?'WT':'HMNZ';
   $('.guide .tip').insertAdjacentHTML('beforeend',`<div class="jackListen"><button>▶ ${label} 0%</button><button>▶ ${label} 100%</button></div>`);
   $$('.jackListen button').forEach((btn,i)=>btn.onclick=()=>auditionInput(id,i,btn));
  }
  const move=d=>{if(jack>=0){choose(inputs[(jack+d+inputs.length)%inputs.length]);return}const next=list[pos<0?0:(pos+d+list.length)%list.length][0];choose(next);$('.hot.hit')?.scrollIntoView({block:'nearest',inline:'nearest',behavior:'smooth'})};
  $('#prev').onclick=()=>move(-1);$('#next').onclick=()=>move(1);
  const v=$('.viewport'),hit=$('.hot.hit');
  if(hit&&v.scrollWidth>v.clientWidth)v.scrollLeft=hit.offsetLeft+hit.offsetWidth/2-v.clientWidth/2;
  if(scrollToGuide&&innerWidth<800&&$('.guide').getBoundingClientRect().top>innerHeight-65)$('.guide').scrollIntoView({block:'center'});
 }
 function update(){
  const source=images[page+(light?chapters.length:0)];
  $('.board img').src=source;
  b.classList.toggle('plain',plain);$('.viewport').classList.toggle('zoom',zoom);
  $('#theme').textContent=light?'Dark':'Light';$('#pins').textContent=plain?'Show pins':'Hide pins';$('#size').textContent=zoom?'1:1':'Zoom +';
 }
 $('#theme').onclick=()=>{light=!light;update()};$('#pins').onclick=()=>{plain=!plain;update()};
 $('#size').onclick=()=>{zoom=!zoom;update();$('.hot.hit')?.scrollIntoView({block:'nearest',inline:'nearest'})};
 if(page===1){
  $('.pills:last-child').insertAdjacentHTML('beforeend',shortcut(84)+shortcut(85)+shortcut(86));
 }
 if(page===2&&Number(arg)>=87)requestAnimationFrame(()=>$('#relay')?.scrollIntoView({block:'start'}));
 update();choose(points[arg]?Number(arg):list[0][0],null,Boolean(points[arg]));
 if(page===1&&arg==='86'){
  $('#phrasing').open=true;requestAnimationFrame(()=>$('#phrasing')?.scrollIntoView({block:'center'}));
 }
 if(page===1&&['81','84','85'].includes(arg))requestAnimationFrame(()=>{const card=$({'81':'#timingStep','84':'#conditions','85':'#articulation'}[arg]);card?.classList.add('focusCard');card?.scrollIntoView({block:'center'})});

}
function patch(){
 view.innerHTML=title('Drift sends pitch, gates and motion. Add an oscillator, an envelope and a VCA to hear the first track.')+`
 @@INSTALL@@
 <div class="patchbox"><img src="${rackImages[0]}" alt="Four Scenes with seven Drift voices, two delays and Plateau"></div>
 <div class="try"><b>Before you play</b><p>Listen here without installing anything. To play Four Scenes in Rack, install Signal Cult Audio, VCV Free, Valley, MindMeld, Stoermelder PackOne and Inklen Cable Colour Key. The module links are below. Open the downloaded .vcv file with File → Open, choose your device in Audio 2 and turn the volume down. Press Shift+1, then RUN. Listen for new instruments every four bars.</p></div>
 <div class="cards patches">${exampleNames.map((name,i)=>`<section class="card vesper"><div class="cap">Patch 0${i+1} · VCV Free + Valley</div><h3>${name}</h3><p>${albums[i].intro}</p><div id="mix${i}"></div></section>`).join('')}</div>
 <a class="try fullSong" href="#blacker"><div class="cap">Full track · 4:00 · VCV Free + Valley + Vult Modules Free</div><h3>Blacker Vespers</h3>Hear the four-minute arrangement with two Drifts and five drum voices. Follow the bass and drums bar by bar, then download the Rack patch, FLAC and bass MIDI. <b>Open the track →</b></a>
 <a class="try fullSong" href="#relay"><div class="cap">Hands-on · 105 BPM · Atomic + VCV Free + Valley + Vult Modules Free</div><h3>Velvet Relay</h3>Hear four chords in D minor, borrow the hi-hat groove for the snare and trigger a fill. <b>Open the patch and listening exercise →</b></a>
 <a class="try fullSong" href="#mercy"><div class="cap">Full track · 2:26 · Atomic + VCV Free + Valley + Vult Modules Free</div><h3>Mercy Circuit</h3>Patch eight chords into CHORD, follow the bass through an inversion and build the drum groove at 105 BPM. <b>Open the track →</b></a>
 <a class="try fullSong" href="#druckkammer"><div class="cap">Full track · 3:56 · VCV Free + Valley + Vult Modules Free</div><h3>Druckkammer</h3>Build a 130 BPM techno groove. Follow the shifting 15-step metal pattern and loop the drop to study the bass, drums and acid line. <b>Open the track →</b></a>
 ${records.map(song=>`<a class="try fullSong" href="#${song.slug}"><div class="cap">Full track · ${song.bpm} BPM · ${song.key} · Surge XT + PUNO Vintage</div><h3>${song.title}</h3>${song.lead} <b>Open the track →</b></a>`).join('')}
 <h2>Patch it yourself</h2>
 <div class="signal"><b>Drift V/OCT 1</b> → <b>VCO V/OCT</b></div>
 <div class="signal"><b>Drift GATE 1</b> → <b>ADSR GATE</b><b>ADSR ENV</b> → <b>VCA CV</b></div>
 <div class="signal"><b>VCO SIN</b> → <b>VCA IN</b><b>VCA OUT</b> → <b>AUDIO L / R</b></div>
 <p class="dim">Turn on RUN, select Minor pent. and drag Chance to 100%. Press ROLL for a new variation. For velocity control, add a second VCA before AUDIO and patch VEL to its CV input.</p>`
 exampleNames.forEach((_,i)=>albumPlayer(i,$("#mix"+i),true))
}
const extras=[
 ['No sound','Turn on RUN and check Mute, Solo and Chance. When EXT is displayed, CLK IN needs pulses. Check the path from GATE through the ADSR to the VCA. CYC CHANCE (Cycle Chance) can silence a whole phrase.'],
 ['The melody stays the same','Check Follow and any pinned notes. ROLL usually waits for a new cycle. At 100% MORPH you hear B. Check whether an external voltage is controlling SEED.'],
 ['The knob does not move with CV','Check the CV target at the bottom left. The pointer shows the base value. The dot and numerical readout show the modulation. Drag the outer ring to adjust depth.'],
 ['The scene will not launch','Exit STORE mode before recalling a scene. GRID BAR waits for the next four-beat boundary. Turn on RUN, turn off HOLD and check TRACK LOCK.'],
 ['The last output sounds different','Each jack in row eight carries eight channels by default. A mono receiver often reads only channel one. Choose Output grouping → Mono in the module menu or use a splitter.'],
 ['Module menu and accent color','Right-click an empty area of the panel. Manual or Ctrl+F1 opens this module online. Open visual manual opens the same online guide. Accent color applies to this instance. Scale sets the shared key map. Output grouping selects Mono, Pairs, Groups of four or All on 8. Drift range selects 0 to 10 V or −5 to 5 V. Clock during freeze keeps CLK OUT running or stops it during HOLD. On the selected track, Direction changes playback order. Follow borrows the seed and mutations from another track. Clear step edits removes the written overrides. Gate voltage sets the high level from 1 to 10 V. Pitch gain scales the pitch output from 5% to 200%. Pitch offset adds −10 to +10 V in 0.1 V units. The final pitch is limited to ±10 V.'],
 ['Changing values','Drag a knob or number vertically. Right-click a standard parameter field for direct entry. In PLAY, right-click resets a value. In the grid it releases a pitch.'],
 ['Saving a patch','Save the Rack patch to keep parameters, custom scale, step edits, capture B, seed history and scenes. Playback position, mutation progress and the clipboard reset on reload.'],
 ['Scales','Choose Minor pent., Major pent., Major, Minor, Dorian, Phrygian, Lydian, Mixolydian, Locrian, Harm. minor, In-Sen, Whole tone, Chromatic or Custom.'],
 ['Rate · All ratios','/64 · /32 · /16 · /8 · /7 · /6 · 3:16 · /5 · /4 · /3 · 3:8 · /2 · 2:3 · ×1 · 5:4 · 4:3 · 3:2 · ×2 · 8:3 · ×3 · ×4 · ×5 · 16:3 · ×6 · ×7 · ×8 · ×16 · ×32 · ×64']
];
function reference(arg){
 view.innerHTML=title('Open a question or jump straight to a control on the panel.')+'<h2>Troubleshooting & settings</h2>'+extras.map(([name,body],i)=>`<details class="entry" id="f${i}"><summary>${name}</summary><p>${body}</p></details>`).join('')+'<h2>All controls</h2>'+points.map((p,i)=>[p,i]).sort(([a],[b])=>a[0].localeCompare(b[0],'en')).map(([p,i])=>`<details class="entry"><summary>${p[0]}<small>${p[1]}</small></summary><p>${p[2]} ${p[3]}</p><a href="#${section(i)}">Show on panel →</a></details>`).join('');
 if(/^f\d+$/.test(arg)&&document.getElementById(arg)){let item=document.getElementById(arg);item.open=true;requestAnimationFrame(()=>item.scrollIntoView({block:'center'}))}
}
function auditionInput(id,full,btn){
 const cancel=btn.classList.contains('playing');
 stopAudio();
 if(cancel)return;
 ctx=new AudioContext();ctx.resume();btn.classList.add('playing');
 const beat=.29,start=ctx.currentTime+.04;
 const phrase=id===64&&full?[0,0,4,4,7,7,7,4]:[0,2,4,5,7,9,7,4];
 function playNote(t,hz,length,level){
  const voice=ctx.createOscillator(),gain=ctx.createGain();
  voice.type='triangle';voice.frequency.value=hz;
  gain.gain.setValueAtTime(0,t);gain.gain.linearRampToValueAtTime(level,t+.003);
  gain.gain.exponentialRampToValueAtTime(.0001,t+length);
  voice.connect(gain).connect(ctx.destination);voice.start(t);voice.stop(t+length);
 }
 phrase.forEach((note,i)=>{
  const t=start+beat*i;
  if(id===66)playNote(t,1800,.035,.15);
  const delay=id===66&&full?(mix(mix(1+73*101+i)+6)%1000)/2000:0;
  playNote(t+beat*delay,261.625565*2**(note/12),.23,.19);
 });
 timer=setTimeout(stopAudio,2600);
}
function cv(){
 view.innerHTML=title('CV means control voltage. A cable carries a changing voltage that turns a setting up or down. Click a name to find the jack and try an example.')+`<div class="cards">${[
 ...[['Sync',0,4],['Key',4,6],['CV · Control voltage',6,10],['Performance',10,11]].map(([group,a,b])=>[group,jackMap.slice(a,b).map(([id])=>[`<a href="#all/${id}">${points[id][0]} →</a>`,points[id][1]+' · '+points[id][2]])]),
 ['Right outputs',[67,...outputIds].map(id=>[`<a href="#all/${id}">${points[id][0]} →</a>`,points[id][1]+' · '+points[id][2]])]
 ].map(([h,rows])=>`<div class="card"><h3>${h}</h3>${rows.map(([k,v])=>`<p><span class="num">${k}</span><br>${v}</p>`).join('')}</div>`).join('')}</div>
 <h2>Cable colors in the examples</h2>
 <p>Follow the signal from its source jack. The <a class="num" href="https://library.vcvrack.com/Inklen-CableColourKey/CableColourKey">Inklen Cable Colour Key</a> sits at the far left of the first row. Keys 1–4 follow Omri Cohen’s cable color convention. Signal Cult adds keys 5–8 for video. To apply the palette in Rack, enable loading colors and key mappings in Inklen and load <a download="signal cult.vcvm" href="@@PALETTE@@">signal cult.vcvm</a> from the preset menu.</p>
 <div class="cards">${[['#f3374b','Audio','Oscillators, effects and stereo outputs'],['#ffb437','Pitch','V/OCT and polyphonic chords'],['#00b56e','Modulation','DRIFT, VEL, envelopes and LFOs'],['#3695ef','Timing and gates','CLK, GATE, EOS, RUN, RST and FILL IN']].map(([color,label,examples],i)=>`<div class="card"><b><span style="display:inline-block;width:2em;border-top:4px solid ${color};vertical-align:middle"></span> ${i+1} · ${label}</b><br><small>${examples}</small></div>`).join('')}</div>
 <h2>How far does CHANCE move?</h2><div class="darkbox"><div class="controls">${[['Base',0,100,35,'%'],['Depth',-100,100,50,'%'],['CV',0,10,7,'V']].map(([n,a,b,v,u],i)=>`<label>${n}<output></output><input type="range" min="${a}" max="${b}" value="${v}" data-unit="${u}"></label>`).join('')}</div><div style="height:14px;background:#303336;position:relative;margin:20px 6px;border-radius:4px"><div id="span" style="position:absolute;background:#118571;height:100%"></div><div id="dot" style="position:absolute;top:-3px;height:20px;width:5px;background:var(--a)"></div></div><div class="num" id="value"></div></div>
 <p class="caption">At full depth, unipolar controls use 0–10 V and bipolar controls use ±5 V. Negative depth reverses the response. The result stays within the parameter range.</p>
 <h2>CHORD IN · CHRD</h2><p>Patch up to 16 pitches at 1 V/oct. FORM sorts them low to high. Free ignores the input, Nearest follows the nearest pitch class, and Bass and Voice 2 through Voice 5 follow the first five pitches plus the track octave. With fewer voices the list wraps. Pinned notes and rests keep priority. Right-click Drift and choose Chord input timing to sample on each note (default), beat or four-beat bar. <a href="#mercy/timing">Compare the three timing modes →</a> · <a href="#mercy/leading">Hear Direct and Smooth voice leading →</a></p>
 <h2>Polyphonic routing</h2><p>The CV field at the bottom left routes the eight inputs beside the knobs plus OCT (Octave) and HMNZ (Humanize). In Poly mode, channels 1–8 control the corresponding tracks. A mono signal controls all eight.</p>
 <div class="card"><div class="cap">Output grouping</div><p>Mono keeps every track separate. Pairs combines two tracks at a time in rows 2, 4, 6 and 8. Groups of four uses rows 4 and 8. All on 8 combines every channel in row 8. This applies to all five output columns.</p></div>`;
 const update=()=>{let [base,depth,volts]=$$('.controls input').map(i=>{i.previousElementSibling.textContent=i.value+' '+i.dataset.unit;return +i.value});let end=Math.max(0,Math.min(100,base+depth)),value=Math.max(0,Math.min(100,base+depth*volts/10));$('#span').style.left=Math.min(base,end)+'%';$('#span').style.width=Math.abs(base-end)+'%';$('#dot').style.left=value+'%';$('#value').textContent='Chance  '+value.toLocaleString('en-US')+' %   ·   Range '+Math.min(base,end)+'–'+Math.max(base,end)+' %'};
 $$('.controls input').forEach(i=>i.oninput=update);update()
}
function stepExercise(){
 const knobs=[['Probability',[0,5,10,15,20,25,33,40,50,60,67,75,80,90,100],50],['Gate length',[5,10,15,20,25,30,35,40,50,60,70,80,90,95,100],25],['Microtiming',Array.from({length:15},(_,i)=>(i-7)*3),-15]];
 const lab=$('.try');
 lab.className='feelLab';
 lab.innerHTML=`<div class="cap">EDIT · Listening exercise</div>
 <h3>Shape step 03</h3>
 <p>Listen for the high note in this four-step loop. Change one setting, then compare both versions.</p>
 <div class="feelDeck">
 <section id="timingStep"><h4>Timing &amp; chance</h4>
  <div class="pills">${knobs.map(([name,values,initial],i)=>`<label>${name} <select id="feel${i}">${values.map(v=>`<option value="${v}" ${v===initial?'selected':''}>${v>0&&i===2?'+':''}${v}%</option>`).join('')}</select></label>`).join('')}</div><details><summary>How it works</summary><p><b>Probability</b> replaces CHANCE for this step. At 50% the step has a fresh chance on each visit, even with a locked pitch. A written rest stays silent. Rhythm masks, skipped cycles and range limits still apply.</p><p><b>Gate length</b> sets the high time for each pulse, including repeated hits. A local value overrides ties. Patch GATE to an envelope with sustain to hear the difference.</p><p><b>Microtiming</b> moves the attack by up to 21% of a step in either direction. A nonzero value replaces Swing and Humanize. Late hits share the remaining time. Early hits use the chord already available and can shorten the preceding note. The first note after reset cannot start early. An external clock uses the last measured tempo.</p><p>Right-click a strip to restore AUTO. Choose BACK TO GRID to keep your edits. CLEAR STEP removes them along with pitch, hits and velocity. Store the scene in BANK to recall the groove.</p></details>
 </section><section id="conditions"><h4>Conditions</h4>
  <div class="pills"><label>Condition <select id="rule">${['ALWAYS','FIRST','LAST','FILL','PREV',...Array.from({length:15},(_,i)=>'EVERY '+(i+2))].map(s=>`<option>${s}</option>`).join('')}</select></label> <label><input id="fillGate" type="checkbox"> FILL on pass 4</label> <label><input id="prevRest" type="checkbox"> Rest on step 02</label></div><details><summary>How it works</summary><p>Set Probability to 100% to hear the rule on its own. Start with EVERY 2, then try PREV with and without the rest. The demo runs without FORM and extends to the first qualifying visit for intervals longer than four.</p><p><b>EDIT → FEEL → CONDITION</b> selects one rule. Right-click CONDITION to return to ALWAYS. A rule can silence a note. It cannot turn a rest into a hit.</p><p><b>FIRST and LAST</b> select the first and last bar of the current FORM part. Both apply in a one-bar part. Outside FORM, they select pass 1 and pass 4 in each group of four passes through the track direction.</p><p><b>FILL</b> lets you bring in extra hits live. Hold the FILL button or patch a gate from Atomic or another sequencer to FILL IN. Keep it at 1 V or higher across the intended attacks. Early notes check the gate before the beat.</p><p><b>PREV (previous)</b> needs a hit on the preceding step of this track in playback order. A rest or missed probability breaks the chain. Multiple hits count as one step.</p><p><b>EVERY 2–16</b> counts visits to this step, including silent visits. EVERY 3 allows visits 3, 6, 9 and so on. Reset, loading a track or recalling its scene restarts the count and clears PREV.</p></details>
 </section><section id="articulation"><h4>Articulation</h4>
  <div class="pills"><label>Dynamics <select id="dynamics">${['Normal','Accent +10','Accent +20','Accent +30','Ghost 25%','Ghost 40%','Ghost 55%'].map((name,i)=>`<option value="${i}">${name}</option>`).join('')}</select></label> <label>Flam spacing <select id="flam">${Array.from({length:16},(_,i)=>`<option value="${5*i}">${i?5*i+' ms':'Off'}</option>`).join('')}</select></label></div> <p id="artReadout"></p><details><summary>How it works</summary><p><b>EDIT → FEEL → ARTICULATION</b> changes the selected step. Try Probability 100%, ALWAYS and Accent +20 with a 30 ms flam. Switch to Ghost 40% and replay. The lab starts at 70% velocity.</p><p><b>Hear it in Rack.</b> Patch GATE to a fast envelope and use it to shape your voice. Run that voice through a second voltage-controlled amplifier (VCA). Patch VEL (velocity) to its control input. A drum module with a velocity input can take VEL directly. GATE alone carries timing and misses the dynamic contrast.</p><p><b>ACCENT</b> adds 10, 20 or 30 percentage points to the step velocity, up to 100%. <b>GHOST</b> scales it to 25%, 40% or 55%. Choose NORMAL VELOCITY to remove either adjustment. SET B stores the underlying velocity, so an accent is applied only once.</p><p><b>FLAM</b> starts with a soft hit at 40% of the adjusted velocity. The main hit follows 5–75 milliseconds later. With several HITS only the first gets a flam. Both hits share one condition and probability decision. Drift shortens the gap to at most 40% of the available first pulse interval and skips the grace hit if fewer than five samples fit. FLAM overrides a tie on this step. Select OFF to keep just the dynamics.</p><p>Right-click a dynamics or spacing pad to clear that setting. Right-click ARTICULATION to clear both. BACK TO FEEL keeps your choices.</p></details>
 </section></div>
 <details id="phrasing"><summary>Phrasing · Ratchets, legato &amp; glide</summary>
 <div class="phraseFields">
 ${['Minimum hits','Maximum hits'].map((name,k)=>`<label>${name}<select id="count${k}">${Array.from({length:8},(_,i)=>`<option>${i+1}</option>`).join('')}</select></label>`).join('')}
 <label>Spacing<select id="spacing"><option>Even</option><option>Faster</option><option>Slower</option></select></label>
 <label>Glide into step<select id="glide">${[0,5,10,20,30,50,75,100,150,200,300,500].map(ms=>`<option value="${ms}">${ms?ms+' ms':'Off'}</option>`).join('')}</select></label>
 <label><input id="legato" type="checkbox"> Legato to next</label>
 </div>
 <output id="hitPreview"></output>
 <details><summary>How it works</summary>
 <p>In EDIT, select a step and open FEEL → PHRASING. Set probability to 100% in the lab. Try 2–5 hits with Faster spacing, then switch to Slower. Each visit picks a repeat count within the range. Equal limits give a fixed count. In Rack, AUTO returns control to HITS or the track ratchet setting.</p>
 <p>LEGATO TO NEXT holds the last gate into the next sounding step without a new attack. A rest ends the connection. In this example step 03 connects to 04. Try one hit and compare the two attacks with legato off and on.</p>
 <p>GLIDE INTO STEP slides pitch from the last played note. Set it to 100 ms on step 03. The glide starts with its first hit and continues across repeats. In Rack, switch on legato on step 02 for a continuous transition into 03. The first note after reset starts directly at pitch.</p>
 <p>Right-click PHRASING to reset this group. Articulation and conditions stay in place.</p></details></details>
 <div class="feelTransport"><button id="straight">▶ Original</button><button id="changed">▶ With edits</button><button id="feelStop">■ Stop</button>
 <output id="feelResult" aria-live="polite">Ready</output></div>`;
 function hitCount(visit){
  const min=Number($('#count0').value),max=Number($('#count1').value);
  return min+mix(0x5d8201+2*997+visit*65537)%(max-min+1);
 }
 function previewHits(e){
  if(Number($('#count0').value)>Number($('#count1').value)){
   const other=e.target.id==='count0'?'#count1':'#count0';$(other).value=e.target.value;
  }
  $('#hitPreview').textContent='Hits over four passes · '+[0,1,2,3].map(hitCount).join(' · ');
 }
 $('#count0').onchange=$('#count1').onchange=previewHits;previewHits();
 function readArt(){
  const d=Number($('#dynamics').value),gap=Number($('#flam').value);
  const velocity=d<=3?70+10*d:Math.round(70*(25+15*(d-4))/100);
  $('#artReadout').textContent='Step 03 · VEL '+(gap?(velocity*.04).toFixed(2)+' V → '+gap+' ms → ':'')+(velocity*.1).toFixed(1)+' V';
  return {velocity,gap};
 }
 $('#dynamics').onchange=$('#flam').onchange=readArt;readArt();
 function play(edited){
  stopAudio();ctx=new AudioContext();ctx.resume();
  const [chance,gate,shift]=edited?knobs.map((_,i)=>Number($('#feel'+i).value)):[100,55,0];
  const rule=edited?$('#rule').value:'ALWAYS',interval=Number(rule.split(' ')[1])||0;
  $(edited?'#changed':'#straight').setAttribute('aria-pressed','true');
  const art=readArt(),baseTime=ctx.currentTime+.05;
  let glideStart=0,skipNext=false;
  const glide=edited?Number($('#glide').value)/1000:0;
  function strike(i,t,duration,velocity,grace,join=0){
   const osc=ctx.createOscillator(),amp=ctx.createGain(),level=.002*velocity;
   const frequency=[146.83,220,440,174.61][i%4];
   if(i%4===2&&glide){
    const from=rest?146.83:220;
    const pitch=time=>from*Math.pow(440/from,Math.min(1,(time-glideStart)/glide));
    osc.frequency.setValueAtTime(pitch(t),t);
    const until=Math.min(glideStart+glide,join||t+duration);
    if(until>t)osc.frequency.exponentialRampToValueAtTime(pitch(until),until);
   }else osc.frequency.value=frequency;
   if(join)osc.frequency.setValueAtTime(174.61,join);
   osc.type='triangle';osc.connect(amp);amp.connect(ctx.destination);
   const end=t+duration,release=grace?.002:.05;
   amp.gain.setValueAtTime(0,t);amp.gain.linearRampToValueAtTime(level,t+Math.min(.002,duration*.5));
   amp.gain.setValueAtTime(level,end);amp.gain.exponentialRampToValueAtTime(.0001,end+release);
   osc.start(t);osc.stop(end+release+.001);
  }
  const beats=[],step=.32,passes=Math.max(4,interval),rest=edited&&$('#prevRest').checked;
  for(let i=0;i<passes*4;i++){
   if(skipNext){skipNext=false;continue;}
   if(rest&&i%4===1)continue;
   const high=i%4===2;
   if(high){
    const visit=Math.floor(i/4)+1;
    const allowed=interval?visit%interval===0:({ALWAYS:true,FIRST:visit===1,LAST:visit===4,FILL:visit===4&&$('#fillGate').checked,PREV:!rest})[rule];
    const hit=allowed&&mix(0xb871+2*997+(i+1)*65537)%100<chance;
    beats.push(hit?'hit':'rest');if(!hit)continue;
   }
   const t=baseTime+step*(i+(high?shift/100:0));
   const span=step*(high?1-Math.max(0,shift)/100:1);
   if(!edited||!high){strike(i,t,step*.55,70,false);continue;}
   glideStart=t;
   const count=hitCount(Math.floor(i/4)),shape=[0,.6,-.6][$('#spacing').selectedIndex];
   const edge=u=>t+span*(u+shape*u*(1-u));
   for(let j=0;j<count;j++){
    const start=edge(j/count),length=edge((j+1)/count)-start;
    const gap=j?0:Math.min(length*.4,art.gap/1000);
    if(gap)strike(i,start,gap*.45,art.velocity*.4,true);
    const join=j===count-1&&$('#legato').checked?baseTime+step*(i+1):0;
    const duration=join?join+step*.55-start-gap:(length-gap)*gate/100;
    strike(i,start+gap,duration,art.velocity,false,join);
    if(join)skipNext=true;
   }
  }
  $('#feelResult').textContent='Step 03 across '+passes+' passes — '+beats.join(' · ');
  timer=setTimeout(stopAudio,passes*4*step*1000+380);
 }
 $('#straight').onclick=()=>play(false);$('#changed').onclick=()=>play(true);$('#feelStop').onclick=stopAudio;
}
function render(){
 view.querySelectorAll("audio").forEach(a=>a.pause());stopAudio();const hash=location.hash.slice(1);const [key,arg]=(hash==='range'?'mercy/range':hash).split('/');page=Math.max(0,pages.indexOf(key));hideNav();links();scrollTo(0,0);
 if(page<chapters.length)panel(arg);else [patch,lab,()=>arrangement(0),()=>arrangement(1),()=>arrangement(2),vespers,relayChapter,blacker,druckkammer,mercy,()=>recordChapter(0),()=>recordChapter(1),()=>recordChapter(2),ensembleLab,walk,cv,reference][page-chapters.length](arg);
 const recordIndex=records.findIndex(r=>r.slug===key);
 if(recordIndex>=0||['patch','scenes','canon','response','vespers','blacker','druckkammer','mercy','relay','lab'].includes(key)){
  const tracks=['blacker','druckkammer','mercy'].includes(key);
  const links=[['MindMeldModular','PatchMaster','PatchMaster'],['Stoermelder-P1','Glue','GLUE'],['Stoermelder-P1','Goto','GOTO'],['Inklen-CableColourKey','CableColourKey','Inklen Cable Colour Key'],['SurgeXTRack','SurgeXTOSCFM2','Surge XT FM2'],['PUNOVintage','SWIRL','PUNO SWIRL'],['PUNOVintage','KELVORDIST','PUNO KELVOR DIST'],...['CV','CRV','ATN'].map(id=>['Atomic',id,'Atomic '+id]),['Atomic','SEQ','Atomic SEQ'],['Atomic','QNT','Atomic QNT'],['Core','AudioInterface2','Audio 2'],...['VCO','ADSR','VCA-1','VCF','Mixer','VCMixer','Delay','Pulses'].map((m,i)=>['Fundamental',m,['VCO','ADSR','VCA','VCF','Mix','VCA Mix','Delay','Pulses'][i]]),['Valley','Plateau','Plateau'],...['Trummor','Trummor2','TrummorFM'].map((m,i)=>['VultModulesFree',m,['Trummor','Trummor 2','Trummor FM'][i]])];
  const required=new Set((recordIndex>=0?[ensemblePatches[recordIndex]]:key==='patch'?patches:key==='lab'?[]:key==='relay'?[relayPatch]:[tracks?(key==='blacker'?songPatch:key==='mercy'?mercyPatch:pressurePatch):patches[page-8]]).flatMap(p=>p.modules.map(m=>m.plugin+'/'+m.model)));
  if(key==='lab')['MindMeldModular/PatchMaster','Stoermelder-P1/Glue','Stoermelder-P1/Goto','Inklen-CableColourKey/CableColourKey','Core/AudioInterface2','Fundamental/VCO','Fundamental/VCA-1','Fundamental/ADSR'].forEach(id=>required.add(id));
  view.insertAdjacentHTML('beforeend',`<section class="library card"><div class="cap">Rack modules · VCV Library</div><p>Select a device in Audio 2. Press Shift+1 to find PatchMaster, then RUN once to start from the first beat. RST restarts playback on the next beat. Peach labels mark the voices and mixers. Yellow labels mark timing and modulation. ${required.has('Fundamental/Pulses')?'Shift+2 jumps to Drums, Shift+3 to the drum voices and Shift+4 to the drum bus. ':''}Audio 2 comes with Rack. Install Drift and the other modules used in this example${key==='patch'?' collection':''}.</p>${links.filter(([p,m])=>required.has(p+'/'+m)).map(([p,m,n])=>`<a href="https://library.vcvrack.com/${p}/${m}">${n} ↗</a>`).join(' · ')}</section>`);
 }
 view.insertAdjacentHTML('beforeend',`<footer class="next"><a href="#${pages[(page+pages.length-1)%pages.length]}">← ${titles[(page+pages.length-1)%pages.length]}</a><a href="#${pages[(page+1)%pages.length]}">${titles[(page+1)%pages.length]} →</a></footer>`)
}
window.onhashchange=render;render()
