# Stromvoice 0.1 DEV

**Zero Latency Narrator Channel · Stromschlag Audio · LIVE SERIES**

JUCE-Sprachprozessor für Narration, Hörspiel, Voice-over und Live-Moderation.
Drei Makroregler: CLEAN, ENHANCE und DYNAMICS. Lokale LEARN-VOICE-Kalibrierung.
Kausale Verarbeitung mit 0 Samples Transport- und Host-Latenz. Keine Aufnahme wird gespeichert.

Dies ist eine Entwicklungsversion zur manuellen Abnahme in Studio One Pro 8, kein offizielles Release.

[Installation und Bedienung](docs/INSTALLATION.md) · [DSP und Parameter](docs/TECHNIK.md) · [Designreferenz](docs/DESIGNREFERENZ.md)

Die fertigen DEV-Pakete, Prüfsummen und das Testprotokoll werden unter `downloads/` bzw. `docs/TESTPROTOKOLL.md` abgelegt. Es wird kein offizieller GitHub-Release angelegt.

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
