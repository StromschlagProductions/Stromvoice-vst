# Installation · Stromvoice v0.4 DEV

## Windows x64 / Studio One Pro 8

1. Windows-x64-VST3-ZIP entpacken. Den vollständigen Ordner **Stromvoice.vst3** kopieren, einschließlich `Contents` und aller Unterordner.
2. Ziel: `C:\Program Files\Common Files\VST3\Stromvoice.vst3`. Das Kopieren kann Administratorrechte benötigen. Alternativ einen eigenen VST3-Suchpfad verwenden, sofern der Host das unterstützt.
3. Studio One neu starten oder Plugins neu scannen. Effekt **Stromvoice** von **Stromschlag Audio** auf den Sprachkanal laden.
4. Zunächst Input und Output auf 0 dB lassen. CLEAN 25 %, ENHANCE 50 %, DYNAMICS 40 %, DE-REVERB 0 % sind die universellen Werkseinstellungen.
5. Mikrofonvorverstärker so einstellen, dass laute Sprechstellen nicht am Audiointerface übersteuern. LEARN VOICE starten und 25 Sekunden natürlich sprechen: lautere und leisere Stellen sowie kurze Sprechpausen. CALIBRATED bestätigt die Übernahme.
6. Output so einstellen, dass der nachfolgende Signalweg nicht übersteuert. CLIP warnt bei Sample-Peaks ab 0 dBFS und bleibt etwa drei Sekunden sichtbar. Bei Bedarf Stromclip separat nachschalten.

Das ZIP enthält keine Installationssoftware und schreibt keine Registrierungseinträge. Zum Entfernen DAW schließen und den Ordner Stromvoice.vst3 löschen. Eine ältere DEV-Fassung desselben Plugins vorher sichern und ersetzen, nicht parallel unter anderem Dateinamen installieren. Plugin-ID und Parameternamen bleiben bei diesem Produkt eindeutig.

## Update des bestehenden Stromvoice

DAW schließen und den bisherigen Ordner Stromvoice.vst3 außerhalb des VST3-Suchpfads sichern. Anschließend den ganzen Ordner durch die neue Stromvoice.vst3 ersetzen. Produktname, Bundle-ID, beide VST3-Klassen-IDs und bisherige Parameter bleiben gleich: vorhandene Stromvoice-Instanzen sollen die neue Fassung laden. Die tatsächliche Projektprüfung in Studio One bleibt Teil der praktischen Abnahme. Das separate LAB muss nicht installiert werden; es besitzt andere Kennungen und wird durch dieses Update nicht automatisch ersetzt.

Zum Testen eine Projektkopie behalten: neu gespeicherte v0.4-Zustände haben Schema4 und können von älteren Stromvoice-Versionen nicht eingelesen werden.

v0.3-Zustände werden mit unveränderter Kalibrierung und DE-REVERB 0 % geladen, auch wenn vorher in derselben neuen Instanz ein anderer Wert eingestellt war. In dieser Stellung bleibt die Verarbeitung bytegenau wie bisher. Aus v0.1/0.2 gilt weiterhin RELEARN.

## Bedienung

- **CLEAN:** weiche Absenkung bis 30 dB in etablierten Pausen mit Schutzzeit für leise Ausklänge. 0 % deaktiviert den Expander. Bei unklarer Sprachaktivität arbeitet er zurückhaltend.
- **ENHANCE:** Stärke des stimmabhängigen Shelf-/Bell-EQs und des De-Essers. 0 % deaktiviert beide; der kausale Low Cut bleibt aktiv.
- **DYNAMICS:** Sprachkompression und aus LEARN berechneter, begrenzter Lautheitsausgleich. 0 % deaktiviert beides. Absichtliches Flüstern wird nicht auf laute Sprache normalisiert.
- **DE-REVERB:** experimentelle kausale Raum-/Sustain-Absenkung, Standard und Doppelklick 0 %. Mit 25–50 % beginnen. Leise Silben und Wortenden können mit abgesenkt werden; bei zusammenhängender Sprache und frühen Reflexionen begrenzte Wirkung. CLEAN bleibt separat. Keine garantierte Hallentfernung.
- **INPUT / OUTPUT:** Minus/Plus: genau 0,5 dB pro Klick. Gedrückthalten wiederholt nach 400 ms. Zahlenfeld anklicken, Wert eintippen und Enter; Punkt oder Komma, bis 0,01 dB Präzision, Bereich −24…+24 dB. Zum Zurücksetzen 0 eingeben. Keine Gain-Ziehbedienung. Doppelklick auf einen Klangregler setzt dessen Werkseinstellung.
- **LEARN VOICE:** 25 Sekunden Analyse. Speichern/Projekt-Recall enthält die gültige Kalibrierung, keine Sprachaufnahme.
- **CANCEL:** Analyse abbrechen, bisherige Kalibrierung bleibt gültig.
- **RESET:** nur Kalibrierung zurücksetzen; Klangregler und Gains bleiben unverändert.
- **BYPASS:** vollständiges Originalsignal einschließlich Umgehung beider Gains und Low Cut. Der Übergang wird geglättet. Der feste gelernte DYNAMICS-Ausgleich ist keine laufende Vergleichslautheit; Input-/Output-Pegel vor dem Vergleich bewusst einstellen.
- Sichtbarer Griff rechts unten: proportional 75–200 %. Fenstergröße wird im Projektzustand gespeichert und auf die verfügbare Bildschirmfläche begrenzt.

