#include "ZClientViewport.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "RHI.h"
#include "GameFramework/PlayerController.h"

// 引入 Shadow Gui Native 后端、Win32 平台后端与字体文件
#include "Shadow-Gui/src/Backend_Native.h"
#include "Shadow-Gui/src/Platform_Win32.h"
#include "Shadow-Gui/misc/fonts/CangErShuYuanTi_W03.h"

// 常量配置
namespace ViewportConfig {
    static const FKey MENU_TOGGLE_KEY = EKeys::F1;
    constexpr float FPS_UPDATE_INTERVAL = 1.0f;
    constexpr float DELTA_UPDATE_INTERVAL = 0.05f;
    constexpr float STATS_POS_X = 25.0f;
    constexpr float STATS_POS_Y = 25.0f;
    constexpr int32 STATS_FONT_SIZE = 20;
    constexpr float MENU_FONT_SCALE = 1.f;
    constexpr int32 INVALID_CURSOR_CACHE = -2;
}

void UZClientViewport::BeginDestroy() {
    Shadow::Win32_Shutdown();
    Super::BeginDestroy();
}

void UZClientViewport::EnsureWin32BackendInitialized() {
    TSharedPtr<SWindow> WindowPtr = GetWindow();
    if (WindowPtr.IsValid() && WindowPtr->GetNativeWindow().IsValid()) {
        void* WindowHandle = WindowPtr->GetNativeWindow()->GetOSWindowHandle();
        if (WindowHandle && Shadow::GetIO().PlatformHandle != WindowHandle) {
            Shadow::Win32_InitWithHandle(WindowHandle);
        }
    }
}

EMouseCursor::Type UZClientViewport::GetCursor(FViewport* InViewport, int32 X, int32 Y) {
    if (bShowMenu) {
        Shadow::ShadowIO& IO = Shadow::GetIO();
        if (IO.MouseDrawCursor) {
            return EMouseCursor::None;
        }

        switch (CurrentShadowCursorType) {
        case Shadow::ShadowMouseCursor_None:       return EMouseCursor::None;
        case Shadow::ShadowMouseCursor_Arrow:      return EMouseCursor::Default;
        case Shadow::ShadowMouseCursor_TextInput:  return EMouseCursor::TextEditBeam;
        case Shadow::ShadowMouseCursor_ResizeAll:  return EMouseCursor::CardinalCross;
        case Shadow::ShadowMouseCursor_ResizeNS:   return EMouseCursor::ResizeUpDown;
        case Shadow::ShadowMouseCursor_ResizeEW:   return EMouseCursor::ResizeLeftRight;
        case Shadow::ShadowMouseCursor_ResizeNESW: return EMouseCursor::ResizeSouthWest;
        case Shadow::ShadowMouseCursor_ResizeNWSE: return EMouseCursor::ResizeSouthEast;
        case Shadow::ShadowMouseCursor_Hand:       return EMouseCursor::Hand;
        case Shadow::ShadowMouseCursor_NotAllowed: return EMouseCursor::SlashedCircle;
        default:                                   return EMouseCursor::Default;
        }
    }

    return Super::GetCursor(InViewport, X, Y);
}

void UZClientViewport::SetMenuVisible(bool bVisible) {
    bShowMenu = bVisible;
    CurrentShadowCursorType = Shadow::ShadowMouseCursor_Arrow;
    LastNotifiedSlateCursor = ViewportConfig::INVALID_CURSOR_CACHE;
    UpdateMouseCursorState();
    if (FSlateApplication::IsInitialized()) {
        FSlateApplication::Get().OnCursorSet();
    }
}

void UZClientViewport::UpdateMouseCursorState() {
    UWorld* CurrentWorld = GetWorld();
    if (!CurrentWorld) {
        return;
    }

    APlayerController* PC = CurrentWorld->GetFirstPlayerController();
    if (!PC){
        return;
    }

    PC->bShowMouseCursor = bShowMenu;
    PC->bEnableClickEvents = bShowMenu;
    PC->bEnableMouseOverEvents = bShowMenu;

    if (bShowMenu) {
        FInputModeGameAndUI InputMode;
        InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        InputMode.SetHideCursorDuringCapture(false);
        PC->SetInputMode(InputMode);
    } 
    else {
        FInputModeGameOnly InputMode;
        PC->SetInputMode(InputMode);
    }
}

