# Stromvoice 0.2 DEV – Grundlegende Überarbeitung der musikalischen und sprachlichen Wirksamkeit

## 1. Ergebnis des ersten Praxistests

Stromvoice 0.1 DEV wurde in Studio One Pro 8 anhand einer hochwertigen Studio-Sprecheraufnahme praktisch getestet.

LEARN VOICE wurde erfolgreich durchgeführt.

Ergebnis:

- ENHANCE erzeugt erst bei ungefähr 60–80 % eine geringfügig wahrnehmbare Veränderung.
- DYNAMICS erzeugt keinen überzeugend wahrnehmbaren Kompressionseffekt.
- CLEAN konnte anhand der sauberen Studioaufnahme nicht abschließend beurteilt werden.
- Die gesamte klangliche Bearbeitung erscheint erheblich zu zurückhaltend.
- Das Frequenzdisplay ist auf ungefähr 100 Hz bis 10 kHz beschränkt.

Die klangliche DSP-Wirkung von Stromvoice 0.1 DEV ist ausdrücklich nicht abgenommen.

Repository:
https://github.com/StromschlagProductions/Stromvoice-vst

Arbeitsgrundlage: dev/0.1.

## 2. Bereits identifizierte Ursachen

Eine unabhängige Untersuchung von Source/VoiceEngine.h und docs/TECHNIK.md hat folgende Schwachstellen ergeben:

### ENHANCE

- Die kalibrierten EQ-Korrekturen sind sehr defensiv begrenzt.
- Stimmkörper: −2,5 bis +0,4 dB.
- Präsenz: −1,5 bis +1,8 dB.
- Höhen: −0,8 bis +0,7 dB.
- Resonanzkorrektur: maximal −2,5 dB.
- Bei mittlerem ENHANCE werden diese Werte nochmals entsprechend reduziert.
- Die zugrunde liegende Spektralanalyse arbeitet lediglich mit zehn Frequenzbändern.

Damit bleibt insbesondere bei bereits hochwertigen Sprecheraufnahmen nur wenig wahrnehmbare Klangveredelung übrig.

### DYNAMICS

Die langsame Kompressionsstufe besitzt eine Reduktionssteigung von 0,32 × DYNAMICS/100.

Dies entspricht oberhalb des Knees einer Ratio von ungefähr 1,47:1 bei maximaler Einstellung und nur ungefähr 1,15:1 bei 40 %.

Die zusätzliche schnellere Spitzenkompression besitzt einen nochmals um 10 dB höheren Threshold.

Die Kalibrierung setzt den Grundthreshold auf P90−5 dB, begrenzt auf −35 bis −12 dBFS.

Der Kalibrierungsdetektor entspricht nicht vollständig dem tatsächlich verwendeten Kompressordetektor.

Das Makeup Gain beträgt pauschal maximal 2 dB.

Diese Kombination kann bei normal eingepegelten Sprecheraufnahmen eine erheblich zu geringe Kompressorwirkung verursachen.

Untersuche zusätzlich die tatsächliche Weitergabe sämtlicher Parameter, die Übernahme der Kalibrierung und die Verarbeitung im ausgelieferten VST3-Prozessor.

## 3. Verbindliche neue Wirksamkeitsanforderung

Stromvoice ist nicht ausschließlich ein Reparaturwerkzeug für schlechte Sprachaufnahmen.

Auch eine bereits hochwertige Studioaufnahme soll hörbar veredelt werden können.

Gewünschtes Ergebnis:

- Voller, warmer Stimmkörper.
- Professionelle Sprachpräsenz.
- Gute Durchsetzungskraft gegenüber Musik.
- Klarheit und Sprachverständlichkeit.
- Musikalisch kontrollierte Dynamik.
- Natürlichkeit bei moderaten Einstellungen.

Die Makroregler müssen einen ausreichend großen musikalischen Wirkungsbereich besitzen.

Orientierung:

- 0 %: jeweilige Bearbeitungsstufe deaktiviert.
- 25 %: subtile Bearbeitung.
- 50 %: klar wahrnehmbare, musikalisch sinnvolle Bearbeitung.
- 75 %: deutlich ausgeprägte Bearbeitung.
- 100 %: kräftige, eindeutig hörbare Bearbeitung.

