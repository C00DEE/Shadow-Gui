#pragma once

#if defined(SHADOW_USE_UE_NATIVE) || defined(WITH_ENGINE)
#include "Windows/AllowWindowsPlatformTypes.h"
#include "Windows/WindowsHWrapper.h"
#include <imm.h>
#include <msctf.h>
#else
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <imm.h>
#include <msctf.h>
#endif

#ifdef _MSC_VER
#pragma comment(lib, "imm32")
#endif

#include <algorithm>
#include <atomic>
#include <cstring>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "Shadow.h"

#ifndef SHADOW_HAS_PLATFORM_WIN32
#define SHADOW_HAS_PLATFORM_WIN32 1
#endif

namespace Shadow {
    // Win32 平台后端配置常量
    constexpr float WIN32_MOUSE_WHEEL_DELTA = 120.0f;
    constexpr LPARAM WIN32_KEY_PREV_DOWN_MASK = (1 << 30);
    constexpr LPARAM WIN32_KEY_EXTENDED_MASK = (1 << 24);
    constexpr LPARAM WIN32_KEY_SCANCODE_MASK = 0x00FF0000;
    constexpr int WIN32_KEY_SCANCODE_SHIFT = 16;
    constexpr WPARAM WIN32_UTF16_CODEUNIT_MAX = 0x10000;
    constexpr unsigned int WIN32_ANSI_BYTE_MAX = 0x80;
    constexpr unsigned int WIN32_BYTE_MASK = 0xFF;
    constexpr GUID WIN32_TSF_GUID_KEYBOARD_DISABLED = { 0x71a5b253, 0x1951, 0x466b,{ 0x9f, 0xbc, 0x9c, 0x88, 0x08, 0xfa, 0x84, 0xf2 } };
    constexpr GUID WIN32_TSF_GUID_EMPTYCONTEXT = { 0xd7487dbf, 0x804e, 0x41c5,{ 0x89, 0x4d, 0xad, 0x96, 0xfd, 0x4e, 0xea, 0x13 } };

    constexpr int WIN32_MAX_SHOW_CURSOR_STEPS = 64;

    constexpr LONG WIN32_IME_POS_UNSET = -1;
    constexpr DWORD WIN32_IME_CANDIDATE_INDEX = 0;
    constexpr LONG WIN32_IME_EXCLUDE_MIN_WIDTH = 1;

    using Win32_SetCursorFn = HCURSOR(WINAPI*)(HCURSOR);
    using Win32_ShowCursorFn = int(WINAPI*)(BOOL);
    using Win32_ClipCursorFn = BOOL(WINAPI*)(const RECT*);
    using Win32_GetClipCursorFn = BOOL(WINAPI*)(LPRECT);
    using Win32_SetCursorPosFn = BOOL(WINAPI*)(int, int);

    // 平台后端全局状态
    inline HWND g_Win32_Hwnd = nullptr;
    inline DWORD g_Win32_WindowThreadId = 0;
    inline double g_Win32_Time = 0.0;
    inline LARGE_INTEGER g_Win32_PerfFrequency = { 0 };
    inline LARGE_INTEGER g_Win32_PerfCounter = { 0 };
    inline ShadowMouseCursor g_Win32_LastMouseCursor = ShadowMouseCursor_COUNT;
    inline LARGE_INTEGER g_Win32_StartPerfCounter = { 0 };
    inline std::unordered_map<const GuiContext*, LARGE_INTEGER> g_Win32_ContextPerfCounters;
    inline const GuiContext* g_Win32_ImeOwnerCtx = nullptr;
    inline const GuiContext* g_Win32_CursorOwnerCtx = nullptr;

    // IME 平台状态
    inline std::atomic<bool> g_Win32_ImeWantActive{ false };
    inline std::atomic<bool> g_Win32_ImeNeedUpdateOnWindowThread{ false };
    inline std::atomic<LONG> g_Win32_ImePosX{ 0 };
    inline std::atomic<LONG> g_Win32_ImePosY{ 0 };
    inline std::atomic<LONG> g_Win32_ImeLineHeight{ 0 };
    using Win32_TFGetThreadMgrFn = HRESULT(WINAPI*)(ITfThreadMgr**);

    inline bool g_Win32_TsfFocusDetached = false;
    inline ITfDocumentMgr* g_Win32_TsfSavedDocMgr = nullptr;

    inline bool g_Win32_ImeOverrideActive = false;
    inline bool g_Win32_ImeHadOriginalContext = false;
    inline bool g_Win32_ImeForcedEnable = false;
    inline bool g_Win32_ImeComposing = false;
    inline HIMC g_Win32_ImeCreatedContext = nullptr;
    inline LONG g_Win32_ImeLastAppliedPosX = WIN32_IME_POS_UNSET;
    inline LONG g_Win32_ImeLastAppliedPosY = WIN32_IME_POS_UNSET;
    inline LONG g_Win32_ImeLastAppliedLineHeight = WIN32_IME_POS_UNSET;
    inline char g_Win32_AnsiLeadByte = 0;

    // 光标 API Hook 状态（支持保存并恢复游戏原生光标状态）
    inline Win32_SetCursorFn g_Win32_OrigSetCursor = nullptr;
    inline Win32_ShowCursorFn g_Win32_OrigShowCursor = nullptr;
    inline Win32_ClipCursorFn g_Win32_OrigClipCursor = nullptr;
    inline Win32_GetClipCursorFn g_Win32_OrigGetClipCursor = nullptr;
    inline Win32_SetCursorPosFn g_Win32_OrigSetCursorPos = nullptr;

    inline std::atomic<bool> g_Win32_CursorOverrideActive{ false };
    inline std::atomic<bool> g_Win32_NeedRestoreOnWindowThread{ false };
    inline std::atomic<DWORD> g_Win32_BypassTlsIndex{ TLS_OUT_OF_INDEXES };

    inline bool g_Win32_HasSavedWindowThreadState = false;
    inline HCURSOR g_Win32_SavedGameCursor = nullptr;
    inline int g_Win32_SavedGameDisplayCount = 0;
    inline int g_Win32_RealDisplayCount = 0;

    inline bool g_Win32_HasSavedClipState = false;
    inline bool g_Win32_GameWantsClip = false;
    inline RECT g_Win32_SavedGameClipRect{};

    inline DWORD Win32_GetBypassTlsIndex() {
        DWORD idx = g_Win32_BypassTlsIndex.load(std::memory_order_acquire);
        if (idx == TLS_OUT_OF_INDEXES) {
            DWORD newIdx = ::TlsAlloc();
            if (newIdx != TLS_OUT_OF_INDEXES) {
                DWORD expected = TLS_OUT_OF_INDEXES;
                if (g_Win32_BypassTlsIndex.compare_exchange_strong(expected, newIdx, std::memory_order_acq_rel)) {
                    idx = newIdx;
                }
                else {
                    ::TlsFree(newIdx);
                    idx = expected;
                }
            }
        }
        return idx;
    }

    inline void Win32_FreeBypassTlsIndex() {
        DWORD idx = g_Win32_BypassTlsIndex.exchange(TLS_OUT_OF_INDEXES, std::memory_order_acq_rel);
        if (idx != TLS_OUT_OF_INDEXES) {
            ::TlsFree(idx);
        }
    }

    inline bool Win32_IsInInternalCursorCall() {
        DWORD idx = g_Win32_BypassTlsIndex.load(std::memory_order_acquire);
        if (idx == TLS_OUT_OF_INDEXES) {
            return false;
        }
        DWORD lastErr = ::GetLastError();
        bool inCall = (::TlsGetValue(idx) != nullptr);
        ::SetLastError(lastErr);
        return inCall;
    }

    // 允许放行透传给游戏的按键列表
    inline std::vector<int> AllowedKeys;
    inline void SetAllowedKeys(const std::vector<int>& keys) {
        AllowedKeys = keys;
    }

