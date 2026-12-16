# Stromvoice v0.6 DEV · Technik

Hauptsignalweg weiterhin **Input → Low Cut → DE-REVERB → CLEAN → ENHANCE-EQ → De-Esser → DYNAMICS/Makeup → Output**. GUI-Reihenfolge DE-REVERB, CLEAN, ENHANCE, DYNAMICS. DYNAMICS bleibt bewusst am bisherigen Post-Low-Cut-/Pre-Raum-/Pre-CLEAN-/Pre-EQ-Detektor, damit dessen Verhalten und Makeup-Steuerung nicht von vorgeschalteter Absenkung abhängig werden. CLEAN detektiert nach der tatsächlichen Raumstufe. De-Esser detektiert nach Raum, vor CLEAN/EQ; der hörbare Shelf folgt dem EQ.

## ENHANCE und De-Esser

Präsenz-Bell maximal2,2 dB/Q0,9, Air-Shelf maximal2 dB. Body/Mud/Resonanz und stimmabhängige Frequenzwahl bleiben erhalten. Die Begrenzung ist Bestandteil der tatsächlich berechneten Koeffizienten und damit der goldenen Kurve. Keine rein kosmetische Änderung.

Lern-/Laufzeitbandpass Q1,5 mit4,8/6/7,5/8,5-kHz-Kandidaten. Leistungs-Hüllkurven weiterhin0,7/6 ms. Relative Lernschwelle Q60×1,8, begrenzt0,18…0,55. Laufzeit prüft absolute und relative Bedingungen gemeinsam. Absolute HF-Schwelle ist das Minimum aus bisheriger gelernter Nicht-Sibilanz-Schwelle und gemessenem Hintergrund+18 dB, einschließlich Input-Gain-Referenzoffset. Hintergrundwert wird bei Profilwechsel250 ms geglättet. Damit können leise HF-Anteile ansprechen, ohne die maximale Absenkung zu erhöhen. Relativer2-dB-Knick×2,5, maximal9 dB, Makrogewicht√(ENHANCE^0,85), Gain-Attack0,35 ms/Rückkehr15 ms. Hörbarer RBJ-Highshelf bei0,65×gewählter Frequenz; Koeffizienten alle32 Samples. Die Anzeige bleibt die gemessene Vollband-Energiereduktion, nicht bloß der interne HF-Sollwert.

LEARN spielt den gewählten vierpoligen Low Cut und gegebenenfalls die volle qualifizierte Echo-Inverse erneut ab. Bei Teilstellung des Raumreglers kann die Laufzeitzuführung daher vom vollen Lern-Raumeingriff abweichen; diese bereits dokumentierte Einschränkung bleibt. Ohne qualifiziertes Echo sind beide Wege identisch. EQ und CLEAN verändern das Detektorsignal nicht. ENHANCE0 umgeht EQ/De-Esser, nicht den Low Cut.

## Optionale Kalibrierung

Frühprüfung ab12 s, nur im Worker. Mindestens4 s aktive Daten, je Halbfenster mindestens1,5 s, mindestens0,7 s Pausen, geeignete Spektralbelegung und ausreichender Sprach-/Hintergrundabstand. Beide Datenhälften müssen bei aktivem Medianpegel innerhalb1 dB, Peakquantil innerhalb2 dB, Hintergrundquantil innerhalb6 dB und Bass-/Höhenneigung innerhalb4 dB übereinstimmen. Zwei aufeinanderfolgende Prüfungen im2-s-Abstand müssen bestehen. Danach wird der komplette Kandidat nochmals validiert. Höchstens25 s mit den bisherigen vollständigen Qualitätsprüfungen. Kein Warten oder Auswerten im Audioausgang.

Die Grenzen sind statistische Heuristiken, keine semantische Spracherkennung und keine Garantie, jede kurze Aufnahme zu akzeptieren. Normales Sprechen und natürliche Pausen genügen; keine besonderen Lautübungen vorgesehen. Nicht ausreichende Daten führen zu bestehender klarer Statusmeldung und behalten ein vorher gültiges Profil. Werkseinstellungen funktionieren ohne LEARN. Interner Renderer-Modus learn-full hält für Regressionen das ursprüngliche25-s-Fenster fest; kein neuer Hostparameter.