Gold zeigt die tatsächliche EQ-/Low-Cut-Kurve (linke dB-Skala), Graublau das gemessene Eingangs-FFT-Spektrum (rechte dBFS-Skala). EXP, COMP und DE-ESS zeigen tatsächlich angewendete Reduktionen in dB mit etwa 250 ms Spitzenhaltezeit. Input und Output zeigen Sample-Peaks in dBFS.

DE-ESS zeigt die gemessene Vollband-Energiereduktion des selektiven Eingriffs. Der interne HF-Zweig kann stärker abgesenkt werden. COMP zeigt Kompression vor Makeup. Der gelernte DYNAMICS-Ausgleich bleibt nach LEARN fest; eine spätere stark veränderte Performance wird nicht automatisch nachnormalisiert. Etablierte Pausen erhalten keinen Makeup-Zuschlag.

Der Host muss den Sprachkanal während LEARN VOICE mit Audiosamples versorgen; bei Live-Eingang das Eingangsmonitoring einschalten. Die 25 Sekunden beziehen sich auf verarbeitete Audiozeit.

Der Low Cut ist immer aktiv: Werk 90 Hz, nach LEARN 85–100 Hz, vierte Ordnung / 24 dB pro Oktave. Nur der vollständige Bypass umgeht ihn. Nach erfolgreichem LEARN gleicht ein interner Threshold-Offset spätere Input-Gain-Änderungen aus; ohne Kalibrierung beeinflusst Input Gain die Kompression unmittelbar. Keine permanente Threshold-Nachführung.

## Analysehinweise

READY ist sofort verwendbar. RELEARN VOICE nach einem alten 0.1/0.2-Projekt verlangt eine neue Kalibrierung; dessen Reglerwerte bleiben erhalten. ANALYSIS OVERLOAD verlangt einen neuen Durchlauf bei geringerer Systemlast. Bei INSUFFICIENT SIGNAL länger/deutlicher sprechen; bei NEED SPEECH PAUSES kurze natürliche Pausen einfügen. INPUT CLIPPED erfordert eine niedrigere Mikrofonvorverstärkung. INPUT GAIN CHANGED verlangt einen neuen Durchlauf mit festem Input Gain. UNSUITABLE SIGNAL kann bei Ton-/Musikmaterial erscheinen. CANCELLED bestätigt den Abbruch. Fehlversuche ersetzen keine gültige Kalibrierung.

Die Erkennung ist eine statistische Heuristik, keine semantische Spracherkennung. Hintergrundgeräusche gleichzeitig mit Sprache werden nicht separat entfernt. Die natürliche Wirkung der DEV-Fassung ist anhand des eigenen Mikrofons, Raums und Sprechstils abzunehmen.

## Grenzen und Abnahme

Kein Hard Clipper und kein Lookahead-Limiter: Ausgangsspitzen sind nicht absolut begrenzt. Keine True-Peak-Garantie. Keine Rückkopplungssicherheit; erhöhte Verstärkung bei Live-Beschallung mit Mikrofon-/Lautsprecheraufstellung und verfügbarem Gain-before-feedback berücksichtigen.

0 Samples bedeutet zusätzliche Plugin-Transportlatenz, nicht die Gesamtlatenz aus Audiointerface, Treiber und Host. Kausale Filter besitzen frequenzabhängige Phase und Gruppenlaufzeit. Studio-One- und manuelle Hörabnahme durch den Auftraggeber stehen aus; automatisierte Prüfungen ersetzen sie nicht.
