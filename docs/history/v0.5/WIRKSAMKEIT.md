# Stromvoice v0.5 DEV · Wirkung, Grenzen und Hörvergleiche

**CLEAN schließt messbar schneller; der De-Esser reduziert reale Zischlautenergie auch einschließlich ENHANCE-EQ. DYNAMICS bleibt isoliert samplegenau auf v0.4. DE-REVERB hilft bei qualifizierten stabilen Einzelechos, löst kurzen/diffusen Raumhall aber weiterhin nicht.** Klangliche Abnahme offen. Die konkrete Problemaufnahme des Auftraggebers liegt nicht vor; sein konkreter Fall wird ausdrücklich nicht als gelöst bewertet.

Alle Ergebnisse beziehen sich auf den nativen Build a98682cafc5033a232a080d2426c4f7074ab9c5e, Version0.5.0. Es handelt sich um objektive Offline-Messungen und bereitgestellte Hörvergleiche, **keinen behaupteten menschlichen Hörtest**. Natürlichkeit, subjektive Schärfe, Lispeln, Pumpen und Sprachverständlichkeit sind abschließend zu hören. Messbarer Nutzen rechtfertigt diese DEV-Hörfassung; er ist keine klangliche Freigabe.

## Material und Vergleichsbedingungen

Vier reale LibriSpeech-Stimmen6930/1320/260/5639, jeweils sechs Quelldateien, mehrere Eingangspegel0/−12/−24 dB und0/25/50/75/100 %. LibriSpeech ist ursprünglich16 kHz/8 kHz Bandbreite. Zusätzlich24-kHz-LibriTTS-Dateien **derselben vier Stimmen**, mit echter Energie oberhalb8 kHz; keine acht unabhängigen Stimmen behauptet. Für den sibilanten24-kHz-Test wird anhand des Original-HF-Gehalts eine eigene Äußerung gewählt, ausschließlich die fünf anderen Dateien dienen dem LEARN. Falls diese kürzer als25 s sind, wird nur das Trainingsmaterial wiederholt. Trainings- und Prüfäußerung bleiben verschieden. Keine20-kHz-Originalbandbreite behauptet.

Bekannte Referenzen sind Originalaufnahmen ohne zusätzlich gefalteten Hall, nicht anechoisch vermessene Stimmen. Feste7-/31-/65-ms-Einzelreflexionen, mehrere frühe Reflexionen und deterministische diffuse Räume werden getrennt hinzugefügt. Raumtests: erste25 s LEARN, Prüfaufnahme ab25 s, erste2 s davon nur Filter-Warmup; hörbar/ausgewertet ab27 s. Kein trockenes Referenzsignal wird dem Echo-Schätzer gegeben. Ein zusätzlicher BUT-ReverbDB-Replay liefert vier weitere Stimmen in **einem** physischen Raum ohne zugehörigen trockenen Messkanal. Das ist keine neue menschliche Live-Mikrofonaufnahme.

Sprachlautheit: K-gewichtete Energie in denselben referenzgewählten aktiven20-ms-Frames, separat von Gesamt-LUFS. Spitzen: Sample-dBFS und in der praktischen Matrix zusätzlich4×-resampelte dBTP-Schätzung. Keine harte Peakbegrenzung. Sibilanzmasken sind vom Plugin unabhängige spektrale Kriterien, keine manuellen S-/F-/Sch-Annotationen. Englisch gelesenes Material, kein nachgewiesener deutscher Flüster-/Phonemtest.

Hördateien sind pro Vergleichsgruppe offline lautheitsangepasst, mit gemeinsamem Headroom. Die Rohmessungen bleiben unbeeinflusst und stehen in [validation/0.5](validation/0.5). REMOVED-Dateien sind unnormalisierte Differenzen mit demselben Gruppen-Headroom. Ein Differenzsignal ist Diagnosematerial, kein Nachweis ausschließlich entfernter „Hall“- oder „Rausch“-Komponenten. Einzelne leise RAW-Dateien werden nicht künstlich hochgezogen.

## CLEAN: tatsächlicher Ausgang statt Sollwert

Die bisherige zeitliche Staffelung hielt lange offen:250 ms Hold,180 ms Qualifizierung,250 ms Rampe und100 ms Gain-Schließen. Neu140/15/90/25 ms sowie separate6-ms-Leistungsrückkehr statt18 ms. Erkennungsschwelle und30-dB-Maximum unverändert, Öffnen weiterhin0,25 ms. Der zusätzliche CLEAN-Detektor sitzt tatsächlich nach DE-REVERB.

