#pragma once

#include "CoreMinimal.h"
#include "Engine/GameViewportClient.h"
#include "ZClientViewport.generated.h"

class UCanvas;

namespace Shadow {
    struct GuiContext;
}

UCLASS()
class WORLDLESS_API UZClientViewport : public UGameViewportClient
{
    GENERATED_BODY()

public:
    virtual void BeginDestroy() override;
    virtual void PostRender(UCanvas* Canvas) override;
    virtual bool InputKey(const FInputKeyEventArgs& EventArgs) override;
    virtual bool InputAxis(FViewport* InViewport, FInputDeviceId InputDevice, FKey Key, float Delta, float DeltaTime, int32 NumSamples, bool bGamepad) override;
    virtual bool InputChar(FViewport* InViewport, int32 ControllerId, TCHAR Character) override;
    virtual EMouseCursor::Type GetCursor(FViewport* InViewport, int32 X, int32 Y) override;

    void SetMenuVisible(bool bVisible);
    bool IsMenuVisible() const { return bShowMenu; }
    void SetSecondaryMenuVisible(bool bVisible);
    bool IsSecondaryMenuVisible() const { return bShowSecondaryMenu; }

private:
    void EnsureWin32BackendInitialized();
    void EnsureContextsInitialized();
    void UpdateMouseCursorState();
    void RenderShadowUI();
    void RenderSecondaryShadowUI();

private:
    // 性能统计计时
    float FPSTimer = 0.0f;
    int32 FPSFrames = 0;
    float CachedFPS = 0.0f;

    float DeltaTimer = 0.0f;
    float CachedDeltaTime = 0.0f;

    // 菜单开闭状态
    bool bShowMenu = true;

    bool bShowSecondaryMenu = true;

    Shadow::GuiContext* PrimaryCtx = nullptr;
    Shadow::GuiContext* SecondaryCtx = nullptr;

    // 当前菜单激活时生效的 Shadow 光标样式（由每帧渲染确定，防止被 NewFrame 重置冲刷）
    int32 CurrentShadowCursorType = 0; // 对应 ShadowMouseCursor_Arrow
    int32 LastNotifiedSlateCursor = -2;
};