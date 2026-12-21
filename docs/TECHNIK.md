# Stromvoice v1.1 · Technik

Der folgende Abschnitt beschreibt die erhaltene v1.0-Grundverarbeitung bei BROADCAST AUS. Der neue zuschaltbare Pfad und seine tatsächlichen Gain-/Detektorwege stehen in [BROADCAST.md](BROADCAST.md). Schema6 ergänzt nur den Broadcast-Parameter; die unten erläuterte Profilkalibrierung bleibt Modell7.


Signalweg: Input → kausaler Low Cut → DE-REVERB → CLEAN → Klang-EQ → Natural-De-Esser → DYNAMICS/Makeup → Output. Kein Lookahead, Audiodelay, Oversampling oder Fensterwarten. Analysefenster betreffen ausschließlich die optionale Kalibrierung/Anzeige, nicht den Audioausgang.

## Natural-De-Esser

Zusammengehörige Erkennung und Regelung aus Doppelgänger `v2.7`, Commit `82f1ff6edf990de15d5a17ccb6c170ceffd260f6`, `Source/DoppelgangerDSP.h`. Referenzdokumentation `docs/DEESSER_2.6.md` und `DEESSER_1.4.md`, Parameterdefaults in `Source/PluginProcessor.cpp`. Referenzcheckout unverändert. Keine übrige Doppelgänger-Bearbeitung oder automatische Pegelanpassung eingebunden.

Werkseinstellung untere Bandgrenze 5500 Hz, obere 12000 Hz. Zwei HP-Biquads Q 0,5412/1,3066, oberer LP Q0,7071. Stimmreferenz: zwei LP-Biquads mit denselben Butterworth-Q bei min(3000 Hz, 0,55 × unterer Bandgrenze). Untere Grenze auf 0,40fs, obere auf 0,45fs begrenzt. Kanalenergien werden gemittelt, kein Stereo-Phasenauslöschungsdetektor.

Detektor-Energien Attack1 ms/Release4 ms. Stärke `s=0,8×ENHANCE/100`; relatives Triggerverhältnis `−6s dB`; maximale Tiefe `14s dB`. Fokusgewicht `clamp((Hochband/Gesamtenergie−0,02)/0,08,0,1)`. Absolute Mindest-Hochbandenergie 1e−8 wie in der Referenz; sehr leise Signale können deshalb weniger eingreifen. Gain-Attack0,5 ms, Release15 ms. Shelf bei 0,85×unterer Bandgrenze, auf 0,42fs begrenzt, RBJ-Shelf S1. Koeffizientenrefresh alle16 Samples mit 0,05-dB-Schaltschwelle und Neutral-Snap unter 0,025 dB. Das ist kausale Steuerungsauflösung, kein verzögerter Audiopfad. Die maximale Tiefe begrenzt auch die laufende Gain-Hüllkurve beim Zurückdrehen.

Das aktuelle Post-EQ-Sample wird einmal durch das Shelf geführt. Die alte HF-Stufe und ihr zusätzlicher dynamischer Präsenz-Bell sind entfernt. Das Shelf reduziert während eines Ereignisses ein breiteres Höhenband; es isoliert keine einzelnen Zischfrequenzen. Die Anzeige unterscheidet intern Steuerwert und tatsächlich gemessene Vollsignal-Energiedifferenz vor/nach der Stufe. Die sichtbare Reduktion verwendet Letztere.

`VoiceDeesser.h` ergänzt ausschließlich endliche Werteprüfung und numerische Denormalbereinigung unter1e−30. Werkseinstellung sofort aktiv. LEARN kann eine untere Bandgrenze aus vorhandenen spektralen Kandidaten wählen, ersetzt aber weder Erkennung noch Hüllkurve durch alte Lernschwellen. Die Bandwahl-Heuristik ist keine vollständig kopierte Doppelgänger-Autopilot-Kalibrierung. Alte `deess`-/`deessRatio`-Felder sind nur Zustandsballast für kompatibles Laden.

## DE-REVERB

Keine Änderung an Differenzhüllkurve oder Konsonantenschutz: schnelle Leistungshüllkurve 0,5/16 ms, langsame18/90 ms, fallende Leistungsrelation slow/fast, Totzone0,5 dB/Knie1 dB/Faktor1,5; Gain schließen4 ms/öffnen0,35 ms. Frequenzabhängiger Schutz über den relativen HF-Abfall; breitbandige Gain-Anwendung. Keine Anschlagverstärkung, kein verstecktes Makeup und keine Lernabhängigkeit.

Nur der Regelweg ist neu: `p=percent/100; drive=p×(1,88−0,76p)`. Ableitung bleibt positiv von 1,88 bis 0,36. Zuordnung 0/25/50/75/100 → 0/0,4225/0,75/0,9825/1,12 gegenüber bisher `p`. Obere Grundgrenze 26,88 statt 24 dB; bei maximalem HF-Schutz8,96 statt8 dB. Diese Grenzen verändern keine Erkennungszeiten und können den Eingriff nicht abschalten. Der bestehende 30-ms-Reglersmoother bleibt. Bei0 ist das zusätzliche Audiomodul exakt neutral; Hüllkurven bleiben warm.

## Bewahrte Verarbeitung und Zustand

Low Cut vierter Ordnung Butterworth als zwei Biquads, kausal Minimum Phase, Standard90 Hz, gelernt 85–100 Hz, 24 dB/Oktave. Auch bei ENHANCE 0 aktiv; globaler Bypass vollständig neutral.

CLEAN unverändert: Sprachaktivität vor Sustain, Gain-Detektor dahinter; Hold80 ms, Pausenqualifikation8 ms/Rampe42 ms, Gain-Schließen10 ms/Öffnen0,25 ms, maximale Pausenabsenkung30 dB. Keine neue Stoßsperre. DYNAMICS und statische gelernte Makeup-Knoten bleiben unverändert, Sidechain weiterhin vor Sustain. Keine ständig nachregelnde Normalisierung.

Schema 5/Modell 7, weiterhin 38 Profilfelder. Modelle2–6 werden mit bestehenden Brücken gelesen; Modell 6→7 setzt die alte Detektor-Mittelfrequenz×0,85 (4000–7500 Hz) als neue untere Bandgrenze und markiert eine optionale Neukalibrierung. Ungelernte Profile verwenden5500 Hz. Alle übrigen Felder und Parameter bleiben erhalten. Keine Umdeutung oder Neunummerierung bestehender sieben Hostparameter. Das neue EQ-/De-Essing und die absichtlich stärkere DE-Kurve ändern den Klang, nicht die Automationswerte.

## Transportlatenz und Echtzeit

Jedes Wet-Ausgangssample besteht aus dem aktuellen Eingangssample durch rekursive kausale Filter und aktuellen Gain. Es gibt keinen Audio-FIFO, keinen später zusammengesetzten Wet-Zweig und keinen unverzögerten Dry-Anteil als Latenzmaskierung. Normale frequenzabhängige IIR-Phase bleibt. Gemeldete Zusatzlatenz0. Quellpfadprüfung, aktuelle-Sample-Gleichungen des Sustain-Moduls, Blockinvarianz, kausaler Suffixvergleich und native VST3-Tests ergänzen einander; ein erster Impulsanteil allein wird nicht als Nachweis verwendet. Keine neuen Allokationen, Locks oder externen Abhängigkeiten im Audiopfad.
