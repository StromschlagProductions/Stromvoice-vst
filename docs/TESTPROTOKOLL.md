# Stromvoice v0.4 DEV – Testprotokoll

Diese Fassung ersetzt das bestehende Stromvoice über dieselben Produkt-/VST3-Kennungen. Kein offizielles Release oder Tag. Getesteter Code: `2c208ffec884b71ca2259a14746a81b2fd0cfb8c`; [nativer CI-Lauf](https://github.com/StromschlagProductions/Stromvoice-vst/actions/runs/49824295720). Finaler Status und Binärfingerprint: [BUILDINFO.json](BUILDINFO.json).

## Identität und alte Projekte

Produktname **Stromvoice**, Hersteller **Stromschlag Audio**, Bundle **Stromvoice.vst3**, Bundle-ID `audio.stromschlag.stromvoice`, Codes Strm/Stvo. Processor-CID `ABCDEF019182FAEB5374726D5374766F`, Controller-CID `ABCDEF011234ABCD5374726D5374766F`. Beide entsprechen v0.3. CI prüft die tatsächlichen Windows-Bundlemetadaten gegen diese Werte. Bestehende Projekte referenzieren denselben Plugin-Typ.

Die ursprünglichen sechs Parameter bleiben mit unveränderter ID, Reihenfolge, Versionshinweis, Bereich und Bedeutung erhalten. `sv_dereverb` wird an Position 7 ergänzt, Standard 0 %. Der native Hosttest kontrolliert Reihenfolge und Default.

Echte Statebytes aus dem vorherigen v0.3-Processor wurden vor dem Rebuild gesichert (`Tests/fixtures/stromvoice-v03-state.bin`, SHA256 `8fa3fe9e14fc8bb52f42bf2d26422d144f6226c0efdfadb43b1899fefa8dac68`). Der neue Processor und die tatsächliche native VST3 laden sie nach einem zuvor erhöhten DE-REVERB-Wert. Der Wert wird ausdrücklich auf 0 zurückgesetzt. Der Processortest prüft alte Parameter und jedes Kalibrierfeld. Kein erneutes LEARN für v0.3. Schema1/2 behalten ihre frühere Migration mit RELEARN; neue Zustände verwenden Schema4/Modell3. Unvollständige, doppelte, ungültige und nicht endliche Zustände werden atomar verworfen.

## Neuer Audiopfad und Latenz

Der eingefrorene v0.3-Enginepfad wird mit der neuen vollständigen Engine bei DE-REVERB 0 % bytegenau verglichen. Getestet: 8/16/44,1/48/96/192/384 kHz, Blockgrößen 1/7/64/511/2048, Gains und bisherige Makros aktiv. Aktive Bearbeitung wird über unterschiedliche Blocksegmentierungen ebenfalls bytegenau verglichen. 10369265 Einzelprüfungen im Integrationstest; viele davon sind Prüfungen pro Sample, keine ebenso große Zahl unabhängiger Hörfälle.

Bei aktivem DE-REVERB gilt für jedes Sample an der neuen Einfügestelle `y[n]=g[n]*x[n]`, Faktor etwa 0,501187 bis 1. Keine Audiowartefenster, kein Lookahead, kein verzögerter Wet-Zweig oder verzögerte Resynthese. Historie beeinflusst ausschließlich den Faktor. Die vollständige Kette und die tatsächliche native VST3 werden unter wirksamer Absenkung gegen eine identische Instanz bei 0 % geprüft: gesamter Ausgang proportional zum aktuellen Referenzsample, kein versteckter Teilpfad. Gegenphasiges Stereo bleibt gekoppelt. Hostmeldung 0 Samples. Die vorhandenen Low-Cut-/EQ-Filter behalten normale frequenzabhängige Phase; diese wird nicht als konstante Transportlatenz ausgegeben.

Der globale Bypass bleibt nach geglättetem Übergang bytegenau, auch mit aktivem DE-REVERB und internem REMOVED-Diagnosemodus. REMOVED ist ohne Normalisierung die tatsächliche entfernte Differenz durch die nachfolgenden unveränderten Gains; bei 0 % stumm. Der Test umfasst CLEAN/ENHANCE/DYNAMICS jeweils 100 %. Der Diagnosemodus ist kein neuer Hostparameter und nicht Bestandteil der Oberfläche.

## Bestehende Verarbeitung und Bedienung

CLEAN, De-Esser, DYNAMICS und GainControl bleiben in ihren bisherigen Algorithmen unverändert. Die erweiterten regulären DSP-Prüfungen laufen mit aktiver neuer Stufe auch für ungültige/extreme Samples und zufällige Automation. Der Allokationswächter prüft den Audiopfad mit DE-REVERB 100 % einschließlich LEARN-/Monitorübergabe. Analyse bleibt im bisherigen Worker; die Hallsteuerung wartet nicht auf diesen Thread.

Processor-/GUI-Test: 189 Prüfungen, einschließlich tatsächlichem GUI-LEARN-Handler, Hintergrundanalyse, Zuständen, float/double-Bypass, Mono/Stereo und fünf GUI-Größen. 75/100/125/150/200 % ohne Layoutüberschneidungen. Screenshots werden aus dem gebauten Editor erzeugt. Neue Oberfläche mit vier Reglern, unverändertem Namen/Logo, Gain-Tasten und Fußzeile `v0.4 DEV`; lokale 75/100-%-Ansichten sowie Windows 75 % und das Windows-Maus-Nachherbild zusätzlich visuell kontrolliert.

Bestanden: Windows 7/7 CTest-Gruppen, Linux 4/4, portable ASan/UBSan 2/2; pluginval Strictness 8 auf beiden Systemen SUCCESS. Die native VST3 besteht 539806 Einzelprüfungen einschließlich der wirksamen neuen Stufe.

Der native Windows-OS-Mauslauf prüft weiterhin Input/Output ±0,5 dB, Haltewiederholung, direkte Eingabe und Hostweitergabe. Angeforderte 75/100/200 % werden inklusive tatsächlicher screenangepasster Größe protokolliert. Eine auf 75 % eingepasste Prüfung ist kein physischer 200-%-Mausnachweis. Separater Screenshot-/Layouttest deckt die vollständige Größe ab. Keine manuelle Studio-One-Mausprüfung behauptet.

Windows und Linux werden mit pluginval Strictness 8 geprüft; ASan/UBSan umfasst portable DSP- und Integrationstests. Originalprotokolle der neuen Fassung unter `docs/validation/0.4/`. Die [v0.3-Nachweise](TESTPROTOKOLL-0.3.md) und dortige Hörprüfung sind historische Grundlagen, keine vorgetäuschten neuen Hörtests.

## Stimmen, Klanggrenzen und Laufzeit

[Wirksamkeitsbericht](WIRKSAMKEIT.md): neue Vollkettenrenderings aus vier bekannten trockenen Referenzstimmen mit trockenem Signal und synthetischem Office-/Hall-Nachhall, fünf DE-REVERB-Stellungen, Standard- und Maximal-CLEAN/DYNAMICS, zusätzliche −12-dB-Eingänge sowie vier reale Raumstimmen. Original-R1-Vollkettenausgang wird für die Office-Standardfälle auf Bytegleichheit verglichen. Lautheitsangeglichene Hörbeispiele sind Hilfsmittel zur Abnahme, kein menschliches Hörurteil.

Die bekannte R1-Grenze bleibt: Leise Silben und Wortenden können bis zu 6 dB zusätzlich mit abgesenkt werden. Schwerpunkt Hallfahnen/Sustain; keine garantierte Trennung früher Reflexionen oder überlappender Raumanteile. Bereits trockene Sprache kann verändert werden. Kein Qualitätsgleichstand mit Accentize oder SPL behauptet. Die Aufnahmebandbreite des trockenen Referenzkorpus beträgt 8 kHz, echte Raumaufnahmen stammen aus einer physischen Raumsituation mit mehreren Stimmen.

Neue Offline-CPU-Probe über vollständige Stereo-Engine, 44,1/48/96/192 kHz, Blockgrößen 1/7/64/511/2048, DE-REVERB 0/100 %, bestehende Makros 100 %. CSV enthält mittlere Verarbeitungszeit und ungünstigsten gemessenen Block. Zwei Läufe, einmal unter paralleler Buildlast und einmal nach Abschluss lokaler Builds; Betriebssystemunterbrechungen bleiben möglich; die Ausreißer werden nicht verschwiegen. Kein Echtzeit-Dropout- oder Mikrofontest und keine Garantie für Aussetzerfreiheit auf Zielhardware. Pluginval und native Hostverarbeitung ergänzen den Stabilitätsnachweis.

Finale Klangabnahme, echte Studio-One-Projekte, Audiointerface-/Treiberbetrieb und Mikrofontest durch den Auftraggeber bleiben offen. Nach Auslieferung Entwicklungsstopp bis zur praktischen Rückmeldung. Stromclip-Release und Binärdateien unverändert.