Definierter technischer Test:1-kHz-Sprachersatz endet exakt bei1,000 s; ein dauerhafter−80-dBFS-Peak-Hintergrund bleibt bestehen. Absenkung wird aus dem **gerenderten Ausgang** in10-ms-Energiefenstern gegen CLEAN0 gemessen, nicht aus internen Gainzielen. Bei C100:

| Ausgangsabsenkung | v0.4 | v0.5 |
|---|---:|---:|
|20 dB|875 ms|305 ms|
|28 dB|1035 ms|345 ms|

Mit ENHANCE50/DYNAMICS40 gleiches Ergebnis. Andere CLEAN-Stellungen und vollständige Kurven: [clean-output-timing.json](validation/0.5/clean-output-timing.json).

![Gemessener CLEAN-Verlauf](validation/0.5/figures/clean-output-timing.png)

Reales Sprachmaterial plus künstliches Lüfterrauschen/35-Hz-Rumpeln:24 bekannte Pausen, leiser werdende reale Enden und ausdrücklich synthetischer160-ms-Atem-Proxy. [240 Audioverläufe](validation/0.5/clean-real-curves.json), alte/neue0/25/50/75/100 %. Deren Zeitnull liegt **nach** dem Atem-Proxy; ein Teil der neuen Schließung beginnt bereits davor. Die dort kurzen5–105 ms bis−20 dB sind daher keine5-ms-Schließung ab Sprachende. Der technische Burstvergleich oben hat den eindeutigen Endzeitpunkt.

Bei C100 im kombinierten Rauschtest:

| Stimme | Änderung leiser realer Enden | Atem-Proxy, Gesamtenergie |
|---|---:|---:|
|6930|−0,0014 dB|−0,506 dB|
|1320|−0,00003 dB|−1,724 dB|
|260|0,000 dB|−1,092 dB|
|5639|0,000 dB|−0,211 dB|

**Lokale Grenze:** Im letzten Atem-Proxy des Hörbeispiels1320 werden die letzten20 ms um etwa6,9 dB abgesenkt, der vorangehende20-ms-Abschnitt um4,9 dB. Bei den anderen drei letzten Proxys liegen die letzten20 ms etwa5,5–6,1 dB niedriger. Diese Stelle ist im CLEAN-Paket enthalten. Das Gesamtergebnis verdeckt diese lokale Mitabsenkung nicht: C100 ist kein vollständig transparenter Atemschutz. Extrem leise Anschlusswörter nahe am Hintergrund und echte Atem-/Frikativenden müssen mit der konkreten Aufnahme geprüft werden. Kürzere technische50-/100-ms-Pausen sind zusätzlich durch Regressionstests geschützt. Keine Rauschunterdrückung gleichzeitig mit Sprache behauptet.

## De-Esser und ENHANCE

Ursache der bisherigen schwachen Gesamtwirkung: breiter HF-Detektor, begrenzte gemeinsame Ansprechbedingungen und ein zu hochliegender einpoliger hörbarer Eingriff. Die EQ-Höhenanhebung konnte die reale Entschärfung überwiegen. Neu selektiver Q3-Detektor mit konsistentem Worker-Replay, zusätzlichem8,5-kHz-Kandidaten, besserer relativer Schwelle, schnellerem Angriff/Rücklauf und wirksamerem dynamischen HF-Shelf. Maximal9 dB selektiv; tatsächliche Vollband-Energiereduktion bleibt die Anzeigegrundlage. Ausführliche Parameter/Detektorzuführungen in [TECHNIK.md](TECHNIK.md).

24-kHz-Originalaufnahmen, ENHANCE100: **Änderung der Zischlautenergie4–11,5 kHz im vollständigen Ausgang gegenüber ENHANCE0**, vor Lautheitsanpassung. Isoliert nurEQ / nurDe-Esser / beides und die alte v0.4-Kombination:

| Stimme | Nur EQ v0.5 | Nur De-Esser v0.5 | Kombination v0.5 | Kombination v0.4 |
|---|---:|---:|---:|---:|
|6930|+2,71 dB|−4,73 dB|−2,00 dB|+0,36 dB|
|1320|+3,44 dB|−7,20 dB|−3,73 dB|+0,86 dB|
|260|+3,41 dB|−7,68 dB|−4,22 dB|+0,95 dB|
|5639|+2,45 dB|−6,42 dB|−3,85 dB|+0,15 dB|

