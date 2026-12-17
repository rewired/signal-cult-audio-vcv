const pages=['all','edit','play','bank','key','form','patch','lab','scenes','canon','response','vespers','blacker','druckkammer','walk','cv','ref'];
const titles=[...chapters.map(c=>c[1]),'First patch','Melody lab',...exampleNames,'Blacker Vespers','Druckkammer','Playback directions','CV & outputs','Reference'];
const view=$('#view');
let page=0,light=false,plain=false,zoom=false,selected=0;
function download(p,name){
 const link=document.createElement('a'),url=URL.createObjectURL(new Blob([JSON.stringify(p,null,2)],{type:'application/json'}));
 link.href=url;link.download=name+'.vcv';document.body.append(link);link.click();link.remove();setTimeout(()=>URL.revokeObjectURL(url),2000)
}
function go(hash){if(location.hash==='#'+hash)render();else location.hash=hash}
function links(){
 $('#nav').innerHTML=pages.map((key,i)=>`${i===0?'<h4>Explore the panel</h4>':i===6?'<h4>Hands-on</h4>':i===8?'<h4>Example patches</h4>':i===12?'<h4>Full tracks</h4>':i===14?'<h4>Reference</h4>':''}<a class="${page===i?'current':''}" href="#${key}" ${page===i?'aria-current="page"':''}><span>${String(i+1).padStart(2,'0')}</span>${titles[i]}</a>`).join('')
}
function section(id){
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
 view.innerHTML=title(c[2])+`<div class="tools"><div class="group">${chapters.map((a,i)=>`<button class="${i===page?'selected':''}" onclick="go('${pages[i]}')">${a[0]}</button>`).join('')}</div>
 <div class="group"><button id="theme"></button><button id="pins"></button><button id="size"></button></div></div>
 <div class="tour"><div style="min-width:0"><div class="viewport"><div class="board"><img alt="Drift in VCV Rack, view ${c[0]}" draggable="false"></div></div><div class="caption">Click a number, jack or knob to explore it. Use the six buttons along the bottom to switch views.</div></div>
 <section class="guide" aria-live="polite"></section></div>
 <div class="try"><div class="cap">Try this</div><p>${c[3]}</p>${page===3?'<button style="margin-top:8px" onclick="download(patches[0],\'Drift - Four Scenes\')">↓ Four Scenes.vcv</button>':''}</div>
 <h2>Explore the controls</h2><div class="pills">${[...list,...common].map(a=>shortcut(a[0])).join('')}</div>`;
 if(page===5){
  const demo=document.createElement('button');demo.textContent='↓ Call and Response.vcv';
  demo.onclick=()=>download(patches[2],'Drift - Call and Response');$('.try').append(demo);
  const audition=document.createElement('button');audition.textContent='▶ Try FORM in the lab';audition.style.marginLeft='6px';
  audition.onclick=()=>go('lab');$('.try').append(audition);
 }
 const b=$('.board');
 function hot([id,x,y,w,h],pin,tab=false){
  const button=document.createElement('button');button.className='hot';let name=tab?chapters[id][0]:points[id][0];
  button.title=name;button.setAttribute('aria-label',name);
  button.style.cssText=`left:${x/6.9}%;top:${y/3.8}%;width:${w/6.9}%;height:${h/3.8}%`;
  if(pin)button.innerHTML=`<span class="pin">${pin}</span>`;
  if(!tab)button.dataset.id=id;
  button.onclick=()=>tab?go(pages[id]):choose(id,button);
  b.append(button)
 }
 list.forEach((v,i)=>hot(v,i+1));
 common.forEach(v=>hot(v));
 for(let i=0;i<chapters.length;i++)hot([i,328+i*32,357,32,22],null,true);
 if(page)for(let i=3;i<7;i++)hot(tour[0][i]);
 if(page>1)hot([26,152,50,126,24]);
 if(page===4)hot([33,276,51,73,21]);
 if(page){hot([26,356,50,23,23]);b.lastChild.onclick=()=>go('all');b.lastChild.title='Back to overview'}
 for(let i=1;i<8;i++){
  if(page===0){hot([0,149,48+i*38,190,36]);hot([2,341,54+i*38,39,23])}
  hot([20,519,49+i*38,64,34]);hot([21,583,49+i*38,96,34])
 }
 hot([19,481,3,37,43]);
 function choose(id,source){
  selected=id;let pos=list.findIndex(a=>a[0]===id),p=points[id];
  $$('.hot[data-id]').forEach(x=>x.classList.toggle('hit',Number(x.dataset.id)===id&&x===(source||$('.hot[data-id="'+id+'"]'))));
  $('.guide').innerHTML=`<div class="cap">${pos<0?'Panel · Detail':c[0]+' &nbsp; / &nbsp; Stop '+(pos+1)}</div><h2>${p[0]}</h2><div class="num">${p[1]}</div><p>${p[2]}</p><div class="tip">${p[3]}</div><div class="row"><button id="prev" aria-label="Previous stop">←</button><span>${pos<0?'Tour':(pos+1)+' / '+list.length}</span><button id="next">${pos<0?'Back to tour':pos===list.length-1?'Start over':'Next'} →</button></div>`;
  const move=d=>{const next=list[pos<0?0:(pos+d+list.length)%list.length][0];choose(next);$('.hot.hit')?.scrollIntoView({block:'nearest',inline:'nearest',behavior:'smooth'})};
  $('#prev').onclick=()=>move(-1);$('#next').onclick=()=>move(1);
  const v=$('.viewport'),hit=$('.hot.hit');
  if(hit&&v.scrollWidth>v.clientWidth)v.scrollLeft=hit.offsetLeft+hit.offsetWidth/2-v.clientWidth/2;
  if(innerWidth<800&&$('.guide').getBoundingClientRect().top>innerHeight-65)$('.guide').scrollIntoView({block:'center'});
 }
 function update(){
  $('.board img').src=images[page+(light?chapters.length:0)];
  b.classList.toggle('plain',plain);$('.viewport').classList.toggle('zoom',zoom);
  $('#theme').textContent=light?'Dark':'Light';$('#pins').textContent=plain?'Show pins':'Hide pins';$('#size').textContent=zoom?'1:1':'Zoom +';
 }
 $('#theme').onclick=()=>{light=!light;update()};$('#pins').onclick=()=>{plain=!plain;update()};
 $('#size').onclick=()=>{zoom=!zoom;update();$('.hot.hit')?.scrollIntoView({block:'nearest',inline:'nearest'})};
 update();choose(points[arg]?Number(arg):list[0][0]);
}
function patch(){
 view.innerHTML=title('Drift sends pitch, gates and motion. Add an oscillator, an envelope and a VCA to hear the first track.')+`
 <div class="patchbox"><img src="${rackImages[0]}" alt="Four Scenes with seven Drift voices, two delays and Plateau"></div>
 <div class="try"><b>Before you play</b><p>Listen here without installing anything. For the Rack patches, install Signal Cult Audio Drift @@VERSION@@, VCV Free (Fundamental) and Valley for Plateau. Select your device in AUDIO and start at low volume.</p></div>
 <div class="cards patches">${exampleNames.map((name,i)=>`<section class="card vesper"><div class="cap">Patch 0${i+1} · VCV Free + Valley</div><h3>${name}</h3><p>${albums[i].intro}</p><div id="mix${i}"></div></section>`).join('')}</div>
 <a class="try fullSong" href="#blacker"><div class="cap">Full track · 4:00 · VCV Free + Valley + Vult Modules Free</div><h3>Blacker Vespers</h3>Hear the four-minute arrangement with two Drifts and five drum voices. Follow the bass and drums bar by bar, then download the Rack patch, FLAC and bass MIDI. <b>Open the track →</b></a>
 <a class="try fullSong" href="#druckkammer"><div class="cap">Full track · 3:56 · VCV Free + Valley + Vult Modules Free</div><h3>Druckkammer</h3>Build a 130 BPM techno groove. Follow the shifting 15-step metal pattern and loop the drop to study the bass, drums and acid line. <b>Open the track →</b></a>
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
 ['Module menu and accent color','Right-click an empty area of the panel. Manual or Ctrl+F1 opens this module online. Open visual manual reads the bundled copy offline. Accent color applies to this instance. Scale sets the shared key map. Output grouping selects Mono, Pairs, Groups of four or All on 8. Drift range selects 0 to 10 V or −5 to 5 V. Clock during freeze keeps CLK OUT running or stops it during HOLD. On the selected track, Direction changes playback order. Follow borrows the seed and mutations from another track. Clear step edits removes the written overrides. Gate voltage sets the high level from 1 to 10 V. Pitch gain scales the pitch output from 5% to 200%. Pitch offset adds −10 to +10 V in 0.1 V units. The final pitch is limited to ±10 V.'],
 ['Changing values','Drag a knob or number vertically. Right-click a standard parameter field for direct entry. In PLAY, right-click resets a value. In the grid it releases a pitch.'],
 ['Saving a patch','Save the Rack patch to keep parameters, custom scale, step edits, capture B, seed history and scenes. Playback position, mutation progress and the clipboard reset on reload.'],
 ['Scales','Choose Minor pent., Major pent., Major, Minor, Dorian, Phrygian, Lydian, Mixolydian, Locrian, Harm. minor, In-Sen, Whole tone, Chromatic or Custom.'],
 ['Rate · All ratios','/64 · /32 · /16 · /8 · /7 · /6 · 3:16 · /5 · /4 · /3 · 3:8 · /2 · 2:3 · ×1 · 5:4 · 4:3 · 3:2 · ×2 · 8:3 · ×3 · ×4 · ×5 · 16:3 · ×6 · ×7 · ×8 · ×16 · ×32 · ×64']
];
function reference(arg){
 view.innerHTML=title('Open a question or jump straight to a control on the panel.')+'<h2>Troubleshooting & settings</h2>'+extras.map(([name,body],i)=>`<details class="entry" id="f${i}"><summary>${name}</summary><p>${body}</p></details>`).join('')+'<h2>All controls</h2>'+points.map((p,i)=>[p,i]).sort(([a],[b])=>a[0].localeCompare(b[0],'en')).map(([p,i])=>`<details class="entry"><summary>${p[0]}<small>${p[1]}</small></summary><p>${p[2]} ${p[3]}</p><a href="#${section(i)}">Show on panel →</a></details>`).join('');
 if(/^f\d+$/.test(arg)&&document.getElementById(arg)){let item=document.getElementById(arg);item.open=true;requestAnimationFrame(()=>item.scrollIntoView({block:'center'}))}
}
function cv(){
 view.innerHTML=title('The left column modulates the track selected in the CV field at the bottom. You can edit a different track in the center display.')+`<div class="cards">${[
 ['Top inputs',[['CLK IN / RST','CLK IN takes one rising edge per beat. RST arms a return to the first step and the start of FORM on the next active clock edge.'],['ALL / HOLD','Trigger new seeds or hold voices with a gate.'],['SEED','0–10 V selects 0–999 on the track being edited.'],['ROOT','1 V per octave, 0 V = C. Octaves wrap to the root note.'],['WT','10 V adds 100 percentage points.'],['OCT','±5 V adds up to ±3 octaves.'],['HMNZ','10 V adds 100 percentage points to Humanize.']]],
 ['Right outputs',[['CLK OUT','0/10 V, high for half a beat.'],['V/OCT','1 V per octave. Adjust gain and offset per track.'],['GATE','Adjustable from 1 to 10 V. Duration is relative to each hit.'],['DRIFT','Smooth motion. Choose 0–10 V or ±5 V in the menu.'],['EOS','10 V for half a step after each track length.'],['VEL','0–10 V. Holds the velocity of the last hit.']]]
 ].map(([h,rows])=>`<div class="card"><h3>${h}</h3>${rows.map(([k,v])=>`<p><span class="num">${k}</span><br>${v}</p>`).join('')}</div>`).join('')}</div>
 <h2>How far does CHANCE move?</h2><div class="darkbox"><div class="controls">${[['Base',0,100,35,'%'],['Depth',-100,100,50,'%'],['CV',0,10,7,'V']].map(([n,a,b,v,u],i)=>`<label>${n}<output></output><input type="range" min="${a}" max="${b}" value="${v}" data-unit="${u}"></label>`).join('')}</div><div style="height:14px;background:#303336;position:relative;margin:20px 6px;border-radius:4px"><div id="span" style="position:absolute;background:#118571;height:100%"></div><div id="dot" style="position:absolute;top:-3px;height:20px;width:5px;background:var(--a)"></div></div><div class="num" id="value"></div></div>
 <p class="caption">At full depth, unipolar controls use 0–10 V and bipolar controls use ±5 V. Negative depth reverses the response. The result stays within the parameter range.</p>
 <h2>Polyphonic routing</h2><p>The CV field at the bottom left routes the eight inputs beside the knobs plus OCT and HMNZ. In Poly mode, channels 1–8 control the corresponding tracks. A mono signal controls all eight.</p>
 <div class="card"><div class="cap">Output grouping</div><p>Mono keeps every track separate. Pairs combines two tracks at a time in rows 2, 4, 6 and 8. Groups of four uses rows 4 and 8. All on 8 combines every channel in row 8. This applies to all five output columns.</p></div>`;
 const update=()=>{let [base,depth,volts]=$$('.controls input').map(i=>{i.previousElementSibling.textContent=i.value+' '+i.dataset.unit;return +i.value});let end=Math.max(0,Math.min(100,base+depth)),value=Math.max(0,Math.min(100,base+depth*volts/10));$('#span').style.left=Math.min(base,end)+'%';$('#span').style.width=Math.abs(base-end)+'%';$('#dot').style.left=value+'%';$('#value').textContent='Chance  '+value.toLocaleString('en-US')+' %   ·   Range '+Math.min(base,end)+'–'+Math.max(base,end)+' %'};
 $$('.controls input').forEach(i=>i.oninput=update);update()
}
function render(){
 view.querySelectorAll("audio").forEach(a=>a.pause());stopAudio();const [key,arg]=location.hash.slice(1).split('/');page=Math.max(0,pages.indexOf(key));hideNav();links();scrollTo(0,0);
 if(page<chapters.length)panel(arg);else [patch,lab,()=>arrangement(0),()=>arrangement(1),()=>arrangement(2),vespers,blacker,druckkammer,walk,cv,reference][page-chapters.length](arg);
 if(['patch','scenes','canon','response','vespers','blacker','druckkammer','lab'].includes(key)){
  const tracks=['blacker','druckkammer'].includes(key);
  const links=[['Core','AudioInterface2','Audio 2'],...['VCO','ADSR','VCA-1','VCF','Mixer','VCMixer','Delay','Pulses'].map((m,i)=>['Fundamental',m,['VCO','ADSR','VCA','VCF','Mix','VCA Mix','Delay','Pulses'][i]]),['Valley','Plateau','Plateau'],...['Trummor','Trummor2','TrummorFM'].map((m,i)=>['VultModulesFree',m,['Trummor','Trummor 2','Trummor FM'][i]])];
  const required=new Set((key==='patch'?patches:key==='lab'?[]:[tracks?(key==='blacker'?songPatch:pressurePatch):patches[page-8]]).flatMap(p=>p.modules.map(m=>m.plugin+'/'+m.model)));
  if(key==='lab')['Core/AudioInterface2','Fundamental/VCO','Fundamental/VCA-1','Fundamental/ADSR'].forEach(id=>required.add(id));
  view.insertAdjacentHTML('beforeend',`<section class="library card"><div class="cap">Rack modules · VCV Library</div><p>Audio 2 comes with Rack. Install Drift and the other modules used in this example${key==='patch'?' collection':''}.</p>${links.filter(([p,m])=>required.has(p+'/'+m)).map(([p,m,n])=>`<a href="https://library.vcvrack.com/${p}/${m}">${n} ↗</a>`).join(' · ')}</section>`);
 }
 view.insertAdjacentHTML('beforeend',`<footer class="next"><a href="#${pages[(page+pages.length-1)%pages.length]}">← ${titles[(page+pages.length-1)%pages.length]}</a><a href="#${pages[(page+1)%pages.length]}">${titles[(page+1)%pages.length]} →</a></footer>`)
}
window.onhashchange=render;render()
