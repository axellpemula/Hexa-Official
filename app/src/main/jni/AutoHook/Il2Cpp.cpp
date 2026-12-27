#include <android/log.h>
#include <unistd.h>

#include <algorithm>
#include <cstdarg>
#include <cstdint>
#include <cwchar>
#include <cstring>
#include <map>
#include <mutex>
#include <string>
#include <vector>

#include "AutoHook/Il2Cpp.h"
#include "xdl/xdl.h"

namespace {

const char *kLogTag = "HexaSybo";

void *g_il2cppHandle = nullptr;
bool g_attached = false;

const Il2CppImage *(*il2cpp_assembly_get_image)(const Il2CppAssembly *) = nullptr;
Il2CppDomain *(*il2cpp_domain_get)() = nullptr;
const Il2CppAssembly **(*il2cpp_domain_get_assemblies)(const Il2CppDomain *, size_t *) = nullptr;
const char *(*il2cpp_image_get_name)(const Il2CppImage *) = nullptr;
Il2CppClass *(*il2cpp_class_from_name)(const Il2CppImage *, const char *, const char *) = nullptr;
Il2CppClass *(*il2cpp_class_from_type)(const Il2CppType *) = nullptr;
Il2CppClass *(*il2cpp_class_get_parent)(const Il2CppClass *) = nullptr;
Il2CppClass *(*il2cpp_object_get_class)(Il2CppObject *) = nullptr;
const char *(*il2cpp_class_get_name)(const Il2CppClass *) = nullptr;
const char *(*il2cpp_class_get_namespace)(const Il2CppClass *) = nullptr;
const Il2CppType *(*il2cpp_class_get_type)(Il2CppClass *) = nullptr;
bool (*il2cpp_class_is_valuetype)(const Il2CppClass *) = nullptr;
void *(*il2cpp_class_get_static_field_data)(const Il2CppClass *) = nullptr;
FieldInfo *(*il2cpp_class_get_field_from_name)(Il2CppClass *, const char *) = nullptr;
const MethodInfo *(*il2cpp_class_get_methods)(Il2CppClass *, void **iter) = nullptr;
const char *(*il2cpp_method_get_name)(const MethodInfo *) = nullptr;
uint32_t (*il2cpp_method_get_param_count)(const MethodInfo *) = nullptr;
const ParameterInfo *(*il2cpp_method_get_param)(const MethodInfo *, uint32_t) = nullptr;
const Il2CppType *(*il2cpp_method_get_return_type)(const MethodInfo *) = nullptr;
const MethodInfo *(*il2cpp_method_make_generic)(const MethodInfo *, const Il2CppType *const *, int32_t) = nullptr;
const MethodInfo *(*il2cpp_object_get_virtual_method)(Il2CppObject *, const MethodInfo *) = nullptr;
size_t (*il2cpp_field_get_offset)(FieldInfo *) = nullptr;
void (*il2cpp_field_get_value)(Il2CppObject *, FieldInfo *, void *) = nullptr;
void (*il2cpp_field_set_value)(Il2CppObject *, FieldInfo *, const void *) = nullptr;
void (*il2cpp_field_static_get_value)(FieldInfo *, void *) = nullptr;
void (*il2cpp_field_static_set_value)(FieldInfo *, const void *) = nullptr;
Il2CppArray *(*il2cpp_array_new)(Il2CppClass *, uint32_t) = nullptr;
Il2CppObject *(*il2cpp_object_new)(const Il2CppClass *) = nullptr;
void *(*il2cpp_object_unbox)(Il2CppObject *) = nullptr;
Il2CppObject *(*il2cpp_runtime_invoke)(const MethodInfo *, void *, void **, Il2CppException **) = nullptr;
Il2CppString *(*il2cpp_string_new)(const char *) = nullptr;
Il2CppString *(*il2cpp_string_new_utf16)(const Il2CppChar *, int32_t) = nullptr;
int32_t (*il2cpp_string_length)(Il2CppString *) = nullptr;
Il2CppChar *(*il2cpp_string_chars)(Il2CppString *) = nullptr;
Il2CppThread *(*il2cpp_thread_current)() = nullptr;
Il2CppThread *(*il2cpp_thread_attach)(Il2CppDomain *) = nullptr;
void (*il2cpp_format_exception)(const Il2CppException *, char *, int) = nullptr;

std::mutex g_classCacheMutex;
std::map<std::string, Il2CppClass *> g_classCache;

void LogError(const char *format, ...) {
    va_list args;
    va_start(args, format);
    __android_log_vprint(ANDROID_LOG_ERROR, kLogTag, format, args);
    va_end(args);
}

void LogInfo(const char *format, ...) {
    va_list args;
    va_start(args, format);
    __android_log_vprint(ANDROID_LOG_INFO, kLogTag, format, args);
    va_end(args);
}

std::string NormalizeTypeName(const char *name) {
    if (!name) return std::string();
    std::string result(name);
    std::replace(result.begin(), result.end(), '+', '.');
    return result;
}

std::string ShortTypeName(const std::string &name) {
    const size_t dot = name.rfind('.');
    return dot == std::string::npos ? name : name.substr(dot + 1);
}

std::string TypeName(const Il2CppType *type) {
    if (!type || !il2cpp_class_from_type || !il2cpp_class_get_name) return std::string();
    Il2CppClass *klass = il2cpp_class_from_type(type);
    if (!klass) return std::string();
    const char *name = il2cpp_class_get_name(klass);
    if (!name) return std::string();
    const char *namespaze = il2cpp_class_get_namespace ? il2cpp_class_get_namespace(klass) : nullptr;
    if (!namespaze || !*namespaze) return NormalizeTypeName(name);
    return NormalizeTypeName(namespaze) + "." + NormalizeTypeName(name);
}

bool TypeMatches(const Il2CppType *type, const char *expected) {
    if (!expected) return false;
    const std::string actual = TypeName(type);
    const std::string wanted = NormalizeTypeName(expected);
    if (actual.empty() || wanted.empty()) return false;
    if (actual == wanted) return true;
    // A short expected name is useful for System types, but a fully qualified
    // expected name must never be matched by a substring or a same-named type
    // from another namespace.
    return wanted.find('.') == std::string::npos && ShortTypeName(actual) == wanted;
}

Il2CppClass *ParentClass(Il2CppClass *klass) {
    if (!klass) return nullptr;
    return il2cpp_class_get_parent ? il2cpp_class_get_parent(klass) : klass->parent;
}

uint32_t MethodParameterCount(const MethodInfo *method) {
    if (!method) return 0;
    return il2cpp_method_get_param_count ? il2cpp_method_get_param_count(method)
                                         : method->parameters_count;
}

const Il2CppType *MethodReturnType(const MethodInfo *method) {
    if (!method) return nullptr;
    return il2cpp_method_get_return_type ? il2cpp_method_get_return_type(method)
                                         : method->return_type;
}

const ParameterInfo *MethodParameter(const MethodInfo *method, uint32_t index) {
    if (!method) return nullptr;
    if (il2cpp_method_get_param) return il2cpp_method_get_param(method, index);
    return index < MethodParameterCount(method) && method->parameters
                   ? method->parameters + index : nullptr;
}

const MethodInfo *FindMethodOnClass(Il2CppClass *klass, const char *name, int argsCount,
                                    const char *const *argTypes) {
    if (!klass || !name || !il2cpp_class_get_methods || !il2cpp_method_get_name) return nullptr;
    for (Il2CppClass *current = klass; current; current = ParentClass(current)) {
        void *iter = nullptr;
        while (const MethodInfo *method = il2cpp_class_get_methods(current, &iter)) {
            const char *methodName = il2cpp_method_get_name(method);
            if (!methodName || std::strcmp(methodName, name) != 0) continue;
            const uint32_t count = MethodParameterCount(method);
            if (argsCount >= 0 && count != static_cast<uint32_t>(argsCount)) continue;
            if (argTypes) {
                if (count != static_cast<uint32_t>(argsCount)) continue;
                bool matches = true;
                for (uint32_t i = 0; i < count; ++i) {
                    const ParameterInfo *parameter = MethodParameter(method, i);
                    if (!parameter || !TypeMatches(parameter->parameter_type, argTypes[i])) {
                        matches = false;
                        break;
                    }
                }
                if (!matches) continue;
            }
            return method;
        }
        const Il2CppClass *parent = ParentClass(current);
        if (parent == current) break;
    }
    return nullptr;
}

const MethodInfo *FindMethod(const char *image, const char *namespaze, const char *clazz,
                             const char *name, int argsCount, const char *const *argTypes) {
    Il2CppClass *klass = static_cast<Il2CppClass *>(
            Il2CppGetClassType(image, namespaze, clazz));
    return FindMethodOnClass(klass, name, argsCount, argTypes);
}

FieldInfo *FindFieldOnClass(Il2CppClass *klass, const char *name) {
    if (!klass || !name || !il2cpp_class_get_field_from_name) return nullptr;
    for (Il2CppClass *current = klass; current; current = ParentClass(current)) {
        if (FieldInfo *field = il2cpp_class_get_field_from_name(current, name)) return field;
        const Il2CppClass *parent = ParentClass(current);
        if (parent == current) break;
    }
    return nullptr;
}

FieldInfo *GetField(const char *image, const char *namespaze, const char *clazz, const char *name) {
    Il2CppClass *klass = static_cast<Il2CppClass *>(
            Il2CppGetClassType(image, namespaze, clazz));
    return FindFieldOnClass(klass, name);
}

void EnsureThreadAttached() {
    if (!il2cpp_thread_attach || !il2cpp_domain_get) return;
    if (il2cpp_thread_current) {
        if (il2cpp_thread_current()) return;
    } else {
        // Some IL2CPP builds do not export thread_current.  Attach once per
        // native thread rather than repeatedly attaching on every invocation.
        thread_local bool attempted = false;
        if (attempted) return;
        attempted = true;
    }
    Il2CppDomain *domain = il2cpp_domain_get();
    if (domain) il2cpp_thread_attach(domain);
}

void LogManagedException(const Il2CppException *exception) {
    if (!exception) return;
    if (il2cpp_format_exception) {
        char message[512] = {0};
        il2cpp_format_exception(exception, message, static_cast<int>(sizeof(message)));
        if (message[0]) {
            LogError("IL2CPP managed exception: %s", message);
            return;
        }
    }
    LogError("IL2CPP managed exception was raised");
}

void AppendUtf8(std::string &output, uint32_t codePoint) {
    if (codePoint > 0x10FFFF || (codePoint >= 0xD800 && codePoint <= 0xDFFF)) {
        codePoint = static_cast<uint32_t>('?');
    }
    if (codePoint <= 0x7F) {
        output.push_back(static_cast<char>(codePoint));
    } else if (codePoint <= 0x7FF) {
        output.push_back(static_cast<char>(0xC0 | (codePoint >> 6)));
        output.push_back(static_cast<char>(0x80 | (codePoint & 0x3F)));
    } else if (codePoint <= 0xFFFF) {
        output.push_back(static_cast<char>(0xE0 | (codePoint >> 12)));
        output.push_back(static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F)));
        output.push_back(static_cast<char>(0x80 | (codePoint & 0x3F)));
    } else {
        output.push_back(static_cast<char>(0xF0 | (codePoint >> 18)));
        output.push_back(static_cast<char>(0x80 | ((codePoint >> 12) & 0x3F)));
        output.push_back(static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F)));
        output.push_back(static_cast<char>(0x80 | (codePoint & 0x3F)));
    }
}

