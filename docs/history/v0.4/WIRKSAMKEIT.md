# Stromvoice v0.4 DEV – Wirksamkeit und Hörvergleich

Integrierte Hörtestfassung des bisherigen R1-Ansatzes im vollständigen **Stromvoice**, mit unverändertem Namen und VST3-IDs. Keine neue klangliche Freigabe und kein menschliches Hörurteil. Der bekannte R1-Grenzfall leiser Sprache bleibt bestehen.

## Material und Nachvollziehbarkeit

168 neue Offline-Renderings: 120 Kombinationen aus vier Referenzstimmen × trocken/Office/Hall × Standard- oder Maximal-CLEAN/DYNAMICS × DE-REVERB 0/25/50/75/100; 20 zusätzliche Fälle mit um 12 dB geringerem Eingang; 20 Fälle mit vier echten Raumstimmen und fünf Reglerstellungen; acht Diagnose-/Trockenreferenzrenderings. ENHANCE jeweils 50, Standard CLEAN25/DYNAMICS40, Maximalvariante CLEAN100/DYNAMICS100. Gefrorene Modell-3-Profile aus der bisherigen Prüfung für die bekannten Referenzstimmen; echte Raumaufnahmen mit Werkprofil. Keine neue Audioanalyse im Plugin für diese Hallstufe erforderlich.

Die 20 Office-/Standardfälle sind sampleweise bytegleich mit den bereits ausgelieferten R1-Vollkettenrenderings, jetzt durch die integrierte Produktionsengine erzeugt. Die Übernahme ändert den Algorithmus nicht. Der Test ist kein Nachweis einer subjektiven Klangverbesserung. Werte und Quellen: [real-voice-results.json](validation/0.4/real-voice-results.json). Reproduktionsskript: `tools/dereverb_integration_qa.py`.

Das bekannte trockene Signal bezeichnet das unveränderte Original ohne zusätzlich synthetisch gefalteten Hall, keine anechoische Messaufnahme. Vier Stimmen aus LibriSpeech, Quellen mit echter Bandbreite bis 8 kHz. Die zusätzlichen echten Raumaufnahmen enthalten vier weitere Stimmen in derselben physischen Raumsituation; keine zugehörige trockene Referenz. Englische Leseaufnahmen, keine neuen deutschen oder tatsächlich geflüsterten Aufnahmen. Herkunft, Lizenzen und Veränderungen werden im Hörpaket mitgeliefert; ursprüngliche [Attribution](../research/dereverb/ATTRIBUTION.md).

## Ergebnisse nüchtern einordnen

Die Wirkung ist vor allem an einzelnen Ausklängen erkennbar. Bei 100 % erreicht die Steuergain-Absenkung kurzzeitig 6 dB, während die über ganze Sprach-/Pausenbereiche gemittelte Änderung in dieser Vollkette deutlich kleiner ist. Daraus folgt kein Beleg starker Hallentfernung während zusammenhängender Sprache. Mehr CLEAN kann bereits den Großteil später Raumfahnen absenken. Beide Stufen bleiben getrennt; die Detektoren und das gelernte DYNAMICS-Makeup wurden für v0.4 nicht verändert.

Office/Standard, Spannweite über die vier Stimmen. Aktive Sprach-RMS und Pausen-RMS werden über aus der trockenen Referenz bestimmte 20-ms-Bereiche getrennt ausgewertet. Das ist keine Phonemannotation. Peaks sind unverstärkte Sample-Peaks vor dem Abhör-Lautheitsabgleich; LUFS wird zusätzlich über den ganzen Clip protokolliert.

| DE-REVERB | Änderung aktive Sprach-RMS dB | Änderung Pausen-RMS dB | Sample-Peak dBFS | Maximale kurze Steuergain-Absenkung dB |
|---:|---:|---:|---:|---:|
| 0 % | 0.000…0.000 | 0.000…0.000 | -7.716…-4.744 | 0.000…0.000 |
| 25 % | -0.005…-0.001 | -0.089…-0.007 | -7.716…-4.744 | 1.500…1.500 |
| 50 % | -0.010…-0.003 | -0.164…-0.013 | -7.716…-4.744 | 3.000…3.000 |
| 75 % | -0.014…-0.004 | -0.227…-0.018 | -7.716…-4.744 | 4.500…4.500 |
| 100 % | -0.018…-0.005 | -0.280…-0.023 | -7.716…-4.744 | 6.000…6.000 |

