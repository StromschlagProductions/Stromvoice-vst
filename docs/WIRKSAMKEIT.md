# Stromvoice v0.6 DEV · Messung und Grenzen

**Technische Hörabnahmefassung, keine klangliche Freigabe.** Präsenz-/Air-Anhebung reduziert, De-Esser-Frequenzabdeckung und leise Ansprechbedingung überarbeitet. Sofortbearbeitung mit Werkseinstellungen. Optionale Kalibrierung kann bei stabilen Daten früher enden. CLEAN-Zeitsteuerung und DYNAMICS-Code erhalten. **Kurzer/diffuser Raumhall bleibt ungelöst.**

Persönliche Aufnahme, Transkription, Profile und abgeleitete Vergleiche bleiben ausschließlich lokal im privaten Arbeitsbereich. Dieses öffentliche Dokument enthält keine privaten Audiodateien oder fallbezogenen Messdaten. Der vollständige private Reproduktions-/Windows-DLL-Vergleich samt konkreten Pegeln/Profilen und Vorher-/Nachher-Dateien ist separat lokal dokumentiert. Die unveränderte ausgelieferte v0.5-Windows-DLL wurde in einem lokalen Wine/Win64-Offline-Host geprüft; dies ist keine Untersuchung der tatsächlichen Studio-One-Installation des Auftraggebers. Eine abweichende Installation/Kalibrierung wurde nicht als Anwenderfehler vorausgesetzt.

## De-Esser und EQ mit weiteren realen Stimmen

Vier öffentliche LibriTTS-Stimmen, ursprünglich24 kHz, Verarbeitung48 kHz. Je fünf andere Äußerungen für Training, eine anhand des Original-HF-Inhalts ausgewählte eigene Äußerung für Prüfung. Kurzes Trainingsmaterial wird bei Bedarf ausschließlich im Training wiederholt; Prüfäußerung bleibt verschieden. Keine acht unabhängigen Stimmen aus dem gleichen LibriSpeech/LibriTTS-Sprecherbestand behauptet. Keine neue Originalbandbreite durch Upsampling.

Mit ENHANCE100 beträgt die Änderung der4–11,5-kHz-Energie in unabhängig spektral bestimmten aktiven HF-Kandidaten gegenüber ENHANCE0:

| Stimme | v0.5 Kombination | v0.6 Kombination |
|---|---:|---:|
|6930|−2,00 dB|−2,35 dB|
|1320|−3,73 dB|−5,84 dB|
|260|−4,22 dB|−5,01 dB|
|5639|−3,85 dB|−5,24 dB|

Die isolierte De-Esser-Stufe verändert in diesem Test die Vollbandenergie der als stimmhaft gewählten Frames im Mittel um weniger als0,001 dB. **Keine manuelle S-/F-/Sch-Annotation und kein Beweis lokaler Lispelfreiheit.** Ergebnisse aller0/25/50/75/100-Stellungen und EQ-/De-Esser-/Kombinationsmodi mit Dateihashes in [deess-24k.json](validation/0.6/deess-24k.json). Der16-kHz-LibriSpeech-Test ergänzt vier reale Stimmen, drei Eingangspegel und fünf Reglerstellungen: [practical-results.json](validation/0.6/practical-results.json).

Die Verbesserung wird am vollständigen Ausgang gemessen, nicht allein an internen Reduktionsanzeigen. Die Anhebung um2,7–2,8 kHz ist deutlich moderater; bei einem separaten technischen2,8-kHz-Ton beträgt der native ENHANCE100-Gain etwa2,10 statt3,93 dB. Die EQ-Kurve zeigt die tatsächlichen begrenzten Koeffizienten. Keine neue harmonische Klangstufe. Subjektiver Klanggeschmack, angenehme Entschärfung und dauerhafte Dumpfheit sind noch zu hören.

## Kalibrierung und DYNAMICS

Die finale Frühprüfung verlangt wiederholt stabile Daten, keine speziellen Laute. Im normalen LibriSpeech-Material enden zwei Kalibrierungen nach18 s, zwei nach25 s. Nicht jede kurze oder wechselhafte Aufnahme wird vorzeitig akzeptiert. Werkseinstellungen sind sofort nutzbar; Kalibrierung ist optional.

DYNAMICS- und Makeup-Code bleiben unverändert. Eingefrorene komplette v0.5-Engine und echte synthetische v0.5-Zustandsbytes sichern gleiche Verarbeitung bei gleichen Profilen/Parametern ab. Die alten Kompressor-/Makeup-/CLEAN-/Low-Cut-/EQ-/Echofelder bleiben bei Migration erhalten. Nur die De-Esser-Brücke ändert Ratio/Marker.

Ein zusätzliches, zeitlich vom Training getrenntes Sprachstück ab27 s prüft den Einfluss kürzerer Kalibrierung auf DYNAMICS100. Änderung der aktiven Sprachlautheit gegenüber DYNAMICS0, nicht Sample-Peak:

| Stimme | v0.5,25 s Training | v0.6,optionales Training |
|---|---:|---:|
|6930|−0,712 dB|−0,691 dB;18 s|
|1320|−4,473 dB|−4,552 dB;18 s|
|260|−0,669 dB|−0,669 dB;25 s|
|5639|+2,324 dB|+2,324 dB;25 s|

