# Technik · Stromvoice 0.1 DEV

## Identität und Signalweg

Numerische Version 0.1.0, DEV-Kanal. Produkt-/Bundle-/DAW-Name Stromvoice, Hersteller Stromschlag Audio, Bundle-ID `audio.stromschlag.stromvoice`, Manufacturer-Code `Strm`, Produktcode `Stvo`. Der VST3-Wrapper leitet seine eindeutigen Klassen-IDs aus dieser Identität ab. Kein MIDI, kein Instrument, Mono→Mono oder Stereo→Stereo, float32 und float64.

Signalweg pro aktuellem Sample:

`Input Gain → Hochpass → Voice EQ → frequenzselektiver De-Esser → verknüpfte Expander-/Kompressor-Verstärkung → Output Gain`

Detektoren greifen am Hochpasssignal beziehungsweise am HF-Anteil nach EQ ab. Diese Trennung verhindert, dass Makeup erneut in den Detektor zurückläuft. Beide Stereokanäle teilen Hüllkurven und Gain Reduction; Filterzustände bleiben getrennt. Der Maximalwert beider Kanalbeträge steuert die Dynamik, auch bei gegenphasigem Material. Spektralenergie mittelt Kanalenergien statt gegenphasige Kanäle auszulöschen.

## Tatsächlich 0 Samples Transportlatenz

Der Ausgang für Sample n wird direkt aus Eingang n und vergangenen Filter-/Detektorzuständen berechnet. Kein Lookahead, kein Ringpuffer im Audiosignal, kein Oversampling, keine FFT-Synthese, keine Blockvorhaltung. Die Biquads haben ein von null verschiedenes b0; ein Impuls erscheint im selben Sample. Prozessortests prüfen zusätzlich `getLatencySamples()==0`. Das Plugin setzt die Host-Latenz in Konstruktor und prepareToPlay auf 0.

Die 10-ms-Analysefenster und 25-Sekunden-Statistik liegen ausschließlich im Analysepfad. Sie beeinflussen keine Transportverzögerung. Minimum-Phase-Hochpass und EQ besitzen die üblichen frequenzabhängigen Phasen-/Gruppenlaufeigenschaften; dies bedeutet keine feste zusätzliche Transportlatenz. Interface- und Host-Puffer bleiben außerhalb dieser Aussage.

## Filter und Makro-Zuordnung

- **Low Cut:** Butterworth-Hochpass zweiter Ordnung, unkalibriert 75 Hz, kalibriert 60 oder 75 Hz anhand des tiefen Energieanteils. Validierung akzeptiert konservativ 55–95 Hz. Kein fortwährend wandernder Cutoff. Neue Kalibrierung: 200-ms-Glättung.
- **CLEAN:** weiches Downward-Expanding unter einer festen, kalibrierten Grundschwelle. Eigener Peakdetektor mit 0,2/35 ms (getrennt vom langsameren Kompressordetektor); Knie 8 dB, wirksame Zusatzsteigung 0,65. Maximal `12 × CLEAN/100` dB, kein stummer Gate-Zustand. Öffnen 0,25 ms Zeitkonstante, Schließen 80 ms, Hold 120 ms nach erkanntem Pegel. Sehr leise Silben oberhalb der konservativen Schwelle öffnen, unklare Signale werden eher belassen. Kein KI-Denoising.
- **ENHANCE:** vier Minimum-Phase-Peakfilter: Stimmkörper 320 Hz/Q .85, Präsenz 2,9 kHz/Q .7, Luft 8,2 kHz/Q .65 sowie ein optionaler analysierter Resonanz-Cut/Q 2. Die jeweilige dB-Korrektur wird mit ENHANCE/100 multipliziert. Werk: −0,6/+1/+0,2/0 dB; bei 50 % nur die Hälfte. Kalibrierung begrenzt Körper auf −2,5…+0,4, Präsenz auf −1,5…+1,8, Luft auf −0,8…+0,7 und Resonanz auf −2,5…0 dB. Die Summe ist die echte gezeichnete Kurve; einzelne Maxima sind keine pauschale Gesamtkurven-Grenze. Energiearme Höhen bekommen keinen automatischen Boost.
- **DYNAMICS:** zwei weiche Kompressionsstufen. Langsamer RMS-Zweig: 10-dB-Knie, Reduktionssteigung `0,32 × DYNAMICS/100`, Gain-Glättung 12/160 ms. Schneller Peakzweig: Schwelle 10 dB höher, 6-dB-Knie, Steigung `0,52 × DYNAMICS/100`, 0,8/65 ms. Pegeldetektion folgt dem Programm über getrennte Hüllkurven. Festes, begrenztes Makeup `2 × DYNAMICS/100` dB; keine permanente Lautheitsnormalisierung und keine Nachregelung des Grundthresholds. Ohne Lookahead werden die allerersten Samples einer Spitze nicht vorausschauend begrenzt.
- **De-Esser:** komplementäre Aufteilung `high = highpass1(x)`, `low = x-high`, Ausgang `low + high × gain`. Das vermiedene Subtrahieren eines Hochpasses zweiter Ordnung verhindert Anhebungen um dessen Phasendrehung. Grenzfrequenz Werk 6 kHz, kalibriert 4,8 oder 6,5 kHz. HF-Hüllkurve 2/45 ms, relativer HF-Energieanteil >0,10 und absolute kalibrierte Schwelle müssen zusammen ansprechen. 6-dB-Knie, Steigung .6, maximal `4,5 × ENHANCE/100` dB, Gain-Zeitkonstanten .6/65 ms. Keine dauerhafte Höhenabsenkung.

