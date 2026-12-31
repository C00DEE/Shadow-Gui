#include <windows.h>
#include <d3d11.h>
#include <dxgi.h>

#include "../../external/MinHook/include/MinHook.h"
#include "../../src/Shadow.h"
#include "../../src/Platform_Win32.h"
#include "../../src/Platform_Win32_MinHook.h"
#include "../../src/Backend_DX11.h"
#include "../../src/Shadow_Demo.h"
#include "../../misc/fonts/CangErShuYuanTi_W03.h"

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

namespace DX11Hook {
    // 菜单开闭与快捷键配置
    constexpr int TOGGLE_MENU_KEY = VK_F1;
    constexpr float MENU_FADE_SPEED = 5.0f;
    constexpr float MIN_VISIBLE_ALPHA = 0.001f;
    constexpr int32_t FONT_SIZE_DEFAULT = 24;

    constexpr int TOGGLE_SECONDARY_MENU_KEY = VK_F2;
    bool g_ShowSecondaryMenu = true;
    float g_SecondaryAlpha = 0.0f;
    Shadow::GuiContext* g_PrimaryCtx = nullptr;
    Shadow::GuiContext* g_SecondaryCtx = nullptr;

    bool IsAnyContextAssigningHotkey() {
        return (g_PrimaryCtx && g_PrimaryCtx->AssigningHotkey != nullptr) ||
            (g_SecondaryCtx && g_SecondaryCtx->AssigningHotkey != nullptr);
    }

    bool IsAnyContextActiveInput() {
        return (g_PrimaryCtx && g_PrimaryCtx->ActiveInputId != 0) ||
            (g_SecondaryCtx && g_SecondaryCtx->ActiveInputId != 0);
    }

    bool IsAnyContextHotkeyRegistered(WPARAM wParam, LPARAM lParam) {
        Shadow::GuiContext* prev = Shadow::GetCurrentContext();
        bool registered = false;
        for (Shadow::GuiContext* ctx : { g_PrimaryCtx, g_SecondaryCtx }) {
            if (!ctx) continue;
            Shadow::SetCurrentContext(ctx);
            if (Shadow::Win32_IsHotkeyRegistered(wParam, lParam)) {
                registered = true;
                break;
            }
        }
        Shadow::SetCurrentContext(prev);
        return registered;
    }

    void DispatchWin32GlobalHotkeys(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
        Shadow::GuiContext* prev = Shadow::GetCurrentContext();
        for (Shadow::GuiContext* ctx : { g_PrimaryCtx, g_SecondaryCtx }) {
            if (!ctx) continue;
            Shadow::SetCurrentContext(ctx);
            Shadow::Win32_ProcessGlobalHotkeys(hwnd, uMsg, wParam, lParam);
        }
        Shadow::SetCurrentContext(prev);
    }

    LRESULT DispatchWin32Input(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
        Shadow::GuiContext* prev = Shadow::GetCurrentContext();
        LRESULT result = 0;
        for (Shadow::GuiContext* ctx : { g_PrimaryCtx, g_SecondaryCtx }) {
            if (!ctx) continue;
            Shadow::SetCurrentContext(ctx);
            if (Shadow::Win32_Input(hwnd, uMsg, wParam, lParam)) {
                result = TRUE;
            }
        }
        Shadow::SetCurrentContext(prev);
        return result;
    }

    void RenderSecondaryContextUI(Shadow::ShadowFont font) {
        static bool s_EnableOverlay = true;
        static float s_Opacity = 0.85f;
        static int s_PresetIndex = 0;
        static std::string s_LabelText = "Context #2";
        static const std::vector<std::string> s_Presets = { "Amethyst", "Balanced", "Minimal" };

        Shadow::PushFont(font);
        Shadow::PushTextPixelSnap();
        Shadow::SetNextWindowPos({ 660.f, 100.f }, Shadow::ShadowCond_Once);
        Shadow::SetNextWindowSize({ 340.f, 260.f }, Shadow::ShadowCond_Once);
        if (Shadow::Begin("Secondary Context (F2)##Ctx2")) {
            Shadow::Text("Independent DX11 Context");
            Shadow::TextColored({ 0.7f, 0.55f, 1.0f, 1.0f }, std::format("Context: 0x{:X}", reinterpret_cast<uintptr_t>(Shadow::GetCurrentContext())));
            Shadow::Separator();
            Shadow::Checkbox("Enable Feature", &s_EnableOverlay);
            Shadow::Slider("Intensity", &s_Opacity, 0.0f, 1.0f, 0.01f);
            Shadow::Combo("Preset", &s_PresetIndex, s_Presets);
            Shadow::InputText("Tag", s_LabelText);
        }
        Shadow::End();
        Shadow::PopTextPixelSnap();
        Shadow::PopFont();
    }