Im selben Test verändert die isolierte De-Esser-Stufe die Vollbandenergie der als stimmhaft gewählten Frames im Mittel weniger als0,001 dB. Das ist ein Schutzindikator, kein Nachweis für jedes einzelne S/F/Sch oder völlige Lispelfreiheit. EQ-Voicing selbst verändert selbstverständlich die Stimme und deren Lautheit. Die gemeinsame Makrozuordnung spielt die beiden Wirkungen in diesen Fällen nicht mehr vollständig gegeneinander aus; Klangaufhellung und Sibilanzreduktion wachsen unterschiedlich. **Der grundsätzliche Geschmack/Nutzen des EQ-Voicings bleibt offen; es wurde keine zusätzliche Klangstufe erfunden.**

![Getrennte ENHANCE-Wirkungen](validation/0.5/figures/deess-24k.png)

Alle Stellungen, ausgewählte Frequenzen, absolute/relative Schwellen, alte v0.4-Kombination und Originalquellen: [deess-24k.json](validation/0.5/deess-24k.json). Das DeEsser-Paket enthält auch die v0.4-Ausgabe bei25/50/75/100 %, mit denselben getrennten Trainings-/Prüfäußerungen. Der16-kHz-Rausch-/Sprachtest ergänzt die Bandbreitenprüfung und enthält gemessene Vollband-/HF-Meterdaten. Interne Modi sind keine neuen Hostparameter.

**Raum-/Makroabweichung beim Lernen:** Bei qualifiziertem Echo lernt der De-Esser auf der vollen Raumkorrektur, während seine Laufzeitdetektion die tatsächliche Raum-Reglerstellung sieht.20 zusätzliche Fälle mit vier24-kHz-Stimmen und31-ms-Echo vergleichen DR0/25/50/75/100. Bei E100 sinkt Zischlaut-HF gegenüber identischem EQ ohne De-Esser um etwa4,77–7,63 dB; in diesen Fällen bleibt die Wirkung bei allen Raumstellungen erhalten. Mit allen Klangreglern100 beträgt die zusätzliche CLEAN-Absenkung im ersten Perzentil leiser aktiver Frames höchstens rund0,08 dB. [Daten](validation/0.5/room-deess-interactions.json). Das beweist keinen universell identischen Lern-/Laufzeitweg für jede akustische Situation.

## DE-REVERB: Nutzen und ungelöste Fälle

Die geschützte v0.4-Sustain-Stufe kann Raum und leise Stimme während Sprache nicht zuverlässig trennen. Lange Offenhaltung/Periodizitätsschutz verhinderten viel Eingriff. Eine höhere maximale Absenkung oder weniger Schutz wäre keine Lösung. Verglichen wurden bisherige Sustain-Bearbeitung, ein laufend adaptiver Sparse-Prädiktor und eine nur nach qualifiziertem LEARN aktive feste kausale Einzelecho-Inverse. Der laufende Prädiktor erzeugte auf trockener stimmhafter Sprache falsche Echos und wurde verworfen; Beispiel im Limits-Paket. Frühere Mehrband-Sustain-Untersuchungen bleiben historisch dokumentiert und wurden nicht ungeprüft erneut als Verbesserung übernommen.

Die neue Produktionsstufe nutzt nur einen qualifizierten stabilen20–120-ms-Echoanteil. Bei unsicherer Schätzung bleibt sie neutral, ohne Sustain-/Gate-Fallback. Der Befund ist enger als der Reglername: **keine allgemeine Halllösung**. Dafür schneidet die Inverse bei passendem Modell keine leisen Worte nach Pegel ab und kann auch in zusammenhängender Sprache wirken. Während des Betriebs keine nachwandernde Schätzung; vergangene inverse Samples steuern den aktuellen Ausgang ohne Transportversatz.

Vier Stimmen, getrenntes Prüfmaterial ab27 s, bekannte31-/65-ms-Reflexion mit Koeffizient0,5: Verbesserung des Rekonstruktionsfehlers gegenüber bekannter trockener Referenz, ohne Pegelnormalisierung in der Messung:

