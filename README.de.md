# Signal Cult Audio für VCV Rack

> **Offene Beta · Vorerst nur für Windows x64** · **Transparenz** — Dieses Plugin wurde mit KI-Unterstützung programmiert.

**[Modulhandbücher](https://rewired.github.io/signal-cult-audio-vcv/)** · [Melodielabor](https://rewired.github.io/signal-cult-audio-vcv/drift/#lab) · [Beispiele anhören](https://rewired.github.io/signal-cult-audio-vcv/drift/#patch) · [English](README.md)

**Drift** ist das erste Modul von Signal Cult Audio. Aus einer Tonfolge werden acht Stimmen. Halte den ersten Ton fest, lass eine zweite Spur zwei Schritte später einsetzen und wechsle beim nächsten Takt die Harmonie. Du entscheidest, welche Noten bei jeder Wiederholung gleich bleiben.

**Filter Cult** ist ein 30-HP-Stereofilter mit 71 Modellen, 16 Stimmen, CV-Ringen und einer Spektrumanzeige. [Handbuch und Hörlabor](https://rewired.github.io/signal-cult-audio-vcv/filtercult/#tour) · [Beispiele](examples/filtercult).

Die Rack-Plugin-ID bleibt für bestehende Patches `DriftLab`. Die Modul-IDs sind `Drift` und `FilterCult`. Alle Beispiele verwenden [Inklen Cable Colour Key](https://library.vcvrack.com/Inklen-CableColourKey/CableColourKey). Die beiden Filterbeispiele benötigen zusätzlich VCV Free und MindMeld Modular. Prüfe das Audiogerät vor dem Start mit RUN.

<a href="https://rewired.github.io/signal-cult-audio-vcv/drift/#all">
  <picture>
    <source media="(prefers-color-scheme: light)" srcset="docs/drift/captures/page6.png">
    <img alt="Drift · 50 HP · Signal Cult Audio · VCV Rack" src="docs/drift/captures/page0.png">
  </picture>
</a>

## Drift 0.0.8 · DriftLab 2.0.0.8

FILL IN sitzt oben links bei den Eingängen. Die Tastenfolge lautet RUN, RST, HOLD, FILL und ALL. Mit ROLL neben SEED würfelst du nur die gewählte Spur neu.

Wähle eine Spur und öffne per Rechtsklick **Start from** für einen musikalischen Einstieg. Unter **Ensemble** wechselst du die Rolle und behältst dabei die geschriebenen Noten. Das Offline-Handbuch enthält unter Ensemble & arp sechzehn hörbare Figuren und erklärt Breath, Memory, Borrow, Conversation und Journey. Drei neue Stücke zeigen die Funktionen im Einsatz. Drift bleibt bei 50 HP.

## Downloads für Version 0.0.8

**Windows x64 · VCV Rack Free 2.6.6 · DriftLab 2.0.0.8**

- [Windows-Plugin für Drift und Filter Cult](https://github.com/rewired/signal-cult-audio-vcv/releases/download/v0.0.8/DriftLab-2.0.0.8-win-x64.vcvplugin)
- [Drift · Offline-Handbuch · HTML](https://github.com/rewired/signal-cult-audio-vcv/releases/download/v0.0.8/SignalCultAudio-0.0.8-Drift-Manual.html)
- [Filter Cult · Offline-Handbuch · HTML](https://github.com/rewired/signal-cult-audio-vcv/releases/download/v0.0.8/SignalCultAudio-0.0.8-FilterCult-Manual.html)
- [13 Beispielpatches · ZIP](https://github.com/rewired/signal-cult-audio-vcv/releases/download/v0.0.8/SignalCultAudio-0.0.8-Patches.zip)
- [SHA-256-Prüfsummen](https://github.com/rewired/signal-cult-audio-vcv/releases/download/v0.0.8/SHA256SUMS.txt) · [Versionshinweise](https://github.com/rewired/signal-cult-audio-vcv/releases/tag/v0.0.8)

Wähle in Rack **Help → Open user folder** und beende Rack. Kopiere die Datei mit der Endung `.vcvplugin` in den Unterordner `plugins-win-x64` und starte Rack neu. Unter **Signal Cult Audio** findest du **Drift** und **Filter Cult**.

Mit **Rechtsklick → Manual** oder **Strg+F1** über dem jeweiligen Modul öffnest du das englische Online-Handbuch. Speichere beide HTML-Dateien im selben Ordner, damit die Links zwischen den Handbüchern auch offline funktionieren.

## Ein Kanon in d-Moll

1. Verkable V/OCT 1 mit V/OCT eines VCO und GATE 1 mit GATE eines ADSR. Verbinde SIN mit dem VCA-Eingang, ENV mit dessen CV-Eingang und den VCA-Ausgang mit AUDIO 1. Beginne leise.
2. Wähle D, Minor und 80 BPM. Stelle Spur 1 auf Seed 986, Chance 100 %, Länge 8, Rate ×1 und Oktave +1. Aktiviere RUN.
3. Baue denselben Signalweg für Spur 2 und AUDIO 2. Übernimm Chance, Länge und Rate. Wähle FOLLOW 1, ROTATE −2 und Oktave 0. Die rechte Stimme folgt zwei Schläge später und eine Oktave tiefer.
4. Öffne [Stereo Canon](https://rewired.github.io/signal-cult-audio-vcv/drift/#canon), um die Akkordflächen und den wandernden Bass zu hören.

## Vom Motiv zum Stück

Mit EDIT zeichnest du Noten und Pausen. PLAY verteilt Anschläge im Raster, setzt Mehrfachschläge und überblendet zwei Motive. BANK speichert acht Szenen. FORM verbindet sie mit Akkorden und musikalischen Antworten. Die acht Spuren haben jeweils bis zu 64 Schritte, 29 Geschwindigkeiten und 15 Laufrichtungen. Tonhöhe, Gate, kontinuierliche Modulation, Sequenzende und Anschlagstärke lassen sich einzeln oder polyphon abgreifen.

[Four Scenes](https://rewired.github.io/signal-cult-audio-vcv/drift/#scenes) zeigt Szenenwechsel, [Call and Response](https://rewired.github.io/signal-cult-audio-vcv/drift/#response) die Antwortfunktion und [Black Vespers](https://rewired.github.io/signal-cult-audio-vcv/drift/#vespers) das Zusammenspiel aus festen Noten und erzeugten Quinten. In [Blacker Vespers](https://rewired.github.io/signal-cult-audio-vcv/drift/#blacker) und [Druckkammer](https://rewired.github.io/signal-cult-audio-vcv/drift/#druckkammer) kannst du Bass und Schlagzeug taktweise verfolgen.

Die elf Beispielpatches benötigen [VCV Free](https://library.vcvrack.com/Fundamental) und [Valley Plateau](https://library.vcvrack.com/Valley/Plateau). Für Blacker Vespers, Druckkammer, Mercy Circuit und Velvet Relay brauchst du zusätzlich [Vult Modules Free](https://library.vcvrack.com/VultModulesFree). Für Mercy Circuit und Velvet Relay brauchst du außerdem [Atomic](https://library.vcvrack.com/Atomic). Für die drei neuen Stücke brauchst du außerdem Atomic, Vult Modules Free, Surge XT und PUNO Vintage. Wähle in AUDIO dein Gerät. Im Browser kannst du die FLAC-Dateien auch ohne Rack abspielen.

## Selbst kompilieren

Öffne MSYS2 MinGW64 mit der [Rack-Entwicklungsumgebung](https://vcvrack.com/manual/Building), Python 3 und dem Rack SDK 2.6.6. Setze RACK_DIR auf den entpackten SDK-Ordner. Führe die Befehle im Projektverzeichnis aus.

```sh
make -j2
make dist
python -X utf8 docs/build.py --site _site
```

Das Paket liegt in `dist/`. `make manual` erzeugt `Drift.html` und `FilterCult.html` separat. [Tests](tests/README.md) · [Änderungen](CHANGELOG.md)

## Lizenz und Mitwirkende

Signal Cult Audio von rewired-vfx. Der Code steht unter [GPL-3.0-or-later](LICENSE). Musik, Sequenzen, MIDI und Aufnahmen sind ausgenommen. Für Logos, Schriften und Screenshots gelten die [gesonderten Hinweise](NOTICES.md). Danke an VCV, die Oxanium-Autoren, Chris Wellons, Valley und Vult.

Schwesterprojekt · [Signal Cult Video](https://github.com/rewired/signal-cult-video-vcv)
