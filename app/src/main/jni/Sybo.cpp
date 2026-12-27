#include "Sybo.h"

#include "AutoHook/Il2Cpp.h"
#include "Dobby/dobby.h"

#include <android/log.h>
#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <map>
#include <mutex>
#include <queue>
#include <string>
#include <vector>

namespace {

// These are image names from dump.cs, not library-base-relative RVAs.  All
// method and field lookup below goes through the loaded IL2CPP metadata.
constexpr const char *kGame = "Assembly-CSharp.dll";
constexpr const char *kProfileData = "SYBO.Subway.Core.ProfileData.dll";
constexpr const char *kCommonData = "SYBO.Subway.Core.CommonData.dll";
constexpr const char *kUnity = "UnityEngine.CoreModule.dll";
constexpr const char *kMscorlib = "mscorlib.dll";

constexpr int kCurrencyCoins = 1;
constexpr int kRewardFreeUnlock = 20; // RewardOrigin.FreeUnlock
constexpr int kTimeScaleDebug = 4;
constexpr int kMaxPowerupLevel = 6;

struct Vector3 {
    float x;
    float y;
    float z;
};

void Log(const char *format, ...) {
    va_list args;
    va_start(args, format);
    __android_log_vprint(ANDROID_LOG_INFO, "HexaSybo", format, args);
    va_end(args);
}

void LogError(const char *format, ...) {
    va_list args;
    va_start(args, format);
    __android_log_vprint(ANDROID_LOG_ERROR, "HexaSybo", format, args);
    va_end(args);
}

float Clamp(float value, float minimum, float maximum) {
    return std::max(minimum, std::min(value, maximum));
}

bool ObjectIs(void *object, const char *className) {
    const char *actual = Il2CppGetObjectClassName(object);
    return actual && className && std::strcmp(actual, className) == 0;
}

// ---------------------------------------------------------------------------
// Checked IL2CPP invocation.  A void managed method succeeds when runtime_invoke
// returns without an exception; a null reference return is not a failure.
// ---------------------------------------------------------------------------

bool Invoke(const char *image, const char *namespaze, const char *clazz,
            const char *name, int argsCount, void *instance, void **params = nullptr,
            const char *const *argTypes = nullptr, void **result = nullptr) {
    bool success = false;
    void *method = Il2CppGetMethodInfo(image, namespaze, clazz, name, argsCount, argTypes);
    if (!method) return false;
    void *value = Il2CppInvoke(method, instance, params, &success);
    if (result) *result = value;
    return success;
}

bool InvokeObject(void *object, const char *name, int argsCount, void **params = nullptr,
                  const char *const *argTypes = nullptr, void **result = nullptr) {
    bool success = false;
    void *value = Il2CppInvokeObjectMethod(object, name, argsCount, params, &success, argTypes);
    if (result) *result = value;
    return success;
}

bool GetBoolMethod(void *object, const char *name, bool &output) {
    void *result = nullptr;
    if (!InvokeObject(object, name, 0, nullptr, nullptr, &result) || !result) return false;
    output = *static_cast<bool *>(result);
    return true;
}

bool GetFloatMethod(void *object, const char *name, float &output) {
    void *result = nullptr;
    if (!InvokeObject(object, name, 0, nullptr, nullptr, &result) || !result) return false;
    output = *static_cast<float *>(result);
    return true;
}

template<typename T>
bool GetField(const char *image, const char *namespaze, const char *clazz,
              const char *name, void *object, T &output) {
    return object && Il2CppGetInstanceField(image, namespaze, clazz, name, object, &output);
}

template<typename T>
bool SetField(const char *image, const char *namespaze, const char *clazz,
              const char *name, void *object, const T &value) {
    return object && Il2CppSetInstanceField(image, namespaze, clazz, name, object, &value);
}

bool GetObjectField(const char *image, const char *namespaze, const char *clazz,
                    const char *name, void *object, void *&output) {
    output = nullptr;
    return object && Il2CppGetInstanceField(image, namespaze, clazz, name, object, &output) && output;
}

// ---------------------------------------------------------------------------
// Manager and profile resolution.  Generic Resolve<T>() methods have RVA -1 in
// this dump.  The runtime dictionaries provide the same objects without
// instantiating generics or guessing SystemProvider integer IDs.
// ---------------------------------------------------------------------------

bool FindInDictionary(void *dictionary, const char *className, void **output) {
    if (!dictionary || !className || !output) return false;
    *output = nullptr;
    bool success = false;
    void *values = Il2CppInvokeObjectMethod(dictionary, "get_Values", 0, nullptr, &success);
    if (!success || !values) {
        values = Il2CppInvokeInterface(kMscorlib, "System.Collections", "IDictionary",
                                       "get_Values", dictionary, nullptr, &success);
    }
    if (!success || !values) return false;

    void *enumerator = Il2CppInvokeInterface(kMscorlib, "System.Collections", "IEnumerable",
                                              "GetEnumerator", values, nullptr, &success);
    if (!success || !enumerator) return false;
    for (int guard = 0; guard < 512; ++guard) {
        bool moved = false;
        void *moveResult = Il2CppInvokeInterface(kMscorlib, "System.Collections", "IEnumerator",
                                                  "MoveNext", enumerator, nullptr, &success);
        if (!success || !moveResult) return false;
        moved = *static_cast<bool *>(moveResult);
        if (!moved) break;
        void *current = Il2CppInvokeInterface(kMscorlib, "System.Collections", "IEnumerator",
                                               "get_Current", enumerator, nullptr, &success);
        if (!success || !current) continue;
        if (ObjectIs(current, className)) {
            *output = current;
            return true;
        }
    }
    return false;
}

void *ResolveManager(const char *className) {
    if (!className || !Il2CppIsReady()) return nullptr;
    void *managers = nullptr;
    if (Il2CppGetStaticFieldValue(kGame, "SYBO.Subway", "ManagerLocator", "_managers", &managers) &&
        FindInDictionary(managers, className, &managers)) {
        return managers;
    }

    // MainCharacterSystem and some other systems are registered with
    // SystemProvider rather than ManagerLocator in this game version.
    void *provider = nullptr;
    if (!Il2CppGetStaticFieldValue(kGame, "SYBO.Common", "SystemProvider", "Instance", &provider) ||
        !provider) {
        return nullptr;
    }
    const char *fields[] = {"_systemDictionary", "_systemintDictionary"};
    for (const char *field : fields) {
        void *dictionary = nullptr;
        if (GetObjectField(kGame, "SYBO.Common", "SystemProvider", field, provider, dictionary) &&
            FindInDictionary(dictionary, className, &provider)) {
            return provider;
        }
    }
    return nullptr;
}

void *ResolveProfileManager() {
    return ResolveManager("ProfileManager");
}

void *CurrentProfile(void **profileManagerOut = nullptr) {
    void *manager = ResolveProfileManager();
    if (profileManagerOut) *profileManagerOut = manager;
    void *profile = nullptr;
    if (manager && GetObjectField(kGame, "SYBO.Subway.Meta", "ProfileManager", "Current",
                                  manager, profile)) {
        return profile;
    }
    return nullptr;
}

bool SaveProfile(void *profileManager) {
    return profileManager && Invoke(kGame, "SYBO.Subway.Meta", "ProfileManager",
                                    "ExecuteLocalSavePoint", 0, profileManager);
}

void *CurrentCharacter() {
    void *system = ResolveManager("MainCharacterSystem");
    void *character = nullptr;
    if (system) InvokeObject(system, "get_MainCharacter", 0, nullptr, nullptr, &character);
    return character;
}

void *CharacterPart(void *character, const char *getter) {
    void *part = nullptr;
    if (character) InvokeObject(character, getter, 0, nullptr, nullptr, &part);
    return part;
}

bool ActiveRun(void **runnerOut = nullptr, void **sessionOut = nullptr) {
    void *runner = ResolveManager("CoreRunnerManager");
    if (runnerOut) *runnerOut = runner;
    if (sessionOut) *sessionOut = nullptr;
    if (!runner) return false;
    bool active = false;
    if (!GetField(kGame, "SYBO.Subway.Meta.CoreRunner", "CoreRunnerManager",
                  "IsInActiveRun", runner, active) || !active) {
        return false;
    }
    if (sessionOut) {
        GetObjectField(kGame, "SYBO.Subway.Meta.CoreRunner", "CoreRunnerManager",
                       "RunSessionData", runner, *sessionOut);
    }
    return true;
}

// ---------------------------------------------------------------------------
// JNI and user-visible fallback messages.
// ---------------------------------------------------------------------------

JavaVM *g_javaVm = nullptr;
jobject g_context = nullptr;
jclass g_menuClass = nullptr;
jclass g_toastClass = nullptr;
std::mutex g_jniMutex;
std::mutex g_actionMutex;
std::queue<std::function<void()>> g_actions;
std::atomic<bool> g_draining{false};
std::atomic<bool> g_ready{false};
std::atomic<bool> g_initializing{false};
std::atomic<bool> g_updateHookReady{false};

void CacheJavaClass(JNIEnv *env, const char *name, jclass &destination) {
    if (destination) return;
    jclass local = env->FindClass(name);
    if (!local) {
        if (env->ExceptionCheck()) env->ExceptionClear();
        return;
    }
    destination = static_cast<jclass>(env->NewGlobalRef(local));
    env->DeleteLocalRef(local);
}

void SetContext(JNIEnv *env, jobject context) {
    if (!env) return;
    std::lock_guard<std::mutex> lock(g_jniMutex);
    CacheJavaClass(env, "com/android/support/Menu", g_menuClass);
    CacheJavaClass(env, "android/widget/Toast", g_toastClass);
    if (g_context) env->DeleteGlobalRef(g_context);
    g_context = context ? env->NewGlobalRef(context) : nullptr;
}

bool JavaToastDirect(JNIEnv *env, jobject context, const char *text) {
    if (!env || !context) return false;
    jclass toastClass = nullptr;
    {
        std::lock_guard<std::mutex> lock(g_jniMutex);
        if (g_toastClass) toastClass = static_cast<jclass>(env->NewLocalRef(g_toastClass));
    }
    if (!toastClass) return false;
    jclass localClass = toastClass;
    jmethodID makeText = env->GetStaticMethodID(
            localClass, "makeText", "(Landroid/content/Context;Ljava/lang/CharSequence;I)Landroid/widget/Toast;");
    jmethodID show = env->GetMethodID(localClass, "show", "()V");
    if (!makeText || !show) {
        if (env->ExceptionCheck()) env->ExceptionClear();
        env->DeleteLocalRef(localClass);
        return false;
    }
    jstring message = env->NewStringUTF(text ? text : "Hexa SYBO");
    jobject toast = env->CallStaticObjectMethod(localClass, makeText, context, message, 1);
    if (toast && !env->ExceptionCheck()) env->CallVoidMethod(toast, show);
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        env->DeleteLocalRef(localClass);
        if (message) env->DeleteLocalRef(message);
        if (toast) env->DeleteLocalRef(toast);
        return false;
    }
    env->DeleteLocalRef(localClass);
    env->DeleteLocalRef(message);
    if (toast) env->DeleteLocalRef(toast);
    return true;
}

