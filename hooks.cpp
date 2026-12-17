#include "hooks.h"
#include "menu.h"
#include <windows.h>
#include <d3d11.h>
#include <dxgi.h>
#include <MinHook.h>
#include <imgui.h>
#include <imgui_impl_dx11.h>
#include <imgui_impl_win32.h>

using Present_t = HRESULT (STDMETHODCALLTYPE*)(IDXGISwapChain*, UINT, UINT);
using WndProc_t = LRESULT (CALLBACK*)(HWND, UINT, WPARAM, LPARAM);

static Present_t   o_present  = nullptr;
static WndProc_t   o_wndproc  = nullptr;
static ID3D11Device*        g_dev     = nullptr;
static ID3D11DeviceContext* g_ctx     = nullptr;
static ID3D11RenderTargetView* g_rtv  = nullptr;
static HWND                 g_wnd     = nullptr;
static bool                 g_init    = false;

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND,UINT,WPARAM,LPARAM);

static LRESULT CALLBACK hk_wndproc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (g_init && menu::visible()) {
        ImGui_ImplWin32_WndProcHandler(h, m, w, l);
        if (m == WM_KEYDOWN || m == WM_MOUSEMOVE || m == WM_LBUTTONDOWN ||
            m == WM_LBUTTONUP || m == WM_MOUSEWHEEL) return 0;
    }
    if (m == WM_KEYDOWN && w == VK_INSERT) { menu::toggle(); return 0; }
    return CallWindowProcW(o_wndproc, h, m, w, l);
}

static void init_imgui(IDXGISwapChain* sc) {
    if (FAILED(sc->GetDevice(__uuidof(ID3D11Device), (void**)&g_dev))) return;
    g_dev->GetImmediateContext(&g_ctx);
    DXGI_SWAP_CHAIN_DESC d{}; sc->GetDesc(&d); g_wnd = d.OutputWindow;

    ID3D11Texture2D* bb = nullptr;
    sc->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&bb);
    if (bb) { g_dev->CreateRenderTargetView(bb, nullptr, &g_rtv); bb->Release(); }

    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    auto& s = ImGui::GetStyle();
    s.WindowRounding = 8.f; s.FrameRounding = 6.f; s.GrabRounding = 6.f;
    s.Colors[ImGuiCol_WindowBg] = ImVec4(0.06f, 0.06f, 0.08f, 0.94f);
    s.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.75f, 0.10f, 0.18f, 1.f);
    s.Colors[ImGuiCol_Button] = ImVec4(0.18f, 0.18f, 0.22f, 1.f);
    s.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.75f, 0.10f, 0.18f, 1.f);
    s.Colors[ImGuiCol_ButtonActive]  = ImVec4(0.90f, 0.14f, 0.22f, 1.f);

    ImGui_ImplWin32_Init(g_wnd);
    ImGui_ImplDX11_Init(g_dev, g_ctx);

    o_wndproc = (WndProc_t)SetWindowLongPtrW(g_wnd, GWLP_WNDPROC, (LONG_PTR)hk_wndproc);
    g_init = true;
}

static HRESULT STDMETHODCALLTYPE hk_present(IDXGISwapChain* sc, UINT si, UINT fl) {
    if (!g_init) init_imgui(sc);
    if (g_init && g_rtv) {
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();
        menu::draw();
        ImGui::Render();
        g_ctx->OMSetRenderTargets(1, &g_rtv, nullptr);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    }
    return o_present(sc, si, fl);
}

static void* get_present_vtable_entry() {
    WNDCLASSEXA wc{ sizeof(wc) }; wc.lpfnWndProc = DefWindowProcA;
    wc.hInstance = GetModuleHandleA(nullptr); wc.lpszClassName = "dxdum";
    RegisterClassExA(&wc);
    HWND dw = CreateWindowA("dxdum","x", WS_OVERLAPPEDWINDOW, 0,0,16,16,
                            nullptr,nullptr,wc.hInstance,nullptr);
    DXGI_SWAP_CHAIN_DESC scd{};
    scd.BufferCount = 1; scd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    scd.OutputWindow = dw; scd.SampleDesc.Count = 1; scd.Windowed = TRUE;
    scd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
    ID3D11Device* dev = nullptr; ID3D11DeviceContext* ctx = nullptr;
    IDXGISwapChain* sc = nullptr; D3D_FEATURE_LEVEL fl;
    D3D_FEATURE_LEVEL lv = D3D_FEATURE_LEVEL_11_0;
    if (FAILED(D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE,
        nullptr, 0, &lv, 1, D3D11_SDK_VERSION, &scd, &sc, &dev, &fl, &ctx))) {
        DestroyWindow(dw); return nullptr;
    }
    void** vt = *reinterpret_cast<void***>(sc);
    void* present = vt[8];
    sc->Release(); ctx->Release(); dev->Release(); DestroyWindow(dw);
    UnregisterClassA("dxdum", wc.hInstance);
    return present;
}

bool install_present_hook() {
    if (MH_Initialize() != MH_OK && MH_Initialize() != MH_ERROR_ALREADY_INITIALIZED) return false;
    void* tgt = get_present_vtable_entry();
    if (!tgt) return false;
    if (MH_CreateHook(tgt, (LPVOID)hk_present, reinterpret_cast<LPVOID*>(&o_present)) != MH_OK) return false;
    return MH_EnableHook(tgt) == MH_OK;
}

void remove_present_hook() {
    MH_DisableHook(MH_ALL_HOOKS);
    MH_Uninitialize();
    if (g_wnd && o_wndproc) SetWindowLongPtrW(g_wnd, GWLP_WNDPROC, (LONG_PTR)o_wndproc);
    if (g_init) { ImGui_ImplDX11_Shutdown(); ImGui_ImplWin32_Shutdown(); ImGui::DestroyContext(); }
    if (g_rtv) g_rtv->Release();
    if (g_ctx) g_ctx->Release();
    if (g_dev) g_dev->Release();
    g_init = false;
}