| DE-REVERB | Fehlerverbesserung über acht Stimme/Echo-Paare |
|---|---:|
|0 %|0 dB|
|25 %|2,16…2,60 dB|
|50 %|5,04…6,32 dB|
|75 %|9,33…12,97 dB|
|100 %|17,60…29,89 dB|

Dies sind **keine dB garantierter Hallentfernung** und keine RT60-Verbesserungsangaben. Gleiches Vorgehen bei44,1/96 kHz und−12-dB-Eingang: alle acht Einzelecho-Fälle qualifiziert;40 zusätzliche Teilstellungsfälle dokumentiert. Technische Tests umfassen auch einen negativen Reflexionskoeffizienten.

![Bekannte Echo-Referenzen](validation/0.5/figures/echo-known-reference.png)

Die acht Echo-Hörgruppen enthalten0/25/50/75/100 %, trockene Referenz, v0.4 bei100 %, Vollkette C25/E50/D40/DR100 und unnormalisierten entfernten Anteil. Fehler und lokale20-ms-Frameänderungen: [rooms.json](validation/0.5/rooms.json). Diese lokalen Pegeländerungen enthalten auch die erwünschte Entfernung der Reflexion, sind nicht automatisch Sprachschäden.

| Raumfall | Ergebnis |
|---|---|
|Trockenes Original|Keine Echoqualifikation; neue Stufe bei allen Stellungen exakt neutral|
|Stabiles einzelnes31-/65-ms-Echo|Qualifiziert, messbarer Nutzen auch während Sprache|
|Kurze7-ms-Reflexion|Nicht qualifiziert, keine neue Wirkung|
|Mehrere frühe7/18/31-ms-Reflexionen|Nicht zuverlässig qualifiziert, keine neue Wirkung|
|Diffuser Raum ca.0,65 s / lange Fahne ca.1,2 s|Nicht qualifiziert, ungelöst|
|Physischer BUT-Raum, vier Stimmen|Kein verlässliches Einzelecho; neutral, kein Hall-Erfolg behauptet|
|Bewegter Delay während LEARN|Verworfen|
|Gehaltener55/110/220-Hz-Vokal-Proxy|Abschließende Variante verwirft falsche Echozuordnung|

**Regressions-/Fehlfall:** Ein veraltetes31-ms-Modell wird danach absichtlich auf geändertes Material angewandt. Bei31,2 ms statt31 ms verschlechtert DR100 den Fehler von−6,05 auf−2,83 dB relativ zur Referenz. Bei trockenem Material erzeugt das alte Modell neue Echo-/Kammfilteranteile, Fehler etwa−5,62 dB. Ein nachträglicher Wechsel auf65 ms oder einen anderen Reflexionspegel kann ebenfalls schaden. [Messungen und Modelle](validation/0.5/regression-and-limits.json), vollständig hörbar im Limits-Paket. **Raum-/Mikrofonposition nach LEARN verändert → neu lernen oder DE-REVERB0.** Die Schutzprüfung während LEARN erkennt solche Änderungen nachträglich nicht automatisch.

Die alte geringe Sustain-Absenkung von Hallfahnen entfällt bei unqualifizierten Räumen. Bestehende v0.4-DE-Werte bleiben gespeichert, entsprechen ohne neues qualifiziertes LEARN aber nicht mehr deren bisheriger hörbarer Bearbeitung. Das ist eine dokumentierte Verhaltensänderung, kein unverändert weitergeführter Algorithmus. Allgemeine kurze Reflexionen und diffuser Raum sind weiterhin offene Entwicklungsaufgaben; keine Gleichwertigkeit mit Accentize/SPL.

## DYNAMICS und Pegel

Die bisherige Kompressor-/Makeup-Implementierung und der Detektor vor den vorgeschalteten Raum-/CLEAN-/EQ-Eingriffen bleiben erhalten.60 Realstimmenfälle: vier Stimmen×drei separat gelernte Eingangspegel×fünf DYNAMICS-Stellungen; **alle Float32-Ausgaben byteidentisch v0.4/v0.5**. Gelernte Kompressor-/Makeup-Felder ebenfalls unverändert. Zusätzliche technische Tests prüfen alle Stützstellen, Sampleraten, Blockgrößen und gleiche Steuerwerte bei aktiver Gesamtkette.

Sprachlautheitsänderung gegenüber DYNAMICS0, über die zwölf Stimme/Eingangspegel-Kombinationen:

