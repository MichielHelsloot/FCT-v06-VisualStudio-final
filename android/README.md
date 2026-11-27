# Android V0.7.1 audiovisual playback prototype

Open this directory in Android Studio using the committed Gradle wrapper. Requires JDK 17, SDK 35, NDK and CMake. ARM64, Android 10 minimum.

The shared C++ core generates PCM in real time. A dedicated producer thread feeds AudioTrack at 48 kHz stereo; a Canvas view presents RGB frames as opaque ARGB with nearest-neighbor scaling and a 4:3 viewport. Video follows the AudioTrack playback head. Independent core instances isolate mutable audio and video state. Anniversary edition is the default.

No network or external storage permission is required. Playback restarts after leaving and returning to the activity. No seek or edition controls yet. Audio routing, focus, latency, device underruns and full ending remain to be tested. This version has not been compiled or run on Android by the authoring assistant.

Device validation: opening music and video, palette and overlays, uninterrupted playback, video-to-starfield transition and crossfade, ending credits, background/foreground restart.
