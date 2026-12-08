#pragma once

#include "../external/MinHook/include/MinHook.h"
#include "Platform_Win32.h"

namespace Shadow {
    inline HCURSOR(WINAPI* g_Win32_TrampolineSetCursor)(HCURSOR) = nullptr;
    inline int(WINAPI* g_Win32_TrampolineShowCursor)(BOOL) = nullptr;
    inline BOOL(WINAPI* g_Win32_TrampolineClipCursor)(const RECT*) = nullptr;
    inline BOOL(WINAPI* g_Win32_TrampolineSetCursorPos)(int, int) = nullptr;

    inline void* g_Win32_TargetSetCursor = nullptr;
    inline void* g_Win32_TargetShowCursor = nullptr;
    inline void* g_Win32_TargetClipCursor = nullptr;
    inline void* g_Win32_TargetSetCursorPos = nullptr;
    inline bool g_Win32_CursorHooksInstalled = false;

    inline HCURSOR WINAPI hkWin32_SetCursor(HCURSOR hCursor) {
        return Win32_HookedSetCursor(hCursor);
    }

    inline int WINAPI hkWin32_ShowCursor(BOOL bShow) {
        return Win32_HookedShowCursor(bShow);
    }

    inline BOOL WINAPI hkWin32_ClipCursor(const RECT* lpRect) {
        return Win32_HookedClipCursor(lpRect);
    }

    inline BOOL WINAPI hkWin32_SetCursorPos(int X, int Y) {
        return Win32_HookedSetCursorPos(X, Y);
    }

    inline bool Win32_InstallCursorHooks() {
        if (g_Win32_CursorHooksInstalled) {
            return true;
        }

        HMODULE hUser32 = ::GetModuleHandleW(L"user32.dll");
        if (!hUser32) {
            hUser32 = ::LoadLibraryW(L"user32.dll");
        }
        if (!hUser32) {
            return false;
        }

        g_Win32_TargetSetCursor = reinterpret_cast<void*>(::GetProcAddress(hUser32, "SetCursor"));
        g_Win32_TargetShowCursor = reinterpret_cast<void*>(::GetProcAddress(hUser32, "ShowCursor"));
        g_Win32_TargetClipCursor = reinterpret_cast<void*>(::GetProcAddress(hUser32, "ClipCursor"));
        g_Win32_TargetSetCursorPos = reinterpret_cast<void*>(::GetProcAddress(hUser32, "SetCursorPos"));

        auto getClipCursor = reinterpret_cast<Win32_GetClipCursorFn>(::GetProcAddress(hUser32, "GetClipCursor"));

        if (g_Win32_TargetSetCursor &&
            MH_CreateHook(g_Win32_TargetSetCursor, reinterpret_cast<void*>(&hkWin32_SetCursor), reinterpret_cast<void**>(&g_Win32_TrampolineSetCursor)) == MH_OK) {
            MH_EnableHook(g_Win32_TargetSetCursor);
        }

        if (g_Win32_TargetShowCursor &&
            MH_CreateHook(g_Win32_TargetShowCursor, reinterpret_cast<void*>(&hkWin32_ShowCursor), reinterpret_cast<void**>(&g_Win32_TrampolineShowCursor)) == MH_OK) {
            MH_EnableHook(g_Win32_TargetShowCursor);
        }

        if (g_Win32_TargetClipCursor &&
            MH_CreateHook(g_Win32_TargetClipCursor, reinterpret_cast<void*>(&hkWin32_ClipCursor), reinterpret_cast<void**>(&g_Win32_TrampolineClipCursor)) == MH_OK) {
            MH_EnableHook(g_Win32_TargetClipCursor);
        }

        if (g_Win32_TargetSetCursorPos &&
            MH_CreateHook(g_Win32_TargetSetCursorPos, reinterpret_cast<void*>(&hkWin32_SetCursorPos), reinterpret_cast<void**>(&g_Win32_TrampolineSetCursorPos)) == MH_OK) {
            MH_EnableHook(g_Win32_TargetSetCursorPos);
        }

        Win32_SetOriginalCursorApis(
            g_Win32_TrampolineSetCursor,
            g_Win32_TrampolineShowCursor,
            g_Win32_TrampolineClipCursor,
            getClipCursor,
            g_Win32_TrampolineSetCursorPos
        );

        g_Win32_CursorHooksInstalled = true;
        return true;
    }

    inline void Win32_UninstallCursorHooks() {
        if (!g_Win32_CursorHooksInstalled) {
            return;
        }

        Win32_SetCursorOverrideEnabled(false);
        Win32_SetOriginalCursorApis(nullptr, nullptr, nullptr, nullptr, nullptr);

        if (g_Win32_TargetSetCursor) {
            MH_DisableHook(g_Win32_TargetSetCursor);
            MH_RemoveHook(g_Win32_TargetSetCursor);
            g_Win32_TargetSetCursor = nullptr;
        }
        if (g_Win32_TargetShowCursor) {
            MH_DisableHook(g_Win32_TargetShowCursor);
            MH_RemoveHook(g_Win32_TargetShowCursor);
            g_Win32_TargetShowCursor = nullptr;
        }
        if (g_Win32_TargetClipCursor) {
            MH_DisableHook(g_Win32_TargetClipCursor);
            MH_RemoveHook(g_Win32_TargetClipCursor);
            g_Win32_TargetClipCursor = nullptr;
        }
        if (g_Win32_TargetSetCursorPos) {
            MH_DisableHook(g_Win32_TargetSetCursorPos);
            MH_RemoveHook(g_Win32_TargetSetCursorPos);
            g_Win32_TargetSetCursorPos = nullptr;
        }

        g_Win32_TrampolineSetCursor = nullptr;
        g_Win32_TrampolineShowCursor = nullptr;
        g_Win32_TrampolineClipCursor = nullptr;
        g_Win32_TrampolineSetCursorPos = nullptr;
        g_Win32_CursorHooksInstalled = false;

        Win32_FreeBypassTlsIndex();
    }
} // namespace Shadow