Eine reine Lautstärkeerhöhung darf nicht als Klangverbesserung gewertet werden.

Die Wirkung von ENHANCE und DYNAMICS muss auch nach Lautheitsanpassung nachvollziehbar sein.

CLEAN und De-Esser bleiben bedarfsabhängige Bearbeitungen: Bei sauberem Material beziehungsweise fehlenden Zischlauten müssen sie keine künstliche Wirkung erzwingen.

## 4. ENHANCE grundlegend überarbeiten

Entwickle eine wirksamere intelligente Sprachklangoptimierung.

Berücksichtige insbesondere:

- Stimmkörper und Wärme.
- Natürliches Fundament.
- Reduzierung von Mulm.
- Kontrolle störender Resonanzen.
- Präsenz und Konsonantenverständlichkeit.
- Luftige, angenehme Höhen.
- Individuellen Charakter unterschiedlicher Sprecher.

Ermögliche sowohl sinnvolle Anhebungen als auch Absenkungen.

Untersuche breitbandige EQ-Korrekturen in einem deutlich größeren musikalisch brauchbaren Bereich. Als Ausgangspunkt sind beispielsweise 3–5 dB bei maximalem ENHANCE denkbar.

Die tatsächlichen Grenzen sind anhand geeigneter Sprachbeispiele und objektiver Messungen zu bestimmen.

Verwende geeignete Minimum-Phase-Filter, einschließlich musikalischer Shelf-Charakteristiken.

Keine starre universelle Frequenzkurve, die jeder Stimme aufgezwungen wird.

Die automatische Kalibrierung soll den vorhandenen Stimmcharakter berücksichtigen und erhalten.

Auch ohne Kalibrierung muss ENHANCE eine sinnvolle, wahrnehmbare Grundwirkung besitzen.

Untersuche optional eine dezente harmonische Klangveredelung als internen Bestandteil von ENHANCE.

Falls diese nicht hochwertig und tatsächlich latenzfrei realisierbar ist, verzichte darauf. Keine zusätzliche Klangstufe allein zur Erfüllung einer Funktionsliste.

Prüfe Aliasing und Intermodulation insbesondere bei 44,1 und 48 kHz.

## 5. DYNAMICS – wirksame Sprachkompression

Überarbeite die Kompressorarchitektur hinsichtlich ihrer tatsächlichen klanglichen Wirksamkeit.

Die bisherige äußerst geringe Kompressionsratio ist für die angestrebte professionelle Sprachbearbeitung nicht ausreichend.

Entwickle eine musikalisch abgestimmte Kombination aus:

- Gleichmäßiger Sprachkompression.
- Schnellerer Spitzenkontrolle.
- Programmabhängigem Zeitverhalten.
- Sinnvoller, begrenzter Pegelkompensation.

Als Entwicklungsausgangspunkt sind moderate Ratios bei mittleren Einstellungen und Ratios bis ungefähr 4:1 oder höher bei maximaler Einstellung denkbar.

Die tatsächliche Kennlinie muss anhand realer Sprache abgestimmt werden.

Bei mittlerem DYNAMICS soll bei normaler Sprache eine gut nachvollziehbare Gain Reduction entstehen.

Bei maximalem DYNAMICS soll eine deutlich verdichtete, professionelle Broadcast-artige Stimme erreichbar sein.

Erhalte dennoch Artikulation und beabsichtigte emotionale Dynamik.

Vermeide Pumpen, übermäßig angehobene Atemgeräusche und unnötige Verstärkung des Hintergrundrauschens.

Keine permanente Lautheitsnormalisierung.

## 6. Automatische Pegelkalibrierung verbessern

Der Anwender darf nicht gezwungen sein, das Eingangssignal auf einen bestimmten unbekannten Arbeitspegel zu bringen.

Die LEARN-VOICE-Kalibrierung muss die tatsächlich verwendeten Kompressordetektoren berücksichtigen.

Erfasse insbesondere:

