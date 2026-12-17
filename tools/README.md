# Drift MIDI exchange

Run these commands from the source checkout with Python 3.9 or later in a virtual environment. Choose new output filenames each time.

```sh
python -m pip install -r tools/requirements-midi.txt
python tools/drift_midi.py "examples/Drift - Velvet Relay.vcv" drums.mid --instance 2
python tools/drift_midi.py drums.mid sketch.vcv --bar 1
```

For a generated line, first recall a Capture into the track and save the Rack patch. Export reads the current written notes and stored velocities from one Drift in file order. It writes eight MIDI tracks with fixed note lengths on a sixteenth-note grid. Live CV, articulation, repeats, scale processing and scene changes are outside this format.

Import starts at the selected bar in 4/4 and copies four bars into a new Rack patch. It uses the first tempo and keeps the first attack in each rounded grid slot. Type 0 files split by channel. Type 1 files use up to eight populated tracks in file order. An unmodified Drift export retains empty track positions. The template wires the first two voices. Patch the other outputs to hear all lanes.
