#pragma once

#include "CoreMinimal.h"
#include "Engine/GameViewportClient.h"
#include "ZClientViewport.generated.h"

class UCanvas;

UCLASS()
class WORLDLESS_API UZClientViewport : public UGameViewportClient
{
    GENERATED_BODY()

public:
    virtual void PostRender(UCanvas* Canvas) override;
    virtual bool InputKey(const FInputKeyEventArgs& EventArgs) override;
    virtual bool InputAxis(FViewport* InViewport, FInputDeviceId InputDevice, FKey Key, float Delta, float DeltaTime, int32 NumSamples, bool bGamepad) override;
    virtual bool InputChar(FViewport* InViewport, int32 ControllerId, TCHAR Character) override;

    void SetMenuVisible(bool bVisible);
    bool IsMenuVisible() const { return bShowMenu; }

private:
    void UpdateMouseCursorState();
    void RenderShadowUI();

private:
    // 性能统计计时
    float FPSTimer = 0.0f;
    int32 FPSFrames = 0;
    float CachedFPS = 0.0f;

    float DeltaTimer = 0.0f;
    float CachedDeltaTime = 0.0f;

    // 菜单开闭状态
    bool bShowMenu = true;
};