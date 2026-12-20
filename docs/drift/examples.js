const exampleNames=['Four Scenes','Stereo Canon','Call and Response','Black Vespers'];
const recordings=@@ALBUM@@,rackImages=@@RACKS@@;
const albums=[
 {key:'scenes',intro:'Build from a single brass line to a seven-track swell. Four BANK slots change the rhythm, register and scale every four bars.',
 chords:['Em','C','G','D6','Am','Cmaj7','Em','B'],
 cues:[
 'Scene 01 opens with B4 on the left. The slow G and B underneath tell you this is E minor before the melody reaches E.',
 'The bass falls to C2. The left pad holds G3 while the right pad rises to E4. A quieter triangle enters on the right.',
 'Scene 02 brings in the pulse and high sine. Five attacks spread over sixteen eighth notes break up the steady left melody.',
 'D2 replaces G2. Listen for B3 above it. That sixth softens the move toward A minor.',
 'Scene 03 starts two short patterns together. The right triangle repeats after seven eighth notes and the left pulse after eleven.',
 'The low C and sustained B form a major seventh. The short patterns keep shifting against the four-beat bar.',
 'Scene 04 switches to harmonic minor. The lead enters on B5, an octave above its opening note, then descends toward E.',
 'D♯4 in the pad turns B minor into B major. The final D♯ in the lead points back up to E when scene 01 returns.'],
 setup:'Choose E and Minor. Turn CHAIN off while writing. In BANK, save four versions with STORE and a slot number. Use the four score blocks under each voice below. Keep Minor for slots 01–03 and choose Harm. minor before saving 04. Each slot stores the scale and the edits for all tracks.',
 craft:'Open FORM and set SCN to 1, 2, 3, 4 in the first four columns. Give each four bars. Leave the other slots and every DEG at zero. Select LOOP, enable CHAIN and press RST. Drift recalls the notes, lengths and rates on each scene boundary. The delay and reverb keep ringing across the change.',
 try:'Turn CHAIN off after scene 03 arrives. With no recall to restart them, the seven- and eleven-step patterns take 77 eighth notes to meet again. Return to BANK and cue 04 to bring both back to the downbeat.',
 voices:['A filtered saw plays the main theme. Compare the first notes of scenes 01 and 04 to hear the octave lift.','A triangle answers softly. In scene 02 leave all notes automatic, set Seed to 73 and use PLAY to distribute five Euclidean hits across 16 steps. In scene 03 draw just seven steps.','The bass changes pitch every two bars. The second gate at the same pitch makes the filter open again.','The lower pair of saws keeps G across the first chord change. That shared note connects the two chords.','The upper pad carries B over C in scene 03 and D♯ over B in scene 04. These single notes change the chord color.','Leave scene 01 silent. In 03 switch to ×2 and shorten the line to eleven steps. The accented pulse now moves against track 2.','A sine adds high points without another layer of saw harmonics. Leave the last four beats empty for the turnaround.']},
 {key:'canon',intro:'Follow one eight-note melody across the stereo field. The higher triangle leads and a filtered saw enters two beats behind it over a moving bass.',
 chords:['Dm','B♭','F','C6','Gm','B♭maj7','Dm(add9)','C6'],
 cues:[
 'Follow the left triangle from D5 up to A5. The right saw starts with the end of the previous cycle, then reaches D4 on beat three.',
 'The bass sinks to B♭1. The repeated D at the start of the tune is now the third of the chord.',
 'The bass jumps to F2 and the high sine enters. Its short notes sit above the two repeating lines.',
 'C2 supports E3 and A3. The A in the melody now sounds like a sixth over C.',
 'G2, B♭3 and D4 form G minor. Compare the same D in the opening, where it was the root.',
 'The bass falls back to B♭. This time the upper pad holds A3 instead of D4, adding a major seventh.',
 'The bass returns to D with E4 above it. Listen for that ninth in the gap between the two lead attacks.',
 'The final C bass leaves the cadence open. The next downbeat moves up a whole tone to D.'],
 setup:'Set D and Minor. Keep FORM off. Set both lead tracks to eight steps at ×1, Chance 100%, Variation 0, Weight 0 and forward playback. Leave every step on those two tracks automatic. Set track 1 to Seed 986 and Octave +1.',
 craft:'On track 2 set FOLLOW to TRACK 1, ROTATE to −2 and Octave to 0. FOLLOW shares the seed. ROTATE reads its pitches two positions earlier. As the pattern wraps, the last two notes sound first. At 80 BPM that two-beat offset lasts 1.5 seconds. The leads repeat eight times while the lower tracks complete one 16-bar pass.',
 try:'Set ROTATE on track 2 to 0. The voices now play together an octave apart. Restore −2, then mute the two pads. Notice how much of the changing harmony came from the bass and sustained notes.',
 voices:['Seed 986 gives D5, A5, E5, B♭5, E5, D5, A4, D5. Keep these notes automatic so a new seed changes both lines.','The resulting order is A3, D4, D4, A4, E4, B♭4, E4, D4. The longer gate and brighter saw make this voice easy to follow.','The eight bass notes are D, B♭, F, C, G, B♭, D and C. Give each two bars while repeating the gate once per bar.','The lower pad links the first two chords with F3. Keep the attack slow so the moving lead stays distinct.','The upper pad changes D4 to A3 on the second B♭ chord. Compare bars 3 and 11.','The short triangle plays on beats 1, 4 and 7 of each eight-beat group. The middle hit is an octave higher.','The sine waits four bars. It adds a high register in bar 5 without changing the canon.']},
 {key:'response',intro:'Write a four-beat call and let FORM lift the answer. A narrow pulse cuts through the left side while a lower saw replies on the right.',
 chords:['C','Am7','F','G','Am','F','C(add9)','Gsus4 → G'],
 cues:[
 'The pulse plays C4, E4, G4, E4. The automatic reply starts on E4 and rises to G4 and C5. The saw answers below it.',
 'A1 enters under C3 and G3. The G adds a seventh. Listen for the short ascending call above the darker bass.',
 'The bass moves up to F. The first call climbs from F4 to A4, then turns back through G4.',
 'The last call note is G4. Listen for the low saw on the last beat while the pulse rests.',
 'The second half begins on A minor instead of C. The first call starts an octave higher than it did over the earlier A minor. The high triangle joins in.',
 'The call descends from C5 to F4. The rising reply changes the direction of the phrase.',
 'The pulse reaches G5 while D4 hangs above the low C. That ninth keeps the return to C from sounding final.',
 'The pad drops from C4 to B3 in the final bar. The suspension resolves before the opening C chord returns.'],
 setup:'Choose C and Major. In FORM leave all SCN fields empty. Set BARS to 2 throughout and enter DEG 1, 6, 4, 5, 6, 4, 1, 5. Turn on CHAIN and LOOP. Give track 1 the Triad role, a four-step motif and Rise. Keep every other role Free and all other replies off.',
 craft:'On track 1 enter four pinned notes, leave three steps automatic, then set the eighth step to REST. Repeat with a different call every eight steps. Rise takes the original notes up two scale degrees. Triad pulls each generated note toward the active chord. The pinned call stays intact. Track 2 rests during the call, then plays a written lower answer on beats 1, 2 and 4 of the next bar.',
 try:'Set REPLY on track 1 to Mirror. Listen for the new contour in even-numbered bars. Next switch ROLE to Free to hear the same reply before chord shaping. Restore Rise and Triad to match the recording.',
 voices:['Use the square output at 33% pulse width. The short decay leaves room for the delayed copies. Only the Auto cells use the generated reply.','The filtered saw fills the spaces below the generated line. Notice how its last note lands on the written rest in track 1.','The bass outlines C, A, F, G, A, F, C and G. Keep it centered so the exchange above it stays easy to locate.','The lower pad holds C over the last G bass, then drops to B. The half-step resolves the suspension.','The high pad holds D over the final C and G chords. Against the first it adds a ninth and against the second it supplies the fifth.','The triangle alternates low and high attacks on beats 1, 3, 6 and 8 of each pair of bars.','Leave the first 32 steps silent. The high triangle begins in the second half, making the new A minor entry sound larger.']},
 {key:'vespers',intro:'Hear six tracks in D harmonic minor. Follow the bass, the two drifting triangles and the high notes that change with FORM.'}
];
function albumPlayer(i,box,compact=false){
 const name=exampleNames[i],bpm=patches[i].modules[0].params.find(p=>p.id===5).value;
 box.innerHTML=`<div class="cap">${bpm} BPM · ${3840/bpm} s · 24-bit / 48 kHz</div>
 <audio controls preload="metadata" aria-label="${name} stereo mix"></audio>
 <div class="links"><button class="action">↓ ${name}.vcv</button><a download="Drift - ${name}.flac">↓ FLAC</a>
 <label><input type="checkbox"> Loop audio</label>
 ${compact?'<a href="#'+albums[i].key+'">Build the patch step by step →</a>':''}</div>
 <div class="caption" role="status"></div>`;
 const audio=box.querySelector('audio');
 audio.src=box.querySelector('a').href=recordings[i];
 box.querySelector('button').onclick=()=>download(patches[i],'Drift - '+name);
 box.querySelector('input').onchange=e=>audio.loop=e.target.checked;
 audio.onerror=()=>box.querySelector('[role=status]').textContent='Download the FLAC to listen in an external player.';
 return audio;
}
function arrangement(i){
 const album=albums[i],mods=patches[i].modules,drift=mods[0];
 const param=(id,k)=>mods.find(m=>m.id===id).params.find(p=>p.id===k).value;
 const bpm=param(1,5),seconds=480/bpm;
 function score(t,s){
  const scene=drift.data.scenes[s],ctrl=k=>scene.length?scene[t*164+k]:param(1,16+t*28+k);
  const cells=scene.length?scene.slice(t*164+36):drift.data.steps[t];
  const grid=cells.slice(0,ctrl(9)).map((c,j)=>{
   const pitch=c&255,midi=60+param(1,6)+pitch-128;
   const note=pitch===0?'Auto':pitch===1?'–':(i===0?['C','C♯','D','D♯','E','F','F♯','G','G♯','A','A♯','B']:['C','C♯','D','E♭','E','F','F♯','G','A♭','A','B♭','B'])[midi%12]+(Math.floor(midi/12)-1);
   return `<span><small>${j+1}</small>${note}</span>`;
  }).join('');
  return `<div class="exercise-value">${i===0?'Scene 0'+(s+1)+' · ':''}Length ${ctrl(9)} · Rate ${({8:'/4',13:'×1',17:'×2'})[ctrl(10)]} · Gate ${ctrl(3)}%</div><div class="score">${grid}</div>`;
 }
 function voice(text,t){
  const osc=10+4*t,pad=t===3||t===4;
  const wave=['Sine','Triangle','Saw','Pulse'][patches[i].cables.find(c=>c.outputModuleId===osc).outputId];
  const hz=id=>(261.626*2**(param(id,2)/12)).toFixed(2);
  const ms=k=>Math.round(10000**param(osc+1,k));
  const filter=t<5?`<br>VCF · ${Math.round(261.626*2**(10*(param(osc+3,0)-.5)))} Hz · Resonance ${Math.round(100*param(osc+3,2))}% · Cutoff CV +${100*param(osc+3,3)}%`:'';
  return `<details class="voice" ${t===0?'open':''}><summary>0${t+1} · ${['Lead','Answer','Bass','Lower pad','Upper pad','Pulse rhythm','High accents'][t]} <small> / ${pad?'Twin saws':wave} · ${['left','right','center','left','right','left','right'][t]}</small></summary>
  <p>${text}</p><p class="exercise-value">VCO ${hz(osc)}${pad?' + '+hz(60+t):''} Hz · VCA ${Math.round(100*param(osc+2,0))}%${filter}<br>Attack ${ms(0)} ms · Decay ${ms(1)} ms · Sustain ${Math.round(100*param(osc+1,2))}% · Release ${ms(3)} ms</p>
  ${(i===0?[0,1,2,3]:[0]).map(s=>score(t,s)).join('')}</details>`;
 }
 view.innerHTML=title(album.intro)+`
 <section class="vesper card"><div id="preview"></div><h3>Listen by section</h3>
 <p class="dim">Choose a chord to hear two bars in context. The highlight follows the recording.</p>
 <div class="parts">${album.chords.map((chord,j)=>`<button><span>Bars ${2*j+1}–${2*j+2}</span>${chord}</button>`).join('')}</div>
 <p id="cue" aria-live="polite"></p></section>
 <h2>1. Find your way around the rack</h2>
 <p>Install Drift, VCV Free and Valley. Download the patch above, open it in Rack and select a device in AUDIO. Start at low volume and press RST. For a closer look, solo one track at a time in ALL.</p>
 <div class="rackphoto demo"><div><img src="${rackImages[i]}" alt="${exampleNames[i]} in Rack, with lead, answer and bass above the two pads, pulse rhythm, accents and stereo mixer"></div></div>
 <p class="caption">Read left to right. Tracks 1–3 sit beside Drift. Tracks 4–7 run along the lower row. Green is pitch, orange is gate or envelope, blue carries individual voices and purple carries the stereo mix.</p>
 <h2>2. Set up ${['the scene changes','the canon','the conversation'][i]}</h2>
 <p>Use the internal clock at <b>${bpm} BPM</b>, Mono output grouping and forward playback. Mute track 8. Use 100% Chance, zero Mutation and zero Cycle Chance on the remaining tracks. ${album.setup}</p><p>${album.craft}</p>
 <h2>3. Wire the seven voices</h2>
 <p>Start with the centered bass on track 3. Add a VCO, ADSR, VCF and VCA-1. Set the VCA to linear. Use the same Drift row for pitch and gate.</p>
 <div class="signal"><b>V/OCT 3</b> → VCO V/OCT &nbsp; · &nbsp; <b>GATE 3</b> → ADSR GATE</div>
 <div class="signal"><b>VCO SAW</b> → VCF IN → LPF output → VCA IN</div>
 <p>Split ADSR ENV to VCA CV and VCF frequency CV. The start of each note now opens both the level and the filter. Repeat for tracks 1 and 2 using the waveforms below. For tracks 6 and 7 skip the filter and connect the oscillator directly to VCA IN.</p>
 <p><b>For each pad</b>, connect one pitch output to two VCOs. Feed both saws into a VCV MIX at 52% and patch its output into the filter. Use a single ADSR to open the filter and VCA together. The slight tuning difference creates a slow swell inside each sustained note. Tune the oscillators before patching pitch.</p>
 <h2>4. Program the score</h2>
 <p>Open each track below for its settings. In <a href="#edit">EDIT</a> draw named pitches and set dashes to REST. Use CLEAR STEP for Auto cells. At /4 one step lasts a bar, at ×1 a beat and at ×2 half a beat. Step numbers continue across pages of 16. C4 corresponds to 0 V.</p>
 ${album.voices.map(voice).join('')}
 <h2>5. Spread the voices across two mixers</h2>
 <p>Use two VCV VCA MIX modules. Split the output of the bass VCA to channel 1 on both. Set each channel to 0 dB and both MIX levels to −3.74 dB. Connect each MIX output to a separate Delay.</p>
 <div class="cards"><div class="card"><div class="cap">Left · channels 1–4</div><h3>Bass · Lower pad · Lead · Pulse rhythm</h3>Tracks 3, 4, 1, 6 · Dotted eighth · ${45000/bpm} ms</div>
 <div class="card"><div class="cap">Right · channels 1–4</div><h3>Bass · Upper pad · Answer · High accents</h3>Tracks 3, 5, 2, 7 · Eighth · ${30000/bpm} ms</div></div>
 <h2>6. Set the depth</h2>
 <p>On both delays set feedback to 32%, tone to −24% and mix to 26%. Connect their MIX outputs to Plateau L and R. Set Dry to 78%, Wet to 32%, Pre-delay to 43 ms, Size to 71%, Diffusion to 90% and Decay to 65%. The dry attack keeps the rhythm clear before the tail arrives.</p>
 <p>Set input low and high cut to 880 Hz and 5.52 kHz. Set reverb low and high cut to 1.33 kHz and 4.33 kHz. Use 13% modulation rate, 50% shape and 15% depth. Send Plateau L and R to AUDIO 1 and 2.</p>
 <div class="try"><b>Try it in Rack</b><p>${album.try}</p></div>
 <p class="caption">The 24-bit stereo FLAC is a fixed render at 48 kHz. A 20 Hz high-pass filter removes DC. The opening includes the previous pass’s effect tails. Starting Rack with empty delays and reverb sounds drier at first.</p>`;
 const audio=albumPlayer(i,$('#preview')),buttons=$$('.parts button');
 function cue(j){
  buttons.forEach((b,n)=>b.classList.toggle('selected',n===j));
  $('#cue').textContent=album.cues[j];
 }
 cue(0);
 buttons.forEach((b,j)=>b.onclick=async()=>{
  audio.currentTime=seconds*j;cue(j);
  try{await audio.play()}catch(e){if(e.name!=='AbortError')$('#cue').textContent='Press Play in the audio controls.'}
 });
 audio.ontimeupdate=()=>{
  const j=Math.min(7,Math.floor((audio.currentTime+.001)/seconds));
  if(!buttons[j].classList.contains('selected'))cue(j);
 };
}
document.addEventListener('play',e=>{
 if(e.target instanceof HTMLAudioElement)$$('audio').forEach(a=>{if(a!==e.target)a.pause()});
},true);
