LOCAL_PATH := $(call my-dir)

# -------------------------------------------------
# 1. Dobby Static Library
# -------------------------------------------------
include $(CLEAR_VARS)
LOCAL_MODULE            := libdobby
LOCAL_SRC_FILES         := Dobby/libraries/$(TARGET_ARCH_ABI)/libdobby.a
LOCAL_EXPORT_C_INCLUDES := $(LOCAL_PATH)/Dobby/
include $(PREBUILT_STATIC_LIBRARY)

# -------------------------------------------------
# 2. Main DaniMods Library
# -------------------------------------------------
include $(CLEAR_VARS)

# Library name — must match System.loadLibrary("HexaMods")
LOCAL_MODULE := HexaMods

# Required C++ standard and flags (optimized + safe)
LOCAL_CPPFLAGS := -std=c++17 -fpermissive -w -fexceptions -Wall \
                  -Wno-error=format-security -Wno-error=c++11-narrowing
LOCAL_CFLAGS   := -fvisibility=hidden -Wno-error=format-security
LOCAL_CPP_FEATURES += exceptions rtti

# Linker and libraries
LOCAL_LDFLAGS  += -Wl,--gc-sections
LOCAL_LDLIBS   := -llog -landroid -lEGL -lGLESv2
LOCAL_ARM_MODE := arm

# Make sure static libraries link fully
LOCAL_WHOLE_STATIC_LIBRARIES := libdobby

# Include directories
LOCAL_C_INCLUDES += $(LOCAL_PATH)

# -------------------------------------------------
# 3. Source Files (No removal)
# -------------------------------------------------
LOCAL_SRC_FILES := \
    Main.cpp \
    Sybo.cpp \
    Substrate/hde64.c \
    Substrate/SubstrateDebug.cpp \
    Substrate/SubstrateHook.cpp \
    Substrate/SubstratePosixMemory.cpp \
    Substrate/SymbolFinder.cpp \
    KittyMemory/KittyMemory.cpp \
    KittyMemory/MemoryPatch.cpp \
    KittyMemory/MemoryBackup.cpp \
    KittyMemory/KittyUtils.cpp \
    KittyMemory/KittyScanner.cpp \
    KittyMemory/KittyArm64.cpp \
    AutoHook/Il2Cpp.cpp \
    AutoHook/Tools.cpp \
    xdl/xdl.c \
    xdl/xdl_iterate.c \
    xdl/xdl_linker.c \
    xdl/xdl_lzma.c \
    xdl/xdl_util.c \
    And64InlineHook/And64InlineHook.cpp

include $(BUILD_SHARED_LIBRARY)
