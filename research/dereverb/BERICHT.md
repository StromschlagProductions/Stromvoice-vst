# Untersuchungsbericht · Stromvoice De-Reverb R1 DEV

Stand 16.12.2026. **Kausale Sustain-Bearbeitung mit 0 Samples zusätzlicher Transportlatenz ist technisch nachgewiesen. R1 wird wegen unzureichend robustem Schutz sehr leiser Sprache nicht in die Plugin-Oberfläche integriert.** Ausgeliefert werden Untersuchung, zugehöriger Quellstand und nachprüfbare Hörvergleiche. Der Qualitätsmaßstab bleibt eine nützliche, natürliche Raumreduzierung; vollständige Hallentfernung ist dafür nicht erforderlich.

## Verfahren und Auswahl

Als erster vorrangiger Prototyp wurde eine eigenständige Hüllkurven-/Sustain-Bearbeitung nach dem funktionalen Vorbild von SPL De-Verb/Transient Designer untersucht. Weder SPL-Produktcode noch ein proprietärer Algorithmus wurden übernommen. Accentize DeRoom bleibt eine funktionale Referenz; ein direkter Produktvergleich oder eine Gleichwertigkeit wird nicht behauptet. Kein fremdes trainiertes Modell wird verwendet.

**SUSTAIN-BB:** schnelle und langsame leistungsbasierte Hüllkurven, pegelrelative Absenkung fallender Signalanteile, 100-ms-Schutz bei Ansätzen und zusätzliche Periodizitätserkennung zum Schutz ausklingender stimmhafter Sprache. Gainbereich 0…−6 dB bei 100 %. **SPEECH-GUARD-BB:** ergänzt Anstiegs-/Spektraländerungsmerkmale in höheren Detektorbändern, um leise stimmlose Laute besser offen zu halten. Der hörbare Ausgang bleibt in beiden Varianten vollständig breitbandig.

**MULTIBAND:** sieben komplementäre kausale Bänder mit eigener Sustain-Absenkung und demselben Periodizitätsschutz. Zusätzlich wurden stärkere ungeschützte Bandmodulation, eine durch Abklinggeradheit qualifizierte Bandvariante, eine kausale Late-Power-Absenkung und ein adaptiver Prädiktor aus vergangenen Samples geprüft. Diese Alternativen bleiben Diagnoseverfahren. Mehrere Hallreduktionsverfahren wurden nicht zu einer Produktstufe kombiniert.

Die schnelle Hüllkurve arbeitet mit 2/16 ms, die langsame mit 45/120 ms. Die Pegeldifferenz steuert eine weiche Absenkung oberhalb 1,5 dB Differenz. Gain öffnet mit 0,6 ms und schließt mit 12 ms. Die Periodizitätsschätzung verwendet ausschließlich vergangene/aktuelle Daten bei etwa 4 kHz Steuerrate; sie puffert oder resynthetisiert keinen Audioausgang. Die Mehrband-Abklingvariante wertet acht vergangene 20-ms-Hüllkurvenwerte aus. Alle Schätzungen sind heuristisch; ein Raumanteil wird nicht zuverlässig von absichtlich leisem oder ausklingendem Sprachsignal getrennt.

## Daten und Messmethode

Vier reale LibriSpeech-Stimmen 6930/1320/260/5639 mit je zwei **konkret gehashten Dateien**. „Trocken“ bezeichnet hier das bekannte Original ohne zusätzlich gefalteten Hall; die Originalaufnahmen sind nicht als anechoisch vermessen zertifiziert. Trockenes Signal bekannt; Tests mit unverändert trockenem Signal, einzelnen Reflexionen nach 7/18/31 ms sowie synthetischen diffusen Räumen mit nominellen Abklingzeiten 0,35/0,65/1,2 s. Die RIR-Energieverhältnisse direkt/raumbezogen sind 6/0/−3 dB; diese RIR-Werte sind nicht mit einem garantierten Signal-DRR gleichzusetzen. Der Hochton klingt schneller ab. Zwei Äußerungen werden durch 1,1 s Pause getrennt; die letzten tatsächlich aktiven 350 ms werden kontrolliert um bis 12 dB leiser ausgeblendet. Dies simuliert leise Enden und ist keine behauptete Flüsteraufnahme.

