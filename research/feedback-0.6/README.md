# Stromvoice v0.6 DEV · Methoden und Reproduktion

Dieser Ordner enthält ausschließlich generischen Forschungscode. Persönliche Aufnahme, Transkription, Profile, Zahlen und Hörvergleiche bleiben außerhalb des Repositorys im privaten lokalen Arbeitsbereich. Keine privaten Daten im Quellpaket. Keine subjektive Freigabe: direkte Audiowahrnehmung war in der Sitzung nicht verfügbar.

## Produktionsänderungen

Maßgeblich Source/VoiceEngine.h / VoiceAnalysis.h / VoiceCommon.h: Präsenz/Air begrenzt, Q1,5-De-Esser mit gemeinsamer relativer/absoluter Bedingung, zusätzliche Hintergrundreferenz, maximal9 dB unverändert. Lernmodell5, Schema5,38 Profilfelder. Alte Modell4-Profile behalten DYNAMICS und alle übrigen Werte bis auf konservative De-Esser-Ratio-/Markerbrücke. Alte States/gesamte v0.5-Engine sind eingefrorene Testfixtures; diese sind synthetisch beziehungsweise Code aus dem früheren öffentlichen Stand.

Optionale Frühkalibrierung nur bei wiederholt ausreichenden stabilen normalen Sprachdaten. Die endgültige konservative Prüfung schließt bei zwei öffentlichen Sprachtests nach18 s ab und nutzt bei zwei weiteren die vollen25 s. Das ist keine Garantie für jede kurze Aufnahme. Renderer `learn-full` erzwingt diagnostisch das bisherige25-s-Fenster, ohne zusätzlichen Hostparameter. Das Werk benötigt kein LEARN.

CMake mit AUDIO_DSP_ONLY baut RenderSpeech, RenderBaseline05 und portable Tests. Für öffentliche Sprachprüfungen:

```
python tools/practical_qa.py CORPUS RenderSpeech QA 48000
python tools/feedback_hifi_qa.py LIBRITTS_SELECTED RenderSpeech QA24
```

Python-Abhängigkeiten in tools/requirements-qa.txt, nicht Plugin-Laufzeit. Quellpfade/Hashes/CC-BY-Lizenzen der vier öffentlichen Stimmen in docs/validation/0.6/practical-results.json und deess-24k.json sowie research/feedback-0.5/sources. Die24-kHz-Trainings-/Prüfäußerungen sind verschieden, nur das Training kann wiederholt werden. Die kurzen privaten Wiederholungsdiagnosen sind ausdrücklich kein unabhängiger Training/Test-Nachweis und werden hier nicht veröffentlicht.

## Verworfene Hallprototypen

```
c++ -O3 -std=c++17 -I Source research/feedback-0.6/render.cpp -o sustain
c++ -O3 -std=c++17 -I Source research/feedback-0.6/predict.cpp -o predict
```

Aufruf jeweils IN.f32 OUT.f32 SAMPLERATE MODE AMOUNT REMOVED.f32. Sustain-Modi broadband/multiband; Vorhersage-Modi unprotected/protected. Nur isolierte Untersuchung, keine zusätzlichen Produktvarianten und keine Einbindung in CMake-Pluginziele.

SustainPrototype.h: pegelunabhängiger Fast-/Slow-Abklingvergleich, Attack-/Onset-Schutz, Breitband beziehungsweise komplementäre erste Ordnung bei500/3200 Hz, aktuelle Samples plus kausale Filterzustände. Beim Einheitsgain exakter aktueller Eingang. Maximal6 dB, tiefer Mehrbandzweig3 dB. Es wird nicht auf zukünftige Fenster gewartet.

DelayedPredictionPrototype.h: normalisierte LMS-Vorhersage aus vergangenen Samples,5-ms-Vorhersageabstand,12-ms-Koeffizientenspanne. Ausgang enthält das aktuelle Sample abzüglich seiner Vorhersage. Keine verzögerte Resynthese, kein klassisches STFT-WPE mit Ausgangsfenster. Koeffizientensumme begrenzt0,8; optionaler einfacher Nulldurchgangsschutz. Das ist ein eigener diagnostischer Zeitbereichsversuch, kein behauptetes vollständiges WPE-Verfahren und keine Produktqualität.

Matrizen in docs/validation/0.6/sustain-rejected.json und prediction-rejected.json: vier reale öffentliche Stimmen, bekannte trockene Referenz, getrennte frühe/kleine/diffuse/lange synthetische RIRs.0/50/100 %, Phase/Filterwirkung nicht mit konstanter Transportlatenz verwechseln. Bei trockenem Nullsignal verursachen sehr kleine Nenner große relative dB-Werte; absolute Energie und tatsächliche Referenzänderung berücksichtigen.

Breitband-Sustain kann Fahnen senken, frühe Reflexionen bleiben weitgehend stehen; Mehrband ist nicht ausreichend besser und kann leise Enden verändern. Ungeschützte Vorhersage verändert auch trockene Stimme erheblich. Die Schutzvariante reduziert den Schaden, verliert dabei viel Nutzen und bleibt nicht hinreichend transparent. Zusätzlich lokal an der privaten Originalaufnahme verarbeitet, ohne Veröffentlichung. **Keine Übernahme dieser Varianten in den ausgelieferten Audiopfad. Kurzer/diffuser Raumhall bleibt ungelöst.**

## Native Windows-Diagnose und Messgrenzen

`RenderWindows` ist ein generischer kleiner Win64-VST3-Offline-Host, der die tatsächliche PE-DLL lädt, Mono-Busse aktiviert, einen kontrollierten JUCE-Raw-State über IBStream lädt, nach Warmup verarbeitet und den echten Component-State zurückliest. Aufruf: DLL IN.f32 OUT.f32 STATE.bin SAMPLERATE RESTORED_STATE.bin. Der VST3-SDK-Code ist im vollständigen JUCE-Quellbaum enthalten. Keine persönlichen Pfade oder Daten in diesem Werkzeug. Lokale Ausführung unter Wine ist eine echte Verarbeitung der Windows-DLL, aber keine Prüfung der jeweiligen DAW-Installation oder Auslösung der nativen LEARN-Taste. Diese Einschränkung wird ausdrücklich dokumentiert.

CPU-Rohdaten, native Tests, Null-Transportlatenz, Headroom und manuelle offene Abnahme in docs/TESTPROTOKOLL.md und WIRKSAMKEIT.md. Offline-Export-Lautheitsanpassung ist kein Plugin-Normalisierer. Eigenständiger Code AGPL-3.0; öffentliche Sprachquellen CC BY4.0, siehe bestehende Attribution. Keine proprietären Modelle/Algorithmen und keine Gleichwertigkeit mit Accentize/SPL. Kein offizielles Release/Tag; Entwicklungsstopp nach Auslieferung bis zur praktischen Rückmeldung.
