# Stromvoice v0.5 DEV · Testprotokoll

Ausgangsstand dev/0.4:20391a9a301f029c8dd284c8c08fdd3de5bf24dd. Finaler nativer Build **a98682cafc5033a232a080d2426c4f7074ab9c5e**. [CI49884046300](https://github.com/StromschlagProductions/Stromvoice-vst/actions/runs/49884046300): Windows, Linux und ASan/UBSan erfolgreich. Windows-x64-MSVC-VST3 direkt aus diesem Lauf, unverändert paketiert; PE32+/AMD64 und Metadaten lokal geprüft. DLL-SHA256 `c0742f609442530454fbad10536066a6021521440096521d7dde29f049afa414`. Weitere Build-/Artefakt-/Source-Hashes in [BUILDINFO.json](BUILDINFO.json).

## Automatisierte native Prüfungen

| Prüfung | Ergebnis |
|---|---:|
|Echo-Lernen/Schutz und vollständige Teilstellungsantworten|26.799 Checks bestanden|
|Feedback-/Ketten-/DYNAMICS-Regression|11.531.785 bestanden|
|DSP regulär|95.736 bestanden|
|DSP ASan/UBSan|95.735 bestanden; Allokationsinstrumentierung im Sanitizer-Build ausgelassen|
|Processor, Zustände, GUI|209 bestanden|
|Native VST3-Wrapper|231.416 bestanden|
|Windows echte OS-Maus/Tastatur|je21 bestanden bei angeforderten75/100/200 %|
|pluginval1.0.4 Strictness8|Windows und Linux SUCCESS|

Windows8/8 CTest-Gruppen, Linux5/5, Sanitizer3/3. Logs in [validation/0.5](validation/0.5). Eine vorangegangene CI-Fassung scheiterte am versehentlich auf eine nicht existierende pluginval-Version geänderten Downloadlink; der gepinnte, SHA-geprüfte1.0.4-Link wurde wiederhergestellt. Das finale Gesamtresultat beruht auf dem vollständig grünen Lauf oben.

Die nativen Mausprüfungen senden tatsächlich OS-Klicks, Gedrückthalten, Loslassen und Tastatureingaben.±0,5 dB pro Klick, Wiederholung, Stopp beim Loslassen und direkte Punkt-/Komma-Eingabe werden an den Plugin-Parametern geprüft. Die verfügbare Windows-CI-Bildschirmfläche begrenzt die tatsächliche Fensterbreite bei allen drei angeforderten Größen auf495 px; daher **keine physische200-%-Mausprüfung behauptet**. GUI-Komponenten-/Layoutprüfungen und tatsächliche Editor-PNGs decken zusätzlich495/660/825/990/1320 px und die drei passiven Echo-Statuszeilen ab. Windows100-%- und Linux75-/100-%-Screenshots wurden visuell geprüft. LIVE-SERIES-Logo, Palette, Schrift, v-Präfix und bisherige Gain-Bedienung bleiben erhalten.

## Identität und Zustände

Produkt/Bundle weiterhin Stromvoice / Stromvoice.vst3, Hersteller Stromschlag Audio. CIDs, Bundle-ID, Strm/Stvo, sieben Parameter-IDs samt Reihenfolge/VersionHints unverändert. Kein neuer Automationsparameter. IDs und originale Zahlenwerte werden über den nativen Wrapper geprüft.

Genuine v0.3-/v0.4-Statefixtures werden geladen. Alte Regler, Fenstergröße, Low-Cut-/EQ-/DYNAMICS-/Makeup-Kalibrierung bleiben erhalten; v0.3-DE0 und v0.4-DE-Wert korrekt übernommen. Näherungsweise De-Esser-Brücke mit RELEARN DE-ESS, kein erfundenes Echo-Modell. Neues Schema5/Modell4 speichert die zusätzlichen internen Profilwerte und lädt sie deterministisch; unvollständige, widersprüchliche, doppelte und nicht endliche Werte werden verworfen. Rückladen neuer Zustände in alte Binärversionen ist nicht vorgesehen; Projektkopie vor Update. Der neue Signalweg verändert absichtlich CLEAN-/De-Esser-/DE-Wirkung, keine Behauptung vollständiger Klanggleichheit alter Projekte.

## 0 Samples tatsächlicher Transport

Der Nachweis kombiniert Code-/Übertragungsfunktion und vollständige Ausgangsverläufe:

- Audio verarbeitet den aktuellen Sampleindex; kein FFT-/Fensterwarten oder verzögerter Wet-Pfad. CausalEcho verwendet ausschließlich vergangene inverse Samples als Filterzustand.
- Analytische **vollständige** Impulsantwort der Inverse einschließlich weiterer Echoordnungen und aller Teilstellungen; nicht nur ein erster unverzögerter Impulsanteil.
- Bekanntes Direkt-plus-Reflexion-Signal gegen Rückgewinnung jedes Direkt-Samples am **gleichen Index**. Zusätzlich zwei native VST3-Instanzen: trockene Referenz versus aktive31-ms/.5-Inverse mit gegensinnigem Stereo; vollständiges Ausgangssignal stimmt bis zur numerischen Grenze überein. Alle Regler-/Profilvoraussetzungen explizit in Tests/VST3Tests.cpp.
- Vollketten-Blockunabhängigkeit bei aktiver qualifizierter Hallstufe über8/16/44,1/48/96/192/384 kHz und Blöcke1/7/64/511/2048, Future-Suffix-Unabhängigkeit: identische Vergangenheit erzeugt identischen Ausgang, auch wenn zukünftige Samples verschieden sind.
- Gemeldete native Hostlatenz0; globale Bypass-Rückkehr zum samplegenauen Original einschließlich Umgehung von Gains/Low Cut/Hall/Diagnosemodus.

Normale frequenzabhängige Filterphase und Gruppenlaufzeit sind keine konstante Transportlatenz. Tail-Meldung2 s ist eine Ausklingreserve, keine zusätzliche Verzögerung. Keine Behauptung, Interface/Host/Gesamtsystem hätten0 ms.

## Reale Stimmen und Wirksamkeit

[WIRKSAMKEIT.md](WIRKSAMKEIT.md) enthält Messwerte, Abbildungen und sieben Hörpakete. Rohdaten/Profilwerte,10-ms-Metertraces über die reproduzierbaren Renderer und Audioquellen/Hashes sind verfügbar. Die statistischen Masken sind keine manuelle Phonemannotation.

- Vier reale Referenzstimmen, drei Eingangspegel, fünf Makrostellungen. Neues und eingefrorenes v0.4-DYNAMICS bei60 Fällen byteidentisch, einschließlich unveränderter gelernter Kompressor-/Makeup-Felder. Zusätzlich samplegenaue technische Vergleiche bei unterschiedlichen Raten/Blöcken sowie gleiche Steuerung bei aktiven vorgelagerten Stufen.
- Sibilante24-kHz-Äußerungen getrennt vom Lernmaterial:0-Referenz und25/50/75/100 für nurEQ, nurDe-Esser, beides und v0.4-Kombination. Kontrollmessung im tatsächlichen Ausgang, getrennte stimmhafte Frames und echter HF-Inhalt oberhalb8 kHz.20 zusätzliche qualifizierte Echo-/De-Esser-/Maximalkettenfälle prüfen die LEARN-/Reglerabweichung.
- CLEAN: tatsächliche Audioenergie im Burst-/dauerhaften Hintergrundtest, jeweils fünf Stellungen isoliert und in der Kette;240 reale verrauschte Pausenverläufe alte/neue Version, leise Enden und ausdrücklich synthetischer Atem-Proxy. Die lokale Atem-Mitabsenkung wird benannt und ist hörbar bereitgestellt.
-140 bekannte Raumfälle: vier Stimmen×sieben RIR-Typen×fünf Stellungen. LEARN/Prüfmaterial zeitlich getrennt; trockene Referenz niemals Eingabe des Schätzers.40 weitere Raten-/−12-dB-Fälle,20 bewusst falsche/veraltete Raumprofile und ein echter Raum-Replay mit vier weiteren Stimmen. Kurze/diffuse und nachträglich geänderte Räume bleiben erfolglos beziehungsweise können schaden.
- Removed-Modus: roher Anteil direkt an der Hallstufe, bevor CLEAN/EQ/DYNAMICS ihn verändern könnten. Zusätzlich Offline-Differenzen vollständiger Ausgänge. Bei0 % stumm, globaler Bypass maßgeblich. Keine neue UI/Host-ID.

Alle Hördateien werden vor Paketierung aus dem gespeicherten PCM zurückgelesen, auf Samplerate/Länge/endliche Werte/Headroom geprüft und gehasht. [audio-readback.json](validation/0.5/audio-readback.json) enthält die tatsächlich paketierten Tracks, Messwerte und Hashes. Matching-Gains und gemeinsamer Headroom stehen in den jeweiligen QA-Exportmanifesten. Unangepasste Sprachlautheit und Spitzen bleiben separat dokumentiert; DYNAMICS kann unverändert oberhalb0 dBFS ausgeben, kein Limiter.

## CPU und Audiostabilität

Zwei vollständige40-Fall-CSV-Durchläufe mit Stereo, qualifiziertem31-ms/.5-Echoprofil, Raum0/100, anderen Makros100,44,1/48/96/192 kHz, Blöcken1/7/64/511/2048. Vor jedem Test2 s Zustandswarmup; Eingangserzeugung und Clock-Aufruf außerhalb process(). Der zweite Lauf erfolgte ohne zusätzliche lokale Build-/QA-Prozesse. [Erster Lauf](validation/0.5/cpu-qualified.csv), [zweiter Lauf](validation/0.5/cpu-qualified-idle.csv), [Umgebung](validation/0.5/cpu-environment.json). Geteilte Cloud, keine reservierte Echtzeit-CPU.

Bei Blöcken≥64 im zweiten Lauf durchschnittlich4,24 % Kernzeit pro Audiosekunde, maximal12,27 % im einzelnen Fall. Ungünstige Einzelcallbacks bleiben sichtbar:6,27 ms im zweiten,15,35 ms im ersten Lauf. Mehrere überschreiten das nominelle Blockbudget. Die Messung belegt somit geringe mittlere Rechenlast, **keine garantierte Audiostabilität am Gerät**. Keine weitere Messwiederholung zur Schönung von Ausreißern.

Audiocode enthält keine blockierenden Locks/Datei-/Netzzugriffe, keine Audio-FFT oder dynamische Allokation. Echo-Ringspeicher nur in prepare; Fenster/LPC/Schätzung/Neulernen ausschließlich im Worker. Callback wartet nicht auf Auswertung. Bestehende Überlastungs-/Abbruch-/Restore-/Blocktests und Sanitizer bestehen. Kein neues externes Modell oder Hintergrunddienst erforderlich.

## Offene Abnahme und Liefergrenzen

Keine manuelle Studio-One-/Live-Interface-/XRUN-Prüfung, keine behauptete Hör-/Sprachverständlichkeit-/Lispel-/Pump-Abnahme. Die unbearbeitete konkrete Auftraggeberaufnahme fehlt. Sehr leise Anschlüsse/Atem bei CLEAN100, individuelle Sibilanz, ENHANCE-Klanggeschmack und veränderte Raumposition bleiben besonders zu prüfen. Kurze/diffuse Hallentfernung ungelöst; kein Herstellervergleich als bestanden behauptet.

Windows-x64-VST3, vollständiges Quellpaket einschließlich JUCE, Prüfsummen, Änderungsbericht, Rohmessungen und Hörpakete werden als **v0.5 DEV zur Hörabnahme** geliefert. Kein offizielles Release/Tag; veröffentlichte Stromclip-Dateien und bisherige Downloadpakete unverändert. Anschließend Entwicklungsstopp bis zur praktischen Rückmeldung.
