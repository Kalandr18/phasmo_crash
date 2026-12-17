#pragma once
#include <cstdint>
#include <string>

namespace il2 {
    using Il2CppDomain       = void;
    using Il2CppAssembly     = void;
    using Il2CppImage        = void;
    using Il2CppClass        = void;
    using Il2CppObject       = void;
    using Il2CppString       = void;
    using Il2CppArray        = void;
    using MethodInfo         = void;

    bool init();
    Il2CppDomain*  domain_get();
    void           thread_attach(Il2CppDomain* d);
    Il2CppClass*   class_from_name(const char* assembly, const char* nspace, const char* name);
    const MethodInfo* method_get(Il2CppClass* k, const char* name, int argc);
    void*          field_get(Il2CppClass* k, const char* name);
    Il2CppObject*  invoke(const MethodInfo* m, void* obj, void** args);
    Il2CppString*  string_new(const char* s);

    extern void* g_domain;
}