const mercyPatch=@@MERCYPATCH@@;
function mercy(anchor){
 const names=['Dm(add9)','B♭maj7','F/A','Csus2','Gm9','B♭maj7','A7sus4','A7(♭9)'];
 const sections=['Prelude','Pulse','Theme','Chorus','Break','Return','Peak','Outro'];
 const hints=[
  'Follow the high bell over the arpeggio. The low sustained note comes from track 7. The main bass has yet to enter.',
  'Listen to the two bass layers and the backbeat. The lowest Atomic note falls from D to B♭ to A.',
  'The lead enters over the short arpeggio. Follow the long notes across the gaps in the drums.',
  'The lead adds pickups and the bell answers it. Listen for the extra kick in the second bar.',
  'The kick drops out. Count four short bass attacks in each four-bar cycle and listen for the low tom fill.',
  'The full beat returns. Listen for the offbeat notes of the filtered arpeggio against the snare.',
  'The opening lead jumps up to A5. The chord progression stays the same as the register rises.',
  'The bass and kick play the first two bars of each four-bar cycle. The bell leaves space for the last cadence.'
 ];
 const bar=240/105;
 const notes=Array.from({length:8},(_,i)=>mercyPatch.modules.find(m=>m.id===100+i).params.filter(p=>p.id>=124&&p.id<244&&p.value).map(p=>p.id-184).sort((a,b)=>a-b));
 const name=n=>['C','D♭','D','E♭','E','F','F♯','G','A♭','A','B♭','B'][(n+120)%12]+(4+Math.floor(n/12));
 const buttons=labels=>labels.map((s,i)=>`<button><span>0${i+1}</span>${s}</button>`).join('');
 view.innerHTML=title('Let Atomic play the harmony. Use two Drifts to turn eight chords into a 64-bar synthpop arrangement with a syncopated bass and a dry electronic rhythm section.')+`
 <section class="card vesper">
 <div class="cap">D minor · 105 BPM · 4/4 · 2:26 · Stereo FLAC · 24-bit / 48 kHz</div>
 <audio controls preload="metadata" aria-label="Mercy Circuit"></audio>
 <div class="links"><button class="action" id="mercyPatch">↓ Mercy Circuit.vcv</button><a id="mercyFile" download="Drift - Mercy Circuit.flac">↓ Full FLAC</a></div>
 <h2>Follow the arrangement</h2>
 <div id="mcParts" class="parts songParts">${buttons(sections)}</div><p id="mcHint"></p>
 <div class="cap" id="mcBar"></div>
 <div id="mcChords" class="parts songParts">${buttons(names)}</div>
 <div class="darkbox" id="mcNotes"></div>
 <p class="caption">Choose a section to play it. Click a chord to jump to that bar in the current section. The notes come from the patch’s eight QNT piano rolls. The bass target is shown even when the track rests.</p>
 </section>
 <div class="try"><b>Before opening the patch</b><p>Use Drift 0.0.6 or later. Find CHRD (Chord input) beside ROOT in the KEY group on the left. Install Atomic, VCV Free, Vult Modules Free and Valley. Select your device in Audio 2. Start at low volume. The yellow Drift supplies the clock. Use the patched reset on Pulses to reset both Drifts and SEQ together.</p></div>
 <h2>1. Send eight chords down one cable</h2>
 <p>Place eight Atomic QNTs side by side and put SEQ immediately to their right. Set each QNT to Piano Roll and enter the notes displayed above from low to high. Leave QNT IN empty. Set SEQ to forward, PLAY and ×1. Connect the polyphonic sequence output to CHRD on the turquoise Drift. The left input bank groups SYNC at the top, KEY in the middle and CV below. The eight modulation inputs stay beside their knobs.</p>
 <div class="cards mcPairs"><div class="card"><div class="cap">Yellow Drift · 105 BPM</div><h3>One beat</h3>Connect CLK OUT to CLK IN on the turquoise Drift. The upper module now follows the drummer.</div><div class="card"><div class="cap">Yellow track 8 · ÷4</div><h3>One bar</h3>Set Length to 1, Gate to 10% and pin a note. Patch GATE 8 to SEQ’s clock. Four beats now advance one chord.</div></div>
 <h2>2. Hear the inversion</h2>
 <p>Choose Pulse, then F/A. On FORM, track 1 uses Bass with Octave −1. QNT 3 sends A2, F3, C4 and F4. The bass starts on A1. In a copy of the patch, move A2 to F2 and add A3 to keep the major third. Reset and compare bar 11. Listen for the larger jump down from B♭.</p>
 <div class="try"><b>Compare the bass here</b><p>These short synthesized examples hold the same upper notes and move just the bass. The full recording pauses while you compare.</p><div class="links"><button id="mcA">▶ F/A · A1</button><button id="mcF">▶ F · F1</button></div></div>
 <h2>3. Decide which tracks follow Atomic</h2>
 <p>Open FORM on the turquoise Drift and change ROLE per track. CHORD works with CHAIN off too. The external pitches take priority over DEG for new generated notes. Pinned notes and rests keep their edits. Disconnect CHRD to return to the internal progression.</p>
 <div class="cards mcPairs"><div class="card"><div class="cap">01 + 07 · Bass</div><h3>Two registers</h3>Track 1 doubles a sine with a filtered saw one octave higher. Track 7 sustains the bottom QNT note in its original octave. Mute track 7 to expose the short bass pickups.</div>
 <div class="card"><div class="cap">02 + 03 · Voice 2 + Voice 3</div><h3>Inner voices</h3>Drift sorts the incoming notes by pitch. These tracks take the second and third notes, each raised one octave. Listen for F4 held across the first three chords.</div>
 <div class="card"><div class="cap">04 · Nearest</div><h3>Moving arpeggio</h3>Set Seed 321, Rate ×4, Gate 42%, Swing 9% and Octave +1. Each generated pitch moves to the nearest incoming pitch class. Change the seed and compare the contour.</div>
 <div class="card"><div class="cap">05 + 06 · Free</div><h3>Lead and bell</h3>The edited lines keep their own pitches. Try clearing one note on a copy of track 5 and selecting Nearest. Only the newly generated step follows the chord.</div></div>
 <h2 id="timing">When does Drift read CHRD?</h2>
 <p>Right-click the module and choose <b>Chord input timing</b>. This setting applies to all eight tracks and is saved with the patch. It changes when Drift reads the incoming pitches. Your rhythm stays intact, and a sounding note keeps its pitch.</p>
 <div class="cards">
 <div class="card"><h3>Note · Default</h3>Each track reads the current chord when its step starts. Use this for quick changes between beats.</div>
 <div class="card"><h3>Beat</h3>All tracks use the chord present at the start of the beat. A change halfway through waits for the next beat.</div>
 <div class="card"><h3>Bar</h3>All tracks use the chord present on beat one for four beats. A passing chord between bar lines can be skipped entirely.</div></div>
 <div class="darkbox"><div class="cap">Listen · One bar at 105 BPM</div>
 <p>Atomic sends two chords per beat. Each button plays eight short synthesized hits using the patch’s QNT notes. Note plays all eight chords. Beat plays every other chord twice. Bar repeats the first chord eight times.</p>
 <div class="pills" id="timingPlay"><button>▶ Note</button><button>▶ Beat</button><button>▶ Bar</button></div>
 <div class="parts songParts" id="timingGrid"></div></div>
 <div class="try"><b>Try a faster chord sequence</b><p>In a copy of the patch, set yellow track 8 to ×2. Right-click the turquoise Drift and choose Chord input timing. Note follows the chord at each new step. Beat samples once per beat. Bar holds the chord from beat one for all four beats. Listen to the arpeggio as you switch between them. Held notes keep their pitch. Restore track 8 to ÷4 and select Note for the original arrangement.</p></div>
 <h2 id="leading">Keep the inner voices close</h2>
 <p>Right-click Drift and choose <b>Chord voice leading</b>. Direct plays the second and third incoming pitches in order. Smooth keeps common notes where possible and moves the other notes by small intervals without crossing the two voices before octave offsets. It leaves the bass, Nearest and Free alone. Pinned notes still win.</p>
 <div class="darkbox"><div class="cap">Listen · Same bass, different inner voices</div>
 <p>Hear the eight chords at one chord per beat. Follow Voice 2 and Voice 3 in the grid. In Smooth, the last two chords share E4 while D5 resolves to C♯5.</p>
 <div class="pills" id="leadingPlay"><button>▶ Direct</button><button>▶ Smooth</button></div>
 <div class="parts songParts" id="leadingGrid"></div><p id="motionTotal"></p></div>
 <p>Try this with tracks 2 and 3 set to the same Octave. Smooth starts a new register on reset and keeps each inner voice within an octave of its initial position. If the chord offers fewer than two distinct pitch classes besides the bass, Drift uses Direct until a fuller chord arrives. Existing patches open in Direct.</p>
 <h2 id="range">Give the bass its own register</h2>
 <p>Select track 1 on the turquoise Drift. Drag <b>LOW</b> and <b>HIGH</b> above Seed, or right-click a limit and enter a note such as C2 or F#3. Middle C is C4. Double-click either field to restore Open.</p>
 <div class="darkbox"><div class="cap">Listen · Eight bass notes from Atomic</div>
 <p>Start with C2 to B2. The A1 under F/A moves to A2. Lower HIGH to G2 and listen for the missing A. Drift leaves a rest when no octave of the note fits.</p>
 <div class="pills" id="rangePlay"><label>LOW <select id="regLow"></select></label><label>HIGH <select id="regHigh"></select></label><button>▶ Original</button><button>▶ With limits</button></div>
 <div class="parts songParts" id="rangeGrid"></div><p id="rangeStatus" aria-live="polite"></p></div>
 <p>Try sending a slow voltage from Atomic CV to OCT with CV 1 selected. Drift applies the range after Octave, CHRD and Smooth. Pinned notes follow the same rule during playback. Their stored pitches stay untouched. Pitch gain and offset still act on the output afterwards.</p>
 <p>Limits stay with each track when FORM changes scenes. COPY and PASTE include them. If both fields turn red, LOW is above HIGH and no pitch can pass. Use separate registers for the bass and upper voices to keep them apart.</p>
 <h2>4. Program the drum machine</h2>
 <p>Recall scene 02 on yellow Drift. Each of the first six tracks runs at ×4. Count sixteen steps per bar. For the first bar, send track 1 to Trummor 2 on steps 1, 9 and 12. Send track 2 to Trummor on 5 and 13. Keep the snare short.</p>
 <p>Put the noise hat on odd steps with 6% swing. Send track 4 to Trummor FM on steps 4, 8 and 14 with 9% swing. Track 5 answers on step 8 with a lower FM tom. Track 6 adds a longer noise accent in the next bar. Mute tracks 4–6, then bring them back one at a time.</p>
 <h2>5. Arrange the return</h2>
 <p>On each Drift, use BANK slots 01–08 in order. Set each FORM part to eight bars and enable CHAIN and LOOP. The percussion patterns repeat twice per scene. The lead spans all eight bars. Compare Break with Return to hear the same chords take on a different pulse.</p>
 <p>For a final listening test, jump to the last two chords in Peak. D resolves to C♯ and B♭ adds the flat ninth over A. Leave the low A in place until the first D of the next section.</p>`;
 const a=view.querySelector('audio');
 a.src=$('#mercyFile').href=flacUrl('mercy','@@MERCYAUDIO@@');
 $('#mercyPatch').onclick=()=>download(mercyPatch,'Drift - Mercy Circuit');
 const parts=$$('#mcParts button'),chords=$$('#mcChords button');
 let last=-1,frame=0;
 function update(){
  const b=Math.min(63,Math.floor(a.currentTime/bar)),i=b>>3,j=b%8;
  if(last===b)return;
  last=b;
  parts.forEach((v,k)=>v.classList.toggle('selected',k===i));
  chords.forEach((v,k)=>v.classList.toggle('selected',k===j));
  $('#mcBar').textContent='Bar '+(b+1)+' / 64   ·   Atomic QNT '+(j+1);
  $('#mcHint').textContent=hints[i];
  const n=notes[j];
  $('#mcNotes').textContent=names[j]+'   ·   '+n.map(name).join('  ')+'   →   Bass '+name(n[0]-12)+'   ·   Voice 2 '+name(n[1]+12)+'   ·   Voice 3 '+name(n[2]+12);
 }
 function play(b){stopAudio();a.currentTime=b*bar+.002;a.play().catch(()=>{});update()}
 parts.forEach((v,i)=>v.onclick=()=>play(i*8));
 chords.forEach((v,i)=>v.onclick=()=>play((last>>3)*8+i));
 function tick(){update();if(!a.paused&&a.isConnected)frame=requestAnimationFrame(tick)}
 a.onplay=()=>{stopAudio();cancelAnimationFrame(frame);tick()};
 a.onseeked=a.ontimeupdate=update;
 a.onpause=()=>cancelAnimationFrame(frame);
 update();
 const timingCells=$('#timingGrid'),leadingCells=$('#leadingGrid');
 // Voicings verified against the engine in tests/form.hpp, before Octave +1.
 const smooth=[[-7,-3],[-7,-3],[-7,0],[-5,2],[-7,2],[-7,2],[-8,2],[-8,1]];
 function leadingGrid(useSmooth){
  const pair=useSmooth?smooth:notes.map(n=>n.slice(1,3));
  const travel=pair.slice(1).reduce((sum,p,i)=>sum+Math.abs(p[0]-pair[i][0])+Math.abs(p[1]-pair[i][1]),0);
  leadingCells.innerHTML=pair.map(([lo,hi],i)=>`<button disabled><span>${names[i]}</span>${name(lo+12)} · ${name(hi+12)}</button>`).join('');
  $('#motionTotal').textContent=(useSmooth?'Smooth':'Direct')+' · '+travel+' semitones of total movement across seven changes.';
  return pair.map(([lo,hi],i)=>[notes[i][0]-12,lo+12,hi+12]);
 }
 leadingGrid(false);
 function timingGrid(stride){
  timingCells.innerHTML=names.map((_,i)=>`<button disabled><span>${i%2?'&':1+i/2}</span>${names[i-i%stride]}</button>`).join('');
 }
 timingGrid(1);
 const rangeCells=$('#rangeGrid');
 function registerGrid(limited){
  const lo=+$('#regLow').value,hi=+$('#regHigh').value;
  const bass=notes.map(n=>{
   let pitch=n[0]-12;
   if(!limited)return [pitch];
   while(pitch<lo)pitch+=12;
   while(pitch>hi)pitch-=12;
   return pitch<lo?[]:[pitch];
  });
  rangeCells.innerHTML=bass.map((row,i)=>`<button disabled><span>${names[i]}</span>${row.length?name(row[0]):'Rest'}</button>`).join('');
  $('#rangeStatus').textContent=!limited?'Original · No limits':lo>hi?'LOW is above HIGH. Open either limit.':'With limits · '+bass.filter(row=>row.length).length+' of 8 notes fit.';
  return bass;
 }
 for(const [id,open,initial] of [['regLow',-120,-24],['regHigh',120,-13]]){
  const select=$('#'+id);
  select.add(new Option('Open',open));
  for(let n=-36;n<=12;n++)select.add(new Option(name(n),n));
  select.value=initial;
  select.onchange=()=>{stopAudio();registerGrid(true)};
 }
 registerGrid(true);
 function playComparison(button,index,section){
  const range=section==='range',leading=section==='leading';
  const cells=range?rangeCells:leading?leadingCells:timingCells;
  const playing=button.classList.contains('playing');
  a.pause();stopAudio();
  if(playing)return;
  button.classList.add('playing');
  const stride=[1,2,8][index],step=bar/(leading||range?4:8);
  const score=range?registerGrid(index===1):leading?leadingGrid(index===1):notes.map((_,i)=>notes[i-i%stride]);
  if(!leading&&!range)timingGrid(stride);
  ctx=new AudioContext();ctx.resume();
  const audio=ctx,start=audio.currentTime+.05;
  for(let i=0;i<8;i++){
   const t=start+step*i;
   for(const pitch of score[i]){
    const osc=audio.createOscillator(),gain=audio.createGain();
    osc.type='triangle';osc.frequency.value=261.625565*2**(pitch/12);
    gain.gain.setValueAtTime(0,t);gain.gain.linearRampToValueAtTime(i%2 ? .052 : .075,t+.008);
    gain.gain.exponentialRampToValueAtTime(.0001,t+step*.94);
    osc.connect(gain).connect(audio.destination);osc.start(t);osc.stop(t+step);
   }
  }
  function mark(){
   const i=Math.floor((audio.currentTime-start)/step);
   Array.from(cells.children).forEach((el,k)=>el.classList.toggle('selected',ctx===audio&&k===i));
   if(ctx!==audio)return;
   if(i<8)requestAnimationFrame(mark);else stopAudio();
  }
  mark();
 }
 for(const section of ['timing','leading','range']){
  $$('#'+section+'Play button').forEach((btn,i)=>btn.onclick=()=>playComparison(btn,i,section));
 }
 if(['timing','leading','range'].includes(anchor))requestAnimationFrame(()=>$('#'+anchor)?.scrollIntoView({block:'center'}));
 function compare(bass){
  a.pause();stopAudio();ctx=new AudioContext();ctx.resume();
  const t=ctx.currentTime;
  for(const n of [bass,-7,-3,0]){
   const osc=ctx.createOscillator(),gain=ctx.createGain();
   osc.type='triangle';osc.frequency.value=261.625565*2**(n/12);
   gain.gain.setValueAtTime(0,t);gain.gain.linearRampToValueAtTime(n===bass ? .24 : .065,t+.025);
   gain.gain.exponentialRampToValueAtTime(.0001,t+2);
   osc.connect(gain).connect(ctx.destination);osc.start(t);osc.stop(t+2);
  }
  timer=setTimeout(stopAudio,2100);
 }
 $('#mcA').onclick=()=>compare(-27);$('#mcF').onclick=()=>compare(-31);
}
