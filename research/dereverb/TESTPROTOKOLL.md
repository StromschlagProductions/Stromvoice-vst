# Testprotokoll · De-Reverb R1

16.12.2026. Basis `1f058778ec45f12c22422a0560ebf41ed3adefba`, getesteter Forschungs-Code `472434f62c7afcf2412bc5d61093c3dd98a822c6`.

## Ergebnis und Umfang

[Native CI 49734425316](https://github.com/StromschlagProductions/Stromvoice-vst/actions/runs/49734425316): Windows, Linux und ASan/UBSan erfolgreich. 5.030.175 isolierte Sample-/Zustandsprüfungen, 2.758.636 Prüfungen der vollständigen DSP-Kette. Die Rohprotokolle liegen unter [validation](validation). Dies sind C++-Prototyp-/DSP-Tests; es wird kein integriertes neues VST3 oder eine manuelle Studio-One-Abnahme behauptet.

| Prüfung | Beobachtung |
|---|---|
| 0 % | Exakte Neutralität der Stufe; acht reale vollständige Ausgaben bitgleich zur 0.3-Referenz |
| vollständiger Pfad bei aktiver Absenkung | Gleicher Sampleindex für gesamte Ausgabe, nicht nur erster Impulsanteil; tatsächlicher Gain unter 0,9 wird im Test erzwungen |
| Raster | 8/16/22,05/44,1/48/96/192/384 kHz; Mono/Stereo; Blöcke 1/7/31/64/511/2048; 192 bitgleiche Vergleiche zum Ein-Sample-Renderer |
| komplette DSP-Kette | Stereo double, Ein-Sample-Aufrufe über alle acht Raten, vorhandene Makros aktiv; sampleweiser Vergleich mit aktueller Referenzausgabe × Gain |
| globaler Bypass | Vollständiges Original bei aktiv konfiguriertem Prototyp, nach bestehender Bypassglättung |
| Mehrbandpfad | Alle Gains 0,25 ergeben volle unverzögerte Ausgabe 0,25×Input; ungleiche Gains entsprechen über die ganze Folge der analytischen kausalen Filterrekursion |
| Negativkontrolle | 3 % unverzögert plus 97 % um 64 Samples verzögert besitzt einen ersten unverzögerten Anteil, fällt aber beim vollständigen Signalvergleich durch |
| Audio-Allokation | Keine Allokation in tick() nach prepare(), einschließlich aller untersuchten Varianten |
| Speicher-/Rechenstabilität | ASan/UBSan ohne gemeldete Fehler; finite Ausgaben in den dokumentierten Tests; numerische Denormal-Unterdrückung in Kontrollzuständen |
| Inputlevel | Technische Proben und reale Bürohallstimmen bei 0/−12/−24/−48 dB; Fehlerwerte vollständig protokolliert |
| Wechselwirkungen | 160 Zusatzstufenvergleiche plus zugehörige Referenzen, C/D 0/0,100/0,0/100,100/100,25/40; ENHANCE 50 |

Die Stufe speichert vergangene Samples ausschließlich für Schätzung/Steuerung der breitbandigen Gainwerte. Keine verzögert resynthetisierte Bearbeitung, kein durch Dry-Mix verborgener Wet-Transportversatz. Ausgang des bevorzugten Prototyps:

```mermaid
flowchart LR
    X["aktueller Eingang x[n]"] --> G["Multiplikation mit g[n]"] --> Y["aktueller Ausgang y[n]"]
    X --> E["Hüllkurven, Periodizität, spektrale Merkmale aus aktuellem/vergangenem Signal"]
    E -- "nur Steuersignal" --> G
```

`build_chain_fixture.py` prüft die ursprünglichen Source-Fingerprints und erzeugt nur im Buildverzeichnis eine experimentelle Enginekopie mit klar definierter Einfügestelle. Produktdateien werden dadurch nicht geschrieben. Windows-CRLF wird bei der Integritätsprüfung zu LF normalisiert. Die bestehende Stromvoice-VST3 meldet unverändert 0 Samples; R1 selbst besitzt keine Hostschnittstelle. Die Hostmeldung einer zukünftigen integrierten Fassung ist deshalb kein bereits erledigter Test dieses Untersuchungsstands.

## CPU und Blockzeitbudgets

Ein einzelner offline ausgeführter Thread; INTEL XEON PLATINUM 8573C, Linux/GCC 14.2.0. Alle vorhandenen Klangmakros im vollständigen Kettenbenchmark auf 100 %. 150 Benchmarkkonfigurationen bei 16/44,1/48/96/192 kHz, Mono/Stereo und 64/256/1024 Samples. 6 s Audio je Konfiguration. Datenaufbau und Datei-I/O liegen außerhalb der gemessenen Verarbeitungsblöcke; die zusätzliche CPU-Zeit einschließlich Stimulusaufbau wird getrennt protokolliert.

Beispiel 48 kHz, Stereo, 256 Samples; Blockbudget 5,333 ms:

| Konfiguration | Verarbeitungszeit/Audiozeit | P99 Block | größter Block | Budgetüberschreitungen |
|---|---:|---:|---:|---:|
| Bestehende 0.3-DSP im Testaufbau | 1.46 % | 0.376 ms | 1.042 ms | 0 |
| SUSTAIN-BB allein | 1.11 % | 0.705 ms | 1.662 ms | 0 |
| SPEECH-GUARD-BB allein | 1.06 % | 0.538 ms | 1.723 ms | 0 |
| 0.3-DSP plus SUSTAIN-BB | 2.32 % | 0.459 ms | 1.579 ms | 0 |
| 0.3-DSP plus SPEECH-GUARD-BB | 2.25 % | 0.357 ms | 0.622 ms | 0 |

Gesamtraster: Stufen allein 54/46 beobachtete Wandzeitüberschreitungen (BB/Schutz), ursprüngliche vollständige Referenz 166, vollständige Kette mit BB 491 beziehungsweise mit Schutz 272. Summe 1.029. Die Ursache der Ausreißer wurde nicht auf einen einzelnen Faktor isoliert. Ein Offline-Cloud-Test mit normalem Betriebssystem-Scheduling bestätigt keine störungsfreie Echtzeit-Audioausgabe im DAW-Host. Ein Audiointerface-Xrun-Test war nicht Bestandteil dieser Offline-Messung. Alle Werte stehen in [benchmark.json](validation/benchmark.json), Rechnerdaten in [environment.json](validation/environment.json).

## Hördateien

262 Vergleichs-WAVs, 20 zusätzliche synthetische Schutzsignale. PCM24/48 kHz, mono, höchstens acht Sekunden. Bekannte trockene Referenz, 0-%-Raumsignal, beide breitbandigen Varianten in 25/50/75/100 %, ausgewählte Mehrband-/Alternativvergleiche, gezielte kritische Stellen und zwei komplette Kettenvergleiche. Echte Raumhörvergleiche verwenden vier der acht gemessenen Mikrofonaufnahmen. Die angefügte Stille nach einer Originaldatei ist nur Wiedergabepuffer und kein behaupteter zusätzlich gemessener realer Nachhall.

Gleicher skalarer Lautheitsbezug innerhalb jedes Unterordners; gemeinsamer fixer Headroom, kein Limiter und keine individuelle Peaknormalisierung. `MATCHED` wird nach PCM24-Rücklesen erneut abgeglichen. Größte gemessene Abweichung unter 0,01 LU. `REMOVED-RAW` ist die tatsächliche Subtraktion vor dem Lautheitsabgleich und wird nicht separat normalisiert. SHA256, Zeitpositionen, Originalquellen, Matching-Gains und Sample-Peaks stehen in [listening-readback.json](validation/listening-readback.json). Die synthetischen Proxy-WAVs sind gesondert bezeichnet.

Keine menschliche Hörprüfung wird als bestanden behauptet. Eigene Mikrofone, echte gehaltene Vokale/Atemverläufe, deutsche Konsonanten, Pumpen, metallische/wässrige Artefakte und subjektive Natürlichkeit bleiben Hörkriterien. Die quantitativ auffälligen leisen Sprachabschnitte sind ausdrücklich in den Paketen enthalten.

## Reproduktion

Quellpaket vollständig entpacken. Build wie in README; unter Windows kann `-A x64` ergänzt werden. Der Forschungs-Build benötigt Python 3, aber keine NumPy-/SciPy-Laufzeit. Für die Offline-Messskripte separat `tools/requirements-qa.txt` installieren. Die acht trockenen Dateien aus `fixtures/dry-sources.json` mit passender LibriSpeech-Verzeichnisstruktur bereitstellen. Die Pins werden auf SHA256 geprüft; die Auswahl hängt nicht vom Umfang eines lokalen Corpus-Downloads ab.

```sh
python research/dereverb/fetch_room.py work/room
python research/dereverb/evaluate.py CORPUS_DIR work/room build-research/DereverbRender work/matrix
python research/dereverb/detail.py CORPUS_DIR build-research/DereverbRender work/detail
python research/dereverb/protection.py build-research/DereverbRender work/protection
python research/dereverb/block_grid.py build-research/DereverbRender work/blocks
python research/dereverb/interactions.py CORPUS_DIR build-research/DereverbChain work/interactions
python research/dereverb/export_listening.py CORPUS_DIR work/room build-research/DereverbRender work/listening build-research/DereverbChain
build-research/DereverbBenchmark work/benchmark.json
```

Unter Windows liegen die Programme bei Visual-Studio-Builds in `build-research/Release/` und haben `.exe`. Der Raum-Downloader liest einen begrenzten Anfang des großen öffentlichen Archivs und beendet den Stream nach acht passenden Dateien. Herkunft und Hashes mit `validation/room-sources.json` vergleichen. Für die reine Messmatrix ohne weitere Exporte kann `DEREVERB_EXPORTS=0` gesetzt werden. Ein frisches Outputverzeichnis pro Verfahrensstand verwenden.

Unveränderte Referenz ohne JUCE bauen: `cmake -S . -B build-baseline -DAUDIO_DSP_ONLY=ON -DCMAKE_BUILD_TYPE=Release`; danach `cmake --build build-baseline --config Release`. `compare_zero.py` nimmt Corpus, Referenz-RenderSpeech, DereverbChain und Outputordner entgegen. Linux/GCC/Clang: `-DDEREVERB_SANITIZE=ON` aktiviert ASan/UBSan im Forschungs-Build. Diese Option ist nicht für MSVC vorgesehen.

## Entscheidung

Technischer Null-Latenz-Nachweis erfolgreich. Sprachschutz der aktuellen automatischen Sustain-Varianten noch nicht ausreichend robust; keine Plugin-Integration, keine neue VST3, keine Änderungen der vorhandenen IDs/Projektzustände oder veröffentlichter Stromclip-Dateien. Nach Auslieferung Entwicklungsstopp bis zur praktischen Rückmeldung.
