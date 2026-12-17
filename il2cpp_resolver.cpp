#include "il2cpp_resolver.h"
#include <windows.h>
#include <cstdio>
#include <cstring>

namespace il2 {
    void* g_domain = nullptr;

    using fn_domain_get        = Il2CppDomain*(*)();
    using fn_thread_attach     = void(*)(Il2CppDomain*);
    using fn_domain_get_assemblies = Il2CppAssembly**(*)(const Il2CppDomain*, size_t*);
    using fn_assembly_get_image= const Il2CppImage*(*)(const Il2CppAssembly*);
    using fn_class_from_name   = Il2CppClass*(*)(const Il2CppImage*, const char*, const char*);
    using fn_class_get_method  = const MethodInfo*(*)(Il2CppClass*, const char*, int);
    using fn_runtime_invoke    = Il2CppObject*(*)(const MethodInfo*, void*, void**, void**);
    using fn_string_new        = Il2CppString*(*)(const char*);
    using fn_class_get_field_from_name = void*(*)(Il2CppClass*, const char*);

    static fn_domain_get        p_domain_get;
    static fn_thread_attach     p_thread_attach;
    static fn_domain_get_assemblies p_domain_get_assemblies;
    static fn_assembly_get_image p_assembly_get_image;
    static fn_class_from_name   p_class_from_name;
    static fn_class_get_method  p_class_get_method;
    static fn_runtime_invoke    p_runtime_invoke;
    static fn_string_new        p_string_new;
    static fn_class_get_field_from_name p_class_get_field_from_name;

    template<class T> static T R(HMODULE m, const char* n) {
        return reinterpret_cast<T>(GetProcAddress(m, n));
    }

    bool init() {
        HMODULE m = nullptr;
        for (int i = 0; i < 120 && !m; ++i) { m = GetModuleHandleA("GameAssembly.dll"); if (!m) Sleep(500); }
        if (!m) return false;

        p_domain_get                 = R<fn_domain_get>(m, "il2cpp_domain_get");
        p_thread_attach              = R<fn_thread_attach>(m, "il2cpp_thread_attach");
        p_domain_get_assemblies      = R<fn_domain_get_assemblies>(m, "il2cpp_domain_get_assemblies");
        p_assembly_get_image         = R<fn_assembly_get_image>(m, "il2cpp_assembly_get_image");
        p_class_from_name            = R<fn_class_from_name>(m, "il2cpp_class_from_name");
        p_class_get_method           = R<fn_class_get_method>(m, "il2cpp_class_get_method_from_name");
        p_runtime_invoke             = R<fn_runtime_invoke>(m, "il2cpp_runtime_invoke");
        p_string_new                 = R<fn_string_new>(m, "il2cpp_string_new");
        p_class_get_field_from_name  = R<fn_class_get_field_from_name>(m, "il2cpp_class_get_field_from_name");

        if (!p_domain_get || !p_runtime_invoke) return false;

        for (int i = 0; i < 120 && !g_domain; ++i) {
            g_domain = p_domain_get();
            if (!g_domain) Sleep(500);
        }
        if (!g_domain) return false;
        p_thread_attach(g_domain);
        return true;
    }

    Il2CppDomain* domain_get() { return g_domain; }
    void thread_attach(Il2CppDomain* d) { p_thread_attach(d); }

    Il2CppClass* class_from_name(const char* assembly, const char* nspace, const char* name) {
        size_t n = 0;
        auto** list = p_domain_get_assemblies(static_cast<Il2CppDomain*>(g_domain), &n);
        for (size_t i = 0; i < n; ++i) {
            const Il2CppImage* img = p_assembly_get_image(list[i]);
            if (!img) continue;
            auto name_fn = (const char*(*)(const Il2CppImage*))
                GetProcAddress(GetModuleHandleA("GameAssembly.dll"), "il2cpp_image_get_name");
            const char* iname = name_fn ? name_fn(img) : nullptr;
            if (assembly && iname && strstr(iname, assembly) == nullptr) continue;
            Il2CppClass* k = p_class_from_name(img, nspace ? nspace : "", name);
            if (k) return k;
        }
        return nullptr;
    }

    const MethodInfo* method_get(Il2CppClass* k, const char* name, int argc) {
        return k ? p_class_get_method(k, name, argc) : nullptr;
    }

    void* field_get(Il2CppClass* k, const char* name) {
        return (k && p_class_get_field_from_name) ? p_class_get_field_from_name(k, name) : nullptr;
    }

    Il2CppObject* invoke(const MethodInfo* m, void* obj, void** args) {
        if (!m) return nullptr;
        void* exc = nullptr;
        return p_runtime_invoke(m, obj, args, &exc);
    }

    Il2CppString* string_new(const char* s) { return p_string_new(s); }
}