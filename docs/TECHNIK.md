# Technik · Stromvoice v0.2 DEV

## Identität und Signalweg

Numerische Version 0.2.0; Anzeige `LIVE SERIES · v0.2 DEV · VST3`. Name Stromvoice, Hersteller Stromschlag Audio, Bundle-ID `audio.stromschlag.stromvoice`, Codes `Strm`/`Stvo`. VST3-Klassen-IDs und alle sechs Parameter-IDs bleiben erhalten. Mono→Mono und Stereo→Stereo, float32/float64, kein MIDI.

Signalweg: Input Gain → Butterworth-Low-Cut (zwei SOS) → Body-Lowshelf → untere Mitten → Präsenz-Bell → Air-Highshelf → optionale Resonanzabsenkung → selektiver De-Esser → verknüpfte Expander-/Kompressorgains → Output Gain. Stereo verwendet gemeinsame Detektoren und Gains, getrennte Filterzustände. Bypass führt das exakte Eingangssignal einschließlich Umgehung beider Gains und des Low Cuts; 5-ms-Überblendung verhindert Schaltknackser. Kein Ausgangsclipper, kein True-Peak-Limiter.

Die Detektoren werden nach dem tatsächlichen Low Cut, vor Klang-EQ gespeist. Kalibrierung erhält dieselben Hüllkurven, die die eigentliche Dynamiksteuerung verwendet. Hauptsignal ohne Warteschlange, Lookahead oder Verzögerungsleitung; tatsächliche und gemeldete zusätzliche Transportlatenz 0 Samples. Minimum-Phase-Filter besitzen ihre normale frequenzabhängige Phase/Gruppenlaufzeit.

## Low Cut und ENHANCE

Low Cut: kausaler Minimum-Phase-Butterworth vierter Ordnung, zwei Biquads mit Q=0,541196100146197 und 1,306562964876377. Werk 90 Hz; LEARN entscheidet innerhalb 85–100 Hz anhand tiefer Stimmenergie und robuster Rumpelstatistik. −3,0103 dB an fc, asymptotisch 24 dB/Oktave. Keine laufende Grenzfrequenznachführung während der Performance; Änderung nur durch neuen Profilzustand mit 250-ms-Glättung. Auch bei ENHANCE 0 % aktiv. Ersetzt ausdrücklich 60–75 Hz/12 dB/Oktave aus 0.1.

ENHANCE skaliert stimmabhängige Korrekturen musikalisch nichtlinear. Lowshelf-Körper bis etwa −2…+4,8 dB, Mitten je nach vorhandener Balance etwa −4,5…+1,8 dB, Präsenz +2,8…+5 dB, Air +1…+4,5 dB bei vorhandener Energie. Optional erkannte lokale Resonanz bis −4,5 dB. Frequenzen werden ebenfalls stimmabhängig gewählt: Körper 170/260 Hz, Mitten 350–750 Hz, Präsenz 2,7/3,2 kHz, Air 6,5/8 kHz. Keine identische feste Lernkurve für jede Stimme. Die Werkseinstellung besitzt auch ohne LEARN kräftige Grundwirkung. Bei 0 % sind EQ und De-Esser deaktiviert.

Kein zusätzlicher harmonischer Erzeuger: Die Qualitäts-/Latenzanforderung rechtfertigt keine weitere nichtlineare Klangstufe. Shelves und Bells sind eigenständig implementierte RBJ-Biquads. Spektrale Zweitontests bei 44,1/48 kHz erfassen verbleibende Modulations-/Restkomponenten; daraus folgt keine universelle Garantie für jedes Signal.

## DYNAMICS, CLEAN und De-Esser

RMS-Hüllkurve 8/100 ms (Leistung), Peak 0,25/45 ms, Expander 0,2/35 ms, HF 2/45 ms. DYNAMICS d=Prozent/100: langsame Ratio 1+3,5d (50 %=2,75:1, 100 %=4,5:1), schnelle Ratio 1+7d (maximal 8:1). Slow-Threshold ist kalibrierte RMS50−5 dB plus Makroverschiebung (0,5−d)×12 dB. Fast-Threshold ist kalibrierter Peak80+1 dB plus (0,5−d)×8 dB. Knie 8/5 dB; Reduktionsgrenzen 24/9 dB. Attack langsam 8−4d ms, schnell 0,35 ms. Programmabhängige Releasezeiten 90…240 ms beziehungsweise 45…75 ms. Maximal 5 dB feste, makroabhängige Pegelkompensation; keine dauernde Normalisierung. 0 % schaltet beide Kompressoren und Makeup aus.

CLEAN ist ein weicher Abwärtsexpander, kein Hard Gate. Maximal 18×clean^0,8 dB Absenkung, 120-ms-Hold, 80-ms-Schließen, 0,25-ms-Öffnen. Die Schwelle berücksichtigt Q25 der wirklichen Expanderhüllkurve in etablierten Pausen und wird unter das leise Sprachquantil begrenzt. Kurze Atempausen bleiben offen; längere Pausen werden weich abgesenkt. Kein Entfernen gleichzeitig mit Sprache auftretenden Rauschens. Flüster-/Silbenprüfungen sind synthetische Schutztests und ersetzen keine reale Sprecherabnahme.

