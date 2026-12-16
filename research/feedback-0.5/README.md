# Stromvoice v0.5 feedback investigation

The production implementation is Source/VoiceEcho.h. It learns a bounded, fixed single-echo inverse from independent past windows of the ordinary25s LEARN input, after the selected fourth-order low cut. Main audio is never held for those windows. No proprietary algorithm/model was used.

The rejected candidate in rejected/PeriodicFalsePositive.h is retained solely for reproducibility: it could identify periodic held-voice harmonics as a room echo. The final implementation expands pitch protection, accounts for pitch-grid uncertainty at higher multiples, rejects uncertain/moving delays and calibrates from the actual post-low-cut signal. Tests/EchoLearnTests.cpp includes the regression with55/110/220Hz harmonic vowel proxies, dry aperiodic material, signed discrete echoes and a moving delay.

An earlier continuously updated, past-only sparse predictor is also documented in the final investigation report: it reduced artificial single echoes but damaged dry speech and gave little diffuse-room improvement. It is not part of the plugin. A pure stronger sustain/gate setting was not accepted as a solution.

Final reports, listening comparisons and explicit failure cases will be linked from the main README and docs/TESTPROTOKOLL.md. No subjective listening acceptance or solution of the customer's unprovided recording is claimed.
