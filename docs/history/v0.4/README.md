# Stromvoice v0.4 DEV

Aktualisierung des bestehenden **Stromvoice** mit integrierter experimenteller Hallfahnen-/Sustain-Absenkung. Der Produktname, `Stromvoice.vst3`, Hersteller und beide bisherigen VST3-Klassen-IDs bleiben erhalten. Die sechs bisherigen Parameter behalten ID, Reihenfolge und Bedeutung; einzig `sv_dereverb` wird angehängt. Kein separates LAB-Plugin erforderlich.

## Download und Update

- [Windows x64 VST3](https://github.com/StromschlagProductions/Stromvoice-vst/raw/refs/heads/dev/0.4/downloads/Stromvoice-0.4-DEV-Windows-x64-VST3.zip)
- [Vollständiger Quellcode mit JUCE](https://github.com/StromschlagProductions/Stromvoice-vst/raw/refs/heads/dev/0.4/downloads/Stromvoice-0.4-DEV-Source.zip)
- [SHA256](https://github.com/StromschlagProductions/Stromvoice-vst/raw/refs/heads/dev/0.4/downloads/SHA256SUMS-0.4-DEV.txt)
- [Bedienung](docs/INSTALLATION.md) · [Testprotokoll](docs/TESTPROTOKOLL.md) · [Buildnachweis](docs/BUILDINFO.json) · [Windows-GUI](docs/Stromvoice-0.4-DEV-100.png)

DAW schließen, bisherigen **Stromvoice.vst3**-Ordner sichern und durch den vollständigen gleichnamigen Ordner aus dem ZIP ersetzen: `C:\Program Files\Common Files\VST3\Stromvoice.vst3`. Nach erneutem Scannen heißt das Plugin weiterhin **Stromvoice** von **Stromschlag Audio** und verwendet denselben Plugin-Slot/Instanztyp. Keine zweite Kopie desselben Plugins unter umbenanntem Dateinamen installieren. Das zuvor gelieferte separate LAB ist für diese Fassung nicht erforderlich.

v0.3-Projekte behalten Regler, Kalibrierung und Fenstergröße. Der hinzugefügte Regler **DE-REVERB steht nach dem Laden alter Projekte auf 0 %**. Bei 0 % ist die neue Stufe neutral; die vollständige Verarbeitung entspricht bytegenau v0.3. Für Zustände aus v0.1/0.2 gilt weiterhin die bisherige Aufforderung zu neuem LEARN.

## Bedienung und Grenzen

CLEAN, ENHANCE einschließlich De-Esser, DYNAMICS und Input/Output bleiben vorhanden. Gain weiter ±0,5 dB pro Klick mit Haltewiederholung und direkter Zahleneingabe. Low Cut weiter 90 Hz ab Werk, LEARN 85–100 Hz, 24 dB/Oktave, kausaler Minimum-Phase-Butterworth vierter Ordnung. Auch bei ENHANCE 0 aktiv, im globalen Bypass vollständig umgangen, tatsächliche EQ-/Low-Cut-Kurve in Gold. Fußzeile `LIVE SERIES · v0.4 DEV · VST3`.

**DE-REVERB 0–100 %, Standard 0 %:** eigenständig entwickelte kausale Hüllkurven-/Sustain-Bearbeitung des untersuchten breitbandigen R1-Ansatzes. Mit 25–50 % beginnen und gegen 0 % vergleichen. Hauptwirkung an ausklingenden Raumanteilen; keine garantierte Entfernung früher Reflexionen oder überlappender Raumanteile während Sprache. **Experimentell: Leise Silben und Wortenden können mit abgesenkt werden, maximal etwa 6 dB zusätzlich bei 100 %.** Besonders zusammen mit viel CLEAN prüfen. Keine Gleichwertigkeit mit Accentize oder SPL behauptet. Keine neue LEARN-Erweiterung erforderlich.

Mono/Stereo, float32/64, tatsächliche und gemeldete zusätzliche Transportlatenz **0 Samples**, auch mit DE-REVERB. Keine verzögerte Wet-Verarbeitung. Globaler Bypass umgeht sämtliche Stufen und beide Gains. Diagnose des entfernten Anteils ist im Offline-Renderer verfügbar, ohne zusätzlichen Hostparameter oder UI-Schalter.

[Wirksamkeitsnachweise und Hörbeispiele](docs/WIRKSAMKEIT.md), [Technik](docs/TECHNIK.md) und ursprüngliche [R1-Untersuchung](research/dereverb/BERICHT.md). Klangliche Abnahme im Zielhost und am eigenen Mikrofon bleibt beim Auftraggeber.

## Build

CMake ≥ 3.22, C++17; Windows Visual Studio 2022 x64. `cmake -S . -B build -A x64`, `cmake --build build --config Release`, `ctest --test-dir build -C Release --output-on-failure`. JUCE vollständig im Quellpaket; Git-Checkout lädt bei Bedarf den mit SHA256 fixierten Commit. Python 3 wird für die nativen Maus-/Tastaturtests auf Windows benötigt, nicht zur Plugin-Laufzeit. `-DAUDIO_DSP_ONLY=ON` baut die portablen DSP-/Integrationstests ohne GUI; `-DSTROMVOICE_SANITIZE=ON` aktiviert ASan/UBSan bei GCC/Clang. Linux-GUI-Tests benötigen ein X-Display. Siehe [Testprotokoll](docs/TESTPROTOKOLL.md).

DEV-Ausgabe zur Hörabnahme, kein offizielles Release und kein Tag. Keine Änderung am veröffentlichten Stromclip. Nach Auslieferung Entwicklungsstopp bis zur praktischen Rückmeldung. AGPL-3.0, siehe LICENSE und THIRD_PARTY.md.
