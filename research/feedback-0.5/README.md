# Stromvoice v0.5 DEV · Untersuchung und Reproduktion

Ausgangsstand dev/0.4,20391a9a301f029c8dd284c8c08fdd3de5bf24dd. Finaler nativer Build a98682cafc5033a232a080d2426c4f7074ab9c5e. Der Linux-Renderer wurde nach dem letzten ausschließlich kommentierenden Source-Update erneut gebaut und ist byteidentisch mit dem Renderer sämtlicher kanonischer Vergleiche (SHA2566afcb9d13be704cb1b12a10a16b5d8fd7c104574eeeb6184f943ec36145ff9be). Kein subjektives Hörurteil oder Erfolg am konkreten Auftraggeberfall; dessen Aufnahme fehlt.

## Reproduzieren

CMake mit AUDIO_DSP_ONLY baut RenderSpeech, RenderBaseline04, EchoLearnTests, DereverbIntegrationTests und DSPTests. Die v0.4-Engine ist als eingefrorene Testfixture enthalten. Python-Abhängigkeiten in tools/requirements-qa.txt ausschließlich für Offline-Auswertung; matplotlib3.10.8 zusätzlich für optionale Abbildungen. Niemals Python/Datei-I/O im Plugin-Callback.

Die tools/feedback_*.py-Dateien nennen ihre Argumente im Kopf. Empfohlene Reihenfolge:

```
python tools/practical_qa.py CORPUS RenderSpeech QA/practical-verified 48000
python tools/feedback_rooms_qa.py CORPUS RenderSpeech RenderBaseline04 QA/rooms-verified
python tools/feedback_hifi_qa.py SELECTED_LIBRITTS RenderSpeech QA/hifi-verified
python tools/feedback_deess_baseline.py SELECTED_LIBRITTS RenderBaseline04 QA/hifi-verified
python tools/feedback_extra_qa.py CORPUS RenderSpeech RenderBaseline04 REAL_ROOM QA/extra-verified
python tools/feedback_clean_timing.py RenderBaseline04 RenderSpeech QA/timing-verified
python tools/feedback_clean_real.py CORPUS RenderSpeech RenderBaseline04 QA/clean-real-verified
python tools/feedback_room_deess.py SELECTED_LIBRITTS RenderSpeech QA/room-deess-verified
```

