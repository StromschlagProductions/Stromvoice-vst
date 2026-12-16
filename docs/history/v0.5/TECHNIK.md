# Stromvoice v0.5 DEV · Technik

## Signalweg und Detektoren

Hauptaudio: **Input → Low Cut → DE-REVERB → CLEAN → Klang-EQ → De-Esser → DYNAMICS mit gelerntem Makeup → Output**. GUI: DE-REVERB, CLEAN, ENHANCE, DYNAMICS. Hostparameter bleiben in ihrer bisherigen Reihenfolge. ENHANCE steuert EQ und De-Esser gemeinsam; die getrennten Diagnosemodi sind ausschließlich im Offline-Renderer verfügbar.

CLEAN detektiert das tatsächliche Signal nach DE-REVERB. Der De-Esser detektiert nach DE-REVERB, jedoch vor CLEAN/EQ: CLEAN soll die absolute Lernschwelle nicht verschieben, eine EQ-Anhebung soll nicht durch einen unpassend hochliegenden hörbaren Eingriff kompensiert werden müssen. Seine Absenkung findet im hörbaren Signal nach dem EQ statt. Der LEARN-Worker spielt den gewählten Low Cut und eine qualifizierte Echo-Inverse erneut ab; ohne Echoqualifikation ist dieser Weg neutral. Bei qualifiziertem Echo wird für die De-Esser-Kalibrierung der volle Raum-Eingriff verwendet. Teilstellungen/0 % können deshalb vom Lernsignal abweichen; absolute und relative Laufzeitkriterien prüfen weiterhin das tatsächliche Eingangssignal der Stufe. Die Prüfung deckt diesen Unterschied ab; keine allgemeine Pegel- oder Raumunabhängigkeit behauptet.

DYNAMICS behält bewusst seinen bisherigen Detektor **nach Low Cut, vor DE-REVERB/CLEAN/EQ**. Ein mit CLEAN abgesenkter Pausenpegel soll keinen erneuten Makeup-Zuschlag auslösen. Kompressor und vier gelernte Makeup-Stützstellen bleiben unverändert. Isoliert sind alte/neue DYNAMICS-Ausgaben samplegenau gleich; bei aktiven vorgelagerten Stufen unterscheiden sich Audiopegel, aber Kompressor- und Makeup-Steuerung bleiben gleich. Die Sollreihenfolge des Hauptaudios ist vollständig umgesetzt; nur diese begründeten Sidechains weichen ab.

## CLEAN

Kein höherer Threshold und keine stärkere maximale Absenkung als v0.4. Separate Post-Raum-Leistungsdetektion 1/6 ms; DYNAMICS behält 1/18 ms. Offenhalten 140 statt250 ms, Pausenqualifizierung15 statt180 ms, Rampe90 statt250 ms, Gain-Schließzeitkonstante25 statt100 ms. Öffnen weiterhin0,25 ms. Weiche Grundexpansion maximal12 dB, etablierte Pausen maximal30×CLEAN^0,8 dB. Keine Nullsetzung, keine Geräuschtrennung während Sprache.

Die Zeitkonstanten addieren sich mit der Signalqualifizierung. Entscheidend ist die gemessene Audioabsenkung, nicht ein interner Sollwert: definierter Burst-/Hintergrundtest bei CLEAN100 erreicht−20 dB nach305 ms und−28 dB nach345 ms; v0.4 benötigt875/1035 ms. Reale Wortenden und Atem-Proxys ergänzen diesen technischen Test. Extrem leise Sprache nahe am Rauschpegel bleibt ein Grenzfall; die kürzere Schließzeit ist kein Transparenzversprechen.

## De-Esser und ENHANCE

Lern-/Laufzeitdetektoren: Bandpass Q3, Kandidaten4,8/6/7,5/8,5 kHz, Leistungsattack0,7 ms / Release6 ms. Relatives Sprachquantil×1,8, begrenzt0,10…0,45; absolute Schwelle aus nicht sibilanter HF-Energie minus6 dB. Beide Kriterien müssen ansprechen. Relativer weicher2-dB-Knick×2,5, maximal9 dB, Makrogewicht√(ENHANCE^0,85). Gain-Attack0,35 ms / Rückkehr15 ms. Hörbarer Eingriff als dynamischer RBJ-Highshelf mit Eckfrequenz0,65×Detektorfrequenz; Koeffizienten alle32 Samples. Der breite Q0,75-Detektor und der zu hohe einpolige Eingriff aus v0.4 werden ersetzt.

