#include <sstream>
#include "Menu/Menu.h"
#include "Menu/get_device_api_level_inlines.h"

//Jni stuff from MrDarkRX https://github.com/MrDarkRXx/DarkMod-Floating
void setDialog(jobject ctx, JNIEnv *env, const char *title, const char *msg){
    jclass Alert = env->FindClass(OBFUSCATE("android/app/AlertDialog$Builder"));
    jmethodID AlertCons = env->GetMethodID(Alert, OBFUSCATE("<init>"), OBFUSCATE("(Landroid/content/Context;)V"));

    jobject MainAlert = env->NewObject(Alert, AlertCons, ctx);

    jmethodID setTitle = env->GetMethodID(Alert, OBFUSCATE("setTitle"), OBFUSCATE("(Ljava/lang/CharSequence;)Landroid/app/AlertDialog$Builder;"));
    env->CallObjectMethod(MainAlert, setTitle, env->NewStringUTF(title));

    jmethodID setMsg = env->GetMethodID(Alert, OBFUSCATE("setMessage"), OBFUSCATE("(Ljava/lang/CharSequence;)Landroid/app/AlertDialog$Builder;"));
    env->CallObjectMethod(MainAlert, setMsg, env->NewStringUTF(msg));

    jmethodID setCa = env->GetMethodID(Alert, OBFUSCATE("setCancelable"), OBFUSCATE("(Z)Landroid/app/AlertDialog$Builder;"));
    env->CallObjectMethod(MainAlert, setCa, false);

    jmethodID setPB = env->GetMethodID(Alert, OBFUSCATE("setPositiveButton"), OBFUSCATE("(Ljava/lang/CharSequence;Landroid/content/DialogInterface$OnClickListener;)Landroid/app/AlertDialog$Builder;"));
    env->CallObjectMethod(MainAlert, setPB, env->NewStringUTF("Ok"), static_cast<jobject>(NULL));

    jmethodID create = env->GetMethodID(Alert, OBFUSCATE("create"), OBFUSCATE("()Landroid/app/AlertDialog;"));
    jobject creaetob = env->CallObjectMethod(MainAlert, create);

    jclass AlertN = env->FindClass(OBFUSCATE("android/app/AlertDialog"));

    jmethodID show = env->GetMethodID(AlertN, OBFUSCATE("show"), OBFUSCATE("()V"));
    env->CallVoidMethod(creaetob, show);
}

void Toast(JNIEnv *env, jobject thiz, const char *text, int length) {
    jstring jstr = env->NewStringUTF(text);
    jclass toast = env->FindClass(OBFUSCATE("android/widget/Toast"));
    jmethodID methodMakeText =env->GetStaticMethodID(toast,OBFUSCATE("makeText"),OBFUSCATE("(Landroid/content/Context;Ljava/lang/CharSequence;I)Landroid/widget/Toast;"));
    jobject toastobj = env->CallStaticObjectMethod(toast, methodMakeText,thiz, jstr, length);
    jmethodID methodShow = env->GetMethodID(toast, OBFUSCATE("show"), OBFUSCATE("()V"));
    env->CallVoidMethod(toastobj, methodShow);
}

void startActivityPermisson(JNIEnv *env, jobject ctx){
    jclass native_context = env->GetObjectClass(ctx);
    jmethodID startActivity = env->GetMethodID(native_context, OBFUSCATE("startActivity"),OBFUSCATE("(Landroid/content/Intent;)V"));

    jmethodID pack = env->GetMethodID(native_context, OBFUSCATE("getPackageName"),OBFUSCATE("()Ljava/lang/String;"));
    jstring packageName = static_cast<jstring>(env->CallObjectMethod(ctx, pack));

    const char *pkg = env->GetStringUTFChars(packageName, 0);

    std::stringstream pkgg;
    pkgg << OBFUSCATE("package:");
    pkgg << pkg;
    std::string pakg = pkgg.str();

    jclass Uri = env->FindClass(OBFUSCATE("android/net/Uri"));
    jmethodID Parce = env->GetStaticMethodID(Uri, OBFUSCATE("parse"), OBFUSCATE("(Ljava/lang/String;)Landroid/net/Uri;"));
    jobject UriMethod = env->CallStaticObjectMethod(Uri, Parce, env->NewStringUTF(pakg.c_str()));

    jclass intentclass = env->FindClass(OBFUSCATE("android/content/Intent"));
    jmethodID newIntent = env->GetMethodID(intentclass, OBFUSCATE("<init>"), OBFUSCATE("(Ljava/lang/String;Landroid/net/Uri;)V"));
    jobject intent = env->NewObject(intentclass,newIntent,env->NewStringUTF(OBFUSCATE("android.settings.action.MANAGE_OVERLAY_PERMISSION")), UriMethod);

    env->CallVoidMethod(ctx, startActivity, intent);
}

