# PLAYMATE 32! reconstruction

Each Tracker owns its order, row, tick, effect memory and voice state. The S3M loader reads instrument and pattern parapointers in 16-byte units. Packed pattern events contain optional note/instrument, volume and command fields.

Supported commands: A speed, B order jump, D volume slide, F pitch slide up, G tone portamento, O sample offset, Q retrigger, SD note delay and X pan. This is a subset implementation. Retrigger volume behaviour and pan are approximations.

The period table comes from flattened image offset 0x1816CC. The update accumulator uses integer arithmetic; do not replace it with a floating-point timer or a catch-up loop without regression testing.

PLAYMATE controls voices. The separate software mixer replaces GF1 hardware playback.
