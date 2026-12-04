#include <jni.h>
#include <android/log.h>
#include <atomic>
#include <mutex>
#include <pl/Mod.hpp>
#include <pl/ModMenu.hpp>
#include <pl/Input.hpp>

namespace {
constexpr char TAG[] = "JavaTouch";
constexpr char MODULE_ID[] = "javatouch.direct_camera";
std::atomic_bool g_enabled{false};
JavaVM* g_vm = nullptr;
std::mutex g_touchMutex;
bool g_tracking = false;
int g_pointer = -1;
float g_lastX = 0.0f, g_lastY = 0.0f;

void sendLookDelta(float dx, float dy) {
    if (!g_vm) return;
    JNIEnv* env = nullptr;
    bool attached = false;
    jint state = g_vm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6);
    if (state == JNI_EDETACHED) {
        if (g_vm->AttachCurrentThread(&env, nullptr) != JNI_OK) return;
        attached = true;
    } else if (state != JNI_OK || !env) {
        return;
    }

    jclass cls = env->FindClass(
        "org/levimc/launcher/core/mods/inbuilt/nativemod/PojavControlsMod");
    if (cls) {
        jmethodID method = env->GetStaticMethodID(cls, "nativeSendLookDelta", "(FF)V");
        if (method) env->CallStaticVoidMethod(cls, method, dx, dy);
        if (env->ExceptionCheck()) {
            env->ExceptionDescribe();
            env->ExceptionClear();
        }
        env->DeleteLocalRef(cls);
    } else if (env->ExceptionCheck()) {
        env->ExceptionClear();
    }

    if (attached) g_vm->DetachCurrentThread();
}

bool onTouch(const pl::input::TouchEvent& event) {
    if (!g_enabled.load(std::memory_order_relaxed)) return false;

    constexpr int ACTION_DOWN = 0;
    constexpr int ACTION_UP = 1;
    constexpr int ACTION_MOVE = 2;
    constexpr int ACTION_CANCEL = 3;

    float dx = 0.0f, dy = 0.0f;
    bool shouldSend = false;
    {
        std::lock_guard<std::mutex> lock(g_touchMutex);
        if (event.action == ACTION_DOWN) {
            g_tracking = true;
            g_pointer = event.pointerId;
            g_lastX = event.x;
            g_lastY = event.y;
        } else if (event.action == ACTION_MOVE && g_tracking &&
                   event.pointerId == g_pointer) {
            dx = event.x - g_lastX;
            dy = event.y - g_lastY;
            g_lastX = event.x;
            g_lastY = event.y;
            shouldSend = (dx != 0.0f || dy != 0.0f);
        } else if (event.action == ACTION_UP || event.action == ACTION_CANCEL) {
            if (event.pointerId == g_pointer) {
                g_tracking = false;
                g_pointer = -1;
            }
        }
    }
    if (shouldSend) sendLookDelta(dx, dy);
    return false; // Observe touch; do not block Minecraft's normal input.
}

void onToggle(std::string_view id, bool enabled) {
    if (id == MODULE_ID) {
        g_enabled.store(enabled, std::memory_order_relaxed);
        std::lock_guard<std::mutex> lock(g_touchMutex);
        g_tracking = false;
        g_pointer = -1;
        __android_log_print(ANDROID_LOG_INFO, TAG, "Java-like touch: %s",
                            enabled ? "ON" : "OFF");
    }
}

class JavaTouchMod {
public:
    bool load(pl::mod::ModContext& context) {
        g_vm = context.javaVm();
        pl::input::registerTouchCallback(onTouch);
        return pl::modmenu::ModuleBuilder(MODULE_ID, "Java-like Touch")
            .description("Direct camera touch: no added smoothing or inertia.")
            .defaultEnabled(false)
            .onToggle(onToggle)
            .registerModule();
    }
    bool enable(pl::mod::ModContext&) { g_enabled.store(true); return true; }
    bool disable(pl::mod::ModContext&) {
        g_enabled.store(false);
        std::lock_guard<std::mutex> lock(g_touchMutex);
        g_tracking = false;
        g_pointer = -1;
        return true;
    }
    bool unload(pl::mod::ModContext&) {
        g_enabled.store(false);
        return true;
    }
};
JavaTouchMod g_mod;
}
PL_REGISTER_MOD(JavaTouchMod, g_mod)
