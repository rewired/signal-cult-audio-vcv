# Changelog

## 2.1.0 · VCV Library candidate

The Rack manifest, package and manual now share one version. Routine updates increment the final number, starting with 2.1.1 and 2.1.2. A larger version change requires an explicit milestone. Existing module IDs and patch connections stay unchanged.

The credits document the Filter Cult models and clarify permission to share complete official example packages free of charge.

## v0.0.14

The visual manual keeps the selected port or parameter description directly below the control list on desktop and below the panel on phones. Drift now has a separate ROLL explanation and unobstructed panel captures. Existing patches need no migration.

## v0.0.13

Drift, Filter Cult and Plate now use the shared Signal Cult branding. The manual shows fresh Rack captures for every panel and all six Drift pages in both themes. Existing patches need no migration.

## v0.0.12 · Plate

Label instrument rows with the new 4 HP Plate. Double-click to name a row. Right-click to select its modules, change the accent or jump to another Audio or Video Plate. Existing patches need no migration.

## v0.0.11 · Plugin author

The Rack manifest now lists Signal Cult as the author. Module IDs, controls and patch compatibility are unchanged from v0.0.10.

## v0.0.10 · Windows build and verification

Drift now uses explicit names for track parameter IDs, note events and repeat counts. Formatting is consistent across the sequencer. The Windows build checks the plugin, compiles the Drift regression suite and runs Filter Cult model tests. Both manuals link back to the Signal Cult project index.

No module IDs, controls or patch wiring changed from the previous release. Patches from before Audio 0.0.9 or Video 0.9.1 still require the migration below.

## v0.0.9 · Plugin ID migration

**Breaking change.** Signal Cult Audio now uses `SignalCultAudio` (formerly `DriftLab`) and Signal Cult Video uses `SignalCultVideo` (formerly `SignalCult`). Module IDs, wiring and parameter numbers stay the same. A patch with the old IDs needs the old plugins until converted.

1. Back up your patches and module presets. Install the new builds of both plugins if your patch uses both.
2. Extract the Patches ZIP and open **Signal Cult Migration.html** locally. Select one or more original .vcv or .vcvm files and save each converted copy. Keep external media next to the patch as before.
3. Open the copy in Rack and check the modules and wiring before saving. For presets, use the new module's Load preset command. Keep the old builds until you have checked all copies. Do not save an original with missing modules.

## 0.0.8 · 2026-12-18

Rack manifest version 2.0.0.8. The plugin, module, port and parameter IDs are unchanged.

- Move FILL IN to the left input bank. Arrange the top buttons as RUN, RST, HOLD, FILL and ALL. ROLL now sits next to SEED on the selected track.
- Add a shared manual home page, keep old Drift links working and refresh both panel themes, clickable controls and example screenshots.
- Include Inklen Cable Colour Key and consistent signal colors in all 13 example patches and the Melody Lab template.
- All public examples and Melody Lab exports open stopped with no audio device selected. Install MindMeld PatchMaster and stoermelder PackOne (GLUE and GOTO), choose an output in Audio 2 and press Shift+1 to find RUN and RST. One press of RUN starts both sequencers in dual-Drift patches.
- The Patches ZIP includes Drift.html, FilterCult.html and the Inklen preset signal cult.vcvm. Extract the archive before opening either manual.

- Restore visible PackOne labels in Rack, including downloads from the Drift manual and Melody Lab. The patch controls and sound are unchanged.

## 0.0.7 · 2026-12-18

Rack manifest version 2.0.0.7. Drift stays at 50 HP. Parameter IDs through 609 retain their previous meaning.

- Add Filter Cult, a 30 HP polyphonic stereo filter with 71 models, two example patches and a separate online manual. The plugin keeps the `DriftLab` ID so existing patches still load. The module IDs are `Drift` and `FilterCult`.
- Choose a starting point with grouped undo or apply an Ensemble role to generated steps. Pinned notes and rests keep priority.
- Play 16 arpeggio patterns over the scale, FORM or polyphonic CHRD. Set the number of octaves and the first pattern position.
- Use Breath, four-bar Memory, Conversation, Borrow and Journey per track. Drive Journey from FORM or the existing WT input in Energy mode.
- Capture suggests two-bar windows based on repeated notes, rhythmic changes and root endings. Audition them before writing steps.
- The Architecture of Silence pairs a sustained sine sub with a lightly driven upper octave and 75 ms pitch slides.
- The manual adds an interactive arpeggiator and three full arrangements with patch downloads, stereo FLAC recordings and section markers.

## 0.0.6 · 2026-12-17

Rack manifest version 2.0.0.6.

- Added a last-visit explanation in EDIT, two-bar Keep Take comparison with undo, phrase endings via Land on and track interaction via Leave Space. The EDIT exercise demonstrates the pitch and rhythm changes.
- Added GROOVE + FILLS to PLAY. Borrow timing, velocity and gate length independently and trigger temporary fills.
- Added contour, gravity, tension, extended chord roles, motif transformations, track relationships and evolving variations. Seeds now reach 999999 with an optional wider CV range.
- Added a rolling 64-bar capture buffer, arrangement controls, shared modulation targets and transport and scene links between adjacent Drifts.
- Added Velvet Relay with a Rack patch, an interactive FLAC exercise and six lessons. The source checkout includes an experimental MIDI conversion tool.
- Added seeded ratchet ranges, even or changing hit spacing, legato and pitch glide in FEEL → PHRASING. The EDIT listening exercise now groups controls and folds away explanations.
- Added per-step accents, ghost notes and adjustable flam spacing in FEEL → ARTICULATION. The manual includes a listening exercise and a velocity patch.
- Added FIRST, LAST, FILL, PREV and EVERY 2–16 under FEEL, a momentary FILL button and a FILL IN gate jack. Existing input and parameter IDs are unchanged.
- EDIT now offers per-step probability, gate length and early or late microtiming via FEEL.
- Added CHRD for up to 16 incoming pitches. FORM can follow the bass, individual voices or the nearest chord tone.
- Choose Note, Beat or Bar under Chord input timing. The Mercy Circuit tutorial includes a listening comparison.
- Expanded Drift to 50 HP and grouped inputs on the left. Existing port IDs are unchanged. Allow four extra HP in older patches.
- Added Mercy Circuit, a 105 BPM Atomic arrangement with an interactive tutorial and stereo FLAC.
- Expanded jack descriptions and added listening comparisons for Weight and Humanize.

## [0.0.5](https://github.com/rewired/signal-cult-audio-vcv/releases/tag/v0.0.5) · 2026-12-17

First public Signal Cult Audio release. Windows x64, Rack Free 2.6.6. Manifest version 2.0.0.5.

- Drift sequences eight tracks with up to 64 steps each. Edit individual notes, shape rhythms, store scenes and combine chord roles and motif replies in FORM.
- The interactive manual includes a melody lab, four starter patches, two full arrangements and stereo FLAC recordings.
- Added Rack manual URLs, bounded parameter reads and reset handling for transport, trigger and seed CV state.
- Preserved the DriftLab plugin slug, Drift model slug and existing port and parameter numbers. Earlier patches retain their wiring.