Das EQ-Voicing bleibt erhalten. ENHANCE0 umgeht EQ und De-Esser, nicht den Low Cut. Isolierte EQ-/De-Esser-/Kombinationsvergleiche und tatsächliche Ausgangsenergie stehen im Prüfmaterial. Eine größere interne Reduktion wird nicht als Wirksamkeitsnachweis benutzt. Die GUI zeigt gemessene Vollband-Energiereduktion vor/nach der selektiven Stufe, mit250 ms Spitzenhaltezeit; der HF-Gain kann stärker abgesenkt sein. Die goldene Kurve zeigt den tatsächlichen EQ und Low Cut, keine Hall-Inverskurve.

## DE-REVERB: eng begrenzte neue Variante

Die bisherige geschützte Sustain-Absenkung war stark von Sprach-/Periodizitätsschutz und deren langen Offenhaltezeiten begrenzt. Sie konnte kurzen beziehungsweise überlappenden Raum nicht ausreichend von leiser Stimme trennen. Schutz entfernen oder maximale Absenkung erhöhen löst das nicht. Sie ist im Produktionspfad ersetzt; `VoiceDereverb.h` bleibt nur für den eingefrorenen v0.4-Vergleich erhalten.

Die neue Stufe schätzt während LEARN eine **stabile einzelne diskrete Reflexion20–120 ms**:40 unabhängige256-ms-Abschnitte, tatsächlicher vierpoliger Low Cut, Steuerung bei etwa8 kHz, LPC16-Whitening, normalisierte verzögerte Korrelation, Peak-/Prominenz-, Tonalitäts-, Pitchvielfach-, Vorzeichen-, Mehrdeutigkeits- und Stabilitätsprüfung. Mindestens8 übereinstimmende Vorschläge und25 % der geeigneten Fenster; exakte Lag-Verfeinerung bei der Originalsamplerate. Bewegte Verzögerungen und tiefe gehaltene Vokal-Proxys werden verworfen. Ein Score ist eine heuristische Eignungszahl, keine Wahrscheinlichkeit, dass ein Raum korrekt erkannt wurde.

Bei erfolgreicher Qualifikation gilt für die volle stabile Inverse `u[n]=x[n]−a×u[n−D]`, |a|≤0,55. Ausgang bei Regleranteil α: `y[n]=x[n]+α×(u[n]−x[n])`. Beide enthalten das aktuelle Sample; die Historie hält die volle Inverse auch bei0 % warm. Dadurch skaliert der Regler die Korrektur ohne neue Feedbackhistorie. Die gelernte Verzögerung bleibt fest. Koeffizientenwechsel100 ms; geändertes D erst nach Abklingen des bisherigen Koeffizienten. Speicher wird ausschließlich in prepare angelegt.

**Keine Qualifikation → vollständige Neutralität bei allen DE-REVERB-Werten.** Neue Projekte0 %. GUI zeigt LEARN REQUIRED / ECHO LEARNED / NO RELIABLE ECHO. Kein verstecktes Sustain-Gate als Fallback. CLEAN bleibt separat. Bei stabilem31-/65-ms-Einzelecho besteht ein Nutzen auch während zusammenhängender Sprache. Kurze7-ms-Reflexionen, mehrere frühe Reflexionen und diffuser/langer Hall bleiben in den Tests ungelöst. Änderungen am Raum nach LEARN können Kammfilterung oder zusätzliche Echos verursachen: erneut lernen oder0 % verwenden. Keine allgemeine Hallentfernung, keine Gleichwertigkeit mit Accentize oder SPL.

## Null Transportlatenz und Echtzeit