    bool g_ShowMenu = true;
    float g_CurrentAlpha = 0.0f;
    HWND g_Hwnd = nullptr;
    WNDPROC g_OriginalWndProc = nullptr;

    ID3D11Device* g_Device = nullptr;
    ID3D11DeviceContext* g_Context = nullptr;
    ID3D11RenderTargetView* g_RenderTargetView = nullptr;

    typedef HRESULT(__fastcall* tPresent)(IDXGISwapChain* pSwapChain, UINT SyncInterval, UINT Flags);
    tPresent oPresent = nullptr;

    typedef HRESULT(__fastcall* tResizeBuffers)(IDXGISwapChain* pSwapChain, UINT BufferCount, UINT Width, UINT Height, DXGI_FORMAT NewFormat, UINT SwapChainFlags);
    tResizeBuffers oResizeBuffers = nullptr;

    void CreateRenderTarget(IDXGISwapChain* pSwapChain) {
        if (!g_Device || !pSwapChain) return;
        ID3D11Texture2D* pBackBuffer = nullptr;
        if (SUCCEEDED(pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer)))) {
            g_Device->CreateRenderTargetView(pBackBuffer, nullptr, &g_RenderTargetView);
            pBackBuffer->Release();
        }
    }

    void CleanupRenderTarget() {
        if (g_RenderTargetView) {
            g_RenderTargetView->Release();
            g_RenderTargetView = nullptr;
        }
    }

    LRESULT APIENTRY WndProcHook(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
        auto CallOriginal = [&](HWND h, UINT m, WPARAM w, LPARAM l) -> LRESULT {
            WNDPROC orig = g_OriginalWndProc;
            return orig ? CallWindowProc(orig, h, m, w, l) : DefWindowProc(h, m, w, l);
            };

        DispatchWin32GlobalHotkeys(hwnd, uMsg, wParam, lParam);

        const bool assigningHotkey = IsAnyContextAssigningHotkey();

        if (uMsg == WM_KEYDOWN && wParam == TOGGLE_MENU_KEY && !assigningHotkey) {
            bool isFirstPress = ((HIWORD(lParam) & KF_REPEAT) == 0);
            if (isFirstPress) {
                g_ShowMenu = !g_ShowMenu;
            }
        }
        if (uMsg == WM_KEYDOWN && wParam == TOGGLE_SECONDARY_MENU_KEY && !assigningHotkey) {
            bool isFirstPress = ((HIWORD(lParam) & KF_REPEAT) == 0);
            if (isFirstPress) {
                g_ShowSecondaryMenu = !g_ShowSecondaryMenu;
            }
        }

        const bool anyVisible = (g_ShowMenu || g_CurrentAlpha > MIN_VISIBLE_ALPHA) ||
            (g_ShowSecondaryMenu || g_SecondaryAlpha > MIN_VISIBLE_ALPHA);

        if (anyVisible) {
            if (uMsg == WM_SETCURSOR) {
                Shadow::GuiContext* prev = Shadow::GetCurrentContext();
                bool handled = false;
                if (g_PrimaryCtx && (g_ShowMenu || g_CurrentAlpha > MIN_VISIBLE_ALPHA) &&
                    (g_PrimaryCtx->HoveredWindowId != 0 || !g_PrimaryCtx->ActivePopups.empty())) {
                    Shadow::SetCurrentContext(g_PrimaryCtx);
                    handled = Shadow::Win32_Input(hwnd, uMsg, wParam, lParam) != 0;
                }
                if (!handled && g_SecondaryCtx && (g_ShowSecondaryMenu || g_SecondaryAlpha > MIN_VISIBLE_ALPHA)) {
                    Shadow::SetCurrentContext(g_SecondaryCtx);
                    handled = Shadow::Win32_Input(hwnd, uMsg, wParam, lParam) != 0;
                }
                if (!handled && g_PrimaryCtx && (g_ShowMenu || g_CurrentAlpha > MIN_VISIBLE_ALPHA)) {
                    Shadow::SetCurrentContext(g_PrimaryCtx);
                    handled = Shadow::Win32_Input(hwnd, uMsg, wParam, lParam) != 0;
                }
                Shadow::SetCurrentContext(prev);
                if (handled) {
                    return TRUE;
                }
                Shadow::ScopedWin32CursorBypass cursorBypass;
                return CallOriginal(hwnd, uMsg, wParam, lParam);
            }

            if (uMsg == WM_NULL || uMsg == WM_SETFOCUS || uMsg == WM_KILLFOCUS || uMsg == WM_INPUTLANGCHANGE) {
                DispatchWin32Input(hwnd, uMsg, wParam, lParam);
                return CallOriginal(hwnd, uMsg, wParam, lParam);
            }

            if (Shadow::IsImeMessage(uMsg)) {
                DispatchWin32Input(hwnd, uMsg, wParam, lParam);
                if (IsAnyContextActiveInput()) {
                    return Shadow::Win32_DefWindowProc(hwnd, uMsg, wParam, lParam);
                }
                return CallOriginal(hwnd, uMsg, wParam, lParam);
            }

            if (uMsg == WM_KEYDOWN || uMsg == WM_KEYUP || uMsg == WM_SYSKEYDOWN || uMsg == WM_SYSKEYUP) {
                const int vk = static_cast<int>(wParam);

                if ((uMsg == WM_SYSKEYDOWN || uMsg == WM_SYSKEYUP) && vk == VK_F4 && (HIWORD(lParam) & KF_ALTDOWN) != 0) {
                    return CallOriginal(hwnd, uMsg, wParam, lParam);
                }
                if (vk == TOGGLE_MENU_KEY || vk == TOGGLE_SECONDARY_MENU_KEY) {
                    return CallOriginal(hwnd, uMsg, wParam, lParam);
                }
                if (!IsAnyContextActiveInput() && IsAnyContextHotkeyRegistered(wParam, lParam)) {
                    return CallOriginal(hwnd, uMsg, wParam, lParam);
                }

                DispatchWin32Input(hwnd, uMsg, wParam, lParam);

                if (!IsAnyContextActiveInput() && Shadow::IsKeyAllowed(vk)) {
                    return CallOriginal(hwnd, uMsg, wParam, lParam);
                }
                return 0;
            }

            if (uMsg == WM_CHAR || uMsg == WM_UNICHAR) {
                Shadow::GuiContext* prev = Shadow::GetCurrentContext();
                Shadow::GuiContext* target = (g_SecondaryCtx && g_SecondaryCtx->ActiveInputId != 0) ? g_SecondaryCtx : g_PrimaryCtx;
                LRESULT res = 0;
                if (target) {
                    Shadow::SetCurrentContext(target);
                    res = Shadow::Win32_Input(hwnd, uMsg, wParam, lParam);
                }
                Shadow::SetCurrentContext(prev);
                return res;
            }

            if (Shadow::IsMouseMessage(uMsg)) {
                DispatchWin32Input(hwnd, uMsg, wParam, lParam);

                if (!Shadow::IsMouseMsgAllowed(uMsg)) {
                    if (uMsg == WM_INPUT) {
                        return DefWindowProc(hwnd, uMsg, wParam, lParam);
                    }
                    return 0;
                }

                return CallOriginal(hwnd, uMsg, wParam, lParam);
            }

            return CallOriginal(hwnd, uMsg, wParam, lParam);
        }

        DispatchWin32Input(hwnd, uMsg, wParam, lParam);
        return CallOriginal(hwnd, uMsg, wParam, lParam);
    }

    HRESULT __fastcall hkPresent(IDXGISwapChain* pSwapChain, UINT SyncInterval, UINT Flags) {
        if (!g_Device) {
            if (FAILED(pSwapChain->GetDevice(IID_PPV_ARGS(&g_Device)))) {
                return oPresent(pSwapChain, SyncInterval, Flags);
            }
            g_Device->GetImmediateContext(&g_Context);

            DXGI_SWAP_CHAIN_DESC desc;
            pSwapChain->GetDesc(&desc);
            g_Hwnd = desc.OutputWindow;

            g_PrimaryCtx = Shadow::CreateContext();
            Shadow::SetCurrentContext(g_PrimaryCtx);

            Shadow::Win32_Init(g_Hwnd);
            Shadow::DX11_Init(g_Device, g_Context);
            CreateRenderTarget(pSwapChain);

            g_SecondaryCtx = Shadow::CreateContext(g_PrimaryCtx);
            Shadow::SetCurrentContext(g_SecondaryCtx);
            Shadow::StyleColorsAmethyst();
            Shadow::SetCurrentContext(g_PrimaryCtx);

            g_OriginalWndProc = reinterpret_cast<WNDPROC>(GetWindowLongPtr(g_Hwnd, GWLP_WNDPROC));
            if (WNDPROC prevProc = reinterpret_cast<WNDPROC>(SetWindowLongPtr(g_Hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(WndProcHook)))) {
                g_OriginalWndProc = prevProc;
            }
        }

        if (!g_RenderTargetView) {
            CreateRenderTarget(pSwapChain);
        }

        if (g_RenderTargetView && g_PrimaryCtx) {
            g_Context->OMSetRenderTargets(1, &g_RenderTargetView, nullptr);

            const bool primaryVisible = (g_ShowMenu || g_CurrentAlpha > MIN_VISIBLE_ALPHA);
            const bool secondaryHovered = g_SecondaryCtx && (g_ShowSecondaryMenu || g_SecondaryAlpha > MIN_VISIBLE_ALPHA) &&
                (g_SecondaryCtx->HoveredWindowId != 0 || !g_SecondaryCtx->ActivePopups.empty());

            // ---- 上下文 1：主菜单 ----
            Shadow::SetCurrentContext(g_PrimaryCtx);
            if (primaryVisible && !secondaryHovered) {
                Shadow::GetIO().ConfigFlags &= ~Shadow::ShadowConfigFlags_NoMouseCursorChange;
            }
            else {
                Shadow::GetIO().ConfigFlags |= Shadow::ShadowConfigFlags_NoMouseCursorChange;
            }

            Shadow::SetAllowedKeys({ 'W', 'A', 'S', 'D', VK_SPACE });
            Shadow::Win32_NewFrame();
            Shadow::DX11_NewFrame();
            Shadow::NewFrame();
            Shadow::UpdateAllHotkeyStates();

            float dt = Shadow::GetIO().DeltaTime;
            if (g_ShowMenu) {
                g_CurrentAlpha += MENU_FADE_SPEED * dt;
                if (g_CurrentAlpha > 1.0f) g_CurrentAlpha = 1.0f;
            }
            else {
                g_CurrentAlpha -= MENU_FADE_SPEED * dt;
                if (g_CurrentAlpha < 0.0f) g_CurrentAlpha = 0.0f;
            }

            Shadow::PushStyleVar(Shadow::GuiStyleVar_Alpha, g_CurrentAlpha);

            if (g_CurrentAlpha > MIN_VISIBLE_ALPHA) {
                Shadow::ShadowFont font = Shadow::LoadFontFromBuffer(
                    g_Fonts::CangErShuYuanTi_W03,
                    sizeof(g_Fonts::CangErShuYuanTi_W03),
                    FONT_SIZE_DEFAULT
                );
                Shadow::PushFont(font);
                Shadow::PushTextPixelSnap();

                Shadow::ShowDemoWindow();

                Shadow::PopTextPixelSnap();
                Shadow::PopFont();
            }

            Shadow::PopStyleVar();

            Shadow::Render();
            Shadow::DX11_RenderDrawData(Shadow::GetDrawData());

            // ---- 上下文 2：独立辅助面板 ----
            if (g_SecondaryCtx) {
                Shadow::SetCurrentContext(g_SecondaryCtx);
                const bool secondaryVisible = (g_ShowSecondaryMenu || g_SecondaryAlpha > MIN_VISIBLE_ALPHA);
                if (secondaryVisible && (!primaryVisible || secondaryHovered)) {
                    Shadow::GetIO().ConfigFlags &= ~Shadow::ShadowConfigFlags_NoMouseCursorChange;
                }
                else {
                    Shadow::GetIO().ConfigFlags |= Shadow::ShadowConfigFlags_NoMouseCursorChange;
                }

                Shadow::Win32_NewFrame();
                Shadow::DX11_NewFrame();
                Shadow::NewFrame();
                Shadow::UpdateAllHotkeyStates();

                float dt2 = Shadow::GetIO().DeltaTime;
                if (g_ShowSecondaryMenu) {
                    g_SecondaryAlpha += MENU_FADE_SPEED * dt2;
                    if (g_SecondaryAlpha > 1.0f) g_SecondaryAlpha = 1.0f;
                }
                else {
                    g_SecondaryAlpha -= MENU_FADE_SPEED * dt2;
                    if (g_SecondaryAlpha < 0.0f) g_SecondaryAlpha = 0.0f;
                }

                Shadow::PushStyleVar(Shadow::GuiStyleVar_Alpha, g_SecondaryAlpha);
                if (g_SecondaryAlpha > MIN_VISIBLE_ALPHA) {
                    Shadow::ShadowFont secFont = Shadow::LoadFontFromBuffer(
                        g_Fonts::CangErShuYuanTi_W03,
                        sizeof(g_Fonts::CangErShuYuanTi_W03),
                        FONT_SIZE_DEFAULT
                    );
                    RenderSecondaryContextUI(secFont);
                }
                Shadow::PopStyleVar();

                Shadow::Render();
                Shadow::DX11_RenderDrawData(Shadow::GetDrawData());
            }

            Shadow::SetCurrentContext(g_PrimaryCtx);
        }

        return oPresent(pSwapChain, SyncInterval, Flags);
    }

    HRESULT __fastcall hkResizeBuffers(IDXGISwapChain* pSwapChain, UINT BufferCount, UINT Width, UINT Height, DXGI_FORMAT NewFormat, UINT SwapChainFlags) {
        // 在 DXGI 释放旧缓冲区调整大小前，彻底释放 RenderTargetView
        CleanupRenderTarget();

        HRESULT hr = oResizeBuffers(pSwapChain, BufferCount, Width, Height, NewFormat, SwapChainFlags);

        // 重新创建与新分辨率对齐的 RenderTargetView
        CreateRenderTarget(pSwapChain);

        return hr;
    }

    void HookDX11() {
        // 构造虚假窗口与临时设备，用于稳定抓取 IDXGISwapChain 虚函数表指针
        WNDCLASSEX wc{ sizeof(WNDCLASSEX), CS_CLASSDC, DefWindowProc, 0L, 0L, GetModuleHandle(nullptr), nullptr, nullptr, nullptr, nullptr, L"TempDX11Window", nullptr };
        RegisterClassEx(&wc);
        HWND hWnd = CreateWindow(wc.lpszClassName, L"", WS_OVERLAPPEDWINDOW, 0, 0, 100, 100, nullptr, nullptr, wc.hInstance, nullptr);

        D3D_FEATURE_LEVEL featureLevel;
        const D3D_FEATURE_LEVEL featureLevels[] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0 };

        DXGI_SWAP_CHAIN_DESC scd{};
        scd.BufferCount = 1;
        scd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        scd.OutputWindow = hWnd;
        scd.SampleDesc.Count = 1;
        scd.Windowed = TRUE;

        IDXGISwapChain* pDummySwapChain = nullptr;
        ID3D11Device* pDummyDevice = nullptr;
        ID3D11DeviceContext* pDummyContext = nullptr;

        void* targetPresent = nullptr;
        void* targetResizeBuffers = nullptr;
        bool hookPresentOk = false;
        bool hookResizeOk = false;

        if (SUCCEEDED(D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, featureLevels, 2, D3D11_SDK_VERSION, &scd, &pDummySwapChain, &pDummyDevice, &featureLevel, &pDummyContext)) && pDummySwapChain) {
            void** pVMT = *reinterpret_cast<void***>(pDummySwapChain);

            targetPresent = pVMT[8];       // IDXGISwapChain::Present
            targetResizeBuffers = pVMT[13]; // IDXGISwapChain::ResizeBuffers

            hookResizeOk = (MH_CreateHook(targetResizeBuffers, reinterpret_cast<void*>(&hkResizeBuffers), reinterpret_cast<void**>(&oResizeBuffers)) == MH_OK);
            hookPresentOk = (MH_CreateHook(targetPresent, reinterpret_cast<void*>(&hkPresent), reinterpret_cast<void**>(&oPresent)) == MH_OK);

            pDummySwapChain->Release();
            if (pDummyContext) pDummyContext->Release();
            if (pDummyDevice) pDummyDevice->Release();
        }

        DestroyWindow(hWnd);
        UnregisterClass(wc.lpszClassName, wc.hInstance);

        if (hookResizeOk) {
            MH_EnableHook(targetResizeBuffers);
        }
        if (hookPresentOk) {
            MH_EnableHook(targetPresent);
        }
    }
} // namespace DX11Hook

DWORD WINAPI InitializationThread(LPVOID lpParam) {
    (void)lpParam;
    if (MH_Initialize() != MH_OK) return 0;
    Shadow::Win32_InstallCursorHooks();
    DX11Hook::HookDX11();
    return 0;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
    if (ul_reason_for_call == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);

        if (HANDLE hThread = CreateThread(nullptr, 0, InitializationThread, hModule, 0, nullptr)) {
            CloseHandle(hThread);
        }
    }

    return TRUE;
}