void UZClientViewport::PostRender(UCanvas* Canvas) {
    Super::PostRender(Canvas);

    if (!Canvas || !GEngine) {
        return;
    }

    // 1. 获取单帧 DeltaSeconds
    float RealtimeDeltaSeconds = 0.0f;
    if (UWorld* CurrentWorld = GetWorld()) {
        RealtimeDeltaSeconds = CurrentWorld->GetDeltaSeconds();
    }
    else {
        RealtimeDeltaSeconds = FApp::GetDeltaTime();
    }

    // 2. 调度计时
    FPSTimer += RealtimeDeltaSeconds;
    FPSFrames++;
    if (FPSTimer >= ViewportConfig::FPS_UPDATE_INTERVAL) {
        CachedFPS = static_cast<float>(FPSFrames) / FPSTimer;
        FPSTimer = 0.0f;
        FPSFrames = 0;
    }

    DeltaTimer += RealtimeDeltaSeconds;
    if (DeltaTimer >= ViewportConfig::DELTA_UPDATE_INTERVAL) {
        CachedDeltaTime = RealtimeDeltaSeconds * 1000.0f;
        DeltaTimer = 0.0f;
    }

    uint32 RealtimeDrawCalls = GNumDrawCallsRHI[0];

    // 5. 接入 Windows 平台后端并执行 Shadow GUI 驱动与渲染 (传入当前视口以保证光标坐标 100% 精确跟踪)
    EnsureWin32BackendInitialized();

    // UE 原生环境下由 UZClientViewport::GetCursor 统一向 Slate 提供光标样式，禁止 Platform_Win32 直接与 Slate 抢占 ::SetCursor
    Shadow::GetIO().ConfigFlags |= Shadow::ShadowConfigFlags_NoMouseCursorChange;

    Shadow::Win32_NewFrame();
    Shadow::Native_NewFrame(Canvas, Viewport);
    Shadow::NewFrame();

    // 更新全局热键激活状态
    Shadow::UpdateAllHotkeyStates();

    // 加载自定义字体
    Shadow::ShadowFont font = Shadow::DefaultFont;

    // 3. 组装性能统计文本
    std::string PerfStatsText = std::format("FPS: {:.1f}\nDeltaTime: {:.3f} ms\nDrawCalls: {}", CachedFPS, CachedDeltaTime, RealtimeDrawCalls);

    // 4. 准备文本绘制项并渲染
    Shadow::GetBackgroundDrawList()->AddText(
        font,
        ViewportConfig::MENU_FONT_SCALE,
        { 0.f, 0.f, 0.f, 0.8f },
        { 0.f, 0.f, 0.f, 0.8f },
        { ViewportConfig::STATS_POS_X, ViewportConfig::STATS_POS_Y },
        { 1.f, 1.f, 1.f, 0.8f },
        PerfStatsText,
        true,
        false
    );

    if (bShowMenu) {
        // 仅在游戏侧擅自改写 bShowMouseCursor 时重新同步，避免每帧调用 SetInputMode 重置 Slate 光标状态
        if (UWorld* CurrentWorld = GetWorld()) {
            if (APlayerController* PC = CurrentWorld->GetFirstPlayerController()) {
                if (PC->bShowMouseCursor != bShowMenu) {
                    UpdateMouseCursorState();
                }
            }
        }
        Shadow::PushFont(font, ViewportConfig::MENU_FONT_SCALE);
        Shadow::PushTextPixelSnap();
        RenderShadowUI();
        Shadow::PopTextPixelSnap();
        Shadow::PopFont();
    }

    Shadow::Render();
    Shadow::Native_RenderDrawData(Shadow::GetDrawData());

    if (bShowMenu) {
        Shadow::ShadowMouseCursor ResolvedCursor = Shadow::GetIO().MouseDrawCursor ? Shadow::ShadowMouseCursor_None : Shadow::GetMouseCursor();
        CurrentShadowCursorType = static_cast<int32>(ResolvedCursor);

        if (LastNotifiedSlateCursor != CurrentShadowCursorType) {
            LastNotifiedSlateCursor = CurrentShadowCursorType;
            if (FSlateApplication::IsInitialized()) {
                FSlateApplication::Get().OnCursorSet();
            }
        }
    }
}

void UZClientViewport::RenderShadowUI() {
    Shadow::ShowDemoWindow();
}

bool UZClientViewport::InputKey(const FInputKeyEventArgs& EventArgs) {
    // 菜单开闭快捷键
    if (EventArgs.Key == ViewportConfig::MENU_TOGGLE_KEY && EventArgs.Event == IE_Pressed) {
        SetMenuVisible(!bShowMenu);
        return true;
    }

    // 调用 Native 后端统一输入处理函数
    if (Shadow::Native_InputKey(EventArgs, bShowMenu)) {
        return true;
    }

    return Super::InputKey(EventArgs);
}

bool UZClientViewport::InputAxis(FViewport* InViewport, FInputDeviceId InputDevice, FKey Key, float Delta, float DeltaTime, int32 NumSamples, bool bGamepad) {
    // 调用 Native 后端统一输入处理函数
    if (Shadow::Native_InputAxis(InViewport, InputDevice, Key, Delta, DeltaTime, NumSamples, bGamepad, bShowMenu)) {
        return true;
    }

    return Super::InputAxis(InViewport, InputDevice, Key, Delta, DeltaTime, NumSamples, bGamepad);
}

bool UZClientViewport::InputChar(FViewport* InViewport, int32 ControllerId, TCHAR Character) {
    // 调用 Native 后端统一输入处理函数
    if (Shadow::Native_InputChar(InViewport, ControllerId, Character, bShowMenu)) {
        return true;
    }

    return Super::InputChar(InViewport, ControllerId, Character);
}