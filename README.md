# Signal Cult Audio for VCV Rack

[Plate](https://rewired.github.io/signal-cult-audio-vcv/plate/) · Label instrument rows with the new 4 HP Plate. Double-click to name a row. Right-click to select its modules, change the accent or jump to another Audio or Video Plate.

[← Signal Cult · All manuals and downloads](https://rewired.github.io/signal-cult-vcv/)

**Combined beta** · Audio, Video and Link now ship together as **Signal Cult** (`SignalCultRack`). Install the combined package once. This repository maintains the Audio source and manual. Standalone builds are for development only.

Use the example patches from this revision. Earlier personal patches, presets and takes may need to be recreated. Keep a backup of your original files and the matching old builds.

> **Open beta** · **Transparency** — This plugin was coded with AI assistance.

**[Signal Cult](https://rewired.github.io/signal-cult-vcv/)** · [Manuals](https://rewired.github.io/signal-cult-audio-vcv/) · [Deutsch](README.de.md)

| Drift · Eight-track sequencer · 50 HP | Filter Cult · 71 filter models · 30 HP |
| --- | --- |
| <a href="https://rewired.github.io/signal-cult-audio-vcv/drift/#all"><picture><source media="(prefers-color-scheme: light)" srcset="docs/drift/captures/page6.png"><img alt="Drift" src="docs/drift/captures/page0.png" width="480"></picture></a> | <a href="https://rewired.github.io/signal-cult-audio-vcv/filtercult/#tour"><picture><source media="(prefers-color-scheme: light)" srcset="docs/filtercult/media/day.png"><img alt="Filter Cult" src="docs/filtercult/media/panel.png" width="480"></picture></a> |
| Write a melody and let a second voice answer it. Pin the notes you want to keep and let Drift vary the rest across eight tracks. | From transistor ladders and lowpass gates to vowel filters, modal resonators and Spectral Freeze. Shape up to 16 voices in stereo. |
| [Panel tour](https://rewired.github.io/signal-cult-audio-vcv/drift/#all) · [Melody Lab](https://rewired.github.io/signal-cult-audio-vcv/drift/#lab) · [Patches](https://rewired.github.io/signal-cult-audio-vcv/drift/#patch) | [Panel tour](https://rewired.github.io/signal-cult-audio-vcv/filtercult/#tour) · [Listening Lab](https://rewired.github.io/signal-cult-audio-vcv/filtercult/#lab) · [First patch](https://rewired.github.io/signal-cult-audio-vcv/filtercult/#start) |

## Listen in your browser

**Filter Cult · [Hear all 71 filter models](https://rewired.github.io/signal-cult-audio-vcv/filtercult/#lab)**

Loop one phrase in the Listening Lab. Switch from **Acid Diode LP** to **Vowel Formant**, then try **Modal Resonator**. Use **Original** and **Filter** to hear what each model changes.

**Drift · [Stereo Canon](https://rewired.github.io/signal-cult-audio-vcv/drift/#canon)**

Follow eight notes from left to right. The second voice enters two beats later, an octave lower. Listen for the moving bass underneath the repeating melody.

## Install Signal Cult

1. Choose the combined `SignalCultRack` build matching your Rack platform and architecture.
2. In Rack, choose **Help → Open user folder** and quit Rack. Copy the packed `.vcvplugin` to the matching `plugins-<platform>-<architecture>` folder, restart Rack and search for **Signal Cult**.
3. Right-click a module and choose **Manual**. For offline use, save all three Audio HTML files in the same folder.

All examples use [Inklen Cable Colour Key](https://library.vcvrack.com/Inklen-CableColourKey/CableColourKey). The [Filter Cult patches](examples/filtercult) also need VCV Free and MindMeld Modular. Check the dependencies in each Drift tutorial. Select your audio device and start at low volume before pressing **RUN**.

## Cable colors

[Download the **signal cult** preset](https://raw.githubusercontent.com/rewired/signal-cult-audio-vcv/main/docs/signal%20cult.vcvm) for [Inklen Cable Colour Key](https://library.vcvrack.com/Inklen-CableColourKey/CableColourKey). Enable loading and saving colors and key mappings in Inklen, then load `signal cult.vcvm` from the module’s preset menu. This replaces Rack’s global cable palette.

The first four colors follow **Omri Cohen’s cable color convention**. Signal Cult adds four colors for video. Press a number while dragging a cable.

| Key | Color | Signal | Key | Color | Signal |
| --- | --- | --- | --- | --- | --- |
| 1 | Red | Audio | 5 | Purple | Video |
| 2 | Yellow | Pitch (V/oct) | 6 | Charcoal | Masks and key |
| 3 | Green | Modulation and other CV | 7 | Burnt orange | Distance fields |
| 4 | Blue | Clock, gates and triggers | 8 | Light gray | Color channels and alpha |

## Component development build

Use the [Rack toolchain](https://vcvrack.com/manual/Building) in MSYS2 MinGW64 with Python 3 and Rack SDK 2.6.6. Point RACK_DIR at the extracted SDK. Run these commands from the repository root.

```sh
make -j2
make dist
python -X utf8 docs/build.py --site _site
```

Find the plugin in `dist/`. Run `make manual` or `python -X utf8 docs/build.py` to build all three offline manuals and the release ZIP.

Drift, Filter Cult and Plate each use a `manual.json` in their own directory under `docs/`. Follow the [shared template guide](shared/kit/guidelines/DOCS-TEMPLATE-GUIDE.md) to add chapters or interactive exercises. Run `python -X utf8 docs/build.py --manuals-only` for offline HTML. With Playwright installed, run `node docs/check.cjs` for Drift and `node docs/filtercult/check.cjs` for Filter Cult. Check the hub with `node docs/check-site.cjs` after building the site.

The offline build writes the patches ZIP with all three Audio manuals and `signal cult.vcvm` to `release/v<version>/`. It also writes the standalone HTML downloads and `SHA256SUMS.txt` there. Place the built plugin in that folder first to include its checksum. `--site` builds only the web edition. [Tests](tests/README.md) · [Changelog](CHANGELOG.md)

## License and credits

Signal Cult Audio by rewired-vfx. Code is licensed under [GPL-3.0-or-later](LICENSE). Music, sequences, MIDI and recordings are excluded from the software license. You may play, study and experiment with the examples. Anyone, including the VCV Library, may distribute complete, unmodified official example packages free of charge with all notices intact. Separate publication, sampling and commercial use of the supplied music and recordings require permission. See [notices](NOTICES.md) for graphics, fonts and screenshot credits. Thanks to VCV, the Oxanium authors, Chris Wellons, Valley and Vult.

Sister project · [Signal Cult Video](https://github.com/rewired/signal-cult-video-vcv)