bool JavaNotify(JNIEnv *env, jobject context, const char *text) {
    if (!env || !context) return false;
    jclass menu = nullptr;
    {
        std::lock_guard<std::mutex> lock(g_jniMutex);
        if (g_menuClass) menu = static_cast<jclass>(env->NewLocalRef(g_menuClass));
    }
    if (menu) {
        jmethodID notify = env->GetStaticMethodID(
                menu, "Notify", "(Landroid/content/Context;Ljava/lang/String;)V");
        if (notify) {
            jstring message = env->NewStringUTF(text ? text : "Hexa SYBO");
            env->CallStaticVoidMethod(menu, notify, context, message);
            env->DeleteLocalRef(message);
            env->DeleteLocalRef(menu);
            if (!env->ExceptionCheck()) return true;
        }
        env->DeleteLocalRef(menu);
    }
    if (env->ExceptionCheck()) env->ExceptionClear();
    // Keep a visible fallback even if an older Java menu is loaded without the
    // new Notify method.
    return JavaToastDirect(env, context, text);
}

void NotifyImmediate(JNIEnv *env, jobject context, const char *text) {
    if (!JavaNotify(env, context, text)) LogError("%s", text ? text : "Hexa SYBO");
}

void NotifyFromGame(const char *text) {
    if (!g_javaVm || !text) {
        Log("%s", text ? text : "Hexa SYBO");
        return;
    }
    JNIEnv *env = nullptr;
    bool attached = false;
    jint status = g_javaVm->GetEnv(reinterpret_cast<void **>(&env), JNI_VERSION_1_6);
    if (status == JNI_EDETACHED) {
        if (g_javaVm->AttachCurrentThread(&env, nullptr) != JNI_OK) {
            LogError("%s", text);
            return;
        }
        attached = true;
    } else if (status != JNI_OK || !env) {
        LogError("%s", text);
        return;
    }
    jobject context = nullptr;
    {
        std::lock_guard<std::mutex> lock(g_jniMutex);
        if (g_context) context = env->NewLocalRef(g_context);
    }
    if (context) {
        NotifyImmediate(env, context, text);
        env->DeleteLocalRef(context);
    } else {
        LogError("%s", text);
    }
    if (attached) g_javaVm->DetachCurrentThread();
}

bool PreferenceLoading(JNIEnv *env) {
    if (!env) return false;
    jclass preferences = env->FindClass("com/android/support/Preferences");
    if (!preferences) {
        if (env->ExceptionCheck()) env->ExceptionClear();
        return false;
    }
    jfieldID loading = env->GetStaticFieldID(preferences, "loading", "Z");
    bool result = false;
    if (loading) result = env->GetStaticBooleanField(preferences, loading);
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        result = false;
    }
    env->DeleteLocalRef(preferences);
    return result;
}

void Enqueue(std::function<void()> action) {
    std::lock_guard<std::mutex> lock(g_actionMutex);
    g_actions.push(std::move(action));
}

void DrainActions() {
    bool expected = false;
    if (!g_draining.compare_exchange_strong(expected, true)) return;
    for (;;) {
        std::function<void()> action;
        {
            std::lock_guard<std::mutex> lock(g_actionMutex);
            if (g_actions.empty()) break;
            action = std::move(g_actions.front());
            g_actions.pop();
        }
        try {
            action();
        } catch (...) {
            LogError("A queued SYBO action failed");
        }
    }
    g_draining.store(false);
}

bool QueueGameAction(JNIEnv *env, jobject context, std::function<void()> action) {
    if (!g_updateHookReady.load()) {
        NotifyImmediate(env, context, "Game update hook unavailable; no action was taken");
        return false;
    }
    Enqueue(std::move(action));
    return true;
}

// ---------------------------------------------------------------------------
// Feature state.  Slider values intentionally retain the draft's 1..5 scale.
// ---------------------------------------------------------------------------

std::atomic<float> g_speedFactor{1.0f};
std::atomic<float> g_jumpFactor{1.0f};
std::atomic<float> g_gravityFactor{1.0f};
std::atomic<float> g_characterScale{1.0f};
std::atomic<float> g_magnetRadiusFactor{1.0f};
std::atomic<float> g_powerDurationFactor{1.0f};
std::atomic<float> g_gameSpeed{1.0f};
std::atomic<int> g_scoreMultiplier{1};
std::atomic<int> g_currencyType{kCurrencyCoins};
std::atomic<int> g_amount{1000000};
std::atomic<bool> g_amountInitialized{false};
std::atomic<bool> g_autoJump{false};
std::atomic<bool> g_godMode{false};
std::atomic<bool> g_magnetAlwaysOn{false};

std::atomic<float> g_appliedPowerDurationFactor{1.0f};
float g_timeScaleBeforePause = 1.0f;
bool g_hasTimeScaleBeforePause = false;
uint32_t g_frame = 0;
uint32_t g_lastAutoJumpFrame = 0;

void *(*origManagerUpdate)() = nullptr;

std::map<void *, float> g_speedBase;
std::map<void *, float> g_gravityBase;
std::map<void *, float> g_jumpBase;
std::map<void *, float> g_airJumpBase;
std::map<void *, Vector3> g_scaleBase;
std::map<void *, float> g_radiusBase;
void *g_godCharacter = nullptr;
void *g_godStumble = nullptr;
void *g_magnetCharacter = nullptr;
void *g_magnetizer = nullptr;

