# Stromvoice 1.0

**Zero Latency Narrator Channel · Stromschlag Audio · LIVE SERIES**

Sprachbearbeitung mit Ausklangverkürzung, Expander, Klangbearbeitung, De-Esser und Dynamikkontrolle. **0 Samples tatsächliche und gemeldete zusätzliche Transportlatenz.** Die abgenommene Audioverarbeitung aus `dev/0.8` / `3f69bbd99703c66192444957442c68e2ed5560c5` wird für dieses offizielle Release unverändert übernommen.

![Stromvoice v1.0 – tatsächlicher nativer Windows-Editor](https://github.com/StromschlagProductions/Stromvoice-vst/releases/download/v1.0/Stromvoice-v1.0-100.png)

## Offizielle Downloads

- [Stromvoice 1.0 Release](https://github.com/StromschlagProductions/Stromvoice-vst/releases/tag/v1.0)
- [Windows x64 VST3](https://github.com/StromschlagProductions/Stromvoice-vst/releases/download/v1.0/Stromvoice-v1.0-Windows-x64-VST3.zip)
- [Vollständiger Quellcode einschließlich JUCE und Lizenzen](https://github.com/StromschlagProductions/Stromvoice-vst/releases/download/v1.0/Stromvoice-v1.0-Source.zip)
- [SHA256-Prüfsummen](https://github.com/StromschlagProductions/Stromvoice-vst/releases/download/v1.0/SHA256SUMS.txt)
- [Tatsächliches Release-Testprotokoll](https://github.com/StromschlagProductions/Stromvoice-vst/releases/download/v1.0/Stromvoice-v1.0-Testprotokoll.md) · [Build-/Kompatibilitätsnachweis](https://github.com/StromschlagProductions/Stromvoice-vst/releases/download/v1.0/Stromvoice-v1.0-BUILDINFO.json)

Maßgeblich ist der unveränderliche Tag **v1.0** am geprüften Produkt-Commit. Öffentliche Version **1.0**, technische Version **1.0.0**, GUI-Fußzeile **LIVE SERIES · v1.0 · VST3**. Produkt-/Bundle-Name **Stromvoice / Stromvoice.vst3**. Frühere DEV-Branches, Downloads und Nachweise bleiben erhalten; sie werden nicht überschrieben.

## Bedienung

Vier Hauptregler: **DE-REVERB**, **CLEAN**, **ENHANCE** und **DYNAMICS**. DE-REVERB verkürzt fallende Anteile ohne vorheriges LEARN. CLEAN umfasst die bewährte Expander-Bearbeitung. ENHANCE dosiert Klang-EQ und den vollständigen Natural-De-Esser; beide teilen weiterhin diesen Regler. DYNAMICS steuert die bewährte Dynamikkontrolle. Input/Output und der deutlich sichtbare globale BYPASS bleiben erhalten. Sieben bestehende Parameter, ihre IDs, Wertebereiche und Standardwerte bleiben unverändert.

DE-REVERB und De-Esser benötigen kein vorheriges Lernen. Optionales LEARN kalibriert die übrigen Stufen und kann den De-Esser-Frequenzbereich anpassen. Low Cut: unverändert kausaler Butterworth vierter Ordnung, standardmäßig 90 Hz, gelernt 85–100 Hz; auch bei ENHANCE 0 aktiv, global vollständig umgangen.

Ausklangverkürzung rekonstruiert keine trockene Stimme und entfernt kurze Reflexionen während laufender Sprache nicht gezielt. Hohe Werte können natürliche Ausklänge verändern. CLEAN kann kurze laute Stöße öffnen. Kein Limiter; Float-Ausgänge können oberhalb 0 dBFS liegen.

Originales Herstellerlogo, eingebettetes **Selawik Bold**, bestehende LIVE-SERIES-Palette und sichtbarer Bypass-Zustand bleiben erhalten. Rechts unten proportional von **75–200 %** skalieren. Fenstergröße wird im Hostprojekt gespeichert und beim Öffnen an die verfügbare Arbeitsfläche angepasst.

## Installation und Upgrade

1. DAW schließen, Projektkopie und bisherigen vollständigen **Stromvoice.vst3**-Ordner sichern.
2. Windows-ZIP entpacken und den gesamten neuen **Stromvoice.vst3**-Ordner nach `C:\Program Files\Common Files\VST3\` kopieren. Keine interne DLL einzeln kopieren und keine umbenannte Zweitkopie mit derselben Plugin-ID parallel installieren.
3. Host neu starten beziehungsweise Plugins neu einlesen. Hersteller: **Stromschlag Audio**, Produkt: **Stromvoice**. Fußzeile **v1.0** prüfen.
4. [Upgrade-Hinweise und bestehende Migrationen](docs/UPGRADE.md) beachten.

[Installation](docs/INSTALLATION.md) · [Technik](docs/TECHNIK.md) · [Testprotokoll](docs/TESTPROTOKOLL.md).

## Native Editor-Aufnahmen

[75 %](https://github.com/StromschlagProductions/Stromvoice-vst/releases/download/v1.0/Stromvoice-v1.0-75.png) · [100 %](https://github.com/StromschlagProductions/Stromvoice-vst/releases/download/v1.0/Stromvoice-v1.0-100.png) · [125 %](https://github.com/StromschlagProductions/Stromvoice-vst/releases/download/v1.0/Stromvoice-v1.0-125.png) · [150 %](https://github.com/StromschlagProductions/Stromvoice-vst/releases/download/v1.0/Stromvoice-v1.0-150.png) · [200 %](https://github.com/StromschlagProductions/Stromvoice-vst/releases/download/v1.0/Stromvoice-v1.0-200.png) · [100 % bei 2× Pixeldichte](https://github.com/StromschlagProductions/Stromvoice-vst/releases/download/v1.0/Stromvoice-v1.0-100-HiDPI.png).

Die Bilder werden aus dem tatsächlichen Release-Editor mit den vorhandenen dokumentierten Testsignalen erzeugt, ohne Bildretusche. Keine zusätzliche Studio-One-Sitzung wird behauptet. Die praktische Hörabnahme des Entwicklungsstands hat der Auftraggeber bestätigt.

## Bauen und prüfen

CMake ≥3.22, C++17; Windows: Visual Studio x64 mit C++ Desktop-Workload.

```sh
cmake -S . -B build -A x64
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure -V
```

Das vollständige Source-ZIP enthält das passende JUCE 8.0.9 unter `third_party/JUCE` einschließlich erforderlicher Lizenztexte. Im Git-Checkout lädt CMake den festen SHA256-geprüften JUCE-Commit. Portable Tests: `-DAUDIO_DSP_ONLY=ON`. Linux-Abhängigkeiten und vorhandene Sanitizer-/GUI-/VST3-Prüfungen stehen im Workflow. Windows und Linux müssen pluginval **Strictness 8** vollständig bestehen. Vorhandene fachliche Prüfungen bleiben aktiv; neue Paket-Gates prüfen den unveränderten Audiostand, die alten IDs/CIDs und die Übereinstimmung von Source und Windows-Modul.

Keine Homepage-Bundle-Mitgliedschaft: LIVE SERIES bleibt von den acht Hörspiel-Plugins getrennt. AGPL-3.0; [Lizenz- und Herkunftshinweise](THIRD_PARTY.md).

Die vorhandenen Windows-Maus-/Tastaturtests benötigen Python 3 auf dem Prüfrechner, nicht im Plugin-Audiopfad. Der optionale exakte De-Esser-Referenzvergleich verwendet Doppelgänger bei `82f1ff6edf990de15d5a17ccb6c170ceffd260f6`, ausschließlich lesend über `-DSTROMVOICE_DOPPELGANGER_REFERENCE_PATH=/pfad/zur/referenz`. CI führt ihn weiterhin aus; die Referenz ist keine Plugin-Laufzeitabhängigkeit.