Die abschließende Matrix umfasst 20 Stimme-/Raumbedingungen × 7 Varianten × 5 Stufen = **700 Einstellungen**. Dazu kommen **acht physisch aufgenommene BUT-ReverbDB-Signale von vier weiteren Stimmen**, insgesamt 224 Varianten. Dort wurde LibriSpeech über einen Lautsprecher im Raum abgespielt und mit einem echten Mikrofon aufgenommen. Das ist keine zusätzliche Softwarefaltung. Die Daten stammen aus einem physischen Raum/einer Mikrofonposition; mehrere echte Raumtypen oder lebende Sprecher an verschiedenen Positionen werden damit nicht abgedeckt. Bei diesen Raumaufnahmen wird kein nicht vorhandenes trockenes Ground-Truth-Signal für einen Qualitätsgewinn ausgegeben.

Alle Sprachquellen haben 16 kHz und echte Bandbreite bis 8 kHz. Hochskalierung ersetzt keine fehlenden Höhen. Schutztests ergänzen einen synthetischen gehaltenen harmonischen Vokal samt 24-dB-Ausblendephase sowie S-/F-/Sch-ähnliches Bandrauschen und einen Atemgeräusch-Proxy. Reale Sprachdateien enthalten passende Lautkontexte, aber keine manuell zeitmarkierten Phonemlabels. Herkunft, Änderungen und Einschränkungen stehen in [ATTRIBUTION.md](ATTRIBUTION.md).

Die Tabellen verwenden skalaren Lautheitsabgleich, keinen Zeitversatz und keine ausgleichende Filterung. Hallfahnen: bekannte Lücken 120…800 ms nach trockenem Äußerungsende. Sprachschutz: dieselben aus der trockenen Referenz ausgewählten 20-ms-Fenster, zusätzlich deren leisestes Fünftel. Die Aktivitätsmaske benutzt einen relativen Energieabstand von 27 dB zum stärksten Referenzframe. Sie ist eine überprüfbare Markierhilfe, keine semantische Spracherkennung. SI-SDR und STOI sind getrennte objektive Indikatoren; erlaubte Filterphase wird im nicht zeitkorrigierten SI-SDR mitbewertet. Kein objektiver Einzelwert beweist Natürlichkeit.

## Nutzen und Grenzen

Bürohall, 100 %; negative Werte bedeuten zusätzliche Absenkung nach Lautheitsabgleich. Die letzten zwei Spalten zeigen den stärksten Eingriff innerhalb der markierten sehr leisen Sprachframes.

| Stimme | Hallfahne BB dB | Hallfahne Mehrband dB | Hallfahne mit Sprachschutz dB | leise Enden: Mittel mit Schutz dB | leiser Frame: Büro mit Schutz dB | leiser Frame: trocken mit Schutz dB |
|---|---:|---:|---:|---:|---:|---:|
| 6930 | -4.46 | -4.46 | -3.12 | -0.054 | -1.85 | -1.39 |
| 1320 | -1.94 | -1.94 | -1.95 | -0.050 | -4.41 | -0.32 |
| 260 | -0.18 | -0.18 | -0.18 | -0.070 | -5.99 | -5.79 |
| 5639 | -1.11 | -1.11 | -1.06 | -0.115 | -4.50 | -0.61 |

Die Mehrbandvariante bringt hier praktisch keinen zusätzlichen Hallfahnen-Nutzen. Ein hörbarer Vorteil ist nicht belegt; sie wird nicht zur Integration ausgewählt. Die Schutzlogik verbessert einige lokale Eingriffe, kann gleichzeitig nutzbare Hallreduktion verringern. So sinkt bei Stimme 6930 im kurzen Modellraum die gemessene Fahnenabsenkung von 2,39 auf 0,22 dB.