- Detektorpegel nach dem relevanten Low Cut.
- RMS-Hüllkurve.
- Spitzenhüllkurve.
- Relevante Pegelquantile gesprochener Passagen.
- Dynamikumfang.
- Pausenpegel.

Bestimme daraus einen sinnvollen internen Arbeitspegel und wirksame Thresholds.

Überprüfe und erweitere erforderlichenfalls die bisher zu eng begrenzten Schwellenwerte.

Die Wirkung nach erfolgreicher Kalibrierung soll bei unterschiedlich eingepegelten, ansonsten identischen Sprachaufnahmen vergleichbar sein.

Keine permanente Threshold-Nachführung innerhalb einer emotionalen Sprecherperformance.

Überprüfe außerdem das Zusammenspiel von Input Gain und den kalibrierten Detektorschwellen.

Dokumentiere, ob und wie eine Änderung des Input Gains die Kompressorwirkung beeinflusst.

Keine zusätzlichen manuellen Kompressorregler einführen.

## 7. CLEAN und Expander überprüfen

Der erste Praxistest mit sauberer Studiosprache erlaubt noch keine belastbare Bewertung des Expanders.

Untersuche deshalb gezielt:

- Saubere Studiosprache.
- Sprache mit moderatem Hintergrundrauschen.
- Raumgeräusche und Lüftergeräusche.
- Leise Sprache und Flüstern.
- Unterschiedliche Atempausen.
- Wortanfänge und Wortenden.
- Unterschiedlich laute Sprecher.

Die Kalibrierung muss den tatsächlichen Pausenpegel und geeignete Expander-Schwellen nachvollziehbar bestimmen.

Überprüfe die Wirksamkeit über den gesamten CLEAN-Reglerbereich.

Die bisherige maximale Absenkung von 12 dB darf als Ausgangspunkt dienen und bei nachgewiesenem Nutzen sinnvoll angepasst werden.

Kein aggressiver Hard Gate.

Keine abgeschnittenen Silben.

Keine künstlich toten Sprechpausen.

Keine Behauptung einer Rauschunterdrückung gleichzeitig mit der Sprache.

Bei sauberem Material darf der Expander weitgehend unauffällig bleiben.

## 8. De-Esser überprüfen

Die stärkere Präsenz- und Höhenbearbeitung kann eine wirksamere Zischlautkontrolle erforderlich machen.

Überprüfe daher:

- Kalibrierte De-Esser-Schwellen.
- Tatsächlich relevante Zischlautbereiche.
- Relative und absolute Detektorkriterien.
- Maximale frequenzselektive Absenkung.
- Zeitliches Verhalten.
- Zusammenspiel mit ENHANCE und DYNAMICS.

Die Bearbeitung darf weder Lispeln noch einen unnötig dumpfen Klang verursachen.

Ein natürliches S muss erhalten bleiben.

## 9. Automatischen Low Cut erhalten und verbessern

Der vorhandene automatische Low Cut bleibt grundsätzlich Bestandteil des Signalwegs.

Überprüfe die bislang sehr vereinfachte Entscheidung zwischen 60 und 75 Hz.

Nutze die verbesserte Spektralanalyse, um tieffrequente Störungen und tatsächlichen Stimmkörper sinnvoller unterscheiden zu können.

Tiefe Männerstimmen dürfen nicht unnötig ausgedünnt werden.

Keine fortwährend wandernde Grenzfrequenz.

Der Low Cut darf unabhängig von ENHANCE aktiv bleiben.

Der vollständige Bypass muss weiterhin sämtliche Bearbeitungen umgehen.

Keinen pauschalen Lowpass einführen.

## 10. Vollständiges Frequenzdisplay

Die bisherige Anzeige von ungefähr 100 Hz bis 10 kHz ist durch lediglich zehn Analysebänder begrenzt.

Überarbeite diese Darstellung ebenso wie bei Stromfinal:

