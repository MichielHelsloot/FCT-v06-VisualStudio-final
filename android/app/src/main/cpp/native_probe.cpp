#include <jni.h>
#include <android/log.h>
#include "demo_engine.hpp"

namespace {
DemoEngine& engine(jlong handle) {
    return *reinterpret_cast<DemoEngine*>(handle);
}
void report(JNIEnv* env, const std::exception& error) {
    env->ThrowNew(env->FindClass("java/lang/IllegalStateException"), error.what());
}
}

extern "C" JNIEXPORT jlong JNICALL
Java_org_weirdmagic_fct_MainActivity_createEngine(JNIEnv* env, jobject, jstring directory) {
    const char* path = env->GetStringUTFChars(directory, nullptr);
    if (!path) return 0;
    std::string assetDirectory(path);
    env->ReleaseStringUTFChars(directory, path);
    try {
        auto instance = std::make_unique<DemoEngine>(assetDirectory);
        instance->reset(true);
        return reinterpret_cast<jlong>(instance.release());
    } catch (const std::exception& error) {
        report(env, error);
        return 0;
    }
}

extern "C" JNIEXPORT void JNICALL
Java_org_weirdmagic_fct_MainActivity_destroyEngine(JNIEnv*, jobject, jlong handle) {
    delete reinterpret_cast<DemoEngine*>(handle);
}

extern "C" JNIEXPORT jint JNICALL
Java_org_weirdmagic_fct_MainActivity_renderAudio(JNIEnv* env, jobject, jlong handle, jshortArray output) {
    try {
        std::array<int16_t, 2048> pcm{};
        if (env->GetArrayLength(output) < 2048) return 0;
        auto frames = engine(handle).renderAudio(pcm.data(), 1024);
        env->SetShortArrayRegion(output, 0, frames * 2, pcm.data());
        return static_cast<jint>(frames);
    } catch (const std::exception& error) {
        report(env, error);
        return 0;
    }
}

extern "C" JNIEXPORT jint JNICALL
Java_org_weirdmagic_fct_MainActivity_renderVideo(JNIEnv* env, jobject, jlong handle, jlong sample, jintArray output) {
    try {
        std::array<uint32_t, 128000> pixels{};
        int height = 0;
        if (env->GetArrayLength(output) < 128000) return 0;
        engine(handle).renderVideo(static_cast<size_t>(sample), pixels, height);
        // The shared core supplies RGB; Android Bitmap requires opaque ARGB.
        std::array<jint, 128000> argb{};
        for (int i = 0; i < 320 * height; ++i)
            argb[i] = static_cast<jint>(pixels[i] | 0xff000000u);
        env->SetIntArrayRegion(output, 0, 320 * height, argb.data());
        return height;
    } catch (const std::exception& error) {
        report(env, error);
        return 0;
    }
}