// ---------------------------------------------------------------------------
// Player settings.  Fields are accessed by FieldInfo, never by hard-coded
// object offsets.  Base values are captured once so a factor can be removed.
// ---------------------------------------------------------------------------

bool ApplyScaledFloat(void *object, const char *image, const char *namespaze,
                      const char *clazz, const char *field, float factor,
                      std::map<void *, float> &baseValues) {
    float current = 0.0f;
    if (!GetField(image, namespaze, clazz, field, object, current)) return false;
    auto found = baseValues.find(object);
    if (found == baseValues.end()) {
        baseValues[object] = current;
        found = baseValues.find(object);
    }
    const float desired = found->second * factor;
    if (std::fabs(current - desired) < 0.0001f) return true;
    if (!SetField(image, namespaze, clazz, field, object, desired)) return false;
    float verified = 0.0f;
    return GetField(image, namespaze, clazz, field, object, verified) &&
           std::fabs(verified - desired) < 0.0001f;
}

bool ApplyPlayerSettings(bool report) {
    void *character = CurrentCharacter();
    if (!character) {
        if (report) NotifyFromGame("Player not ready; player setting will apply when a player exists");
        return false;
    }
    void *motor = CharacterPart(character, "get_Motor");
    if (!motor) {
        if (report) NotifyFromGame("Player motor is not ready; no player setting was applied");
        return false;
    }
    void *abilities = CharacterPart(motor, "get_Abilities");
    void *config = CharacterPart(motor, "get_Config");
    bool okay = true;

    const float speed = g_speedFactor.load();
    if (speed != 1.0f && !abilities) okay = false;
    if (abilities && (speed != 1.0f || g_speedBase.count(abilities))) {
        okay = ApplyScaledFloat(abilities, kGame, "SYBO.RunnerCore.Character",
                                "CharacterMotorAbilities", "<SpeedMultiplier>k__BackingField",
                                speed, g_speedBase) && okay;
    }
    const float gravity = g_gravityFactor.load();
    if (gravity != 1.0f && !abilities) okay = false;
    if (abilities && (gravity != 1.0f || g_gravityBase.count(abilities))) {
        okay = ApplyScaledFloat(abilities, kGame, "SYBO.RunnerCore.Character",
                                "CharacterMotorAbilities", "<Gravity>k__BackingField",
                                gravity, g_gravityBase) && okay;
    }
    const float jump = g_jumpFactor.load();
    if (jump != 1.0f && !config) okay = false;
    if (config && (jump != 1.0f || g_jumpBase.count(config) || g_airJumpBase.count(config))) {
        okay = ApplyScaledFloat(config, kGame, "SYBO.RunnerCore.Character",
                                "CharacterMotorConfig", "JumpHeight", jump, g_jumpBase) && okay;
        okay = ApplyScaledFloat(config, kGame, "SYBO.RunnerCore.Character",
                                "CharacterMotorConfig", "AirJumpHeight", jump, g_airJumpBase) && okay;
    }

    const float scale = g_characterScale.load();
    if (scale != 1.0f || !g_scaleBase.empty()) {
        void *transform = nullptr;
        if (InvokeObject(character, "get_transform", 0, nullptr, nullptr, &transform) && transform) {
            Vector3 current{1.0f, 1.0f, 1.0f};
            void *rawScale = nullptr;
            if (InvokeObject(transform, "get_localScale", 0, nullptr, nullptr, &rawScale) && rawScale) {
                current = *static_cast<Vector3 *>(rawScale);
                auto found = g_scaleBase.find(transform);
                if (found == g_scaleBase.end()) {
                    g_scaleBase[transform] = current;
                    found = g_scaleBase.find(transform);
                }
                Vector3 desired{found->second.x * scale, found->second.y * scale,
                                found->second.z * scale};
                const char *types[] = {"UnityEngine.Vector3"};
                okay = InvokeObject(transform, "set_localScale", 1,
                                    reinterpret_cast<void **>(&desired), types) && okay;
            } else {
                okay = false;
            }
        } else {
            okay = false;
        }
    }

    const float radiusFactor = g_magnetRadiusFactor.load();
    if (radiusFactor != 1.0f || !g_radiusBase.empty()) {
        void *magnet = CharacterPart(character, "get_JumpMagnet");
        void *collider = nullptr;
        if (magnet) GetObjectField(kGame, "SYBO.Subway", "Magnetizer", "_collider", magnet, collider);
        if (collider && ObjectIs(collider, "SphereCollider")) {
            float current = 0.0f;
            if (GetFloatMethod(collider, "get_radius", current)) {
                auto found = g_radiusBase.find(collider);
                if (found == g_radiusBase.end()) {
                    g_radiusBase[collider] = current;
                    found = g_radiusBase.find(collider);
                }
                float desired = found->second * radiusFactor;
                const char *types[] = {"System.Single"};
                okay = InvokeObject(collider, "set_radius", 1,
                                    reinterpret_cast<void **>(&desired), types) && okay;
            } else {
                okay = false;
            }
        } else {
            okay = false;
        }
    }

    if (report) {
        if (!okay) {
            NotifyFromGame("Some player settings are unavailable on this build; no success is claimed");
        } else {
            NotifyFromGame("Player setting applied");
        }
    }
    return okay;
}

bool RemoveOwner(void *ownerObject, void *owner, const char *image, const char *namespaze,
                 const char *clazz, const char *removeName) {
    if (!ownerObject || !owner) return true;
    void *params[] = {&owner};
    return Invoke(image, namespaze, clazz, removeName, 1, ownerObject, params);
}

bool AddOwner(void *ownerObject, void *owner, const char *image, const char *namespaze,
              const char *clazz, const char *addName) {
    if (!ownerObject || !owner) return false;
    void *params[] = {&owner};
    return Invoke(image, namespaze, clazz, addName, 1, ownerObject, params);
}

bool ApplyGodOwner(bool report) {
    const bool enabled = g_godMode.load();
    if (!enabled) {
        if (g_godStumble && g_godCharacter) {
            const bool removed = RemoveOwner(g_godStumble, g_godCharacter, kGame, "SYBO.Subway",
                                             "CharacterStumble", "RemoveInvincibilityOwner");
            if (!removed) {
                if (report) NotifyFromGame("Could not remove the invincibility owner");
                return false;
            }
            g_godStumble = nullptr;
            g_godCharacter = nullptr;
        }
        return true;
    }
    void *character = CurrentCharacter();
    if (!character) {
        if (report) NotifyFromGame("Player not ready; god mode will apply when a player exists");
        return false;
    }
    if (g_godCharacter == character && g_godStumble) return true;
    if (g_godCharacter && g_godStumble && g_godCharacter != character) {
        if (!RemoveOwner(g_godStumble, g_godCharacter, kGame, "SYBO.Subway", "CharacterStumble",
                         "RemoveInvincibilityOwner")) {
            if (report) NotifyFromGame("Could not remove the previous invincibility owner");
            return false;
        }
        g_godStumble = nullptr;
        g_godCharacter = nullptr;
    }
    void *stumble = CharacterPart(character, "get_Stumble");
    if (!stumble || !AddOwner(stumble, character, kGame, "SYBO.Subway", "CharacterStumble",
                              "AddInvincibilityOwner")) {
        if (report) NotifyFromGame("God mode unavailable: invincibility owner could not be added");
        return false;
    }
    g_godCharacter = character;
    g_godStumble = stumble;
    return true;
}

bool ApplyMagnetOwner(bool report) {
    const bool enabled = g_magnetAlwaysOn.load();
    if (!enabled) {
        if (g_magnetizer && g_magnetCharacter) {
            const bool removed = RemoveOwner(g_magnetizer, g_magnetCharacter, kGame, "SYBO.Subway",
                                             "Magnetizer", "RemoveMagnetOwner");
            if (!removed) {
                if (report) NotifyFromGame("Could not remove the magnet owner");
                return false;
            }
            g_magnetizer = nullptr;
            g_magnetCharacter = nullptr;
        }
        return true;
    }
    void *character = CurrentCharacter();
    if (!character) {
        if (report) NotifyFromGame("Player not ready; magnet mode will apply when a player exists");
        return false;
    }
    if (g_magnetCharacter == character && g_magnetizer) return true;
    if (g_magnetCharacter && g_magnetizer && g_magnetCharacter != character) {
        if (!RemoveOwner(g_magnetizer, g_magnetCharacter, kGame, "SYBO.Subway", "Magnetizer",
                         "RemoveMagnetOwner")) {
            if (report) NotifyFromGame("Could not remove the previous magnet owner");
            return false;
        }
        g_magnetizer = nullptr;
        g_magnetCharacter = nullptr;
    }
    void *magnet = CharacterPart(character, "get_JumpMagnet");
    if (!magnet || !AddOwner(magnet, character, kGame, "SYBO.Subway", "Magnetizer",
                             "AddMagnetOwner")) {
        if (report) NotifyFromGame("Magnet mode unavailable: magnet owner could not be added");
        return false;
    }
    g_magnetCharacter = character;
    g_magnetizer = magnet;
    return true;
}

