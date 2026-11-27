# Timing and synchronization

Audio is generated as stereo signed 16-bit PCM at 48000 frames per second. Windows playback position is the visual clock.

The video refresh rate is 50.35 Hz and the starfield refresh rate is 49.851488 Hz. Tracker updates use nominal rates of 100 and 50 Hz respectively, while sample boundaries follow the reconstructed actual refresh rates.

The tracker accumulator uses integer arithmetic with scale 0x6666 and threshold 65536. At most one tracker tick is processed per update. The crossfade uses 256 steps; the ending fade uses 128 steps.

Seeking reconstructs tracker state from the start. The waveOut queue contains eight buffers of 2048 stereo frames. It is serviced by the Windows message loop, not a dedicated realtime thread.
