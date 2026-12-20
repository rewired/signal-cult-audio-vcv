const chapters=[
 ["ALL","Tracks & melodies","Select a track and shape its melody. Click any control on the panel or follow the numbered tour.","Set LENGTH to 7 on track 1 and 11 on track 2. Use the same Rate for both. They meet at the start again after 77 steps."],
 ["EDIT","Draw notes","Pin the notes you want to keep and let the rest of the pattern change.","Click step number 1, press LOCK below the grid and turn MUTATE up to 30%. Listen for the same opening note on every pass."],
 ["PLAY","Groove & morphing","Place hits, shift the groove and blend two melodies.","Capture the current melody with SET B. Choose another seed and drag MORPH from 0 to 100% to hear the captured melody return."],
 ["BANK","Switch scenes","Store eight variations in a patch and recall them on the next beat or bar.","Open Four Scenes. Scene 02 starts at bar 5. Turn CHAIN off in FORM to take over, then tap 03 in BANK and watch for QUEUED."],
 ["KEY","Root & scale","Choose the notes available to all eight tracks. Each interval is measured from the root.","Choose Major in the footer. Press COPY SCALE and turn off the fourth and seventh degrees. You now have a major pentatonic scale."],
 ["FORM","Arrange a performance","Link scenes, write a chord progression and give each track a different way to answer a motif. Left-click a value to advance it or right-click to go back.","Open Call and Response. Listen for C–Am–F–G, then Am–F–C–G. On track 1 change REPLY from Rise to Mirror. Choose Free under ROLE to hear the answer before chord shaping."]
];
const points=[
 ["Select a track","1–8","Click a row of notes. Both control columns beside the display now edit the highlighted track. Click the same track again to open EDIT.","The outputs on the right line up with their tracks."],
 ["Read the pattern","1–64 steps","Height indicates pitch. Flat dashes are rests. The bright column marks the current step. Short underlines mark pinned steps.","A dimmed track may be muted, excluded by Solo or resting for a pass because of CYC CHANCE."],
 ["Mute and solo","M / S","M silences a track’s gates. S plays that track alone. Click again to release Solo. The playhead keeps moving.","V/OCT holds its last value when muted. Use a gate and a VCA to silence the sound."],
 ["Seed","0–999,999","The seed determines the basic melody and where rests fall. Drag the number to change it on the next step. In most directions ROLL waits for the next cycle.","A dot beside the track and a second seed in the value field indicate a queued change."],
 ["Length and rate","1–64 steps · 29 rates","Length sets the number of steps. Rate sets the speed relative to the clock. Click Rate for the full list. At ×1, each beat advances one step.","3:2 plays three steps over two beats. /4 advances once every four beats."],
 ["Direction","15 playback modes","Click DIRECTION to choose a path through the notes. Reverse plays backwards. Phase Shift moves the melody against the rhythm after each pass.","Compare the first 16 steps of every mode in Playback directions."],
 ["Follow","Off or track 1–8","A follower uses its source’s seed and mutations while keeping its own chance, length, rate and transposition. Its original seed remains stored.","For a canon, set FOLLOW on track 2 to TRACK 1, match the rates and set ROTATE to −3. Avoid circular links."],
 ["CHANCE","0–100%","The seed determines which steps sound at this probability. Turn CHANCE down to create repeating gaps.","When EUCLID is on, its hit pattern takes over. Pinned notes and rests take priority."],
 ["Variation","−100 to +100%","Moves individual notes by scale degrees. The sign sets the direction. The amount affects both frequency and distance.","Return to zero to recover the original contour."],
 ["Octave jump","−100 to +100%","Adds occasional octave leaps in the chosen direction. The Octave control on the right shifts the whole generated line.","Try small positive values to add high accents to a bass line."],
 ["Gate","5–100%","Sets how much of each hit the gate stays high. With ratchets, this applies to each individual pulse.","Try an ADSR envelope with some sustain to hear the difference clearly."],
 ["MUTATE · Mutation","0–100%","Recalculates a share of the material at the start of each new pass. The seed determines how the pattern develops.","Start at 5% for gradual change. Pin distinctive steps in EDIT."],
 ["CYC CHANCE · Cycle Chance","0–100%","Sets the probability that a whole phrase will rest. The row dims while the track sits out.","At 0% no cycles are skipped. At 100% every cycle is silent, including pinned steps."],
 ["Degrees","−7 to +7","Transposes the generated melody in steps of the current scale.","For a second voice in thirds, choose a seven-note scale and set DEGREES to +2."],
 ["Rotate","−63 to +63","Shifts the generated material around the loop. Negative values delay the phrase relative to its source.","PLAY → ROTATE adds a separate shift to the Euclidean rhythm."],
 ["Octave","−3 to +3","Transposes generated notes by whole octaves. Patch OCT to change the register with CV.","Try FOLLOW set to TRACK 1 and OCTAVE at −2 for a low accompaniment."],
 ["TIE % and HUMANIZE","0–100%","Tie joins adjacent hits. Humanize pushes the onset back by up to half a step in a repeatable pattern.","The HMNZ (Humanize) jack adds CV to the HUMANIZE setting. Ratchets take priority over Tie."],
 ["Transport","RUN · RST (Reset) · HOLD","RUN starts or pauses playback. HOLD stops the playheads and raises the audible gates. RST (Reset) restarts on the next beat.","Right-click the panel and choose Clock during freeze to decide whether the clock output keeps running during HOLD."],
 ["ALL","New seeds for unlocked tracks","Press ALL in the transport row to queue a new seed for each unlocked track. TRACK LOCK protects a track from this change.","Use ROLL beside SEED to change only the selected track, even when it is locked."],
 ["CLK IN · Clock input", "Clock pulse · 1 V threshold", "With CLK IN as the clock source, each rising edge at 1 V counts one beat. Return to 0.1 V or less to rearm. The display changes from BPM (beats per minute) to EXT (external clock).", "Connect CLK OUT (Clock output) from another Drift. At Rate ×2, the track plays two steps per incoming beat."],
 ["V/OCT · Volts per octave","Pitch output · 1 V per octave","This voltage tells an oscillator which note to play. A rise of one volt means one octave higher at the default gain.","Connect V/OCT to the oscillator’s pitch input. Use GATE on the same row to start each note."],
 ["DRIFT · Smooth modulation","0–10 V or −5 to +5 V","The voltage glides from one value to another as the pattern advances. Choose its range in the right-click menu.","Connect DRIFT to a filter’s cutoff input. Start with a low modulation depth and listen for a gradual change in brightness."],
 ["CV target","CV (Control voltage) · 1–8 or Polyphonic","This field selects the destination of the eight inputs beside the knobs plus OCT (Octave) and HMNZ (Humanize). Editing another track leaves the CV destination unchanged.","Poly distributes channels across the eight tracks. A mono signal in Poly mode affects all eight."],
 ["Tempo and key","20–300 BPM (beats per minute)","Drag BPM to set the internal tempo. EXT means external clock. Click the root or scale to open a list. WT (Weight) favors the root, third and fifth of the selected scale when available.","Open KEY to build your own scale. A cable in ROOT takes priority over the selected root."],
 ["SEED · Melody seed", "0–10 V · Edited track", "The seed is a number that gives the melody a repeatable starting point. A change in the rounded seed or the edited track queues the new seed for that track, regardless of the CV target. A steady voltage does not continuously overwrite ROLL.", "SEED defaults to 0–999 for existing patches. Send 5 V to queue seed 500. Choose 0–999999 under CV & link for the full range. In Forward mode it takes effect at the next loop. Return to the same voltage to recall the same starting pattern."],
 ["CV ring","−100 to +100%","Drag the center of the knob to set the base value. Drag its outer ring to set modulation depth. Negative depth reverses the response.","With CV connected, the arc shows the modulation range and the bright dot shows the live value."],
 ["Switch tracks","‹  TRACK  ›","Use the arrows to switch tracks without leaving EDIT, PLAY, BANK, KEY or FORM. Click X to return to the overview.","The selected track and CV target are independent."],
 ["Change pages","16 steps per page","Use the arrows beside the step range to move through a longer sequence. Dimmed arrows indicate that there is no further page in that direction.","A 64-step loop has four pages."],
 ["Move the pitch window","OCTAVE − / OCTAVE +","Shift the visible range by one octave. Small arrows indicate notes outside the grid.","Changing the view leaves the notes in place. Use Octave on the right to transpose the track."],
 ["Draw a note","Click or drag","Click a cell or drag across the grid to draw several notes. Drift snaps them to the scale. White notes are pinned.","Right-click a cell to release the pitch of that step."],
 ["Select a step","Step number","Click the number below a column to edit the step without changing its pitch.","The strip below the grid shows the selected step, note or rest, and the FEEL button. An asterisk marks local feel settings. An underline marks a pinned step."],
 ["Pin a step","LOCK · REST · CLEAR STEP","LOCK protects the current note or rest from reseeding and mutation. UNLOCK releases it. REST inserts a rest. CLEAR STEP removes the pitch or rest override and resets hits, velocity and all three FEEL settings.","Pinned notes still follow the root and scale. The module menu can clear all step edits on the selected track."],
 ["Edit a hit","HITS · VELOCITY","Set the pulse count and velocity for one step. Left-click to cycle forward and right-click to go back.","AUTO (Automatic) uses the track settings. HITS goes up to 8. VELOCITY changes in increments of 10% up to 100%."],
 ["Protect a track","TRACK LOCK","Protects the track from global reseeding, paste and scene recall. Click again to unlock.","Global key, tempo and solo still apply. You can also make deliberate changes to the track."],
 ["Swing","MAIN SWING · SWING","The master and track amounts add up to a maximum of ±45%. Positive values delay every other step. Negative values delay the opposite steps.","Drag PLAY values up or right to increase them. Right-click to reset a value."],
 ["Euclidean rhythm","EUCLID · ROTATE","Spread a fixed number of hits evenly across the track. ROTATE shifts the rhythm. Set EUCLID to OFF to let Chance choose the rests again.","Try 5 hits over 13 steps or 3 over 8. CYC CHANCE can still mute a full cycle."],
 ["Ratchets","1–8 pulses","Divides a step into several gate pulses. Gate % applies to each hit. Multiple hits override Tie.","Use HITS in EDIT to override this setting for a single step."],
 ["Velocity","1–100%","Sets the base strength of each hit. The VEL output delivers up to 10 V.","Patch VEL to the CV input of a second VCA after the envelope-controlled VCA."],
 ["Spread","0–100%","Adds repeatable variations around the Velocity setting.","Set SPREAD to zero and accent individual steps with EDIT → VELOCITY."],
 ["Morph","0% A · 100% B","A is the current melody. B is your capture. Pitches move in scale steps toward B. Rhythmic changes occur at different points along the way.","Pinned steps take priority. Release them to hear the full transition."],
 ["Copy a track","COPY · PASTE","Copy the track, switch tracks at the top and paste. The clipboard includes parameters, CV depths, step edits and B.","A locked destination track will ignore Paste."],
 ["Capture B","SET B","Captures the current unmorphed melody, rhythm, velocity and repeats. MORPH then returns to zero.","Change A by choosing a new seed. Right-click SET B to clear the capture."],
 ["Seed history","8 entries","Previously played seeds appear here with the latest at the top left. Click a number to queue it for the next change.","History saves seed numbers only. Use BANK to store complete settings."],
 ["Recall a scene","01–08","Each saved slot shows its tempo and key. Click one to queue it. At the next grid boundary, all unlocked tracks restart together. ACTIVE marks the last scene stored or launched.","Scenes store track settings, step edits, B, tempo, key, Weight, Solo, master swing, CV target, poly grouping and drift range."],
 ["Save a scene","STORE","Click STORE and then a slot. This replaces any scene in that slot. CANCEL SAVE exits without writing.","Save the current variation to a free slot before recalling another. Remember to save your Rack patch too."],
 ["Launch grid","GRID BEAT · GRID BAR","BEAT launches on the next beat. BAR waits for the next four-beat boundary.","A queued scene waits during pause or HOLD. Individual track rates do not affect the launch grid."],
 ["Cancel a queued scene","CANCEL","A white line and QUEUED mark the pending scene. Click the slot again or use CANCEL.","Transport, track locks, accent color and live CV voltages stay independent of the scene."],
 ["Choose intervals","12 semitones","Each pad shows a note and its interval above the root. The strip summarizes the custom scale. The top right shows the active key. Click pads to toggle them. At least one degree stays active.","The first change activates Custom. All tracks use the new scale."],
 ["Start from a scale","COPY SCALE","Choose a factory scale in the footer. Copy it into the custom slot and edit the intervals.","This replaces your previous custom scale. Save it in a scene first if you want to keep it."],
 ["Recall your scale","USE CUSTOM","Return to your own set of intervals after trying a factory scale.","Drift saves the custom scale in the Rack patch."],
 ["Root note","C–B","Click a white or black key on the keyboard to set the root for all tracks. The interval buttons above are relative to this note.","With ROOT / EXTERNAL, the highlighted key follows the cable. LOCAL shows the root that takes over when you unplug it."],
 ["Rhythm preview","PLAY → EDIT","Each bar represents a step. Height shows velocity, short gray marks indicate rests and split bars show repeats where space allows. The white underline follows playback.","Click a bar to open that step in EDIT. Drift brings the note into view without changing it."],
 ["Start the chain","CHAIN ON · LOOP / ONCE","Turn on the chain to start on the next four-beat bar. LOOP follows the loop points in Arrangement. A part jump takes priority. ONCE ends the chain when it reaches the end. Transport keeps running by default. Choose End of chain → Stop transport to stop it too.","RST returns to the start. HOLD and pause suspend progress. Save the Rack patch to keep FORM settings. They apply across scenes."],
 ["Scene order","SCN (Scene) · 1–8","Each column is a part. P2 B3 means part 2, bar 3. EXT means external chords. Set SCN to a stored BANK slot. A dash keeps the current pattern and ! means the slot is empty. A column with neither a valid scene nor a degree is skipped.","Repeat a scene number to relaunch it. Use a longer BARS value instead to let the same material continue. A manual launch wins on the same beat."],
 ["Part duration","BARS · 1–16","One bar lasts four beats of the internal or external clock. BARS sets the length of one play. In Arrangement, Plays repeats the part 1–8 times before moving on. Stop after part ends transport after the last repeat.","The BANK launch grid controls manual scene changes. FORM always advances on bar boundaries."],
 ["Chord progression","DEGREE · 1–12","Pick the chord root by scale degree. For C major, enter 1, 6, 4, 5 to get C, Am, F, G. Each triad uses every other scale note. Degrees wrap through the current scale.","A dash leaves pitch unconstrained in that part. A column with DEGREE alone changes harmony without recalling a scene. Assign a ROLE to hear it."],
 ["Track harmony","ROLE · Free / Triad / Root / Third / Fifth / Seventh / Ninth","Free keeps the melody. Triad moves each pitch to the nearest chord tone. Root, Third, Fifth, Seventh and Ninth each select one chord member in a nearby octave. Chord changes affect new notes.","With CHRD connected, use Bass for the lowest voice, Voice 2 through Voice 5 for individual chord members or Nearest for a melody. Pinned notes and rests keep priority. Track lock protects against scene recall but does not bypass FORM."],
 ["Call length","STEPS · 2 / 4 / 8 / 16","The first block of steps is the call. The next block is the reply. The blocks alternate across the track. Use LENGTH of at least twice STEPS to hear a full pair.","Choose 4 with LENGTH 16 to make two pairs. The graph shows the first call in white and its answer in the accent color."],
 ["Motif reply","REPLY · per track","Echo repeats pitches. Rise and Fall shift them by two scale steps. Mirror reflects pitches around the opening note and Reverse reads the call backwards. Each answer keeps its own rhythm.","Replies work with the chain off. Pinned pitches in the call shape the answer. Rest positions use the underlying melody. Morph and chord roles can further shape the result. Choose Off to restore normal generation."]
];
points.push(
 ["CHORD IN","CHRD (Chord input) · 1 V per octave","Send up to 16 pitches through one cable. On FORM choose Bass for the lowest note or Nearest to steer the melody toward the chord. Free leaves the track alone.","Right-click Drift → Chord input timing. Note reads the chord at each step. Beat reads it once per beat. Bar reads it every four beats. Unplug CHRD to return to FORM."],
 ["RST · Reset","Reset pulse · 1 V threshold","A rising edge at 1 V queues a restart of all tracks and FORM on the next beat. Return to 0.1 V or less to rearm. Your notes and seeds stay intact.","Send the same reset pulse to Drift and your external sequencer before the first beat."],
 ["HOLD · Freeze playback","Gate at 1 V or higher · Global","Pauses the playheads and holds the gates of audible tracks high while Drift runs. Release the gate to continue.","Hold a note through a break. In the right-click menu, Clock during freeze controls whether CLK OUT keeps ticking."],
 ["ALL · Reseed all tracks","Trigger at 1 V · Unlocked tracks","Queues a different seed for each unlocked track. Trigger at 1 V and return to 0.1 V or less to rearm. Most directions switch seeds at the next loop.","Turn on TRACK LOCK for your bass, then send a pulse to ALL. The other tracks get fresh patterns while the bass keeps its seed."],
 ["ROOT · Root note","1 volt per octave · Global","Sets the home note of the scale for all tracks. Drift rounds the pitch to a semitone and ignores the octave. Unplug to restore the root chosen in the footer.","Send 0 V for C, 0.25 V for E♭ or 1 V for C again. Use OCT to change register."],
 ["WT · Weight","±10 V · All tracks","Unless WT is assigned to a macro, each volt adds 10 percentage points to the saved weight. Negative CV reduces it. The result stays within 0–100%. In C major, raising WT pulls more notes toward C, E and G. The rhythm stays the same.","Start with WT at 0% in the footer. A 5 V signal adds 50 percentage points. At 10 V the example below uses only C, E and G."],
 ["OCT · Octave","±10 V · CV target","Each volt adds 0.6 octaves, rounded to the nearest whole octave before adding it to the saved value. The CV field at the bottom selects the track. The final setting stays between −3 and +3 octaves.","Set Octave to 0 and choose CV 2. Send +5 V for three octaves up on track 2, or −5 V for three down."],
 ["HMNZ · Humanize","±10 V · CV target","Each volt adds 10 percentage points to HUMANIZE, limited to 0–100%. Negative CV reduces the delay. It keeps the pitches and tempo intact. The same seed repeats the same timing pattern.","Select CV 1 and set Humanize to 0%. Add 2 V for a subtle 20% push. At 10 V, notes can start up to half a step late. Listen against the steady click."],
 ["CLK OUT · Clock output","0 or 10 V · One pulse per beat","Sends the master beat even when tracks run at different rates. Each pulse stays high for half a beat.","Patch CLK OUT to CLK IN on a second Drift to share the tempo. Use a shared reset to align the first beat."]
);
const jackMap=[
 [19,'CLK IN',21,82],[60,'RST',51,82],[61,'HOLD',21,125],[62,'ALL',51,125],
 [63,'ROOT',21,198],[59,'CHRD',51,198],[24,'SEED',21,271],[64,'WT',51,271],
 [65,'OCT',21,314],[66,'HMNZ',51,314],[82,'FILL IN',36,15]
];
const knobCV=[
 ['Chance','0–10 V','Decides how often generated steps sound.','Set Chance to 25% and add 5 V to reach 75%.'],
 ['Variation','±5 V','Moves individual notes up or down the scale.','Start at 0 and add −2 V for downward variation at −40%.'],
 ['Octave jump','±5 V','Adds occasional leaps while leaving other notes in place.','Start at 0 and add 1 V for 20% upward jumps.'],
 ['Gate length','0–10 V','Changes how long each gate stays high.','Start at 5% and add 5 V to reach about 53%.'],
 ['Mutation','0–10 V','Changes part of the pattern each time it repeats.','Start at 0% and add 1 V to mutate about 10% per pass.'],
 ['Cycle chance','0–10 V','Sets how often the track skips a whole loop.','Start at 0% and add 5 V for a 50% chance of silence each loop.'],
 ['Degrees','±5 V','Shifts the melody by steps of the chosen scale.','Start at 0 and add 5 V for seven scale steps up.'],
 ['Rotate','±5 V','Moves the generated pattern around the loop.','Start at 0 and add 1 V to shift the pattern by 13 steps.']
];
for(const [name,range,what,example] of knobCV)
 points.push([name+' CV','±10 V · CV target',what+' The ring controls depth and direction. At full depth, '+range+' is the usual sweep. Negative voltages subtract from the base at positive depth.', 'At full positive depth, try this. '+example]);