bool ApplyAutoJump(bool report) {
    if (!g_autoJump.load()) return true;
    void *character = CurrentCharacter();
    if (!character) {
        if (report) NotifyFromGame("Player not ready; auto-jump will start when a player exists");
        return false;
    }
    void *motor = CharacterPart(character, "get_Motor");
    bool grounded = false;
    if (!motor || !GetBoolMethod(motor, "get_Grounded", grounded)) {
        if (report) NotifyFromGame("Auto-jump unavailable: motor state could not be read");
        return false;
    }
    if (!grounded || g_frame - g_lastAutoJumpFrame <= 20) return true;
    // Use a native bool for the managed Boolean argument so the IL2CPP
    // argument storage has the exact one-byte Boolean representation.
    bool userTriggered = true;
    void *params[] = {&userTriggered};
    const char *types[] = {"System.Boolean"};
    void *result = nullptr;
    if (!InvokeObject(motor, "Jump", 1, params, types, &result)) {
        if (report) NotifyFromGame("Auto-jump unavailable: Jump could not be invoked");
        return false;
    }
    g_lastAutoJumpFrame = g_frame;
    return true;
}

bool FlyNow() {
    void *character = CurrentCharacter();
    void *motor = character ? CharacterPart(character, "get_Motor") : nullptr;
    if (!motor) {
        NotifyFromGame("Fly unavailable: no active player motor");
        return false;
    }
    float targetHeight = 10.0f;
    float duration = 0.5f;
    float flightSpeed = 10.0f;
    float heightAdjustTime = 0.2f;
    int mode = 1; // FlightMode.Jetpack
    void *params[] = {&targetHeight, &duration, &flightSpeed, &heightAdjustTime, &mode};
    const char *types[] = {"System.Single", "System.Single", "System.Single", "System.Single",
                           "SYBO.Subway.FlightMode"};
    if (!Invoke(kGame, "SYBO.RunnerCore.Character", "CharacterMotor", "Fly", 5,
                motor, params, types)) {
        NotifyFromGame("Fly unavailable or failed; no flight success is claimed");
        return false;
    }
    NotifyFromGame("Jetpack flight requested");
    return true;
}

// ---------------------------------------------------------------------------
// Active power duration adjustment.  Future powers are deliberately not
// claimed to be affected because no duration hook is installed.
// ---------------------------------------------------------------------------

bool AdjustActivePowerDurations(float oldFactor, float newFactor) {
    if (oldFactor <= 0.0f) oldFactor = 1.0f;
    if (newFactor <= 0.0f) newFactor = 1.0f;
    if (std::fabs(oldFactor - newFactor) < 0.0001f) return true;
    void *character = CurrentCharacter();
    void *powerController = character ? CharacterPart(character, "get_Power") : nullptr;
    void *powers = nullptr;
    if (!powerController ||
        !GetObjectField(kGame, "SYBO.Subway", "CharacterPower", "_activePowers",
                        powerController, powers)) {
        NotifyFromGame("No active power list is available; future durations were not changed");
        return false;
    }
    bool success = false;
    void *enumerator = Il2CppInvokeInterface(kMscorlib, "System.Collections", "IEnumerable",
                                              "GetEnumerator", powers, nullptr, &success);
    if (!success || !enumerator) {
        NotifyFromGame("Active powers could not be read; durations were not changed");
        return false;
    }
    int adjusted = 0;
    int failed = 0;
    for (int guard = 0; guard < 256; ++guard) {
        void *moveResult = Il2CppInvokeInterface(kMscorlib, "System.Collections", "IEnumerator",
                                                  "MoveNext", enumerator, nullptr, &success);
        if (!success || !moveResult) break;
        if (!*static_cast<bool *>(moveResult)) break;
        void *power = Il2CppInvokeInterface(kMscorlib, "System.Collections", "IEnumerator",
                                             "get_Current", enumerator, nullptr, &success);
        if (!success || !power) continue;
        float duration = 0.0f;
        if (!GetFloatMethod(power, "GetDuration", duration)) {
            ++failed;
            continue;
        }
        float delta = duration * (newFactor / oldFactor - 1.0f);
        const char *types[] = {"System.Single"};
        if (std::fabs(delta) < 0.0001f ||
            InvokeObject(power, "AdjustDuration", 1, reinterpret_cast<void **>(&delta), types)) {
            ++adjusted;
        } else {
            ++failed;
        }
    }
    if (adjusted == 0 && failed == 0) {
        NotifyFromGame("No active powers; future durations were not changed");
        return false;
    }
    if (failed) {
        NotifyFromGame("Some active power durations could not be adjusted; future durations unchanged");
        return false;
    }
    NotifyFromGame("AdjustDuration calls completed; duration effect is unvalidated");
    return true;
}

bool AdjustActivePowerDurations() {
    const float oldFactor = g_appliedPowerDurationFactor.load();
    const float newFactor = g_powerDurationFactor.load();
    if (std::fabs(oldFactor - newFactor) < 0.0001f) {
        NotifyFromGame("Active power duration factor is already applied");
        return true;
    }
    if (!AdjustActivePowerDurations(oldFactor, newFactor)) return false;
    g_appliedPowerDurationFactor.store(newFactor);
    return true;
}

// ---------------------------------------------------------------------------
// Run, profile, economy, and unlock actions.
// ---------------------------------------------------------------------------

bool FinishRun() {
    void *runner = nullptr;
    if (!ActiveRun(&runner)) {
        NotifyFromGame("Finish run unavailable: no active run");
        return false;
    }
    if (!Invoke(kGame, "SYBO.Subway.Meta.CoreRunner", "CoreRunnerManager", "FinishGame",
                0, runner)) {
        NotifyFromGame("FinishGame could not be invoked; run was not confirmed finished");
        return false;
    }
    NotifyFromGame("Run finish requested; a win is not guaranteed");
    return true;
}

bool ChangeGameSpeed() {
    float target = Clamp(g_gameSpeed.load(), 0.1f, 5.0f);
    int key = kTimeScaleDebug;
    float duration = 0.0f;
    void *params[] = {&key, &target, &duration};
    const char *types[] = {"SYBO.Subway.Run.TimeScaleKey", "System.Single", "System.Single"};
    if (!Invoke(kGame, "SYBO.Subway.Run", "TimeScaleController", "ChangeTimeScale", 3,
                nullptr, params, types)) {
        NotifyFromGame("Debug time-scale change unavailable or failed");
        return false;
    }
    void *current = nullptr;
    bool success = false;
    void *getParams[] = {&key};
    const char *getTypes[] = {types[0]};
    void *method = Il2CppGetMethodInfo(kGame, "SYBO.Subway.Run", "TimeScaleController",
                                       "GetTimeScale", 1, getTypes);
    if (method) current = Il2CppInvoke(method, nullptr, getParams, &success);
    if (!success || !current) {
        NotifyFromGame("Time-scale change could not be confirmed; no success is claimed");
        return false;
    }
    const float actual = *static_cast<float *>(current);
    if (std::fabs(actual - target) > 0.01f) {
        NotifyFromGame("Time-scale method ran, but the new value was not confirmed");
        return false;
    }
    NotifyFromGame("Debug time-scale change confirmed");
    return true;
}

