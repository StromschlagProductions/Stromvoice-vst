# Stromvoice v0.7 DEV

DEV-Fassung zur praktischen Hörabnahme. DE-REVERB arbeitet sofort mit einer eigenständigen kausalen Differenzhüllkurve; kein Vorlernen und keine Echoqualifikation. Die Stufe senkt fallende Signalanteile ab, verstärkt den Anschlag nicht und ist bei 0 % neutral. Sie rekonstruiert keine trockene Stimme und kann Reflexionen während laufender Sprache nicht gezielt entfernen. Hohe Einstellungen können leise Wortenden verändern. Keine Gleichwertigkeit mit SPL oder Accentize behauptet.

## Download

- [Windows x64 VST3](https://github.com/StromschlagProductions/Stromvoice-vst/raw/refs/heads/dev/0.7/downloads/Stromvoice-0.7-DEV-Windows-x64-VST3.zip)
- [Vollständiges Quellpaket einschließlich JUCE](https://github.com/StromschlagProductions/Stromvoice-vst/raw/refs/heads/dev/0.7/downloads/Stromvoice-0.7-DEV-Source.zip)
- [SHA-256](downloads/SHA256SUMS-0.7-DEV.txt)

Name und Bundle bleiben **Stromvoice / Stromvoice.vst3**. Bestehende IDs, Automation, Reglerfolge DE-REVERB · CLEAN · ENHANCE · DYNAMICS und Standardwerte bleiben erhalten. Die neue DSP-Methode verändert den Klang alter Projekte bei DE-REVERB über 0 % bewusst; eine Projektkopie behalten. Kein zweites umbenanntes Plugin installieren. [Installation](docs/INSTALLATION.md).

CLEAN schließt schneller bei unveränderten Erkennungsschwellen; die Aktivitätssteuerung vor der Sustain-Absenkung schützt vor gegenseitigem Abschneiden. Der De-Esser nimmt während erkannten HF-Ereignissen auch den entgegenwirkenden Präsenzanstieg zurück. DYNAMICS und seine feste gelernte Makeup-Kurve bleiben unverändert. LEARN bleibt für die übrige Stimmkalibrierung optional und ist für DE-REVERB nicht erforderlich.

0 Samples gemeldete und tatsächliche zusätzliche Transportlatenz: aktuelles Ausgangssample wird direkt verarbeitet, ohne Lookahead, verzögerten Wet-Zweig oder Fensterwarten. Low Cut unverändert 90 Hz, optional gelernt 85–100 Hz, kausaler Butterworth vierter Ordnung/24 dB/Oktave. Auch bei ENHANCE 0 aktiv, im globalen Bypass vollständig umgangen.

[Änderungen](docs/AENDERUNGEN-0.7.md) · [Technik](docs/TECHNIK.md) · [Testprotokoll](docs/TESTPROTOKOLL.md) · [Grenzen](docs/WIRKSAMKEIT.md) · [Buildnachweis](docs/BUILDINFO.json)

Die vorläufige private Blackbox-Referenz wurde unter Wine gemessen, mit ungeklärter Zertifikatsmeldung und ohne native Windows-Abnahme des Referenzplugins. Eigene Implementierungsentscheidungen sind davon getrennt dokumentiert. Proprietäre Datei, persönliche Aufnahme und private Vergleiche bleiben außerhalb dieses öffentlichen Repositories und der öffentlichen Pakete.

Technische Prüfungen und tatsächliches Abhören sind getrennt. Keine eigene Hörabnahme oder gelöster konkreter Raumhallfall behauptet; Vergleichsdateien werden zur praktischen Rückmeldung bereitgestellt. Float-Peaks können über 0 dBFS liegen: Ausgangsreserve prüfen; kein Limiter.

Native Windows 9/9, Linux 6/6, ASan/UBSan 4/4 und Pluginval Strictness 8 bestanden. Persönliche Hörvergleiche werden ausschließlich privat bereitgestellt.

## Build

CMake ≥3.22, C++17; Windows: Visual Studio 2022 x64.

```
cmake -S . -B build -A x64
cmake --build build --config Release --parallel 3
ctest --test-dir build -C Release --output-on-failure
```

Das vollständige Quellpaket enthält JUCE. Im Git-Checkout lädt CMake bei Bedarf den SHA256-fixierten JUCE-Commit. Python 3 wird für Windows-Maustests verwendet, nicht im Plugin-Audiopfad. `-DAUDIO_DSP_ONLY=ON` baut portable Tests und Renderer, `-DSTROMVOICE_SANITIZE=ON` ASan/UBSan.

Kein offizielles Release oder Tag. Frühere Downloads und veröffentlichtes Stromclip bleiben unverändert. Nach Auslieferung Entwicklungsstopp bis zur praktischen Rückmeldung. AGPL-3.0, siehe LICENSE/THIRD_PARTY.md.