Zeitangaben sind exponentielle Zeitkonstanten, keine exakten Einschwingzeiten. Dynamische Detektoren und Gain-Hüllkurven verlängern sich in Kombination. Thresholds sind nach der Kalibrierung fix; nur die tatsächlichen Signalhüllkurven reagieren weiter.

## LEARN VOICE

Zehn kausale Bandpässe (Q 1,35) bei 100/180/320/560/1000/1800/3000/4800/6800/9600 Hz analysieren Kanalenergie, zusätzlich RMS und Peak. 2500 vorreservierte 10-ms-Featureframes; keine Rohaufnahme. Histogramm mit 121 Pegelklassen statt Sortieren oder dynamischer Speicherbelegung im Audio-Thread. 10./70./90. Perzentil liefern konservative Schätzungen von Pausen-, Sprach- und oberem Sprachpegel.

Eine Kalibrierung verlangt mindestens 8 Sekunden plausiblen Sprachpegel, 0,7 Sekunden deutlich darunter liegende Pausen, mindestens 8 dB Abstand der Perzentile und Energie in mindestens vier Bändern. Mehr als 0,5 % geclippte Rohsamples werden abgewiesen. Das ist eine Heuristik: Musik oder andere breitbandige Signale können sie unter Umständen passieren; die Engine versteht keine Sprache. Stille, Dauertöne, fehlende Pausen, zu kurze oder abgebrochene Proben werden nicht als neue gültige Stimme gespeichert.

Die Körper-/Präsenz-/Höhenkorrektur folgt begrenzten Bandverhältnissen, keinem starren universellen Zielspektrum. Eine lokale spektrale Überhöhung zwischen benachbarten Bändern kann einen begrenzten Resonanz-Cut erzeugen. Das ersetzt keine hochauflösende Raumresonanzanalyse. Das Minimum verschiedener Pausen und die Quantisierung erlauben nur eine Schätzung des Hintergrundpegels.

Der Grund-Kompressorschwellwert ist P90−5 dB, begrenzt −35…−12 dBFS. Die Expandergrundschwelle ist P10+5 dB, begrenzt −78…−40 dBFS. HF-Pegel und Bandverteilung schätzen De-Esser-Schwelle und Bereich. Alle Ergebnisse werden nochmals auf Wertebereiche und Endlichkeit geprüft. Ein Fehler oder Abbruch lässt die bisherige gültige Kalibrierung unangetastet. Übernahme erfolgt mit 200-ms-Glättung, nicht per Sprung.

