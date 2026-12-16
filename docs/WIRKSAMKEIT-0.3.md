> Historischer Nachweis für v0.3, keine erneute klangliche Abnahme von v0.4.

# Quantitative Wirksamkeit · v0.3 DEV

Vier reale LibriSpeech-Stimmen 6930/1320/260/5639, sechs Dateien je Stimme, insgesamt etwa 207 s, CC BY 4.0. Ausgangsrate 16 kHz, echte Bandbreite bis 8 kHz; Resampling ergänzt keine Höhen. Keine Behauptung, dieses Korpus decke reale Hörspielmikrofone, deutsche S-Laute und jeden Raum ab. Quellen/Hashes vollständig in practical-results.json.

120 unabhängige Makrovergleiche: CLEAN/ENHANCE/DYNAMICS je 0/25/50/75/100 %, vier Stimmen, 44,1/48 kHz. Referenz: gleiche Engine/gelernter Low Cut mit allen Makros 0. Zusätzlich 60 DYNAMICS-Varianten nach separatem LEARN bei 0/−12/−24 dB. Der neue Ausgleich wurde gegen unveränderten 0.2-Renderer aus Commit `3c9da17eae38aad4ef817981d1a904373ef501e3` verglichen. Keine menschliche Hörabnahme behauptet.

## Sprachpegel, Zischlaute und Pausen bei 48 kHz

| Stimme | D 100 Sprachpegel Δ 0.2 dB | D 100 Sprachpegel Δ 0.3 dB | D 100 Sample-Peak 0.3 dBFS | Zisch-HF Δ dB | stimmhafte Abschnitte Δ dB | CLEAN 100 Pause Δ dB | leise Satzenden Δ dB |
|---|---:|---:|---:|---:|---:|---:|---:|
| 6930 | -7.76 | 0.26 | -2.22 | -2.23 | -0.58 | -29.90 | -0.00 |
| 1320 | -8.00 | -1.14 | -0.48 | -2.34 | -0.00 | -29.93 | 0.00 |
| 260 | -7.38 | -0.52 | 1.90 | -2.50 | -0.00 | -29.19 | 0.00 |
| 5639 | -5.77 | 2.08 | -3.54 | -2.25 | -0.00 | -23.52 | 0.00 |

Sprachpegel: K-gewichtete Energie in denselben anhand der Referenz ausgewählten aktiven 20-ms-Fenstern, dBKFS. Ganze-Datei-LUFS, Sample-Peaks, 4×-resampelte Peakschätzung und aktiver Dynamikumfang stehen getrennt im JSON. Die Peakschätzung ist keine True-Peak-Garantie des Plugins. Die Korpora werden länger als 25 s ausgewertet: spätere Performanceabschnitte wurden nicht gelernt. Der feste Ausgleich reduziert den alten Pegelverlust deutlich, kann bei veränderter Darbietung dennoch etwa −1,14…+2,08 dB abweichen. Keine laufende Normalisierung, um diese Abweichung künstlich zu beseitigen. Das Ausgangssignal kann ohne Limiter 0 dBFS überschreiten; Output/CLIP beachten.

Der unabhängige Sibilanzvergleich hält den ENHANCE-EQ identisch und deaktiviert nur im internen Diagnoseprofil den De-Esser. 20-ms-Masken nutzen 4…7,8 kHz/Vollbandenergie und aktive Sprache. Das ist eine spektrale Auswahl realer Abschnitte, keine behauptete manuelle Phonemannotation. Bei ENHANCE 100 sinkt deren HF-Energie um 2,23…2,50 dB; stimmhafte Vergleichsabschnitte ändern sich um 0…−0,58 dB. Alle fünf ENHANCE-Stufen, echte Lernschwellen/Frequenzen, Steuer-GR und tatsächlich gemessene Reduktion sind dokumentiert. Natürlichkeit und fehlendes Lispeln bleiben Hörabnahmekriterien.

## Verrauschte Sprache, leise Ausklänge und DYNAMICS-Pausen

Echte Aufnahmen wurden mit 650-Hz-gefiltertem Lüfterrauschen (3,5 % des Sprach-RMS) und 35-Hz-Rumpeln verunreinigt. Bekannte 1,2-s-Pausen und 160-ms-Atemgeräusch-Simulationen ergänzen das Material. Die letzten tatsächlich aktiven 500 ms der realen Äußerungen werden um bis 12 dB leiser ausgeblendet. Quelle, Änderungen und Masken sind reproduzierbar im Skript. Es handelt sich nicht um angeblich manuell aufgenommene Flüster-/Atemtests.

Die stationäre CLEAN-Prüfung bei 0/25/50/75/100 erreicht ungefähr 0/−9,9/−17,2/−23,8/−30 dB. Auf den vier verrauschten Sprachbeispielen beträgt die etablierte Pausenabsenkung bei CLEAN 100 zwischen 23,52 und 29,93 dB; die zusätzliche Vertiefung setzt nur bei sicher erkannter Pause vollständig ein. Die getesteten leisen Enden und kurzen Atemgeräusch-Proxys bleiben praktisch unverändert. Keine Behauptung einer Geräuschentfernung unter laufender Sprache. Zusätzlich DYNAMICS 50/100 ohne CLEAN auf demselben verrauschten Material: kein messbarer positiver Zuschlag in den etablierten Pausen. Diese Auswahl bewertet bewusst die etablierten Pausen; die kurzen Übergänge zur Sprache behalten ihre Schutz-/Ausblendzeit.

## Hörbeispiele und Reproduktion

Vier Stimmenpakete mit je 32 WAVs: VOICE enthält Original, alle Makros 0 als gemeinsame 0 %-Referenz, ENHANCE 25/50/75/100, DYNAMICS 25/50/75/100 und Kombination 35/60/55. NOISY enthält das eigene verrauschte Original und CLEAN 0/25/50/75/100. Jede verarbeitete Variante zusätzlich MATCHED. Alle Dateien 12 s, mono PCM24/48 kHz. VOICE-Ausschnitt wurde auf hohe Sibilanzdichte gewählt; innerhalb jedes Ordners sind Zeitpositionen identisch. NOISY hat durch eingefügte Pausen eine eigene Zeitachse.

MATCHED gleicht die BS.1770-Lautheit an das jeweilige Original an. Ein gemeinsamer fester Headroom-Abzug je Ordner schützt alle Varianten einschließlich Original vor PCM-Clipping, kein Limiter. Wieder eingelesene Dateien liegen innerhalb 0,02 LU ihres Originals. Unmarkierte Varianten bewahren ihre tatsächlichen relativen Pegel. Höhere Spitzen und Lautheitsänderungen werden nicht durch individuelle Peaknormalisierung versteckt.

`python tools/practical_qa.py CORPUS_DIR RENDER_EXE OUTPUT_DIR` mit tools/requirements-qa.txt. CORPUS_DIR enthält LibriSpeech/test-clean mit den sechs lexikografisch ersten FLAC-Dateien jeder Sprecher-ID. Renderer wird durch CMake gebaut. Vollständige Profile, Messdaten, Pegelvarianten, Reduktionsanzeigen, Quellen und Exportabgleiche stehen in practical-results.json; 0.2-Vergleich in comparison-0.2.json.
