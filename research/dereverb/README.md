> Aktuelle integrierte Hörtestfassung: [Stromvoice v0.4 DEV](../../README.md), gleicher Stromvoice-Name und gleiche VST3-IDs. Dieser Ordner dokumentiert den vorangegangenen isolierten Untersuchungsstand.

# Stromvoice De-Reverb · R1 DEV · isolierte Untersuchung

**Zusätzliche Hörhilfe:** Für direkte Mikrofonversuche gibt es jetzt eine [separate experimentelle LAB-VST3](../dereverb-lab/README.md). Die Entscheidung gegen eine Integration in die reguläre Stromvoice-Oberfläche bleibt bestehen.

**R1 wird als Prototyp mit Hörvergleichen ausgeliefert. Die Funktion ist noch nicht in Stromvoice integriert.** Die tatsächliche Zusatzlatenz der breitbandigen Bearbeitung ist 0 Samples. Der Sprachschutz reicht für eine automatische Plugin-Integration noch nicht aus: Einzelne sehr leise Sprachabschnitte werden trotz Schutzlogik um fast 6 dB zusätzlich abgesenkt, auch bei trockener Sprache. Die bisherige Stromvoice-v0.3-DEV-Ausgabe bleibt unverändert.

Grundlage ist der neueste Entwicklungsstand beim Arbeitsbeginn, `dev/0.3`, Commit `1f058778ec45f12c22422a0560ebf41ed3adefba`. Die Nachbesserungen an CLEAN, De-Esser, DYNAMICS und Input/Output bleiben enthalten. Kein offizielles Release, kein Tag. Nach dieser R1-Auslieferung Entwicklungsstopp bis zur praktischen Rückmeldung.

## Bericht und Downloads

- [Untersuchungsbericht](BERICHT.md), [Testprotokoll](TESTPROTOKOLL.md), [Build-/Prüfnachweis](BUILDINFO.json), [Herkunft und Lizenzen](ATTRIBUTION.md).
- [Vollständiger Quellstand inklusive JUCE und Forschungsprototyp](https://github.com/StromschlagProductions/Stromvoice-vst/raw/refs/heads/research/dereverb-zero-latency/downloads/Stromvoice-DeReverb-R1-Source.zip).
- [SHA256 aller sieben Archive](https://github.com/StromschlagProductions/Stromvoice-vst/raw/refs/heads/research/dereverb-zero-latency/downloads/SHA256SUMS-DeReverb-R1.txt).

| Hörpaket | Inhalt |
|---|---|
| [Stimme 6930](https://github.com/StromschlagProductions/Stromvoice-vst/raw/refs/heads/research/dereverb-zero-latency/downloads/Stromvoice-DeReverb-R1-6930.zip) | Trocken/Bürohall, langer Hall, frühe Reflexionen, alternative Verfahren und synthetische Schutztests |
| [Stimme 1320](https://github.com/StromschlagProductions/Stromvoice-vst/raw/refs/heads/research/dereverb-zero-latency/downloads/Stromvoice-DeReverb-R1-1320.zip) | Trocken/Bürohall und zusätzliche kritische leise Passage |
| [Stimme 260](https://github.com/StromschlagProductions/Stromvoice-vst/raw/refs/heads/research/dereverb-zero-latency/downloads/Stromvoice-DeReverb-R1-260.zip) | Trocken/Bürohall; „Poor Alice“; zusätzliche Vergleiche innerhalb der bisherigen CLEAN-/DYNAMICS-Kette |
| [Stimme 5639](https://github.com/StromschlagProductions/Stromvoice-vst/raw/refs/heads/research/dereverb-zero-latency/downloads/Stromvoice-DeReverb-R1-5639.zip) | Trocken/Bürohall und zusätzliche kritische leise Passage |
| [Echter Raum A](https://github.com/StromschlagProductions/Stromvoice-vst/raw/refs/heads/research/dereverb-zero-latency/downloads/Stromvoice-DeReverb-R1-Real-Room-A.zip) | Physische Lautsprecher-/Mikrofonaufnahmen der Stimmen 4446 und 8463 |
| [Echter Raum B](https://github.com/StromschlagProductions/Stromvoice-vst/raw/refs/heads/research/dereverb-zero-latency/downloads/Stromvoice-DeReverb-R1-Real-Room-B.zip) | Physische Lautsprecher-/Mikrofonaufnahmen der Stimmen 1188 und 4992 |

Die Hörpakete enthalten insgesamt **262 Vergleichs-WAVs plus 20 klar gekennzeichnete synthetische Schutzsignale**, mono PCM24/48 kHz. Die realen Quellen sind 16-kHz-Aufnahmen mit echter Bandbreite bis 8 kHz. Die Beispiele dauern höchstens acht Sekunden; verarbeitet wurde jeweils das vollständige Signal vor Auswahl des Ausschnitts.

## Anhören

ZIP vollständig entpacken. Innerhalb eines Unterordners zuerst die Datei mit `00-` anhören: Sie ist die **0-%-Referenz** für die zusätzliche Stufe. Bei synthetischem Hall gibt es außerdem das bekannte trockene Referenzsignal. Danach `SUSTAIN-BB` und `SPEECH-GUARD-BB` bei 25/50/75/100 vergleichen. `MULTIBAND` dient dem Gegenvergleich. Die zugehörigen `MATCHED`-Dateien sind auf dieselbe BS.1770-Lautheit gebracht, beim Rücklesen innerhalb 0,01 LU. Alle Dateien eines Ordners teilen einen festen Headroom-Abzug. Keine individuelle Peaknormalisierung und kein Limiter.

`REMOVED-RAW` ist der tatsächlich entfernte Anteil **vor** der zusätzlichen Lautheitsanpassung. Diese Dateien sind bewusst nicht auf dieselbe Lautheit normalisiert. Gleicher Abhörpegel, keine automatische Lautstärkenanpassung des Players. Die genauen Offsets, Pegel und SHA256 stehen in `comparison.json`.

Besonders prüfen: leise Stellen in `260/dry` und `260/office` um 1,8–1,95 s; die Unterordner `critical-quiet-speech` der Stimmen 1320 und 5639 um 2,5 s; gehaltene Vokale und Atem-/Frikativ-Proxys unter `PROXIES`. Die `chain-*`-Ordner in Paket 260 vergleichen die vollständige bestehende 0.3-DSP mit und ohne zusätzlichen Prototyp. Die übrigen Klangstufen bleiben dort gemäß Metadaten aktiv.

Dies sind bereitgestellte Hörvergleiche, keine behauptete menschliche Hörabnahme. Studio One, eigene Mikrofone, deutsche Sprechstile, Flüstern und die subjektive Natürlichkeit bleiben durch den Auftraggeber zu beurteilen.

## Reproduzieren

C++17, CMake ≥ 3.22 und Python 3. Der isolierte Prototyp benötigt kein JUCE und keine Audiohardware:

```sh
cmake -S research/dereverb -B build-research -DCMAKE_BUILD_TYPE=Release
cmake --build build-research --config Release --parallel 3
ctest --test-dir build-research -C Release --output-on-failure -V
```

Das vollständige Quellpaket enthält zusätzlich die unveränderte 0.3-Plugin-Basis und JUCE 8.0.9. Die normalen Plugin-Buildziele ergeben weiterhin v0.3 ohne De-Reverb. Für die neuen Experimente die Ziele in `research/dereverb` verwenden. Die vollständigen Befehle und Datenquellen stehen im [Testprotokoll](TESTPROTOKOLL.md).
