#include <list>
#include <vector>
#include <string.h>
#include <pthread.h>
#include <thread>
#include <cstring>
#include <jni.h>
#include <unistd.h>
#include <fstream>
#include <iostream>
#include <dlfcn.h>
#include "Includes/Logger.h"
#include "Includes/obfuscate.h"
#include "KittyMemory/MemoryPatch.h"
#include "KittyMemory/kittyScanner.h"
#include "KittyMemory/kittyUtils.h"

#include "Includes/Utils.h"
#include "Menu/Setup.h"
#include "Dobby/dobby.h"
#include "AutoHook/Il2Cpp.h"
#include "AutoHook/Tools.h"
#include "EasyPatch.h"

#include <set>


#include "Includes/MonoString.h" 
#include "Includes/Strings.h" 
//Target lib here
#define targetLibName OBFUSCATE("libil2cpp.so")

struct MemPatches {
    MemoryPatch ;
	
} hexaMods;



bool addCurrency = false;
int CurrencyType = 101;
int Amount = 0;

void (*AddCurrency)(int currencyType,int value,bool useCallback,bool saveData);
void* (*orig_new_Instance)();

void* new_Instance() {
    void* UserInventory = orig_new_Instance();

    if (UserInventory != nullptr) {
        if (addCurrency) {
            addCurrency = false;
            if (AddCurrency != nullptr) {
                AddCurrency(CurrencyType,Amount,true,true);
            }
        }
    }
    return UserInventory;
}







float PlayerSpeed = 0.0f;



void (*old_speed)(void *instance);
void speed(void *instance) {
    if (instance != NULL) {
        if (PlayerSpeed) {
            *(float *) ((uintptr_t) instance + Il2CppGetFieldOffset("MoreMountains.CorgiEngine.dll", "MoreMountains.CorgiEngine", "CharacterHorizontalMovement", "<MovementSpeed>k__BackingField")) = PlayerSpeed;
        }
		
    }
    return old_speed(instance);
}

float JumpHeight = 0.0f;
bool AutoJump = false;

void (*JumpStart)(void *instance);

void (*old_CharacterJump)(void *instance);
void CharacterJump(void *instance) {
    if (instance != NULL) {
        if (JumpHeight) {
            *(float *) ((uintptr_t) instance + Il2CppGetFieldOffset("MoreMountains.CorgiEngine.dll", "MoreMountains.CorgiEngine", "CharacterJump", "JumpHeight")) = JumpHeight;
        }
        if (AutoJump) {
			JumpStart(instance);
		}
		
    }
    return old_CharacterJump(instance);
}

bool AlwaysLuckySpinFree = false;

bool (*old_IsEnoughTimeSpin)();
bool IsEnoughTimeSpin() {
        if (AlwaysLuckySpinFree) {
            return true;
        
    }
    return old_IsEnoughTimeSpin();
}

bool UnlimitedJump = false;

bool (*old_EvaluateJumpConditions)(void *instance);
bool EvaluateJumpConditions(void *instance) {
    if (instance != NULL) {
        if (UnlimitedJump) {
            return true;
        }
    }
    return old_EvaluateJumpConditions(instance);
}





bool WinLevel = false;


void (*OnWin)(void *instance);
void (*old_GamePlatformerController)(void *instance);
void GamePlatformerController(void *instance) {
	if (instance != NULL) {
		if (WinLevel) {
		    WinLevel = false;
			OnWin(instance);
		}
	}
	return old_GamePlatformerController(instance);
}


bool UnlockAllSkins = false;

void (*GiveSkin)(Il2CppString* skinId);
Il2CppString* (*orig_get_Id)(void* instance);

static bool g_insideUnlockSkins = false;      
static std::set<std::string> g_grantedSkinIds; 


static void tryGrantSkin(Il2CppString* id) {
    if (id == NULL || GiveSkin == NULL) return;
    const char* skinId = id->CString();
    if (skinId == NULL || skinId[0] == '\0') return;
    if (g_grantedSkinIds.find(skinId) != g_grantedSkinIds.end()) return; 
    g_grantedSkinIds.insert(skinId);
    g_insideUnlockSkins = true;
    GiveSkin(id);
    g_insideUnlockSkins = false;
}

Il2CppString* hooked_get_Id(void* instance) {
    Il2CppString* id = orig_get_Id(instance);

    if (UnlockAllSkins && !g_insideUnlockSkins && instance != NULL)
        tryGrantSkin(id);

    return id;
}


//size_t isGloveField = Il2CppGetFieldOffset("Assembly-CSharp.dll", "", "PlayerScript", "_owner");

