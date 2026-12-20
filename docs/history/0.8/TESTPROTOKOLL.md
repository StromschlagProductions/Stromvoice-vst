# Stromvoice v0.8 DEV · Testprotokoll

Quellstand/Binärhash/CI-Nachweis werden in `BUILDINFO.json` festgehalten. Kein offizielles Release. Quellenprüfung, ausgeführte Tests und praktische Hörabnahme sind getrennt.

## Tatsächlich lokal ausgeführt

- Linux Release: alle 7 CTest-Gruppen bestanden, einschließlich tatsächlichem nativem Linux-VST3 und Processor/GUI-Zustandsprüfungen. Portabler DSP, Sustain, Block-/Regressionsvergleich und alter Echo-Helfer als historische Referenz; letzterer nicht im aktuellen DE-REVERB-Audiopfad.
- Natural-Kreuzvergleich gegen ORIGINALEN Doppelgänger v2.7-Enginecode:31.271.184 Float-Samplevergleiche, maximale Differenz0. Drei untere Bandgrenzen4000/5500/7500 Hz, obere12000 Hz; Stärken0/0,1/0,25/0,4/0,8/1;22050/44100/48000/96000/192000 Hz, mono/stereo einschließlich Gegenphase, Block 1/17/256/511. Sämtliche anderen Referenzstufen neutral, Leveler/Guard/Match/Fine aus, `takeLufs=-100`, Natural explizit aktiviert.
- Eingliederung: tatsächliches Stromvoice-Ausgangssignal gleich EQ-only-Ausgang gefolgt von genau einer isolierten Natural-Stufe. Drei Sampleraten, fünf ENHANCE-Stellungen, einschließlich Aufwärmen. Verhindert unbemerkte doppelte Stufe oder verbliebene Präsenzabsenkung.
- Zustand: echte synthetische v0.3/v0.4/v0.5/v0.6/v0.7-Prozessorzustände, aktuelle Rundläufe, gespeicherte Fenstergröße und alle sieben Parameter; Modell 6→7 nur beabsichtigte De-Esser-Bandmigration/Lernmarker. Fehlende/ungültige Zustände werden atomar verworfen. Keine Sprachdaten in Fixtures.
- Latenz/Echtzeit: sieben aktive Vollketten-Sampleraten 8–384 kHz, Block 1/7/64/511/2048, bitgleiche Blockinvarianz; Zukunftssuffix verändert keine früheren Samples. Sustain-Wet-Ausgang sampleweise aktueller Eingang×Gain ohne verzögerten Zweig,0 % exakt neutral. Native Processor/VST3-Meldung0 Samples und aktuelle Reaktion. Zusammen mit Quellpfadprüfung kein Audio-Puffer/Lookahead; normale rekursive Filterphase ist kein konstanter Transportversatz.
- Vier reale24-kHz-Quellstimmen, Originalpegel und−12 dB, ENHANCE 0/25/50/75/100; separate EQ-only/De-Esser-only/Kombination, alte/neue Vollkette. Zusätzlich persönliche Aufnahme ausschließlich lokal. Keine Lernpflicht bei diesen Vergleichen.
- DE-REVERB:192 Fälle:100 bekannte Sprach-/Raumvarianten,60 zusätzliche synthetische Ausklänge/Pegel,20 DYNAMICS-Regressionen,8 reale Raumaufnahmen,4 Ereignisabstände. Die8 Raumdateien sind Lautsprecherwiedergaben in EINEM physischen Raum mit mehreren ursprünglichen Stimmen, keine8 Räume oder live aufgenommenen neuen Sprecher. Keine passende trockene Referenz dieser Raumaufnahmen.
- Neue50 % vs alte 75 % auf vier realen Stimmen und persönlicher Aufnahme: Float-Ausgänge sampleweise identisch. CLEAN/DYNAMICS einzeln auf denselben Eingängen ebenfalls identisch.
- Weitere 40 Vergleiche an separat angelernten realen Stimmen: vier Stimmen, 0/−12 dB, DYNAMICS 0/25/50/75/100. Gelernte DYNAMICS-/CLEAN-/EQ-Profildaten und die isolierten Ausgangswellenformen sind gegenüber v0.7 identisch; gleiche vorzeitige Lerndauer.
- Hüllkurve: isolierter6500-Hz-Ereignistest über147/294-Hz-Stimmproxy; ENHANCE25/50/75/100 bringt maximal2,8/5,6/8,4/11,2 dB Steuerreduktion. Rückkehr unter 0,1 dB nach Ende etwa55,6/63,9/68,1/71,1 ms. Dies sind Steuerwerte, keine pauschalen Vollsignalabsenkungen.
- CLEAN-Stöße: einzelnes Sample und3-ms-Stoß können voll öffnen; normaler Stimmansatz öffnet ebenfalls. Anschließend wieder30 dB Pausenabsenkung. Ohne nachgewiesenen Gewinn bei unverschluckten Sprachansätzen keine Änderung vorgenommen.
- Automationsdreieck0→100→0 auf zusätzlichem abfallendem Signal: endlich/stereokohärent; maximale Sustain-Gain-Schritte0,000235/0,000108/0,000054 bei 22,05/48/96 kHz. Kein subjektiver Knackfreiheitsnachweis. Host-Automation zusätzlich Teil von Pluginval.
- CPU in diesem Linux-Cloud-Rechner: Stereo/Vollkette,44,1–192 kHz, Block 1/7/64/511/2048, DE 0/100; mittlere Prozesszeit1,65–13,26 % der Audiodauer, bei 48 kHz1,78–3,05 %. Betriebssystemausreißer und parallele Last sind enthalten; keine garantierte Windows-/Live-Deadline daraus abgeleitet. Keine neuen Allokationen oder Locks im Audioaufruf.
- Editor75/100/125/150/200 % und HiDPI-Bilder aus tatsächlicher GUI, Layoutprüfungen bestanden.

