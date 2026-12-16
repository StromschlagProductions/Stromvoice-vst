# Stromvoice v0.5 DEV

Update des bestehenden **Stromvoice** zur Hörabnahme: CLEAN schließt schneller, der De-Esser greift im tatsächlichen Ausgang stärker, DYNAMICS bleibt unverändert. Signalweg und Oberfläche: **DE-REVERB · CLEAN · ENHANCE · DYNAMICS**. DE-REVERB hilft nach qualifiziertem LEARN bei stabilen einzelnen Echoanteilen; **kurzer und diffuser Raumhall bleiben ungelöst**. Keine Lösung des konkreten Auftraggeberfalls behauptet: dessen unbearbeitete Aufnahme fehlt.

## Download

- [Windows x64 VST3](https://github.com/StromschlagProductions/Stromvoice-vst/raw/refs/heads/dev/0.5/downloads/Stromvoice-0.5-DEV-Windows-x64-VST3.zip)
- [Vollständiger Quellcode mit JUCE](https://github.com/StromschlagProductions/Stromvoice-vst/raw/refs/heads/dev/0.5/downloads/Stromvoice-0.5-DEV-Source.zip)
- [SHA256-Prüfsummen](downloads/SHA256SUMS-0.5-DEV.txt)
- [Änderungen](docs/AENDERUNGEN-0.5.md) · [Testprotokoll](docs/TESTPROTOKOLL.md) · [Messungen und sieben Hörpakete](docs/WIRKSAMKEIT.md) · [Buildnachweis](docs/BUILDINFO.json)

**Pluginname weiterhin Stromvoice, Bundle weiterhin Stromvoice.vst3.** Gleiche VST3-/Parameter-IDs und Automationszuordnungen. DAW schließen, bisherigen vollständigen Bundle-Ordner sichern und gleichnamig ersetzen: `C:\Program Files\Common Files\VST3\Stromvoice.vst3`. Keine umbenannte zweite Kopie installieren. Vorhandene Projekte sichern; Schema5-Zustände nicht in ältere Versionen zurückladen. Alte Reglerwerte und DYNAMICS-/Makeup-Kalibrierung bleiben erhalten, De-Esser verlangt bei alten Profilen neues LEARN. Für die geänderte Hallstufe ist neues qualifiziertes LEARN nötig. [Installation/Bedienung](docs/INSTALLATION.md).

## Ergebnis und Grenzen

CLEAN100 erreicht im definierten Burst-/Hintergrundtest−20 dB nach305 statt875 ms,−28 dB nach345 statt1035 ms. Reale leise Enden bleiben im Test weitgehend erhalten; die letzten Atem-Proxy-Abschnitte können bei100 % mit abgesenkt werden. Keine Rauschtrennung während Sprache.

ENHANCE enthält den bisherigen stimmabhängigen EQ und einen selektiveren De-Esser. Bei vier24-kHz-Originalstimmen sinkt die Zischlautenergie einschließlich EQ bei100 % um etwa2,0–4,2 dB gegenüber0 %. EQ-/De-Esser-Einzelvergleiche, alte/neue Versionen und alle Reglerstellungen hörbar bereitgestellt. Subjektiver EQ-Nutzen, Natürlichkeit und Lispelfreiheit bleiben Teil der Hörabnahme.

DYNAMICS bleibt bei60 Realstimmen-/Eingangspegel-/Reglerfällen byteidentisch v0.4. Gelernter Lautheitsausgleich ist begrenzt, keine laufende Normalisierung und kein Limiter; Ausgangsheadroom beachten.

DE-REVERB0–100 %, Standard0 %. Bei **ECHO LEARNED** kann die neue kausale Einzelecho-Inverse stabile Reflexionen reduzieren, nachgewiesen bei31/65 ms auch während Sprache. **NO RELIABLE ECHO** bedeutet vollständige Neutralität statt zusätzlichem Gate-/Sustain-Abschneiden. Kurze7-ms-/mehrfache frühe Reflexionen und diffuser/langer Hall bleiben ungelöst. Änderungen am Raum/Mikrofonweg nach LEARN können zusätzliche Echos/Verfärbungen erzeugen: neu lernen oder0 %. Fehlfälle, echter Raum-Replay und entfernter Anteil sind im Limits-Hörpaket enthalten. Keine Gleichwertigkeit mit Accentize oder SPL.

Tatsächliche und gemeldete zusätzliche Transportlatenz **0 Samples**, auch mit aktiver Hallstufe; vollständiger Signalverlauf und native VST3 geprüft. Mono/Stereo, float32/64. Kein Lookahead/verzögerter Wet-Zweig. Low Cut weiterhin90 Hz ab Werk, gelernt85–100 Hz, kausaler Minimum-Phase-Butterworth vierter Ordnung/24 dB/Oktave, auch bei ENHANCE0 aktiv; globaler Bypass umgeht sämtliche Stufen und Gains. Goldene Kurve zeigt EQ/Low Cut. Input/Output±0,5 dB pro Klick mit Haltewiederholung/direkter Eingabe. LIVE-SERIES-Gestaltung mit Fußzeile **v0.5 DEV**, frei proportional75–200 % skalierbar.

Native Windows-/Linux-Validierung, ASan/UBSan und pluginval Strictness8 bestanden. Offline-CPU-Mittelwerte niedrig, aber Shared-Cloud-Callback-Ausreißer dokumentiert; keine garantierte Live-/Treiber-/Studio-One-Dropout-Freiheit. [Windows-GUI](docs/Stromvoice-0.5-DEV-100.png).

## Build

CMake≥3.22, C++17, unter Windows Visual Studio2022 x64:

```
cmake -S . -B build -A x64
cmake --build build --config Release --parallel 3
ctest --test-dir build -C Release --output-on-failure
```

JUCE vollständig im Quellpaket; ein Git-Checkout lädt bei Bedarf den SHA256-fixierten Commit. Python3 für Windows-Maustests, nicht zur Plugin-Laufzeit. `-DAUDIO_DSP_ONLY=ON` baut portable DSP-/Regressionstests und beide Vergleichsrenderer. `-DSTROMVOICE_SANITIZE=ON` aktiviert ASan/UBSan. Offline-Sprachwerkzeuge/Reproduktion in [research/feedback-0.5](research/feedback-0.5/README.md).

**DEV zur Hörabnahme, kein offizielles Release/Tag.** Veröffentlichtes Stromclip und bisherige Binärpakete unverändert. Nach Auslieferung Entwicklungsstopp bis zur praktischen Rückmeldung. AGPL-3.0, siehe LICENSE und THIRD_PARTY.md.