| DYNAMICS | Aktive Sprachlautheit |
|---|---:|
|0 %|0,00 dB|
|25 %|−0,67…+0,69 dB|
|50 %|−0,95…+1,20 dB|
|75 %|−1,09…+1,68 dB|
|100 %|−1,14…+2,08 dB|

Daher weiterhin **begrenzter Ausgleich, keine perfekte Lautheitskonstanz**. Der aktive Dynamikumfang sinkt bei100 % um etwa1,72…4,78 dB. Bei Stimme260 erreicht der unverändert kompensierte Float-Ausgang im0-dB-Eingangsfall etwa+1,90 dBFS Sample-Peak. Kein Limiter: Output absenken/Headroom lassen. Das darf nicht mit Sprachlautheit verwechselt werden; Abhördateien besitzen gemeinsamen Headroom. Keine neue Verbesserung an DYNAMICS behauptet, bestehende Grenzen bleiben erhalten. Pausen-Makeup-Tests und4×-Peakschätzungen in [practical-results.json](validation/0.5/practical-results.json).

## Echtzeit und offene Abnahme

Tatsächliche/gemeldete zusätzliche Transportlatenz0 Samples: vollständiger analytischer Filterverlauf, Rückgewinnung jedes bekannten Direkt-Samples mit aktiver Reflexion, native VST3-Tests, Future-Suffix-Unabhängigkeit und unterschiedliche Sampleraten/Blöcke. Normaler Filterphasengang ist keine konstante Transportverzögerung. Keine verzögerte Wet-Verarbeitung oder Dry-Kaschierung. Ausführliche Belege im [Testprotokoll](TESTPROTOKOLL.md).

Offline-CPU:40 Stereo-Fälle pro Durchlauf, qualifiziertes31-ms-Modell, alle anderen Makros100. Im zweiten Durchlauf ohne weitere QA-/Buildprozesse bei Blöcken≥64 im Mittel rund4,24 % einer Kern-Sekunde pro Audiosekunde, maximal12,27 % im einzelnen Mittelwert. Einzelne Callbacks überschreiten im geteilten Cloud-System das Zeitbudget: bis6,27 ms im zweiten Durchlauf; bis15,35 ms im ersten. Beide CSVs bleiben enthalten. **Kein Live-Dropout-Freibrief**, kein behaupteter Treiber-/Studio-One-Echtzeitnachweis. Kein blockierender Code oder unkontrolliertes Hintergrundmodell im Audio-Callback gefunden; keine Plugin-Laufzeit-Netzabhängigkeit.

Zur endgültigen Abstimmung fehlen die unbearbeitete konkrete Problemaufnahme sowie die praktische Hör-/Zielhost-Abnahme. Besonders Atemenden bei CLEAN100, individuelle Sibilanz/Lispeln, ENHANCE-Klanggeschmack, Raumänderungen und Ausgangsspitzen prüfen. Diese DEV-Ausgabe wird weder als garantiert natürlich noch als Lösung des konkreten Auftraggeberfalls ausgegeben.

## Downloads für die Hörabnahme

- [DE-REVERB31-ms-Vergleiche](../downloads/Stromvoice-0.5-DEV-Hoervergleich-Echo31.zip)
- [DE-REVERB65-ms-Vergleiche](../downloads/Stromvoice-0.5-DEV-Hoervergleich-Echo65.zip)
- [De-Esser: EQ / De-Esser / beide / v0.4](../downloads/Stromvoice-0.5-DEV-Hoervergleich-DeEsser.zip)
- [CLEAN: alte/neue Zeitverläufe und leise Enden](../downloads/Stromvoice-0.5-DEV-Hoervergleich-Clean.zip)
- [ENHANCE-/DYNAMICS-Sweeps](../downloads/Stromvoice-0.5-DEV-Hoervergleich-Voice.zip)
- [Vollkette v0.4/v0.5](../downloads/Stromvoice-0.5-DEV-Hoervergleich-Chain.zip)
- [Erfolglose Räume, falsche Modelle und verworfener Prototyp](../downloads/Stromvoice-0.5-DEV-Hoervergleich-Limits.zip)

Herkunft/Lizenzen/Reproduktion: [research/feedback-0.5](../research/feedback-0.5/README.md). Prüfsummen aller Pakete: [SHA256SUMS](../downloads/SHA256SUMS-0.5-DEV.txt). Keine offiziellen Releases/Tags. Nach Auslieferung Entwicklungsstopp bis zur praktischen Rückmeldung.
