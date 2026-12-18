# Stromvoice v0.6 DEV · Testprotokoll

Build **66ee21fd025ca0e34d40688020823dae6feb28c0**, Ausgang dev/0.5 b013624f1dd7e6f0dc5daf3932fbc1ea09189c0a. [CI49901309560](https://github.com/StromschlagProductions/Stromvoice-vst/actions/runs/49901309560) vollständig erfolgreich: Windows8/8, Linux5/5, ASan/UBSan3/3. Native Windows-x64-MSVC-VST3 direkt aus diesem Lauf, PE32+/AMD64 und Metadaten geprüft. DLL-SHA256 db4f2ee5fa4d625f29a474c3387d50298673398b7bba7dcddace5b5eacea5895. [BUILDINFO.json](BUILDINFO.json).

| Gruppe | Bestandene Checks |
|---|---:|
|Echo-Lernen/Schutz/komplette Teilstellungsantworten|26.799|
|Vollketten-/v0.5-Regression|11.531.785|
|DSP regulär|95.736|
|DSP ASan/UBSan|95.735; separate Allokationsinstrumentierung dort deaktiviert|
|Processor, Zustand, GUI|247|
|Nativer VST3-Wrapper|231.416|
|Echte Windows-OS-Maus/Tastatur|je21 bei angeforderten75/100/200 %|
|pluginval1.0.4 Strictness8|Windows/Linux SUCCESS|

Originale CIDs, sieben Parameter-IDs samt Reihenfolge/VersionHints, Werte und Automation erhalten. Genuine v0.3/v0.4/v0.5-Zustandsbytes geprüft; v0.5-Fixture enthält ausschließlich mit öffentlichen synthetischen Testsignalen erzeugte Kalibrierung, keine persönliche Aufnahme. Migration behält DYNAMICS-/Makeup-/CLEAN-/Low-Cut-/EQ-/Echofelder. Modell5-De-Esser-Brücke ändert nur Ratio/Übergangsmarker. Schema5 bleibt erhalten. Neue Modell5-Zustände nicht in alte Binärversionen zurückladen.

Die eingefrorene vollständige v0.5-Engine liegt als Testfixture/RenderBaseline05 bei. DYNAMICS wird bei gleichen Profilen/Parametern samplegenau über Reglerbereich, Sampleraten und Blockgrößen verglichen. Weitere Tests prüfen gleiche Kompressor-/Makeup-Steuerung trotz aktiver vorgelagerter Stufen. Zusätzliche Realstimmenprüfung bewertet ausdrücklich auch geänderte Datenmengen durch frühes LEARN; [early-dynamics.json](validation/0.6/early-dynamics.json). Dabei nur kleine zusätzliche Abweichung im getesteten unabhängigen späteren Ausschnitt, keine perfekte zukünftige Lautheitskonstanz behauptet.

0 Samples tatsächlicher Transport: vollständiger analytischer Echo-Inversverlauf, gleiche Sampleindizes bei vollständiger Direkt-plus-Echo-Rückgewinnung auch im nativen VST3, Future-Suffix-Unabhängigkeit und aktive Vollketten-Blockunabhängigkeit über8/16/44,1/48/96/192/384 kHz und1/7/64/511/2048-Sample-Blöcke. Nicht nur Hostmeldung oder erster Dry-Impulsanteil. Normale frequenzabhängige Filterphase und2-s-Tailreserve sind keine konstante Transportlatenz. Globaler Bypass liefert nach Überblendung Original einschließlich Umgehung beider Gains und aller Filter/Diagnosepfade.

Windows-Mausprüfungen senden tatsächliche Klicks/Halten/Loslassen/Tastatur. Die CI-Bildschirmfläche begrenzt alle drei angeforderten Skalierungen auf495 px; keine physische200-%-Mausprüfung behauptet. Komponentenlayout und echte Editor-PNGs zusätzlich495/660/825/990/1320 px. Neue Inaktiv-/Optional-Texte geprüft; Windows100-%- und Linux75-/100-%-Ansicht visuell kontrolliert. LIVE-SERIES-Assets/Font/Logo/Gain-Bedienung/v-Präfix bleiben erhalten.

Vier reale öffentliche16-kHz-Stimmen, drei Eingangspegel, alle0/25/50/75/100-Stellungen, tatsächliche Audiopegel, K-gewichtete Sprachlautheit, Sample-/4×-Peakschätzung, Pausenrauschen, leise Enden und ausdrücklich synthetischer Atem-Proxy: [practical-results.json](validation/0.6/practical-results.json). Zusätzlich vier24-kHz-Stimmen mit getrennten Trainings-/Prüfäußerungen, EQ-only/De-Esser-only/Kombination: [deess-24k.json](validation/0.6/deess-24k.json). Spektrale Masken sind keine manuelle Phonemannotation.

Neue Sustain-/Mehrband-/NLMS-Hallprototypen isoliert geprüft und wegen unzureichender Trennung beziehungsweise Sprachveränderung **nicht integriert**. Keine erneute Hall-Erfolgsmeldung aus synthetischen Einzelechos. Kurzer/diffuser Raumhall bleibt offen. Details/Rohmatrizen in [WIRKSAMKEIT.md](WIRKSAMKEIT.md) und research/feedback-0.6. Forschungscode ist nicht im Produkt-Audiopfad verknüpft.

Der private Diagnosefall wurde am unveränderten Stand reproduziert und mit der tatsächlich ausgelieferten v0.5-Windows-DLL verglichen. Die neue v0.6-Windows-DLL wurde ebenfalls lokal mit kontrolliertem Profil geprüft. Testhost Wine10/Win64, keine persönliche Audioübertragung an öffentliche CI. Damit ist nicht die aktuelle Studio-One-Installation oder deren Parameter-/Lernzustand ausgelesen. Vollständige Aufnahme-/Profil-/Messdetails und Vergleiche ausschließlich im lokalen privaten Paket; keine privaten Audiodateien, Transkripte oder daraus erzeugten Profile im öffentlichen Repository/Download.

CPU-Rohdaten:40 Stereo-Fälle,44,1/48/96/192 kHz, Blöcke1/7/64/511/2048, qualifiziertes31-ms/.5-Modell, übrige Makros100. Vorbereitung/Warmup, Eingangserzeugung und Clock-Aufruf außerhalb process(). [cpu.csv](validation/0.6/cpu.csv). Geteilte Cloud, niedrige Mittelwerte, einzelne Callback-Ausreißer über kleinem Blockbudget. Keine garantierte Geräte-/Treiber-/Zielhost-Dropout-Freiheit. Kein Audio-Lock/Datei-/Netz-/FFT-Zugriff oder dynamische Allokation im Callback; Lernstatistik ausschließlich Worker. Sanitizer/Allokations-/Überlastungs-/Abbruchtests bestehen.

**Direktes Abhören war technisch nicht verfügbar.** Keine menschliche oder modellseitige Hörfreigabe, keine bestätigte S-/F-/Sch-Annotation, keine behauptete Natürlichkeits-/Lispel-/Pump-Abnahme. Automatische lokale Transkription ausdrücklich nur Hypothese. Praktische Hör-/Studio-One-/Live-Abnahme beim Auftraggeber offen. Unbegrenzte Float-Spitzen und nötiger Headroom werden getrennt von Sprachlautheit dokumentiert; kein Limiter.

DEV-Ausgabe mit vollständiger Quelle/JUCE, nativer Windows-VST3, Prüfsummen, Berichten und separatem lokalem privatem Hörpaket. Keine Änderung bisheriger Binärpakete oder veröffentlichter Stromclip-Dateien. Kein offizielles Release/Tag; danach Entwicklungsstopp bis zur praktischen Rückmeldung.