bool SetScoreMultiplier() {
    void *runner = nullptr;
    if (!ActiveRun(&runner)) {
        NotifyFromGame("Score multiplier unavailable: no active run");
        return false;
    }
    void *multiplier = nullptr;
    if (!GetObjectField(kGame, "SYBO.Subway.Meta.CoreRunner", "CoreRunnerManager",
                        "RunMultiplier", runner, multiplier)) {
        NotifyFromGame("Run multiplier is not ready");
        return false;
    }
    int value = std::max(1, std::min(g_scoreMultiplier.load(), 10));
    void *params[] = {&value};
    const char *types[] = {"System.Int32"};
    if (!InvokeObject(multiplier, "set_EventScoreMultiplier", 1, params, types)) {
        NotifyFromGame("Event score multiplier could not be set");
        return false;
    }
    int actual = 0;
    void *result = nullptr;
    if (InvokeObject(multiplier, "get_EventScoreMultiplier", 0, nullptr, nullptr, &result) && result) {
        actual = *static_cast<int *>(result);
    }
    if (actual != value) {
        NotifyFromGame("Score multiplier method ran, but the new value was not confirmed");
        return false;
    }
    NotifyFromGame("Run event score multiplier set");
    return true;
}

bool SetUnityPause(bool pause) {
    float current = 0.0f;
    void *method = Il2CppGetMethodInfo(kUnity, "UnityEngine", "Time", "get_timeScale", 0);
    bool success = false;
    if (method) {
        void *result = Il2CppInvoke(method, nullptr, nullptr, &success);
        if (success && result) current = *static_cast<float *>(result);
    }
    if (pause) {
        if (!success || current <= 0.0f) {
            NotifyFromGame("Pause unavailable: Unity time scale could not be read");
            return false;
        }
        g_timeScaleBeforePause = current;
        g_hasTimeScaleBeforePause = true;
        float zero = 0.0f;
        void *setParams[] = {&zero};
        const char *types[] = {"System.Single"};
        if (!Invoke(kUnity, "UnityEngine", "Time", "set_timeScale", 1, nullptr, setParams, types)) {
            NotifyFromGame("Unity pause could not be applied");
            return false;
        }
        NotifyFromGame("Unity time scale paused");
        return true;
    }
    if (!g_hasTimeScaleBeforePause) {
        NotifyFromGame("No saved Unity time scale is available to restore");
        return false;
    }
    void *params[] = {&g_timeScaleBeforePause};
    const char *types[] = {"System.Single"};
    if (!Invoke(kUnity, "UnityEngine", "Time", "set_timeScale", 1, nullptr, params, types)) {
        NotifyFromGame("Unity time scale could not be restored");
        return false;
    }
    g_hasTimeScaleBeforePause = false;
    NotifyFromGame("Unity time scale restored");
    return true;
}

bool ReadWalletCurrency(void *wallet, int type, int &value) {
    void *params[] = {&type};
    const char *types[] = {"SYBO.Subway.Core.CommonData.CurrencyType"};
    void *result = nullptr;
    if (!Invoke(kProfileData, "SYBO.Subway.Core.ProfileData", "WalletModel", "GetCurrency",
                1, wallet, params, types, &result) || !result) {
        return false;
    }
    value = *static_cast<int *>(result);
    return true;
}

bool ChangeProfileCurrency(bool exact) {
    void *profileManager = nullptr;
    void *profile = CurrentProfile(&profileManager);
    if (!profileManager || !profile) {
        NotifyFromGame("Profile is not ready; currency was not changed");
        return false;
    }
    void *wallet = nullptr;
    if (!GetObjectField(kProfileData, "SYBO.Subway.Core.ProfileData", "ProfileModel",
                        "Wallet", profile, wallet)) {
        NotifyFromGame("Profile wallet is not ready; currency was not changed");
        return false;
    }
    if (!ObjectIs(wallet, "WalletModel")) {
        NotifyFromGame("This wallet model is unsupported; currency was not changed");
        return false;
    }
    int type = g_currencyType.load();
    int value = g_amount.load();
    if ((!exact && value <= 0) || value < 0) {
        NotifyFromGame("Enter a positive amount; currency was not changed");
        return false;
    }
    int before = 0;
    if (!ReadWalletCurrency(wallet, type, before)) {
        NotifyFromGame("Wallet balance could not be read; currency was not changed");
        return false;
    }
    bool success = false;
    if (exact) {
        int64_t expiration = 0;
        void *params[] = {&type, &value, &expiration};
        const char *types[] = {"SYBO.Subway.Core.CommonData.CurrencyType", "System.Int32",
                               "System.Int64"};
        success = Invoke(kProfileData, "SYBO.Subway.Core.ProfileData", "WalletModel",
                         "SetCurrency", 3, wallet, params, types);
    } else {
        int origin = kRewardFreeUnlock;
        int64_t expiration = 0;
        void *params[] = {&type, &value, &origin, &expiration};
        const char *types[] = {"SYBO.Subway.Core.CommonData.CurrencyType", "System.Int32",
                               "SYBO.Subway.Core.CommonData.Rewards.RewardOrigin", "System.Int64"};
        success = Invoke(kProfileData, "SYBO.Subway.Core.ProfileData", "WalletModel",
                         "AddCurrency", 4, wallet, params, types);
    }
    if (!success) {
        NotifyFromGame("Wallet currency method is unavailable or threw; currency was not confirmed");
        return false;
    }
    int after = 0;
    const bool confirmed = ReadWalletCurrency(wallet, type, after) &&
                           (exact ? after == value : after > before);
    const bool saved = SaveProfile(profileManager);
    if (!confirmed) {
        NotifyFromGame("Wallet method ran, but the resulting balance was not confirmed");
        return false;
    }
    if (!saved) {
        NotifyFromGame("Currency changed, but the profile save queue could not be queued");
        return false;
    }
    NotifyFromGame(exact ? "Profile currency set and save queued" : "Profile currency added and save queued");
    return true;
}

// Enumerate an IEnumerable without relying on concrete generic collection layouts.
template<typename Callback>
bool ForEachEnumerable(void *enumerable, Callback callback) {
    if (!enumerable) return false;
    bool success = false;
    void *enumerator = Il2CppInvokeInterface(kMscorlib, "System.Collections", "IEnumerable",
                                              "GetEnumerator", enumerable, nullptr, &success);
    if (!success || !enumerator) return false;
    int count = 0;
    for (int guard = 0; guard < 10000; ++guard) {
        void *moveResult = Il2CppInvokeInterface(kMscorlib, "System.Collections", "IEnumerator",
                                                  "MoveNext", enumerator, nullptr, &success);
        if (!success || !moveResult) return false;
        if (!*static_cast<bool *>(moveResult)) break;
        void *current = Il2CppInvokeInterface(kMscorlib, "System.Collections", "IEnumerator",
                                               "get_Current", enumerator, nullptr, &success);
        if (!success || !current) continue;
        callback(current);
        ++count;
    }
    return count > 0;
}

void *IdentifierFromIDs(const char *clazz, void *id, void *skin) {
    void *params[] = {&id, &skin};
    const char *types[] = {"System.String", "System.String"};
    void *identifier = nullptr;
    Invoke(kCommonData, "SYBO.Subway.Core.CommonData", clazz, "FromIDs", 2,
           nullptr, params, types, &identifier);
    return identifier;
}

void *DefaultIdentifier(const char *clazz, void *id) {
    void *params[] = {&id};
    const char *types[] = {"System.String"};
    void *identifier = nullptr;
    const char *method = std::strcmp(clazz, "CharacterOutfitIdentifier") == 0
                                 ? "DefaultFromCharacter" : "FromID";
    Invoke(kCommonData, "SYBO.Subway.Core.CommonData", clazz, method, 1,
           nullptr, params, types, &identifier);
    return identifier;
}

bool AddIdentifier(void *manager, const char *managerClass, const char *identifierClass,
                   void *identifier) {
    if (!manager || !identifier) return false;
    int origin = kRewardFreeUnlock;
    void *params[] = {&identifier, &origin};
    const char *types[] = {
            std::strcmp(identifierClass, "CharacterOutfitIdentifier") == 0
                    ? "SYBO.Subway.Core.CommonData.CharacterOutfitIdentifier"
                    : "SYBO.Subway.Core.CommonData.BoardUpgradeIdentifier",
            "SYBO.Subway.Core.CommonData.Rewards.RewardOrigin"};
    return Invoke(kGame, "SYBO.Subway.Meta", managerClass,
                  std::strcmp(managerClass, "CharactersManager") == 0 ? "AddCharacter"
                                                                     : "AddBoardOrUpgrade",
                  2, manager, params, types);
}

