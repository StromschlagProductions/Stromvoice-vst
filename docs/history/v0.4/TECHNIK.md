# Technik · Stromvoice v0.4 DEV

## Identität und unveränderte Grundlagen

Version 0.4.0, GUI `LIVE SERIES · v0.4 DEV · VST3`. Stromvoice / Stromschlag Audio, Bundle-ID `audio.stromschlag.stromvoice`, Codes `Strm`/`Stvo`, unveränderte VST3-Klassen-IDs und sechs bisherigen Parameter-IDs; `sv_dereverb` als siebter Parameter angehängt. Mono→Mono und Stereo→Stereo, float32/float64. Kein MIDI und kein Instrument.

Signalweg: Input Gain → zwei Butterworth-Low-Cut-SOS → Body-Lowshelf → Mitten-Bell → Präsenz-Bell → Air-Highshelf → Resonanz-Bell → selektiver De-Esser → kausale DE-REVERB-Stufe → verknüpfte Expander-/Kompressorgains und qualifizierter Makeup-Gain → Output Gain. Stereo besitzt getrennte Filterzustände und gemeinsame Steuerung. Bypass liefert nach 5-ms-Überblendung exakt das Original einschließlich Umgehung beider Gains und des Low Cuts.

Kein Lookahead, keine Verzögerungsleitung, keine blockbasierte Hauptsignalpufferung, kein Linear-Phase-EQ: tatsächliche und gemeldete zusätzliche Transportlatenz 0 Samples. Kausale Filter besitzen ihre normale frequenzabhängige Phase/Gruppenlaufzeit. Analysewarteschlange und Lernfenster verzögern ausschließlich die Analyseergebnisse.

Low Cut unverändert aus 0.2: Werk 90 Hz, LEARN 85–100 Hz, Butterworth vierter Ordnung mit Q 0,541196100146197 und 1,306562964876377, zwei kaskadierte Biquads, 24 dB/Oktave. Auch bei ENHANCE 0 aktiv. Keine laufende Grenzfrequenznachführung. Shelf-/Bell-Voicing aus 0.2 bleibt stimmabhängig; keine zusätzliche harmonische Klangstufe. Profilübergänge 250 ms, Gains 20 ms, Makros 30 ms geglättet, Koeffizientenupdate alle 32 Samples.

## DE-REVERB und Projektkompatibilität

Unveränderte R1-Variante ProtectedSustain aus der Untersuchung, in Source/VoiceDereverb.h übernommen; nur diese Variante wird ausgewählt. Breitbandige Verstärkungssteuerung aus schneller/langsamer Hüllkurve, Anlauf-/HF-Schutz und ausschließlich vergangenheitsbasierter Periodizitätskontrolle. Frequenzaufteilung und Historie dienen der Steuerung; der vollständige hörbare Ausgang dieser Stufe bleibt `y[n] = g[n] * x[n]`, maximal 6 dB Absenkung. Keine Audioresynthese oder verzögerter Audiozweig. 30-ms-Reglerglättung verändert den Gain, nicht den Audiotransport. Bei 0 % wird der aktuelle Eingang unverändert übernommen. Globale Bypass-Überblendung umfasst auch diese Stufe.

CLEAN-/Kompressionsdetektoren, De-Esser und LEARN bleiben vor der neuen Stufe beziehungsweise deren Eingriff unverändert; identische Einfügestelle wie im bisherigen R1-Vollkettenexperiment. Die Verstärkungen von CLEAN, DYNAMICS und Output folgen anschließend. Ein Diagnoseflag `Engine::auditionRemoved` schaltet den tatsächlich entfernten Anteil ohne Normalisierung abhörbar; kein Hostparameter. Offline über `RenderSpeech ... METRICS.json PERCENT removed` erreichbar. Bei 0 % ist der Anteil stumm.

State-Schema 4, Kalibriermodell weiterhin 3. Schema1/2 migrieren wie bisher mit RELEARN; Schema3 übernimmt die bisherige Kalibrierung unverändert und ergänzt sv_dereverb=0. Schema4 verlangt alle sieben gültigen Parameter. Alte IDs/Reihenfolge/VersionHints, VST3-CIDs, Bundle-ID und Plugin-Code bleiben unverändert. Tests laden echte v0.3-Statebytes und vergleichen die komplette Verarbeitung bei 0 % mit dem eingefrorenen v0.3-Enginepfad.

Sprachschonung ist heuristisch; das bekannte Risiko einer Mitabsenkung leiser Sprache bleibt experimentell. Keine permanente Normalisierung oder laufende Erweiterung des Lernprofils.

## Gain-Bedienung

