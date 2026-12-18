# Drift MIDI exchange

Run these commands from the source checkout with Python 3.9 or later in a virtual environment. Choose new output filenames each time.

```sh
python -m pip install -r tools/requirements-midi.txt
python tools/drift_midi.py "examples/Drift - Velvet Relay.vcv" drums.mid --instance 2
python tools/drift_midi.py drums.mid sketch.vcv --bar 1
```

For a generated line, first recall a Capture into the track and save the Rack patch. Export reads the current written notes and stored velocities from one Drift in file order. It writes eight MIDI tracks with fixed note lengths on a sixteenth-note grid. Live CV, articulation, repeats, scale processing and scene changes are outside this format.

Import starts at the selected bar in 4/4 and copies four bars into a new Rack patch. It uses the first tempo and keeps the first attack in each rounded grid slot. Type 0 files split by channel. Type 1 files use up to eight populated tracks in file order. An unmodified Drift export retains empty track positions. The template wires the first two voices. Patch the other outputs to hear all lanes.

## Ensemble arrangements

Run `python tools/arrangements.py` from the checkout to regenerate the three 0.0.7 patches. This overwrites their .vcv files. Their starting wiring comes from Velvet Relay. Each piece supplies its own eight-part score, harmony, rhythm and sound settings.

For an offline bounce use the isolated Rack setup and compile_test function in tests/README.md. The renderer is specific to these arrangements. It connects the eight adjacent Atomic QNTs to SEQ and reads both inputs of module 8 without opening an audio device. Use the durations and gains below for the other two pieces.

```sh
compile_test tools/drift_render.cpp -o build/drift_render.exe
build/drift_render.exe "$RACK_HOME" "$PWD/build/profile" "$PWD/examples/Drift - Saints in Static.vcv" 142 build/saints.f32
ffmpeg -f f32le -ar 48000 -ac 2 -i build/saints.f32 -af "volume=4.7dB,afade=t=in:st=0:d=0.01,afade=t=out:st=137:d=4.9" -sample_fmt s16 -c:a flac build/saints.flac
```

| Piece | Seconds | Gain | Fade start | Fade length |
| --- | ---: | ---: | ---: | ---: |
| The Architecture of Silence | 157 | +7.3 dB | 151 | 5.9 |
| Saints in Static | 142 | +4.7 dB | 137 | 4.9 |
| Betonherz | 162 | +8.5 dB | 157 | 4.9 |

Check peaks again after rendering. Oscillator phases, noise sources and effects can vary between runs.
