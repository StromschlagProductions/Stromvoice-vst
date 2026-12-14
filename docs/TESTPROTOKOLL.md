# Testprotokoll · Stromvoice v0.2 DEV

Validierung am 14.12.2026. Entwicklungsversion zur erneuten praktischen Abnahme. 0.1 wurde vom Auftraggeber klanglich ausdrücklich nicht abgenommen; technische Prüfungen allein hatten die zu geringe Wirkung nicht ausreichend erfasst. Deshalb prüft 0.2 zusätzlich reale Sprachwirkung nach Lautheitsabgleich.

## Auslieferungsnachweis

Maßgeblich sind der native Buildcommit, die erfolgreiche CI-Pipeline und die Binärdatei-SHA256 in BUILDINFO.json. Die Dateien unter validation/ enthalten ungekürzte Prüfausgaben; historische 0.1-Dateien tragen weiterhin ihre alten Versionsnamen. Downloads für 0.1 bleiben erhalten und unverändert. Kein offizieller Release und kein Tag.

[Native CI-Pipeline 49364064935](https://github.com/StromschlagProductions/Stromvoice-vst/actions/runs/49364064935): Windows, Linux und Sanitizer vollständig erfolgreich. Buildcommit `814d30aa4e40f2207b00a6401620a6ef941bb944`. Zusätzlich vollständige lokale JUCE-Prozessor-/GUI-Sanitizerprüfung erfolgreich.

## Technische Prüfungen

| Prüfung | Umfang / Ergebnis |
|---|---|
| DSP | 95.724 reguläre Einzelchecks; 95.723 unter ASan/UBSan (separater Audio-Allokationszähler unter ASan deaktiviert) |
| Prozessor/GUI |143 Checks einschließlich tatsächlichem GUI-LEARN-Handler und Hintergrund-Worker |
| Nativer VST3-Wrapper |83 Checks: echte Bundleinstanz, sechs Parameter, Wirkung, gültiges LEARN-Profil/Recall, Bypass, gemeldete Latenz |
| pluginval |Strenge 8 erfolgreich: native Windows-CI, Linux-CI und lokal Linux |
| Volle JUCE-Sanitizerprüfung |DSP und Prozessor/GUI einschließlich Worker-Lebenszyklus, keine gemeldeten ASan-/UBSan-Fehler |
| JUCE-Herkunft |4258 Dateien bytegleich zum festgelegten offiziellen JUCE 8.0.9-Archiv |
| Designreferenz |Acht direkt übernommene Komponenten/Assets bytegleich zu Stromclip v1.0, Referenzcheckout unverändert |

Impulsantwort im aktuellen Sample bei 8/22,05/44,1/48/88,2/96/192/384 kHz und Blockgrößen 1/7/64/511/2048 im DSP. Prozessor zusätzlich Mono/Stereo, 44,1/48/96/192 kHz und 1/31/512/2048 Samples, Werkbearbeitung aktiv, Hostlatenz jeweils 0. Kein versteckter Blockversatz. Kausale Filterphase ist keine zusätzliche Transportpufferung.

Vollständiger Bypass nach geglättetem Übergang samplegenau einschließlich Umgehung von Input/Output und Low Cut; float-/double-Subnormalwerte erhalten. Blockaufteilung und volle Monitorqueue verändern Audio nicht. Ungültige Samples werden eingegrenzt. Stereo-Gainlink erhält gegenphasige Kohärenz. Keine Audio-Allokation während Verarbeitung einschließlich aktiver LEARN-Datenübergabe. Analyseüberlast blockiert Audio nicht und erhält die alte Kalibrierung.

## Low Cut und Makrokennlinien

Der neue Low Cut wurde unabhängig bei 85/90/100 Hz geprüft:−3,01 dB an fc, etwa −24,1 dB bei fc/2. Werk 90 Hz:20 Hz gegenüber 1 kHz etwa −52,3 dB. Zwei Butterworth-SOS mit unterschiedlichen Q-Werten; kein 12-dB-Filter. Bei allen Makros 0 bleibt nur dieser Low Cut aktiv. Globaler Bypass umgeht ihn vollständig.

Werkseinstellung,ENHANCE-Präsenz bei 2,8 kHz für 0/25/50/75/100 %: ungefähr 0/+1,21/+2,18/+3,07/+3,93 dB. Tatsächliche langsame Kompressionsratio:1/1,875/2,75/3,625/4,5. CLEAN bei anhaltendem leisem Testsignal:0/−5,94/−10,34/−14,30/−18 dB. Echte Sprachmakroverläufe und alle 5 Stufen stehen in effectiveness-results.json.

Zweistufige Kompression reagiert auf Attack und gibt bei Stille wieder frei; im Bursttest nach 1 s etwa 0,20 dB Restreduktion. Expander hält 50-ms-Atempause offen und schließt bei längerer Pause weich. Synthetisches leises Signal bleibt erhalten; Wortöffnung innerhalb einer Millisekunde relativ zum identischen kausalen Low Cut. Diese Tests sind keine vorgetäuschten realen Flüsteraufnahmen.

De-Esser:6,8-kHz-Burst löst begrenzte selektive Reduktion bis 6 dB aus,500-Hz-Körperton weniger als 0,15 dB. Stärkeres ENHANCE wurde in den Sprachbeispielen gemeinsam mit dieser Kontrolle gerendert. Ein natürliches S und fehlendes Lispeln sind weiterhin subjektiv zu prüfen.

## Tatsächliche Kalibrierung und Anzeige

25-s-LEARN wird im echten Prozessor mit tatsächlichem GUI-Handler und Hintergrundthread durchgeführt. Ergebnis wird als Fixture gespeichert, in einer separaten nativen VST3-Hostinstanz über den Komponenten-State zurückgerufen und feldweise geprüft. Dort verändert der gelernte Threshold die gemessene Kompression tatsächlich (im definierten Tonfall etwa −2,35 dB gegenüber Werkprofil beiD50). ENHANCE100 verändert die echte VST3-Ausgabe bei 2,8 kHz um etwa +3,45 dB; DYNAMICS 100 etwa −12,67 dB netto. Diese Werte betreffen den definierten Wrappertest und sind keine universellen Sprachwerte.

Fehler-/Abbruchtests: Stille, Dauerton/fehlende Pausen, Clipping, Gainänderung, ungültige Modelle/NaN/Grenzwerte, unvollständiger State, doppelte Parameter, Analyseüberlauf. Bisher gültiges Profil bleibt bei gescheitertem LEARN erhalten. Modell 2 speichert 28 Felder. Schema 1 übernimmt Parameter und Fenstergröße, verwirft altes Profil und fordert RELEARN VOICE. Gespeicherte Audiodaten gibt es nicht.

FFT misst tatsächliche Testtöne bei 30 Hz,1 kHz und 19 kHz bei 44,1/48/96 kHz.1 kHz-Ton mit −20 dBFS Amplitude wird im tolerierten Hann-Binbereich korrekt dargestellt; kein erfundener 100-Hz-Pegel. Frequenzachse 20 Hz…min(20 kHz,Nyquist), getrennte dB-Skalen. Gold basiert auf den tatsächlichen sieben EQ-/Low-Cut-Koeffizientensätzen; dynamische Reduktion wird separat angezeigt. FFT und aufwendige Statistik laufen außerhalb des Audio-Callbacks.

## Reale Sprachwirkung und A/B-Dateien

[WIRKSAMKEIT.md](WIRKSAMKEIT.md) enthält kompakte Tabellen, [effectiveness-results.json](effectiveness-results.json) sämtliche Einzelwerte und Quellnachweise. Vier reale Stimmen, zwei Sample-Raten,120 unabhängige Makrovarianten. D50 mittlere GR 2,58…4,13 dB, D100 7,56…10,70 dB; aktiver Dynamikumfang jeweils deutlich reduziert. E50/E100 zeigt messbare spektrale Formänderung auch nach BS.1770-Lautheitsabgleich. Separate Pegelkalibrierungen 0/−12/−24 dB liefern vergleichbare Reduktion. Lüfter-/Raumgeräusch-Simulation plus 35-Hz-Rumpeln und 800-ms-Pausen: CLEAN 100 senkt Pausen gegenüber 0 um 2,40…3,68 dB. Kein Nachweis gleichzeitiger Rauschunterdrückung unter Sprache.

A/B-Pakete: Original,ENHANCE50/100,DYNAMICS 50/100,Kombination 35/60/55, jeweils bearbeitet mit und ohne Lautheitsabgleich. Viermal 11 Dateien, je 12 s, mono PCM24/48 kHz. Originalquellen 16 kHz, daher echte Bandbreite bis 8 kHz. Gemeinsame feste Headroom-Absenkung pro Stimme verhindert Exportclipping; wieder eingelesene MATCHED-Dateien liegen innerhalb 0,02 LU ihres jeweiligen Originals. Keine erfundenen Höhen oder subjektiven Hörtests. STOI ist ausschließlich Referenzähnlichkeit. Zweiton-Restkomponenten bei 44,1/48 kHz dokumentiert; keine zusätzliche harmonische Klangstufe.

## GUI und verbleibende Abnahme

Echte JUCE-Editor-Screenshots bei 75/100/125/150/200 % (495×593,660×790,825×988,990×1185,1320×1580) plus 100 % mit 2× Pixelauflösung. Layoutprüfungen kontrollieren tatsächliche Rechtecke und Schriftmaße. Original-Logo, eingebettete Selawik Bold, Lucide-Mikrofon und Badgeausrichtung erhalten. Fußzeile verbindlich `v0.2 DEV`. Graublau misst das echte synthetische Eingangssignal der Aufnahme; keine gezeichneten Fantasiewerte. Ein 2×-Snapshot ersetzt keine manuelle Prüfung jeder Windows-DPI-/DAW-Konfiguration.

Offen für den Auftraggeber: Studio One Pro 8, tatsächliche Hörspielsprecher, Live-Mikrofon, Natürlichkeit/Wärme/Präsenz, Verständlichkeit über Musik, leise reale Silben/Flüstern, S-Laute, Raumgeräusche, Pumpen und subjektive Makroabstimmung. Keine manuelle Studio-One-, Live- oder subjektive Hörabnahme durch den Entwickler behauptet. Keine Veränderung an Stromclip-Release/Binärdateien, anderen Plugins, Homepage oder bestehendem Bundle. Nach Auslieferung Entwicklungsstopp bis zur nächsten praktischen Abnahme.
