# Signal Cult Audio for VCV Rack

> **Open beta · Windows x64 only for now** · **Transparency** — This plugin was coded with AI assistance.

**[Download](https://github.com/rewired/signal-cult-audio-vcv/releases/latest)** · [Manuals](https://rewired.github.io/signal-cult-audio-vcv/) · [Deutsch](README.de.md)

| Drift · Eight-track sequencer · 50 HP | Filter Cult · Stereo filter · 30 HP |
| --- | --- |
| <a href="https://rewired.github.io/signal-cult-audio-vcv/drift/#all"><picture><source media="(prefers-color-scheme: light)" srcset="docs/drift/captures/page6.png"><img alt="Drift" src="docs/drift/captures/page0.png" width="480"></picture></a> | <a href="https://rewired.github.io/signal-cult-audio-vcv/filtercult/#tour"><picture><source media="(prefers-color-scheme: light)" srcset="docs/filtercult/media/day.png"><img alt="Filter Cult" src="docs/filtercult/media/panel.png" width="480"></picture></a> |
| Write a melody and let a second voice answer it. Pin the notes you want to keep and let Drift vary the rest across eight tracks. | Sweep a low-pass filter through white noise or pluck a chord with a gate. Choose from 71 models and shape up to 16 voices in stereo. |
| [Panel tour](https://rewired.github.io/signal-cult-audio-vcv/drift/#all) · [Melody Lab](https://rewired.github.io/signal-cult-audio-vcv/drift/#lab) · [Patches](https://rewired.github.io/signal-cult-audio-vcv/drift/#patch) | [Panel tour](https://rewired.github.io/signal-cult-audio-vcv/filtercult/#tour) · [Listening Lab](https://rewired.github.io/signal-cult-audio-vcv/filtercult/#lab) · [First patch](https://rewired.github.io/signal-cult-audio-vcv/filtercult/#start) |

## Listen in your browser

**Filter Cult · [Plucked strings](https://rewired.github.io/signal-cult-audio-vcv/filtercult/#notes)**

Listen to a four-voice C major chord. Each gate plucks a virtual string in the Karplus-Strong model. Open the patch in Rack and turn **SHAPE** to hear the strings decay faster or ring out longer.

**Drift · [Stereo Canon](https://rewired.github.io/signal-cult-audio-vcv/drift/#canon)**

Follow eight notes from left to right. The second voice enters two beats later, an octave lower. Listen for the moving bass underneath the repeating melody.

## Install both modules

1. Download the Windows plugin from the [latest release](https://github.com/rewired/signal-cult-audio-vcv/releases/latest). The same page has both offline manuals and 13 example patches.
2. In Rack, choose **Help → Open user folder** and quit Rack. Copy the `.vcvplugin` file into `plugins-win-x64`, restart Rack and search for **Signal Cult Audio**.
3. Right-click either module and choose **Manual**. For offline use, save both HTML files in the same folder.

All examples use [Inklen Cable Colour Key](https://library.vcvrack.com/Inklen-CableColourKey/CableColourKey). The [Filter Cult patches](examples/filtercult) also need VCV Free and MindMeld Modular. Check the dependencies in each Drift tutorial. Select your audio device and start at low volume before pressing **RUN**.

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
