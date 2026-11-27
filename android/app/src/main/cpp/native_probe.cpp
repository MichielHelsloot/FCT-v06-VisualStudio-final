#include <jni.h>
#include "demo_engine.hpp"

extern "C" JNIEXPORT jstring JNICALL
Java_org_weirdmagic_fct_MainActivity_probeCore(JNIEnv* env, jobject, jstring directory) {
    const char* path = env->GetStringUTFChars(directory, nullptr);
    if (!path) return nullptr;
    std::string assetDirectory(path);
    env->ReleaseStringUTFChars(directory, path);
    try {
        DemoEngine engine(assetDirectory);
        engine.reset(true);
        std::array<int16_t, 2048> pcm{};
        auto frames = engine.renderAudio(pcm.data(), pcm.size()/2);
        std::array<uint32_t, 128000> pixels{};
        int height = 0;
        engine.renderVideo(0, pixels, height);
        std::string status = "WEIRD MAGIC - Android V0.7.0\nNative core initialized\nPCM frames: "
            + std::to_string(frames) + "\nVideo height: " + std::to_string(height);
        return env->NewStringUTF(status.c_str());
    } catch (const std::exception& error) {
        return env->NewStringUTF(error.what());
    }
}