- Vollwertiger, ausreichend hochauflösender FFT-Spektrumanalysator.
- Vollständige Darstellung von 20 Hz bis 20 kHz, soweit durch die Sample-Rate abgedeckt.
- Logarithmische Frequenzachse.
- Graublaue Eingangsspektralkurve.
- Goldene Darstellung des tatsächlich angewendeten EQ-Frequenzgangs.
- Sichtbare Low-Cut-Charakteristik.
- Verständliche und getrennte dB-Skalierung für Spektrum und EQ-Korrektur.
- Musikalisch sinnvolle zeitliche Glättung.
- Keine hektisch flackernde Darstellung.
- Keine erfundenen Analysewerte.
- Keine künstlich ergänzten fehlenden Frequenzbereiche.

Untersuche außerdem die Nutzung der höher aufgelösten Analyse für LEARN VOICE.

Die FFT darf ausschließlich im Analysepfad arbeiten und keine zusätzliche Transportlatenz verursachen.

Aufwendigere Analyse- und Statistikberechnungen außerhalb des Audio-Threads durchführen.

## 11. LEARN VOICE – tatsächliche Wirksamkeit nachweisen

Die Anzeige CALIBRATED allein ist kein ausreichender Nachweis einer überzeugenden Kalibrierung.

Dokumentiere zu Testzwecken:

- Gemessenen Sprachpegel.
- Gemessenen Pausenpegel.
- Relevante Detektorpegel.
- Ermittelte Kompressorschwellen.
- Expander-Schwellen.
- Low-Cut-Frequenz.
- Tatsächliche EQ-Korrekturen.
- De-Esser-Grundeinstellungen.
- Erzielte Gain Reduction.
- Wirkung der Makroregler.

Die Kalibrierung muss tatsächlich in der Audio-Engine wirksam werden.

Bereits hochwertige Sprachaufnahmen dürfen eine geringere korrigierende Bearbeitung erhalten, müssen aber durch die Makroregler dennoch hörbar veredelt werden können.

Keine zusätzlichen Expertenmenüs für diese Diagnosewerte.

## 12. Bedienoberfläche und Design erhalten

Die bisherige reduzierte Bedienphilosophie bleibt bestehen:

- CLEAN
- ENHANCE
- DYNAMICS
- Input Gain
- Output Gain
- LEARN VOICE
- Vollständiger Bypass

Keine zusätzlichen Drehregler.

Keine separaten EQ-, Kompressor-, Expander- oder De-Esser-Einstellseiten.

Keine Klangprofile.

Behalte die tatsächlichen Aktivitätsanzeigen für Expander, Kompressor und De-Esser bei.

Die Anzeigen müssen auch moderate und kurze Gain-Reduction-Ereignisse gut nachvollziehbar darstellen.

Erhalte sämtliche verbindlichen LIVE SERIES Designstandards einschließlich Selawik Bold, Original-Logo, Produktsymbol, Zero-Latency-Feld, Farbgebung, Lesbarkeit und Skalierbarkeit.

Versionsdarstellung: v0.2 DEV.

## 13. Latenzfreiheit verbindlich erhalten

Unverändert:

- 0 Samples tatsächliche zusätzliche Transportlatenz.
- 0 Samples gemeldete Host-Latenz.
- Kein Lookahead.
- Keine zusätzliche Verzögerungsleitung.
- Keine blockbasierte Verzögerung des Hauptsignals.
- Keine Linear-Phase-Filter.
- Keine versteckte zusätzliche Latenz.

Die bessere Sprachbearbeitung darf nicht durch zusätzliche Latenz erkauft werden.

Die Latenzfreiheit erneut messtechnisch nachweisen.

## 14. Erweiterte Qualitätssicherung

Die bisherigen automatisierten Prüfungen haben die mangelnde klangliche Wirksamkeit nicht ausreichend erfasst.

Ergänze deshalb konkrete Wirksamkeitstests.

Teste CLEAN, ENHANCE und DYNAMICS unabhängig voneinander bei:

- 0 %
- 25 %
- 50 %
- 75 %
- 100 %

Verwende nach Möglichkeit rechtmäßig nutzbare reale Sprecheraufnahmen mit unterschiedlichen Stimmen, Dynamiken und Mikrofoncharakteristiken.

Teste sowohl hochwertige Studioaufnahmen als auch weniger ideales Ausgangsmaterial.