struct UnlockResult {
    int added = 0;
    int failed = 0;
};

UnlockResult UnlockItems(bool characters, bool allSkins) {
    UnlockResult result;
    const char *managerClass = characters ? "CharactersManager" : "BoardsManager";
    void *manager = ResolveManager(managerClass);
    if (!manager) {
        NotifyFromGame("Item manager is not ready; no items were unlocked");
        return result;
    }
    void *items = nullptr;
    if (!Invoke(kGame, "SYBO.Subway.Meta", managerClass,
                characters ? "GetAvailableCharacters" : "GetAvailableBoards",
                0, manager, nullptr, nullptr, &items) || !items) {
        NotifyFromGame("Item data is not ready; no items were unlocked");
        return result;
    }
    const char *identifierClass = characters ? "CharacterOutfitIdentifier" : "BoardUpgradeIdentifier";
    // Do not add inventory entries while the available-item enumerator is
    // active.  Snapshot the objects first, then perform any grants.
    std::vector<void *> availableItems;
    if (!ForEachEnumerable(items, [&](void *available) {
            if (available) availableItems.push_back(available);
        })) {
        NotifyFromGame("Available item data could not be enumerated; no items were unlocked");
        return result;
    }
    for (void *available : availableItems) {
        if (!available) continue;
        if (allSkins) {
            void *id = nullptr;
            void *skinCountResult = nullptr;
            int skinCount = 0;
            if (!InvokeObject(available, "get_ID", 0, nullptr, nullptr, &id) || !id ||
                !InvokeObject(available, "get_SkinCount", 0, nullptr, nullptr, &skinCountResult) ||
                !skinCountResult) {
                ++result.failed;
                continue;
            }
            skinCount = *static_cast<int *>(skinCountResult);
            for (int index = 0; index < skinCount && index < 1000; ++index) {
                void *skin = nullptr;
                int argument = index;
                void *indexParams[] = {&argument};
                const char *indexTypes[] = {"System.Int32"};
                if (!InvokeObject(available, "GetSkinId", 1, indexParams, indexTypes, &skin) || !skin) {
                    ++result.failed;
                    continue;
                }
                void *ownedParams[] = {&skin};
                const char *ownedTypes[] = {"System.String"};
                void *ownedResult = nullptr;
                const bool ownedRead = InvokeObject(available, "IsSkinOwned", 1, ownedParams,
                                                    ownedTypes, &ownedResult) && ownedResult;
                if (!ownedRead) {
                    ++result.failed;
                    continue;
                }
                if (*static_cast<bool *>(ownedResult)) continue;
                void *identifier = IdentifierFromIDs(identifierClass, id, skin);
                bool granted = identifier &&
                               AddIdentifier(manager, managerClass, identifierClass, identifier);
                if (granted) {
                    ownedResult = nullptr;
                    granted = InvokeObject(available, "IsSkinOwned", 1, ownedParams, ownedTypes,
                                           &ownedResult) && ownedResult &&
                              *static_cast<bool *>(ownedResult);
                }
                if (granted) {
                    ++result.added;
                } else {
                    ++result.failed;
                }
            }
            continue;
        }

        void *identifier = nullptr;
        InvokeObject(available, "get_AsIdentifier", 0, nullptr, nullptr, &identifier);
        if (!identifier) {
            void *id = nullptr;
            if (InvokeObject(available, "get_ID", 0, nullptr, nullptr, &id) && id) {
                identifier = DefaultIdentifier(identifierClass, id);
            }
        }
        if (!identifier || !AddIdentifier(manager, managerClass, identifierClass, identifier)) {
            ++result.failed;
        } else {
            ++result.added;
        }
    }
    void *profileManager = ResolveProfileManager();
    const bool saved = !profileManager || SaveProfile(profileManager);
    char message[192];
    std::snprintf(message, sizeof(message),
                  "%s grant calls: %d succeeded, %d failed%s",
                  characters ? "Characters" : "Boards/upgrades", result.added, result.failed,
                  saved ? "" : "; save queue failed");
    NotifyFromGame(message);
    return result;
}

bool MaxUpgrades() {
    void *profileManager = nullptr;
    void *profile = CurrentProfile(&profileManager);
    if (!profile) {
        NotifyFromGame("Profile is not ready; upgrades were not changed");
        return false;
    }
    void *upgrades = nullptr;
    void *levels = nullptr;
    if (!GetObjectField(kProfileData, "SYBO.Subway.Core.ProfileData", "ProfileModel",
                        "Upgrades", profile, upgrades) ||
        !GetObjectField(kProfileData, "SYBO.Subway.Core.ProfileData", "UpgradesModel",
                        "PowerupLevels", upgrades, levels)) {
        NotifyFromGame("Power-up upgrade data is not ready");
        return false;
    }
    bool success = false;
    void *enumerator = Il2CppInvokeInterface(kMscorlib, "System.Collections", "IEnumerable",
                                              "GetEnumerator", levels, nullptr, &success);
    if (!success || !enumerator) {
        NotifyFromGame("Power-up upgrade entries could not be read");
        return false;
    }
    int changed = 0;
    int failed = 0;
    for (int guard = 0; guard < 1000; ++guard) {
        void *moveResult = Il2CppInvokeInterface(kMscorlib, "System.Collections", "IEnumerator",
                                                  "MoveNext", enumerator, nullptr, &success);
        if (!success || !moveResult) break;
        if (!*static_cast<bool *>(moveResult)) break;
        void *key = Il2CppInvokeInterface(kMscorlib, "System.Collections", "IDictionaryEnumerator",
                                           "get_Key", enumerator, nullptr, &success);
        if (!success || !key) continue;
        int target = kMaxPowerupLevel;
        int origin = kRewardFreeUnlock;
        void *params[] = {&upgrades, &key, &target, &origin};
        const char *types[] = {"SYBO.Subway.Core.ProfileData.UpgradesModel", "System.String",
                               "System.Int32", "SYBO.Subway.Core.CommonData.Rewards.RewardOrigin"};
        if (Invoke(kGame, "SYBO.Subway.Meta.Models.Helpers", "UpgradesModelHelper",
                   "UpgradePowerupLevel", 4, nullptr, params, types)) {
            ++changed;
        } else {
            ++failed;
        }
    }
    if (profileManager) SaveProfile(profileManager);
    char message[160];
    std::snprintf(message, sizeof(message), "UpgradePowerupLevel calls: %d succeeded, %d failed",
                  changed, failed);
    NotifyFromGame(message);
    return changed > 0 && failed == 0;
}

bool ResetSave() {
    void *manager = ResolveProfileManager();
    if (!manager || !Invoke(kGame, "SYBO.Subway.Meta", "ProfileManager", "DeleteAll", 0, manager)) {
        NotifyFromGame("Save reset unavailable or failed; no reset is claimed");
        return false;
    }
    NotifyFromGame("Save reset requested; the game may reload");
    return true;
}

// ---------------------------------------------------------------------------
// Menu feature declarations and dispatch.
// ---------------------------------------------------------------------------