std::string Utf16ToUtf8(const Il2CppChar *source, size_t length) {
    std::string output;
    if (!source) return output;
    output.reserve(length);
    for (size_t i = 0; i < length; ++i) {
        uint32_t codePoint = source[i];
        if (codePoint >= 0xD800 && codePoint <= 0xDBFF && i + 1 < length &&
            source[i + 1] >= 0xDC00 && source[i + 1] <= 0xDFFF) {
            codePoint = 0x10000 + ((codePoint - 0xD800) << 10) + (source[++i] - 0xDC00);
        } else if (codePoint >= 0xD800 && codePoint <= 0xDFFF) {
            codePoint = static_cast<uint32_t>('?');
        }
        AppendUtf8(output, codePoint);
    }
    return output;
}

std::wstring Utf16ToWide(const Il2CppChar *source, size_t length) {
    std::wstring output;
    if (!source) return output;
    for (size_t i = 0; i < length; ++i) {
        uint32_t codePoint = source[i];
        if (codePoint >= 0xD800 && codePoint <= 0xDBFF && i + 1 < length &&
            source[i + 1] >= 0xDC00 && source[i + 1] <= 0xDFFF) {
            codePoint = 0x10000 + ((codePoint - 0xD800) << 10) + (source[++i] - 0xDC00);
        } else if (codePoint >= 0xD800 && codePoint <= 0xDFFF) {
            codePoint = static_cast<uint32_t>('?');
        }
        if (sizeof(wchar_t) == 2 && codePoint > 0xFFFF) {
            codePoint -= 0x10000;
            output.push_back(static_cast<wchar_t>(0xD800 + (codePoint >> 10)));
            output.push_back(static_cast<wchar_t>(0xDC00 + (codePoint & 0x3FF)));
        } else {
            output.push_back(static_cast<wchar_t>(codePoint));
        }
    }
    return output;
}