void startService(JNIEnv *env, jobject ctx){
    jclass native_context = env->GetObjectClass(ctx);
    jclass intentClass = env->FindClass(OBFUSCATE("android/content/Intent"));
    jclass actionString = env->FindClass(OBFUSCATE("com/android/support/Launcher"));
    jmethodID newIntent = env->GetMethodID(intentClass, OBFUSCATE("<init>"), OBFUSCATE("(Landroid/content/Context;Ljava/lang/Class;)V"));
    jobject intent = env->NewObject(intentClass,newIntent,ctx,actionString);
    jmethodID startActivityMethodId = env->GetMethodID(native_context, OBFUSCATE("startService"), OBFUSCATE("(Landroid/content/Intent;)Landroid/content/ComponentName;"));
    env->CallObjectMethod(ctx, startActivityMethodId, intent);
}

//Needed jclass parameter because this is a static java method
void CheckOverlayPermission(JNIEnv *env, jclass thiz, jobject ctx){
    //If overlay permission option is greyed out, make sure to add android.permission.SYSTEM_ALERT_WINDOW in manifest

    LOGI(OBFUSCATE("Check overlay permission"));

    int sdkVer = api_level();
    if (sdkVer >= 23){ //Android 6.0
        jclass Settings = env->FindClass(OBFUSCATE("android/provider/Settings"));
        jmethodID canDraw =env->GetStaticMethodID(Settings, OBFUSCATE("canDrawOverlays"), OBFUSCATE("(Landroid/content/Context;)Z"));
        jboolean canDrawOverlays = env->CallStaticBooleanMethod(Settings, canDraw, ctx);
        if (env->ExceptionCheck()) {
            env->ExceptionClear();
            Toast(env,ctx,OBFUSCATE("Could not check overlay permission."),1);
            return;
        }
        if (!canDrawOverlays){
            Toast(env,ctx,OBFUSCATE("Overlay permission is required in order to show mod menu."),1);
            startActivityPermisson(env, ctx);
            // Opening the system settings screen must never kill the game
            // process.  The user can return to the game and start the menu
            // again after granting permission.
            if (env->ExceptionCheck()) {
                env->ExceptionClear();
                Toast(env,ctx,OBFUSCATE("Could not open overlay permission settings."),1);
            }
            return;
        }
    }


    LOGI(OBFUSCATE("Start service"));

    //StartMod Normal
    startService(env, ctx);
    if (env->ExceptionCheck()) {
        // A background-service restriction or a revoked permission must not
        // become an uncaught Java exception in the game process.
        env->ExceptionClear();
        Toast(env,ctx,OBFUSCATE("Could not start the mod menu. Check overlay permission."),1);
    }
}

