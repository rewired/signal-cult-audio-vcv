const relayPatch=@@RELAYPATCH@@;
function relayChapter(){
 view.innerHTML=title('Play the four chord changes, download the Rack patch and follow the six lessons below.')+'<section class="try"></section>';
 relayExercise();
 $('#relay h3').textContent='Groove transfer & fills';
}
function relayExercise(){
 const el=$('.try');el.className='feelLab relay';el.id='relay';
 el.innerHTML=`<div class="cap">PLAY · Hands-on · 105 BPM</div><h3>Velvet Relay</h3>
 <p>Let the hats push the snare, then bring in a fill. Two Drifts share a clock while Atomic plays four chords in D minor.</p>
 <audio controls preload="none" aria-label="Velvet Relay"></audio>
 <div class="relayChords">${['Dm(add9)','B♭maj7','F/A','Csus4'].map((c,i)=>`<button data-bar="${i}"><small>Bar ${i+1}</small>${c}</button>`).join('')}</div>
 <div class="formActions"><button id="relayPatch">↓ Velvet Relay.vcv</button><button id="openGroove">▶ Hear the fill</button><a id="relayFile" download="Drift - Velvet Relay.flac">↓ Stereo FLAC</a></div>
 <details><summary>1 · Connect the two clocks and check the bass</summary>
 <p>Use the build with GROOVE + FILLS, Atomic, VCV Free, Valley and Vult Modules Free. Choose your device in Audio 2 and start quietly. The yellow Drift sends CLK OUT (clock output) to CLK IN on the turquoise one. RUN starts both Drifts. RST uses Pulses to reset both and Atomic SEQ together.</p>
 <p>Eight Atomic QNT piano rolls supply two rounds of the four chords. Keep the modules touching SEQ. Track 8 on yellow advances SEQ once per bar. SEQ sends polyphonic pitch to CHRD. Select Smooth under Chord voice leading. Track 1 follows the lowest pitch. Listen to bar 3 for A under F major. Tracks 2 and 3 hold the common F across the first three chords.</p>
 <p>On turquoise, set track 1 LOW to F♯1 and HIGH to F2. The yellow track 7 DRIFT output moves OCT (octave) while the range keeps the bass in one register. Unplug CHRD to compare the local pattern. Reconnect and reset.</p></details>
 <details><summary>2 · Move the snare without changing its notes</summary>
 <p>On yellow, select track 2, open PLAY → GROOVE + FILLS and switch the source from 3 to OFF. Switch back to 3. Track 3 has late beats and alternating velocities. TIMING at 100% moves the snare 9% of a step late. Reduce it to 50% to halve the offset. VELOCITY at 80% borrows most of the hat accents. GATE LENGTH blends the pulse lengths.</p>
 <p>Drag a percentage vertically. Right-click it to restore its default. Source steps wrap at the source length. The target keeps its own pitches, rests, conditions, rate and direction. The link reads the source pattern directly, so you can mute the source or link two tracks to each other.</p></details>
 <details><summary>3 · Play a fill from Pulses or an external gate</summary>
 <p>Hold FILL on yellow from 7 to 9 seconds, as in the recording. Or hold the Pulses button patched to FILL IN. A gate of at least 1 V works. Try DOUBLE for two even hits, RUSH for four accelerating hits, FLAM for a 30 ms grace note and BREAK to silence hits. OFF leaves only steps with the FILL condition under manual fill control.</p>
 <p>The fill samples the gate at each note onset and lasts for that note. Early notes need an early gate. Pitch, written rests and probability decisions stay intact. Store a BANK scene to remember the source, amounts and style.</p></details>
 <details><summary>4 · Shape energy with Atomic</summary>
 <p>Follow the cables at the left of the second row. Yellow DRIFT 7 sweeps the Phase input of CRV (curve). Atomic CV controls Shape. ATN (attenuator) scales the result before it reaches the turquoise WT jack, assigned to Energy under CV &amp; link. The jack now reads NRG. Track 4 responds negatively and track 5 positively. Each VEL output controls a second VCA after the envelope. Raise the CV knob and listen for the balance to change.</p>
 <p>WT takes one assignment at a time. WT means weight, NRG energy, TNS tension, MTF motif distance and SCN scene selection. A 0–10 V sweep addresses eight equal scene zones. A zone change queues a scene using BANK quantization. No assignment edits a stored scene.</p></details>
 <details><summary>5 · Develop the melody and save a variation</summary>
 <p>Turquoise track 5 starts with an eight-step motif. Right-click the panel and open Motif &amp; evolution. Compare Reverse, Invert, Stretch x2, Fragment and Ornament. Distance limits movement in scale degrees. Stability protects notes, Surprise favors the largest leap. Return every 4 passes restores the original idea on the fourth pass.</p>
 <p>On a fresh generated track, use Remember current phrase to take a snapshot. Locked steps keep priority. Store a BANK scene before using Pin this version, which replaces pitch edits. Save a second scene with different settings, then recall either one.</p>
 <p>Under Melody &amp; harmony, Contour shapes the line. Gravity pulls notes toward chord tones. Tension adds a lead-in before phrase endings and resolves to a chord tone. Select a Follow source before using Relate. Parallel and Contrary use its pitches, Answer rests plays in its gaps, Interlock removes collisions. These use the corresponding written step, not a delayed audio signal.</p>
 <p>FORM adds Seventh and Ninth roles. With CHRD these read voices 4 and 5 in ascending order, wrapping shorter chords. Inversion rotates the voice index. Voice spacing shifts the result by octaves. For a key change store a different root and scale in the next scene.</p></details>
 <details><summary>6 · Recover a phrase and arrange an ending</summary>
 <p>Capture keeps 64 complete bars at sixteenth-note resolution while running. Store the original BANK scene first. Select a track, choose 1–4 bars and how many recent bars to skip, then replace the track. Edit the new steps and store a new scene. Multiple attacks in a slot become repeats. This is a grid recording, not an audio recording. Reset or changing the capture source clears the buffer.</p>
 <p>For external capture choose CHRD pitch + FILL IN gate. Feed up to eight channels of pitch and corresponding gates, or one shared gate. FILL IN now records instead of triggering fills. Each channel maps to a track. The recalled notes follow the current scale.</p>
 <p>In Arrangement, label parts and scenes, set Plays and choose a last-bar transition. For an intro, loop and outro, fill parts 1–4, loop 2 through 3, then choose Exit loop into outro. Set Stop after part on part 4 for silence. Jump on next bar overrides the current position. Jump to 0 means advance normally.</p>
 <p>For adjacent Drift instances, enable Follow Drift on left under CV &amp; link on the right instance. It follows transport and launch events one sample later. Store corresponding scenes locally. For separated modules use the clock and reset cables in this patch.</p></details>`;
 const player=el.querySelector('audio');
 player.src=$('#relayFile').href=flacUrl('relay','@@RELAYAUDIO@@');
 $('#relayPatch').onclick=()=>download(relayPatch,'Drift - Velvet Relay');
 function listen(t){stopAudio();player.currentTime=t;player.play().catch(()=>{});}
 $('#openGroove').onclick=()=>listen(6.7);
 $$('.relayChords button').forEach((b,i)=>b.onclick=()=>listen(i*240/105));
 player.ontimeupdate=()=>el.querySelectorAll('.relayChords button').forEach((b,i)=>b.classList.toggle('selected',!player.paused&&Math.floor(player.currentTime*105/240)%4===i));
}
