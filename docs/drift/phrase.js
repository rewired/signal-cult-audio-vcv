function phraseExercise(){
 const el=document.createElement('section');
 el.id='phraseLab';
 $('.feelLab').after(el);
 el.innerHTML=`<div class="cap">EDIT · Phrase exercise</div>
 <h3>Leave room for the bass</h3>
 <p>Listen to A, then B. In B the melody steps aside for the low notes on 03 and 06. Change the ending in D minor. Select any step to see why it plays or rests.</p>
 <div class="phraseSettings"><label>Land on <select id="landOn"><option>Off</option><option selected>Root</option><option>Third</option><option>Rest</option></select></label>
 <label><input id="makeSpace" type="checkbox" checked> Leave space for bass</label></div>
 <div id="phraseSteps"></div><output id="phraseReason" aria-live="polite"></output>
 <div class="feelTransport"><button id="hearA">▶ A · Original</button><button id="hearB">▶ B · With edits</button><button id="phraseStop">■ Stop</button></div>
 <details><summary>Land on &amp; Leave Space in Rack</summary>
 <p>Start with an eight-step track in D minor. Right-click the panel, choose Melody &amp; harmony and set Phrase length to 8. This length also sets the size of a FORM reply. Try Root for D and Third for F. Listen for the approach on 07. Rest leaves the last step empty.</p>
 <p>Drift shapes the final two grid positions of each phrase. A short final block ends at the track boundary. The target follows the FORM degree. With CHRD connected, Drift finds a nearby incoming chord tone. Chance, rests and the track range still apply.</p>
 <p>Set Leave space for to your bass track and raise Leave space % to 100. Overlapping generated notes become outlines in EDIT. At 50% the decision can change each pass. The source repeats by step number, even at a different clock rate. Drift reads its basic pattern before live conditions and fills. Pin a note to keep it through both treatments.</p></details>
 <details><summary>Why silent? Read the last pass</summary>
 <p>In EDIT, hover over a note or its step number. The strip below the grid reports the last visit. PREV needs a hit immediately before this step. OUT OF RANGE means no octave fits. LEAVE SPACE means another track had priority. NOT PLAYED YET means this step has no result since reset.</p></details>
 <details><summary>Keep Take · Compare two recorded bars</summary>
 <p>In <a href="#relay">Velvet Relay</a>, select a melodic track and let at least two full bars pass. Right-click Drift and choose Capture → Keep Take. EDIT opens and queues B for the next bar. A plays the original pattern. B plays a fixed two-bar snapshot on a sixteenth-note grid. Each switch restarts that track on the next bar. The eight-step exercise above uses a fixed example. In Rack you hear your own recording.</p>
 <p>Discard returns to A. Keep B writes 32 steps in forward order at four steps per beat. Track lock prevents writing. Use Capture → Undo Keep Take before changing those steps, length, rate or direction. Forget undo point releases the slot for the next take.</p>
 <p>The comparison and undo point live in memory. Loading a track or recalling its scene clears them. Save after Keep B to retain the notes. BANK stores the original while you audition B.</p></details>`;
 const original=[2,5,9,7,5,9,7,9],names={0:'C',2:'D',4:'E',5:'F',7:'G',9:'A'};
 let notes;
 function redraw(){
  notes=original.slice();
  const mode=$('#landOn').value;
  if(mode==='Root')notes.splice(6,2,4,2);
  if(mode==='Third')notes.splice(6,2,7,5);
  if(mode==='Rest')notes[7]=null;
  if($('#makeSpace').checked)notes[2]=notes[5]=null;
  const row=$('#phraseSteps');row.replaceChildren();
  notes.forEach((v,i)=>{
   const b=document.createElement('button');
   b.className=v===null?'silent':'';
   b.innerHTML='<small>0'+(i+1)+'</small>'+(names[v]||'–');
   b.onclick=b.onfocus=b.onmouseenter=()=>$('#phraseReason').textContent='Step 0'+(i+1)+' · '+(v===null?(i===7?'Land on rest':'Leave space for bass'):'Played '+names[v]);
   row.append(b);
  });
  row.children[7].onclick();
 }
 function listen(edited){
  stopAudio();ctx=new AudioContext();ctx.resume();
  $(edited?'#hearB':'#hearA').setAttribute('aria-pressed','true');
  const start=ctx.currentTime+.04;
  function tone(t,n,level){
   const o=ctx.createOscillator(),g=ctx.createGain();
   o.type='triangle';o.frequency.value=261.625565*2**(n/12);
   g.gain.setValueAtTime(0,t);g.gain.linearRampToValueAtTime(level,t+.006);
   g.gain.exponentialRampToValueAtTime(.0001,t+.27);
   o.connect(g).connect(ctx.destination);o.start(t);o.stop(t+.28);
  }
  for(let i=0;i<16;i++){
   const j=i%8,t=start+.25*i,n=(edited?notes:original)[j];
   if(j===2||j===5)tone(t,j===2?-22:-15,.23);
   if(n!==null)tone(t,n,.12);
  }
  timer=setTimeout(stopAudio,4200);
 }
 $('#landOn').onchange=$('#makeSpace').onchange=()=>{stopAudio();redraw()};
 $('#hearA').onclick=()=>listen(false);$('#hearB').onclick=()=>listen(true);$('#phraseStop').onclick=stopAudio;
 redraw();
}
