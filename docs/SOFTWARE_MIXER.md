# Software mixer

The modern mixer reads tracker voice state, advances fractional sample positions, wraps loops, interpolates adjacent samples and accumulates stereo output in voice order. It uses 48 kHz output, 0–64 volume and 0–15 pan.

The period clock constant is retained from the validated reconstruction. This is not a verified GF1 register-level or DAC model. Preserve arithmetic order during readability changes.
