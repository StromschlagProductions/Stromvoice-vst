# Stromvoice De-Reverb LAB R1 · v0.1 DEV – Testprotokoll

Stand: 16.12.2026. Getesteter Code: `09689eb07016948d8da1bd3fea73850cb064d041`. Native Windows-x64- und Linux-VST3 aus [CI 49819877896](https://github.com/StromschlagProductions/Stromvoice-vst/actions/runs/49819877896), beide erfolgreich. Exakte Binärdatei, IDs und Fingerprints: [BUILDINFO.json](BUILDINFO.json).

## Zweck und Grenzen

Separates experimentelles Abhörplugin für den unveränderten breitbandigen R1-Ansatz `ProtectedSustain`. Keine Integration in Stromvoice v0.3 und keine neue Qualitätsfreigabe. Die [R1-Untersuchung](../dereverb/BERICHT.md), Hörbeispiele, Pegelvergleiche und dort dokumentierten ungeeigneten Fälle gelten weiterhin. Die Wirkung betrifft vor allem Ausklang/Sustain; eine zuverlässige Trennung überlappender Raumanteile während Sprache ist nicht belegt. Leise Sprache kann bis zu 6 dB mit abgesenkt werden. Keine Gleichwertigkeit mit Accentize oder SPL behauptet.

## Geprüfte Auslieferungsdatei

- Echte Windows-x64-PE-VST3, Version 0.1.0, eigener Name und eigene Controller-/Processor-IDs. Keine Ersetzung der Stromvoice-v0.3-VST3.
- Auf beiden CI-Systemen jeweils **170053 Prüfungen** am Processor/GUI und **170047 Prüfungen** durch Laden der tatsächlichen nativen VST3 bestanden. Die Anzahl enthält viele Einzelprüfungen pro Sample, keine ebenso große Zahl unabhängiger Hörfälle.
- Windows pluginval 1.0.4, Strictness 8: SUCCESS. Lokale Linux-VST3 mit pluginval Strictness 8: SUCCESS. Originalprotokolle unter [validation](validation/).
- Fünf GUI-Größen 75/100/125/150/200 % automatisch auf Layoutüberschneidungen geprüft und als PNG gespeichert. Windows 75 und 100 % zusätzlich visuell kontrolliert. Freie Skalierung und Versionsfußzeile `v0.1 DEV` vorhanden. Dies ersetzt keinen manuellen Maus-/Hosttest in Studio One.

## Transportlatenz und Signalpfad

Die unveränderte R1-Stufe schätzt aus aktueller und vergangener Energie, Pitch- und Hüllkurveninformation einen breitbandigen Faktor. Der vollständige bearbeitete Ausgang ist `y[n] = g[n] * x[n]`. Weder Audiowartefenster noch Lookahead, verzögerter Wet-Pfad oder Resynthese werden eingesetzt. Analysehistorie verzögert keine Audiosamples. Die 30-ms-Reglerglättung verändert den Faktor, nicht den Transport des Signals. REMOVED und BYPASS verwenden 5-ms-Überblendungen ohne Audioverzögerung.

Die native VST3 wurde bei tatsächlich wirksamer Absenkung geprüft: Jedes Ausgangssample bleibt das aktuelle Eingangssample mal begrenztem positivem Faktor (0,50118 bis 1), Stereo-Gegenphase bleibt erhalten. Der Test untersucht den gesamten aktiven Ausgang, nicht lediglich den ersten Impulsanteil. Hostmeldung ebenfalls 0 Samples. Weitere Block-/Sampleraten- und Vollkettennachweise stammen aus der ursprünglichen R1-Untersuchung; diese sind von den neuen Wrapperprüfungen zu unterscheiden.

Die bytegenaue Neutralität bei 0 % wurde in float32/64 bei 8/16/22,05/44,1/48/96/192/384 kHz und Blockgrößen 1/7/64/511/2048 geprüft, einschließlich negativem Nullwert und Subnormalwert. Aktiver nativer Sample-Test: 48 kHz, Block 257. Vollständiger Bypass nach Überblendung ebenfalls bytegleich. REMOVED liefert den entfernten Anteil ohne nachträgliche Verstärkung; bei 0 % ist er stumm. Zustandsspeicherung/-wiederherstellung geprüft. Unterstützte Buslayouts: Mono und Stereo; der ausführliche Sampletest verwendet Stereo.

## Echtzeit und offene praktische Abnahme

Der Prozesspfad nutzt fest dimensionierte Historie und atomare Parameterzugriffe; keine Datei-/Netzwerkzugriffe, keine blockierenden Locks und keine Hintergrunddienste. Die native Hostprüfung und pluginval enthalten Verarbeitungs-/Automations-/Stabilitätsprüfungen. CPU-Messungen und deren Ausreißer sind im ursprünglichen R1-Bericht dokumentiert; daraus folgt keine garantierte Live-Aussetzerfreiheit für dieses Plugin auf beliebiger Hardware. Keine neue CPU-Live-Messung am Mikrofon vorgenommen.

Noch offen: manuelle Klangabnahme, echte Mikrofon-/Treiberlatenz und Aussetzerprüfung im Zielhost, reale Mausbedienung und Kombination mit Stromvoice unter Alltagsbedingungen. Das LAB enthält selbst kein CLEAN, ENHANCE, DYNAMICS und keinen Low Cut. Der interne Einfügepunkt aus dem R1-Vollkettentest lässt sich mit zwei separaten VST3 nicht exakt nachstellen.

Alle vorhandenen Stromvoice-v0.3-Quellen, Assets, IDs und damaligen Downloaddateien sind gegen `1f058778ec45f12c22422a0560ebf41ed3adefba` unverändert geprüft. `Prototype.h` bleibt gegenüber dem ausgelieferten R1-Studienstand unverändert. Kein offizielles Release, kein Release-Tag. Nach dieser Hörtestausgabe Entwicklungsstopp bis zur praktischen Rückmeldung.
