const ensembleNames=['Up','Down','Pendulum','Bounce','Random','Low pedal','High pedal','Alberti','Climb','Descend','Outside in','Inside out','Pairs','Skip','Mirror steps','Orbit'];
function ensembleIndex(m,j,n){
 const i=j%n,t=j%(2*n-2),pedal=1+Math.floor(j/2)%(n-1),wrap=x=>(x+n)%n;
 return [i,n-1-i,t<n?t:2*n-2-t,Math.floor(j/n)%2?n-1-i:i,mix(73*733+j)%n,j%2?pedal:0,j%2?n-1-pedal:n-1,
 j%4===0?0:j%4===2?Math.floor(n/2):n-1,(Math.floor(j/3)+j%3)%n,n-1-(Math.floor(j/3)+j%3)%n,
 i%2?n-1-Math.floor(i/2):Math.floor(i/2),wrap(Math.floor((n-1)/2)+(i%2?(i+1)/2:-i/2)),
 (Math.floor(j/2)+2*(j%2))%n,(i*2+(n%2?0:Math.floor(i/(n/2))))%n,
 wrap(Math.floor(j/4)+(j%4===1?2:j%4===3?-1:0)),wrap(Math.floor(j/3)+(j%3===1?Math.floor(n/2):j%3===2?-1:0))][m];
}
function ensembleLab(){
 view.innerHTML=title('Start with a role. Play one chord sixteen different ways, then give a second track room to answer.')+`
 <section class="feelLab relay" id="arpLab"><div class="cap">Arp · Listening exercise · 112 BPM</div>
 <h3>One chord, sixteen paths</h3>
 <div class="arpSettings">
 <label>Pattern<select id="arpPath">${ensembleNames.map((x,i)=>'<option value="'+i+'">'+x+'</option>').join('')}</select></label>
 <label>Chord<select id="arpChord"><option>D minor</option><option>D minor 7</option><option>F / A</option></select></label>
 <label>Octaves<select id="arpSpan"><option>1</option><option>2</option><option>3</option></select></label>
 <label>Start offset<select id="arpStart">${Array.from({length:16},(_,i)=>'<option>'+i+'</option>').join('')}</select></label></div>
 <div id="arpChart"></div><div class="feelTransport"><button id="arpPlay">▶ Listen</button><button id="arpNext">Next pattern →</button><button id="arpStop">■ Stop</button></div>
 <p id="arpHint"></p></section>
 <div class="relay feelLab"><div class="cap">Rack setup · Right-click the panel</div>
 <details open><summary>1 · Start from a musical role</summary>
 <p>Select a track. Under Start from, try Climbing arp. This changes rate, gate, role and phrasing settings together. Ctrl+Z reverses the group. Track lock disables these starting points. Use Ensemble → Role to change the role alone.</p>
 <p>Free leaves the base pattern alone. Bass follows the bottom pitch. Lead accents the opening and settles on chord tones. Counter reflects a previous bar from Follow. Pad holds attacks near the start of each four-step group. Arp orders chord tones. Pulse repeats a foundation note. Ornament reserves short notes for phrase endings. Lead, Counter, Pad and Ornament try to clear a sounding bass within their range.</p></details>
 <details><summary>2 · Move from the chart to an oscillator</summary>
 <p>Connect V/OCT and GATE to a voice. Set Chance to 100%, Length to 16, Direction to Forward and Rate to ×4. Set the role to Arp. Pick a pattern, one to three octaves and a start offset. The small digits in the menu preview eight positions in a four-note chord. The chart uses seed 73 for Random.</p>
 <p>For a triad use KEY and the current FORM degree. For inversions patch a polyphonic chord into CHRD. Drift keeps the incoming register and orders notes from low to high. Start with one octave for wide chords. Keep the top note with High pedal, or switch between Pendulum and Bounce to hear the repeated endpoints. Pinned notes and rests keep priority.</p></details>
 <details><summary>3 · Breath, Memory and Conversation</summary>
 <p>Raise Breath to 60% and listen at the end of each phrase. The preceding gate grows longer and a busy ensemble encourages more gaps. Use Memory after four completed bars. Higher values recall more of the recorded pitches and gaps from four bars back at matching sixteenth-note positions. The current harmony shapes the pitches. A missed hit stays silent.</p>
 <p>Set Follow to another track. Conversation reads its last complete bar. Last interval extends the last leap on step two. Quote rhythm filters the reply through the old attacks. Complete adds a step in the same direction. Resolve aims at the bass at the end. Wait leaves the first half open. Use internal capture for these options. Reset clears the recording.</p></details>
 <details><summary>4 · Borrow and Journey</summary>
 <p>Disconnect CHRD and choose D minor for the first exercise. Harmonic minor raises C to C♯, Dorian raises B♭ to B, Phrygian lowers E to E♭. Borrowed occasionally changes the third or sixth. Chromatic approach moves a semitone into the target. An external chord takes priority over Borrow.</p>
 <p>In FORM, try an eight-bar part with Rise, Fall, Arch, Wave, Suspense or Release. Each starts again at the next part or repeat. Journey changes velocity, the density of weak beats and upper accents. Patch VEL to a VCA to hear the dynamics. For external control select CV &amp; link → WT input → Energy, feed WT with 0–10 V and choose WT energy under Journey.</p></details>
 <details><summary>5 · Find a take worth keeping</summary>
 <p>After two complete bars, open Capture. Drift looks for shared notes between bars, changed rhythm and endings on the key root. These suggestions appear when a matching two-bar window is available in the last 64 bars. Choose one and compare A with B in EDIT. Keep B writes the take. Discard preserves the original. The labels describe simple musical tests, so trust your ears.</p></details></div>
 <p><a href="#silence">Hear the parts together in The Architecture of Silence →</a></p>`;
 const mode=$('#arpPath'),chord=$('#arpChord'),span=$('#arpSpan'),start=$('#arpStart'),chart=$('#arpChart');
 mode.value='8';chord.selectedIndex=1;
 let raf=0;
 function draw(play=false){
  stopAudio();cancelAnimationFrame(raf);
  const c=[[2,5,9],[2,5,9,12],[9,12,17]][chord.selectedIndex];
  const pitches=Array.from({length:c.length*Number(span.value)},(_,i)=>c[i%c.length]+12*Math.floor(i/c.length));
  const order=Array.from({length:16},(_,i)=>ensembleIndex(+mode.value,i+Number(start.value),pitches.length));
  chart.innerHTML=order.map((k,j)=>'<div><i style="bottom:'+(18+64*k/(pitches.length-1))+'%"></i><small>'+['C','C♯','D','D♯','E','F','F♯','G','G♯','A','A♯','B'][pitches[k]%12]+'</small></div>').join('');
  $('#arpHint').textContent=['Start at the bottom.','Start at the top.','Change direction without repeating the ends.','Repeat both ends before turning.','Seeded choices repeat each pass.','Return to the lowest tone.','Return to the highest tone.','Low, high, middle, high.','Move a three-note group one tone higher.','Move a three-note group one tone lower.','Play both edges first.','Open out from the middle.','Move in pairs separated by a skip.','Visit alternating chord tones.','Reach up, return, then dip.','Circle a moving anchor.'][+mode.value];
  if(!play)return;
  ctx=new AudioContext();ctx.resume();const audio=ctx,at=ctx.currentTime+.06,step=60/112/4;
  order.forEach((k,j)=>{
   const o=ctx.createOscillator(),g=ctx.createGain(),t=at+j*step;
   o.type='triangle';o.frequency.value=130.81278*2**(pitches[k]/12);
   g.gain.setValueAtTime(0,t);g.gain.linearRampToValueAtTime(j%4?.1:.15,t+.005);g.gain.exponentialRampToValueAtTime(.0001,t+.19);
   o.connect(g).connect(ctx.destination);o.start(t);o.stop(t+.2);
  });
  function light(){
   const i=Math.floor((audio.currentTime-at)/step);
   Array.from(chart.children).forEach((el,k)=>el.classList.toggle('now',k===i&&ctx===audio));
   if(ctx===audio&&i<16)raf=requestAnimationFrame(light);
  }
  light();timer=setTimeout(stopAudio,2500);
 }
 for(const el of [mode,chord,span,start])el.onchange=()=>draw(!!ctx);
 $('#arpPlay').onclick=()=>draw(true);$('#arpStop').onclick=()=>draw();
 $('#arpNext').onclick=()=>{mode.selectedIndex=(mode.selectedIndex+1)%16;draw(true)};
 draw();
}
const ensemblePatches=@@NEWPATCHES@@;
const ensembleAudio=@@NEWAUDIO@@;
const records=[
 {slug:'silence',title:'The Architecture of Silence',bpm:76,key:'G minor',bars:6,
 lead:'Two slow voices leave a gap for a glassy answer. Follow a six-bar form against an eight-bar chord sequence.',
 parts:['Two windows','Sub enters','First motion','Heartbeat','Air','Climb','Return','Afterglow'],
 lessons:[
 ['Hear the changing downbeat','Start with the opening pair of notes. Atomic advances through eight chords. Each FORM part lasts six bars, so a new scene meets a different chord. Jump from Two windows to Sub enters and then First motion. The bass can start on a different pitch even when its rhythm repeats.'],
 ['Hold the sub across the bar','Jump to Sub enters. On turquoise track 1, Rate ÷4 gives each step one bar at 76 BPM. The first and third steps use Legato. The second and fourth slide in over 75 ms. The gate is 96% on the shorter releases, dropping to 91% in Heartbeat and Return to leave a little room before the next kick. Humanize CV goes to the arp on track 4.'],
 ['Add a little grit','Track 1 feeds two oscillators. Leave the low sine clean. The saw an octave above goes through the low-pass filter, then PUNO KELVOR DIST and its own VCA. Compare Drive at zero and 18% with Level at 66%. Lower the upper VCA to soften the edge without losing the sub.'],
 ['Make the room move','Follow turquoise tracks 2 and 3 through their oscillators and envelopes. Track 3 goes through PUNO SWIRL. Reduce Effect on SWIRL to compare the dry right voice. Restore it and listen for the slow change of colour across the stereo field. The unequal delays feed Valley Plateau.'],
 ['Let the bell answer','In Heartbeat, select turquoise track 6. Follow points to track 5. The FM bell uses Counter, Memory at 94% and Breath at 74%. Let four bars complete before judging Memory. Compare Breath at zero and at 74%. Look for outlined notes in EDIT and hover over them.'],
 ['Save the gap','Jump to Air in the recording. In Rack, let the same passage play and open Capture on track 6. Try a suggested pair of bars or Keep Take. Compare the original with the grid recording. Discard to return to the arrangement before the next scene change.']
 ]},
 {slug:'saints',title:'Saints in Static',bpm:112,key:'A minor',bars:8,
 lead:'A syncopated bass, a clipped machine beat and a returning hook share eight bars of harmony.',
 parts:['Pickup','Verse','Answer','Hook','Suspension','Rebuild','Last hook','Exit'],
 lessons:[
 ['Trace the hook','The eight bass notes of the progression are A, F, C, G, A, F, D and E. Start at Verse and compare Hook. The lead opens an octave higher in the hook. Its written steps keep their pitch while the voices around it follow CHRD.'],
 ['Separate bass and kick','Solo turquoise track 1. Its free slots follow the lowest chord voice. Pinned notes add octave and fifth figures between attacks. Bring back the yellow kick and listen to the short pickups. Keep the clock cable and the shared reset path intact when editing.'],
 ['Answer the singer','At Answer, follow track 5 into track 6. The Surge XT FM2 bell uses Conversation → Complete. At Hook, Resolve changes the target. For a clearer comparison, change one setting during the same part. The last bar of the source must have played.'],
 ['Play the energy line','Yellow track 7 sends smooth motion into Atomic CRV. CV sets the base and ATN scales the result into WT on turquoise. Track 4 reads WT energy. Change ATN slowly and listen for upper notes in the arp. Set Journey to Off to hear the difference.']
 ]},
 {slug:'beton',title:'Betonherz',bpm:134,key:'F♯ minor',bars:12,
 lead:'A four-on-the-floor kick holds the pulse while two short sequences move against the bar. The final four bars strip the rhythm back.',
 parts:['Concrete','Offbeats','Pressure','Orbit','Void','Ramp','Impact','Cut'],
 lessons:[
 ['Build the floor','Follow yellow track 1 to Trummor 2. One branch goes to the drum mix. A second goes through a delay and low-pass filter. Lower the mixer after that filter to remove the tail, then bring it back until the space between kicks starts to move.'],
 ['Set the moving accents','At Orbit, turquoise track 5 repeats after 15 steps, while track 6 uses 13. Both run at four steps per beat. They cross the 16-step drum bar at different points. Set both lengths to 16 for a straighter comparison.'],
 ['Make space for the low end','At Pressure, select turquoise track 4. Leave space for track 1 is at 90%. The rhythm of the low voice carves holes in the arp. Set the depth to zero and compare the number of overlaps. Track 4 changes from Pairs to Orbit in the next part.'],
 ['Shape the return','Jump to Void to hear the kick disappear. The tom figure tightens toward the end of its pattern. Ramp uses Suspense on the arp. Impact changes to Wave and a two-octave Skip figure. The final part lasts four bars and leaves room for the delays to decay.']
 ]}
];
function recordChapter(i){
 const song=records[i],step=song.bars*240/song.bpm;
 const stamp=t=>Math.floor(t/60)+':'+String(Math.floor(t%60)).padStart(2,'0');
 view.innerHTML=title(song.lead)+`
 <section class="feelLab relay" id="record">
 <div class="cap">${song.bpm} BPM · ${song.key} · ${song.bars*7+(i===2?4:song.bars)} bars · Stereo FLAC</div>
 <audio controls preload="none" aria-label="${song.title}"></audio>
 <div class="songSections">${song.parts.map((name,j)=>'<button><small>'+stamp(j*step)+'</small>'+name+'</button>').join('')}</div>
 <div class="formActions"><button id="recordPatch">↓ Rack patch</button><a id="recordAudio" download="Drift - ${song.title}.flac">↓ Stereo FLAC</a><a href="#ensemble">Try the arp →</a></div>
 <details open><summary>Set up the two Drifts</summary>
 <p>Use Signal Cult Audio >= 0.0.9 with Inklen Cable Colour Key, VCV Free, Atomic, Vult Modules Free, Valley Plateau, Surge XT and PUNO Vintage. Choose a device in Audio 2 and start at low volume. The buttons above seek the recording. To hear changes in Rack, open the patch separately.</p>
 <p>Yellow runs the clock and percussion. Its eighth track advances Atomic SEQ once per bar. Eight QNT modules to the left of SEQ supply chord pitches. The polyphonic output feeds CHRD on turquoise. Press RUN to start. Tap RST to restart both Drifts and SEQ together. After the arrangement ends, reopen the saved patch to replay it.</p>
 <p>Both FORM chains recall local BANK scenes. Edits can change at the next scene. To work on one passage, turn FORM off on both modules while it plays, then store a copy of the scene before experimenting.</p></details>
 ${song.lessons.map(([h,p],k)=>'<details><summary>'+(k+1)+' · '+h+'</summary><p>'+p+'</p></details>').join('')}
 </section>`;
 const player=$('#record audio'),buttons=$$('.songSections button');
 player.src=$('#recordAudio').href=flacUrl(song.slug,ensembleAudio[i]);
 $('#recordPatch').onclick=()=>download(ensemblePatches[i],'Drift - '+song.title);
 buttons.forEach((b,j)=>b.onclick=()=>{player.currentTime=j*step;player.play().catch(()=>{})});
 const mark=()=>buttons.forEach((b,j)=>b.classList.toggle('selected',!player.paused&&Math.min(7,Math.floor((player.currentTime+.001)/step))===j));
 for(const event of ['timeupdate','seeking','seeked','play','pause'])player.addEventListener(event,mark);
}