points.push(
 ["GATE · Note on/off","1–10 V when high","A high gate starts a note. Its duration depends on Gate length and the number of repeated hits.","Connect GATE to an envelope’s gate input. Use the envelope to control the volume of your oscillator."],
 ["EOS · End of sequence","10 V for half a step","Marks the last step of each track-length count. A 16-step track sends a pulse on step 16, then again 16 steps later.","Patch EOS to a second sequencer’s clock input to advance it once per phrase."],
 ["VEL · Velocity","0–10 V · Last hit","Velocity is the strength of a note. Drift holds the last hit’s voltage until another hit arrives. A silent step does not reset it.","Set two hits to 30% and 80% velocity. Patch VEL to a filter’s cutoff input to hear the difference between 3 V and 8 V."]
);
points.push(
 ["LOW · Lowest note","Per track · Open by default","Choose a track, then drag LOW above the Seed field or right-click and enter a note such as C2. Lower pitches move up by whole octaves until they fit. C4 is 0 V.","Set LOW to C2 and HIGH to B2. A1 becomes A2. Double-click to reset a limit to Open. The range stays in place across BANK changes."],
 ["HIGH · Highest note","Per track · Open by default","Choose a track, then set the highest allowed note. Higher pitches move down by whole octaves. If no octave fits between LOW and HIGH, the step rests.","If LOW is higher than HIGH, both fields turn red. Widen the range or double-click to reopen a limit. Stored notes remain intact."]
);
points.push(["Step feel","Probability · Gate length · Microtiming · Condition","Select a step number and click FEEL below the grid. Click a segment to set a value. A means automatic. Right-click a strip to restore automatic control.","Use ARTICULATION for dynamics and flams. CONDITION selects when the note can play. BACK TO GRID keeps your edits. Try the listening exercise below."]);
points.push(
 ["Fill gate","FILL IN · 1 V or higher","With Capture → Record set to Drift outputs, a high gate on channel 1 enables FILL steps on all tracks. In CHRD pitch + FILL IN gate mode this jack records gates instead. The FILL button still works. Keep it high across the notes you want to hear.","For early notes, raise the gate before the shifted attack. The FILL button lights while the gate is active."],
 ["Fill button","FILL · Hold to play","Hold FILL to enable steps marked FILL on every track. Release it to return to the main pattern. When FILL IN is used for external capture, the button still enables fills.","To make a drum fill, select a snare step in EDIT, open FEEL, set probability to 100% and choose CONDITION then FILL."],
 ["Step conditions","ALWAYS · FIRST · LAST · FILL · PREV · EVERY","Select a step, open FEEL and click CONDITION. FIRST and LAST use the opening and closing bars of a FORM part. Outside FORM they use passes one and four of each four-pass group.","PREV means the preceding step played. EVERY 2 through EVERY 16 count visits to this step. Hold FILL for live accents, or use FILL IN when it is free of external capture. Right-click CONDITION to restore ALWAYS."]);
