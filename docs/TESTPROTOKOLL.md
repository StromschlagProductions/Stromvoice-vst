# Testprotokoll · Stromvoice 0.1 DEV

Entwicklungsversion 0.1.0 zur manuellen Abnahme in Studio One Pro 8. Prüfung am 13.12.2026. Maßgeblicher nativer Buildcommit und SHA256 der Windows-Binärdatei stehen in BUILDINFO.json. Die komplette Pipeline muss erfolgreich abgeschlossen sein; abgebrochene Entwicklungsruns dienen nicht als Auslieferungsnachweis.

## Build und automatisierte Prüfläufe

| Prüfung | Ergebnis / Nachweis |
|---|---|
| Nativer Windows-x64-VST3-Build | Erfolgreich, native MSVC-Binärdatei |
| Windows DSP / Prozessor / GUI | 95.663 DSP-Checks, 135 Prozessor-/GUI-Checks; alle bestanden |
| Windows pluginval 1.0.4 Strictness 8 | Erfolgreich, Exitcode 0 und SUCCESS |
| Linux DSP / Prozessor / GUI | 95.663 DSP-Checks, 135 Prozessor-/GUI-Checks; alle bestanden |
| Linux pluginval 1.0.4 Strictness 8 | Erfolgreich, Exitcode 0 und SUCCESS |
| ASan + UBSan, DSP und vollständiger JUCE-Prozessor/GUI | Erfolgreich, beide CTest-Suites; 95.662 DSP-Checks (ohne eigenen Allokationshook) und 135 Prozessor-/GUI-Checks |
| Quellpaket-JUCE gegen offizielles Archiv | 4.258 Dateien bytegleich; Archiv SHA256 53c9fc200c129a62bb6227d4951f324c8253a2f6743394ea9834aca6040e8cfb |
| GUI-Komponenten / Original-Logo / Selawik / mic.svg gegen Stromclip v1.0 | Bytegleich; Referenzcommit 1dbd5a908664a2178f76e49331c991c08dc03e85 |

Pipeline: https://github.com/StromschlagProductions/Stromvoice-vst/actions/runs/49156531897. Aktuelle Einzelprotokolle liegen unter validation/. SHA256 der Downloadpakete unter ../downloads/SHA256SUMS.txt. Das Windows-Plugin stammt unverändert aus dem nativen CI-Artefakt, nicht aus Cross-Compilation oder Wine.

## Latenznachweis und Echtzeit

Die portablen Impulstests prüfen 8/22,05/44,1/48/88,2/96/192/384 kHz mit Blockgrößen 1/7/64/511/2048. Bei jeder Kombination reagiert bereits Sample 0 auf einen Impuls bei Sample 0. Es gibt keine zusätzliche feste Verzögerung und keine Blockvorhaltung im Audiosignal.

Die echten JUCE-Prozessortests prüfen zusätzlich Mono/Stereo, 44,1/48/96/192 kHz und Blockgrößen 1/31/512/2048: getLatencySamples() ist exakt 0 und die erste Ausgangsprobe ist ungleich null. pluginval prüft weitere Host-Konfigurationen. Frequenzabhängige Phase und Gruppenlaufzeit kausaler Filter sind ausdrücklich kein fester Transport-Delay; Interface-/Treiber-/DAW-Puffer sind nicht mitgemessen.

Ein globaler new/new[]-Zähler im regulären portablen Test bleibt während 26,77 Sekunden Stereo-DSP einschließlich LEARN-Abschluss und Telemetrie auf null. Für ASan bleibt dieser eigene Allokationshook deaktiviert, damit er den Sanitizer nicht ersetzt. Der gleiche Sample-Stream ergibt bei großem Block und unregelmäßigen 37-Sample-Blöcken bitgleiche Ausgabe. Eine volle Anzeigequeue verändert das Audio nicht.

Der Quellpfad enthält keine Audio-Thread-Sperre, Datei-/Netzwerkzugriffe, Größenänderung von Containern, Oversampling, linearen Phasenfilter oder Lookahead. Profilübergaben im Audio-Thread sind begrenzt und warten nicht. Das bestätigt keine universelle Echtzeitgarantie für jeden Rechner und jeden Ein-Sample-Hostpuffer.

## Quantitative DSP-Messungen

48 kHz, definierte synthetische Signale, sofern nicht anders angegeben:

