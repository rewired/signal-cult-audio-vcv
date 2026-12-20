# Signal Cult Audio · Notices

## Software

Copyright © 2026 rewired-vfx and contributors. The Signal Cult Audio source for Drift, Filter Cult and Plate, manual code, original written documentation and technical patch wiring are licensed under the GNU General Public License, version 3 or any later version. See [LICENSE](LICENSE). The software comes without warranty. For published builds, use the matching tag in the [source repository](https://github.com/rewired/signal-cult-audio-vcv/tags).

## Music and recordings

Music, arrangements, composed patterns, musical sequences, MIDI performances and sound recordings © 2026 Signal Cult. These works are excluded from the software license, including musical data in the example patches, scene banks, lab template, transcriptions, FLAC files, bass MIDI, tutorials and both editions of the manual. This covers Four Scenes, Stereo Canon, Call and Response, Black Vespers, Blacker Vespers, Druckkammer, Mercy Circuit, Velvet Relay, The Architecture of Silence, Saints in Static and Betonherz.

You may download and play the examples free of charge, study them and experiment with the patches. You may share complete, unmodified official example packages free of charge with all copyright and license notices intact. The VCV Library may distribute these packages as part of the official distribution under the same conditions.

This permission does not cover separate publication or redistribution of the supplied music, sampling or commercial exploitation of the music or recordings. All other rights in these works are reserved. These terms apply only to the supplied musical content. They do not limit the GPL rights in the software and technical patch wiring or claim any rights in your own music.

## Code and assets

| Material | Origin and terms |
| --- | --- |
| Filter Cult | Filter models in src/filtercult/oxo come from Oxo Synth2+ EngineCore under the [MIT license](licenses/OxoSynth2.txt). The EngineCore models include Synth1 response measurements and generated tables (Filter.hpp and MeasuredTables.hpp), and a model of Haible’s 1998 four-pole VCF (Jh2040.hpp). These references identify the measured instrument and circuit. The additional DSP, Rack integration and manual are covered by the project GPL. |
| Sequencer and editor | Drift implements seeded scale selection, mutation, rhythmic distribution, pitch mapping, editing and scene playback in src/. The browser demonstrator is in docs/drift/lab.js. |
| Integer mixer | The shifts and multipliers in the mix function in src/drift/line.hpp and its JavaScript counterpart match lowbias32 from Chris Wellons’ [hash-prospector](https://github.com/skeeto/hash-prospector). [Unlicense](licenses/hash-prospector.txt). |
| Panels and diagrams | Signal Cult Audio panel templates in res/Drift*.svg and original signal-flow diagrams in docs/drift/media are covered by the project GPL. |
| Shared marks | The Signal Cult logo and both favicon variants are original work by rewired-vfx. The four light and dark brand SVGs are also available under [GPL-3.0-or-later](LICENSE). Earlier permissions remain valid. |
| Oxanium SemiBold | Copyright 2019 [The Oxanium Project Authors](https://github.com/sevmeyer/oxanium). [SIL Open Font License 1.1](licenses/Oxanium-OFL.txt). The font is included in res/brand and in the manual. Rack supplies its UI font, Share Tech Mono, DSEG7 and Nunito at runtime. |
| Host and SDK | [VCV Rack Free 2.6.6](https://github.com/VCVRack/Rack/blob/v2.6.6/LICENSE.md), copyright © 2016–2023 VCV, GPL-3.0-or-later with the VCV Rack Non-Commercial Plugin License Exception. The SDK supplies API headers, including the controls, DSP utilities and drawing interfaces. Rack supplies the engine, GUI and library services. No SDK or host binary is included. See [Rack dependency notices](https://github.com/VCVRack/Rack/blob/v2.6.6/LICENSE-dist.md). |
| Compiler runtime | MinGW-w64 GCC and libstdc++ with the [GCC Runtime Library Exception 3.1](licenses/GCC-Runtime-Exception.txt). |
| Rack captures | docs/drift/captures and docs/filtercult/media and the example PNGs show real Rack sessions. Component Library artwork © 2016–2023 [VCV](https://vcvrack.com/), [CC BY-NC 4.0](https://creativecommons.org/licenses/by-nc/4.0/). The manual adds interactive markers over the panel. Core and [Fundamental](https://github.com/VCVRack/Fundamental/blob/v2/LICENSE.md) module designs © VCV, [CC BY-NC-ND 4.0](https://creativecommons.org/licenses/by-nc-nd/4.0/). Designs remain the property of their respective authors. |

## Patch dependencies

The files in examples/ contain Rack configuration, wiring and musical data. Install the referenced plugins separately. The referenced plugin binaries are installed separately. Patches can include saved module state.

- [Inklen Cable Colour Key](https://library.vcvrack.com/Inklen-CableColourKey/CableColourKey), [Stoermelder PackOne](https://library.vcvrack.com/Stoermelder-P1) and [MindMeld](https://library.vcvrack.com/MindMeldModular) are used where indicated by the patch.

- [VCV Free](https://library.vcvrack.com/Fundamental) 2.6.4, GPL-3.0-or-later source, and Rack Core 2.6.6.
- [Valley](https://github.com/ValleyAudio/ValleyRackFree) 2.4.5, Plateau by Dale Johnson / Valley Audio Soft, GPL-3.0-or-later.
- [Vult Modules Free](https://library.vcvrack.com/VultModulesFree) 2.0.17 by Leonardo Laguna Ruiz / Vult-DSP, proprietary. The Blacker Vespers and Druckkammer tutorials use original routing diagrams. No Trummor panel files are included.
- [Atomic](https://atomic-modular.com/) 2.0.10 by Jakub Ciupinski. Mercy Circuit uses QNT and SEQ. Velvet Relay also uses CV, CRV and ATN. The plugin is installed separately.

The three Ensemble arrangements also require [Surge XT](https://github.com/surge-synthesizer/surge-rack) 2.2.9.0 for the FM2 oscillator and [PUNO Vintage](https://www.punoelectronicinstruments.com/) 2.3.0 for SWIRL and KELVOR DIST. Install these plugins separately.

Recordings were rendered from the patches and prepared with FFmpeg. The encoder, Python, Node.js, Playwright and the test browser are external tools. VCV and other product names identify compatibility and their respective owners. Signal Cult Audio is independent of VCV.