const char *const kFeatures[] = {
        // Keep the original template IDs stable.  These legacy controls have
        // no declarations in the supplied SYBO dump, so they are explicit
        // unsupported entries rather than being silently remapped.
        "Category_LEGACY_IDS_0_TO_9",
        "Collapse_Legacy IDs",
        "0_CollapseAdd_Spinner_Select Currency Type_Money,Candy,SkipTicket",
        "CollapseAdd_TextView_Legacy ID unsupported on this SYBO build",
        "1_CollapseAdd_InputValue_Enter Amount",
        "CollapseAdd_TextView_Legacy ID unsupported on this SYBO build",
        "2_CollapseAdd_Button_Add Currency",
        "CollapseAdd_TextView_Legacy ID unsupported on this SYBO build",
        "3_CollapseAdd_Button_Unlock All Skins",
        "CollapseAdd_TextView_Legacy ID unsupported on this SYBO build",
        "4_CollapseAdd_ButtonOnOff_Always Lucky Spin Free",
        "CollapseAdd_TextView_Legacy ID unsupported on this SYBO build",
        "5_CollapseAdd_SeekBar_Speed Player_0_50",
        "CollapseAdd_TextView_Legacy ID unsupported on this SYBO build",
        "6_CollapseAdd_SeekBar_Jump Height_0_50",
        "CollapseAdd_TextView_Legacy ID unsupported on this SYBO build",
        "7_CollapseAdd_ButtonOnOff_Unlimited Jump",
        "CollapseAdd_TextView_Legacy ID unsupported on this SYBO build",
        "8_CollapseAdd_ButtonOnOff_Auto Jump",
        "CollapseAdd_TextView_Legacy ID unsupported on this SYBO build",
        "9_CollapseAdd_Button_Win Level",
        "CollapseAdd_TextView_Legacy ID unsupported on this SYBO build",
        "Category_PLAYER",
        "Collapse_Player",
        "10_CollapseAdd_SeekBar_Speed Player_1_5",
        "11_CollapseAdd_SeekBar_Jump Height_1_5",
        "12_CollapseAdd_SeekBar_Gravity_1_5",
        "13_CollapseAdd_ButtonOnOff_Unlimited Jump",
        "CollapseAdd_TextView_Unsupported: no verified collision or air-jump suppression hook",
        "14_CollapseAdd_ButtonOnOff_Auto Jump",
        "15_CollapseAdd_ButtonOnOff_God Mode",
        "CollapseAdd_TextView_Uses the declared invincibility owner",
        "16_CollapseAdd_ButtonOnOff_No Collision",
        "CollapseAdd_TextView_Unsupported: no verified collision-suppression hook",
        "17_CollapseAdd_Button_Fly Jetpack",
        "CollapseAdd_TextView_Fixed draft flight parameters; device validation required",
        "19_CollapseAdd_SeekBar_Character Scale_1_3",
        "20_CollapseAdd_SeekBar_Magnet Radius (SphereCollider)_1_5",
        "CollapseAdd_TextView_Radius effect requires device validation",
        "21_CollapseAdd_ButtonOnOff_Magnet Always On",
        "22_CollapseAdd_SeekBar_Active Power Duration_1_5",
        "CollapseAdd_TextView_AdjustDuration semantics require device validation",
        "24_CollapseAdd_ButtonOnOff_Jetpack Never Ends",
        "CollapseAdd_TextView_Unsupported: no verified permanent-duration hook",
        "25_CollapseAdd_ButtonOnOff_Super Sneakers Never Ends",
        "CollapseAdd_TextView_Unsupported: no verified permanent-duration hook",
        "26_CollapseAdd_ButtonOnOff_Second Chance",
        "CollapseAdd_TextView_Unsupported: no verified second-chance grant semantics",
        "36_CollapseAdd_ButtonOnOff_No Obstacle Damage",
        "CollapseAdd_TextView_Unsupported: no verified obstacle-damage suppression hook",
        "Category_RUN",
        "Collapse_Run",
        "30_CollapseAdd_Button_Finish Run",
        "CollapseAdd_TextView_Requests run finish; a win is not guaranteed",
        "31_CollapseAdd_SeekBar_Debug Time Scale_1_5",
        "32_CollapseAdd_SeekBar_Event Score Multiplier_1_10",
        "33_CollapseAdd_ButtonOnOff_Freeze Score",
        "CollapseAdd_TextView_Unsupported: no verified score-freeze hook",
        "34_CollapseAdd_ButtonOnOff_Pause Unity Time",
        "Category_PROFILE",
        "Collapse_Profile",
        "40_CollapseAdd_Spinner_Currency Type_Coins,Keys,Hoverboards,HeadStarts,ScoreBoosters,EventCoins,Tickets,SeasonTokens,SeasonPoints,GoldenKeys,CollectionPoints,CrewCaps,SeasonCaps",
        "CollapseAdd_TextView_Values: Coins, Keys, Hoverboards, HeadStarts, ScoreBoosters, EventCoins, Tickets, SeasonTokens, SeasonPoints, GoldenKeys, CollectionPoints, CrewCaps, SeasonCaps",
        "41_CollapseAdd_InputValue_Amount",
        "42_CollapseAdd_Button_Add Profile Currency",
        "43_CollapseAdd_Button_Set Profile Currency",
        "44_CollapseAdd_Button_Unlock Characters Skins Boards",
        "CollapseAdd_TextView_Declaration-based grants only; failed or already-owned items are not claimed",
        "45_CollapseAdd_Button_Unlock Characters",
        "46_CollapseAdd_Button_Unlock Boards and Upgrades",
        "47_CollapseAdd_ButtonOnOff_All Upgrades Maxed",
        "CollapseAdd_TextView_Turning off does not revert existing upgrades",
        "51_CollapseAdd_Button_Reset Save",
        "CollapseAdd_TextView_Destructive: deletes profile data after confirmation",
        "Category_MENU",
        "Collapse_Menu",
        "60_CollapseAdd_SeekBar_Menu Opacity_30_100",
        "61_CollapseAdd_Button_Reload Player Settings",
        "62_CollapseAdd_Button_Adjust Active Power Durations (unvalidated)",
        "63_CollapseAdd_Button_Restart Menu Service",
        "RichTextView_Unassigned IDs have no verified mapping and are not actionable"
};

bool KnownFeature(int feature) {
    switch (feature) {
        case 0: case 1: case 2: case 3: case 4: case 5: case 6: case 7: case 8: case 9:
        case 10: case 11: case 12: case 13: case 14: case 15: case 16: case 17:
        case 19: case 20: case 21: case 22: case 24: case 25: case 26: case 30:
        case 31: case 32: case 33: case 34: case 36: case 40: case 41: case 42:
        case 43: case 44: case 45: case 46: case 47: case 51: case 60: case 61:
        case 62: case 63:
            return true;
        default:
            return false;
    }
}

const char *UnsupportedReason(int feature) {
    switch (feature) {
        case 0: case 1: case 2: case 3: case 4: case 5: case 6: case 7: case 8: case 9:
            return "legacy template ID has no verified SYBO declaration";
        case 13: return "no verified persistent unlimited-jump hook";
        case 16: return "no verified collision-suppression hook";
        case 24: return "no verified permanent Jetpack duration hook";
        case 25: return "no verified permanent Super Sneakers duration hook";
        case 26: return "no verified second-chance grant semantics";
        case 33: return "no verified score-freeze hook";
        case 36: return "no verified obstacle-damage suppression hook";
        default: return "no verified mapping in the supplied draft/dump";
    }
}

void Unsupported(JNIEnv *env, jobject context, int feature, bool loading) {
    if (loading) return;
    char message[192];
    std::snprintf(message, sizeof(message), "ID %d is unsupported (%s); no action was taken",
                  feature, UnsupportedReason(feature));
    NotifyImmediate(env, context, message);
}

int CurrencyFromSpinner(int index) {
    static const int currencies[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 11, 12, 16, 17};
    if (index < 0 || index >= static_cast<int>(sizeof(currencies) / sizeof(currencies[0])))
        return kCurrencyCoins;
    return currencies[index];
}

bool JavaSetOpacity(JNIEnv *env, jobject context, int value) {
    jclass menu = nullptr;
    {
        std::lock_guard<std::mutex> lock(g_jniMutex);
        if (g_menuClass) menu = static_cast<jclass>(env->NewLocalRef(g_menuClass));
    }
    if (!menu) return false;
    jmethodID method = env->GetStaticMethodID(menu, "SetOpacity", "(F)Z");
    if (!method) {
        if (env->ExceptionCheck()) env->ExceptionClear();
        env->DeleteLocalRef(menu);
        return false;
    }
    jboolean result = env->CallStaticBooleanMethod(menu, method, static_cast<jfloat>(value) / 100.0f);
    env->DeleteLocalRef(menu);
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        return false;
    }
    (void)context;
    return result == JNI_TRUE;
}

bool JavaRestartMenu(JNIEnv *env, jobject context) {
    jclass menu = nullptr;
    {
        std::lock_guard<std::mutex> lock(g_jniMutex);
        if (g_menuClass) menu = static_cast<jclass>(env->NewLocalRef(g_menuClass));
    }
    if (!menu) return false;
    jmethodID method = env->GetStaticMethodID(
            menu, "Restart", "(Landroid/content/Context;)Z");
    if (!method) {
        if (env->ExceptionCheck()) env->ExceptionClear();
        env->DeleteLocalRef(menu);
        return false;
    }
    jboolean result = env->CallStaticBooleanMethod(menu, method, context);
    env->DeleteLocalRef(menu);
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        return false;
    }
    return result == JNI_TRUE;
}