Untersuche insbesondere:

- Tatsächliche Frequenzgangänderungen.
- Kompressionskennlinien.
- Tatsächlich erreichte Gain Reduction.
- Veränderung des Dynamikumfangs.
- Pegelkompensation.
- Sprachverständlichkeit.
- Expanderwirkung in Pausen.
- Erhalt leiser Silben.
- Zischlautkontrolle.
- Verhalten bei unterschiedlich eingepegeltem Eingangsmaterial.
- Lautheitsangepasste Unterschiede zwischen 0 und 100 %.

Ein rein mathematisch nachweisbarer minimaler Unterschied zum Eingangssignal genügt nicht.

Erstelle nach Möglichkeit rechtmäßig weitergebbare Audio-Vergleichsbeispiele:

- Original.
- ENHANCE 50 %.
- ENHANCE 100 %.
- DYNAMICS 50 %.
- DYNAMICS 100 %.
- Sinnvolle Kombination aller Bearbeitungsstufen.

Zusätzlich lautheitsangepasste Vergleichsversionen.

Keine erfundenen subjektiven Hörtests.

Die abschließende klangliche Abnahme erfolgt durch den Auftraggeber anhand tatsächlicher Hörspielsprecheraufnahmen und Live-Mikrofonbetrieb.

Führe sämtliche bisherigen automatisierten DSP-, Prozessor-, GUI-, Sanitizer- und pluginval-Prüfungen erneut aus.

## 15. Erwartetes Ergebnis

Liefere Stromvoice 0.2 DEV mit:

- Grundlegend verbesserter Sprachklangoptimierung.
- Wirksamem ENHANCE.
- Wirksamer, automatisch kalibrierter Sprachkompression.
- Geprüftem Expander.
- Geprüftem De-Esser.
- Verbessertem Low Cut.
- Vollständiger Spektralanalyse.
- Unverändert einfacher Bedienung.
- Windows-x64-VST3-Downloadpaket.
- Vollständigem zugehörigem Quellcodepaket.
- SHA256-Prüfsummen.
- Aktuellen GUI-Screenshots.
- Quantitativen Vorher-Nachher-Messungen.
- Audio-Vergleichsbeispielen, soweit möglich.
- Vollständigem Testprotokoll.

Erhalte die bisherigen Plugin- und Parameter-IDs.

Versioniere geänderte Kalibrierungsdaten und fordere bei Bedarf eine erneute Kalibrierung an.

Keine offizielle Veröffentlichung.

Keine Änderungen an anderen LIVE SERIES Plugins, der Homepage oder dem bestehenden Bundle.

Entwicklungsstopp nach Auslieferung von 0.2 DEV bis zur nächsten praktischen Abnahme.

Das entscheidende Abnahmekriterium ist eine tatsächlich hörbare, musikalisch überzeugende und professionelle Sprachbearbeitung – nicht allein das Bestehen automatisierter technischer Prüfungen.

## Verbindlicher Nachtrag: Low Cut (ersetzt konservative Auslegung in Abschnitt 9)

Werkseinstellung 90 Hz, automatische Kalibrierung 85–100 Hz. Kausaler Minimum-Phase-Butterworth-Hochpass vierter Ordnung, 24 dB/Oktave, zwei kaskadierte Biquads. Unterdrückung von Rumpeln, Trittschall, Tischvibrationen und mechanischen Störungen bei natürlichem Stimmkörper oberhalb des Cuts. Keine permanent wandernde Grenzfrequenz. Auch bei ENHANCE 0 % aktiv; globaler Bypass umgeht ihn vollständig. Tatsächlicher Frequenzgang in Gold im vollständigen Frequenzdisplay. Keine neuen Bedienelemente, unverändert 0 Samples zusätzliche Transportlatenz.

Die alte Auslegung 60–75 Hz / 12 dB/Oktave gilt ausdrücklich nicht mehr. Die GUI-Versionsnummer trägt für die ganze LIVE SERIES immer ein kleines vorangestelltes v. Keine Änderung am veröffentlichten Stromclip-Release oder seinen Binärdateien.