`GainControl` ersetzt den ziehbaren IncDec-Slider durch zwei echte Buttons und ein editierbares Zahlenfeld. Die Plus-/Minus-Symbole werden als Vektoren gezeichnet, damit der gemeinsame Button-Font sie auch im kleinsten Layout nicht durch Auslassungspunkte ersetzt. Ein Klick verändert den aktuellen Wert um genau 0,5 dB, auch wenn dieser aus einer feinen direkten Eingabe stammt. Sofortige Auslösung beim Drücken, Wiederholung nach 400 ms, danach 95 ms mit Beschleunigung bis 55 ms. Loslassen beendet die Wiederholung. Zahleneingabe akzeptiert Punkt/Komma, Minus und ein vorangestelltes Plus; Parameterauflösung bleibt 0,01 dB, Bereich −24…+24 dB. Ungültige Eingaben werden verworfen. `ParameterAttachment` verwendet komplette Hostgesten mit unveränderten IDs. Kein zusätzliches Bedienelement, kein neuer Parameter.

## CLEAN und Sprachaktivität

Der alte Expander-Threshold wird nicht pauschal angehoben. Die weiche Grundexpansion bleibt maximal 12 dB; zusätzlich qualifiziert eine eigene kurze RMS-Hüllkurve (1/18 ms) etablierte Pausen. Ihr Lernpegel ist das 75. Perzentil etablierter Pausen plus 4 dB, unter das leise aktive Sprachquantil begrenzt. Ein stärkerer Peak kann sofort öffnen. Erkanntes Signal hält 250 ms offen; erst nach weiteren 180 ms sicherer Ruhe beginnt eine 250-ms-Rampe zur tiefen Pausenabsenkung. Gain-Zeitkonstanten 100 ms beim Schließen und 0,25 ms beim Öffnen, Maximalwert 30×CLEAN^0,8 dB. Bei nicht ausreichend sicherer Pause greift diese zusätzliche Vertiefung nicht.

Damit bleiben Wortenden und kurze Atempausen länger offen, während etablierte Pausen deutlich stärker abgesenkt werden können. Kein Hard Gate, keine Nullsetzung und keine Behauptung, Hintergrundgeräusche gleichzeitig mit Sprache getrennt zu entfernen. Extrem leise Sprache nahe am Geräuschpegel bleibt ein prinzipieller Grenzfall der statistischen Trennung.

## De-Esser: Lernen und Verarbeitung entsprechen einander

Das 25-s-Lernfenster wird im Analyse-Worker durch die final gewählten Low-Cut-/EQ-Koeffizienten bei ENHANCE 100 erneut ausgewertet. Drei Bandpasskandidaten bei 4,8/6/7,5 kHz, Q 0,75, verwenden dieselben HF- und Vollband-Hüllkurven wie die Audio-Engine (1,2/18 ms). Die Frequenzwahl berücksichtigt die hohen HF-Anteile aktiver Abschnitte. Der relative Trigger folgt dem 60. Perzentil×1,8, begrenzt auf 0,10…0,26. Die absolute Schwelle liegt 3 dB unter dem 60. Perzentil der nicht als sibilant qualifizierten aktiven HF-Pegel. Die von ENHANCE erzeugte Anhebung ist somit im Lernsignal enthalten.

Audio detektiert tatsächlich nach dem Klang-EQ. Absolute und relative Kriterien müssen gemeinsam ansprechen. Selektive komplementäre Einpol-Aufteilung mit Crossover 0,95×Detektorfrequenz; Ausgang `x+(highGain−1)×highpass1(x)`. Gain-Attack 0,6 ms, Release 35 ms, HF-Zweig maximal 8×ENHANCE^0,85 dB. Die kürzere Rückkehr und selektivere Aufteilung reduzieren den Eingriff in folgende stimmhafte Laute. Keine permanente pauschale Höhenabsenkung.

DE-ESS zeigt die tatsächlich gemessene Vollband-Energiereduktion vor/nach diesem Eingriff je 10-ms-Fenster, nicht die größere Sollabsenkung des isolierten HF-Zweigs. Peak-Hold etwa 250 ms. Der Offline-Renderer protokolliert beide Größen getrennt: dritte Messgruppe tatsächliche Reduktion, vierte HF-Steuergain; fünfte Gruppe angewendetes Makeup; sechste DE-REVERB-Gainreduktion. EXP und COMP bleiben tatsächliche Gain-Reduktion vor Pegelkompensation.

## DYNAMICS und gelernter Lautheitsausgleich

Zweistufige, kausale Kompression unverändert kräftig: langsame Ratio 1 + 3,5d, schnelle Ratio 1 + 7d, d=DYNAMICS/100. Werk 50 %=2,75:1, 100 %=4,5:1 plus schnellere Spitzenkontrolle bis 8:1. RMS 8/100 ms, Peak 0,25/45 ms nach dem Low Cut. Knie 8/5 dB, Reduktionsgrenzen 24/9 dB. Slow-Threshold RMS 50−5 dB plus (0,5−d)×12 dB, Fast-Threshold Peak 80+1 dB plus (0,5−d)×8 dB. Gain-Attack langsam 8 − 4d ms, schnell 0,35 ms; programmabhängige Release 90…240 beziehungsweise 45…75 ms.

