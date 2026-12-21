# v0.3 compatibility fixtures

`BaselineV03Engine.h`: exact `Source/VoiceEngine.h` at `1f058778ec45f12c22422a0560ebf41ed3adefba`, with only class/constructor renamed and a provenance comment prepended. Uses the shared analysis/filter/dynamics implementation, which remains unchanged. This freezes the prior audio path for byte-for-byte regression of the entire new engine at DE-REVERB 0, not a duplicate of the new stage.

`stromvoice-v03-state.bin`: actual raw processor state saved by the prior v0.3 `ProcessorTests` executable in `build-linux/calibration-fixture.bin` before the v0.4 rebuild. Contains the six original parameters, schema3/model3 calibration and UI width, without a De-Reverb parameter. Tests load these bytes in both the new processor and native VST3, after setting the new parameter nonzero, to verify explicit zero-default migration and preservation of old values/calibration.

No speech audio is stored in either fixture. AGPL-3.0, same authorship/license as Stromvoice.

## v0.4 reference

`v04/BaselineVoice{Common,Dynamics,Analysis,Engine}.h` freeze the complete portable engine at `20391a9a301f029c8dd284c8c08fdd3de5bf24dd`. Only namespace/include names changed. The identical legacy R1 helper in Source/VoiceDereverb.h is shared solely by reference tests/renderer, not by the new plugin. `tools/render_v04.cpp` reproduces the old offline CLI. DYNAMICS comparisons use this independent frozen implementation.

`stromvoice-v04-state.bin` is the actual v0.4 ProcessorTests state saved before the v0.5 rebuild (schema4/model3; existing De-Reverb value73). It is loaded as bytes to verify retained automation, DYNAMICS calibration and safe absence of an invented echo model.

## v0.7-Zustand

`stromvoice-v07-state.bin`: unveränderte synthetische Kalibrierung aus dem tatsächlich gebauten v0.7-ProcessorTests (Build `6f93384c2cddf9f794fbd93f1f1a74348ca6bc39`, schema5/model6), vor dem v0.8-Neubau gesichert. Prüft Übernahme aller sieben Parameter und übriger Kalibrierdaten sowie gezielte Frequenzmigration für Natural. Enthält keine Sprachaufnahme.

## v1.0-Referenz und Zustand

`v10/Baseline10Voice*.h` enthält den unveränderten portablen DSP vom offiziellen Commit361c78e, nur Namespace/Includes für unabhängige Gegenprüfung umbenannt. Rücktransformation und ursprüngliche Hashes werden im Release-Gate geprüft. `stromvoice-v10-state.bin` wurde durch die unveränderte offizielle Windows-DLL1.0 unter Wine gespeichert, ausschließlich mit synthetischem500-Hz-Signal und vorhandenem synthetischem Profil als Eingabe. Schema5/Modell7, sieben Parameter und Fenstergröße; keine persönliche Aufnahme. Neue Prozessor-/native VST3-Tests laden diese tatsächlichen Bytes und prüfen Broadcast AUS sowie Profil-/Parameter-/Fenstererhalt.