Beim längeren synthetischen Hall beträgt die zusätzliche mittlere Pausenänderung bei 100 % etwa −0,391…−0,070 dB über den gesamten Referenz-Pausensatz. Kurze stärkere Eingriffe dürfen mit dieser Gesamtmittelung nicht verwechselt werden. Bei trockenem Material ist die globale Sprachenergieänderung sehr klein; die ursprüngliche detaillierte R1-Prüfung zeigt dennoch einzelne leise Sprachframes mit unerwünschter Mitabsenkung bis 6 dB. Ein kleiner Gesamtmittelwert beweist keinen Schutz jedes Wortendes. Besonders S/F/Sch-Laute, Atem, gehaltene Vokale und leise Enden sind praktisch abzuhören.

## Hörpaket

[Stromvoice v0.4 DEV – Hörbeispiele](https://github.com/StromschlagProductions/Stromvoice-vst/raw/refs/heads/dev/0.4/downloads/Stromvoice-0.4-DEV-AB.zip). Acht Vergleichssets: vier bekannte Office-Referenzstimmen sowie vier echte Raumstimmen. Jeweils 0/25/50/75/100 %, mit gekennzeichnetem skalarem LUFS-Abgleich auf 0 % und gemeinsamem Headroom. Der entfernte Anteil bei 100 % bleibt ohne eigene Normalisierung; nur der für alle Spuren gleiche Headroom wird angewendet. Bekannte Trockenreferenz zusätzlich bei den Office-Sets. Die Dateien werden nach Schreiben erneut eingelesen, auf Samplerate, Länge, Peaks und Prüfsumme geprüft. Ziel-Lautheit und Abgleichfaktoren stehen im Manifest.

Die Bearbeitung erfolgt vor der Ausschnittwahl über das vollständige Testsignal. Im Plugin gibt es keine solche Lautheitsnormalisierung. Hördateien sind zur menschlichen Beurteilung gedacht; hier wurde kein subjektives Hören oder eine praktische Mikrofonabnahme als bestanden ausgegeben. Die ursprünglichen breiteren Vergleiche und Schutzproben bleiben im [R1-Bericht](../research/dereverb/BERICHT.md) mit ihren bisherigen Downloads dokumentiert.

## CPU und Echtzeitgrenzen

Vollständige Stereo-Engine mit bisherigen Makros 100 %, vier Sampleraten, fünf Blockgrößen, DE-REVERB 0/100 %. Zwei Läufe mit jeweils 40 Offline-Timingfällen, jeweils 1,1 s Audiomaterial. [CSV](validation/0.4/cpu.csv), Quelle `tools/dereverb_benchmark.cpp`. Hier werden ausschließlich Process-Aufrufe zeitlich erfasst, nicht Dateizugriffe oder Signalerzeugung. Der erste Lauf erfolgte während lokaler Buildlast, der zweite nach Ende der lokalen Builds; beide ohne Isolierung oder Echtzeit-Priorität. Die folgenden Werte stammen aus dem zweiten Lauf.

- DE-REVERB 0 %: mittlerer Zeitanteil je Timingfall 1.94…10.30 % der Audiozeit; längster einzelner gemessener Aufruf 9.57 ms.
- DE-REVERB 100 %: mittlerer Zeitanteil je Timingfall 1.91…11.55 % der Audiozeit; längster einzelner gemessener Aufruf 3.03 ms.

Der erste Lauf unter zusätzlicher Buildlast bleibt in [cpu-during-build.csv](validation/0.4/cpu-during-build.csv) erhalten: 2,81…20,59 % mittlerer Zeitanteil je Fall, längster einzelner Aufruf 26,20 ms. Auch die Ausreißer des zweiten Laufs überschreiten teils kleine Blockbudgets. Daraus wird ausdrücklich keine Garantie für Aussetzerfreiheit oder für eine bestimmte CPU-Last auf anderer Hardware abgeleitet. Die ursprüngliche R1-Untersuchung dokumentiert ebenfalls Timingausreißer. Native Hosttests, pluginval und allokationsfreie DSP-Prüfungen ergänzen den technischen Nachweis; ein Live-Mikrofon-/Treiber-Dropouttest auf dem Zielrechner bleibt offen.

Die ausführlichen bisherigen CLEAN-/De-Esser-/DYNAMICS-Messungen bleiben als [v0.3-Nachweis](WIRKSAMKEIT-0.3.md) erhalten. Der neue neutrale Signalpfad wird zusätzlich bytegenau gegen diese Engine geprüft. Endgültige praktische Hörabnahme durch den Auftraggeber; anschließend Entwicklungsstopp.
