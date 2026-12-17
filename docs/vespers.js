function vespers(){
 const parts=[
 ['Dm','Two quiet beats leave space for the bass. The lead enters on A4, jumps to E5, then leans up to F5 and falls back.'],
 ['B♭','The bass drops to B♭1. One pad holds F3 across the change while the other moves from A3 to D4. Listen for the steady F.'],
 ['Gm','The bass climbs to G2. The lead traces G4, A4, B♭4 and comes back down. The left pulse echoes the bass an octave higher.'],
 ['A','The right pad holds D4 over A for a bar. It drops a semitone to C♯4 in bar 8. That small move turns the suspended chord into A major.'],
 ['Dm','Listen for the same A4–E5–F5 opening. This time the lead climbs to A5. The left pad falls to E3 in bar 10, adding a ninth.'],
 ['B♭','The melody peaks on B♭5, then falls through A5 and F5 to D5. Compare this with the much lower line in bars 3–4.'],
 ['Gm','The lead waits two beats before descending B♭4–A4–G4–F4. The F adds a minor seventh above the bass.'],
 ['A','The lead moves from D5 to C♯5 just before the pad makes the same move an octave lower. Four empty beats leave the echoes to lead back to D minor.']
 ];
 const voices=[
 ['Bass','Saw · left and right','The low D2 gives the opening its weight. Use a VCF after the saw. Split the envelope to the cutoff CV and VCA so the note starts bright and darkens as it settles.'],
 ['Lower pad','Triangle · left','Set the VCO just under concert pitch (260.90 Hz, −4.8 cents). The slow attack softens each downbeat. Keep F3 in place when the bass changes to B♭.'],
 ['Upper pad','Triangle · right','Tune to 262.41 Hz (+5.2 cents). The slightly longer attack shifts the swell to the right. In bars 7–8, let D4 resolve to C♯4 over the same bass.'],
 ['Pulse','Saw · left','Use a second VCF with more resonance and cutoff modulation. Play beats 1, 4 and 7 of each eight-beat part. Raise the middle hit an octave. The gaps give the delay room to answer.'],
 ['Lead','Triangle · left and right','Tune to 261.84 Hz (+1.4 cents). The attack rounds the edge of each note. Copy the first 32 steps, then change the second half using the grid below. The high A and B♭ are the turning point.'],
 ['Glass','Sine · right','Choose seed 39 and Octave +1. In FORM set TRACK 6 to Fifth. Leave steps 1 and 4 automatic and enter rests everywhere else. Drift moves each generated pitch to a nearby fifth of the current chord. Listen for A, F, D and E across the four chords.']
 ];
 const patch=patches[3],module=id=>patch.modules.find(m=>m.id===id);
 const value=(id,k)=>module(id).params.find(p=>p.id===k).value;
 function voice([name,wave,text],i){
  const base=16+i*28,osc=10+i*4,n=value(1,base+9);
  const cells=module(1).data.steps[i].slice(0,n).map((cell,j)=>{
   const pitch=cell&255,midi=60+value(1,6)+pitch-128;
   const note=pitch===0?'Auto':pitch===1?'–':['C','C♯','D','E♭','E','F','F♯','G','A♭','A','B♭','B'][midi%12]+(Math.floor(midi/12)-1);
   return `<span><small>${j+1}</small>${note}</span>`;
  }).join('');
  const time=k=>Math.round(10000**value(osc+1,k))+' ms';
  return `<details class="voice" ${i===0?'open':''}><summary>0${i+1} · ${name} <small> / ${wave}</small></summary>
  <p>${text}</p><div class="num">Length ${n} · Rate ${i<3?'/4':'×1'} · Gate ${value(1,base+3)}% · VCA ${Math.round(value(osc+2,0)*100)}%<br>
  Attack ${time(0)} · Decay ${time(1)} · Sustain ${Math.round(value(osc+1,2)*100)}% · Release ${time(3)}</div>
  <div class="score">${cells}</div></details>`;
 }
 view.innerHTML=title('Build a one-minute loop from six voices. Five carry a written score. The sixth listens to the chords in FORM.')+`
 <section class="vesper card"><div id="listen"></div>
 <h3>Listen by section</h3><p class="dim">Choose a chord to play from that bar. Each button covers two bars. The second half repeats the harmony with a new melody.</p>
 <div class="parts">${parts.map(([chord],i)=>`<button><span>Bars ${2*i+1}–${2*i+2}</span>${chord}</button>`).join('')}</div>
 <p id="cue" aria-live="polite"></p></section>
 <a class="try fullSong" href="#blacker"><b>From loop to full track → Blacker Vespers</b><p>Hear how a new bass line and five drum voices turn these 16 bars into a four-minute arrangement.</p></a>
 <h2>1. Open the patch</h2>
 <p>Install Signal Cult Audio Drift @@VERSION@@, VCV Free (Fundamental) and Valley for Plateau. Download the .vcv above, open it in Rack and select your device in AUDIO at the far right. Start with the volume low. Press RST to return to bar 1.</p>
 <div class="rackphoto"><img src="@@VESPERIMAGE@@" alt="Black Vespers in Rack. Drift, bass and two pads above the pulse, lead, sine voice, two mixers, two delays, Plateau and AUDIO."></div>
 <p class="caption">Read each row from left to right. Green carries pitch, orange carries gates and envelopes, blue carries the voices and purple carries the stereo mix.</p>
 <h2>2. Set the clock and harmony</h2>
 <p>To build from scratch, add Drift and use its internal clock at <b>64 BPM</b>. Select <b>D</b> and <b>Harm. minor</b>. This scale raises C to C♯, giving the A chord a major third that pulls back toward D. Set Output grouping to Mono in the module menu.</p>
 <p>In <a href="#form">FORM</a>, turn on CHAIN and select LOOP. Leave SCN empty. Set BARS to 2 in all eight columns and enter <b>1 · 6 · 4 · 5 · 1 · 6 · 4 · 5</b> in DEG. Each part lasts eight beats, or 7.5 seconds. Set tracks 1–5 to Free and track 6 to Fifth. Leave replies off.</p>
 <h2>3. Wire one voice, then make five more</h2>
 <p>Start with a VCO, ADSR and VCA-1 in linear mode. Use the same numbered row on Drift for both cables. A pitch cable sets the note. The gate starts the envelope, which opens the VCA.</p>
 <div class="signal"><b>V/OCT 1</b> → VCO V/OCT &nbsp; · &nbsp; <b>GATE 1</b> → ADSR GATE</div>
 <div class="signal"><b>ADSR ENV</b> → VCA CV &nbsp; · &nbsp; <b>VCO SAW</b> → VCF IN → VCF LPF → VCA IN</div>
 <p>Keep the filter on tracks 1 and 4 only. On both, also patch ENV to the VCF frequency CV input. For bass, start with cutoff around 130 Hz, resonance 15% and CV amount +13%. For the pulse use about 270 Hz, 36% and +22.5%. On the other tracks, connect the chosen waveform directly to VCA IN.</p>
 <h2>4. Enter the six parts</h2>
 <p>Set Chance to 100%, Mutation and Cycle Chance to zero. Mute tracks 7 and 8. At /4 each step spans a bar. At ×1 it spans a beat. In <a href="#edit">EDIT</a>, draw each named note, using the octave buttons to reach its register. Select a step number and press REST for a dash. Leave Auto cells clear. Use the range arrows after step 16.</p>
 <p class="dim">Open a track for its settings and score. Numbers above notes are step positions. C4 is 0 V. Envelope times are rounded.</p>
 ${voices.map(voice).join('')}
 <h2>5. Place the voices in stereo</h2>
 <p>Use two VCV VCA MIX modules. Connect the six VCA outputs in the order below. Split the bass and lead outputs to both mixers to keep them in the center. Set all channel gains to 0 dB and both master knobs to −3.22 dB.</p>
 <div class="cards"><div class="card"><div class="cap">Left · channels 1–4</div><h3>Bass · Lower pad · Pulse · Lead</h3>Delay time 703 ms, a dotted eighth note.</div>
 <div class="card"><div class="cap">Right · channels 1–4</div><h3>Bass · Upper pad · Glass · Lead</h3>Delay time 469 ms, an eighth note.</div></div>
 <p>Send each MIX output to its own VCV Delay. Use 37% feedback, tone around −20% and 29.5% mix. The two sides repeat the same lead at different times. Listen to the pauses after the high notes in bars 9–12.</p>
 <h2>6. Give the echoes a shared space</h2>
 <p>Connect the two Delay MIX outputs to Plateau L and R. Set Dry to 76%, Wet to 35%, Pre-delay to 38 ms, Size to 67%, Diffusion to 90% and Decay to about 65%. The short gap before the reverb keeps the first attack clear. Connect Plateau L and R outputs to AUDIO 1 and 2.</p>
 <p>For a closer match, set Plateau’s input low/high cut knobs to 850 Hz and 5.52 kHz and the reverb low/high cut knobs to 1.24 kHz and 4.33 kHz. Keep modulation gentle with rate 13%, shape 50% and depth 15%.</p>
 <div class="try"><b>Try changing just one thing</b><p>Solo track 6 and switch Fifth to Root in FORM. Wait for the next hit, then bring the other voices back. To hear why the turnaround works, change step 8 on track 3 from C♯4 to D4 and compare bars 7–8. The player above always plays the original mix.</p></div>
 <p class="caption">The FLAC comes from the Rack patch. A 20 Hz high-pass filter removes DC. The next pass overlaps the opening so the reverb continues across the loop point. A fresh Rack start begins with empty effects.</p>`;
 const audio=albumPlayer(3,$('#listen')),buttons=$$('.parts button');
 function cue(i){
  buttons.forEach((b,j)=>b.classList.toggle('selected',j===i));
  $('#cue').textContent=parts[i][1];
 }
 cue(0);
 buttons.forEach((button,i)=>button.onclick=async()=>{
  audio.currentTime=i*7.5;cue(i);
  try{await audio.play()}catch(e){if(e.name!=='AbortError')$('#cue').textContent='Press Play in the audio controls to start listening.'}
 });
 audio.ontimeupdate=()=>{
  const i=Math.min(7,Math.floor(audio.currentTime/7.5));
  if(!buttons[i].classList.contains('selected'))cue(i);
 };
}
