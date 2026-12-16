# Lizenzen und Herkunft

- Stromvoice-Code: AGPL-3.0, siehe LICENSE.
- LIVE SERIES-Komponenten, Original-Logo, Palette, Look-and-Feel und Skalierungsarchitektur aus StromschlagProductions/Stromclip-vst, Release `v1.0`, Commit `1dbd5a908664a2178f76e49331c991c08dc03e85`, AGPL-3.0. Das Referenzrepository wurde nicht geändert. Logo ursprünglich aus Gale-vst `docs/logo-dunkel.png`, Commit `3c2242fbf2677ddc45b1d9e7865f9e4f9d69d786`. Markenrechte bleiben beim Rechteinhaber.
- JUCE 8.0.9, Commit `f72bad64d29715216226685810c5196bd0d79d77`: AGPLv3/commercial, hier AGPLv3-Option. Vollständige Lizenztexte und eingebundene Bibliotheken unverändert im Quellpaket `third_party/JUCE`.
- VST3-SDK im JUCE-Baum: Steinberg Media Technologies, GPLv3-Lizenzhinweise dort unverändert; VST ist eine Marke der Steinberg Media Technologies GmbH.
- Originales Lucide-Produktsymbol `mic.svg`, Commit `bc3f40176b3c9a1a1a926652a1c4de414d8d6356`, ISC, siehe Assets/LUCIDE-LICENSE. Als SVG im Konstruktor geladen; keine externe Laufzeitbibliothek. Die originale Herstellermarke bleibt daneben erhalten.
- RBJ-Audio-EQ-Cookbook: öffentlich dokumentierte biquad-Formeln als mathematisches Verfahren eigenständig implementiert. Keine proprietären DSPs übernommen. Hüllkurven, Kennlinien, Radix-2-FFT und statistische Analyse sind eigene Implementierungen.
- pluginval 1.0.4 (Tracktion, GPL-3.0) ausschließlich externes Prüfwerkzeug; nicht in das Plugin eingebunden.

- Produkttitel: unverändertes Microsoft Selawik Bold 1.01 (`Assets/fonts/selawkb.ttf`), Copyright 2015 Microsoft Corporation, Reserved Font Name Selawik, SIL Open Font License 1.1. Vollständige Lizenz in Assets/fonts/OFL.txt; Herkunft und Hashes in Assets/fonts/ORIGIN.md. Schriftdatei und Lizenz werden in Quell- und Binärpaket mitgeliefert.
- Offline-Sprachvergleich: LibriSpeech / OpenSLR SLR12, CC BY 4.0, Vassil Panayotov, Daniel Povey et al., abgeleitet aus LibriVox-Hörbüchern. Audio ausschließlich im separaten, entsprechend attribuierten A/B-Testpaket; nicht im Plugin und nicht im Quellpaket. Quellen/Hashes in docs/practical-results.json.
- NumPy (BSD), SciPy (BSD), SoundFile (BSD), pyloudnorm (MIT) und pystoi (MIT) sind ausschließlich externe Offline-Prüfwerkzeuge; sie werden nicht in das Plugin eingebunden oder in den Downloadpaketen als Bibliotheken verteilt.

- v0.5-Hörprüfung zusätzlich LibriTTS / OpenSLR60, Heiga Zen et al., Google LLC2019, CC BY4.0; Original-Lizenz/README und konkrete Quelldatei-Hashes in research/feedback-0.5/sources/libritts. Gleiche vier Referenzstimmen, weitere24-kHz-Aufnahmen; getrenntes Hörpaket, keine Audio-Laufzeitdaten. BUT ReverbDB, BUT Speech@FIT2018, Apache2.0 plus LibriSpeech-Attribution für das Sprachmaterial; Originaltexte in research/dereverb/fixtures. Bearbeitung/Quellen und zusätzliche vier Stimmen aus einem physischen Raum in research/feedback-0.5/README.md.

- v0.6-Forschung: eigenständige kausale Hüllkurven-/komplementäre Filter-/normalisierte LMS-Implementierungen; isolierte, verworfene Prototypen nicht in der Produktverarbeitung verknüpft. Persönliche Diagnosedaten und lokale Transkription werden nicht öffentlich verteilt und sind keine Plugin-Laufzeitdaten. Öffentliche Sprachquellen/Attribution wie oben und in den QA-Manifesten.