LEARN berechnet nach Replay des finalen Low Cuts vier feste Kompensationsstützstellen für 25/50/75/100 %. Die identische Kompressionskennlinie wird auf den gespeicherten 128-Sample-Detektorframes mit denselben Zeitgesetzen erneut gerechnet. Eine angenäherte K-Gewichtung (Shelf 1682 Hz/+4 dB und Hochpass 38,135 Hz) gewichtet aktive Sprachenergie. Ein begrenzter numerischer Abgleich sucht je Stützstelle den passenden Gain zwischen 0 und 14 dB. 0 % hat 0 dB, Zwischenwerte werden linear interpoliert. Die Werkkurve vor erfolgreichem LEARN bleibt konservativ bei 1/2/3/4 dB; die alte feste gelernte Kompensation bis 5 dB entfällt.

Der Zuschlag wird nur bei ausreichender Sprachaktivität angewendet (weicher Übergang über 6 dB oberhalb des gelernten Aktivitätspegels, 1,5/50-ms-Glättung). Etablierte Pausen erhalten keinen Zuschlag. Das ist eine Aktivitätsqualifizierung einer festen gelernten Kurve, kein laufender Lautheitsregler und keine Nachführung der Kompressorschwellen. Absichtliches Flüstern wird nicht auf den Pegel normaler Sprache normalisiert. Spätere Änderungen von Performance oder Mikrofonabstand können vom 25-s-Lernbeispiel abweichen.

Nach LEARN kompensiert ein Threshold-Offset Änderungen des Input Gains relativ zum gelernten Referenzgain. Ohne gültiges Profil beeinflusst Input Gain die Werksschwellen konventionell. Output Gain bleibt unabhängig. Peaks sind nicht absolut begrenzt: ohne Lookahead können einzelne Transienten trotz Kompression durchgehen und durch Makeup höher ausfallen. Kein Clipper/True-Peak-Limiter im Plugin; getrennte Pegelmessung und CLIP-Anzeige bleiben maßgeblich.

## Analyse, RAM und Echtzeitsicherheit

Audio enthält keine FFT, Sortierung, Containervergrößerung, Sperren, Datei-/Netzwerkzugriffe oder Host-Meldungen. Feste 128-Sample-SPSC-Pakete übertragen Eingang und echte Detektormerkmale. Queue 2048 Pakete (etwa 5,46 s bei 48 kHz). Der Hintergrund-Worker verarbeitet FFT, Statistiken und finales Replay. Für das Replay werden während LEARN höchstens etwa 25 s Eingang im vorbereiteten flüchtigen RAM-Fenster gehalten (Stereo float etwa 9,6 MB bei 48 kHz, skaliert mit Sample-Rate). Keine Audioaufnahme wird in Datei oder Projektzustand gespeichert; der logisch gültige Analyseinhalt wird nach Abschluss/Abbruch verworfen.

Ungeeignetes Signal, Stille, Clipping, fehlende Pausen, Gainänderung, Abbruch oder Queueüberlast ersetzen keine gültige Kalibrierung. Token verhindern die Übernahme veralteter Ergebnisse. Profil- und Telemetrieübergaben sind atomar/begrenzt. Worker startet/stoppt außerhalb des Audio-Callbacks. Ein 10-Hz-Timer meldet geänderten Nichtparameterzustand an den Host.

FFT aus 0.2: Hann/Radix 2, nächste Zweierpotenz ab sr/6 (2048…65536), bei 48 kHz 8192, Hop N/4; 512 logarithmische Punkte 20 Hz…min(20 kHz,Nyquist). Graublau misst Input nach Input Gain/vor Low Cut, dBFS/bin; Gold berechnet den komplexen Frequenzgang der sieben tatsächlichen statischen EQ-/Low-Cut-Koeffizienten einschließlich Bypassmischung. Dynamischer De-Esser und Gain-Reduktion separat. Keine Ergänzung fehlender Quellbandbreite. dB-Skalen EQ −60…+12, Spektrum −108…−12 dBFS/bin.

## Zustand und Design

Unveränderte IDs: `sv_input`, `sv_clean`, `sv_enhance`, `sv_dynamics`, `sv_output`, `sv_bypass`. Gains ±24 dB, Makros 0…100 %, Werk 0/25/50/40/0/aus, zusätzlicher DE-REVERB-Standard 0 %. Schema 4/CALIBRATION.model=3 enthält 34 validierte Felder mit 17 Nachkommastellen, Parameter und Fenstergröße; keine Audiodaten. Neu: Aktivitätspegel, relativer De-Esser-Trigger und vier Makeup-Stützstellen. Schema 1/2 werden validiert; Regler/Fenstergröße übernommen, alte Kalibrierung verworfen, gegebenenfalls RELEARN VOICE. Ungültige/unvollständige Modelle, nicht endliche Werte und doppelte Parameter werden abgewiesen. Reset betrifft nur Kalibrierung.

Original-Logo, Selawik Bold, Lucide-Symbol, Palette und direkt übernommene LIVE SERIES-Dateien bleiben gegenüber Stromclip v1.0 unverändert. Kein Eingriff in veröffentlichte Stromclip-Binärdateien. Skalierung 75–200 % mit Screenfit; kein zusätzliches Expertenmenü.