std::vector<Il2CppChar> WideToUtf16(const wchar_t *source, size_t length) {
    std::vector<Il2CppChar> output;
    if (!source) return output;
    output.reserve(length);
    for (size_t i = 0; i < length; ++i) {
        uint32_t codePoint = static_cast<uint32_t>(source[i]);
        if (sizeof(wchar_t) == 2) {
            output.push_back(static_cast<Il2CppChar>(codePoint & 0xFFFF));
            continue;
        }
        if (codePoint > 0xFFFF) {
            if (codePoint > 0x10FFFF) codePoint = static_cast<uint32_t>('?');
            codePoint -= 0x10000;
            output.push_back(static_cast<Il2CppChar>(0xD800 + (codePoint >> 10)));
            output.push_back(static_cast<Il2CppChar>(0xDC00 + (codePoint & 0x3FF)));
        } else {
            output.push_back(static_cast<Il2CppChar>(codePoint));
        }
    }
    return output;
}

void *InvokeGenericInternal(const char *image, const char *namespaze, const char *clazz,
                            const char *name, int argsCount, void *instance,
                            const char *typeImage, const char *typeNamespaze,
                            const char *typeClazz, void **params, bool *success) {
    if (success) *success = false;
    if (!il2cpp_method_make_generic || !il2cpp_class_get_type || !il2cpp_runtime_invoke) {
        LogError("IL2CPP generic invocation exports are unavailable");
        return nullptr;
    }
    // WithParams does not carry a separate count in its public API.  Look up
    // the generic definition by name when arguments are present, then use its
    // metadata count; never invoke a one-argument generic method with a null
    // parameter array merely because the wrapper defaulted argsCount to zero.
    const int lookupCount = (argsCount == 0 && params) ? -1 : argsCount;
    const MethodInfo *definition = FindMethod(image, namespaze, clazz, name, lookupCount, nullptr);
    if (definition && params && argsCount == 0) {
        argsCount = il2cpp_method_get_param_count
                            ? il2cpp_method_get_param_count(definition)
                            : definition->parameters_count;
    }
    Il2CppClass *typeClass = static_cast<Il2CppClass *>(
            Il2CppGetClassType(typeImage, typeNamespaze, typeClazz));
    if (!definition || !typeClass) return nullptr;
    const Il2CppType *type = il2cpp_class_get_type(typeClass);
    if (!type) return nullptr;
    const Il2CppType *arguments[] = {type};
    const MethodInfo *generic = il2cpp_method_make_generic(definition, arguments, 1);
    if (!generic) {
        LogError("Could not instantiate %s<%s>", name, typeClazz);
        return nullptr;
    }
    return Il2CppInvoke(generic, instance, params, success);
}

} // namespace