De-Esser: relative HF-Energie >0,055 und absoluter HF-Schwellenwert müssen gemeinsam ansprechen. Schwelle aus aktivem HF-Q75+4 dB, Bereich 4,8 oder 6,5 kHz, maximal 6×enhance^0,85 dB selektive Reduktion, Gain-Attack/Release 0,6/65 ms. Komplementäre Einpol-Aufteilung `low=x-high`, damit im neutralen Zustand keine Phasen-Auslöschungen oder Anhebungen entstehen. Kein pauschaler Tiefpass. Natürlichkeit von S-Lauten bleibt manuelles Abnahmekriterium.

## LEARN VOICE und Pegel

25 Sekunden verarbeitete Audiozeit. Feste SPSC-Pakete enthalten 128 Samples je Kanal plus tatsächliche Detektorstatistik. FFT, Quantile, Sprachauswahl und Profilberechnung laufen im Hintergrund-Worker, nie in `Engine::process`. RMS-/Peak-/Pausenquantile, Dynamik, HF-Statistik und 64 spektrale Bänder dienen zur Profilbildung. Spektrale Merkmale werden mit dem tatsächlichen Low Cut gewichtet; für Rumpeln wird ein Median pro Sprachframe verwendet.

Schwellwerte sind breit genug für verschiedene Arbeitspegel. Die Messreihe kalibriert dieselben vier Stimmen separat bei 0/−12/−24 dB. Nach erfolgreichem LEARN kompensiert der interne Threshold-Offset Änderungen des Input Gains relativ zum gelernten Referenzgain. Der Input Gain beeinflusst weiterhin EQ-Pegel und Headroom, führt aber bei gelerntem Profil nicht einfach zu mehr Kompression. Ohne gültiges LEARN beeinflusst Input Gain die festen Werksschwellen konventionell. Output Gain bleibt davon unabhängig. Keine laufende Threshold-Nachführung innerhalb einer Sprecherperformance.

Zu wenig Signal, fehlende Pausen, starke Übersteuerung, ungeeignete Dauertöne, Input-Gain-Änderung oder Analyseüberlast verwerfen das neue Profil. Abbruch/Fehlschlag erhalten das bisherige gültige Profil. Die statistische Heuristik ist keine semantische Spracherkennung. Queuekapazität 2048 Pakete (etwa 5,46 s bei 48 kHz); Überlauf blockiert Audio nicht. LEARN meldet in diesem Fall ANALYSIS OVERLOAD statt lückenhafte Daten zu akzeptieren. Offline-Tests pumpen den Worker ausdrücklich außerhalb des Audioaufrufs.

## FFT und Echtzeitverhalten

Eigenständige Radix-2-FFT mit Hann-Fenster, Größe nächste Zweierpotenz ab sr/6 (2048…65536), bei 48 kHz 8192; Hop N/4. Je 512 logarithmische Anzeigepunkte von 20 Hz bis min(20 kHz, Nyquist). Graublaue Kurve: gemessene Eingangs-Binpegel (Hann-Amplitudennormierung, dBFS/bin), Stereoenergie gemittelt. Keine Ergänzung fehlender Quellbandbreite. Gold: komplexer Frequenzgang der sieben tatsächlich verwendeten statischen EQ-/Low-Cut-Koeffizientensätze einschließlich Bypass-Mischung; dynamische De-Ess-/Gain-Reduktion wird separat angezeigt. Linke Skala −60…+12 dB für EQ, rechte −108…−12 dBFS/bin für Spektrum. Anzeige glättet zeitlich; Reduktionsanzeigen halten tatsächliche Ereignisspitzen etwa 250 ms, damit kurze Eingriffe sichtbar bleiben.

Audio enthält keine dynamische Speicherbelegung, Sperren, FFT, Sortierung, Datei-/Netzwerkzugriffe oder Host-Meldungen. Vorbereitete Filter, feste Queues, atomare begrenzte Profil-/Spektrumübergabe. Displayüberlauf verwirft Anzeigeupdates. Worker startet/stoppt außerhalb des Audio-Callbacks. Ein 10-Hz-Prozessortimer meldet geänderte Nichtparameterzustände dem Host. Gains 20 ms, Makros 30 ms, Profile 250 ms geglättet; Koeffizientenupdate alle 32 Samples.

## Zustandsformat und Automationskompatibilität

Unveränderte Parameter: `sv_input` (−24…24 dB, Werk0), `sv_clean` (0…100, Werk25), `sv_enhance` (0…100, Werk50), `sv_dynamics` (0…100, Werk40), `sv_output` (−24…24 dB, Werk0), `sv_bypass` (bool, Werk0).

State-Schema2 / CALIBRATION.model2 speichert 28 validierte Profilfelder mit 17 Nachkommastellen, Parameter und Fenstergröße, keine Rohaufnahme. Originale Schema1-Zustände werden geprüft, Parameter/Fenstergröße übernommen, alte Kalibrierung verworfen; bei zuvor gültigem Profil erscheint RELEARN VOICE. Modell2 mit fehlenden, doppelten, ungültigen oder nicht endlichen Daten wird zurückgewiesen. Reset setzt nur Kalibrierung zurück. Übernahme eines neuen gültigen Profils wird geglättet.

LIVE SERIES-Komponenten, Original-Logo, Selawik Bold und Lucide-Symbol entsprechen der unveränderten Stromclip-v1.0-Referenz. Keine Änderungen am Referenzrelease oder dessen Binärdateien.
