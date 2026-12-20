# Stromvoice v0.7 DEV · Testprotokoll

Build: 6f93384c2cddf9f794fbd93f1f1a74348ca6bc39. [Native CI](https://github.com/StromschlagProductions/Stromvoice-vst/actions/runs/50289908891): **Windows 9/9, Linux 6/6, ASan/UBSan 4/4**, jeweils erfolgreich. Pluginval Strictness 8 unter Windows und Linux erfolgreich. Artefakt-Hashes und Produktionsdatei-Hashes: BUILDINFO.json. Logs: validation/0.7.

## Latenz, Echtzeit und Zustände

Neue Sustain-Verhaltensprüfung: 26248884 Assertions über acht Sampleraten, gekoppelte Stereo-Gegenphase, 60-dB-Pegelskalierung, monotone 0/25/50/75/100-%-Wirkung, exakte Neutralität bei 0 und vollständige Multiplikation jedes aktuellen Samples mit seinem kausalen Gain. Die gesamte Wet-Ausgabe wird geprüft; kein Rückschluss allein aus einem ersten Impulsanteil oder Hostmeldung. Future-Suffix- und Blockgrenzenprüfung der Gesamtkette. Native VST3-Ausgabe wird ohne vorheriges Lernen sampleweise mit dem vollständigen kausalen Kern verglichen. Gemeldet und zusätzlich transportiert 0 Samples. Filterphase bleibt separat.

Integration 9522505, DSP 95736, Processor/GUI 289 und nativer Wrapper 231411 Prüfungen. Audio-Allocation-Wächter einschließlich Mailbox/Telemetrie erfolgreich; keine Locks/FFT/Datei-/Netzzugriffe im Audiopfad. Die Legacy-Echo-Forschungstests dienen nur dem alten Vergleichscode und sind kein Nachweis der neuen Sustain-Stufe.

Genuine synthetische Zustands-Fixtures v0.3/0.4/0.5/0.6: Parameterwerte und bestehende Kalibrierfelder werden erhalten. Schema5/Modell6 importiert Modell5 ohne Echoqualifikation unverändert; früher qualifizierter Echo-Pfad markiert nur optionale De-Esser-Neukalibrierung. Die Sustain-Stufe bleibt sofort aktivierbar. DYNAMICS und Makeup bei identischem Profil unverändert; zusätzlich 20 sampleweise identische Waveform-Vergleiche mit v0.6 an vier Stimmen und fünf Reglerständen.

## Bedienung und Oberfläche

Je 21 tatsächliche Windows-OS-Maus-/Tastaturprüfungen für Klick ±0,5 dB, gehaltene Wiederholung und direkte Zahleneingabe. Angefordert 75/100/200 %, vom CI-Desktop tatsächlich jeweils 495 Pixel Editorbreite: keine Behauptung tatsächlicher Mausprüfung bei 200 %. Separate Layoutprüfung bei 75/100/125/150/200 % und tatsächliche GUI-Captures/HiDPI liegen vor. Pluginname, Bundle, sieben Parameter-IDs und Automationsreihenfolge unverändert. Fußzeile v0.7 DEV und SUSTAIN-Status statt einer Lernsperre visuell geprüft.

## Klangbezogene Gegenprüfungen

Feste eigene Konstanten wurden an separaten synthetischen 30-/150-ms-Ausklängen abgestimmt. Weitere Signalformen, Zeiten, Pegel und Ereignisabstände werden als Gegenprüfung ausgewertet. Vier reale Stimmen mit bekannten nah mikrofonierten Referenzen und hinzugefügten Raumantworten; diese Referenzen sind nicht anechoisch. Zusätzlich acht physisch retransmittierte Raumaufnahmen von vier weiteren Originalstimmen aus BUT ReverbDB: Lautsprecher-Replay in einem Raum, keine neuen menschlichen Live-Mikrofonaufnahmen. Ohne entsprechenden trockenen Referenzkanal wird dort keine objektive Hallentfernungsquote behauptet. Vier sibilante Stimmen mit vom Lernmaterial getrennten Originaläußerungen und isoliertem Klang-EQ/De-Esser/beiden Stufen. Weitere 60 Eingangspegel-/DYNAMICS-Kombinationen sowie noisy speech, Atem-Proxies und leise Satzend-Fades.

CLEAN-Zeitverlauf aus tatsächlichem Ausgangssignal über permanenten -80-dBFS-Probeanteil gemessen. 100 % erreicht -28 dB nach etwa 215 statt 345 ms; ENHANCE/DYNAMICS 0 und 50/40 separat. Die Schwellen wurden nicht erhöht.

CPU-Zeitmessung: 40 Stereo-Fälle über 44,1/48/96/192 kHz, Block 1/7/64/511/2048, DE-REVERB 0/100, alle übrigen Makros 100. Cloud-Messung, keine garantierte Live-Audiointerface-Stabilität oder native DAW-Abnahme. CSV mit tatsächlichen Laufzeiten und Scheduler-Ausreißern liegt bei.

Rohe Float-Verläufe werden getrennt von konstantem offline Pegelabgleich aufbewahrt. Kein laufender Normalisierer, kein Abschneiden positiver Float-Peaks beim PCM-Export. Die Differenzdateien sind keine isolierten Hallanteile.

Die persönliche Aufnahme, Profile und sämtliche dazugehörigen Details bleiben lokal privat. Das vorläufige Referenzpaket einschließlich Rohdaten ist lokal unabhängig vom Downloadserver gesichert. Die Referenz bleibt eine Wine-Prüfung mit ungeklärter Zertifikatsmeldung und ohne native Windows-Abnahme des Referenzprodukts.

**Keine eigene Hörabnahme durchgeführt.** Technische Messung, tatsächliches Abhören und praktische Anwenderabnahme sind getrennt. Lange langsame Ausklänge, zusammenhängende Sprache und lokale Schäden an leisen Enden bleiben ausdrücklich dokumentierte Grenzen. Kein offizielles Release; anschließend praktische Rückmeldung abwarten.
