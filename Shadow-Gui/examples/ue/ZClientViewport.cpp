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
    static const FKey SECONDARY_MENU_TOGGLE_KEY = EKeys::F2;
    constexpr float FPS_UPDATE_INTERVAL = 1.0f;
    constexpr float DELTA_UPDATE_INTERVAL = 0.05f;
    constexpr float STATS_POS_X = 25.0f;
    constexpr float STATS_POS_Y = 25.0f;
    constexpr int32 STATS_FONT_SIZE = 20;
    constexpr float MENU_FONT_SCALE = 1.f;
    constexpr int32 INVALID_CURSOR_CACHE = -2;
}

void UZClientViewport::BeginDestroy() {
    if (PrimaryCtx) {
        Shadow::SetCurrentContext(PrimaryCtx);
    }
    Shadow::Win32_Shutdown();
    Shadow::DestroyContext(SecondaryCtx);
    SecondaryCtx = nullptr;
    Shadow::DestroyContext(PrimaryCtx);
    PrimaryCtx = nullptr;
    Super::BeginDestroy();
}

void UZClientViewport::EnsureWin32BackendInitialized() {
    EnsureContextsInitialized();
    Shadow::SetCurrentContext(PrimaryCtx);

    TSharedPtr<SWindow> WindowPtr = GetWindow();
    if (WindowPtr.IsValid() && WindowPtr->GetNativeWindow().IsValid()) {
        void* WindowHandle = WindowPtr->GetNativeWindow()->GetOSWindowHandle();
        if (WindowHandle && Shadow::GetIO().PlatformHandle != WindowHandle) {
            Shadow::Win32_InitWithHandle(WindowHandle);
            Shadow::CopyBackendBindings(SecondaryCtx, PrimaryCtx);
        }
    }
}

void UZClientViewport::EnsureContextsInitialized() {
    if (!PrimaryCtx) {
        PrimaryCtx = Shadow::CreateContext();
    }
    if (!SecondaryCtx) {
        SecondaryCtx = Shadow::CreateContext(PrimaryCtx);
        Shadow::SetCurrentContext(SecondaryCtx);
        Shadow::StyleColorsAmethyst();
        Shadow::SetCurrentContext(PrimaryCtx);
    }
}