points.push(["Step articulation","ACCENT · GHOST · FLAM","Select a step in EDIT and open FEEL → ARTICULATION. Accent raises velocity. Ghost plays a quieter note. Combine either with a soft flam before the main hit.","Patch VEL (velocity) to the level input of a voltage-controlled amplifier. Right-click ARTICULATION to clear both settings."]);
points.push(["Step phrasing","Ratchets · Legato · Glide","Select a step and open EDIT → FEEL → PHRASING. MIN and MAX set the repeat range. LEGATO TO NEXT holds the last gate. GLIDE INTO STEP changes pitch smoothly on arrival.","Try MIN 2, MAX 5 and FASTER for a changing drum roll. Right-click PHRASING to reset these settings."]);
points.push(
 ["Groove transfer and fills","PLAY → GROOVE + FILLS","Choose a source track and drag Timing, Velocity and Gate Length to blend its groove into this track. Pitch and rests stay local.","Hold FILL to hear the selected style. Try Velvet Relay below."],
 ["Motif and evolution","Track menu","Remember a phrase, choose Reverse or Fragment, then set Distance and Return. Store each version in BANK.","See Velvet Relay, step 5."],
 ["Capture and link","Module menu","Capture recent bars as editable notes. For external capture, CHRD supplies up to eight pitches. FILL IN supplies matching gates or one shared mono gate. Each rising gate at 1 V records the pitch at 80% velocity. CV & link connects adjacent Drift modules.","See Velvet Relay, step 6."],
 ["Contour, gravity and tension","Melody & harmony","Contour shapes pitch. Gravity pulls notes toward chords. Tension introduces an approach to a phrase ending.","Use Relate and Follow to share material between tracks."],
 ["Arrangement and energy","Module menu","Set part names, loop points, transitions and ending behavior. Assign Energy to WT under CV & link.","See Velvet Relay for a live Atomic setup."]);
