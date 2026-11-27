F.C. TWENTE v0.6 - Windows integration test
Open FCT.vcxproj in Visual Studio, select Release x64, Build, then F5.
Extract into a NEW folder; preserve the v0.5.1 reference.
No installer, downloads, admin permissions or security changes required.
The existing project post-build step copies the FLAT and S3M assets into bin/Release/assets.
Audio is generated incrementally from the two S3M trackers and software mixer.
Eight 2048-frame waveOut buffers are replenished by the GUI loop (~341 ms maximum queued audio).
Audio device position drives the existing v0.5.1 video renderer.
Space pause, R restart, arrows +/-5s, F2 starfield, F3 edition, F11 fullscreen, Esc exit.
Seeking resets tracker state and renders/discards preceding audio; long seeks may briefly stall the GUI.
Portable core tested on Linux for both editions. Windows compilation, audio queue behavior and Smart App Control acceptance remain untested.
The software mixer approximates GF1 behavior; it is not a cycle-accurate emulator.