const char *Il2CppString::CString() {
    thread_local std::string value;
    if (!this) return "";
    const int32_t length = il2cpp_string_length ? il2cpp_string_length(this) : this->length;
    const Il2CppChar *chars = il2cpp_string_chars ? il2cpp_string_chars(this) : this->chars;
    value = Utf16ToUtf8(chars, length > 0 ? static_cast<size_t>(length) : 0);
    return value.c_str();
}

const wchar_t *Il2CppString::WCString() {
    thread_local std::wstring value;
    if (!this) return L"";
    const int32_t length = il2cpp_string_length ? il2cpp_string_length(this) : this->length;
    const Il2CppChar *chars = il2cpp_string_chars ? il2cpp_string_chars(this) : this->chars;
    value = Utf16ToWide(chars, length > 0 ? static_cast<size_t>(length) : 0);
    return value.c_str();
}

Il2CppString *Il2CppString::Create(const char *s) {
    return s && il2cpp_string_new ? il2cpp_string_new(s) : nullptr;
}

Il2CppString *Il2CppString::Create(const wchar_t *s, int len) {
    if (!s || !il2cpp_string_new_utf16) return nullptr;
    const size_t length = len < 0 ? std::wcslen(s) : static_cast<size_t>(len);
    std::vector<Il2CppChar> value = WideToUtf16(s, length);
    return il2cpp_string_new_utf16(value.data(), static_cast<int32_t>(value.size()));
}

void *Il2CppGetImageByName(const char *image) {
    if (!image || !il2cpp_domain_get || !il2cpp_domain_get_assemblies ||
        !il2cpp_assembly_get_image || !il2cpp_image_get_name) return nullptr;
    Il2CppDomain *domain = il2cpp_domain_get();
    if (!domain) return nullptr;
    size_t size = 0;
    // This export returns a pointer array and writes its element count to
    // size; it is not an Il2CppArray.
    const Il2CppAssembly **assemblies = il2cpp_domain_get_assemblies(domain, &size);
    if (!assemblies) return nullptr;
    for (size_t i = 0; i < size; ++i) {
        const Il2CppImage *img = il2cpp_assembly_get_image(assemblies[i]);
        const char *imgName = img ? il2cpp_image_get_name(img) : nullptr;
        if (imgName && std::strcmp(imgName, image) == 0) return const_cast<Il2CppImage *>(img);
    }
    return nullptr;
}

void *Il2CppGetClassType(const char *image, const char *namespaze, const char *clazz) {
    if (!image || !clazz || !il2cpp_class_from_name) return nullptr;
    const std::string key = std::string(image) + "|" + (namespaze ? namespaze : "") + "|" + clazz;
    {
        std::lock_guard<std::mutex> lock(g_classCacheMutex);
        auto found = g_classCache.find(key);
        if (found != g_classCache.end()) return found->second;
    }
    void *img = Il2CppGetImageByName(image);
    if (!img) {
        LogError("Can't find image %s", image);
        return nullptr;
    }
    Il2CppClass *klass = il2cpp_class_from_name(static_cast<const Il2CppImage *>(img),
                                                namespaze ? namespaze : "", clazz);
    if (!klass) {
        LogError("Can't find class %s in %s", clazz, image);
        return nullptr;
    }
    std::lock_guard<std::mutex> lock(g_classCacheMutex);
    g_classCache[key] = klass;
    return klass;
}

void *Il2CppCreateClassInstance(const char *image, const char *namespaze, const char *clazz) {
    if (!il2cpp_object_new) return nullptr;
    Il2CppClass *klass = static_cast<Il2CppClass *>(
            Il2CppGetClassType(image, namespaze, clazz));
    return klass ? il2cpp_object_new(klass) : nullptr;
}