void *hack_thread(void *) {
    while (!unityMap.isValid()) {
    unityMap = KittyMemory::getLibraryBaseMap("libunity.so");
    il2cppMap = KittyMemory::getLibraryBaseMap("libil2cpp.so");
    sleep(1);
  }
    sleep(5);
    Il2CppAttach();
    
 AddCurrency = (void(*)(int,int,bool,bool))Il2CppGetMethodOffset(
    "Assembly-CSharp.dll", "JacatGames.UserSaveData", "UserInventory", "AddCurrency", 4);
 
 JumpStart = (void(*)(void*))Il2CppGetMethodOffset(
    "MoreMountains.CorgiEngine.dll", "MoreMountains.CorgiEngine", "CharacterJump", "JumpStart", 0);
 
 OnWin = (void(*)(void*))Il2CppGetMethodOffset(
    "Assembly-CSharp.dll", "", "GamePlatformerController", "OnWin", 0);
    
DobbyHook(Il2CppGetMethodOffset("Assembly-CSharp.dll", "JacatGames.UserSaveData", "UserInventory", "get_Instance", 0),(void*)new_Instance,(void**)&orig_new_Instance);

DobbyHook(Il2CppGetMethodOffset("Assembly-CSharp.dll", "JacatGames.UserSaveData", "UserSpin", "IsEnoughTimeSpin", 0),(void*)IsEnoughTimeSpin,(void**)&old_IsEnoughTimeSpin);

DobbyHook(Il2CppGetMethodOffset("MoreMountains.CorgiEngine.dll", "MoreMountains.CorgiEngine", "CharacterJump", "EvaluateJumpConditions", 0),(void*)EvaluateJumpConditions,(void**)&old_EvaluateJumpConditions);

DobbyHook(Il2CppGetMethodOffset("MoreMountains.CorgiEngine.dll", "MoreMountains.CorgiEngine", "CharacterHorizontalMovement", "UpdateAnimator", 0),(void*)speed,(void**)&old_speed);

DobbyHook(Il2CppGetMethodOffset("MoreMountains.CorgiEngine.dll", "MoreMountains.CorgiEngine", "CharacterJump", "UpdateAnimator", 0),(void*)CharacterJump,(void**)&old_CharacterJump);

DobbyHook(Il2CppGetMethodOffset("Assembly-CSharp.dll", "", "GamePlatformerController", "Update", 0),(void*)GamePlatformerController,(void**)&old_GamePlatformerController);

GiveSkin = (void(*)(Il2CppString*))Il2CppGetMethodOffset(
    "Assembly-CSharp.dll", "JacatGames.Platformer", "UserCharacterSkin", "GiveSkin", 1);

DobbyHook(Il2CppGetMethodOffset("Assembly-CSharp.dll", "", "SO_DefineSkin", "get_Id", 0),(void*)hooked_get_Id,(void**)&orig_get_Id);	
    return nullptr;
}    

jobjectArray GetFeatureList(JNIEnv *env, jobject context) {
    jobjectArray ret;

    const char *features[] = {
            OBFUSCATE("Collapse_PLAYER"),
            OBFUSCATE("5_CollapseAdd_SeekBar_Speed Player_0_50"),
            OBFUSCATE("6_CollapseAdd_SeekBar_Jump Height_0_50"),
            OBFUSCATE("7_CollapseAdd_ButtonOnOff_Unlimited Jump"),
            OBFUSCATE("8_CollapseAdd_ButtonOnOff_Auto Jump"),
            
            OBFUSCATE("Collapse_GAME"),
            OBFUSCATE("9_CollapseAdd_Button_Win Level"),
            
            OBFUSCATE("Collapse_PROFILE"),
            OBFUSCATE("0_CollapseAdd_Spinner_Select Currency Type_Money,Candy,SkipTicket"),
            OBFUSCATE("1_CollapseAdd_InputValue_Enter Amount"),
            OBFUSCATE("2_CollapseAdd_Button_Add Currency"),
            OBFUSCATE("3_CollapseAdd_Button_Unlock All Skins"),
            OBFUSCATE("4_CollapseAdd_ButtonOnOff_Always Lucky Spin Free"),          
    };

    //Now you dont have to manually update the number everytime;
    int Total_Feature = (sizeof features / sizeof features[0]);
    ret = (jobjectArray)
            env->NewObjectArray(Total_Feature, env->FindClass(OBFUSCATE("java/lang/String")),
                                env->NewStringUTF(""));

    for (int i = 0; i < Total_Feature; i++)
        env->SetObjectArrayElement(ret, i, env->NewStringUTF(features[i]));

    return (ret);
}