Die unauffälligen Mittelwerte der leisen Enden verdecken lokale Fehler: Bei Stimme 260 werden trotz zusätzlichem Schutz einzelne Referenz-Sprachframes um knapp 6 dB abgesenkt, im bereits trockenen Material bis 5,79 dB. Im Bürofall liegen sechs Frames des leisen Fünftels unter −3 dB. In R1 ist dies ein maßgeblicher Grund, die Funktion noch nicht in eine einfache automatische Plugin-Bedienung zu übernehmen. Die Aufnahme beginnt mit „Poor Alice“; der kritische Bereich liegt im bereitgestellten Ausschnitt etwa bei 1,8…1,95 s. Ob dabei hörbar ein Sprachlaut verloren geht, ist am Audio zu prüfen; die Phonemzuordnung wurde nicht manuell verifiziert.

Beispiel Stimme 6930/Bürohall über den gesamten Reglerbereich. Der Peak ist der unverstärkte Sample-Peak vor dem Export-Headroom und getrennt vom Lautheitsabgleich angegeben.

| Stufe % | Hallfahne BB dB | Hallfahne mit Schutz dB | leise Enden: Mittel mit Schutz dB | Sample-Peak mit Schutz dBFS |
|---|---:|---:|---:|---:|
| 0 | -0.00 | -0.00 | -0.000 | -2.61 |
| 25 | -1.16 | -0.89 | -0.018 | -2.61 |
| 50 | -2.29 | -1.71 | -0.032 | -2.61 |
| 75 | -3.40 | -2.46 | -0.044 | -2.61 |
| 100 | -4.46 | -3.12 | -0.054 | -2.61 |

Über die zwölf synthetisch verhallten Stimme-/Raumkombinationen bei 100 % ergeben sich folgende Mediane. Die SI-SDR-/STOI-Differenzen beziehen sich auf das verhallte Eingangssignal.

| Variante | Hallfahne dB | Δ SI-SDR dB | Δ STOI |
|---|---:|---:|---:|
| SUSTAIN-BB | -1.71 | -0.002 | -0.0016 |
| SPEECH-GUARD-BB | -1.39 | -0.001 | -0.0006 |
| MULTIBAND | -1.72 | -0.006 | -0.0010 |
| ALT-MODULATION | -4.57 | -0.006 | -0.0028 |
| ALT-DECAY | -2.97 | -0.005 | -0.0014 |
| ALT-LATEPOWER | -3.56 | +0.136 | -0.0098 |
| ALT-PREDICTION | -0.54 | -2.559 | -0.0293 |

**Die nachvollziehbare Hauptwirkung liegt in Ausklängen.** Für Raumanteile während zusammenhängender Sprache ist kein konsistenter nützlicher Gewinn belegt. Einzelne frühe Reflexionen und deren Klangfärbung bleiben weitgehend bestehen. Bei einzelnen Stimmen/Räumen sind die Fahnenänderungen unter 0,2 dB und praktisch kein belastbarer Nutzen. Die stärkeren Band-/Late-Power-Eingriffe erkaufen mehr Absenkung mit zusätzlichem Sprachrisiko. Der Prädiktor entfernt auch periodische direkte Sprache und verschlechtert die objektiven Sprachindikatoren deutlich. Diese Ergebnisse rechtfertigen weder pauschale Hallentfernung noch eine Rauschunterdrückungsbehauptung.

## Schutz, Pegel und bestehende Bearbeitung

Der gehaltene harmonische Vokal und die synthetischen Frikativ-/Atem-Proxys bleiben bei den bevorzugten Sustain-Varianten praktisch unverändert. Das genügt nicht als Ersatz für die problematischen echten Kontexte. Die [lokalen Framewerte](validation/speech-frame-details.json) zeigen zusätzlich Verteilungen und kritische Zeitpositionen; reine Ganzsatzmittel reichen nicht.

Bei 0 % liefert die zusätzliche Stufe exakt das Eingangssignal. Acht reale Signal-/Makrovergleiche ergeben bitidentische vollständige Ausgaben zur unveränderten 0.3-Engine, einschließlich maximaler bestehender Makros. Relative Pegelproben bei 0/−12/−24/−48 dB zeigen weitgehende Pegelunabhängigkeit. Float32-Quantisierung kann einzelne Detektorgrenzen verschieben; die realen Levelproben sind daher nicht bitidentisch. Der größte normalisierte Sampleunterschied beträgt 0,00000493; der größte relative RMS-Fehler liegt unter −136 dB.

