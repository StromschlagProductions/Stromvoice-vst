# Stromvoice 0.1 DEV

**Zero Latency Narrator Channel · Stromschlag Audio · LIVE SERIES**

JUCE-Sprachprozessor für Narration, Hörspiel, Voice-over und Live-Moderation.
Drei Makroregler: CLEAN, ENHANCE und DYNAMICS. Lokale LEARN-VOICE-Kalibrierung.
Kausale Verarbeitung mit 0 Samples Transport- und Host-Latenz. Keine Aufnahme wird gespeichert.

Dies ist eine Entwicklungsversion zur manuellen Abnahme in Studio One Pro 8, kein offizielles Release.

[Installation und Bedienung](docs/INSTALLATION.md) · [DSP und Parameter](docs/TECHNIK.md) · [Designreferenz](docs/DESIGNREFERENZ.md)

## DEV-Downloads

- [Windows x64 VST3](https://github.com/StromschlagProductions/Stromvoice-vst/raw/refs/heads/dev/0.1/downloads/Stromvoice-0.1-DEV-Windows-x64-VST3.zip)
- [Vollständiger Quellcode einschließlich JUCE](https://github.com/StromschlagProductions/Stromvoice-vst/raw/refs/heads/dev/0.1/downloads/Stromvoice-0.1-DEV-Source.zip)
- [Pegelangepasster A/B-Sprachvergleich](https://github.com/StromschlagProductions/Stromvoice-vst/raw/refs/heads/dev/0.1/downloads/Stromvoice-0.1-DEV-AB-Sprachvergleich.zip)
- [SHA256-Prüfsummen](downloads/SHA256SUMS.txt) · [Testprotokoll](docs/TESTPROTOKOLL.md) · [Build-/Herkunftsnachweis](docs/BUILDINFO.json) · [Windows-GUI](docs/Stromvoice-0.1-DEV-100.png)

Keine offizielle Veröffentlichung, kein Bundle- oder Homepage-Eingriff. Native Windows- und Linux-Prüfungen sind dokumentiert; die manuelle Studio-One-Pro-8- und Hörabnahme durch den Auftraggeber steht aus.

## Bauen

CMake ≥3.22, C++17, JUCE 8.0.9 (Commit fest im CMake-Build). Das vollständige Quellpaket enthält JUCE unter `third_party/JUCE`.
Windows: Visual Studio 2022 oder neuer, Desktopentwicklung C++, x64.

```sh
cmake -S . -B build -A x64
cmake --build build --config Release --parallel 3
ctest --test-dir build -C Release --output-on-failure -V
```

Linux: GCC/Clang, ALSA-/X11-/FreeType-/Fontconfig-/OpenGL-Entwicklungsdateien.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 3
xvfb-run -a ctest --test-dir build --output-on-failure -V
```

Portable DSP-Tests benötigen JUCE nicht:

```sh
cmake -S . -B build-dsp -DAUDIO_DSP_ONLY=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-dsp
ctest --test-dir build-dsp --output-on-failure -V
```

AGPL-3.0; Drittanbieter und Markenrechte siehe THIRD_PARTY.md. Keine proprietären DSPs übernommen.