// Append controls to preserve existing chapter links, including #all/5.
const rollId=points.length;
points.push(["ROLL","New seed for the selected track","Press ROLL beside SEED. The button lights while the new seed waits for the next cycle. Drunk, Random, Clusters and Scatter apply it on the next step.","TRACK LOCK blocks ALL but still lets you use ROLL on this track."]);
const outputIds=[20,76,21,77,78];
// Absolute Rack panel coordinates (750 × 380). The editor starts at (207, 47).
const trackHeader=[26,212,51,117,21],trackLock=[33,336,51,73,21];
const fields=[
 [3,449,48,56,36],[rollId,505,48,30,36],[4,449,86,86,74],
 [5,449,162,86,36],[15,449,200,86,36],[6,449,238,86,36],[16,449,276,86,74]
];
const tour=[
 [[0,207,48,25,36],[1,232,86,165,36],[2,397,54,46,24],...fields],
 [trackHeader,[27,212,78,117,21],[28,333,78,106,21],[29,232,104,208,156],[30,232,262,208,18],[81,212,281,227,13],[31,212,296,227,22],[32,212,322,227,24],trackLock],
 [[51,213,77,226,27],[34,212,106,227,25],[35,212,133,227,25],[36,212,160,111,25],[37,328,160,111,25],[38,212,187,111,25],[39,328,187,111,25],[40,212,219,148,24],[41,365,219,74,24],[42,212,248,227,76],[87,212,326,227,21],trackLock],
 [[43,212,102,227,148],[44,212,257,111,25],[45,328,257,111,25],[46,212,288,227,26],trackLock],
 [[47,212,101,227,106],[48,212,217,110,29],[49,328,217,111,29],[50,212,277,224,65]],
 [[52,212,79,227,23],[53,212,125,227,23],[54,212,150,227,23],[55,212,175,227,23],[56,212,231,73,44],[57,289,231,73,44],[58,366,231,73,44],trackLock]
];
const common=[
 ...knobCV.map((_,i)=>[7+i,138,49+38*i,65,34]),
 [79,449,2,42,37],[80,493,2,42,37],
 [17,164,3,149,37],[83,317,2,46,38],[18,389,3,46,37],
 ...jackMap.map(([id,,x,y])=>[id,x-15,y-14,30,39]),
 [67,541,3,37,43],
 ...outputIds.map((id,i)=>[id,579+32*i,16,32,69]),
 [22,77,358,60,20],[23,141,358,242,20],
 [25,106,50,32,32],
 ...knobCV.map((_,i)=>[68+i,76,50+38*i,30,32])
];
const walks=[
 ["Forward","Move through the loop in order."],
 ["Reverse","Start at the last step and work back to the first."],
 ["Pendulum","Move back and forth, playing both endpoints twice."],
 ["Pong","Move back and forth without repeating the endpoints."],
 ["Drunk","50% forward, 25% stay, 25% back."],
 ["Random","Jump to any position, including the current step."],
 ["Phase Shift","Shift the melody one step per pass while the rests stay in place."],
 ["Shuffle","Play every step once per pass in a newly shuffled order."],
 ["Clusters","Repeat four neighboring steps three times, then move to another group."],
 ["Zigzag","Two steps ahead, one back. The cycle lasts twice the track length."],
 ["Rebound","The seed determines when to jump back to step one."],
 ["Converge","Alternate between the two ends and work toward the middle."],
 ["Diverge","Start in the middle and work toward the ends."],
 ["Scatter","Jump at random without repeating the current step."],
 ["Return","Return to step one between successive notes."]
];
