# Known limitations

- The tracker implements the effects required by the embedded songs, not a general-purpose S3M player.
- The mixer uses floating-point linear interpolation and simplified voice behaviour, not exact GF1 emulation.
- Seeking may briefly interrupt playback.
- Long GUI stalls may starve the Windows audio queue.
- Original and anniversary ending durations are separate reconstructed constants.
- Original asset redistribution and licensing permissions need confirmation before public release.