void Changes(JNIEnv *env, jclass clazz, jobject obj,
                                        jint featNum, jstring featName, jint value,
                                        jboolean boolean, jstring str) {

    LOGD(OBFUSCATE("Feature name: %d - %s | Value: = %d | Bool: = %d | Text: = %s"), featNum,
         env->GetStringUTFChars(featName, 0), value,
         boolean, str != NULL ? env->GetStringUTFChars(str, 0) : "");

    //BE CAREFUL NOT TO ACCIDENTLY REMOVE break;

    switch (featNum) {
        case 0:
            switch (value) {
            case 0: CurrencyType = 101; break;
            case 1: CurrencyType = 102; break;
            case 2: CurrencyType = 103; break;
            default: CurrencyType = 101; break;
            }
            break; 
        case 1:
            Amount = value;
            break; 
        case 2:
            addCurrency = true;
            break; 
        case 3:
            UnlockAllSkins = true;
            break;
        case 4:
            AlwaysLuckySpinFree = boolean;
            break; 
        case 5:
            PlayerSpeed = (float) value;
            break; 
        case 6:
            JumpHeight = (float) value;
            break; 
        case 7:
            UnlimitedJump = boolean;
            break; 
        case 8:
            AutoJump = boolean;
            break; 
        case 9:
            WinLevel = true;
            break; 
    }
}

__attribute__((constructor))
void lib_main() {
    // Create a new thread so it does not block the main thread, means the game would not freeze
    pthread_t ptid;
    pthread_create(&ptid, NULL, hack_thread, NULL);
}

int RegisterMenu(JNIEnv *env) {
    JNINativeMethod methods[] = {
            {OBFUSCATE("Icon"), OBFUSCATE("()Ljava/lang/String;"), reinterpret_cast<void *>(Icon)},
            {OBFUSCATE("IconWebViewData"),  OBFUSCATE("()Ljava/lang/String;"), reinterpret_cast<void *>(IconWebViewData)},
            {OBFUSCATE("IsGameLibLoaded"),  OBFUSCATE("()Z"), reinterpret_cast<void *>(isGameLibLoaded)},
            {OBFUSCATE("Init"),  OBFUSCATE("(Landroid/content/Context;Landroid/widget/TextView;Landroid/widget/TextView;)V"), reinterpret_cast<void *>(Init)},
            {OBFUSCATE("SettingsList"),  OBFUSCATE("()[Ljava/lang/String;"), reinterpret_cast<void *>(SettingsList)},
            {OBFUSCATE("GetFeatureList"),  OBFUSCATE("()[Ljava/lang/String;"), reinterpret_cast<void *>(GetFeatureList)},
    };

    jclass clazz = env->FindClass(OBFUSCATE("com/android/support/Menu"));
    if (!clazz)
        return JNI_ERR;
    if (env->RegisterNatives(clazz, methods, sizeof(methods) / sizeof(methods[0])) != 0)
        return JNI_ERR;
    return JNI_OK;
}

int RegisterPreferences(JNIEnv *env) {
    JNINativeMethod methods[] = {
            {OBFUSCATE("Changes"), OBFUSCATE("(Landroid/content/Context;ILjava/lang/String;IZLjava/lang/String;)V"), reinterpret_cast<void *>(Changes)},
    };
    jclass clazz = env->FindClass(OBFUSCATE("com/android/support/Preferences"));
    if (!clazz)
        return JNI_ERR;
    if (env->RegisterNatives(clazz, methods, sizeof(methods) / sizeof(methods[0])) != 0)
        return JNI_ERR;
    return JNI_OK;
}

int RegisterMain(JNIEnv *env) {
    JNINativeMethod methods[] = {
            {OBFUSCATE("CheckOverlayPermission"), OBFUSCATE("(Landroid/content/Context;)V"), reinterpret_cast<void *>(CheckOverlayPermission)},
    };
    jclass clazz = env->FindClass(OBFUSCATE("com/android/support/Main"));
    if (!clazz)
        return JNI_ERR;
    if (env->RegisterNatives(clazz, methods, sizeof(methods) / sizeof(methods[0])) != 0)
        return JNI_ERR;

    return JNI_OK;
}

extern "C"
JNIEXPORT jint JNICALL
JNI_OnLoad(JavaVM *vm, void *reserved) {
    JNIEnv *env;
    vm->GetEnv((void **) &env, JNI_VERSION_1_6);
    if (RegisterMenu(env) != 0)
        return JNI_ERR;
    if (RegisterPreferences(env) != 0)
        return JNI_ERR;
    if (RegisterMain(env) != 0)
        return JNI_ERR;
    return JNI_VERSION_1_6;
}
