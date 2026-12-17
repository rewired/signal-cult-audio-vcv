# Signal Cult Audio for VCV Rack

> **Open beta · Windows x64 only for now** · **Transparency** — This plugin was coded with AI assistance.

**[Open the visual manual](https://rewired.github.io/signal-cult-audio-vcv/#all)** · [Try the melody lab](https://rewired.github.io/signal-cult-audio-vcv/#lab) · [Listen to the examples](https://rewired.github.io/signal-cult-audio-vcv/#patch) · [Deutsch](README.de.md)

**Drift** is the first module in Signal Cult Audio. Start with one melody. Pin its first note, bring in a second voice two steps behind it, then change the harmony on the next bar. Each of the eight tracks can keep a written part or generate a new variation.

[![Drift · Signal Cult Audio · VCV Rack](docs/captures/page0.png)](https://rewired.github.io/signal-cult-audio-vcv/#all)

## Drift 0.0.6 · DriftLab 2.0.0.6

Drift now occupies 50 HP. The new CHRD input accepts polyphonic chords. The bundled manual walks through the wiring in Mercy Circuit. Open [Velvet Relay](https://rewired.github.io/signal-cult-audio-vcv/#relay) to practice groove transfer and fills.

In EDIT, hover over a step to see why it stayed silent. Compare two bars with Capture → Keep Take or [hear how two tracks share space](https://rewired.github.io/signal-cult-audio-vcv/#edit/phrase).

## Downloads · v0.0.6

**Windows x64 · VCV Rack Free 2.6.6 · DriftLab 2.0.0.6**

- [Windows x64 · .vcvplugin](https://github.com/rewired/signal-cult-audio-vcv/releases/download/v0.0.6/DriftLab-2.0.0.6-win-x64.vcvplugin)
- [Offline manual · HTML · 204 MB](https://github.com/rewired/signal-cult-audio-vcv/releases/download/v0.0.6/SignalCultAudio-0.0.6-Manual.html)
- [8 example patches · ZIP](https://github.com/rewired/signal-cult-audio-vcv/releases/download/v0.0.6/SignalCultAudio-0.0.6-Patches.zip)
- [SHA-256](https://github.com/rewired/signal-cult-audio-vcv/releases/download/v0.0.6/SHA256SUMS.txt) · [Release notes](https://github.com/rewired/signal-cult-audio-vcv/releases/tag/v0.0.6)

In Rack choose **Help → Open user folder**, then quit Rack. Copy the plugin file into the `plugins-win-x64` subfolder and restart Rack. Search for **Signal Cult Audio → Drift**. Only the Windows configuration above has been tested.

Right-click Drift and choose **Manual**, or hover over it and press **Ctrl+F1**. Choose **Open visual manual** for the bundled offline edition.

## Make a two-voice canon in D minor

1. Patch V/OCT 1 to a VCO pitch input and GATE 1 to an ADSR gate input. Send SIN to a VCA, ENV to its CV input and the VCA output to AUDIO 1. Start at low volume.
2. Choose D, Minor and 80 BPM. On track 1 set Seed 986, Chance 100%, Length 8, Rate ×1 and Octave +1. Turn on RUN.
3. Repeat the wiring for track 2 and AUDIO 2. Match Chance, Length and Rate. Choose FOLLOW 1, ROTATE −2 and Octave 0. The right voice follows two beats behind and one octave lower.
4. Open [Stereo Canon](https://rewired.github.io/signal-cult-audio-vcv/#canon) to hear how the same eight notes change over a moving bass and two sustained voices.

## From a motif to a track

Draw notes and rests in EDIT. Use PLAY to distribute hits across a cycle, add ratchets or morph between two motifs. Store up to eight scenes in BANK and combine them with chords and replies in FORM. Each track has up to 64 steps, 29 rates and 15 playback directions. Patch pitch, gate, smooth modulation, end-of-sequence and velocity separately or group them into polyphonic cables.

Explore scene changes in [Four Scenes](https://rewired.github.io/signal-cult-audio-vcv/#scenes), rising answers in [Call and Response](https://rewired.github.io/signal-cult-audio-vcv/#response) and a generated fifth over written parts in [Black Vespers](https://rewired.github.io/signal-cult-audio-vcv/#vespers). Follow the bass and drums bar by bar in [Blacker Vespers](https://rewired.github.io/signal-cult-audio-vcv/#blacker) and [Druckkammer](https://rewired.github.io/signal-cult-audio-vcv/#druckkammer).

The eight patches use [VCV Free](https://library.vcvrack.com/Fundamental) and [Valley Plateau](https://library.vcvrack.com/Valley/Plateau). The three full tracks and Velvet Relay also use [Vult Modules Free](https://library.vcvrack.com/VultModulesFree). Mercy Circuit and Velvet Relay also require [Atomic](https://library.vcvrack.com/Atomic). Choose your device in AUDIO. The FLAC recordings play in your browser without Rack.

## Build from source

Use the [Rack toolchain](https://vcvrack.com/manual/Building) in MSYS2 MinGW64 with Python 3 and Rack SDK 2.6.6. Point RACK_DIR at the extracted SDK. Run these commands from the repository root.

```sh
make -j2
make dist
python -X utf8 docs/build.py --site _site
```

Find the plugin in `dist/`. Run `make manual` for the standalone `Drift.html`. [Tests](tests/README.md) · [Changelog](CHANGELOG.md)

## License and credits

Signal Cult Audio by rewired-vfx. Code is licensed under [GPL-3.0-or-later](LICENSE). Music, sequences, MIDI and recordings are excluded. See [notices](NOTICES.md) for graphics, fonts and screenshot credits. Thanks to VCV, the Oxanium authors, Chris Wellons, Valley and Vult.

Sister project · [Signal Cult Video](https://github.com/rewired/signal-cult-video-vcv)