void ManagerUpdateHook() {
    if (origManagerUpdate) origManagerUpdate();
    ++g_frame;
    DrainActions();
    ApplyPlayerSettings(false);
    ApplyGodOwner(false);
    ApplyMagnetOwner(false);
    ApplyAutoJump(false);
}

bool InstallUpdateHook() {
    void *target = Il2CppGetMethodOffset(kGame, "SYBO.Subway", "ManagerLocator", "Update", 0);
    if (!target) {
        LogError("ManagerLocator.Update is unavailable; game actions will report a fallback");
        return false;
    }
    if (DobbyHook(target, reinterpret_cast<void *>(ManagerUpdateHook),
                  reinterpret_cast<void **>(&origManagerUpdate)) != 0) {
        LogError("Could not install ManagerLocator.Update hook");
        return false;
    }
    return true;
}

} // namespace

void SyboSetJavaVM(JavaVM *vm) {
    g_javaVm = vm;
}

jobjectArray SyboGetFeatureList(JNIEnv *env) {
    if (!env) return nullptr;
    jclass stringClass = env->FindClass("java/lang/String");
    if (!stringClass) return nullptr;
    const int count = static_cast<int>(sizeof(kFeatures) / sizeof(kFeatures[0]));
    jobjectArray result = env->NewObjectArray(count, stringClass, nullptr);
    env->DeleteLocalRef(stringClass);
    if (!result) return nullptr;
    for (int i = 0; i < count; ++i) {
        jstring value = env->NewStringUTF(kFeatures[i]);
        env->SetObjectArrayElement(result, i, value);
        env->DeleteLocalRef(value);
    }
    return result;
}

bool SyboIsGameLibLoaded() {
    return Il2CppIsReady() && Il2CppIsAssembliesLoaded();
}

bool SyboIsReady() {
    return g_ready.load();
}

void SyboInitialize() {
    if (g_initializing.exchange(true)) return;
    // The native library constructor can run before Unity has loaded IL2CPP.
    // Retry on this detached thread; never block the Android UI thread here.
    for (int attempt = 0; attempt < 60 && !g_ready.load(); ++attempt) {
        Il2CppAttach("libil2cpp.so");
        if (Il2CppIsReady() && Il2CppIsAssembliesLoaded()) {
            if (InstallUpdateHook()) {
                g_updateHookReady.store(true);
                g_ready.store(true);
                break;
            }
            LogError("ManagerLocator.Update is not ready; initialization will retry");
        }
        sleep(1);
    }
    g_initializing.store(false);
    if (!g_ready.load()) {
        LogError("SYBO initialization did not complete; actions will report unsupported fallback");
    } else {
        Log("SYBO metadata module ready");
    }
}

void SyboChangeFeature(JNIEnv *env, jobject context, jint feature, jint value,
                       jboolean boolValue, jstring stringValue) {
    if (!env) return;
    SetContext(env, context);
    (void)stringValue; // Retained for the existing Changes JNI signature.
    const bool loading = PreferenceLoading(env);
    const bool enabled = boolValue == JNI_TRUE;

    if (!KnownFeature(feature)) {
        Unsupported(env, context, feature, loading);
        return;
    }

    switch (feature) {
        case 0: case 1: case 2: case 3: case 4: case 5: case 6: case 7: case 8: case 9:
            Unsupported(env, context, feature, loading);
            break;
        case 10:
            g_speedFactor.store(Clamp(static_cast<float>(value), 1.0f, 5.0f));
            if (!loading) QueueGameAction(env, context, [] { ApplyPlayerSettings(true); });
            break;
        case 11:
            g_jumpFactor.store(Clamp(static_cast<float>(value), 1.0f, 5.0f));
            if (!loading) QueueGameAction(env, context, [] { ApplyPlayerSettings(true); });
            break;
        case 12:
            g_gravityFactor.store(Clamp(static_cast<float>(value), 1.0f, 5.0f));
            if (!loading) QueueGameAction(env, context, [] { ApplyPlayerSettings(true); });
            break;
        case 13: case 16: case 24: case 25: case 26: case 33: case 36:
            Unsupported(env, context, feature, loading);
            break;
        case 14:
            g_autoJump.store(enabled);
            if (!loading) QueueGameAction(env, context, [] { ApplyAutoJump(true); });
            break;
        case 15:
            g_godMode.store(enabled);
            if (!loading) QueueGameAction(env, context, [] { ApplyGodOwner(true); });
            break;
        case 17:
            if (!loading) QueueGameAction(env, context, [] { FlyNow(); });
            break;
        case 19:
            g_characterScale.store(Clamp(static_cast<float>(value), 1.0f, 3.0f));
            if (!loading) QueueGameAction(env, context, [] { ApplyPlayerSettings(true); });
            break;
        case 20:
            g_magnetRadiusFactor.store(Clamp(static_cast<float>(value), 1.0f, 5.0f));
            if (!loading) QueueGameAction(env, context, [] { ApplyPlayerSettings(true); });
            break;
        case 21:
            g_magnetAlwaysOn.store(enabled);
            if (!loading) QueueGameAction(env, context, [] { ApplyMagnetOwner(true); });
            break;
        case 22: {
            const float newFactor = Clamp(static_cast<float>(value), 1.0f, 5.0f);
            g_powerDurationFactor.store(newFactor);
            if (!loading) {
                // The button and slider share one explicit apply operation.
                // Preference restoration never changes active powers.
                QueueGameAction(env, context, [] { AdjustActivePowerDurations(); });
            }
            break;
        }
        case 30:
            if (!loading) QueueGameAction(env, context, [] { FinishRun(); });
            break;
        case 31:
            g_gameSpeed.store(Clamp(static_cast<float>(value), 1.0f, 5.0f));
            if (!loading) QueueGameAction(env, context, [] { ChangeGameSpeed(); });
            break;
        case 32:
            g_scoreMultiplier.store(std::max(1, std::min(value, 10)));
            if (!loading) QueueGameAction(env, context, [] { SetScoreMultiplier(); });
            break;
        case 34:
            if (!loading) QueueGameAction(env, context, [enabled] { SetUnityPause(enabled); });
            break;
        case 40:
            g_currencyType.store(CurrencyFromSpinner(value));
            break;
        case 41:
            // An unset numeric preference is zero; do not overwrite the useful
            // default with zero during menu construction.  Explicit user zero
            // is still accepted for Set Currency.
            if (!loading || value != 0 || g_amountInitialized.load()) {
                g_amount.store(value);
                g_amountInitialized.store(true);
            }
            break;
        case 42:
            if (!loading) QueueGameAction(env, context, [] { ChangeProfileCurrency(false); });
            break;
        case 43:
            if (!loading) QueueGameAction(env, context, [] { ChangeProfileCurrency(true); });
            break;
        case 44:
            if (!loading) QueueGameAction(env, context, [] {
                UnlockItems(true, true);
                UnlockItems(true, false);
                UnlockItems(false, true);
            });
            break;
        case 45:
            if (!loading) QueueGameAction(env, context, [] { UnlockItems(true, true); });
            break;
        case 46:
            if (!loading) QueueGameAction(env, context, [] { UnlockItems(false, true); });
            break;
        case 47:
            if (!loading) {
                if (enabled) {
                    QueueGameAction(env, context, [] { MaxUpgrades(); });
                } else {
                    NotifyImmediate(env, context,
                                    "Turning off does not revert existing upgrades; no action was taken");
                }
            }
            break;
        case 51:
            if (!loading) QueueGameAction(env, context, [] { ResetSave(); });
            break;
        case 60: {
            const int opacity = Clamp(value > 0 ? value : 100, 30, 100);
            if (!loading && !JavaSetOpacity(env, context, opacity)) {
                NotifyImmediate(env, context, "Menu opacity is unavailable; no opacity change is claimed");
            }
            break;
        }
        case 61:
            if (!loading) QueueGameAction(env, context, [] { ApplyPlayerSettings(true); });
            break;
        case 62:
            if (!loading) QueueGameAction(env, context, [] { AdjustActivePowerDurations(); });
            break;
        case 63:
            if (!loading && !JavaRestartMenu(env, context)) {
                NotifyImmediate(env, context, "Menu service restart is unavailable; no restart is claimed");
            }
            break;
        default:
            Unsupported(env, context, feature, loading);
            break;
    }
}
