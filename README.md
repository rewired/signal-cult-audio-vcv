# Signal Cult Audio for VCV Rack

> **Open beta · Windows x64 only for now** · **Transparency** — This plugin was coded with AI assistance.

**[Module manuals](https://rewired.github.io/signal-cult-audio-vcv/)** · [Try the melody lab](https://rewired.github.io/signal-cult-audio-vcv/drift/#lab) · [Listen to the examples](https://rewired.github.io/signal-cult-audio-vcv/drift/#patch) · [Deutsch](README.de.md)

**Drift** is the first module in Signal Cult Audio. Start with one melody. Pin its first note, bring in a second voice two steps behind it, then change the harmony on the next bar. Each of the eight tracks can keep a written part or generate a new variation.

**Filter Cult** is a 30 HP stereo filter with 71 models, 16 voices, CV rings and a spectrum analyzer. [Manual and Listening Lab](https://rewired.github.io/signal-cult-audio-vcv/filtercult/#tour) · [Examples](examples/filtercult).

The Rack plugin ID remains `DriftLab` for compatibility with saved patches. The module IDs are `Drift` and `FilterCult`. All examples use [Inklen Cable Colour Key](https://library.vcvrack.com/Inklen-CableColourKey/CableColourKey). The two filter examples also require VCV Free and MindMeld Modular. Check the audio device before pressing RUN.

<a href="https://rewired.github.io/signal-cult-audio-vcv/drift/#all">
  <picture>
    <source media="(prefers-color-scheme: light)" srcset="docs/drift/captures/page6.png">
    <img alt="Drift · 50 HP · Signal Cult Audio · VCV Rack" src="docs/drift/captures/page0.png">
  </picture>
</a>

## Drift 0.0.8 · DriftLab 2.0.0.8

FILL IN now sits above the left input bank. The top row reads RUN, RST, HOLD, FILL and ALL. Press ROLL beside SEED to reseed just the selected track.

Select a track and right-click **Start from** for a musical starting point. **Ensemble** changes roles without rewriting the grid. Open the offline manual and choose Ensemble & arp to hear sixteen patterns and explore Breath, Memory, Borrow, Conversation and Journey. Three full tracks demonstrate the new controls. Drift occupies 50 HP.

## Downloads for v0.0.8

**Windows x64 · VCV Rack Free 2.6.6 · DriftLab 2.0.0.8**

- [Windows plugin for Drift and Filter Cult](https://github.com/rewired/signal-cult-audio-vcv/releases/download/v0.0.8/DriftLab-2.0.0.8-win-x64.vcvplugin)
- [Drift · Offline manual · HTML](https://github.com/rewired/signal-cult-audio-vcv/releases/download/v0.0.8/SignalCultAudio-0.0.8-Drift-Manual.html)
- [Filter Cult · Offline manual · HTML](https://github.com/rewired/signal-cult-audio-vcv/releases/download/v0.0.8/SignalCultAudio-0.0.8-FilterCult-Manual.html)
- [13 example patches · ZIP](https://github.com/rewired/signal-cult-audio-vcv/releases/download/v0.0.8/SignalCultAudio-0.0.8-Patches.zip)
- [SHA-256 checksums](https://github.com/rewired/signal-cult-audio-vcv/releases/download/v0.0.8/SHA256SUMS.txt) · [Release notes](https://github.com/rewired/signal-cult-audio-vcv/releases/tag/v0.0.8)

In Rack, choose **Help → Open user folder** and quit Rack. Copy the `.vcvplugin` file into `plugins-win-x64` and restart Rack. Search for **Signal Cult Audio** to find **Drift** and **Filter Cult**.

Right-click either module and choose **Manual**, or hover over it and press **Ctrl+F1**. Save both HTML files in the same folder to follow links between the manuals offline.

## Make a two-voice canon in D minor

1. Patch V/OCT 1 to a VCO pitch input and GATE 1 to an ADSR gate input. Send SIN to a VCA, ENV to its CV input and the VCA output to AUDIO 1. Start at low volume.
2. Choose D, Minor and 80 BPM. On track 1 set Seed 986, Chance 100%, Length 8, Rate ×1 and Octave +1. Turn on RUN.
3. Repeat the wiring for track 2 and AUDIO 2. Match Chance, Length and Rate. Choose FOLLOW 1, ROTATE −2 and Octave 0. The right voice follows two beats behind and one octave lower.
4. Open [Stereo Canon](https://rewired.github.io/signal-cult-audio-vcv/drift/#canon) to hear how the same eight notes change over a moving bass and two sustained voices.

## From a motif to a track

Draw notes and rests in EDIT. Use PLAY to distribute hits across a cycle, add ratchets or morph between two motifs. Store up to eight scenes in BANK and combine them with chords and replies in FORM. Each track has up to 64 steps, 29 rates and 15 playback directions. Patch pitch, gate, smooth modulation, end-of-sequence and velocity separately or group them into polyphonic cables.

Explore scene changes in [Four Scenes](https://rewired.github.io/signal-cult-audio-vcv/drift/#scenes), rising answers in [Call and Response](https://rewired.github.io/signal-cult-audio-vcv/drift/#response) and a generated fifth over written parts in [Black Vespers](https://rewired.github.io/signal-cult-audio-vcv/drift/#vespers). Follow the bass and drums bar by bar in [Blacker Vespers](https://rewired.github.io/signal-cult-audio-vcv/drift/#blacker) and [Druckkammer](https://rewired.github.io/signal-cult-audio-vcv/drift/#druckkammer).

The eleven patches use [VCV Free](https://library.vcvrack.com/Fundamental) and [Valley Plateau](https://library.vcvrack.com/Valley/Plateau). Blacker Vespers, Druckkammer, Mercy Circuit and Velvet Relay also use [Vult Modules Free](https://library.vcvrack.com/VultModulesFree). Mercy Circuit and Velvet Relay also require [Atomic](https://library.vcvrack.com/Atomic). The three new tracks also require Atomic, Vult Modules Free, Surge XT and PUNO Vintage. Choose your device in AUDIO. The FLAC recordings play in your browser without Rack.

## Build from source

Use the [Rack toolchain](https://vcvrack.com/manual/Building) in MSYS2 MinGW64 with Python 3 and Rack SDK 2.6.6. Point RACK_DIR at the extracted SDK. Run these commands from the repository root.

```sh
make -j2
make dist
python -X utf8 docs/build.py --site _site
```

Find the plugin in `dist/`. Run `make manual` for standalone copies of `Drift.html` and `FilterCult.html`. [Tests](tests/README.md) · [Changelog](CHANGELOG.md)

## License and credits

Signal Cult Audio by rewired-vfx. Code is licensed under [GPL-3.0-or-later](LICENSE). Music, sequences, MIDI and recordings are excluded. See [notices](NOTICES.md) for graphics, fonts and screenshot credits. Thanks to VCV, the Oxanium authors, Chris Wellons, Valley and Vult.

Sister project · [Signal Cult Video](https://github.com/rewired/signal-cult-video-vcv)