## Native Windows und Sanitizer

Build `1e2bc00fd364339c68899860db78382da73b2b9d`. [CI50592049738](https://github.com/StromschlagProductions/Stromvoice-vst/actions/runs/50592049738): **Windows 10/10, Linux 7/7, ASan/UBSan 5/5 bestanden**, Pluginval Strictness 8 auf beiden nativen Plattformen erfolgreich. Unveränderte Windows-x64-Datei aus dem tatsächlichen CI-Artefakt, SHA-256 `9d17f0b181dad7b119bcd6a81a5ad6e447d385cf56b0ca504460ce42c3bdfec1`. Artefakt-/Produktionshashes und Originalmetadaten in BUILDINFO.json; Logs in validation/0.8.

Windows: je 21 echte OS-Maus-/Tastaturchecks bei angefordertem 75/100/200 %. Der CI-Desktop verwendete tatsächlich jeweils 495 Pixel Editorbreite: keine Behauptung tatsächlicher Mausbedienung bei 200 %. Separate GUI-Layout-Captures prüfen 75/100/125/150/200 % und HiDPI. Name und beide VST3-CIDs identisch zum Vorgänger; alle sieben Parameter und ihre Automationsreihenfolge erhalten.

Zusätzlich wurde genau die ausgelieferte Windows-DLL mit einem MSVC-Testhost unter Wine 10 auf der privaten Originaldatei bei 22,05 kHz geprüft: zehn Einstellungen (DE0/25/50/75/100, EN50/100, drei Vollkettenvarianten). Alle vollständigen Float-Ausgänge sampleweise gleich dem kausalen portablen Kern; Hostmeldung 0. Dies ist ausdrücklich Wine, keine native Windows-Ausführung der persönlichen Aufnahme und keine Studio-One-Abnahme.

## Keine durchgeführte Hörabnahme

Die Ausführungsumgebung hat keinen verlässlichen Audio-Abhörkanal. Es wurden Messungen/Dateiexporte ausgeführt, aber kein menschliches Abhören vorgetäuscht. Spektrale Kandidaten sind keine bestätigten S-/Sch-/F-Laute; deren Annotation und Natürlichkeit bleiben offen. Die privaten Dateien enthalten eindeutig bezeichnete kurze, fest pegelangeglichene Vergleiche und entfernte Anteile. Anwender-/Studio-One-Abnahme steht aus. Nach Auslieferung keine weitere DSP-Entwicklung vor praktischer Rückmeldung.
