#include "../core-host/session/synthetic.h"
#include <jni.h>

#ifdef __ANDROID__
#include <android/native_window_jni.h>
int present(ANativeWindow* window, unsigned frame) noexcept;
#endif

namespace {
corvusretro::Sessions sessions;
}

extern "C" JNIEXPORT jlong JNICALL
Java_io_github_corvussoftware_corvusretro_SyntheticHost_create(JNIEnv*, jobject) noexcept {
    return sessions.create();
}

extern "C" JNIEXPORT jint JNICALL
Java_io_github_corvussoftware_corvusretro_SyntheticHost_setRunning(JNIEnv*, jobject, jlong id,
                                                                   jboolean running) noexcept {
    auto* session = sessions.find(id);
    if (!session)
        return -1;
    try {
        return session->set_running(running == JNI_TRUE) ? 0 : -4;
    } catch (...) {
        return -4;
    }
}

extern "C" JNIEXPORT jint JNICALL
Java_io_github_corvussoftware_corvusretro_SyntheticHost_state(JNIEnv*, jobject, jlong id) noexcept {
    const auto* session = sessions.find(id);
    return session ? static_cast<int>(session->running()) : -1;
}

extern "C" JNIEXPORT jlong JNICALL
Java_io_github_corvussoftware_corvusretro_SyntheticHost_frame(JNIEnv*, jobject, jlong id) noexcept {
    const auto* session = sessions.find(id);
    return session ? static_cast<jlong>(session->frame) : -1;
}

extern "C" JNIEXPORT jint JNICALL
Java_io_github_corvussoftware_corvusretro_SyntheticHost_close(JNIEnv*, jobject, jlong id) noexcept {
    auto* session = sessions.find(id);
    if (!session)
        return -1;
    session->close();
    return 0;
}

#ifdef __ANDROID__
extern "C" JNIEXPORT jint JNICALL Java_io_github_corvussoftware_corvusretro_SyntheticHost_render(
    JNIEnv* env, jobject, jlong id, jobject surface) noexcept {
    const auto* session = sessions.find(id);
    if (!session)
        return -1;
    if (!surface)
        return -2;

    auto* window = ANativeWindow_fromSurface(env, surface);
    if (!window)
        return -2;
    const auto result = present(window, session->frame);
    ANativeWindow_release(window);
    return result;
}
#endif