Zustandsschema5, Kalibriermodell5, unverändert38 interne Profilfelder. Originale Indizes, sieben Parameter-IDs, Reihenfolge und VersionHints bleiben erhalten. Alte Modell4-Profile behalten sämtliche Werte außer De-Esser-Ratio/Übergangsmarker. Ratio wird konservativ×1,35 auf0,18…0,55 überführt; Anzeige LEARN OPTIONAL. Kein Verlust vorhandener DYNAMICS-/Makeup-/CLEAN-/Low-Cut-/EQ-/Echokalibrierung. Ältere Schema3/4-Migration zunächst wie zuvor, anschließend diese Brücke. Schema1/2 behalten das bisherige globale RELEARN-Verhalten. Neue Modell5-Zustände sind nicht für ältere Binärversionen vorgesehen.

## CLEAN, DYNAMICS, Raumstufe und Null-Latenz

CLEAN unverändert aus v0.5: separater Post-Raum-Detektor1/6 ms, Hold140 ms, Pausenqualifizierung15 ms, Rampe90 ms, Schließkonstante25 ms, Öffnen0,25 ms, maximal30×(CLEAN/100)^0,8 dB in etablierten Pausen. Keine erhöhte Erkennungsschwelle, kein Hard Gate, keine Rauschtrennung während Sprache. Atemausklänge können bei hohem CLEAN mit abgesenkt werden; vorher dokumentierte Grenzen bleiben.

DYNAMICS- und Makeup-Code unverändert. Gleiches importiertes Profil ergibt dieselbe DYNAMICS-Verarbeitung wie v0.5. Ein bewusst neues, früher abgeschlossenes LEARN kann statistisch etwas andere Stützstellen erzeugen; das ist weder ständig nachregelnde Normalisierung noch eine garantierte perfekte Lautheitskonstanz. Vier gelernte Stützstellen bleiben fest und begrenzt. Kein Lookahead-Limiter, keine absolute Peakbegrenzung.

DE-REVERB behält ausschließlich den engen v0.5-Ansatz einer qualifizierten stabilen20–120-ms-Einzelreflexion. Kein Modell bedeutet kein Eingriff, auch bei100 %. Kurzer/diffuser Raumhall bleibt ungelöst. Neu untersuchte Sustain-/Mehrband-/NLMS-Prototypen sind nicht in den Produktpfad übernommen. UI/Tooltip sagen dies ausdrücklich. Alte gespeicherte DE-Werte und IDs bleiben erhalten.

Aktive Echo-Inverse `u[n]=x[n]−a×u[n−D]`, |a|≤0,55; Reglerausgang `x[n]+α×(u[n]−x[n])`. Beide enthalten das aktuelle Sample. Der Ring hält vergangene Filterzustände und verzögert nicht den Ausgang. Kein Lookahead, kein FFT-/Fensterwarten oder verzögerter Wet-Zweig. Vollständige analytische Impulsantwort, gleiche Sampleindizes bei Direkt-plus-Echo-Rückgewinnung und Future-Suffix-/Blockgrößentests belegen0 Samples tatsächlichen Transport. Gemeldet0; Tail-Länge2 s ist keine PDC-Verzögerung. Normale frequenzabhängige Filterphase bleibt davon getrennt.

Kein Datei-/Netzzugriff, FFT, Lock oder Heap-Allocation im Audio-Callback. LEARN/Fenster/LPC/Statistik ausschließlich im Worker. Mono/Stereo, float32/64. Globaler5-ms-Bypass umgeht sämtliche Stufen und beide Gains; danach samplegenaues Original. Low Cut Werk90 Hz, gelernt85–100 Hz, kausaler Minimum-Phase-Butterworth vierter Ordnung, zwei Biquads,24 dB/Oktave; keine wandernde Grenzfrequenz.

Identität weiterhin Stromvoice / Stromschlag Audio, Stromvoice.vst3, audio.stromschlag.stromvoice, Strm/Stvo. CIDs ABCDEF019182FAEB5374726D5374766F und ABCDEF011234ABCD5374726D5374766F. IDs: sv_input,sv_clean,sv_enhance,sv_dynamics,sv_output,sv_bypass,sv_dereverb. Gain-Bedienung±0,5 dB/Klick mit Wiederholung und direkter Zahleneingabe, LIVE-SERIES-Skalierung75–200 %, Fußzeile v0.6 DEV. Keine Änderung veröffentlichter Stromclip-Dateien. Kein offizielles Release; Entwicklungsstopp bis zur praktischen Rückmeldung.