// My Toast
void MyToast(JNIEnv *env, jobject context, const char *text, int length) {

    // ================================
    //  TextView Class & Methods
    // ================================
    jclass textViewClass = env->FindClass("android/widget/TextView");
    jmethodID textViewConstructor = env->GetMethodID(textViewClass, "<init>", "(Landroid/content/Context;)V");
    jmethodID setTextMethod = env->GetMethodID(textViewClass, "setText", "(Ljava/lang/CharSequence;)V");
    jmethodID setPaddingMethod = env->GetMethodID(textViewClass, "setPadding", "(IIII)V");
    jmethodID setTextColorMethod = env->GetMethodID(textViewClass, "setTextColor", "(I)V");
    jmethodID setTextSizeMethod = env->GetMethodID(textViewClass, "setTextSize", "(F)V");
    jmethodID setGravityMethod = env->GetMethodID(textViewClass, "setGravity", "(I)V");
    jmethodID setShadowLayerMethod = env->GetMethodID(textViewClass, "setShadowLayer", "(FFFI)V");
    jmethodID startAnimationMethod = env->GetMethodID(textViewClass, "startAnimation", "(Landroid/view/animation/Animation;)V");

    // ================================
    //  Typeface Class (CUSTOM FONT)
    // ================================
    jclass typefaceClass = env->FindClass("android/graphics/Typeface");
    jmethodID createFromAssetMethod = env->GetStaticMethodID(
            typefaceClass,
            "createFromAsset",
            "(Landroid/content/res/AssetManager;Ljava/lang/String;)Landroid/graphics/Typeface;"
    );

    jmethodID setTypefaceMethod = env->GetMethodID(
            textViewClass,
            "setTypeface",
            "(Landroid/graphics/Typeface;)V"
    );

    // Get AssetManager
    jclass contextClass = env->GetObjectClass(context);
    jmethodID getAssetsMethod = env->GetMethodID(contextClass, "getAssets", "()Landroid/content/res/AssetManager;");
    jobject assetManager = env->CallObjectMethod(context, getAssetsMethod);

    // Load custom font from assets/fonts/
    jstring fontPath = env->NewStringUTF("fonts/DaniDan.ttf");
    jobject customFont = env->CallStaticObjectMethod(
            typefaceClass,
            createFromAssetMethod,
            assetManager,
            fontPath
    );
    env->DeleteLocalRef(fontPath);

    // ================================
    //  GradientDrawable Class
    // ================================
    jclass gradientDrawableClass = env->FindClass("android/graphics/drawable/GradientDrawable");
    jmethodID gradientDrawableConstructor = env->GetMethodID(gradientDrawableClass, "<init>", "()V");
    jmethodID setColorsMethod = env->GetMethodID(gradientDrawableClass, "setColors", "([I)V");
    jmethodID setCornerRadiiMethod = env->GetMethodID(gradientDrawableClass, "setCornerRadii", "([F)V");
    jmethodID setStrokeMethod = env->GetMethodID(gradientDrawableClass, "setStroke", "(II)V");
    jmethodID setBackgroundDrawableMethod = env->GetMethodID(textViewClass, "setBackgroundDrawable", "(Landroid/graphics/drawable/Drawable;)V");

    // ================================
    //  Toast Class
    // ================================
    jclass toastClass = env->FindClass("android/widget/Toast");
    jmethodID makeTextMethod = env->GetStaticMethodID(toastClass, "makeText", "(Landroid/content/Context;Ljava/lang/CharSequence;I)Landroid/widget/Toast;");
    jmethodID setViewMethod = env->GetMethodID(toastClass, "setView", "(Landroid/view/View;)V");
    jmethodID showMethod = env->GetMethodID(toastClass, "show", "()V");

    // ================================
    //  Create TextView
    // ================================
    jobject textView = env->NewObject(textViewClass, textViewConstructor, context);
    jstring textJString = env->NewStringUTF(text);
    env->CallVoidMethod(textView, setTextMethod, textJString);
    env->CallVoidMethod(textView, setPaddingMethod, 55, 30, 55, 30);
    env->CallVoidMethod(textView, setTextSizeMethod, 16.0f);
    env->CallVoidMethod(textView, setTextColorMethod, 0xFFFFFFFF);
    env->CallVoidMethod(textView, setGravityMethod, 17);

    // Apply custom font
    env->CallVoidMethod(textView, setTypefaceMethod, customFont);

    // Shadow Glow
    env->CallVoidMethod(textView, setShadowLayerMethod,
        8.0f, 0.0f, 0.0f,
        0xAA000000);

    // ================================
    //  Create Gradient Background
    // ================================
    jobject gradientDrawable = env->NewObject(gradientDrawableClass, gradientDrawableConstructor);

    // Gradient 2 warna
    jintArray colorsArray = env->NewIntArray(2);
    jint colors[2] = {
        static_cast<jint>(0xFF1D1D1D),
        static_cast<jint>(0xFF000000)
    };
    env->SetIntArrayRegion(colorsArray, 0, 2, colors);
    env->CallVoidMethod(gradientDrawable, setColorsMethod, colorsArray);
    env->DeleteLocalRef(colorsArray);

    // Rounded corners
    jfloatArray radiiArray = env->NewFloatArray(8);
    jfloat radii[] = {60,60, 60,60, 60,60, 60,60};
    env->SetFloatArrayRegion(radiiArray, 0, 8, radii);
    env->CallVoidMethod(gradientDrawable, setCornerRadiiMethod, radiiArray);
    env->DeleteLocalRef(radiiArray);

    // Border neon
    env->CallVoidMethod(gradientDrawable, setStrokeMethod, 4, 0xFF42A5F5);

    // Apply background
    env->CallVoidMethod(textView, setBackgroundDrawableMethod, gradientDrawable);

    // ================================
    //  Fade-in Animation
    // ================================
    jclass alphaClass = env->FindClass("android/view/animation/AlphaAnimation");
    jmethodID alphaConstructor = env->GetMethodID(alphaClass, "<init>", "(FF)V");

    jobject fadeIn = env->NewObject(alphaClass, alphaConstructor, 0.0f, 1.0f);
    env->CallVoidMethod(textView, startAnimationMethod, fadeIn);

    // ================================
    //  Show Toast
    // ================================
    jobject toast = env->CallStaticObjectMethod(toastClass, makeTextMethod, context, textJString, length);
    env->CallVoidMethod(toast, setViewMethod, textView);
    env->CallVoidMethod(toast, showMethod);

    env->DeleteLocalRef(textJString);
}



void Init(JNIEnv *env, jobject thiz, jobject ctx, jobject title, jobject subtitle){
    //Set sub title
    setText(env, title, OBFUSCATE("<b>Hexa Mods</b>"));

    //Set sub title
    setText(env, subtitle, OBFUSCATE("<b><marquee><p style=\"font-size:30\">"
                                     "<p style=\"color:White;\">YouTube: Hexa Official</p>"));

    //Dialog Example
    //setDialog(ctx,env,OBFUSCATE("Title"),OBFUSCATE("Message Example"));

    //Toast Example
    MyToast(env,ctx,OBFUSCATE("Modded by Hexa Official"),ToastLength::LENGTH_LONG);

    initValid = true;
}