CORPUS ist der entpackte LibriSpeech/test-clean-Ordner. Je sechs erste sortierte FLACs der Stimmen6930/1320/260/5639; konkrete Dateinamen/Hashes in docs/validation/0.5/practical-results.json. LibriTTS-24-kHz-Dateien exakt nach sources/libritts/sources.json aus dem dort genannten OpenSLR60-test-clean-Archiv extrahieren, ohne die ursprüngliche Reihenfolge erneut auszuwählen. SELECTED_LIBRITTS enthält audio/SPEAKER/*.wav und sources.json. Vollarchiv SHA256234ea5b25859102a87024a4b9b86641f5b5aaaf1197335c95090cde04fe9a4f5; offizieller OpenSLR-MD5 überprüft. Auswahl: sechs Dateien je derselben vier Stimmen, damit keine acht unabhängigen Sprecher behauptet werden. Echtes8–11,5-kHz-Material gegenüber den8-kHz-begrenzten LibriSpeech-Dateien; keine20-kHz-Originalbandbreite behauptet.

REAL_ROOM enthält die acht in sources/physical-room-sources.json genannten BUT-ReverbDB-Dateien. Download/Extraktion auch über research/dereverb/fetch_room.py möglich. Vier zusätzliche Stimmen aus **einem** physischen Raum, Lautsprecher-Replay realer Raumaufnahmen, keine neuen menschlichen Live-Mikrofonaufnahmen. Ein kontinuierlich zusammengesetztes Signal: erste25 s LEARN, danach mindestens2 s Filter-Warmup vor dem Hörausschnitt. Kein entsprechender trockener Referenzkanal für diese Aufnahme.

tools/feedback_cpu.cpp separat mit `c++ -O3 -std=c++17 -pthread -I Source tools/feedback_cpu.cpp -o benchmark` bauen. Vollständige CPU-CSV einschließlich ungünstiger Callbacks bleibt erhalten. Shared-Cloud-Wallclock ist kein Echtzeit-Interface-Nachweis. Abbildungen mit tools/feedback_plots.py aus den gelieferten JSON-Dateien erzeugen.

## Verworfene Verfahren und Grenzen

Zuerst wurde die bestehende breitbandige, sprachgeschützte Sustain-Bearbeitung gegen den neuen Ansatz verglichen. Ihre v0.4-Implementierung bleibt nur für reproduzierbare Vergleiche erhalten; mehr Absenkung ohne bessere Trennung würde leise Stimme schneiden. Frühere Mehrbandvarianten und die Entscheidung gegen deren Einbau stehen unverändert in research/dereverb/BERICHT.md. Sie wurden hier nicht als neu bestandene Untersuchung ausgegeben.

sparse_echo.py / run_echo.py sind der verworfene laufend adaptive Sparse-Prädiktor: vergangenheitsbasiert, aber auf trockener stimmhafter Sprache falsche Pitch-/Echozuordnung. Beispielsweise Stimme6930 erzeugt auf trockenem Material einen Fehler von−12,94 dB relativ zur Referenz. Hörbeispiel im Limits-Paket. Diesen Code nicht als Echtzeit-Plugin bauen; die Python-Auswertung beweist keine Callback-CPU-Eignung.

learn_echo.py dokumentiert den frühen Offline-Festmodell-Versuch, noch ohne sämtliche abschließenden Schutzprüfungen. Maßgeblich sind Source/VoiceEcho.h und die finalen QA-Dateien. rejected/PeriodicFalsePositive.h ist die verworfene C++-Zwischenfassung, die einen gehaltenen55-Hz-Vokal-Proxy fälschlich als36,35-ms-Echo qualifizierte. Abschließende Periodizitäts-/Stabilitätsprüfungen verwerfen55/110/220-Hz-Proxys, bewegte Verzögerung und7-ms-Fälle; Tests samt Log enthalten. Ein bestandenes endliches Testset ist keine Garantie gegen alle falschen Echos.

Die feste Inverse ist bei passendem31-/65-ms-Einzelecho wirksam, aber empfindlich gegen eine spätere Änderung des akustischen Wegs. Schon31→31,2 ms verschlechtert die Rekonstruktion; trockenes Material mit einem alten Raummodell kann neue Echos bekommen. Diese tatsächlichen Fehlfälle sind im Limits-Paket und im Bericht enthalten. Deshalb Standard0, ausdrückliche Qualifikation, keine Gate-Ausweichlösung und neue Kalibrierung nach Raum-/Positionswechsel. Allgemeiner kurzer/diffuser Hall bleibt ungelöst.

## Quellen und Bearbeitung

LibriSpeech/OpenSLR12: Vassil Panayotov, Guoguo Chen, Daniel Povey, Sanjeev Khudanpur, LibriVox-basierte Sprachaufnahmen, CC BY4.0 (https://www.openslr.org/12/ und https://creativecommons.org/licenses/by/4.0/). LibriTTS/OpenSLR60: Heiga Zen et al., Google LLC2019, CC BY4.0; Original-Lizenz/README und Dateimanifest in sources/libritts. BUT Speech@FIT/BUT ReverbDB2018: Apache2.0 zusätzlich zum LibriSpeech-Quellmaterial; Originaltexte im Hörpaket unter research/dereverb/fixtures, Quellen https://merlin.fit.vutbr.cz/ReverbDB/ und https://arxiv.org/abs/1811.06795 .

Änderungen: Resampling auf44,1/48/96 kHz; Auswahl kurzer Ausschnitte; deterministisch hinzugefügte Einzelreflexionen und synthetische diffuse RIRs; eigene DSP-Verarbeitung; bei CLEAN künstliches Rauschen/Rumpeln, Endenausblendungen und ausdrücklich synthetische160-ms-Atem-Proxys; gekennzeichnete Differenzsignale, skalarer Lautheitsabgleich und gemeinsamer Headroom. Änderungen sind keine neuen Originalpersonenaufnahmen. Keine Stimme synthetisch imitiert. Reale Quellen englisch, keine deutsche Sprach-/Flüster-/manuelle Phonemabnahme. Audio nur in gesonderten Hörpaketen, nicht als Plugin-Laufzeitdaten oder im Quellpaket.

Eigenständiger DSP/Forschungscode AGPL-3.0 wie das Hauptprojekt. Keine fremden Algorithmen, proprietären Modelle oder Produktgleichwertigkeit übernommen. DEV ohne Release/Tag; nach Auslieferung Entwicklungsstopp bis zur praktischen Rückmeldung.