Die kleine zusätzliche Abweichung bleibt in diesem Test unter0,08 dB. Die bereits großen Restabweichungen einzelner **unbekannter späterer Äußerungen** zeigen zugleich die Grenze statischer Kalibrierung; keine perfekte Lautheitskonstanz behauptet. [Alle Stellungen](validation/0.6/early-dynamics.json). Im umfassenderen bekannten Sprach-/Pegeltest bleiben die vorhandenen begrenzten Ausgleichsprüfungen erfüllt. Pausen-Makeup bleibt sprachaktivitätsqualifiziert, keine laufende Normalisierung.

CLEAN-Zeitsteuerung aus v0.5 bleibt unverändert: schnellerer tatsächlicher Ausgangsverlauf im damaligen Burst-/Hintergrundtest305/345 ms bis−20/−28 dB bei100 %. Die aktuelle verrauschte Sprachmatrix prüft wieder alle Stellungen, leiser werdende reale Enden und ausdrücklich synthetische Atem-Proxys. Hoher CLEAN kann deren Ausklang mit absenken; vorher dokumentierte Grenzen werden nicht als gelöst ausgegeben.

## De-Reverb-Untersuchung: kein Einbau unzureichender Prototypen

Isoliert verglichen wurden pegelunabhängig gesteuerte breitbandige und komplementär aufgeteilte dreibandige Sustain-/Abklingbearbeitung sowie kausale verzögerte Zeitbereichs-NLMS-Vorhersage, jeweils ohne zukünftige Samples oder verzögerten Audioausgang. Material: vier bekannte reale Stimmen mit trockenen Referenzen und getrennten frühen/kleinen/diffusen/langen Raumantworten, zusätzlich private Originalaufnahme. Forschungscode wird nicht vom Plugin aufgerufen.

Sustain reduziert in manchen Fällen die Fahnen um mehrere dB, verbessert den gesamten bekannten Rekonstruktionsfehler aber nur ungefähr0,02–0,11 dB und verändert dabei teilweise leise Enden. Mehrband bringt keinen belegten ausreichenden Zusatznutzen. Bei trockenen Nullabschnitten ist ein sehr großer relativer dB-Wert wegen des nahezu null großen Nenners kein hörbarer Hallbefund; Daten nicht so interpretieren. [Sustain-Matrix](validation/0.6/sustain-rejected.json).

Ungeschützte NLMS-Vorhersage senkt bekannte Raumfehler teils um1–3 dB, verändert aber auch trockene Stimme erheblich: Rekonstruktionsfehler bei trockenem Material teilweise nur etwa−7 dB relativ zur Referenz, leise Enden bis rund3,4 dB mit abgesenkt. Die einfache Schutzvariante reduziert diesen Schaden, bietet dann uneinheitlichen Nutzen und bleibt bei einer trockenen Stimme deutlich verändert. [Vorhersage-Matrix](validation/0.6/prediction-rejected.json). Damit fehlt ein ausreichend sprachschonender Einbaunachweis; keine Erfolgsmeldung allein wegen günstiger synthetischer Räume.

**Keine dieser Varianten wird als gelungener De-Reverb ausgeliefert.** Die vorhandene v0.5-Einzelecho-Stufe bleibt eng begrenzt und bei fehlendem Modell vollständig neutral. INACTIVE: NO MODEL ist kein Nachweis eines hallfreien Raums und keine Erfolgsmeldung. Weiteres Anlernen allein behebt unpassenden Kurzraumhall nicht. Die konkrete Kurzraum-Anforderung bleibt offen.

## Pegel, Latenz, Echtzeit und Abnahme

Sprachlautheit, Gesamt-LUFS, Sample-Peaks und4×-resampelte Peakschätzungen werden getrennt ausgewertet. Float-Peaks können über0 dBFS liegen; keine interne Float-Übersteuerung daraus allein bewiesen, aber nachfolgender Ausgangsweg braucht Headroom. Kein Limiter oder garantierter True-Peak-Schutz. PCM-Hördateien erhalten offline gemeinsame Reserve, keine versteckte Plugin-Normalisierung.

0 Samples tatsächliche und gemeldete zusätzliche Transportlatenz: vollständige analytische Impulsantwort, samplegenaue Direkt-plus-Echo-Rückgewinnung, native VST3-Tests, Future-Suffix-Unabhängigkeit und unterschiedliche Raten/Blöcke. Keine verzögerte Wet-Verarbeitung oder Dry-Kaschierung. Normale frequenzabhängige Filterphase separat. [Testprotokoll](TESTPROTOKOLL.md).

CPU:40 Stereo-Fälle mit qualifiziertem Echoprofil und allen übrigen Makros100. Blöcke≥64 benötigen im geteilten Cloud-Test durchschnittlich rund3,47 % Kernzeit pro Audiosekunde; höchster Fallmittelwert9,50 %, ungünstigster gemessener Callback3,39 ms. Einzelne überschreiten das nominelle kleine Blockbudget. [Ungekürzte CSV](validation/0.6/cpu.csv). Keine garantierte Geräte-/Treiber-/Studio-One-Dropout-Freiheit.

**Tatsächliches Abhören konnte in dieser Sitzung nicht durchgeführt werden, weil direkte Audiowahrnehmung technisch nicht verfügbar ist.** Lokale automatische Transkription ist keine gehörte Annotation. Es wird keine Natürlichkeits-, Lispel-, Pump- oder konkrete Klangfreigabe behauptet. Technische Messung, direktes Hören und praktische Anwenderabnahme bleiben getrennt. Persönliche Details und Hördateien ausschließlich privat lokal. DEV ohne offizielles Release/Tag; danach Entwicklungsstopp bis zur praktischen Rückmeldung.
