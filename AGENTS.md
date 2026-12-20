# Vorgaben für die Download-Paketierung

Für künftige einzelne Windows-x64-VST3-Downloads gilt verbindlich: **Das ZIP enthält ausschließlich den vollständigen Ordner `Stromvoice.vst3/`.** Keine losen README-, Docs-, Assets-, Lizenz-, Screenshot-, Test- oder Builddateien neben diesem Ordner.

Rechtlich notwendige unveränderte Lizenz-/Copyrighttexte und Source-Verweise innerhalb des Bundles unter `Contents/Resources/Licenses/` ablegen; nicht ersatzlos entfernen. Das separate Source-ZIP bleibt vollständig einschließlich JUCE, Ressourcen, Lizenzen und Dokumentation. Screenshots und Prüfnachweise bei Bedarf separat veröffentlichen.

Bei der nächsten Release-Vorbereitung Paketwerkzeuge und Prüf-Gates auf die Regel umstellen und die ZIP-Root-Menge exakt auf `{Stromvoice.vst3}` prüfen. Alte 1.0-Werkzeugannahmen über lose Root-Dateien nicht übernehmen. Bereits veröffentlichte Tags und Assets, besonders v1.0, dafür nicht verändern oder erneut veröffentlichen. Keine DSP-/ID-/Zustandsänderungen wegen der Paketstruktur.

Vollständiger Standard: [PAKETIERUNG.md](https://github.com/StromschlagProductions/Stromvoice-vst/blob/release/1.0/docs/PAKETIERUNG.md). Die Regel gilt für einzelne Plugin-Installationspakete, nicht für das vollständige Source-ZIP oder das getrennte Hörspiel-Bundle.
