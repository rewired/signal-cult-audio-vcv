const mix=x=>{x^=x>>>16;x=Math.imul(x,0x7feb352d);x^=x>>>15;x=Math.imul(x,0x846ca68b);return (x^(x>>>16))>>>0};
const wrap=(x,n)=>(x%n+n)%n;
const scales=[[0,3,5,7,10],[0,2,4,7,9],[0,2,4,5,7,9,11],[0,2,3,5,7,8,10],[0,2,3,5,7,9,10]];
const pitchNames=['C','C#','D','D#','E','F','F#','G','G#','A','A#','B'];
function tone(seed,i,mode,chance,hits,length=16){
 const h=mix(1+seed*101+i),s=scales[mode],n=s.length,d=h%(2*n+1)-n;
 return {pitch:s[wrap(d,n)]+12*Math.floor(d/n),on:hits?(i*hits)%length<hits:mix(h+4)%100<chance}
}
const roleNames=['Free','Triad','Root','Third','Fifth'];
const replyNames=['Off','Echo','Rise','Fall','Mirror','Reverse'];
const blockSizes=[2,4,8,16];
function snapPitch(p,s){
 let best=999;
 for(const v of s){const delta=wrap(v-p+6,12)-6;if(Math.abs(delta)<Math.abs(best))best=delta}
 return p+best
}
function formChord(s,degree){
 return degree?[0,2,4].map(k=>s[(degree-1+k)%s.length]):[]
}
function chordName(s,degree){
 const c=formChord(s,degree);
 if(!c.length)return 'Free';
 const intervals=c.map(v=>wrap(v-c[0],12)).join(',');
 const quality={'0,4,7':'','0,3,7':'m','0,3,6':'dim','0,4,8':'aug'}[intervals];
 return quality===undefined?c.map(k=>pitchNames[k]).join(' '):pitchNames[c[0]]+quality
}
const trackLength=v=>v.span===16?32:16;
function formNote(track,i,mode,degree,settings){
 const s=scales[mode],{role,reply,span}=settings;
 const raw=j=>tone(track.seed,j,mode,track.chance,track.hits,trackLength(settings));
 const base=j=>{const pin=track.locks.get(j);return pin?.on?snapPitch(pin.pitch,s):raw(j).pitch+track.oct*12};
 const pin=track.locks.get(i);
 if(pin)return {pitch:snapPitch(pin.pitch,s),on:pin.on};
 let {pitch,on}=raw(i);pitch+=track.oct*12;
 if(reply&&Math.floor(i/span)%2){
  const first=i-i%(2*span);
  pitch=base(first+(reply===5?span-1-i%span:i%span));
  if(reply===2||reply===3){
   const pc=wrap(pitch,12),to=s.indexOf(pc)+(reply===2?2:-2);
   pitch+=s[wrap(to,s.length)]-pc+12*Math.floor(to/s.length)
  }
  if(reply===4)pitch=snapPitch(2*base(first)-pitch,s)
 }
 if(role&&degree){
  let best=999;
  formChord(s,degree).forEach((v,k)=>{
   if(role!==1&&role!==k+2)return;
   const d=wrap(v-pitch+6,12)-6;if(Math.abs(d)<Math.abs(best))best=d
  });
  pitch+=best
 }
 return {pitch,on}
}
function labPatch(state){
 const {scenes,voices,parts,bpm,mode,enabled,loop}=state;
 const p=JSON.parse(JSON.stringify(@@LABPATCH@@)),m=p.modules[0];
 // Use Rack's packed scene layout, with eight tracks and ten global values.
 const bank=scenes.map(pair=>{
  const data=m.data.scenes[0].slice();
  pair.forEach((v,t)=>{
   const at=164*t;
   const cells=Array(128).fill(0);
   for(const [j,a] of v.locks)cells[j]=a.on?128+a.pitch:1;
   const controls=[v.chance,0,0,55,0,0,0,0,v.seed,trackLength(voices[t]),17,0,v.oct,0,0,0,+voices[t].mute,10,100,0];
   data.splice(at,164,...controls,...Array(8).fill(100),0,1,v.hits,0,80,0,0,0,...cells)
  });
  data.splice(8*164,10,bpm,0,mode,0,0,0,1193,1,3,0);
  return data
 });
 const initial=bank[state.start],params=new Map([[0,0],[2,0],[5,bpm],[7,mode],[307,5],[308,+enabled],[309,+loop]]);
 const steps=[];
 voices.forEach((v,t)=>{
  const at=t*164;
  for(let k=0;k<28;k++)params.set(16+28*t+k,initial[at+k]);
  for(let k=0;k<8;k++)params.set(243+8*t+k,initial[at+28+k]);
  steps.push(initial.slice(at+36,at+164).concat(Array(8).fill(-1)));
  params.set(334+t,v.role);params.set(342+t,v.reply);params.set(350+t,blockSizes.indexOf(v.span))
 });
 parts.forEach(({scene,bars,degree},i)=>{params.set(310+i,scene);params.set(318+i,bars);params.set(326+i,degree)});
 m.version='@@ABI@@';m.data={steps,scenes:bank};m.params=Array.from(params,([id,value])=>({id,value}));
 return p
}
let ctx=null,timer=null,seq=0;
function stopAudio(){
 $$('.feelTransport [aria-pressed]').forEach(b=>b.removeAttribute('aria-pressed'));
 clearTimeout(timer);timer=null;
 if(ctx){ctx.close().catch(()=>{});ctx=null}
 if($('#listen'))$('#listen').textContent='▶ Listen';
 $$('.playing').forEach(b=>b.classList.remove('playing'))
}
document.addEventListener('visibilitychange',()=>{if(document.hidden)stopAudio()});
let labSession=null;
function lab(){
 const state=labSession??{
  mode:2,bpm:102,enabled:true,loop:true,start:0,
  scenes:Array.from({length:8},(_,k)=>[
   {seed:[73,259,408,17,133,503,642,860][k],chance:88,hits:k%2?11:0,oct:0,locks:new Map()},
   {seed:180+23*k,chance:100,hits:k%2?5:4,oct:-1,locks:new Map()}
  ]),
  voices:[{role:1,span:4,reply:2,mute:false},{role:2,span:4,reply:0,mute:false}],
  parts:Array.from({length:8},(_,i)=>({scene:[1,1,2,2][i]||0,bars:i<4?2:1,degree:[1,6,4,5][i]||0}))
 };
 labSession=state;
 let track=0,scene=0,part=-1,bar=1,step=0,degree=0,nextTime=0;
 const settings=()=>state.voices[track],current=()=>state.scenes[scene][track];
 const note=(i,t=track)=>formNote(state.scenes[scene][t],i,state.mode,degree,state.voices[t]);
 const options=items=>items.map((x,i)=>`<option value="${i}">${x}</option>`).join('');
 const ranges=[['seed','Seed',0,999],['chance','Chance',0,100],['hits','Euclid',0,16],['bpm','BPM',40,200]];
 view.innerHTML=title('Build a two-voice arrangement. Listen to the melody and bass, then give each track a different reply to its opening phrase.')+`
 <div class="darkbox lab">
 <div class="row"><div class="group"><button class="action" id="listen">▶ Listen</button><button id="restart">↶ Start over</button><button id="chain">Chain on</button><button id="loop">Loop</button></div>
 <div class="group"><select id="labScale" aria-label="Scale">${options(['C minor pent.','C major pent.','C major','C minor','C Dorian'])}</select><a href="#form" class="exercise-value">FORM ↗</a></div></div>
 <div class="formRead"><b id="chord"></b><span id="tones"></span><span id="progress"></span></div>
 <div id="parts"></div>
 <div class="caption">Read each column from top to bottom. A dash keeps the current scene or leaves the harmony free. Empty parts are skipped.</div>
 <div class="row voicebar"><div class="group"><button id="lead">01 Melody</button><button id="bass">02 Bass</button><button id="mute">Mute</button></div>
 <label>Scene <select id="scene" aria-label="Audition scene">${options(state.scenes.map((_,i)=>'0'+(i+1)))}</select></label></div>
 <div class="voiceOpts">${[['role','Role',roleNames],['span','Steps',blockSizes],['reply','Reply',replyNames]].map(([id,title,items])=>`<label>${title}<select id="${id}">${options(items)}</select></label>`).join('')}</div>
 <div class="row labLegend"><span><i></i> Call &nbsp; <i></i> Reply</span><span id="phrase"></span></div>
 <div class="grid"></div>
 <div class="row"><span id="locks" class="caption"></span><div class="group"><button id="roll">↻ New seed</button><button id="release">Unpin all</button></div></div>
 <div class="controls">${ranges.map(([key,name,min,max])=>`<label>${name}<output></output><input id="lab-${key}" type="range" min="${min}" max="${max}"></label>`).join('')}</div>
 </div>
 <div class="row" style="margin-top:16px"><div id="trackSize" class="exercise-value">2 tracks · 16 steps · ×2</div><button id="save" class="action">↓ Save Rack patch</button></div>
 <div class="try"><div class="cap">Try this</div><p>Press Listen. On Melody, switch Role to Free and compare Rise, Mirror and Reverse. Then choose Triad and listen for the bass to mark each chord change. Set Bars to 1 for faster changes.</p></div>
 <h2>From the lab to Rack</h2><p class="dim">Choose a scene to audition it on its own. This switches the chain off. Seed, Chance, Euclid and pins belong to that scene and track. Role, Steps, Reply and mute follow the track across scenes. Scale and tempo apply to all scenes. The bass starts one octave lower. Selecting 16 steps gives that track 32 steps for a full call and reply. Your changes stay in this tab until you reload.</p>
 <p class="dim">The patch includes both voices, eight editable scenes and your FORM settings. Install the linked modules, choose an audio device and press RUN on PatchMaster. The browser uses soft synth tones. Rack uses two oscillators, envelopes and VCAs, so the timbre differs.</p>`;
 const fields=[['scene','Scene',8],['bars','Bars',16],['degree','Degree',12]];
 $('#parts').innerHTML='<span class="cap">Part</span>'+state.parts.map((_,i)=>`<b>${i+1}</b>`).join('')+fields.map(([name,label,max])=>
  `<span>${label}</span>`+state.parts.map((p,i)=>`<select aria-label="Part ${i+1} ${label}" data-part="${i}" data-field="${name}">${Array.from({length:max+1},(_,n)=>n||name!=='bars'?`<option value="${n}">${n||'–'}</option>`:'').join('')}</select>`).join('')
 ).join('');
 function preview(){
  const s=scales[state.mode],v=settings(),a=current(),count=trackLength(v);
  $('#chord').textContent=chordName(s,degree);
  $('#tones').textContent=formChord(s,degree).map(n=>pitchNames[n]).join(' · ');
  $('#progress').textContent=part<0?'Scene '+(scene+1)+' · No active part':`Part ${part+1} / 8   ·   Bar ${bar} / ${state.parts[part].bars}`;
  for(const [id,active,text] of [['chain',state.enabled,'Chain '+(state.enabled?'on':'off')],['loop',state.loop,state.loop?'Loop':'Once'],['lead',!track,'01 Melody'],['bass',!!track,'02 Bass'],['mute',v.mute,v.mute?'Unmute':'Mute']]){
   const b=$('#'+id);b.textContent=text;b.classList.toggle('selected',!!active);b.setAttribute('aria-pressed',String(!!active))
  }
  $$('#parts select').forEach(el=>{
   const i=+el.dataset.part,p=state.parts[i];el.value=p[el.dataset.field];
   el.classList.toggle('currentPart',i===part);
   el.classList.toggle('unused',!p.scene&&!p.degree)
  });
  $('#labScale').value=state.mode;$('#scene').value=scene;$('#role').value=v.role;
  $('#span').value=blockSizes.indexOf(v.span);$('#reply').value=v.reply;
  $('#phrase').textContent=state.voices.every(x=>x.mute)?'Both tracks muted':v.reply?`${v.span} + ${v.span} steps · ${replyNames[v.reply]}`:'Reply off';
  $('#trackSize').textContent=`2 tracks · ${count} steps · ×2`;
  const grid=$('.grid');
  if(grid.childElementCount!==count){
   grid.replaceChildren();
   for(let i=0;i<count;i++){
    const b=document.createElement('button');b.className='step';
    b.onclick=()=>{const pins=current().locks;if(pins.has(i))pins.delete(i);else pins.set(i,note(i));preview()};
    grid.append(b)
   }
  }
  $$('.step').forEach((b,i)=>{
   const n=note(i),locked=a.locks.has(i),answer=!!v.reply&&Math.floor(i/v.span)%2===1;
   b.classList.toggle('pinNote',locked);b.classList.toggle('rest',!n.on);b.classList.toggle('answer',answer);
   b.setAttribute('aria-pressed',String(locked));
   const name=n.on?pitchNames[wrap(n.pitch,12)]+(4+Math.floor(n.pitch/12)):'–';
   b.setAttribute('aria-label',`${answer?'Reply':'Call'} step ${i+1} ${n.on?name:'rest'} ${locked?'unpin':'pin'}`);
   const height=Math.max(4,Math.min(58,31+(n.pitch-a.oct*12)*1.8));
   b.innerHTML=`<b>${name}</b><i style="height:${height}%"></i><span>${locked?'● ':''}${i+1}</span>`
  });
  ranges.forEach(([key],i)=>{
   const el=$('#lab-'+key),value=key==='bpm'?state.bpm:a[key];el.value=value;
   el.disabled=key==='chance'&&!!a.hits;
   $$('.lab output')[i].textContent=el.disabled?'inactive':key==='hits'&&!value?'OFF':value+(key==='chance'?' %':'')
  });
  $('#locks').textContent=Array.from(a.locks.keys()).filter(i=>i<count).length+' pinned · Click to pin or release a note or rest.';
  $('#release').disabled=!a.locks.size
 }
 function enter(from){
  const i=state.parts.findIndex((p,k)=>k>=from&&(p.scene||p.degree));
  if(i<0&&from&&state.loop)return enter(0);
  part=i;bar=1;
  if(i<0){degree=0;if(from&&!state.loop)state.enabled=false;return}
  const p=state.parts[i];degree=p.degree;
  if(p.scene){scene=p.scene-1;step=0}
 }
 function reset(){
  seq=step=0;scene=state.start;degree=0;part=-1;bar=1;
  if(state.enabled)enter(0);
  preview();$$('.playing').forEach(b=>b.classList.remove('playing'))
 }
 function play(){
  if(seq&&seq%8===0&&state.enabled){
   if(part<0||bar>=state.parts[part].bars)enter(part+1);else bar++;
   preview()
  }
  const i=step%trackLength(settings());
  $$('.step').forEach((b,k)=>b.classList.toggle('playing',k===i));
  const len=30/state.bpm,t=ctx.currentTime;
  state.voices.forEach((v,k)=>{
   const n=note(step%trackLength(v),k);if(!n.on||v.mute)return;
   const osc=ctx.createOscillator(),gain=ctx.createGain();
   osc.type=k?'triangle':'sine';osc.frequency.value=261.625565*Math.pow(2,n.pitch/12);
   gain.gain.setValueAtTime(0,t);gain.gain.linearRampToValueAtTime(k ? .065 : .085,t+.012);
   gain.gain.exponentialRampToValueAtTime(.0001,t+len*1.35);
   osc.connect(gain);gain.connect(ctx.destination);osc.start(t);osc.stop(t+len*1.4)
  });
  step++;seq++
 }
 function tick(){
  play();nextTime=Math.max(nextTime+30/state.bpm,ctx.currentTime+.02);
  timer=setTimeout(tick,Math.max(1,(nextTime-ctx.currentTime)*1000))
 }
 $('#listen').onclick=()=>{
  if(timer!==null){stopAudio();return}
  try{ctx=new AudioContext();ctx.resume();reset();nextTime=ctx.currentTime;$('#listen').textContent='■ Stop';tick()}
  catch{stopAudio();$('#locks').textContent='Audio is unavailable here. Open this HTML file in a current browser.'}
 };
 $('#restart').onclick=reset;
 $('#chain').onclick=()=>{state.enabled=!state.enabled;if(!state.enabled)state.start=scene;reset()};
 $('#loop').onclick=()=>{state.loop=!state.loop;preview()};
 $('#parts').onchange=e=>{
  const {part:i,field}=e.target.dataset;
  state.parts[i][field]=+e.target.value;
  if(!state.enabled||timer===null){reset();return}
  if(+i===part){
   const p=state.parts[part];degree=p.degree;
   if(field==='scene'&&p.scene){scene=p.scene-1;step=0}
  }
  preview()
 };
 $('#scene').onchange=e=>{state.enabled=false;state.start=+e.target.value;reset()};
 $('#labScale').onchange=e=>{state.mode=+e.target.value;preview()};
 $('#lead').onclick=()=>{track=0;preview()};
 $('#bass').onclick=()=>{track=1;preview()};
 $('#mute').onclick=()=>{settings().mute=!settings().mute;preview()};
 for(const key of ['role','span','reply'])$('#'+key).onchange=e=>{
  settings()[key]=key==='span'?blockSizes[+e.target.value]:+e.target.value;preview()
 };
 ranges.forEach(([key])=>$('#lab-'+key).oninput=e=>{
  if(key==='bpm')state.bpm=+e.target.value;else current()[key]=+e.target.value;preview()
 });
 $('#roll').onclick=()=>{const a=current();a.seed=(a.seed+1+Math.floor(Math.random()*999))%1000;preview()};
 $('#release').onclick=()=>{current().locks.clear();preview()};
 $('#save').onclick=()=>download(labPatch(state),'Drift - Melody Lab');
 reset()
}
function walk(arg){
 view.innerHTML=title('Compare the first 16 positions of an eight-step pattern using seed 73.')+'<div class="pills">'+walks.map(([name],i)=>`<button data-index="${i}">${name}</button>`).join('')+'</div><div class="card" style="margin-top:20px"><h3 id="way"></h3><div class="walk"></div><p id="desc"></p><button id="again">Roll again</button></div><div class="try"><div class="cap">On the module</div><p>Click Direction beside the display. The new path begins on the next step. Drunk, Random, Clusters and Scatter use additional random choices.</p></div>';
 function show(d){
  let h=-1,n=8,pocket=0,order=[],arr=[];
  for(let i=0;i<16;i++){
   let k=i%8,r=Math.floor(Math.random()*4);
   switch(d){
    case 0:h=k;break;case 1:h=7-k;break;case 2:h=i<8?i:15-i;break;case 3:h=i%14<8?i%14:14-i%14;break;
    case 4:h=h<0?0:wrap(h+(r<2?1:r===2?-1:0),8);break;
    case 5:h=Math.floor(Math.random()*8);break;
    case 6:h=(k+Math.floor(i/8))%8;break;
    case 7:if(!k){let seed=mix(12345+73+(i/8)*1009);for(let j=0;j<8;j++){let v=mix(seed+j)%(j+1);order[j]=j;[order[j],order[v]]=[order[v],order[j]]}}h=order[k];break;
    case 8:if(i%12===0)pocket=Math.floor(Math.random()*8);h=(pocket+i%4)%8;break;
    case 9:h=(Math.floor(i/2)+2*(i%2))%8;break;
    case 10:h=!k||mix(73*79+k)%5===0?0:(h+1)%8;break;
    case 11:case 12:if(d===12)k=7-k;h=k%2?7-Math.floor(k/2):k/2;break;
    case 13:h=(h+1+Math.floor(Math.random()*7))%8;break;case 14:h=i%2?Math.floor(i%14/2)+1:0
   }
   arr.push(h+1)
  }
  $$('.pills button').forEach((b,i)=>b.classList.toggle('selected',i===d));$('#way').textContent=walks[d][0];$('#desc').textContent=walks[d][1];
  $('.walk').innerHTML=arr.map(i=>`<span>${i}</span>`).join('');
  $('#again').hidden=![4,5,8,13].includes(d);$('#again').onclick=()=>show(d)
 }
 $$('.pills button').forEach(b=>b.onclick=()=>show(+b.dataset.index));show(walks[arg]?+arg:0)
}
