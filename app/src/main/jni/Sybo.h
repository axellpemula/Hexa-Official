#pragma once

#include <jni.h>

// Called from JNI_OnLoad and from the native initialization thread.
void SyboSetJavaVM(JavaVM *vm);
void SyboInitialize();

// The existing Preferences.Changes JNI signature is retained.  Gameplay and
// profile work is queued and executed on the Unity thread by ManagerLocator.
void SyboChangeFeature(JNIEnv *env, jobject context, jint feature, jint value,
                       jboolean boolValue, jstring stringValue);

// The menu obtains its IDs and labels from this module so the Java dispatch
// and native dispatch cannot silently drift apart.
jobjectArray SyboGetFeatureList(JNIEnv *env);
bool SyboIsGameLibLoaded();
bool SyboIsReady();
