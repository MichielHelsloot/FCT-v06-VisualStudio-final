# Architecture

The 2026 port reconstructs the behaviour of the 1996 DOS demo. It is not the original source code.

- decoder.hpp: indexed video frame reconstruction.
- effects.hpp: scene records, overlays and palette transitions.
- starfield.hpp: software model of VGA scrolling and star projection.
- playmate.hpp: S3M parsing, tracker timing and voice control.
- software_mixer.hpp: modern replacement for GF1 sample playback and mixing.
- demo_engine.hpp: portable sequencing and audio generation.
- audio.hpp: Windows waveOut buffering and playback clock.
- main.cpp: Windows input, presentation and lifecycle.

The Windows adapter currently duplicates some visual sequencing from DemoEngine. Consolidation is a future portability task, not part of this readability change.