Keine zukünftigen Samples, kein blockweises Warten, keine verzögerte Resynthese, kein verzögerter Wet-Zweig. Der Ring hält **vergangene** inverse Samples als kausale Filterzustände; er ist keine Ausgangsverzögerung. Bei100 % lautet die Übertragungsfunktion `1/(1+a z^-D)`. Ihre Pole liegen innerhalb des Einheitskreises. Bei Teilstellung ist sie `(1+(1−α)a z^-D)/(1+a z^-D)`, ebenfalls ohne Faktor `z^-L` für einen konstanten Transportversatz. Kausale Filterphase und frequenzabhängige Gruppenlaufzeit sind davon zu unterscheiden.

Die Tests prüfen den gesamten analytischen Impulsverlauf und die vollständige Rückgewinnung eines bekannten Direkt-plus-Echo-Signals am selben Sampleindex, einschließlich nativer VST3-Instanz. Nicht nur der erste Impuls und die Hostmeldung. Future-Suffix-Unabhängigkeit, Blockgrößen-/Sampleratengitter und full-chain-Tests ergänzen den Codebeleg. Gemeldet0 Samples. Angegebene Tail-Länge2 s ist eine Ausklingreserve und kein PDC-Versatz.

Keine Datei-/Netzzugriffe, FFT, Locks, Speicherallokationen oder Hintergrundmodell-Abhängigkeiten im Audio-Callback. LEARN-Auswertung ausschließlich im Worker, Audiopfad wartet nicht darauf. Audiotransport bleibt während LEARN unverändert. Offline-CPU-Messung ersetzt keinen Live-Dropout-Test mit dem konkreten Interface/Host.

## Identität, Zustände, Bedienung

Stromvoice / Stromschlag Audio, `Stromvoice.vst3`, Bundle-ID `audio.stromschlag.stromvoice`, Codes Strm/Stvo. CIDs ABCDEF019182FAEB5374726D5374766F und ABCDEF011234ABCD5374726D5374766F unverändert. Sieben Parameter-IDs samt Reihenfolge/VersionHints: sv_input, sv_clean, sv_enhance, sv_dynamics, sv_output, sv_bypass, sv_dereverb. Kein neuer Hostparameter.

State-Schema5, Kalibriermodell4. Die bisherigen34 Profilfelder behalten ihre Indizes; ergänzt werden DeessRelearn, EchoMs, EchoGain, EchoConfidence. Alte Schema3/4-Zustände behalten Regler, Fenstergröße, DYNAMICS-/Makeup-/EQ-/Low-Cut-Kalibrierung. Die alte De-Esser-Kalibrierung wird näherungsweise in die neue Detektorlage übersetzt und mit RELEARN DE-ESS markiert; erst neues LEARN ist maßgeblich. Kein erfundenes altes Echo-Modell. v0.3 ohne DE-Parameter erhält0; v0.4 behält seinen gespeicherten Wert, benötigt für die neue Hallstufe trotzdem LEARN. Alte Schema1/2 behalten das bisherige globale RELEARN-Verhalten. Echte alte Statebytes sind Testfixtures. Neue Schema5-Zustände sind nicht zum Rückladen in ältere Binärversionen bestimmt; Projektkopie vor dem Update.

Input/Output unverändert±0,5 dB pro Klick, Haltewiederholung ab400 ms, editierbares Zahlenfeld0,01-dB-Auflösung/−24…+24 dB. Keine Gain-Ziehbedienung. Low Cut Werk90 Hz, LEARN85–100 Hz, kausaler Minimum-Phase-Butterworth vierter Ordnung, zwei Biquads,24 dB/Oktave; keine wandernde Frequenz. Globale5-ms-Bypass-Überblendung umgeht alle Stufen einschließlich Input/Output und Low Cut; anschließend bytegenaues Original.

Mono/Stereo, float32/64; gemeinsame Stereo-Detektion, getrennte Filterzustände. LIVE-SERIES-Gestaltung, Logo/Font/Farben und75–200-%-Skalierung erhalten. Fußzeile **LIVE SERIES · v0.5 DEV · VST3**. Kein Release/Tag; keine Änderung veröffentlichter Stromclip-Dateien. Nach Auslieferung Entwicklungsstopp bis zur praktischen Rückmeldung.