void *Il2CppCreateArray(const char *image, const char *namespaze, const char *clazz, size_t length) {
    if (!il2cpp_array_new || length > UINT32_MAX) return nullptr;
    Il2CppClass *klass = static_cast<Il2CppClass *>(
            Il2CppGetClassType(image, namespaze, clazz));
    return klass ? il2cpp_array_new(klass, static_cast<uint32_t>(length)) : nullptr;
}

void *Il2CppGetObjectClass(void *object) {
    if (!object || !il2cpp_object_get_class) return nullptr;
    return il2cpp_object_get_class(static_cast<Il2CppObject *>(object));
}

const char *Il2CppGetObjectClassName(void *object) {
    Il2CppClass *klass = static_cast<Il2CppClass *>(Il2CppGetObjectClass(object));
    if (!klass || !il2cpp_class_get_name) return nullptr;
    return il2cpp_class_get_name(klass);
}

void *Il2CppInvokeObjectMethod(void *object, const char *name, int argsCount,
                               void **params, bool *success,
                               const char *const *argTypes) {
    if (success) *success = false;
    Il2CppClass *objectClass = static_cast<Il2CppClass *>(Il2CppGetObjectClass(object));
    if (!objectClass || !name) return nullptr;
    const MethodInfo *method = FindMethodOnClass(objectClass, name, argsCount, argTypes);
    if (!method) {
        LogError("Can't find runtime method %s (%d arguments)", name, argsCount);
        return nullptr;
    }
    return Il2CppInvoke(method, object, params, success);
}

bool Il2CppIsReady() {
    return g_attached && il2cpp_domain_get && il2cpp_domain_get_assemblies &&
           il2cpp_class_from_name && il2cpp_class_get_methods &&
           il2cpp_method_get_name && il2cpp_runtime_invoke;
}

bool Il2CppGetInstanceField(const char *image, const char *namespaze, const char *clazz,
                            const char *name, void *instance, void *output) {
    if (!instance || !output || !il2cpp_field_get_value) return false;
    FieldInfo *field = GetField(image, namespaze, clazz, name);
    if (!field) {
        LogError("Can't find field %s in %s", name, clazz);
        return false;
    }
    il2cpp_field_get_value(static_cast<Il2CppObject *>(instance), field, output);
    return true;
}

bool Il2CppSetInstanceField(const char *image, const char *namespaze, const char *clazz,
                            const char *name, void *instance, const void *value) {
    if (!instance || !value || !il2cpp_field_set_value) return false;
    FieldInfo *field = GetField(image, namespaze, clazz, name);
    if (!field) {
        LogError("Can't find field %s in %s", name, clazz);
        return false;
    }
    il2cpp_field_set_value(static_cast<Il2CppObject *>(instance), field, value);
    return true;
}

bool Il2CppGetStaticFieldValue(const char *image, const char *namespaze, const char *clazz,
                               const char *name, void *output) {
    if (!output || !il2cpp_field_static_get_value) return false;
    FieldInfo *field = GetField(image, namespaze, clazz, name);
    if (!field) {
        LogError("Can't find field %s in %s", name, clazz);
        return false;
    }
    il2cpp_field_static_get_value(field, output);
    return true;
}

bool Il2CppSetStaticFieldValue(const char *image, const char *namespaze, const char *clazz,
                               const char *name, const void *value) {
    if (!value || !il2cpp_field_static_set_value) return false;
    FieldInfo *field = GetField(image, namespaze, clazz, name);
    if (!field) {
        LogError("Can't find field %s in %s", name, clazz);
        return false;
    }
    il2cpp_field_static_set_value(field, value);
    return true;
}

size_t Il2CppGetFieldOffset(const char *image, const char *namespaze, const char *clazz,
                            const char *name) {
    if (!il2cpp_field_get_offset) return static_cast<size_t>(-1);
    FieldInfo *field = GetField(image, namespaze, clazz, name);
    return field ? il2cpp_field_get_offset(field) : static_cast<size_t>(-1);
}

size_t Il2CppGetStaticFieldOffset(const char *image, const char *namespaze, const char *clazz,
                                  const char *name) {
    if (!il2cpp_class_get_static_field_data) return static_cast<size_t>(-1);
    Il2CppClass *klass = static_cast<Il2CppClass *>(
            Il2CppGetClassType(image, namespaze, clazz));
    FieldInfo *field = FindFieldOnClass(klass, name);
    void *data = klass ? il2cpp_class_get_static_field_data(klass) : nullptr;
    if (!field || !data) return static_cast<size_t>(-1);
    return reinterpret_cast<uintptr_t>(data) + field->offset;
}

void *Il2CppGetMethodInfo(const char *image, const char *namespaze, const char *clazz,
                          const char *name, int argsCount, const char *const *argTypes) {
    const MethodInfo *method = FindMethod(image, namespaze, clazz, name, argsCount, argTypes);
    if (!method) LogError("Can't find method %s in %s::%s", name, clazz, image);
    return const_cast<MethodInfo *>(method);
}

