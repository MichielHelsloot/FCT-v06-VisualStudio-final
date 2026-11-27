# Android V0.7.0 native-core probe

Open this directory as a Gradle project in Android Studio. Requires JDK 17, SDK 35, Android NDK and CMake. The initial Gradle plugin version is 8.7.3; use compatible Gradle 8.9. No wrapper binaries are committed yet.

The application copies the existing assets to private app storage and invokes the shared C++ core through JNI. It generates one PCM block and one video frame, then displays the counts. It does not yet play audio or display the demo.

No network permission or external storage permission is required. ARM64 only, Android 10 minimum. Anniversary mode is the default.

Build and device execution have not yet been tested. Next steps: AAudio buffered output, audio-clock-driven OpenGL ES presentation, lifecycle and touch controls.
