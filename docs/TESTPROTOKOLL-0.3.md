> Historischer Nachweis für v0.3, keine erneute klangliche Abnahme von v0.4.

# Testprotokoll · Stromvoice v0.3 DEV

Validierung am 15.12.2026 zur praktischen Hörabnahme. Grundlage dev/0.2; keine offizielle Veröffentlichung und kein Tag. Nach Auslieferung wird die praktische Rückmeldung abgewartet. Die gesamte klangliche Bearbeitung bleibt vom Auftraggeber in Studio One Pro 8, anhand eigener Hörspielstimmen und im Live-Mikrofonbetrieb abzunehmen.

## Build- und Auslieferungsnachweis

[Native CI-Pipeline 49623511431](https://github.com/StromschlagProductions/Stromvoice-vst/actions/runs/49623511431): Windows, Linux und Sanitizer vollständig erfolgreich. Buildcommit `b77658145e0baeb9b07bc3381f7dab1d18bbc407`. Maßgeblich sind BUILDINFO.json, der erfolgreiche native CI-Run und SHA256 der unverändert übernommenen Windows-Binärdatei. Erfolgreiche Logs liegen ungekürzt unter validation/. Historische 0.1/0.2-Dateien bleiben versionsbezogen erhalten. Alte Downloadarchive werden nicht verändert.

## Prüfungen

| Prüfung | Umfang |
|---|---|
| DSP | 95.732 reguläre Checks; 95.731 unter ASan/UBSan ohne separaten Audio-Allokationszähler |
| Prozessor/GUI | 145 Checks einschließlich echtem LEARN-Handler, Hintergrund-Worker und Migration aus Schema 1/2 |
| Nativer VST3-Wrapper | 89 Checks: echte Bundleinstanz, sechs Parameter, Wirkung, Modell 3-Recall, Bypass und Latenz |
| Native OS-Bedienung | Windows-Auslieferungsplattform: Klicks, Halten, Loslassen und Zahleneingabe; je 21 bestandene OS-Eingabeprüfungen in drei Durchläufen |
| pluginval | Strenge 8, native Windows-/Linux-CI und lokal Linux; vollständig erfolgreich |
| ASan/UBSan | DSP und vollständiger JUCE-Prozessor/GUI einschließlich Worker-Lebenszyklus, keine gemeldeten Fehler |
| Reale Sprachmatrix | 120 Makrovergleiche und 60 unabhängig kalibrierte Pegelvarianten |
| Hörbeispiele | 128 WAV-Dateien, je 12 s, PCM24/48 kHz; Original, Makrostufen und MATCHED-Rückleseprüfung |

Die eigentliche Betriebssystem-Eingabe erfolgt durch einen separaten Treiberprozess am sichtbaren nativen JUCE-Fenster. Keine direkten onClick-Aufrufe und keine simulierte Parameterzuweisung ersetzen diese Bedienprüfung. Kurze INPUT-/OUTPUT-Plus-/Minusklicks müssen jeweils genau 0,5 dB ändern; gedrückte Taste muss wiederholen, nach Loslassen stabil bleiben. Echte Tastatureingaben 6.25 und −2,75 müssen die 0,01-dB-Auflösung erhalten. Snapshots und Zustandsprotokolle dokumentieren tatsächliche Rechtecke und Parameterwerte. Eine Anforderung 200 % kann auf dem Windows-Prüfdesktop durch Screenfit begrenzt werden; die tatsächliche Editorbreite wird mitprotokolliert. Im finalen Windows-Run wurden alle drei Anforderungen auf 495 px Editorbreite (75 %) eingepasst. Die realen Klickprüfungen gelten daher für diese tatsächliche Größe, nicht für physische 100/200 %. Die separate Screenshot-/Layoutprüfung deckt echte 200 % ab. Die endgültigen nativen Windows-Bilder wurden zusätzlich auf klare vektorgezeichnete Plus-/Minus-Symbole und die eingegebenen Werte 6,25/−2,75 dB geprüft.

Ein zusätzlicher optionaler Linux/XTest-Bedienlauf blieb in dieser Cloud-Sitzung wegen ausbleibender beziehungsweise verspäteter Eingabeereignisse erfolglos; die Ursache ist nicht abschließend geklärt. Er wird nicht als bestanden gewertet. Maßgeblich für die Windows-Auslieferung ist der native Windows-OS-Bediennachweis. Die regulären Linux-Prüfungen betreffen DSP, Prozessor/GUI, Wrapper, pluginval und Screenshotlayout. Das optionale Linux-OS-Verfahren bleibt über STROMVOICE_NATIVE_MOUSE_TESTS reproduzierbar.

## Signalweg und Latenz

Impulsantwort im aktuellen Sample bei 8/22,05/44,1/48/88,2/96/192/384 kHz und Blockgrößen 1/7/64/511/2048 im DSP. Prozessor zusätzlich Mono/Stereo, 44,1/48/96/192 kHz und 1/31/512/2048 Samples, Werkbearbeitung aktiv, Hostlatenz jeweils 0. Kein versteckter Blockversatz. Kausale Filterphase ist keine zusätzliche Transportpufferung.

Low Cut 85/90/100 Hz: etwa −3,01 dB an fc, −24,1 dB bei fc/2. Werk 90 Hz: 20 Hz gegenüber 1 kHz etwa −52,26 dB. Auch bei allen Makros 0 aktiv. Globaler Bypass nach geglättetem Übergang samplegenau einschließlich Umgehung beider Gains und Low Cut; float-/double-Subnormalwerte erhalten. Blockaufteilung und volle Monitorqueue verändern Audio nicht. Ungültige Samples werden eingegrenzt. Stereo-Gainlink erhält gegenphasige Kohärenz. Keine Audio-Allokation während Verarbeitung einschließlich aktiver LEARN-Datenübergabe. Analyseüberlast blockiert Audio nicht und erhält die alte Kalibrierung. Ist das 25-s-Lernfenster bereits vollständig, darf ein Anzeigequeue-Überlauf während des finalen Replays das vollständige Profil nicht verwerfen; dieser Übergang ist gesondert geprüft.

## CLEAN, De-Esser und DYNAMICS

CLEAN 0/25/50/75/100 liefert bei anhaltend leisem Testsignal ungefähr 0/−9,90/−17,23/−23,83/−30 dB. 50-ms-Atempause bleibt offen; längere Pausen schließen weich. Wortöffnung innerhalb einer Millisekunde relativ zum identischen kausalen Low Cut. Diese Schutztests sind synthetisch und keine vorgetäuschten realen Flüsteraufnahmen. Die reale Sprachprüfung ergänzt leise gemachte tatsächliche Äußerungsenden und verrauschtes Material mit bekannten Pausen/Atemgeräusch-Proxys.

De-Esser: 6,8-kHz-Burst löst begrenzte selektive Reduktion aus; 500-Hz-Körperton wird weitgehend erhalten. Die Anzeige misst tatsächliche 10-ms-Energiedifferenz vor/nach der selektiven Stufe. Die größere HF-Zweig-Sollabsenkung wird nur im Diagnose-Renderer separat protokolliert. Reale, spektral ausgewählte Zischlautabschnitte zeigen bei ENHANCE 100 etwa 2,23…2,50 dB weniger 4…7,8-kHz-Energie gegenüber identischem EQ ohne De-Esser. Stimmhafte Vergleichsabschnitte ändern sich um 0…−0,58 dB. Kein Nachweis einer subjektiv garantierten Lispelfreiheit.

Langsame Ratio 0/25/50/75/100 %: 1/1,875/2,75/3,625/4,5. Zweistufige Kompression reagiert auf Attack und gibt bei Stille wieder frei; im Bursttest nach 1 s etwa 0,20 dB Restreduktion. Der aus LEARN berechnete Ausgleich hält den aktiven Sprachpegel im Korpus deutlich besser als 0.2; die gemessenen späteren Performanceabschnitte können vom 25-s-Lernfenster abweichen. Keine laufende Normalisierung. In etablierten Testpausen erhalten DYNAMICS 50/100 ohne CLEAN keinen positiven Makeup-Zuschlag. Ausgangsspitzen sind ohne Limiter nicht absolut begrenzt.

Die zusätzliche stationäre Zweitonprobe mit 7/11 kHz bei 44,1/48 kHz prüft Restkomponenten außerhalb der Grundtöne für ENHANCE 100 und alle Makros 100. Keine zusätzliche harmonische Klangstufe. Einzelwerte stehen in validation/imd-results-0.3.json; daraus wird keine universelle Aliasingfreiheit beliebiger Transienten behauptet.

## Kalibrierung, Hostweitergabe und Zustand

25-s-LEARN im echten Prozessor mit tatsächlichem GUI-Handler und Hintergrundthread. Gültiges Ergebnis wird als Fixture gespeichert, in einer separaten nativen VST3-Instanz über Komponenten-State zurückgerufen und feldweise geprüft. Das gelernte Profil verändert die echte VST3-Verarbeitung. Der frühere reine Nettopegelvergleich ist für 0.3 ungeeignet, weil die neue Kompensation die Kompression ausgleichen soll; der Test berücksichtigt deshalb die gespeicherten statischen Makeup-Werte bei der getrennten Threshold-Prüfung.

Modell 3 speichert 34 Felder mit 17 Nachkommastellen; keine Audiodaten. Die temporären LEARN-Daten dienen ausschließlich dem Worker-Replay. Fehler-/Abbruchtests: Stille, Dauerton/fehlende Pausen, Clipping, Gainänderung schon durch einen 0,5-dB-Klick oder 0,01-dB-Texteintrag, ungültige Modelle/NaN/Grenzwerte, unvollständiger State, doppelte Parameter und Analyseüberlauf. Vorher gültiges Profil bleibt bei gescheitertem LEARN erhalten. Schema 1/2 behalten Parameter und Fenstergröße, verwerfen alte Kalibrierung und fordern neues LEARN. Plugin-IDs und alle sechs Parameter-IDs bleiben erhalten.

## Frequenzdisplay und Design

FFT misst tatsächliche Testtöne bei 30 Hz, 1 kHz und 19 kHz bei 44,1/48/96 kHz. −20-dBFS-Ton wird korrekt im Hann-Binbereich dargestellt; kein erfundener 100-Hz-Pegel. 20 Hz…min(20 kHz,Nyquist), getrennte dB-Skalen. Gold aus tatsächlichen sieben EQ-/Low-Cut-Koeffizienten; dynamische Reduktion separat. FFT/aufwendige Statistik außerhalb des Audio-Callbacks.

Echte JUCE-Editor-Screenshots bei 75/100/125/150/200 % (495×593,660×790,825×988,990×1185,1320×1580) plus 100 % mit 2× Pixelauflösung. Layoutprüfung kontrolliert tatsächliche Rechtecke und Schriftmaße. Original-Logo, eingebettete Selawik Bold, Lucide-Mikrofon, Palette und Badgeausrichtung erhalten. Fußzeile verbindlich v0.3 DEV. Die Screenshot-Spektren stammen aus einem tatsächlichen synthetischen Eingangssignal; keine erfundenen Analysekurven. Ein 2×-Snapshot ersetzt keine manuelle Prüfung jeder Windows-DPI-/DAW-Konfiguration.

## Reale Sprachdaten und offene Hörabnahme

WIRKSAMKEIT.md enthält kompakte Tabellen, practical-results.json alle Einzelwerte/Quellen, comparison-0.2.json den unveränderten 0.2-Vergleich. Vier Stimmen, zwei Sample-Raten,120 Makrovarianten plus 60 Pegelvarianten. Quellen 16 kHz, daher echte Bandbreite bis 8 kHz. Je Hörpaket 32 WAVs: VOICE mit Original, gemeinsamer 0 %-Referenz, ENHANCE/DYNAMICS 25/50/75/100 und Kombination; NOISY mit eigenem Original und CLEAN 0/25/50/75/100. Alle bearbeiteten Varianten zusätzlich MATCHED. Gemeinsame feste Headroom-Absenkung pro Ordner, wieder eingelesene Dateien innerhalb 0,02 LU ihres Originals, kein Exportclipping oder versteckte individuelle Peaknormalisierung.

Offen für den Auftraggeber: Studio One Pro 8, eigene Hörspielsprecher, Live-Mikrofone, reale deutsche Zischlaute, tatsächliches Flüstern/Atemverhalten, Natürlichkeit von Wortenden, Pumpen, Lautheitswahrnehmung beim Drehen und subjektive Makroabstimmung. Keine manuelle Studio-One-, Live- oder subjektive Hörabnahme durch den Entwickler behauptet. Keine Änderung an anderen Plugins, veröffentlichten Stromclip-Binärdateien, Homepage oder bestehendem Bundle. Nach 0.3-DEV-Auslieferung wird praktische Rückmeldung abgewartet.