void *Il2CppGetMethodOffset(const char *image, const char *namespaze, const char *clazz,
                            const char *name, int argsCount) {
    const MethodInfo *method = static_cast<const MethodInfo *>(
            Il2CppGetMethodInfo(image, namespaze, clazz, name, argsCount, nullptr));
    return method && method->methodPointer ? reinterpret_cast<void *>(method->methodPointer) : nullptr;
}

void *Il2CppGetMethodOffset(const char *image, const char *namespaze, const char *clazz,
                            const char *name, char **args, int argsCount) {
    const MethodInfo *method = FindMethod(image, namespaze, clazz, name, argsCount,
                                          reinterpret_cast<const char *const *>(args));
    return method && method->methodPointer ? reinterpret_cast<void *>(method->methodPointer) : nullptr;
}

void *Il2CppGetMethodOffsetTyped(const char *image, const char *namespaze, const char *clazz,
                                 const char *name, const char *const *argTypes, int argsCount) {
    const MethodInfo *method = static_cast<const MethodInfo *>(
            Il2CppGetMethodInfo(image, namespaze, clazz, name, argsCount, argTypes));
    return method && method->methodPointer ? reinterpret_cast<void *>(method->methodPointer) : nullptr;
}

void *Il2CppInvoke(const void *method, void *instance, void **params, bool *success) {
    if (success) *success = false;
    if (!method || !il2cpp_runtime_invoke) return nullptr;
    EnsureThreadAttached();
    const MethodInfo *methodInfo = static_cast<const MethodInfo *>(method);
    Il2CppException *exception = nullptr;
    Il2CppObject *raw = il2cpp_runtime_invoke(methodInfo, instance, params, &exception);
    if (exception) {
        LogManagedException(exception);
        return nullptr;
    }
    if (success) *success = true;

    // runtime_invoke boxes value-type returns.  Never return the boxed pointer
    // to callers: on a target without the required exports that would make a
    // bool/int/float/Vector3 read appear to succeed with invalid data.
    const Il2CppType *returnType = MethodReturnType(methodInfo);
    if (returnType) {
        const Il2CppTypeEnum kind = returnType->type;
        const bool valueType =
                kind == Il2CppTypeEnum::IL2CPP_TYPE_BOOLEAN || kind == Il2CppTypeEnum::IL2CPP_TYPE_CHAR ||
                kind == Il2CppTypeEnum::IL2CPP_TYPE_I1 || kind == Il2CppTypeEnum::IL2CPP_TYPE_U1 ||
                kind == Il2CppTypeEnum::IL2CPP_TYPE_I2 || kind == Il2CppTypeEnum::IL2CPP_TYPE_U2 ||
                kind == Il2CppTypeEnum::IL2CPP_TYPE_I4 || kind == Il2CppTypeEnum::IL2CPP_TYPE_U4 ||
                kind == Il2CppTypeEnum::IL2CPP_TYPE_I8 || kind == Il2CppTypeEnum::IL2CPP_TYPE_U8 ||
                kind == Il2CppTypeEnum::IL2CPP_TYPE_R4 || kind == Il2CppTypeEnum::IL2CPP_TYPE_R8 ||
                kind == Il2CppTypeEnum::IL2CPP_TYPE_VALUETYPE || kind == Il2CppTypeEnum::IL2CPP_TYPE_ENUM ||
                kind == Il2CppTypeEnum::IL2CPP_TYPE_I || kind == Il2CppTypeEnum::IL2CPP_TYPE_U;
        if (valueType) {
            if (!raw) {
                LogError("IL2CPP returned no value for a value-type method");
                if (success) *success = false;
                return nullptr;
            }
            if (!il2cpp_class_from_type || !il2cpp_class_is_valuetype || !il2cpp_object_unbox) {
                LogError("IL2CPP value-type unboxing exports are unavailable");
                if (success) *success = false;
                return nullptr;
            }
            Il2CppClass *returnClass = il2cpp_class_from_type(returnType);
            if (!returnClass || !il2cpp_class_is_valuetype(returnClass)) {
                LogError("IL2CPP could not identify the value-type return");
                if (success) *success = false;
                return nullptr;
            }
            void *unboxed = il2cpp_object_unbox(raw);
            if (!unboxed) {
                if (success) *success = false;
                return nullptr;
            }
            return unboxed;
        }
    }
    return raw;
}

void *Il2CppInvokeInterface(const char *image, const char *namespaze, const char *clazz,
                            const char *name, void *instance, void **params, bool *success) {
    if (success) *success = false;
    if (!instance) return nullptr;
    const MethodInfo *interfaceMethod = static_cast<const MethodInfo *>(
            Il2CppGetMethodInfo(image, namespaze, clazz, name, -1, nullptr));
    if (!interfaceMethod) return nullptr;
    if (!il2cpp_object_get_virtual_method) {
        LogError("IL2CPP virtual-method export is unavailable; interface call was not attempted");
        return nullptr;
    }
    const MethodInfo *selected = il2cpp_object_get_virtual_method(
            static_cast<Il2CppObject *>(instance), interfaceMethod);
    if (!selected) {
        LogError("IL2CPP could not resolve the runtime interface method %s", name);
        return nullptr;
    }
    return Il2CppInvoke(selected, instance, params, success);
}

