const songPatch=@@SONGPATCH@@;
const songParts=[
 ['Intro','Dm · Dm · B♭ · A','Listen for the exposed A in the upper pad. The bass waits until bar 5. Three tom hits lead into the verse.'],
 ['Verse','Dm · B♭ · Gm · A','Follow the bass up a fifth and then an octave. The snare lands on beat three, leaving the melody space to finish each phrase.'],
 ['Build','Dm · B♭ · Gm · A','The same chords now carry the higher half of the original melody. Metallic FM hits appear between the kick and snare.'],
 ['Chorus','B♭ · Gm · Dm · A','The kick plays all four beats. The bass waits half a beat before entering. Track 7 adds a long upper voice over the faster pulse.'],
 ['Break','Gm · B♭ · E° · A','The kick disappears. Listen for E, G and B♭ in bars 37–38. The diminished chord leads into A major. Toms signal the return.'],
 ['Return','Dm · B♭ · Gm · A','The bass and pads arrive before the beat. The kit waits two bars, so you can hear how the octave jumps carry the rhythm alone.'],
 ['Finale','B♭ · Gm · Dm · A','Compare this section with the first chorus. Listen for the rising lead, double hi-hat strikes and the sudden two-beat drum rest in bar 56.'],
 ['Outro','B♭ · Dm · A · Dm','The percussion thins out. A final kick and D bass note arrive together in bar 63. The last bar leaves space for the effects to decay.']
];
const flacUrls=new Map();
function flacUrl(key,data){
 if(!data.startsWith('data:'))return data;
 if(!flacUrls.has(key)){
  const chunks=[];
  for(let i=data.indexOf(',')+1;i<data.length;i+=65536){
   const raw=atob(data.slice(i,i+65536)),bytes=new Uint8Array(raw.length);
   for(let j=0;j<raw.length;j++)bytes[j]=raw.charCodeAt(j);
   chunks.push(bytes);
  }
  flacUrls.set(key,URL.createObjectURL(new Blob(chunks,{type:'audio/flac'})));
 }
 return flacUrls.get(key);
}
function blacker(){
 view.innerHTML=title('Turn Black Vespers into a four-minute track. Two synchronized Drifts move through eight scenes, one playing the music and the other driving the drums.')+`
 <section class="card vesper">
 <div class="cap">64 BPM · D harmonic minor · 64 bars · 4:00 · Stereo FLAC · 24-bit / 48 kHz</div>
 <audio controls preload="metadata" aria-label="Blacker Vespers full track"></audio>
 <div class="links"><button class="action" id="songPatch">↓ Blacker Vespers.vcv</button>
 <a id="songAudio" download="Drift - Blacker Vespers.flac">↓ FLAC</a>
 <a href="@@SONGMIDI@@" download="Drift - Blacker Vespers - Bass.mid">↓ Bass MIDI</a>
 <label><input id="songLoop" type="checkbox"> Loop audio</label></div>
 <div id="songStatus" role="status"></div>
 <h3>Follow the arrangement</h3>
 <div class="parts songParts">${songParts.map(([label],i)=>`<button><span>${Math.floor(i/2)}:${i%2?'30':'00'}</span>${label}</button>`).join('')}</div>
 <div id="songCue" aria-live="polite"></div>
 <div class="links"><button id="barBack" aria-label="Previous bar">‹</button><b id="songBar"></b><button id="barNext" aria-label="Next bar">›</button></div>
 <div id="songGrid"></div>
 <p class="caption">Choose a section to play it. Pause and use the arrows to study a single bar. Each column spans an eighth note. A dot marks a hit and ×2 marks two hits. Swing delays some offbeats within their columns.</p>
 </section>
 <h2>1. Start both sequencers together</h2>
 <p>Install Signal Cult Audio Drift @@VERSION@@, VCV Free, Valley and Vult Modules Free. Open the patch and select a device in AUDIO at the right of the middle row. Start at low volume. Press the top button on PULSES beside the lower Drift to restart both parts on the next beat.</p>
 <div class="rackphoto"><img src="@@SONGIMAGE@@" alt="Blacker Vespers signal flow. The turquoise Drift controls the music. The purple Drift and five Vult drum voices occupy the bottom row."></div>
 <div class="signal"><b>Upper CLK OUT</b> → Lower CLK IN</div>
 <div class="signal"><b>PULSES row 1 GATE</b> → Both RST inputs</div>
 <p>Set the upper Drift to 64 BPM and keep RUN enabled on both. The lower display reads EXT. Use the shared reset after editing either chain. Resetting just one Drift can put its arrangement a scene ahead of the other.</p>
 <h2>2. Expand the original loop</h2>
 <p>Compare the <a href="#vespers">original six voices</a> with the turquoise Drift. Tracks 2 and 3 still carry the pads, track 4 supplies the pulse and track 5 carries the theme. Track 6 now has written glass accents. Track 7 adds a sustained triangle in the chorus and finale. Track 1 gets a new bass line.</p>
 <p>On each Drift, store eight patterns in BANK. In FORM enter SCN 01 through 08 in order, set every BARS field to 8 and leave DEG empty. The chords are written into the steps. Enable CHAIN and LOOP on both. At 64 BPM, eight bars take exactly 30 seconds. Each chord shown above lasts two bars.</p>
 <h2>3. Build the bass in two registers</h2>
 <p>On the upper Drift set track 1 to 64 steps at ×2 with 100% Chance and 4% Swing. Set Gate to 67% for the groove and 77% for the intro, break and outro. Open the verse above and pause at bar 9. In EDIT, draw the pitches in the bass row, then use REST for the gaps. Eight bars fill four pages of 16 steps.</p>
 <div class="cards"><div class="card"><div class="cap">Low register</div><h3>Sine · unison</h3>Patch V/OCT 1 to the first VCO. Send SIN straight to a linear VCA at 53%. Keep this path centered and dry.</div>
 <div class="card"><div class="cap">Upper register</div><h3>Saw · +12.025 semitones</h3>Split the same pitch cable to a second VCO tuned to about 524 Hz before patching. Send SAW through a low-pass VCF at 173 Hz with 28% resonance, then into a linear VCA at 57%.</div></div>
 <p>Send GATE 1 to one ADSR. Set attack to 10 ms, decay to 205 ms, sustain to 61% and release to 91 ms. Split ENV to both VCA CV inputs and the filter cutoff CV at +22.5%. The saw brings out the start of each note while the sine holds the bottom. The MIDI download contains the 212 bass notes with their timing and lengths. It plays the lower register.</p>
 <h2>4. Program the kit</h2>
 <p>Connect GATE 1–5 on the purple Drift to the main gate inputs of the five drum modules from left to right. Use 64 steps at ×2 and 12% Gate. For a hit draw any note, since only the gate is connected. Set a rest for an empty step. In EDIT choose HITS 2 wherever the grid shows ×2.</p>
 <div class="cards">${[
 ['Kick · Trummor 2','Start with a short pitch bend and a low oscillator. Compare the sparse verse against the four kicks per bar in the chorus.'],
 ['Snare · Trummor','Blend the pitched body with a longer burst of noise. Move the hit from beat three to beats two and four for the chorus.'],
 ['Hi-hat · Trummor 2','Turn the oscillator down to zero. Use a short noise envelope and 6% Swing. In the finale double the sixth step of every second bar before the final stop.'],
 ['Metal · Trummor FM','Use a short FM envelope and 6% Swing. Alternate the first, fourth and seventh steps with the third and sixth in the following bar.'],
 ['Tom · Trummor FM','Let the pitch fall over a longer decay. In bar 40 place hits on steps 1, 4, 6, 7 and 8 to lead out of the break.']
 ].map(([name,tip],i)=>`<div class="card"><div class="cap">Gate 0${i+1}</div><h3>${name}</h3>${tip}</div>`).join('')}</div>
 <h2>5. Keep the low end clear</h2>
 <p>Route the pads, pulse, melody and upper voices through the stereo delays and Plateau. Mix the two bass layers and drums into both final MIX modules after the reverb. Split the snare to a separate 352 ms delay and return only its wet output. The echoes occupy the gaps between hits without adding a second kick or bass tail.</p>
 <div class="try"><b>Try a different entrance</b><p>In a copy of the patch, disable CHAIN on both Drifts and recall scene 04 on both. Add a low B♭1 to the first empty step on the upper bass track. Compare the kick with and without that note. Press REST on that step to bring back the half-beat gap.</p></div>
 <p class="caption">The player follows a fixed recording. The FLAC has a 23 Hz high-pass filter, light compression, peak limiting and a five-second fade. The Rack patch repeats without that fade.</p>`;
 const audio=view.querySelector('audio'),buttons=$$('.songParts button');
 audio.src=$('#songAudio').href=flacUrl('blacker','@@SONGAUDIO@@');
 $('#songPatch').onclick=()=>download(songPatch,'Drift - Blacker Vespers');
 $('#songLoop').onchange=e=>audio.loop=e.target.checked;
 audio.onerror=()=>$('#songStatus').textContent='Download the FLAC to listen in an external player.';
 const [music,kit]=[1,2].map(id=>songPatch.modules.find(m=>m.id===id).data.scenes);
 let last=-1;
 function sync(){
  const step=Math.min(511,Math.floor(audio.currentTime*64/30)),bar=step>>3,part=bar>>3;
  if(step===last)return;
  if((last>>6)!==part){
   buttons.forEach((b,j)=>b.classList.toggle('selected',part===j));
   const [label,chords,tip]=songParts[part];
   $('#songCue').innerHTML=`<b>${label} · ${chords}</b><p>${tip}</p>`;
  }
  if((last>>3)!==bar){
   $('#songBar').textContent='Bar '+(bar+1)+' / 64';
   $('#barBack').disabled=bar===0;$('#barNext').disabled=bar===63;
   $('#songGrid').innerHTML=['Beat','Bass','Kick','Snare','Hat','Metal','Tom'].map((name,row)=>{
    let html='<b>'+name+'</b>';
    for(let j=0;j<8;j++){
     const at=36+8*(bar%8)+j;
     let label=['1','&','2','&','3','&','4','&'][j];
     if(row){
      const cell=row===1?music[part][at]:kit[part][164*(row-2)+at];
      const midi=62+(cell&255)-128;
      label=(cell&255)===1?'–':row===1?['C','C♯','D','E♭','E','F','F♯','G','A♭','A','B♭','B'][midi%12]+(Math.floor(midi/12)-1):((cell>>8)&15)===2?'×2':'●';
     }
     html+='<span class="'+(label==='–'?'dim':'')+'">'+label+'</span>';
    }
    return html;
   }).join('');
  }
  $('#songGrid').querySelectorAll('span').forEach((el,i)=>el.classList.toggle('now',i%8===step%8));
  last=step;
 }
 function seek(bar){audio.currentTime=bar*3.75;sync()}
 buttons.forEach((b,j)=>b.onclick=()=>{seek(j*8);audio.play().catch(e=>{if(e.name!=='AbortError')$('#songStatus').textContent='Press Play in the audio controls.'})});
 $('#barBack').onclick=()=>seek((last>>3)-1);
 $('#barNext').onclick=()=>seek((last>>3)+1);
 audio.ontimeupdate=audio.onseeked=sync;
 sync();
}
