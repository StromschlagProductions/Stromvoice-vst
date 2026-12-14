# Quantitative Wirksamkeit · v0.2 DEV

Vier reale LibriSpeech-Stimmen mit unterschiedlichen Aufnahmecharakteristiken; sechs Dateien je Stimme, insgesamt etwa 207 Sekunden. Quellen CC BY 4.0, alle Namen und SHA256 in effectiveness-results.json. Das Ausgangsmaterial hat 16 kHz/8 kHz Bandgrenze; Resampling auf 44,1/48 kHz ergänzt keine Höhen. Keine Behauptung, dieses Korpus decke reale Live-Mikrofone oder professionelle Hörspielaufnahmen vollständig ab.

120 unabhängige Makrovarianten: CLEAN/ENHANCE/DYNAMICS je 0/25/50/75/100, vier Stimmen, zwei Sample-Raten. Jeder Fall wird eigenständig gelernt; Referenz für Stufenvergleiche ist dieselbe Engine mit allen Makros 0 und identischem Low Cut. Zusätzliche Kombinationen, Lautheitsabgleich, Pegelkalibrierungen und synthetisch verunreinigte Sprache. Alle Aussagen sind Messungen, keine subjektiven Hörurteile.

Die spektrale Formänderung ist RMS der Pegeldifferenzen nach BS.1770-Lautheitsabgleich in tatsächlich belegten Welch-Bins 120…7500 Hz. Dynamikumfang ist P95−P10 der aktiven 20-ms-RMS-Fenster. Reduktion: Differenz zum Ausgangsdynamikumfang. Die mittlere Kompressor-GR umfasst die gesamte Datei einschließlich Pausen; Ereignisspitzen können erheblich höher sein.

## Ergebnisse bei 48 kHz

| Stimme | Low Cut Hz | E50 Form dB | E100 Form dB | D50 mittl. GR dB | D100 mittl. GR dB | D50 Dynamikreduktion dB | D100 Dynamikreduktion dB |
|---|---:|---:|---:|---:|---:|---:|---:|
| 6930 | 90.00 | 0.83 | 1.54 | 4.13 | 10.69 | 2.78 | 3.12 |
| 1320 | 85.00 | 1.55 | 2.67 | 4.05 | 10.68 | 2.86 | 3.15 |
| 260 | 90.00 | 1.86 | 3.17 | 3.56 | 9.67 | 1.86 | 2.78 |
| 5639 | 90.00 | 1.62 | 2.67 | 2.58 | 7.56 | 3.41 | 4.44 |

44,1 kHz erreicht dieselben Wirksamkeitskriterien. E50 zeigt 0,83…1,85 dB und E100 1,54…3,15 dB spektrale Formänderung nach Pegelabgleich. Das ist eine kontrollierte Formänderung, kein Beweis einer subjektiven Verbesserung. Werkseinstellung ohne LEARN: gemessene Präsenz bei 2,8 kHz etwa +2,18 dB bei 50 %, +3,93 dB bei 100 %. Die zwei Kompressionsstufen erzeugen nach LEARN mittlere Reduktionen von 2,58…4,13 dB (50 %) und 7,56…10,70 dB (100 %).

## Pegel, CLEAN und Verständlichkeit

Separate Kalibrierungen jeder Stimme bei 0/−12/−24 dB: Schwellen folgen der Pegeländerung; D50-GR bleibt innerhalb 0,5 dB. Einzelwerte und Detektorquantile sind vollständig dokumentiert. Keine laufende Performance-Normalisierung.

Kontaminierte reale Sprache: synthetisches 650 Hz-tiefpassgefiltertes Lüfterrauschen plus 35 Hz-Rumpeln und bekannte 800-ms-Pausen zwischen Clips. CLEAN 0/25/50/75/100 reduziert den gemessenen Pausenpegel bei 100 % gegenüber 0 % je Stimme um 2,40…3,68 dB. Das ist ein weicher Pausenexpander mit Öffnungs-/Haltezeit, keine Rauschunterdrückung gleichzeitig mit Sprache. Saubere Sprache verlangt keine künstliche CLEAN-Wirkung. Flüstern, Wortanfang und 50-ms-Atempause sind zusätzlich durch synthetische Schutztests geprüft. Reales Flüstern und natürliche Zischlautqualität bleiben Teil der manuellen Abnahme.

STOI wird ausschließlich als intrusive Referenzähnlichkeit der verarbeiteten Beispiele berichtet; keine Behauptung verbesserter Verständlichkeit über Musik. Die A/B-Pakete enthalten je Stimme Original plus fünf Varianten jeweils mit und ohne Lautheitsabgleich. Gemeinsamer fester Headroom-Abzug pro Stimme, unveränderte Zeitpositionen, PCM24-Rückleseprüfung: MATCHED<0,02 LU vom Original, keine Exportclips.

7 kHz+11 kHz-Zweiton, je 0,04 Amplitude, 44,1/48 kHz: Restleistung außerhalb der Grundtöne nach Einschwingen etwa −73,4 dBc beziehungsweise −117,9 dBc, ENHANCE100 und alle Makros 100. Keine zusätzliche harmonische Klangstufe. Der begrenzte Test ersetzt keinen universellen Aliasingnachweis.

## Reproduzieren

`python tools/effectiveness_qa.py CORPUS_DIR RENDER_EXE OUTPUT_DIR`, Abhängigkeiten in tools/requirements-qa.txt. CORPUS_DIR ist LibriSpeech/test-clean mit den sechs lexikografisch ersten FLAC-Dateien jeder Sprecher-ID 6930,1320,260,5639. Renderer wird durch CMake gebaut. JSON dokumentiert Quelle, Profile, Quantile, Makromessungen, GR, Rauschen, Pegeltests, STOI und Zweitonergebnisse. Keine Rohaufnahme wird im Pluginzustand gespeichert.
