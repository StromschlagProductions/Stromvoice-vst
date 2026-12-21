# Stromvoice v0.8 DEV · Messung und Grenzen

Die Ergebnisse belegen ausgeführte Signalverarbeitung, keine menschliche Hörabnahme. Automatisch gewählte hochfrequente Ereignisbereiche sind keine bestätigten S-/Sch-/F-Annotationen. Ein angenehmerer Klang und die konkrete Nutzerabnahme bleiben praktisch zu prüfen.

## Natural-De-Esser ohne LEARN

Zusätzliche HF-Energieänderung gegenüber Klang-EQ allein, Band 4,5–11,5 kHz; vollständiges Ausgangssignal einschließlich Filtertransienten, Originalpegel. Stimmhafte Kontrollframes liegen mindestens drei 20-ms-Frames von Ereigniskandidaten entfernt. Keine LUFS-Normalisierung in diesen Messwerten.

| Stimme | ENHANCE 50: HF-Ereignisse | ENHANCE 100: HF-Ereignisse | ENHANCE 100: HF in stimmhaften Kontrollframes | ENHANCE 100: Breitband in Kontrollframes |
|---|---:|---:|---:|---:|
| 6930 | -2.56 dB | -4.48 dB | -0.005 dB | -0.0005 dB |
| 1320 | -3.00 dB | -5.62 dB | -0.004 dB | -0.0000 dB |
| 260 | -4.13 dB | -7.89 dB | -0.205 dB | -0.0003 dB |
| 5639 | -4.21 dB | -7.73 dB | -0.002 dB | -0.0000 dB |

Die Stufe wirkt bereits im mittleren Bereich deutlich auf diese Kandidaten und bleibt in den ausgewählten stimmhaften Passagen weitgehend neutral. Das ist keine Garantie für jede Stimme: Bei Stimme 260 fällt die HF-Absenkung im Kontrollbereich bei maximaler neuer Stärke mit rund 0,205 dB etwas größer aus als bei v0.7 (rund 0,011 dB); die neue Stufe ist nicht in jedem Messfeld pauschal besser. Stimme 6930 hat in diesem kurzen Ausschnitt nur fünf strenge stimmhafte Kontrollframes. Kein daraus abgeleitetes allgemeines Natürlichkeitsurteil.

Bei−12 dB Eingang ebenfalls geprüft. Die relative Erkennung ist weitgehend pegelunabhängig, aber die absolute Mindestenergie1e−8 bleibt Bestandteil der Referenz. Sehr leise oder schmalbandige Aufnahmen können weniger Eingriff zeigen. Unterhalb des gewählten Zischbands kann Schärfe verbleiben; Präsenz um 2,8 kHz wird nicht pauschal als Sibilanz abgesenkt. Optionales LEARN kann die Bandgrenze verschieben, ist kein Funktionsschalter.

Gegenüber v0.7 entfällt insbesondere dessen zusätzliche dynamische Präsenzabsenkung. Die neue Hüllkurve kehrt bei einem definierten HF-Burst nach etwa56–71 ms unter 0,1 dB Steuerreduktion zurück. Diese Zeiten sind vom Signal abhängig;15 ms ist die interne Release-Zeitkonstante, nicht die Gesamtdauer bis zur Neutralität.

## DE-REVERB

Die neue Kennlinie ist eine echte Änderung der angewandten Gain-Tiefe. Sie ersetzt weder den bestehenden Algorithmus noch den Sprachschutz.

| Neuer Regler | Vergleichbarer bisheriger Drive |
|---|---:|
| 0 % | 0 % |
| 25 % | 42,25 % |
| 50 % | 75 % |
| 75 % | 98,25 % |
| 100 % | 112 % der bisherigen Tiefe in dB |

Neue50 % vs alte 75 % wurden zusätzlich im tatsächlichen Ausgangssignal verglichen: alle vier realen Referenzstimmen sowie die private Aufnahme sampleweise gleich. Die Maximalreserve beträgt 12 % mehr dB-Tiefe, keine behaupteten 12 % zusätzliche wahrgenommene Trockenheit.

Bekannte trockene Referenzen mit hinzugefügtem Hall: Bei Maximalstellung sinkt die Energie in den markierten Nachlaufbereichen für kurze Reflexionsmuster um 10,6–14,6 dB, kleine Räume um 10,0–17,7 dB, Bürohall um 10,5–12,2 dB. Im langen diffusen Hall nur 1,3–5,2 dB. Diese Messbereiche enthalten auch Filterausklang und Sprachreste; die Zahlen sind keine isolierte Hallentfernung. Leise künstlich abgeschwächte Endbereiche verändern sich bei 100 % um etwa 0,1–1,6 dB. Lokale einzelne Silben können anders reagieren und müssen abgehört werden.

Auch trockene Sprache besitzt fallende Anteile; deren Ausklang kann mit verkürzt werden. Kurze Reflexionen und einzelnes Echo während zusammenhängender Stimme werden nicht gezielt invertiert. Stark diffuser langer Raumhall bleibt ein begrenzter Fall. Keine perfekte Trennung zwischen Stimme und Raum, kein trockenes Referenzsignal für die physischen Raumaufnahmen, keine SPL-/Accentize-Gleichwertigkeit.

## CLEAN, DYNAMICS und Ausgangsreserve

Beide Stufen unverändert und durch identische Ausgangssamples bei isolierter Verarbeitung sowie bestehende Sidechain-/Makeup-Regression abgesichert. CLEAN kann kurze Stöße voll öffnen. Eine strengere Entscheidung müsste deren mit Sprachansätzen überlappende Anfangsmerkmale bewerten; ohne Beleg einer sprachschonenden Verbesserung bleibt die schnelle Öffnung erhalten.

Kein Limiter und keine neue Pegelkompensation. Float-Spitzen oberhalb 0 dBFS sind möglich; vollständige rohe Verläufe bleiben erhalten, PCM-Hördateien erhalten gemeinsamen Headroom. LUFS und Spitzenwerte werden getrennt protokolliert. Output bei Bedarf senken. Kein Erfolg durch stillschweigendes Abschneiden oder wechselnde Normalisierung.

Die private Nutzeraufnahme wurde lokal mit Werkseinstellungen und isolierten Stufen sowie vollständiger Kette verarbeitet. Keine persönlichen Metriken/Medien im öffentlichen Repository oder Downloadpaket. Eigene Abhörmöglichkeit fehlt; die vorbereiteten Vergleiche dienen der praktischen Rückmeldung. Nach Auslieferung Entwicklungsstopp.
