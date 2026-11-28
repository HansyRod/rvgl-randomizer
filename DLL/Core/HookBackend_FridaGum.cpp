#include "HookBackend.h"

#if defined(__linux__)

#include "frida-gum.h"

namespace HookBackend {
namespace {

GumInterceptor* g_interceptor = nullptr;

const char* StatusString(GumReplaceReturn status) {
    switch (status) {
        case GUM_REPLACE_INVALID_INSTRUCTION: return "invalid instruction at hook target";
        case GUM_REPLACE_WRONG_SIGNATURE: return "function prologue cannot be relocated";
        case GUM_REPLACE_ALREADY_REPLACED: return "function already hooked";
        case GUM_REPLACE_POLICY_VIOLATION: return "process policy prevents hooking";
        case GUM_REPLACE_WRONG_TYPE: return "incompatible existing hook";
        default: return "Frida Gum could not install the hook";
    }
}

} // anonymous namespace

bool Initialize() {
    if (g_interceptor != nullptr) {
        return true;
    }

    gum_init_embedded();
    g_interceptor = gum_interceptor_obtain();
    if (g_interceptor == nullptr) {
        gum_deinit_embedded();
        return false;
    }
    return true;
}

bool CreateHook(void* target, void* detour, void** original, const char** error) {
    // The standard interceptor can use a nearby trampoline for short RVGL prologues.
    const auto status = gum_interceptor_replace(g_interceptor, target, detour, original, nullptr);
    if (status == GUM_REPLACE_OK) {
        return true;
    }
    if (error != nullptr) {
        *error = StatusString(status);
    }
    return false;
}

bool EnableHook(void*, const char**) {
    // Gum installs the replacement immediately on a successful CreateHook.
    return true;
}

bool DisableHook(void* target, const char**) {
    gum_interceptor_revert(g_interceptor, target);
    return true;
}

void Uninitialize() {
    if (g_interceptor != nullptr) {
        g_object_unref(g_interceptor);
        g_interceptor = nullptr;
        gum_deinit_embedded();
    }
}

} // namespace HookBackend

#endif