    // 允许放行透传给游戏的鼠标消息列表
    inline std::vector<UINT> AllowedMouseMsgs;
    inline void SetAllowedMouseMsgs(const std::vector<UINT>& msgs) {
        AllowedMouseMsgs = msgs;
    }

    inline bool IsKeyAllowed(int key) {
        return std::find(AllowedKeys.begin(), AllowedKeys.end(), key) != AllowedKeys.end();
    }

    inline bool IsMouseMessage(UINT uMsg) {
        return (uMsg >= WM_MOUSEFIRST && uMsg <= WM_MOUSELAST) || (uMsg == WM_INPUT);
    }

    inline bool IsImeMessage(UINT uMsg) {
        return (uMsg >= WM_IME_STARTCOMPOSITION && uMsg <= WM_IME_KEYLAST) ||
            (uMsg >= WM_IME_SETCONTEXT && uMsg <= WM_IME_KEYUP);
    }

    inline LRESULT Win32_DefWindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
        return ::IsWindowUnicode(hwnd)
            ? ::DefWindowProcW(hwnd, uMsg, wParam, lParam)
            : ::DefWindowProcA(hwnd, uMsg, wParam, lParam);
    }

    inline bool IsMouseMsgAllowed(UINT uMsg) {
        // 先判断它到底是不是鼠标相关消息
        if (!IsMouseMessage(uMsg)) {
            return false;
        }

        return std::find(AllowedMouseMsgs.begin(), AllowedMouseMsgs.end(), uMsg) != AllowedMouseMsgs.end();
    }

    // Win32 VK 虚拟键码转平台无关 ShadowKey
    inline ShadowKey Win32_VirtualKeyToShadowKey(WPARAM wParam, LPARAM lParam = 0) {
        switch (wParam) {
        case VK_LBUTTON:    return ShadowKey_MouseLeft;
        case VK_RBUTTON:    return ShadowKey_MouseRight;
        case VK_MBUTTON:    return ShadowKey_MouseMiddle;
        case VK_XBUTTON1:   return ShadowKey_MouseX1;
        case VK_XBUTTON2:   return ShadowKey_MouseX2;
        case VK_TAB:        return ShadowKey_Tab;
        case VK_LEFT:       return ShadowKey_LeftArrow;
        case VK_RIGHT:      return ShadowKey_RightArrow;
        case VK_UP:         return ShadowKey_UpArrow;
        case VK_DOWN:       return ShadowKey_DownArrow;
        case VK_PRIOR:      return ShadowKey_PageUp;
        case VK_NEXT:       return ShadowKey_PageDown;
        case VK_HOME:       return ShadowKey_Home;
        case VK_END:        return ShadowKey_End;
        case VK_INSERT:     return ShadowKey_Insert;
        case VK_DELETE:     return ShadowKey_Delete;
        case VK_BACK:       return ShadowKey_Backspace;
        case VK_SPACE:      return ShadowKey_Space;
        case VK_RETURN:     return (lParam & WIN32_KEY_EXTENDED_MASK) ? ShadowKey_KeypadEnter : ShadowKey_Enter;
        case VK_ESCAPE:     return ShadowKey_Escape;
        case VK_LCONTROL:   return ShadowKey_LeftCtrl;
        case VK_RCONTROL:   return ShadowKey_RightCtrl;
        case VK_CONTROL:    return (lParam & WIN32_KEY_EXTENDED_MASK) ? ShadowKey_RightCtrl : ShadowKey_LeftCtrl;
        case VK_LSHIFT:     return ShadowKey_LeftShift;
        case VK_RSHIFT:     return ShadowKey_RightShift;
        case VK_SHIFT: {
            UINT scancode = static_cast<UINT>((lParam & WIN32_KEY_SCANCODE_MASK) >> WIN32_KEY_SCANCODE_SHIFT);
            UINT vkEx = ::MapVirtualKeyW(scancode, MAPVK_VSC_TO_VK_EX);
            return (vkEx == VK_RSHIFT) ? ShadowKey_RightShift : ShadowKey_LeftShift;
        }
        case VK_LMENU:      return ShadowKey_LeftAlt;
        case VK_RMENU:      return ShadowKey_RightAlt;
        case VK_MENU:       return (lParam & WIN32_KEY_EXTENDED_MASK) ? ShadowKey_RightAlt : ShadowKey_LeftAlt;
        case VK_LWIN:       return ShadowKey_LeftSuper;
        case VK_RWIN:       return ShadowKey_RightSuper;
        case VK_CAPITAL:    return ShadowKey_CapsLock;
        case VK_SCROLL:     return ShadowKey_ScrollLock;
        case VK_NUMLOCK:    return ShadowKey_NumLock;
        case VK_SNAPSHOT:   return ShadowKey_PrintScreen;
        case VK_PAUSE:      return ShadowKey_Pause;
        case VK_NUMPAD0:    return ShadowKey_Keypad0;
        case VK_NUMPAD1:    return ShadowKey_Keypad1;
        case VK_NUMPAD2:    return ShadowKey_Keypad2;
        case VK_NUMPAD3:    return ShadowKey_Keypad3;
        case VK_NUMPAD4:    return ShadowKey_Keypad4;
        case VK_NUMPAD5:    return ShadowKey_Keypad5;
        case VK_NUMPAD6:    return ShadowKey_Keypad6;
        case VK_NUMPAD7:    return ShadowKey_Keypad7;
        case VK_NUMPAD8:    return ShadowKey_Keypad8;
        case VK_NUMPAD9:    return ShadowKey_Keypad9;
        case VK_DECIMAL:    return ShadowKey_KeypadDecimal;
        case VK_DIVIDE:     return ShadowKey_KeypadDivide;
        case VK_MULTIPLY:   return ShadowKey_KeypadMultiply;
        case VK_SUBTRACT:   return ShadowKey_KeypadSubtract;
        case VK_ADD:        return ShadowKey_KeypadAdd;
        case VK_OEM_7:      return ShadowKey_Apostrophe;
        case VK_OEM_COMMA:  return ShadowKey_Comma;
        case VK_OEM_MINUS:  return ShadowKey_Minus;
        case VK_OEM_PERIOD: return ShadowKey_Period;
        case VK_OEM_2:      return ShadowKey_Slash;
        case VK_OEM_1:      return ShadowKey_Semicolon;
        case VK_OEM_PLUS:   return ShadowKey_Equal;
        case VK_OEM_4:      return ShadowKey_LeftBracket;
        case VK_OEM_5:      return ShadowKey_Backslash;
        case VK_OEM_6:      return ShadowKey_RightBracket;
        case VK_OEM_3:      return ShadowKey_GraveAccent;
        default:            break;
        }
        if (wParam >= '0' && wParam <= '9') {
            return ShadowKey_0 + static_cast<ShadowKey>(wParam - '0');
        }
        if (wParam >= 'A' && wParam <= 'Z') {
            return ShadowKey_A + static_cast<ShadowKey>(wParam - 'A');
        }
        if (wParam >= VK_F1 && wParam <= VK_F24) {
            return ShadowKey_F1 + static_cast<ShadowKey>(wParam - VK_F1);
        }
        return ShadowKey_None;
    }

    // 剪贴板实现
    inline void Win32_SetClipboardText(std::string_view text) {
        if (::OpenClipboard(g_Win32_Hwnd)) {
            ::EmptyClipboard();
            std::wstring wtext = Shadow::ToWString(text);
            size_t bytes = (wtext.size() + 1) * sizeof(wchar_t);
            HGLOBAL hMem = ::GlobalAlloc(GMEM_MOVEABLE, bytes);
            if (hMem) {
                void* p = ::GlobalLock(hMem);
                if (p) {
                    memcpy(p, wtext.c_str(), bytes);
                    ::GlobalUnlock(hMem);
                    if (!::SetClipboardData(CF_UNICODETEXT, hMem)) {
                        ::GlobalFree(hMem);
                    }
                }
                else {
                    ::GlobalFree(hMem);
                }
            }
            ::CloseClipboard();
        }
    }

    inline std::string Win32_GetClipboardText() {
        std::string result;
        if (::OpenClipboard(g_Win32_Hwnd)) {
            HANDLE hData = ::GetClipboardData(CF_UNICODETEXT);
            if (hData) {
                const wchar_t* pwText = static_cast<const wchar_t*>(::GlobalLock(hData));
                if (pwText) {
                    result = Shadow::ToUTF8(pwText);
                    ::GlobalUnlock(hData);
                }
            }
            else {
                hData = ::GetClipboardData(CF_TEXT);
                if (hData) {
                    const char* pszText = static_cast<const char*>(::GlobalLock(hData));
                    if (pszText) {
                        result = pszText;
                        ::GlobalUnlock(hData);
                    }
                }
            }
            ::CloseClipboard();
        }
        return result;
    }

    inline void Win32_RegisterPlatformCallbacks() {
        if (GuiContext* ctx = Shadow::GetCurrentContext()) {
            ctx->SetClipboardTextCallback = &Win32_SetClipboardText;
            ctx->GetClipboardTextCallback = &Win32_GetClipboardText;
        }
    }

    struct ScopedWin32CursorBypass {
        DWORD TlsIndex = TLS_OUT_OF_INDEXES;
        LPVOID Prev = nullptr;
        ScopedWin32CursorBypass() {
            DWORD lastErr = ::GetLastError();
            TlsIndex = Win32_GetBypassTlsIndex();
            if (TlsIndex != TLS_OUT_OF_INDEXES) {
                Prev = ::TlsGetValue(TlsIndex);
                ::TlsSetValue(TlsIndex, &g_Win32_BypassTlsIndex);
            }
            ::SetLastError(lastErr);
        }
        ~ScopedWin32CursorBypass() {
            if (TlsIndex != TLS_OUT_OF_INDEXES) {
                DWORD lastErr = ::GetLastError();
                ::TlsSetValue(TlsIndex, Prev);
                ::SetLastError(lastErr);
            }
        }
    };

    inline void Win32_SetOriginalCursorApis(
        Win32_SetCursorFn origSetCursor,
        Win32_ShowCursorFn origShowCursor,
        Win32_ClipCursorFn origClipCursor,
        Win32_GetClipCursorFn origGetClipCursor,
        Win32_SetCursorPosFn origSetCursorPos)
    {
        g_Win32_OrigSetCursor = origSetCursor;
        g_Win32_OrigShowCursor = origShowCursor;
        g_Win32_OrigClipCursor = origClipCursor;
        g_Win32_OrigGetClipCursor = origGetClipCursor;
        g_Win32_OrigSetCursorPos = origSetCursorPos;
    }

    inline HCURSOR Win32_RealSetCursor(HCURSOR hCursor) {
        ScopedWin32CursorBypass bypass;
        return g_Win32_OrigSetCursor ? g_Win32_OrigSetCursor(hCursor) : ::SetCursor(hCursor);
    }

    inline int Win32_RealShowCursor(BOOL bShow) {
        ScopedWin32CursorBypass bypass;
        return g_Win32_OrigShowCursor ? g_Win32_OrigShowCursor(bShow) : ::ShowCursor(bShow);
    }

    inline BOOL Win32_RealClipCursor(const RECT* lpRect) {
        ScopedWin32CursorBypass bypass;
        return g_Win32_OrigClipCursor ? g_Win32_OrigClipCursor(lpRect) : ::ClipCursor(lpRect);
    }

    inline BOOL Win32_RealGetClipCursor(LPRECT lpRect) {
        return g_Win32_OrigGetClipCursor ? g_Win32_OrigGetClipCursor(lpRect) : ::GetClipCursor(lpRect);
    }

    inline bool Win32_IsWindowThread() {
        if (g_Win32_WindowThreadId == 0 && g_Win32_Hwnd && ::IsWindow(g_Win32_Hwnd)) {
            g_Win32_WindowThreadId = ::GetWindowThreadProcessId(g_Win32_Hwnd, nullptr);
        }
        return g_Win32_WindowThreadId != 0 && ::GetCurrentThreadId() == g_Win32_WindowThreadId;
    }

    inline ITfThreadMgr* Win32_GetTsfThreadManager() {
        HMODULE hMsctf = ::GetModuleHandleW(L"msctf.dll");
        if (!hMsctf) {
            return nullptr;
        }
        auto pGetThreadMgr = reinterpret_cast<Win32_TFGetThreadMgrFn>(::GetProcAddress(hMsctf, "TF_GetThreadMgr"));
        if (!pGetThreadMgr) {
            return nullptr;
        }
        ITfThreadMgr* pThreadMgr = nullptr;
        if (FAILED(pGetThreadMgr(&pThreadMgr)) || !pThreadMgr) {
            return nullptr;
        }
        return pThreadMgr;
    }

    inline bool Win32_IsTsfCompartmentNonZero(ITfCompartmentMgr* pCompMgr, const GUID& guid) {
        if (!pCompMgr) {
            return false;
        }
        ITfCompartment* pComp = nullptr;
        if (FAILED(pCompMgr->GetCompartment(guid, &pComp)) || !pComp) {
            return false;
        }
        VARIANT var{};
        var.vt = VT_EMPTY;
        bool nonZero = SUCCEEDED(pComp->GetValue(&var)) && (var.vt == VT_I4) && (var.lVal != 0);
        if ((var.vt == VT_UNKNOWN || var.vt == VT_DISPATCH) && var.punkVal) {
            var.punkVal->Release();
        }
        pComp->Release();
        return nonZero;
    }

    inline bool Win32_IsTsfDocMgrDisabled(ITfDocumentMgr* pDocMgr) {
        if (!pDocMgr) {
            return false;
        }
        ITfContext* pContext = nullptr;
        if (FAILED(pDocMgr->GetTop(&pContext)) || !pContext) {
            // 空的 ITfDocumentMgr（无任何 ITfContext）即表示宿主禁用了 TSF 文本输入
            return true;
        }
        ITfCompartmentMgr* pCompMgr = nullptr;
        bool disabled = false;
        if (SUCCEEDED(pContext->QueryInterface(IID_PPV_ARGS(&pCompMgr))) && pCompMgr) {
            disabled = Win32_IsTsfCompartmentNonZero(pCompMgr, WIN32_TSF_GUID_KEYBOARD_DISABLED) ||
                Win32_IsTsfCompartmentNonZero(pCompMgr, WIN32_TSF_GUID_EMPTYCONTEXT);
            pCompMgr->Release();
        }
        pContext->Release();
        return disabled;
    }

    inline void Win32_DetachTsfOnWindowThread() {
        if (!g_Win32_Hwnd || !::IsWindow(g_Win32_Hwnd) || !Win32_IsWindowThread()) {
            return;
        }
        ITfThreadMgr* pThreadMgr = Win32_GetTsfThreadManager();
        if (!pThreadMgr) {
            return;
        }

        // 先只读检查当前焦点文档是否真的被宿主设为禁用态，避免破坏本来正常工作的 TSF 输入法
        ITfDocumentMgr* pFocusedDoc = nullptr;
        bool focusedDisabled = false;
        if (SUCCEEDED(pThreadMgr->GetFocus(&pFocusedDoc)) && pFocusedDoc) {
            focusedDisabled = Win32_IsTsfDocMgrDisabled(pFocusedDoc);
            pFocusedDoc->Release();
        }

        if (focusedDisabled) {
            ITfDocumentMgr* pPrevDocMgr = nullptr;
            if (SUCCEEDED(pThreadMgr->AssociateFocus(g_Win32_Hwnd, nullptr, &pPrevDocMgr))) {
                if (pPrevDocMgr && !Win32_IsTsfDocMgrDisabled(pPrevDocMgr)) {
                    // 若窗口关联的并不是禁用文档，立即还原，防止误拆正常 TSF 上下文
                    ITfDocumentMgr* pDummy = nullptr;
                    pThreadMgr->AssociateFocus(g_Win32_Hwnd, pPrevDocMgr, &pDummy);
                    if (pDummy) {
                        pDummy->Release();
                    }
                    pPrevDocMgr->Release();
                }
                else {
                    if (!g_Win32_TsfFocusDetached) {
                        g_Win32_TsfSavedDocMgr = pPrevDocMgr;
                        g_Win32_TsfFocusDetached = true;
                    }
                    else if (pPrevDocMgr) {
                        if (g_Win32_TsfSavedDocMgr) {
                            g_Win32_TsfSavedDocMgr->Release();
                        }
                        g_Win32_TsfSavedDocMgr = pPrevDocMgr;
                    }
                }
            }
        }

        pThreadMgr->Release();
    }

    inline void Win32_RestoreTsfOnWindowThread() {
        if (!g_Win32_TsfFocusDetached) {
            return;
        }
        if (g_Win32_Hwnd && ::IsWindow(g_Win32_Hwnd) && Win32_IsWindowThread()) {
            if (ITfThreadMgr* pThreadMgr = Win32_GetTsfThreadManager()) {
                ITfDocumentMgr* pDummy = nullptr;
                pThreadMgr->AssociateFocus(g_Win32_Hwnd, g_Win32_TsfSavedDocMgr, &pDummy);
                if (pDummy) {
                    pDummy->Release();
                }
                pThreadMgr->Release();
            }
        }
        if (g_Win32_TsfSavedDocMgr) {
            g_Win32_TsfSavedDocMgr->Release();
            g_Win32_TsfSavedDocMgr = nullptr;
        }
        g_Win32_TsfFocusDetached = false;
    }

    inline void Win32_UpdateImePositionOnWindowThread(bool force = false) {
        if (!g_Win32_Hwnd || !::IsWindow(g_Win32_Hwnd) || !Win32_IsWindowThread()) {
            return;
        }
        if (!g_Win32_ImeWantActive.load(std::memory_order_acquire)) {
            return;
        }

        LONG posX = g_Win32_ImePosX.load(std::memory_order_acquire);
        LONG posY = g_Win32_ImePosY.load(std::memory_order_acquire);
        LONG lineH = g_Win32_ImeLineHeight.load(std::memory_order_acquire);

        if (!force &&
            posX == g_Win32_ImeLastAppliedPosX &&
            posY == g_Win32_ImeLastAppliedPosY &&
            lineH == g_Win32_ImeLastAppliedLineHeight) {
            return;
        }

        HIMC himc = ::ImmGetContext(g_Win32_Hwnd);
        if (!himc) {
            return;
        }

        COMPOSITIONFORM compForm{};
        compForm.dwStyle = CFS_FORCE_POSITION;
        compForm.ptCurrentPos.x = posX;
        compForm.ptCurrentPos.y = posY;
        ::ImmSetCompositionWindow(himc, &compForm);

        CANDIDATEFORM candForm{};
        candForm.dwIndex = WIN32_IME_CANDIDATE_INDEX;
        candForm.dwStyle = CFS_EXCLUDE;
        candForm.ptCurrentPos.x = posX;
        candForm.ptCurrentPos.y = posY + lineH;
        candForm.rcArea.left = posX;
        candForm.rcArea.top = posY;
        candForm.rcArea.right = posX + WIN32_IME_EXCLUDE_MIN_WIDTH;
        candForm.rcArea.bottom = posY + lineH;
        if (!::ImmSetCandidateWindow(himc, &candForm)) {
            candForm.dwStyle = CFS_CANDIDATEPOS;
            ::ImmSetCandidateWindow(himc, &candForm);
        }

        ::ImmReleaseContext(g_Win32_Hwnd, himc);

        g_Win32_ImeLastAppliedPosX = posX;
        g_Win32_ImeLastAppliedPosY = posY;
        g_Win32_ImeLastAppliedLineHeight = lineH;
    }

    inline void Win32_UpdateImeOnWindowThread(bool forceUpdatePos = false) {
        if (!g_Win32_Hwnd || !::IsWindow(g_Win32_Hwnd) || !Win32_IsWindowThread()) {
            return;
        }

        const bool wantActive = g_Win32_ImeWantActive.load(std::memory_order_acquire);
        g_Win32_ImeNeedUpdateOnWindowThread.store(false, std::memory_order_release);

        if (wantActive) {
            const bool newlyActivated = !g_Win32_ImeOverrideActive;

            // 仅在宿主确实绑定了禁用态 TSF DocumentMgr 时解除关联
            Win32_DetachTsfOnWindowThread();

            if (!g_Win32_ImeOverrideActive) {
                HIMC cur = ::ImmGetContext(g_Win32_Hwnd);
                if (cur) {
                    g_Win32_ImeHadOriginalContext = true;
                    g_Win32_ImeForcedEnable = false;
                    ::ImmReleaseContext(g_Win32_Hwnd, cur);
                }
                else {
                    g_Win32_ImeHadOriginalContext = false;
                    g_Win32_ImeForcedEnable = true;
                    ::ImmAssociateContextEx(g_Win32_Hwnd, nullptr, IACE_DEFAULT);
                    HIMC check = ::ImmGetContext(g_Win32_Hwnd);
                    if (check) {
                        ::ImmReleaseContext(g_Win32_Hwnd, check);
                    }
                    else {
                        if (!g_Win32_ImeCreatedContext) {
                            g_Win32_ImeCreatedContext = ::ImmCreateContext();
                        }
                        if (g_Win32_ImeCreatedContext) {
                            ::ImmAssociateContext(g_Win32_Hwnd, g_Win32_ImeCreatedContext);
                        }
                    }
                }
                g_Win32_ImeOverrideActive = true;
                g_Win32_ImeLastAppliedPosX = WIN32_IME_POS_UNSET;
                g_Win32_ImeLastAppliedPosY = WIN32_IME_POS_UNSET;
                g_Win32_ImeLastAppliedLineHeight = WIN32_IME_POS_UNSET;
            }
            else if (g_Win32_ImeForcedEnable) {
                HIMC cur = ::ImmGetContext(g_Win32_Hwnd);
                if (cur) {
                    ::ImmReleaseContext(g_Win32_Hwnd, cur);
                }
                else {
                    ::ImmAssociateContextEx(g_Win32_Hwnd, nullptr, IACE_DEFAULT);
                    HIMC check = ::ImmGetContext(g_Win32_Hwnd);
                    if (check) {
                        ::ImmReleaseContext(g_Win32_Hwnd, check);
                    }
                    else {
                        if (!g_Win32_ImeCreatedContext) {
                            g_Win32_ImeCreatedContext = ::ImmCreateContext();
                        }
                        if (g_Win32_ImeCreatedContext) {
                            ::ImmAssociateContext(g_Win32_Hwnd, g_Win32_ImeCreatedContext);
                        }
                    }
                }
            }

            if (newlyActivated && g_Win32_ImeForcedEnable) {
                HWND fg = ::GetForegroundWindow();
                if (fg == g_Win32_Hwnd || ::IsChild(fg, g_Win32_Hwnd)) {
                    Win32_DefWindowProc(g_Win32_Hwnd, WM_IME_SETCONTEXT, TRUE, ISC_SHOWUIALL);
                }
            }

            Win32_UpdateImePositionOnWindowThread(forceUpdatePos);
        }
        else {
            g_Win32_ImeComposing = false;
            if (g_Win32_ImeOverrideActive) {
                HIMC himc = ::ImmGetContext(g_Win32_Hwnd);
                if (himc) {
                    ::ImmNotifyIME(himc, NI_COMPOSITIONSTR, CPS_CANCEL, 0);
                    ::ImmReleaseContext(g_Win32_Hwnd, himc);
                }

                if (g_Win32_ImeForcedEnable && !g_Win32_ImeHadOriginalContext) {
                    ::ImmAssociateContext(g_Win32_Hwnd, nullptr);
                }
                if (g_Win32_ImeCreatedContext) {
                    ::ImmDestroyContext(g_Win32_ImeCreatedContext);
                    g_Win32_ImeCreatedContext = nullptr;
                }

                Win32_RestoreTsfOnWindowThread();

                g_Win32_ImeOverrideActive = false;
                g_Win32_ImeForcedEnable = false;
                g_Win32_ImeHadOriginalContext = false;
                g_Win32_ImeLastAppliedPosX = WIN32_IME_POS_UNSET;
                g_Win32_ImeLastAppliedPosY = WIN32_IME_POS_UNSET;
                g_Win32_ImeLastAppliedLineHeight = WIN32_IME_POS_UNSET;
            }
        }
    }

    inline bool Win32_IsFullVirtualScreenRect(const RECT& rc) {
        int vx = ::GetSystemMetrics(SM_XVIRTUALSCREEN);
        int vy = ::GetSystemMetrics(SM_YVIRTUALSCREEN);
        int vw = ::GetSystemMetrics(SM_CXVIRTUALSCREEN);
        int vh = ::GetSystemMetrics(SM_CYVIRTUALSCREEN);
        if (vw <= 0 || vh <= 0) {
            vw = ::GetSystemMetrics(SM_CXSCREEN);
            vh = ::GetSystemMetrics(SM_CYSCREEN);
            vx = 0;
            vy = 0;
        }
        return rc.left <= vx && rc.top <= vy && rc.right >= vx + vw && rc.bottom >= vy + vh;
    }

    inline LPCTSTR Win32_GetCursorResource(ShadowMouseCursor cursor) {
        switch (cursor) {
        case ShadowMouseCursor_Arrow:      return IDC_ARROW;
        case ShadowMouseCursor_TextInput:  return IDC_IBEAM;
        case ShadowMouseCursor_ResizeAll:  return IDC_SIZEALL;
        case ShadowMouseCursor_ResizeEW:   return IDC_SIZEWE;
        case ShadowMouseCursor_ResizeNS:   return IDC_SIZENS;
        case ShadowMouseCursor_ResizeNESW: return IDC_SIZENESW;
        case ShadowMouseCursor_ResizeNWSE: return IDC_SIZENWSE;
        case ShadowMouseCursor_Hand:       return IDC_HAND;
        case ShadowMouseCursor_NotAllowed: return IDC_NO;
        default:                           return IDC_ARROW;
        }
    }

    inline void Win32_RestoreOnWindowThread() {
        if (!g_Win32_NeedRestoreOnWindowThread.load(std::memory_order_acquire)) {
            return;
        }
        if (g_Win32_Hwnd && !Win32_IsWindowThread()) {
            return;
        }

        if (g_Win32_HasSavedWindowThreadState) {
            for (int i = 0; i < WIN32_MAX_SHOW_CURSOR_STEPS && g_Win32_RealDisplayCount < g_Win32_SavedGameDisplayCount; ++i) {
                g_Win32_RealDisplayCount = Win32_RealShowCursor(TRUE);
            }
            for (int i = 0; i < WIN32_MAX_SHOW_CURSOR_STEPS && g_Win32_RealDisplayCount > g_Win32_SavedGameDisplayCount; ++i) {
                g_Win32_RealDisplayCount = Win32_RealShowCursor(FALSE);
            }
            Win32_RealSetCursor(g_Win32_SavedGameCursor);
            g_Win32_HasSavedWindowThreadState = false;
        }

        g_Win32_NeedRestoreOnWindowThread.store(false, std::memory_order_release);
    }

    // 更新鼠标光标样式与可见性（与 Dear ImGui 逻辑一致）
    inline bool Win32_UpdateMouseCursor() {
        ShadowIO& io = Shadow::GetIO();
        if (io.ConfigFlags & ShadowConfigFlags_NoMouseCursorChange) {
            Win32_RestoreOnWindowThread();
            return false;
        }

        if (g_Win32_Hwnd && !Win32_IsWindowThread()) {
            return false;
        }

        if (!g_Win32_HasSavedWindowThreadState) {
            g_Win32_SavedGameCursor = ::GetCursor();
            int afterTrue = Win32_RealShowCursor(TRUE);
            Win32_RealShowCursor(FALSE);
            int currentCount = afterTrue - 1;
            g_Win32_RealDisplayCount = currentCount;
            g_Win32_SavedGameDisplayCount = currentCount;
            g_Win32_HasSavedWindowThreadState = true;
        }

        ShadowMouseCursor cursor = io.MouseDrawCursor ? ShadowMouseCursor_None : Shadow::GetMouseCursor();
        if (cursor == ShadowMouseCursor_None) {
            // 隐藏操作系统鼠标光标（同时确保显示计数 < 0 且句柄置空，防止出现双光标）
            for (int i = 0; i < WIN32_MAX_SHOW_CURSOR_STEPS && g_Win32_RealDisplayCount >= 0; ++i) {
                g_Win32_RealDisplayCount = Win32_RealShowCursor(FALSE);
            }
            Win32_RealSetCursor(nullptr);
        }
        else {
            // 显示并切换对应的操作系统鼠标光标样式
            for (int i = 0; i < WIN32_MAX_SHOW_CURSOR_STEPS && g_Win32_RealDisplayCount < 0; ++i) {
                g_Win32_RealDisplayCount = Win32_RealShowCursor(TRUE);
            }
            Win32_RealSetCursor(::LoadCursor(nullptr, Win32_GetCursorResource(cursor)));
        }
        return true;
    }

    inline void Win32_SetCursorOverrideEnabled(bool enabled) {
        bool wasActive = g_Win32_CursorOverrideActive.load(std::memory_order_acquire);
        if (enabled == wasActive) {
            return;
        }

        if (enabled) {
            g_Win32_NeedRestoreOnWindowThread.store(false, std::memory_order_release);
            g_Win32_CursorOverrideActive.store(true, std::memory_order_release);

            if (!g_Win32_HasSavedClipState) {
                RECT curClip{};
                if (Win32_RealGetClipCursor(&curClip)) {
                    g_Win32_SavedGameClipRect = curClip;
                    g_Win32_GameWantsClip = !Win32_IsFullVirtualScreenRect(curClip);
                }
                g_Win32_HasSavedClipState = true;
            }
            Win32_RealClipCursor(nullptr);

            if (!g_Win32_Hwnd || Win32_IsWindowThread()) {
                Win32_UpdateMouseCursor();
            }
            else if (::IsWindow(g_Win32_Hwnd)) {
                ::PostMessageW(g_Win32_Hwnd, WM_SETCURSOR, reinterpret_cast<WPARAM>(g_Win32_Hwnd), MAKELPARAM(HTCLIENT, WM_MOUSEMOVE));
            }
        }
        else {
            g_Win32_CursorOverrideActive.store(false, std::memory_order_release);

            if (g_Win32_HasSavedClipState) {
                Win32_RealClipCursor(g_Win32_GameWantsClip ? &g_Win32_SavedGameClipRect : nullptr);
                g_Win32_HasSavedClipState = false;
                g_Win32_GameWantsClip = false;
            }

            g_Win32_NeedRestoreOnWindowThread.store(true, std::memory_order_release);
            if (!g_Win32_Hwnd || Win32_IsWindowThread()) {
                Win32_RestoreOnWindowThread();
            }
            else if (::IsWindow(g_Win32_Hwnd)) {
                ::PostMessageW(g_Win32_Hwnd, WM_SETCURSOR, reinterpret_cast<WPARAM>(g_Win32_Hwnd), MAKELPARAM(HTCLIENT, WM_MOUSEMOVE));
            }
        }
    }

    // 供外部 Hook 调用的 Win32 光标 API 代理函数
    inline HCURSOR Win32_HookedSetCursor(HCURSOR hCursor) {
        if (!Win32_IsInInternalCursorCall()) {
            if (g_Win32_NeedRestoreOnWindowThread.load(std::memory_order_acquire) && Win32_IsWindowThread()) {
                Win32_RestoreOnWindowThread();
            }
            if (g_Win32_CursorOverrideActive.load(std::memory_order_acquire)) {
                if (Win32_IsWindowThread()) {
                    HCURSOR prev = g_Win32_SavedGameCursor;
                    g_Win32_SavedGameCursor = hCursor;
                    return prev;
                }
                return g_Win32_SavedGameCursor;
            }
        }
        return g_Win32_OrigSetCursor ? g_Win32_OrigSetCursor(hCursor) : ::SetCursor(hCursor);
    }

    inline int Win32_HookedShowCursor(BOOL bShow) {
        if (!Win32_IsInInternalCursorCall() && Win32_IsWindowThread()) {
            if (g_Win32_NeedRestoreOnWindowThread.load(std::memory_order_acquire)) {
                Win32_RestoreOnWindowThread();
            }
            if (g_Win32_CursorOverrideActive.load(std::memory_order_acquire)) {
                if (!g_Win32_HasSavedWindowThreadState) {
                    int afterTrue = Win32_RealShowCursor(TRUE);
                    Win32_RealShowCursor(FALSE);
                    int currentCount = afterTrue - 1;
                    g_Win32_RealDisplayCount = currentCount;
                    g_Win32_SavedGameDisplayCount = currentCount;
                    g_Win32_HasSavedWindowThreadState = true;
                }

                // 限制虚拟计数在 [-1, 0] 之间变化，防止游戏每帧调用 ShowCursor(FALSE) 造成计数无限漂移
                if (bShow) {
                    if (g_Win32_SavedGameDisplayCount < 0) {
                        ++g_Win32_SavedGameDisplayCount;
                    }
                }
                else {
                    if (g_Win32_SavedGameDisplayCount >= 0) {
                        --g_Win32_SavedGameDisplayCount;
                    }
                }
                return g_Win32_SavedGameDisplayCount;
            }
        }
        return g_Win32_OrigShowCursor ? g_Win32_OrigShowCursor(bShow) : ::ShowCursor(bShow);
    }

    inline BOOL Win32_HookedClipCursor(const RECT* lpRect) {
        if (!Win32_IsInInternalCursorCall() && g_Win32_CursorOverrideActive.load(std::memory_order_acquire)) {
            if (lpRect) {
                g_Win32_SavedGameClipRect = *lpRect;
                g_Win32_GameWantsClip = !Win32_IsFullVirtualScreenRect(*lpRect);
            }
            else {
                g_Win32_GameWantsClip = false;
            }
            g_Win32_HasSavedClipState = true;
            return TRUE;
        }
        return g_Win32_OrigClipCursor ? g_Win32_OrigClipCursor(lpRect) : ::ClipCursor(lpRect);
    }

    inline BOOL Win32_HookedSetCursorPos(int X, int Y) {
        if (!Win32_IsInInternalCursorCall() && g_Win32_CursorOverrideActive.load(std::memory_order_acquire)) {
            return TRUE;
        }
        return g_Win32_OrigSetCursorPos ? g_Win32_OrigSetCursorPos(X, Y) : ::SetCursorPos(X, Y);
    }

    inline void Win32_UpdateMouseData() {
        if (!g_Win32_Hwnd || !::IsWindow(g_Win32_Hwnd)) {
            return;
        }

        HWND focusedWindow = ::GetForegroundWindow();
        if (focusedWindow == g_Win32_Hwnd || ::IsChild(focusedWindow, g_Win32_Hwnd)) {
            POINT pos{};
            if (::GetCursorPos(&pos) && ::ScreenToClient(g_Win32_Hwnd, &pos)) {
                Shadow::AddMousePosEvent(static_cast<float>(pos.x), static_cast<float>(pos.y));
            }
        }
    }

    inline bool Win32_Init(HWND hWnd) {
        if (g_Win32_CursorOverrideActive.load(std::memory_order_acquire)) {
            Win32_SetCursorOverrideEnabled(false);
        }

        g_Win32_Hwnd = hWnd;
        g_Win32_WindowThreadId = (hWnd && ::IsWindow(hWnd)) ? ::GetWindowThreadProcessId(hWnd, nullptr) : 0;
        ::QueryPerformanceFrequency(&g_Win32_PerfFrequency);
        ::QueryPerformanceCounter(&g_Win32_PerfCounter);
        g_Win32_Time = 0.0;

        g_Win32_StartPerfCounter = g_Win32_PerfCounter;
        g_Win32_ContextPerfCounters.clear();
        g_Win32_ImeOwnerCtx = nullptr;
        g_Win32_CursorOwnerCtx = nullptr;

        g_Win32_LastMouseCursor = ShadowMouseCursor_COUNT;
        g_Win32_HasSavedWindowThreadState = false;
        g_Win32_HasSavedClipState = false;
        g_Win32_NeedRestoreOnWindowThread.store(false, std::memory_order_release);

        g_Win32_ImeWantActive.store(false, std::memory_order_release);
        g_Win32_ImeNeedUpdateOnWindowThread.store(false, std::memory_order_release);
        g_Win32_ImePosX.store(0, std::memory_order_release);
        g_Win32_ImePosY.store(0, std::memory_order_release);
        g_Win32_ImeLineHeight.store(0, std::memory_order_release);
        g_Win32_ImeOverrideActive = false;
        g_Win32_ImeHadOriginalContext = false;
        g_Win32_ImeForcedEnable = false;
        g_Win32_ImeComposing = false;
        g_Win32_ImeCreatedContext = nullptr;
        g_Win32_ImeLastAppliedPosX = WIN32_IME_POS_UNSET;
        g_Win32_ImeLastAppliedPosY = WIN32_IME_POS_UNSET;
        g_Win32_ImeLastAppliedLineHeight = WIN32_IME_POS_UNSET;
        g_Win32_AnsiLeadByte = 0;
        if (g_Win32_TsfSavedDocMgr) {
            g_Win32_TsfSavedDocMgr->Release();
            g_Win32_TsfSavedDocMgr = nullptr;
        }
        g_Win32_TsfFocusDetached = false;

        Win32_RegisterPlatformCallbacks();

        ShadowIO& io = Shadow::GetIO();
        io.BackendPlatform = BackendPlatform::Win32;
        io.PlatformHandle = hWnd;

        return hWnd != nullptr;
    }

    inline bool Win32_InitWithHandle(void* nativeWindowHandle) {
        return Win32_Init(static_cast<HWND>(nativeWindowHandle));
    }

    inline void Win32_Shutdown() {
        Win32_SetCursorOverrideEnabled(false);

        g_Win32_ImeWantActive.store(false, std::memory_order_release);
        g_Win32_ImeNeedUpdateOnWindowThread.store(false, std::memory_order_release);
        if (g_Win32_Hwnd && ::IsWindow(g_Win32_Hwnd) && Win32_IsWindowThread()) {
            Win32_UpdateImeOnWindowThread();
        }
        else {
            if (g_Win32_ImeCreatedContext) {
                ::ImmDestroyContext(g_Win32_ImeCreatedContext);
                g_Win32_ImeCreatedContext = nullptr;
            }
            if (g_Win32_TsfSavedDocMgr) {
                g_Win32_TsfSavedDocMgr->Release();
                g_Win32_TsfSavedDocMgr = nullptr;
            }
            g_Win32_TsfFocusDetached = false;
            g_Win32_ImeOverrideActive = false;
            g_Win32_ImeForcedEnable = false;
            g_Win32_ImeHadOriginalContext = false;
        }
        g_Win32_ImeComposing = false;
        g_Win32_ImeLastAppliedPosX = WIN32_IME_POS_UNSET;
        g_Win32_ImeLastAppliedPosY = WIN32_IME_POS_UNSET;
        g_Win32_ImeLastAppliedLineHeight = WIN32_IME_POS_UNSET;
        g_Win32_AnsiLeadByte = 0;

        if (GuiContext* ctx = Shadow::GetCurrentContext()) {
            if (ctx->SetClipboardTextCallback == &Win32_SetClipboardText) {
                ctx->SetClipboardTextCallback = nullptr;
            }
            if (ctx->GetClipboardTextCallback == &Win32_GetClipboardText) {
                ctx->GetClipboardTextCallback = nullptr;
            }
        }
        g_Win32_ContextPerfCounters.clear();
        g_Win32_ImeOwnerCtx = nullptr;
        g_Win32_CursorOwnerCtx = nullptr;

        ShadowIO& io = Shadow::GetIO();
        io.BackendPlatform = BackendPlatform::None;
        io.PlatformHandle = nullptr;

        g_Win32_Hwnd = nullptr;
        g_Win32_WindowThreadId = 0;
        g_Win32_LastMouseCursor = ShadowMouseCursor_COUNT;
        g_Win32_HasSavedWindowThreadState = false;
        g_Win32_HasSavedClipState = false;
        g_Win32_NeedRestoreOnWindowThread.store(false, std::memory_order_release);
    }

    inline void Win32_NewFrame() {
        GuiContext* ctx = Shadow::GetCurrentContext();
        if (!ctx) {
            return;
        }

        Win32_RegisterPlatformCallbacks();

        double dt = 0.0;
        if (g_Win32_PerfFrequency.QuadPart > 0) {
            LARGE_INTEGER currentCounter;
            ::QueryPerformanceCounter(&currentCounter);
            const double freq = static_cast<double>(g_Win32_PerfFrequency.QuadPart);
            g_Win32_Time = static_cast<double>(currentCounter.QuadPart - g_Win32_StartPerfCounter.QuadPart) / freq;

            auto it = g_Win32_ContextPerfCounters.find(ctx);
            if (it == g_Win32_ContextPerfCounters.end() || ctx->FrameCount == 0) {
                g_Win32_ContextPerfCounters[ctx] = currentCounter;
                dt = 0.0;
            }
            else {
                dt = static_cast<double>(currentCounter.QuadPart - it->second.QuadPart) / freq;
                it->second = currentCounter;
            }
            g_Win32_PerfCounter = currentCounter;
        }

        RECT rect{ 0, 0, 0, 0 };
        if (g_Win32_Hwnd) {
            ::GetClientRect(g_Win32_Hwnd, &rect);
        }

        ShadowIO& io = ctx->IO;
        io.DisplaySize = { static_cast<float>(rect.right - rect.left), static_cast<float>(rect.bottom - rect.top) };
        io.DeltaTime = static_cast<float>(dt);
        io.BackendPlatform = BackendPlatform::Win32;
        io.PlatformHandle = g_Win32_Hwnd;

        ctx->RealTimeSeconds = g_Win32_Time;
        ctx->DeltaTime = dt;

        Win32_UpdateMouseData();

        const Shadow::PlatformImeData& imeData = ctx->ImeData;
        const bool wantIme = imeData.WantVisible && (ctx->ActiveInputId != 0);
        if (wantIme) {
            g_Win32_ImeOwnerCtx = ctx;
        }
        else if (g_Win32_ImeOwnerCtx == ctx) {
            g_Win32_ImeOwnerCtx = nullptr;
        }

        if (wantIme || g_Win32_ImeOwnerCtx == nullptr) {
            const LONG imePosX = static_cast<LONG>(imeData.InputPos.x);
            const LONG imePosY = static_cast<LONG>(imeData.InputPos.y);
            const LONG imeLineH = static_cast<LONG>(imeData.InputLineHeight);

            const bool prevWantIme = g_Win32_ImeWantActive.exchange(wantIme, std::memory_order_acq_rel);
            const LONG prevPosX = g_Win32_ImePosX.exchange(imePosX, std::memory_order_acq_rel);
            const LONG prevPosY = g_Win32_ImePosY.exchange(imePosY, std::memory_order_acq_rel);
            const LONG prevLineH = g_Win32_ImeLineHeight.exchange(imeLineH, std::memory_order_acq_rel);

            const bool imeStateChanged = (wantIme != prevWantIme);
            const bool imePosChanged = wantIme && (imePosX != prevPosX || imePosY != prevPosY || imeLineH != prevLineH);

            if (imeStateChanged || imePosChanged) {
                g_Win32_ImeNeedUpdateOnWindowThread.store(true, std::memory_order_release);
                if (!g_Win32_Hwnd || Win32_IsWindowThread()) {
                    Win32_UpdateImeOnWindowThread();
                }
                else if (imeStateChanged && ::IsWindow(g_Win32_Hwnd)) {
                    ::PostMessageW(g_Win32_Hwnd, WM_NULL, 0, 0);
                }
            }
        }

        if (io.ConfigFlags & ShadowConfigFlags_NoMouseCursorChange) {
            if (g_Win32_CursorOwnerCtx == ctx) {
                g_Win32_CursorOwnerCtx = nullptr;
            }
            if (g_Win32_CursorOwnerCtx == nullptr) {
                g_Win32_LastMouseCursor = ShadowMouseCursor_COUNT;
                Win32_SetCursorOverrideEnabled(false);
            }
        }
        else {
            g_Win32_CursorOwnerCtx = ctx;
            Win32_SetCursorOverrideEnabled(true);

            ShadowMouseCursor mouseCursor = io.MouseDrawCursor ? ShadowMouseCursor_None : Shadow::GetMouseCursor();
            bool cursorChanged = (g_Win32_LastMouseCursor != mouseCursor);
            if (cursorChanged) {
                g_Win32_LastMouseCursor = mouseCursor;
                if (!g_Win32_Hwnd || Win32_IsWindowThread()) {
                    Win32_UpdateMouseCursor();
                }
                else if (::IsWindow(g_Win32_Hwnd)) {
                    ::PostMessageW(g_Win32_Hwnd, WM_SETCURSOR, reinterpret_cast<WPARAM>(g_Win32_Hwnd), MAKELPARAM(HTCLIENT, WM_MOUSEMOVE));
                }
            }
        }
    }

    inline bool Win32_IsHotkeyRegistered(WPARAM wParam, LPARAM lParam = 0) {
        if (wParam == VK_SHIFT) {
            return Shadow::IsHotkeyRegistered(ShadowKey_LeftShift) || Shadow::IsHotkeyRegistered(ShadowKey_RightShift);
        }
        if (wParam == VK_CONTROL) {
            return Shadow::IsHotkeyRegistered(ShadowKey_LeftCtrl) || Shadow::IsHotkeyRegistered(ShadowKey_RightCtrl);
        }
        if (wParam == VK_MENU) {
            return Shadow::IsHotkeyRegistered(ShadowKey_LeftAlt) || Shadow::IsHotkeyRegistered(ShadowKey_RightAlt);
        }
        return Shadow::IsHotkeyRegistered(Win32_VirtualKeyToShadowKey(wParam, lParam));
    }

    // 处理全局热键输入（菜单关闭时也需要调用）
    inline bool Win32_ProcessGlobalHotkeys(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
        (void)hwnd;
        Win32_RestoreOnWindowThread();

        if (uMsg == WM_KEYDOWN || uMsg == WM_SYSKEYDOWN) {
            ShadowKey key = Win32_VirtualKeyToShadowKey(wParam, lParam);
            if (Shadow::IsHotkeyRegistered(key)) {
                bool isRepeat = (lParam & WIN32_KEY_PREV_DOWN_MASK) != 0;
                Shadow::AddKeyEvent(key, true, isRepeat);
                return true;
            }
        }
        else if (uMsg == WM_KEYUP || uMsg == WM_SYSKEYUP) {
            ShadowKey key = Win32_VirtualKeyToShadowKey(wParam, lParam);
            if (Shadow::IsHotkeyRegistered(key)) {
                Shadow::AddKeyEvent(key, false);
                return true;
            }
        }
        return false;
    }

    inline LRESULT Win32_Input(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
        Win32_RestoreOnWindowThread();
        if (g_Win32_ImeNeedUpdateOnWindowThread.load(std::memory_order_acquire)) {
            Win32_UpdateImeOnWindowThread();
        }

        switch (uMsg) {
        case WM_MOUSEWHEEL: {
            short zDelta = static_cast<short>(HIWORD(wParam));
            Shadow::AddMouseWheelEvent(static_cast<float>(zDelta) / WIN32_MOUSE_WHEEL_DELTA);
            break;
        }
        case WM_MOUSEMOVE:
            Shadow::AddMousePosEvent(
                static_cast<float>(static_cast<short>(LOWORD(lParam))),
                static_cast<float>(static_cast<short>(HIWORD(lParam)))
            );
            break;
        case WM_LBUTTONDBLCLK:
        case WM_LBUTTONDOWN:
            Shadow::AddMouseButtonEvent(ShadowMouseButton_Left, true);
            break;
        case WM_LBUTTONUP:
            Shadow::AddMouseButtonEvent(ShadowMouseButton_Left, false);
            break;
        case WM_RBUTTONDBLCLK:
        case WM_RBUTTONDOWN:
            Shadow::AddMouseButtonEvent(ShadowMouseButton_Right, true);
            break;
        case WM_RBUTTONUP:
            Shadow::AddMouseButtonEvent(ShadowMouseButton_Right, false);
            break;
        case WM_MBUTTONDBLCLK:
        case WM_MBUTTONDOWN:
            Shadow::AddMouseButtonEvent(ShadowMouseButton_Middle, true);
            break;
        case WM_MBUTTONUP:
            Shadow::AddMouseButtonEvent(ShadowMouseButton_Middle, false);
            break;
        case WM_XBUTTONDBLCLK:
        case WM_XBUTTONDOWN: {
            ShadowMouseButton btn = (HIWORD(wParam) == XBUTTON1) ? 3 : 4;
            Shadow::AddMouseButtonEvent(btn, true);
            break;
        }
        case WM_XBUTTONUP: {
            ShadowMouseButton btn = (HIWORD(wParam) == XBUTTON1) ? 3 : 4;
            Shadow::AddMouseButtonEvent(btn, false);
            break;
        }
        case WM_INPUTLANGCHANGE:
            g_Win32_AnsiLeadByte = 0;
            if (GuiContext* ctx = Shadow::GetCurrentContext()) {
                ctx->InputPendingSurrogate = 0;
            }
            break;
        case WM_SETFOCUS:
            if (g_Win32_ImeWantActive.load(std::memory_order_acquire) && g_Win32_Hwnd && ::IsWindow(g_Win32_Hwnd)) {
                g_Win32_ImeNeedUpdateOnWindowThread.store(true, std::memory_order_release);
                ::PostMessageW(g_Win32_Hwnd, WM_NULL, 0, 0);
            }
            break;
        case WM_IME_SETCONTEXT:
            Win32_UpdateImeOnWindowThread(true);
            break;
        case WM_IME_STARTCOMPOSITION:
            g_Win32_ImeComposing = true;
            Win32_UpdateImePositionOnWindowThread(true);
            break;
        case WM_IME_COMPOSITION:
            Win32_UpdateImePositionOnWindowThread(true);
            break;
        case WM_IME_ENDCOMPOSITION:
            g_Win32_ImeComposing = false;
            break;
        case WM_KILLFOCUS:
            g_Win32_ImeComposing = false;
            g_Win32_AnsiLeadByte = 0;
            if (GuiContext* ctx = Shadow::GetCurrentContext()) {
                ctx->InputPendingSurrogate = 0;
            }
            break;
        case WM_CHAR: {
            // 放行可打印字符，供 Slider 和 InputText 直接录入
            if (::IsWindowUnicode(hwnd)) {
                if (wParam > 0 && wParam < WIN32_UTF16_CODEUNIT_MAX) {
                    Shadow::AddInputCharacterUTF16(static_cast<unsigned short>(wParam));
                }
                else if (wParam >= WIN32_UTF16_CODEUNIT_MAX) {
                    Shadow::AddInputCharacter(static_cast<unsigned int>(wParam));
                }
            }
            else {
                unsigned char ch = static_cast<unsigned char>(wParam & WIN32_BYTE_MASK);
                if (g_Win32_AnsiLeadByte != 0) {
                    char mb[2] = { g_Win32_AnsiLeadByte, static_cast<char>(ch) };
                    g_Win32_AnsiLeadByte = 0;
                    wchar_t wbuf[2] = {};
                    int count = ::MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, mb, 2, wbuf, 2);
                    for (int i = 0; i < count; ++i) {
                        Shadow::AddInputCharacterUTF16(static_cast<unsigned short>(wbuf[i]));
                    }
                }
                else if (ch < WIN32_ANSI_BYTE_MAX) {
                    Shadow::AddInputCharacter(static_cast<unsigned int>(ch));
                }
                else if (::IsDBCSLeadByte(ch)) {
                    g_Win32_AnsiLeadByte = static_cast<char>(ch);
                }
                else {
                    char mb = static_cast<char>(ch);
                    wchar_t wch = 0;
                    if (::MultiByteToWideChar(CP_ACP, MB_PRECOMPOSED, &mb, 1, &wch, 1) > 0) {
                        Shadow::AddInputCharacterUTF16(static_cast<unsigned short>(wch));
                    }
                }
            }
            return 0;
        }
        case WM_UNICHAR: {
            if (wParam == UNICODE_NOCHAR) {
                return TRUE;
            }
            Shadow::AddInputCharacter(static_cast<unsigned int>(wParam));
            return 0;
        }
        case WM_KEYDOWN:
        case WM_SYSKEYDOWN: {
            if (wParam == VK_PROCESSKEY || g_Win32_ImeComposing) {
                if (GuiContext* ctx = Shadow::GetCurrentContext(); ctx && ctx->ActiveInputId != 0) return 0;
                break;
            }
            ShadowKey key = Win32_VirtualKeyToShadowKey(wParam, lParam);
            if (key != ShadowKey_None) {
                if (!Shadow::IsHotkeyRegistered(key)) {
                    bool isRepeat = (lParam & WIN32_KEY_PREV_DOWN_MASK) != 0;
                    if (Shadow::AddKeyEvent(key, true, isRepeat)) return 0;
                }
            }
            if (GuiContext* ctx = Shadow::GetCurrentContext(); ctx && ctx->ActiveInputId != 0) return 0;
            break;
        }
        case WM_KEYUP:
        case WM_SYSKEYUP: {
            ShadowKey key = Win32_VirtualKeyToShadowKey(wParam, lParam);
            if (key != ShadowKey_None) {
                if (!Shadow::IsHotkeyRegistered(key)) {
                    Shadow::AddKeyEvent(key, false);
                }
            }
            if (GuiContext* ctx = Shadow::GetCurrentContext(); ctx && ctx->ActiveInputId != 0) return 0;
            break;
        }
        case WM_SETCURSOR:
            if (LOWORD(lParam) == HTCLIENT && Win32_UpdateMouseCursor()) {
                return 1;
            }
            return 0;
        }
        return 0;
    }
} // namespace Shadow

#if defined(SHADOW_USE_UE_NATIVE) || defined(WITH_ENGINE)
#include "Windows/HideWindowsPlatformTypes.h"
#endif