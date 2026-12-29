#include "../core-host/session/synthetic.h"
#include <jni.h>

#ifdef __ANDROID__
#include <android/native_window_jni.h>
int present(ANativeWindow* window, unsigned frame) noexcept;
#endif

namespace {
raven::Sessions sessions;
}

extern "C" JNIEXPORT jlong JNICALL
Java_io_github_ghostpunishr_ravenretro_SyntheticHost_create(JNIEnv*, jobject) noexcept {
    return sessions.create();
}

extern "C" JNIEXPORT jint JNICALL Java_io_github_ghostpunishr_ravenretro_SyntheticHost_setRunning(
    JNIEnv*, jobject, jlong id, jboolean running) noexcept {
    auto* session = sessions.find(id);
    if (!session)
        return -1;
    session->set_running(running == JNI_TRUE);
    return 0;
}

extern "C" JNIEXPORT jint JNICALL
Java_io_github_ghostpunishr_ravenretro_SyntheticHost_state(JNIEnv*, jobject, jlong id) noexcept {
    const auto* session = sessions.find(id);
    return session ? static_cast<int>(session->running) : -1;
}

extern "C" JNIEXPORT jint JNICALL
Java_io_github_ghostpunishr_ravenretro_SyntheticHost_close(JNIEnv*, jobject, jlong id) noexcept {
    auto* session = sessions.find(id);
    if (!session)
        return -1;
    *session = {};
    return 0;
}

#ifdef __ANDROID__
extern "C" JNIEXPORT jint JNICALL Java_io_github_ghostpunishr_ravenretro_SyntheticHost_render(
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
