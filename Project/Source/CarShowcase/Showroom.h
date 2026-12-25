#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "Showroom.generated.h"

class AShowVehicle;
class UHingeDrive;
UCLASS()
class CARSHOWCASE_API AShowroomMode : public AGameModeBase
{
    GENERATED_BODY()
  public:
    AShowroomMode();
};

UCLASS()
class CARSHOWCASE_API AOrbitRig : public APawn
{
    GENERATED_BODY()
  public:
    AOrbitRig();
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
    virtual void CalcCamera(float Dt, FMinimalViewInfo &POV) override;
    // 0 到 6 由工具按钮和快捷键共用，配色从 10 开始，后面跟色板下标。
    void Command(int32 Id);
    UPROPERTY(BlueprintReadOnly, Category = "Display") TObjectPtr<AShowVehicle> Car;
    UPROPERTY(EditDefaultsOnly, Category = "Orbit") float Minimum = 350;
    UPROPERTY(EditDefaultsOnly, Category = "Orbit") float Maximum = 1050;
    int32 Notice = 6;
    bool bUltra = false;
    bool bTouchUI = false;
    void SetQuality(bool bHigh);
    void TouchFrame(bool First, FVector2D A, bool Second, FVector2D B);
    float NoticeTime = 0;
    int32 DownButton() const { return PressedButton; }
    UPROPERTY(EditDefaultsOnly, Category = "Feel") float OrbitRate = 42.f;
    UPROPERTY(EditDefaultsOnly, Category = "Feel") float ZoomRate = 21.f;
    UPROPERTY(EditDefaultsOnly, Category = "Feel") float ResetRate = 8.f;
    UPROPERTY(EditDefaultsOnly, Category = "Feel") float WheelRatio = 1.065f;

  private:
    void CheckShowroom(float Dt);
    void Orbit(FVector2D Delta);
    void Zoom(float Delta);
    void Scroll(float Steps);
    void Follow(float Dt);
    bool bReturning = false;
    UHingeDrive *DoorAt(FVector2D Screen) const;
    // 只在一次按压期间记住门板，换车或销毁车辆后允许引用失效。
    TWeakObjectPtr<UHingeDrive> TapDoor;
    bool bMoved = false;
    void Pointer(FVector2D At, bool Pressed);
    void UpdateInput(APlayerController *PC);
    float Angle = -51, Elevation = 12, Distance = 755;
    float WantedAngle = -51, WantedElevation = 12, WantedDistance = 755;
    bool bHeld = false, bDragging = false;
    float LastPinch = 0;
    int32 PressedButton = INDEX_NONE;
    bool bWasTouch = false;
    bool bPinching = false;
    float InputScale = 1.f;
    // 有些设备在抬手后还会补发鼠标事件。短时间内忽略它，避免车门刚开又关。
    float IgnoreMouse = 0;
    FVector2D TouchStart = FVector2D::ZeroVector;
    FVector2D Previous = FVector2D::ZeroVector;
};

UCLASS()
class CARSHOWCASE_API AShowroomHUD : public AHUD
{
    GENERATED_BODY()
  public:
    AShowroomHUD();
    FVector2D ButtonCenter(int32 Id) const;
    virtual void DrawHUD() override;
    int32 FindButton(FVector2D At) const;

  private:
    UPROPERTY() TObjectPtr<UTexture2D> Atlas;
    TMap<int32, FBox2D> Buttons;
};