void *Il2CppInvokeGeneric(const char *image, const char *namespaze, const char *clazz,
                          const char *name, void *instance,
                          const char *typeImage, const char *typeNamespaze, const char *typeClazz,
                          bool *success) {
    return InvokeGenericInternal(image, namespaze, clazz, name, 0, instance, typeImage,
                                 typeNamespaze, typeClazz, nullptr, success);
}

void *Il2CppInvokeGenericWithParams(const char *image, const char *namespaze, const char *clazz,
                                    const char *name, void *instance,
                                    const char *typeImage, const char *typeNamespaze,
                                    const char *typeClazz, void **params, bool *success) {
    return InvokeGenericInternal(image, namespaze, clazz, name, 0, instance, typeImage,
                                 typeNamespaze, typeClazz, params, success);
}

void *Il2CppInvokeGenericOut(const char *image, const char *namespaze, const char *clazz,
                             const char *name, void *instance,
                             const char *typeImage, const char *typeNamespaze,
                             const char *typeClazz, void **output, bool *success) {
    if (output) *output = nullptr;
    bool invocationSucceeded = false;
    void *storage = nullptr;
    void *params[] = {&storage};
    void *result = InvokeGenericInternal(image, namespaze, clazz, name, 1, instance, typeImage,
                                         typeNamespaze, typeClazz, params,
                                         success ? success : &invocationSucceeded);
    if (output && (success ? *success : invocationSucceeded)) *output = storage;
    return result;
}

bool Il2CppIsAssembliesLoaded() {
    if (!il2cpp_domain_get || !il2cpp_domain_get_assemblies) return false;
    Il2CppDomain *domain = il2cpp_domain_get();
    if (!domain) return false;
    size_t size = 0;
    const Il2CppAssembly **assemblies = il2cpp_domain_get_assemblies(domain, &size);
    return size != 0 && assemblies != nullptr;
}

