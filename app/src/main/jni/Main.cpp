#include <pthread.h>
#include <unistd.h>
#include <jni.h>

#include "Includes/obfuscate.h"
#include "Includes/Logger.h"

namespace ToastLength {
inline const int LENGTH_LONG = 1;
inline const int LENGTH_SHORT = 0;
}

#include "Menu/Setup.h"
#include "Sybo.h"

// The menu and preference lists are supplied by the SYBO module.  In
// particular, the old template's IDs 0-9 and Corgi/Jacat hooks are not used
// for this game version.
jobjectArray GetFeatureList(JNIEnv *env, jobject context) {
    (void)context;
    return SyboGetFeatureList(env);
}

jboolean IsGameLibLoaded(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return SyboIsGameLibLoaded() ? JNI_TRUE : JNI_FALSE;
}

// Keep this function signature and RegisterPreferences descriptor unchanged:
// Preferences.java declares Changes(Context,int,String,int,boolean,String).
void Changes(JNIEnv *env, jclass clazz, jobject context, jint featNum,
             jstring featName, jint value, jboolean booleanValue, jstring str) {
    (void)clazz;
    (void)featName;
    SyboChangeFeature(env, context, featNum, value, booleanValue, str);
}

void *SyboThread(void *) {
    while (!SyboIsReady()) {
        SyboInitialize();
        if (!SyboIsReady()) sleep(5);
    }
    return nullptr;
}

void StartSyboThreadImpl() {
    pthread_t thread;
    if (pthread_create(&thread, nullptr, SyboThread, nullptr) == 0) {
        pthread_detach(thread);
    }
}

void StartSyboThread() {
    // JNI_OnLoad is called once for this library.  Do not start IL2CPP work
    // from a library constructor, where Unity and JNI may not be ready yet.
    static pthread_once_t once = PTHREAD_ONCE_INIT;
    pthread_once(&once, StartSyboThreadImpl);
}

int RegisterMenu(JNIEnv *env) {
    JNINativeMethod methods[] = {
            {OBFUSCATE("Icon"), OBFUSCATE("()Ljava/lang/String;"), reinterpret_cast<void *>(Icon)},
            {OBFUSCATE("IconWebViewData"), OBFUSCATE("()Ljava/lang/String;"), reinterpret_cast<void *>(IconWebViewData)},
            {OBFUSCATE("IsGameLibLoaded"), OBFUSCATE("()Z"), reinterpret_cast<void *>(IsGameLibLoaded)},
            {OBFUSCATE("Init"), OBFUSCATE("(Landroid/content/Context;Landroid/widget/TextView;Landroid/widget/TextView;)V"), reinterpret_cast<void *>(Init)},
            {OBFUSCATE("SettingsList"), OBFUSCATE("()[Ljava/lang/String;"), reinterpret_cast<void *>(SettingsList)},
            {OBFUSCATE("GetFeatureList"), OBFUSCATE("()[Ljava/lang/String;"), reinterpret_cast<void *>(GetFeatureList)},
    };
    jclass clazz = env->FindClass(OBFUSCATE("com/android/support/Menu"));
    if (!clazz) return JNI_ERR;
    return env->RegisterNatives(clazz, methods, sizeof(methods) / sizeof(methods[0])) == 0
                   ? JNI_OK : JNI_ERR;
}

int RegisterPreferences(JNIEnv *env) {
    JNINativeMethod methods[] = {
            {OBFUSCATE("Changes"),
             OBFUSCATE("(Landroid/content/Context;ILjava/lang/String;IZLjava/lang/String;)V"),
             reinterpret_cast<void *>(Changes)},
    };
    jclass clazz = env->FindClass(OBFUSCATE("com/android/support/Preferences"));
    if (!clazz) return JNI_ERR;
    return env->RegisterNatives(clazz, methods, sizeof(methods) / sizeof(methods[0])) == 0
                   ? JNI_OK : JNI_ERR;
}

int RegisterMain(JNIEnv *env) {
    JNINativeMethod methods[] = {
            {OBFUSCATE("CheckOverlayPermission"), OBFUSCATE("(Landroid/content/Context;)V"),
             reinterpret_cast<void *>(CheckOverlayPermission)},
    };
    jclass clazz = env->FindClass(OBFUSCATE("com/android/support/Main"));
    if (!clazz) return JNI_ERR;
    return env->RegisterNatives(clazz, methods, sizeof(methods) / sizeof(methods[0])) == 0
                   ? JNI_OK : JNI_ERR;
}

extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM *vm, void *reserved) {
    (void)reserved;
    JNIEnv *env = nullptr;
    if (vm->GetEnv(reinterpret_cast<void **>(&env), JNI_VERSION_1_6) != JNI_OK || !env) {
        return JNI_ERR;
    }
    SyboSetJavaVM(vm);
    if (RegisterMenu(env) != JNI_OK || RegisterPreferences(env) != JNI_OK ||
        RegisterMain(env) != JNI_OK) {
        return JNI_ERR;
    }
    StartSyboThread();
    return JNI_VERSION_1_6;
}
