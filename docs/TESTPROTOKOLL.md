# Stromvoice 1.0 · Release-Prüfplan und veröffentlichter Nachweis

Die vorhandenen nativen Windows-/Linux-/Sanitizer-Prüfungen werden am exakten Release-Produktstand erneut ausgeführt. Dazu gehören die bestehenden DSP-, Prozessor-, Zustands-, Migrations-, GUI-, Latenz-, Skalierungs-/Recall- und Pluginval-Prüfungen. Kein fachlicher Test wird wegen der Veröffentlichung abgeschwächt. Die tatsächlichen Logs und Messergebnisse werden beiden Paketen beigelegt.

Der autoritative [abgeschlossene Release-Testbericht](https://github.com/StromschlagProductions/Stromvoice-vst/releases/download/v1.0/Stromvoice-v1.0-Testprotokoll.md) und die [Buildinformationen](https://github.com/StromschlagProductions/Stromvoice-vst/releases/download/v1.0/Stromvoice-v1.0-BUILDINFO.json) enthalten den tatsächlich getesteten Commit, den vollständigen nativen Validierungslauf, Binärhash und unveränderte Quellreferenzen. Veröffentlichung erst nach vollständigem Erfolg von Windows, Linux und Sanitizers, Archivprüfung und visueller Kontrolle der nativen Windows-Aufnahmen. Ausgangsstand: `dev/0.8` / `3f69bbd99703c66192444957442c68e2ed5560c5`.

Der Nutzer hat den Entwicklungsstand praktisch abgenommen. Eine zusätzliche durch den Agenten durchgeführte Studio-One-Sitzung wird nicht behauptet. Historische Protokolle stehen unter docs/history sowie in ihren ursprünglichen Versionsbranches.
