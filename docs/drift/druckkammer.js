const pressurePatch=@@TECHPATCH@@;
const pressureParts=[
 ['Intro','The kick and its delayed low end set the pulse. Listen for the sparse bass notes and the offbeat hat entering halfway through the eight-bar hat pattern.'],
 ['Groove','The bass fills the spaces between kicks. The snare lands on beats two and four. Short chords interrupt the pattern only four times in eight bars.'],
 ['Build','The acid line waits two bars, then enters on the left. The kick drops out for the last bar while the snare carries the transition.'],
 ['Pressure','Count the metal hits against the kick. The metal phrase is one sixteenth shorter than a bar. A longer noise voice joins halfway through the section.'],
 ['Break','The kick, rolling bass and acid line stop. Listen to the chord tails and high notes. A six-beat snare roll leads into two beats of space.'],
 ['Drop','The bass and kick return together as a rhythm section. The first low E sits between beats one and two. The chords wait two bars, leaving the octave jumps in the acid line exposed.'],
 ['Peak','The acid line doubles the first and ninth sixteenths of each bar. A noisy ride plays the first three beats out of every four. The kick leaves the last bar open.'],
 ['Exit','The chords and acid line fall away. The snare stops halfway through. The offbeat bass and hats carry the last bar after the kick cuts out.']
];
function druckkammer(){
 const beat=60/130,barTime=4*beat;
 const clock=t=>Math.floor(Math.round(t)/60)+':'+String(Math.round(t)%60).padStart(2,'0');
 view.innerHTML=title('Build a 130 BPM techno track around a straight kick and a shifting metal pattern. Follow both Drifts across 128 bars or study the drop on repeat.')+`
 <section class="card vesper">
 <div class="cap">E Phrygian · 4/4 · 3:56 · Stereo FLAC · 24-bit / 48 kHz</div>
 <audio controls preload="metadata" aria-label="Druckkammer"></audio>
 <div class="links"><button class="action" id="techPatch">↓ Druckkammer.vcv</button>
 <a id="techFull" download="Drift - Druckkammer.flac">↓ Full FLAC</a>
 <a id="techCut" download="Drift - Druckkammer - 16 Bars.flac">↓ 16-bar FLAC</a></div>
 <p class="caption" id="techStatus" role="status"></p>
 <h3>Follow the arrangement</h3>
 <div class="parts songParts">${pressureParts.map(([label],i)=>`<button><span>${clock(i*16*barTime)}</span>${label}</button>`).join('')}</div>
 <div class="links"><button id="techRepeat" aria-pressed="false">Loop the drop · bars 81–96</button><small>Choose any section to resume the full track.</small></div>
 <p id="techCue" aria-live="polite"></p>
 <div class="links"><button id="techPrev" aria-label="Previous bar">‹</button><b id="techBar"></b><button id="techNext" aria-label="Next bar">›</button>
 <select aria-label="Score view" id="techMode"><option>Rhythm</option><option>Music</option></select></div>
 <div id="techGrid"></div>
 <p class="caption">One column per sixteenth. A dot marks a drum hit, a dash marks no new attack and ×2 marks two hits within one step. The grid shows programmed starts before swing. Pause and step through bars, or switch to Music to see the chord voicings.</p>
 </section>
 <h2>1. Lock both Drifts to the same downbeat</h2>
 <p>Install Signal Cult Audio Drift @@VERSION@@, VCV Free, Valley and Vult Modules Free. Open the patch and select your device in AUDIO on the middle row. Start with the volume low. Press the top button on PULSES beside the yellow Drift to restart both sequencers on the next beat.</p>
 <div class="rackphoto"><img src="@@TECHIMAGE@@" alt="Druckkammer signal flow. The red Drift controls the music, the yellow Drift controls six drums, and the kick delay and filter sit at the top right."></div>
 <div class="signal"><b>Red CLK OUT</b> → Yellow CLK IN &nbsp; · &nbsp; <b>PULSES GATE 1</b> → Both RST inputs</div>
 <p>Use 130 BPM on the red Drift and check that the yellow one reads EXT. Set both to Mono output grouping, forward playback and 100% Chance. Use E and Phrygian on the red Drift. The F just above E gives the bass and stabs their half-step tension.</p>
 <h2>2. Give the kick a low echo</h2>
 <p>Start with the Groove section. On the yellow Drift, route GATE 1 to Trummor 2. At ×1, fill 64 steps with hits and set Gate to 10%. One step now equals a quarter note. For the kick, start with Bend 78%, Osc Hold 11.5%, Osc Decay 31.5% and Osc Level 94%. Keep the direct output in the drum mix.</p>
 <div class="signal"><b>Kick OUT</b> → Delay IN → WET → VCF IN → LPF → MIX</div>
 <p>Split the same kick to the Delay at the upper right. Set Time to 346 ms, Feedback to 45% and Tone to −29%. Three sixteenths at 130 BPM take 346.15 ms. The first repeat lands just before the next kick. Low-pass it at about 122 Hz with 24% resonance and set the return MIX to 44%. Bring that return down to zero, then back up. Listen for the space between the drum hits filling in.</p>
 <h2>3. Put the bass between the kicks</h2>
 <p>Select Groove, pause on bar 17 and read the Bass row. On red track 1 choose ×4, Length 64, Gate 73% and Swing 4%. Each EDIT page holds one bar. Enter E1 on steps 3, 7, 11 and 15, E2 on 4 and 16, and B1 on 10. Set the other steps to REST. Use the arrows above to compare bar 18, where the second low E moves one step later.</p>
 <p>Split V/OCT 1 to a sine oscillator at unison and a saw one octave higher. Send the saw through a low-pass filter near 134 Hz. Use GATE 1 for a shared ADSR with 2.5 ms attack, 52 ms decay, 69% sustain and 35 ms release. Feed ENV to both linear VCAs and to the cutoff CV at +22.5%. The sine carries the low E around 41 Hz. The saw makes the short notes easier to pick out.</p>
 <h2>4. Make the metal pattern move</h2>
 <p>On yellow track 4 choose ×4, Gate 20% and Swing 8%. In scene 04 set Length to 15. Send GATE 4 to Trummor FM. Put hits on steps <b>1, 4, 8, 11 and 14</b> and rests everywhere else. A 15-step cycle starts one sixteenth earlier in every new bar. Compare bars 49 and 50 in Rhythm view. The kick stays in place.</p>
 <div class="try"><b>Hear the difference in Rack</b><p>In a copy of the patch, disable CHAIN on both Drifts and recall scene 04 on both. Extend yellow track 4 to 16 steps and set step 16 to REST. The metal hits now line up the same way every bar. Return to 15 to hear them drift again.</p></div>
 <div class="cards">
 <div class="card"><div class="cap">Yellow 2 · Trummor</div><h3>Snare</h3>Run at ×1. Place hits on beats two and four. In scene 05 use HITS 4 on steps 57–62 for the roll, then leave two empty beats.</div>
 <div class="card"><div class="cap">Yellow 3 · Trummor 2</div><h3>Offbeat hat</h3>At ×2 put hits on even steps and set Swing to 4%. Turn the oscillator off. Short noise bursts keep the space above the kick clear.</div>
 <div class="card"><div class="cap">Yellow 5 · Trummor FM</div><h3>Low tom</h3>Use ×2 and Swing 3%. In the drop, place hits on steps 4, 11 and 14 of each 16-step group. The tom answers the higher metal strikes.</div>
 <div class="card"><div class="cap">Yellow 6 · Trummor</div><h3>Noise ride</h3>Run at ×1. In scene 07 give beats one through three a longer noise tail and leave the fourth beat empty.</div></div>
 <h2>5. Build the stabs and acid line</h2>
 <p>Switch to Music and choose Pressure. Red tracks 2, 3 and 5 play the three notes of each stab at ×2 with Gate 36%. The first chord is E3, G3 and B3. Move to F3, A3 and C4 in bar 51. The three saws share the same rhythm. Send their mix through stereo delays at 346 and 231 ms, then through Plateau.</p>
 <p>Red track 4 plays a saw through a resonant VCF. Set ×4, Gate 44% and Swing 6%. Start the filter at 180 Hz, resonance 57% and cutoff CV +36%. Patch the short amplitude envelope to the cutoff too. Compare the octave jumps in Drop with the double hits in Peak. Tracks 6 and 7 supply the high sine accents and a sustained pulse underneath the break.</p>
 <h2>6. Turn the patterns into 128 bars</h2>
 <p>Store each variation in the matching BANK slot on both Drifts. In FORM enter scenes 01–08 in order, set every BARS field to 16 and leave DEG empty. Enable CHAIN and LOOP on both. A 64-step bass phrase at ×4 repeats four times per scene, while the 64-step kick at ×1 spans the entire scene. That lets you cut the kick in the last bar without interrupting the bass pattern.</p>
 <p class="caption">The player follows the rendered mix. The full FLAC has a 25 Hz high-pass filter, compression, peak limiting and a short fade. The Rack patch repeats. The separate loop is the 16-bar drop with a short edge fade.</p>`;
 const audio=view.querySelector('audio'),buttons=$$('.songParts button'),repeat=$('#techRepeat');
 const full=$('#techFull').href=flacUrl('druck','@@TECHAUDIO@@');
 const cut=$('#techCut').href=flacUrl('drop','@@TECHCUT@@');
 audio.src=full;
 $('#techPatch').onclick=()=>download(pressurePatch,'Drift - Druckkammer');
 audio.onerror=()=>$('#techStatus').textContent='Download the FLAC to listen in an external player.';
 const banks=[1,2].map(id=>pressurePatch.modules.find(m=>m.id===id).data.scenes);
 const lanes=[[['Bass',0,0],['Kick',1,0],['Snare',1,1],['Hat',1,2],['Metal',1,3],['Tom',1,4],['Ride',1,5]],
 [['Bass',0,0],['Stab 1',0,1],['Stab 2',0,2],['Acid',0,3],['Stab 3',0,4],['Bell',0,5],['Drone',0,6]]];
 function cell(bank,t,bar,j){
  const scene=banks[bank][bar>>4],base=t*164;
  const stride=({8:16,13:4,17:2,20:1})[scene[base+10]];
  const tick=(bar%16)*16+j,index=Math.floor(tick/stride)%scene[base+9];
  const word=scene[base+36+index],pitch=word&255,hits=(word>>8&15)||1;
  if(pitch===1||(tick%stride)*hits%stride)return '–';
  const n=64+pitch-128;
  const note=bank?'●':['C','C♯','D','D♯','E','F','F♯','G','G♯','A','A♯','B'][n%12]+(Math.floor(n/12)-1);
  return note+(hits>stride?'×2':'');
 }
 let last=-1,frame;
 function sync(){
  const step=Math.min(audio.loop?255:2047,Math.floor(audio.currentTime*16/barTime+.00001))+(audio.loop?1280:0);
  if(last===step)return;
  const bar=step>>4,part=bar>>4;
  if((last>>8)!==part){
   buttons.forEach((b,j)=>b.classList.toggle('selected',part===j));
   $('#techCue').textContent=pressureParts[part][1];
  }
  if((last>>4)!==bar){
   $('#techBar').textContent='Bar '+(bar+1)+' / 128';
   $('#techPrev').disabled=bar===(audio.loop?80:0);
   $('#techNext').disabled=bar===(audio.loop?95:127);
   const rows=[['Beat'],...lanes[$('#techMode').selectedIndex]];
   $('#techGrid').innerHTML=[0,8].map(start=>'<div>'+rows.map(([name,bank,t])=>'<b>'+name+'</b>'+Array.from({length:8},(_,k)=>{
    const j=start+k,v=name==='Beat'?[1+(j>>2),'e','&','a'][j%4]:cell(bank,t,bar,j);
    return '<span data-col="'+j+'" class="'+(v==='–'?'dim':'')+'">'+v+'</span>';
   }).join('')).join('')+'</div>').join('');
  }
  $('#techGrid').querySelectorAll('span').forEach(el=>el.classList.toggle('now',+el.dataset.col===step%16));
  last=step;
 }
 function tick(){sync();if(audio.isConnected&&!audio.paused)frame=requestAnimationFrame(tick)}
 audio.onplaying=()=>{cancelAnimationFrame(frame);tick()};
 audio.onpause=audio.onseeked=audio.ontimeupdate=sync;
 function seek(bar){audio.currentTime=(bar-(audio.loop?80:0))*barTime;sync()}
 function play(loop,bar){
  if(audio.loop!==loop){audio.loop=loop;audio.src=loop?cut:full;last=-1}
  repeat.setAttribute('aria-pressed',loop);
  repeat.classList.toggle('selected',loop);
  repeat.textContent=loop?'Return to full track':'Loop the drop · bars 81–96';
  seek(bar);
  audio.play().catch(e=>{if(e.name!=='AbortError')$('#techStatus').textContent='Press Play in the audio controls.'});
 }
 buttons.forEach((b,j)=>b.onclick=()=>play(false,j*16));
 repeat.onclick=()=>play(!audio.loop,80);
 $('#techPrev').onclick=()=>seek((last>>4)-1);
 $('#techNext').onclick=()=>seek((last>>4)+1);
 $('#techMode').onchange=()=>{last=-1;sync()};
 sync();
}