void Il2CppAttach(const char *name) {
    if (g_attached) return;
    // Initialization owns the retry loop.  Keeping this function non-blocking
    // lets the background thread retry when the game loads libil2cpp late.
    void *handle = xdl_open(name, 0);
    if (!handle) {
        LogError("Unable to load %s (initialization will retry)", name);
        return;
    }
    g_il2cppHandle = handle;

#define HEXA_IL2CPP_SYMBOL(variable, type, symbol) \
    variable = reinterpret_cast<type>(xdl_sym(handle, symbol, nullptr))
    HEXA_IL2CPP_SYMBOL(il2cpp_assembly_get_image,
                       const Il2CppImage *(*)(const Il2CppAssembly *), "il2cpp_assembly_get_image");
    HEXA_IL2CPP_SYMBOL(il2cpp_domain_get, Il2CppDomain *(*)(), "il2cpp_domain_get");
    HEXA_IL2CPP_SYMBOL(il2cpp_domain_get_assemblies,
                       const Il2CppAssembly **(*)(const Il2CppDomain *, size_t *),
                       "il2cpp_domain_get_assemblies");
    HEXA_IL2CPP_SYMBOL(il2cpp_image_get_name, const char *(*)(const Il2CppImage *),
                       "il2cpp_image_get_name");
    HEXA_IL2CPP_SYMBOL(il2cpp_class_from_name,
                       Il2CppClass *(*)(const Il2CppImage *, const char *, const char *),
                       "il2cpp_class_from_name");
    HEXA_IL2CPP_SYMBOL(il2cpp_class_from_type, Il2CppClass *(*)(const Il2CppType *),
                       "il2cpp_class_from_type");
    HEXA_IL2CPP_SYMBOL(il2cpp_class_get_parent, Il2CppClass *(*)(const Il2CppClass *),
                       "il2cpp_class_get_parent");
    HEXA_IL2CPP_SYMBOL(il2cpp_object_get_class, Il2CppClass *(*)(Il2CppObject *),
                       "il2cpp_object_get_class");
    HEXA_IL2CPP_SYMBOL(il2cpp_class_get_name, const char *(*)(const Il2CppClass *),
                       "il2cpp_class_get_name");
    HEXA_IL2CPP_SYMBOL(il2cpp_class_get_namespace, const char *(*)(const Il2CppClass *),
                       "il2cpp_class_get_namespace");
    HEXA_IL2CPP_SYMBOL(il2cpp_class_get_type, const Il2CppType *(*)(Il2CppClass *),
                       "il2cpp_class_get_type");
    HEXA_IL2CPP_SYMBOL(il2cpp_class_is_valuetype, bool (*)(const Il2CppClass *),
                       "il2cpp_class_is_valuetype");
    HEXA_IL2CPP_SYMBOL(il2cpp_class_get_static_field_data, void *(*)(const Il2CppClass *),
                       "il2cpp_class_get_static_field_data");
    HEXA_IL2CPP_SYMBOL(il2cpp_class_get_field_from_name,
                       FieldInfo *(*)(Il2CppClass *, const char *), "il2cpp_class_get_field_from_name");
    HEXA_IL2CPP_SYMBOL(il2cpp_class_get_methods,
                       const MethodInfo *(*)(Il2CppClass *, void **), "il2cpp_class_get_methods");
    HEXA_IL2CPP_SYMBOL(il2cpp_method_get_name, const char *(*)(const MethodInfo *),
                       "il2cpp_method_get_name");
    HEXA_IL2CPP_SYMBOL(il2cpp_method_get_param_count, uint32_t (*)(const MethodInfo *),
                       "il2cpp_method_get_param_count");
    HEXA_IL2CPP_SYMBOL(il2cpp_method_get_param,
                       const ParameterInfo *(*)(const MethodInfo *, uint32_t),
                       "il2cpp_method_get_param");
    HEXA_IL2CPP_SYMBOL(il2cpp_method_get_return_type,
                       const Il2CppType *(*)(const MethodInfo *),
                       "il2cpp_method_get_return_type");
    HEXA_IL2CPP_SYMBOL(il2cpp_method_make_generic,
                       const MethodInfo *(*)(const MethodInfo *, const Il2CppType *const *, int32_t),
                       "il2cpp_method_make_generic");
    HEXA_IL2CPP_SYMBOL(il2cpp_object_get_virtual_method,
                       const MethodInfo *(*)(Il2CppObject *, const MethodInfo *),
                       "il2cpp_object_get_virtual_method");
    HEXA_IL2CPP_SYMBOL(il2cpp_field_get_offset, size_t (*)(FieldInfo *), "il2cpp_field_get_offset");
    HEXA_IL2CPP_SYMBOL(il2cpp_field_get_value, void (*)(Il2CppObject *, FieldInfo *, void *),
                       "il2cpp_field_get_value");
    HEXA_IL2CPP_SYMBOL(il2cpp_field_set_value, void (*)(Il2CppObject *, FieldInfo *, const void *),
                       "il2cpp_field_set_value");
    HEXA_IL2CPP_SYMBOL(il2cpp_field_static_get_value, void (*)(FieldInfo *, void *),
                       "il2cpp_field_static_get_value");
    HEXA_IL2CPP_SYMBOL(il2cpp_field_static_set_value, void (*)(FieldInfo *, const void *),
                       "il2cpp_field_static_set_value");
    HEXA_IL2CPP_SYMBOL(il2cpp_array_new, Il2CppArray *(*)(Il2CppClass *, uint32_t),
                       "il2cpp_array_new");
    HEXA_IL2CPP_SYMBOL(il2cpp_object_new, Il2CppObject *(*)(const Il2CppClass *),
                       "il2cpp_object_new");
    HEXA_IL2CPP_SYMBOL(il2cpp_object_unbox, void *(*)(Il2CppObject *), "il2cpp_object_unbox");
    HEXA_IL2CPP_SYMBOL(il2cpp_runtime_invoke,
                       Il2CppObject *(*)(const MethodInfo *, void *, void **, Il2CppException **),
                       "il2cpp_runtime_invoke");
    HEXA_IL2CPP_SYMBOL(il2cpp_string_new, Il2CppString *(*)(const char *), "il2cpp_string_new");
    HEXA_IL2CPP_SYMBOL(il2cpp_string_new_utf16,
                       Il2CppString *(*)(const Il2CppChar *, int32_t), "il2cpp_string_new_utf16");
    HEXA_IL2CPP_SYMBOL(il2cpp_string_length, int32_t (*)(Il2CppString *), "il2cpp_string_length");
    HEXA_IL2CPP_SYMBOL(il2cpp_string_chars, Il2CppChar *(*)(Il2CppString *), "il2cpp_string_chars");
    HEXA_IL2CPP_SYMBOL(il2cpp_thread_current, Il2CppThread *(*)(), "il2cpp_thread_current");
    HEXA_IL2CPP_SYMBOL(il2cpp_thread_attach, Il2CppThread *(*)(Il2CppDomain *),
                       "il2cpp_thread_attach");
    HEXA_IL2CPP_SYMBOL(il2cpp_format_exception, void (*)(const Il2CppException *, char *, int),
                       "il2cpp_format_exception");
#undef HEXA_IL2CPP_SYMBOL

    if (!il2cpp_domain_get || !il2cpp_domain_get_assemblies || !il2cpp_class_from_name ||
        !il2cpp_class_get_methods || !il2cpp_method_get_name || !il2cpp_runtime_invoke) {
        LogError("Required IL2CPP exports are missing from %s", name);
        return;
    }
    g_attached = true;
    LogInfo("IL2CPP helpers attached");
}