Input Gain bei der Analyse wird als Referenz gespeichert. Im Betrieb verschiebt die aktuelle geglättete Differenz alle pegelbezogenen Schwellen gleichsinnig; der Charakter bleibt erhalten. Während der Aufnahme der Statistik bricht eine Änderung des Input-Zielwerts >0,5 dB ab. Nach Gain-Änderungen kurz einschwingen lassen, dann neu lernen. Kein Kalibrierungsparameter wird während normaler Wiedergabe automatisch neu gelernt.

## Echtzeit und Zustandsaustausch

Vorreservierte Filter, Featureframes und SPSC-Anzeigewarteschlange. Verarbeitung enthält keine Containervergrößerung, Allokation, Sperre, Datei-/Netzwerkzugriffe oder Host-Meldungen. Atomare Profilpostfächer benutzen versionierte atomare Einzelwerte; ein Audio-Leseversuch wird bei gleichzeitigem Schreiben ausgelassen statt zu warten. Profilpublikation hat einen einzelnen Audio-Schreiber. Ein Mutex serialisiert nur Nicht-Audio-State-Callbacks. Ein Prozessor-Timer meldet geänderte gültige Kalibrierungen mit 10 Hz als Nichtparameterzustand an den Host, ohne den Audio-Thread zu benachrichtigen oder dort Nachrichten zu senden. Die Anzeige läuft mit 30 Hz im Message-Thread und berechnet die Frequenzkurve dort aus den tatsächlichen gepublishten Koeffizienten. Eine volle Monitorqueue verwirft ausschließlich Anzeigeupdates.

Input-/Output-Gain: 20-ms-, Makros 30-ms-, Bypass 5-ms-Zeitkonstante. Neue Filterkoeffizienten werden alle 32 Samples aus geglätteten Werten gebildet. Separate unterdrückte Denormalzustände; trockene Subnormalwerte bleiben im vollständigen Bypass erhalten. NaN/Inf und numerisch pathologische Werte werden defensiv verworfen, ohne nachfolgende Samples zu vergiften. Das ist kein musikalischer Clipper; reguläre Pegelspitzen über 0 dBFS werden nicht begrenzt.

Hostzustand: JUCE APVTS/XML, Schema 1; sechs eindeutige Parameter-IDs, sämtliche 17 Kalibrierungswerte einschließlich Referenzpegel und Gültigkeit sowie Fensterbreite. Beschädigte, unvollständige, doppelte, unendliche oder außerhalb der Grenzen liegende Zustände werden komplett zurückgewiesen. Laufende Analyse und Anzeigehistorie sind flüchtig; die letzte gültige Kalibrierung bleibt speicherbar. Größe und Kalibrierung sind keine automatisierten Klangparameter.

## Parameter

| ID | Name | Bereich | Werk |
|---|---|---|---|
| sv_input | Input Gain | −24…+24 dB | 0 |
| sv_clean | Clean | 0…100 % | 25 |
| sv_enhance | Enhance | 0…100 % | 50 |
| sv_dynamics | Dynamics | 0…100 % | 40 |
| sv_output | Output Gain | −24…+24 dB | 0 |
| sv_bypass | Bypass | 0/1 | 0 |

Alle IDs haben JUCE-Parameter-Versionshint 1. Analyse starten/abbrechen/zurücksetzen sind Aktionen, keine zusätzliche Host-Automation. Es gibt ein universelles Profil, keine versteckten Expertenseiten.

## Plattform und Grenzen

44,1 und 48 kHz sind primär; Tests umfassen weitere Raten bis 384 kHz, Engine akzeptiert technisch 8…768 kHz. Frequenzen werden unter Nyquist begrenzt; bei niedrigen Raten fehlen naturgemäß obere Sprachbänder, daher ist die Kalibrierung dort eingeschränkt. Keine Aussage über Mikrofonqualität, Rückkopplungssicherheit, absolute Peak-Limits oder perfekte semantische Spracherkennung. Windows x64 VST3 ist primäres Format, Linux dient zusätzlicher Verifikation. Keine Zusatz-Effekte, keine Musikanalyse und kein Stromspacer.

Die endgültige GUI folgt Stromclip v1.0 mit eingebetteter Selawik-Bold-Produktschrift und gemeinsamem ZeroLatencyBadge; Herkunft und Kopierumfang siehe DESIGNREFERENZ.md.