| Messung | Ergebnis |
|---|---|
| Hochpass 20 Hz gegenüber 1 kHz, alle Makros 0 | −22,98 dB |
| CLEAN 100 %, stationärer 1-kHz-Ton mit Peak −80 dBFS | −12,00 dB gegenüber CLEAN 0 |
| Leiser Pegelsurrogat-Ton mit Peak etwa −48 dBFS, CLEAN 100 % | weniger als 0,3 dB zusätzliche Absenkung |
| DYNAMICS 100 %, 1 kHz / Peak −3,74 dBFS | −9,31 dB netto einschließlich 2-dB-Makeup |
| Pegelkompensation sehr leiser Signale, DYNAMICS 100 % | höchstens 2,1 dB; keine permanente Lautheitsnormalisierung |
| De-Esser, 6,8-kHz-Ton / Peak etwa −10,5 dBFS, ENHANCE 100 % | maximal 4,50 dB HF-Reduktion |
| De-Esser bei 500-Hz-Körperton | weniger als 0,15 dB HF-Reduktion |
| 250-ms-Sprachpegel-Burst, DYNAMICS 100 % | erste/letzte 10-ms-Anzeige 3,86/7,75 dB Kompression |
| Pause nach Burst, CLEAN 100 % | 0 dB nach 50 ms; 11,58 dB nach 500 ms |
| Kompressor-Release nach 1 s Stille | 0,155 dB Restreduktion |
| +6 dB Input / −6 dB Output mit Schwellenkompensation | Abweichung gegenüber Originaleinstellung unter 0,03 dB |
| Vollständiger eingeschwungener Bypass | bitgleich für reguläre float/double-Proben einschließlich trockener Subnormalwerte |
| Reguläre Ausgangsspitzen über 0 dBFS | bleiben möglich; Test bestätigt ausdrücklich keine Begrenzung auf 0 dBFS |

Knie, Maximalabsenkung, Whisper-Pegelsurrogat, schneller Wortanfang, Hold, Release, Stereo-Kohärenz einschließlich Gegenphase, finite Ausgabe, schnelle Parameterwechsel, große Signalpegel und NaN/Inf werden automatisiert geprüft. Das Pegelsurrogat ersetzt keine echte geflüsterte oder emotional dramatische Sprachaufnahme.

## Kalibrierung, Recall und Fehlerfälle

- 25 Sekunden synthetischer modulierter Sprachsurrogat mit Pausen werden angenommen. Wiederholung bleibt innerhalb 0,5 dB/Hz der vorherigen Ergebnisse.
- Stille, Dauerton/fehlende Pausen und geclippte Signale werden abgewiesen. Abbruch, Input-Gain-Änderung und Reset sind geprüft. Fehlversuche sowie Abbruch behalten das vorherige gültige Profil.
- Alle sechs Parameter, sämtliche 17 Kalibrierungswerte und Fensterbreite werden vollständig gespeichert und wiederhergestellt, auch wenn zwischen Restore und erneutem Speichern noch kein Audioblock gelaufen ist.
- Kalibrierungswerte werden mit 17 Nachkommastellen serialisiert und bitgleich zurückgelesen. Zustands-Roundtrip wird vor und nach Audioverarbeitung geprüft. Laufende Analyse bleibt flüchtig, die letzte gültige Kalibrierung bleibt speicherbar.
- Beschädigte XML-Binärdaten, falsches Schema, außerhalb der Grenzen liegende oder nicht endliche Werte sowie doppelte Kalibrierungs-/Parameterblöcke werden verworfen. Ungültige Zustände verändern den gültigen Zustand nicht.
- Neue Klangziele und Kalibrierungen sind geglättet; keine dynamische Neuberechnung einer neuen EQ-Zielkurve im normalen Betrieb.

## Reale Sprachbeispiele und kontrollierter A/B-Vergleich

LibriSpeech test-clean / OpenSLR SLR12, CC BY 4.0, zwei unabhängige Sprecher-IDs 6930 und 1320, jeweils sechs Segmente. Vollständige Quellen und Hashes: real-speech-results.json. Resampling 16→48 kHz, keine Änderung der ursprünglichen Aufnahmepegel, 25 Sekunden LEARN, danach eine Sekunde Einschwingen; der Vergleich verwendet den verbleibenden Ausschnitt.