Die isolierte Einfügeprüfung liegt **nach EQ/De-Esser und vor dem vorhandenen CLEAN-/DYNAMICS-/Output-Gain**. Deren Detektoren und die LEARN-Zuführung bleiben unverändert. Damit regt eine Hallabsenkung nicht erneut die nachgelagerten Detektoren an. In 160 Kombinationen aus vier Stimmen, trocken/Bürohall, bestehenden Makros und 50/100 % Zusatzstärke wurden die Wechselwirkungen gemessen. Die Zusatzabsenkung leiser Frames bleibt jedoch auch mit CLEAN/DYNAMICS bis knapp 6 dB vorhanden. Im Fall 260 ändert sich die zusätzliche mittlere Endenabsenkung beispielsweise von −0,066 dB bei C/D 0/0 auf −0,337 dB bei 100/100. Unterschiedliche Gewichtung der Satzabschnitte und die Summe der Gains bleiben relevant. R1 gibt keine pauschale Freigabe gegen übermäßiges Abschneiden.

LEARN VOICE wurde nicht erweitert. Die vier vorhandenen Modell-3-Profile dienen nur dem Vergleich der bestehenden Kette. Es werden keine neuen Aufnahmen im Produkt gespeichert. Der entfernte Anteil wird durch den Offline-Renderer separat ausgegeben und in den Hörpaketen unverstärkt bereitgestellt.

## Latenz, Echtzeit und Auslieferungsentscheidung

Für beide breitbandigen Varianten gilt für den **gesamten zusätzlichen hörbaren Pfad** `y[n] = g[n] · x[n]`. Auch bei aktiver Absenkung bleibt jeder Ausgangssample am selben Index. Im vollständigen DSP-Experiment entspricht das Ergebnis sampleweise dem aktuellen Ausgang der bisherigen Kette, multipliziert mit diesem Gain. Native Windows-/Linux-Tests, vollständige Signalfolgen, ein negativer Kontrollfall mit verstecktem verzögertem Wet-Anteil und 192 Renderer-Raster bestätigen die zusätzliche Transportlatenz 0. Filterphase der bestehenden kausalen EQs wird nicht als konstanter Transportversatz ausgegeben. Details im [Testprotokoll](TESTPROTOKOLL.md).

Bei 48 kHz/Stereo/256 Samples benötigt die geschützte Stufe im Offline-Messlauf ungefähr 1,06 % der Audiozeit; vollständige bestehende DSP plus Prototyp ungefähr 2,25 %, Referenz ohne Prototyp 1,46 %. Das sind beobachtete Wandzeitverhältnisse auf dem dokumentierten Cloud-Rechner, keine DAW-CPU-Anzeige oder Garantie. Über das gesamte Raster traten 1.029 Überschreitungen der jeweiligen kurzen Blockzeitbudgets auf, auch bei der Referenz. Eine Live-Host-Prüfung auf Dropoutfreiheit steht aus. Keine zusätzlichen Threads, Sperren, Dateioperationen oder Analysefenster-Wartebedingungen im Prototyp-Audiopfad.

**Auslieferung als isolierter Untersuchungsstand R1, keine neue VST3-Ausgabe und kein zusätzlicher GUI-Regler.** Die fehlende Integrationsfreigabe beruht auf den lokalen Sprachschutzproblemen und den schwankenden Nutzenfällen. Sie ist kein allgemeines Unmöglichkeitsergebnis für kausale Hallbearbeitung. Die bestehenden Plugin-/Parameter-IDs, GUI-Fußzeile v0.3 DEV, Low Cut und Stromclip-Dateien bleiben erhalten. Keine offizielle Veröffentlichung. Nach Bereitstellung der Daten und Hörpakete Entwicklungsstopp bis zur praktischen Rückmeldung; die abschließende klangliche Beurteilung liegt beim Auftraggeber.
