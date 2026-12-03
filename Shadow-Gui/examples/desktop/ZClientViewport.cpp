#include "ZClientViewport.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "RHI.h"
#include "GameFramework/PlayerController.h"

// 引入 Shadow Gui Native 后端与字体文件
#include "Shadow-Gui/src/Backend_Native.h"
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
}

void UZClientViewport::SetMenuVisible(bool bVisible) {
    bShowMenu = bVisible;
    UpdateMouseCursorState();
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

    // 5. 执行 Shadow GUI 驱动与渲染 (传入当前视口以保证光标坐标 100% 精确跟踪)
    Shadow::Native_NewFrame(Canvas, Viewport);
    Shadow::NewFrame();

    // 更新全局热键激活状态
    Shadow::UpdateAllHotkeyStates();

    // 加载自定义字体
    Shadow::ShadowFont font = Shadow::LoadFontFromBuffer(g_Fonts::CangErShuYuanTi_W03, sizeof(g_Fonts::CangErShuYuanTi_W03), 14);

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
        // 保证光标在菜单打开状态下持续保持呼出
        UpdateMouseCursorState();
        Shadow::PushFont(font, ViewportConfig::MENU_FONT_SCALE);
        Shadow::PushTextPixelSnap();
        RenderShadowUI();
        Shadow::PopTextPixelSnap();
        Shadow::PopFont();
    }

    Shadow::Render();
    Shadow::Native_RenderDrawData(Shadow::GetDrawData());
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