| Sprecher-ID | Gesamtlänge | Kalibrierung | Vergleichsdauer | A original | B vor Pegelanpassung | Anpassung von B |
|---|---|---|---|---|---|---|
| 6930 | 41,92 s | erfolgreich | 15,92 s | −26,638 LUFS | −28,455 LUFS | +1,817 dB |
| 1320 | 42,90 s | erfolgreich | 16,90 s | −21,730 LUFS | −23,312 LUFS | +1,582 dB |

Integrierte gated BS.1770-Lautheit mit pyloudnorm, Messung im tatsächlichen Vergleichsausschnitt. A und B werden als 48-kHz-/24-Bit-WAV exportiert. Nach erneutem Einlesen dieser WAVs beträgt die Abweichung jeweils weniger als 0,01 LU. Das separate A/B-Paket enthält Attribution, genaue Quell-IDs und JSON-Messwerte. Die Exportdateien sind keine im Plugin gespeicherten Aufnahmen.

Bei Werk-Makros: mittlere/maximale Expander-, Kompressor- und De-Esser-Reduktion, Spitzenpegel sowie Laufzeiten stehen im JSON. Die Verarbeitung bleibt endlich und beide Stimmen erzeugen plausible gültige Profile. Laufzeitmessungen sind Wall-Time-Beispiele auf dem Prüfcomputer, keine garantierte CPU-Quote für Live-Systeme.

## Tatsächliche GUI-Prüfung

Native Windows-Screenshots aus dem erfolgreichen Build liegen direkt in docs/, weitere Linux-CI-Screenshots in validation/screenshots-linux/. screenshots.json nennt die tatsächlichen Dateien. Die Standardbilder wurden zusätzlich visuell kontrolliert.

Echte JUCE-Editoren, kein HTML-Mockup: 75 % = 495×593, 100 % = 660×790, 125 % = 825×988, 150 % = 990×1185, 200 % = 1320×1580. Zusätzlich 100 % bei doppelter Pixelauflösung (1320×1580). Die Screenshots speisen das echte Plugin mit einem definierten synthetischen Testsignal; es werden keine erfundenen Analysekurven gezeichnet.

Die Layoutprüfung verwendet die tatsächlich gezeichneten Caption-Rechtecke und verwendeten Schriftmaße: keine abgeschnittenen Texte, Überschneidungen oder außerhalb des Canvas liegenden Controls. Einheitlicher Content-Transform, Schrift-/Vektorneuzeichnung in Zielauflösung und Fenstergrößen-Recall sind geprüft. Die GUI-Fußzeile zeigt verbindlich v0.1 DEV. Der Produkttitel verwendet die eingebettete Selawik Bold 1.01 ohne OS-Fallback; Badgezentrum y=67,5 ist getestet. Ein 2×-Snapshot ist kein behaupteter manueller DAW-Test mit jeder Windows-DPI-Einstellung.

## Offen für die manuelle Abnahme

Keine eigenen subjektiven Hörtests, keine AKG-CGN-99-C/S-Messung, keine Burgmuseum-Raumprobe und kein manueller Test in Studio One Pro 8 wurden durchgeführt. Es wurde kein Nachweis einer subjektiv „wärmeren“ oder für jede Stimme optimalen Bearbeitung allein aus den technischen Messungen abgeleitet. Zur Abnahme: eigene natürliche/geflüsterte/dramatische Passagen, Atempausen, Feedback-Spielraum, Bediengefühl des Resize-Griffs und Host-/DPI-Verhalten auf dem Zielrechner beurteilen.

LEARN ist eine begrenzte statistische Heuristik und kann ungeeignetes breitbandiges Material nicht semantisch sicher ausschließen. Hintergrund unter gleichzeitiger Sprache wird nicht isoliert. Kein Hard Clipper, kein Lookahead-Limiter, keine absolute Peak- oder Rückkopplungsgarantie. Empfohlene Primärraten 44,1/48 kHz. Bei sehr kleinen Bildschirmen unter der Mindestfläche oder unüblichen niedrigen Sample-Raten bleiben die dokumentierten Einschränkungen bestehen.

Keine offizielle Veröffentlichung, kein Bundle- oder Homepage-Eingriff und keine Änderung bestehender Plugin-Repositories. Nach dieser DEV-Auslieferung endet der Entwicklungsumfang bis zur manuellen Abnahme.
