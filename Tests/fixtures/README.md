# v0.3 compatibility fixtures

`BaselineV03Engine.h`: exact `Source/VoiceEngine.h` at `1f058778ec45f12c22422a0560ebf41ed3adefba`, with only class/constructor renamed and a provenance comment prepended. Uses the shared analysis/filter/dynamics implementation, which remains unchanged. This freezes the prior audio path for byte-for-byte regression of the entire new engine at DE-REVERB 0, not a duplicate of the new stage.

`stromvoice-v03-state.bin`: actual raw processor state saved by the prior v0.3 `ProcessorTests` executable in `build-linux/calibration-fixture.bin` before the v0.4 rebuild. Contains the six original parameters, schema3/model3 calibration and UI width, without a De-Reverb parameter. Tests load these bytes in both the new processor and native VST3, after setting the new parameter nonzero, to verify explicit zero-default migration and preservation of old values/calibration.

No speech audio is stored in either fixture. AGPL-3.0, same authorship/license as Stromvoice.
