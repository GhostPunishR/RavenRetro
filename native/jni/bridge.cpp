#include "abi_probe.h"
#include <jni.h>

int vulkan_probe() noexcept;
int audio_probe() noexcept;

static_assert(__cplusplus > 202302L);

extern "C" JNIEXPORT jintArray JNICALL
Java_io_github_corvussoftware_corvusretro_NativeBridge_probe(JNIEnv* env, jobject) noexcept {
    const jint codes[] = {abi_probe(), vulkan_probe(), audio_probe()};
    auto result = env->NewIntArray(3);
    if (result != nullptr) {
        env->SetIntArrayRegion(result, 0, 3, codes);
    }
    return result;
}