EMouseCursor::Type UZClientViewport::GetCursor(FViewport* InViewport, int32 X, int32 Y) {
    if (bShowMenu || bShowSecondaryMenu) {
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

void UZClientViewport::SetSecondaryMenuVisible(bool bVisible) {
    bShowSecondaryMenu = bVisible;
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

    const bool bAnyVisible = bShowMenu || bShowSecondaryMenu;

    PC->bShowMouseCursor = bAnyVisible;
    PC->bEnableClickEvents = bAnyVisible;
    PC->bEnableMouseOverEvents = bAnyVisible;

    if (bAnyVisible) {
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
    if (!PrimaryCtx) {
        return;
    }

    // ---- 上下文 1：主菜单与性能叠加文本 ----
    Shadow::SetCurrentContext(PrimaryCtx);

    // UE 原生环境下由 UZClientViewport::GetCursor 统一向 Slate 提供光标样式，禁止 Platform_Win32 直接与 Slate 抢占 ::SetCursor
    Shadow::GetIO().ConfigFlags |= Shadow::ShadowConfigFlags_NoMouseCursorChange;

    Shadow::Win32_NewFrame();
    Shadow::Native_NewFrame(Canvas, Viewport);
    Shadow::NewFrame();

    // 更新全局热键激活状态
    Shadow::UpdateAllHotkeyStates();

    // 加载自定义字体
    Shadow::ShadowFont font = PrimaryCtx->DefaultFont;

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

    const bool bAnyVisible = bShowMenu || bShowSecondaryMenu;
    if (bAnyVisible) {
        // 仅在游戏侧擅自改写 bShowMouseCursor 时重新同步，避免每帧调用 SetInputMode 重置 Slate 光标状态
        if (UWorld* CurrentWorld = GetWorld()) {
            if (APlayerController* PC = CurrentWorld->GetFirstPlayerController()) {
                if (PC->bShowMouseCursor != bAnyVisible) {
                    UpdateMouseCursorState();
                }
            }
        }
    }

    if (bShowMenu) {
        Shadow::PushFont(font, ViewportConfig::MENU_FONT_SCALE);
        Shadow::PushTextPixelSnap();
        RenderShadowUI();
        Shadow::PopTextPixelSnap();
        Shadow::PopFont();
    }

    Shadow::Render();
    Shadow::Native_RenderDrawData(Shadow::GetDrawData());

    Shadow::ShadowMouseCursor ResolvedCursor = Shadow::GetIO().MouseDrawCursor ? Shadow::ShadowMouseCursor_None : Shadow::GetMouseCursor();

    // ---- 上下文 2：独立辅助面板 ----
    if (SecondaryCtx) {
        Shadow::SetCurrentContext(SecondaryCtx);
        Shadow::GetIO().ConfigFlags |= Shadow::ShadowConfigFlags_NoMouseCursorChange;

        Shadow::Win32_NewFrame();
        Shadow::Native_NewFrame(Canvas, Viewport);
        Shadow::NewFrame();
        Shadow::UpdateAllHotkeyStates();

        if (bShowSecondaryMenu) {
            Shadow::ShadowFont secFont = SecondaryCtx->DefaultFont;
            Shadow::PushFont(secFont, ViewportConfig::MENU_FONT_SCALE);
            Shadow::PushTextPixelSnap();
            RenderSecondaryShadowUI();
            Shadow::PopTextPixelSnap();
            Shadow::PopFont();
        }

        Shadow::Render();
        Shadow::Native_RenderDrawData(Shadow::GetDrawData());

        const bool bSecondaryHovered = bShowSecondaryMenu &&
            (SecondaryCtx->HoveredWindowId != 0 || !SecondaryCtx->ActivePopups.empty() || !bShowMenu);
        if (bSecondaryHovered) {
            ResolvedCursor = Shadow::GetIO().MouseDrawCursor ? Shadow::ShadowMouseCursor_None : Shadow::GetMouseCursor();
        }
    }

    Shadow::SetCurrentContext(PrimaryCtx);

    if (bAnyVisible) {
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

void UZClientViewport::RenderSecondaryShadowUI() {
    static bool bEnableFeature = true;
    static float Intensity = 0.85f;
    static int32 PresetIdx = 0;
    static std::string TagText = "Native Ctx2";
    static const std::vector<std::string> Presets = { "Amethyst", "Balanced", "Minimal" };

    Shadow::SetNextWindowPos({ 660.f, 100.f }, Shadow::ShadowCond_Once);
    Shadow::SetNextWindowSize({ 340.f, 260.f }, Shadow::ShadowCond_Once);
    if (Shadow::Begin("Secondary Context (F2)##NativeCtx2")) {
        Shadow::Text("Independent Native Context");
        Shadow::TextColored({ 0.7f, 0.55f, 1.0f, 1.0f }, std::format("Context: 0x{:X}", reinterpret_cast<uintptr_t>(Shadow::GetCurrentContext())));
        Shadow::Separator();
        Shadow::Checkbox("Enable Feature", &bEnableFeature);
        Shadow::Slider("Intensity", &Intensity, 0.0f, 1.0f, 0.01f);
        Shadow::Combo("Preset", &PresetIdx, Presets);
        Shadow::InputText("Tag", TagText);
    }
    Shadow::End();
}

bool UZClientViewport::InputKey(const FInputKeyEventArgs& EventArgs) {
    // 菜单开闭快捷键
    if (EventArgs.Key == ViewportConfig::MENU_TOGGLE_KEY && EventArgs.Event == IE_Pressed) {
        SetMenuVisible(!bShowMenu);
        return true;
    }
    if (EventArgs.Key == ViewportConfig::SECONDARY_MENU_TOGGLE_KEY && EventArgs.Event == IE_Pressed) {
        SetSecondaryMenuVisible(!bShowSecondaryMenu);
        return true;
    }

    // 调用 Native 后端统一输入处理函数
    bool bConsumed = false;
    Shadow::GuiContext* PrevCtx = Shadow::GetCurrentContext();
    if (PrimaryCtx) {
        Shadow::SetCurrentContext(PrimaryCtx);
        bConsumed |= Shadow::Native_InputKey(EventArgs, bShowMenu);
    }
    if (SecondaryCtx) {
        Shadow::SetCurrentContext(SecondaryCtx);
        bConsumed |= Shadow::Native_InputKey(EventArgs, bShowSecondaryMenu);
    }
    Shadow::SetCurrentContext(PrevCtx);

    if (bConsumed) {
        return true;
    }

    return Super::InputKey(EventArgs);
}

bool UZClientViewport::InputAxis(FViewport* InViewport, FInputDeviceId InputDevice, FKey Key, float Delta, float DeltaTime, int32 NumSamples, bool bGamepad) {
    // 调用 Native 后端统一输入处理函数
    bool bConsumed = false;
    Shadow::GuiContext* PrevCtx = Shadow::GetCurrentContext();
    if (PrimaryCtx) {
        Shadow::SetCurrentContext(PrimaryCtx);
        bConsumed |= Shadow::Native_InputAxis(InViewport, InputDevice, Key, Delta, DeltaTime, NumSamples, bGamepad, bShowMenu);
    }
    if (SecondaryCtx) {
        Shadow::SetCurrentContext(SecondaryCtx);
        bConsumed |= Shadow::Native_InputAxis(InViewport, InputDevice, Key, Delta, DeltaTime, NumSamples, bGamepad, bShowSecondaryMenu);
    }
    Shadow::SetCurrentContext(PrevCtx);

    if (bConsumed) {
        return true;
    }

    return Super::InputAxis(InViewport, InputDevice, Key, Delta, DeltaTime, NumSamples, bGamepad);
}

bool UZClientViewport::InputChar(FViewport* InViewport, int32 ControllerId, TCHAR Character) {
    // 调用 Native 后端统一输入处理函数
    Shadow::GuiContext* PrevCtx = Shadow::GetCurrentContext();
    Shadow::GuiContext* TargetCtx = (SecondaryCtx && bShowSecondaryMenu && SecondaryCtx->ActiveInputId != 0) ? SecondaryCtx : PrimaryCtx;
    const bool bTargetVisible = (TargetCtx == SecondaryCtx) ? bShowSecondaryMenu : bShowMenu;

    bool bConsumed = false;
    if (TargetCtx) {
        Shadow::SetCurrentContext(TargetCtx);
        bConsumed = Shadow::Native_InputChar(InViewport, ControllerId, Character, bTargetVisible);
    }
    Shadow::SetCurrentContext(PrevCtx);

    if (bConsumed) {
        return true;
    }

    return Super::InputChar(InViewport, ControllerId, Character);
}