#pragma once

#include <stddef.h>
#include <stdint.h>

#include "AutoHook/Struct.h"

// IL2CPP runtime helpers.  MethodInfo, FieldInfo, Il2CppClass, Il2CppString,
// and the other managed layouts come from Struct.h; do not maintain a second
// copy of those layouts here.

void Il2CppAttach(const char *name = "libil2cpp.so");
bool Il2CppIsAssembliesLoaded();

void *Il2CppGetImageByName(const char *image);
void *Il2CppGetClassType(const char *image, const char *namespaze, const char *clazz);
void *Il2CppCreateClassInstance(const char *image, const char *namespaze, const char *clazz);
void *Il2CppCreateArray(const char *image, const char *namespaze, const char *clazz, size_t length);
// Returns metadata-owned class name storage; the pointer remains valid while
// the IL2CPP class is loaded.  Null means the object/class is unavailable.
const char *Il2CppGetObjectClassName(void *object);
void *Il2CppGetObjectClass(void *object);
// Resolves a method on the object's runtime class (including inherited
// methods), then invokes it with il2cpp_runtime_invoke.  Optional argument
// types disambiguate overloads with the same parameter count.
void *Il2CppInvokeObjectMethod(void *object, const char *name, int argsCount,
                               void **params = nullptr, bool *success = nullptr,
                               const char *const *argTypes = nullptr);
bool Il2CppIsReady();

// Instance field access uses FieldInfo and the runtime accessors.  This avoids
// baking dump offsets into feature code and also works for inherited fields
// when the declaring class is supplied by the caller.
bool Il2CppGetInstanceField(const char *image, const char *namespaze, const char *clazz,
                            const char *name, void *instance, void *output);
bool Il2CppSetInstanceField(const char *image, const char *namespaze, const char *clazz,
                            const char *name, void *instance, const void *value);

bool Il2CppGetStaticFieldValue(const char *image, const char *namespaze, const char *clazz,
                               const char *name, void *output);
bool Il2CppSetStaticFieldValue(const char *image, const char *namespaze, const char *clazz,
                               const char *name, const void *value);

size_t Il2CppGetFieldOffset(const char *image, const char *namespaze, const char *clazz,
                            const char *name);
// Kept for compatibility with the original helper.  The returned value is the
// runtime static-field address plus FieldInfo::offset, not a dump RVA.
size_t Il2CppGetStaticFieldOffset(const char *image, const char *namespaze, const char *clazz,
                                  const char *name);

void *Il2CppGetMethodInfo(const char *image, const char *namespaze, const char *clazz,
                          const char *name, int argsCount = 0,
                          const char *const *argTypes = nullptr);
void *Il2CppGetMethodOffset(const char *image, const char *namespaze, const char *clazz,
                            const char *name, int argsCount = 0);
void *Il2CppGetMethodOffset(const char *image, const char *namespaze, const char *clazz,
                            const char *name, char **args, int argsCount);
void *Il2CppGetMethodOffsetTyped(const char *image, const char *namespaze, const char *clazz,
                                 const char *name, const char *const *argTypes, int argsCount);

// params follows il2cpp_runtime_invoke: each entry points to the argument
// value (for a reference argument, the entry points to the object pointer).
// The return value is unboxed when the method returns a value type.  success
// is false for a missing method/export, an invocation error, or a managed
// exception; a null reference return can still have success == true.
void *Il2CppInvoke(const void *method, void *instance, void **params = nullptr,
                   bool *success = nullptr);
void *Il2CppInvokeInterface(const char *image, const char *namespaze, const char *clazz,
                            const char *name, void *instance, void **params = nullptr,
                            bool *success = nullptr);

// Instantiate a generic reference-type method and invoke it.  The WithParams
// form is for generic methods with arguments; GenericOut supports the dumped
// Resolve<T>(out T) / TryResolve<T>(out T) forms and writes the out value.
void *Il2CppInvokeGeneric(const char *image, const char *namespaze, const char *clazz,
                          const char *name, void *instance,
                          const char *typeImage, const char *typeNamespaze, const char *typeClazz,
                          bool *success = nullptr);
void *Il2CppInvokeGenericWithParams(const char *image, const char *namespaze, const char *clazz,
                                    const char *name, void *instance,
                                    const char *typeImage, const char *typeNamespaze,
                                    const char *typeClazz, void **params, bool *success = nullptr);
void *Il2CppInvokeGenericOut(const char *image, const char *namespaze, const char *clazz,
                             const char *name, void *instance,
                             const char *typeImage, const char *typeNamespaze,
                             const char *typeClazz, void **output, bool *success = nullptr);
