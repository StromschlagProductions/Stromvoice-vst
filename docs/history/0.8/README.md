# Stromvoice v0.8 DEV

DEV-Testfassung zur praktischen Hörabnahme. Der vollständige Natural-De-Esser aus dem eigenen Doppelgänger v2.7 ersetzt die bisherige Stufe einschließlich zusätzlicher Präsenzabsenkung. Keine neue statische Höhenanhebung. DE-REVERB behält sein bewährtes Verfahren: neue 50 % entsprechen bisherigen 75 %, am oberen Ende 12 % mehr Reduktionstiefe in dB. CLEAN und DYNAMICS bleiben unverändert. DE-REVERB und De-Esser arbeiten **ohne vorheriges LEARN**.

## Download

- [Windows x64 VST3](https://github.com/StromschlagProductions/Stromvoice-vst/raw/refs/heads/dev/0.8/downloads/Stromvoice-0.8-DEV-Windows-x64-VST3.zip)
- [Vollständiges Quellpaket einschließlich JUCE und Lizenzen](https://github.com/StromschlagProductions/Stromvoice-vst/raw/refs/heads/dev/0.8/downloads/Stromvoice-0.8-DEV-Source.zip)
- [SHA-256](downloads/SHA256SUMS-0.8-DEV.txt)

Name und Bundle bleiben **Stromvoice / Stromvoice.vst3**. Bestehende IDs, sieben Parameter/Automationen, Reglerfolge DE-REVERB · CLEAN · ENHANCE · DYNAMICS, Standardwerte und gespeicherte Fenstergröße bleiben erhalten. Fußzeile `LIVE SERIES · v0.8 DEV · VST3`. Alten gleichnamigen Bundle-Ordner ersetzen, keine umbenannte Zweitkopie installieren. Vorher Projekt und Bundle sichern: neue De-Essing-Stufe und stärkere DE-Kurve ändern bewusst den Klang gespeicherter Projekte. [Installation und kurzer Test](docs/INSTALLATION.md).

0 Samples gemeldete und tatsächliche zusätzliche Transportlatenz: kein Lookahead, Audiodelay, Fensterwarten oder verzögerter Wet-Zweig. Normale IIR-Filterphase bleibt. Low Cut unverändert 90 Hz, gelernt 85–100 Hz, kausaler Butterworth vierter Ordnung/24 dB/Oktave; auch bei ENHANCE 0 aktiv, global vollständig umgangen.

[Änderungen](docs/AENDERUNGEN-0.8.md) · [Technik](docs/TECHNIK.md) · [Testprotokoll](docs/TESTPROTOKOLL.md) · [Messung und Grenzen](docs/WIRKSAMKEIT.md) · [Buildnachweis](docs/BUILDINFO.json)

Die Natural-Stufe senkt während erkannter Ereignisse ein breiteres Höhenband ab. Automatische spektrale Ereigniskandidaten sind keine bestätigten Laut-Annotationen. DE-REVERB verkürzt fallende Anteile; es rekonstruiert keine trockene Stimme und entfernt kurze Reflexionen während laufender Sprache nicht gezielt. Hohe Werte können natürliche Ausklänge verändern. Kurze Stöße können CLEAN weiterhin öffnen. Keine Gleichwertigkeit mit proprietären Referenzplugins behauptet.

Quellprüfung und tatsächlich ausgeführte Messungen sind von Hörbeurteilung getrennt. Keine eigene menschliche Hörabnahme oder Studio-One-Abnahme des Nutzers behauptet. Kurze pegelangeglichene Vergleiche werden privat bereitgestellt; persönliche Aufnahme und daraus abgeleitete Dateien bleiben außerhalb des öffentlichen Repositorys/der Pakete. Float-Peaks können über0 dBFS liegen; kein Limiter.

Native Windows **10/10**, Linux **7/7**, ASan/UBSan **5/5** und Pluginval Strictness **8** bestanden. Detailprotokolle/Hashes im Buildnachweis.

## Build

CMake ≥3.22, C++17; Windows: Visual Studio 2022 x64.

```
cmake -S . -B build -A x64
cmake --build build --config Release --parallel 3
ctest --test-dir build -C Release --output-on-failure
```

Das vollständige Quellpaket enthält JUCE. Im Git-Checkout lädt CMake bei Bedarf den SHA256-fixierten JUCE-Commit. Python 3 wird für Windows-Maustests verwendet, nicht im Plugin-Audiopfad. `-DAUDIO_DSP_ONLY=ON` baut portable Tests/Renderer, `-DSTROMVOICE_SANITIZE=ON` ASan/UBSan.

Optionaler exakter Referenzvergleich: separates unverändertes Doppelgänger-Checkout bei `82f1ff6edf990de15d5a17ccb6c170ceffd260f6`, dann `-DSTROMVOICE_DOPPELGANGER_REFERENCE_PATH=/pfad/zum/checkout`. Es ist ausschließlich Testreferenz, keine Plugin-Build-/Laufzeitabhängigkeit. CI führt diesen Vergleich aus. Details und reproduzierbare QA in `research/feedback-0.8`.

Kein offizielles Release oder Tag. Frühere Downloads und veröffentlichtes Stromclip bleiben unverändert. Nach Auslieferung Entwicklungsstopp bis zur praktischen Rückmeldung. AGPL-3.0, siehe LICENSE/THIRD_PARTY.md.
