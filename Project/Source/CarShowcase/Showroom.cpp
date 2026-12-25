#include "Showroom.h"
#include "ShowVehicle.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraTypes.h"
#include "InputCoreTypes.h"
#include "HAL/IConsoleManager.h"
#include "GameFramework/GameUserSettings.h"
#include "Engine/World.h"
#include "Engine/DirectionalLight.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/RectLight.h"
#include "EngineUtils.h"

AShowroomMode::AShowroomMode()
{
    DefaultPawnClass = AOrbitRig::StaticClass();
    HUDClass = AShowroomHUD::StaticClass();
}
AOrbitRig::AOrbitRig()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("ViewCenter")));
    PrimaryActorTick.bCanEverTick = true;
}
void AOrbitRig::BeginPlay()
{
    Super::BeginPlay();
    bTouchUI = PLATFORM_ANDROID || FParse::Param(FCommandLine::Get(), TEXT("TouchLayout"));
#if PLATFORM_WINDOWS
    // 独立运行按主屏尺寸启动。编辑器预览和显式指定的窗口尺寸留给调用方。
    if (!GIsEditor && !FParse::Param(FCommandLine::Get(), TEXT("windowed")))
    {
        if (auto *Settings = UGameUserSettings::GetGameUserSettings())
        {
            const FIntPoint Desktop = Settings->GetDesktopResolution();
            if (Desktop.X > 0 && Desktop.Y > 0)
            {
                Settings->SetFullscreenMode(EWindowMode::WindowedFullscreen);
                Settings->SetScreenResolution(Desktop);
                Settings->ApplyResolutionSettings(false);
                UE_LOG(LogTemp, Display, TEXT("Desktop request %d x %d"), Desktop.X, Desktop.Y);
            }
        }
    }
#endif
    if (bTouchUI)
    {
        // 触控预览和手机共用简化布光。先关掉展厅灯，避免两套灯一起照车。
        for (TActorIterator<ARectLight> It(GetWorld()); It; ++It)
        {
            It->SetActorHiddenInGame(true);
        }
        auto *Key = NewObject<UDirectionalLightComponent>(this);
        Key->SetMobility(EComponentMobility::Movable);
        Key->SetWorldRotation(FRotator(-48, 132, 0));
        Key->SetIntensity(3.8f);
        Key->RegisterComponent();
        auto *Fill = NewObject<UPointLightComponent>(this);
        Fill->SetMobility(EComponentMobility::Movable);
        Fill->SetWorldLocation(FVector(-230, 170, 300));
        Fill->SetAttenuationRadius(920);
        Fill->SetCastShadows(false);
        Fill->IntensityUnits = ELightUnits::Candelas;
        Fill->SetIntensity(220);
        Fill->RegisterComponent();
    }
    Notice = bTouchUI ? 6 : 7;
    NoticeTime = 5;
    SetQuality(!bTouchUI && !FParse::Param(FCommandLine::Get(), TEXT("NativeQuality")));
    Car = Cast<AShowVehicle>(UGameplayStatics::GetActorOfClass(this, AShowVehicle::StaticClass()));
    if (auto *PC = UGameplayStatics::GetPlayerController(this, 0))
    {
        PC->bShowMouseCursor = !PLATFORM_ANDROID;
        FInputModeGameAndUI Mode;
        Mode.SetHideCursorDuringCapture(false);
        Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        PC->SetInputMode(Mode);
    }
}
void AOrbitRig::SetQuality(bool bHigh)
{
    bUltra = bHigh && !bTouchUI;
#if PLATFORM_WINDOWS
    if (auto *C = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage")))
    {
        // 宽高各放大一半，场景像素数就变成原来的 2.25 倍。界面仍按输出尺寸绘制。
        C->Set(bUltra ? 150.f : 100.f, ECVF_SetByCode);
        UE_LOG(LogTemp, Display, TEXT("Studio scene percentage %.0f"), C->GetFloat());
    }
#endif
}
void AOrbitRig::Command(int32 Id)
{
    if (!IsValid(Car))
    {
        return;
    }
    switch (Id)
    {
    case 0:
        // 有任意一扇开着就先全关，免得关一扇门时把另外三扇全打开。
        Car->Doors(Car->DoorMask() == 0);
        break;
    case 1:
        Car->Boot->SetOpen(!Car->Boot->bOpening);
        break;
    case 2:
        Car->Lamps->SwitchLights(!Car->Lamps->bOn);
        break;
    case 3:
        bReturning = true;
        WantedAngle = -51;
        WantedElevation = 12;
        WantedDistance = 755;
        break;
    case 4:
        Notice = Car->Store() ? 0 : 1;
        NoticeTime = 2;
        break;
    case 5:
        Notice = Car->Restore() ? 2 : 3;
        NoticeTime = 2;
        break;
    case 6:
        if (!bTouchUI)
        {
            SetQuality(!bUltra);
            Notice = bUltra ? 4 : 5;
            NoticeTime = 2;
        }
        break;
    default:
        if (Id >= 10)
        {
            Car->Paint->Choose(Id - 10);
        }
        break;
    }
}
void AOrbitRig::Orbit(FVector2D Delta)
{
    if (Delta.IsNearlyZero()) return;
    bReturning = false;
    // 拉近看轮毂时降低转速。回到默认视距后，拖动一屏的转角保持不变。
    const float Far = FMath::SmoothStep(Minimum, 755.f, Distance);
    const float Gain = FMath::Lerp(.48f, 1.f, Far);
    WantedAngle = FMath::UnwindDegrees(WantedAngle - float(Delta.X) * .25f * Gain);
    WantedElevation = FMath::Clamp(WantedElevation + float(Delta.Y) * .18f * Gain, 4.f, 68.f);
}
void AOrbitRig::Zoom(float Delta)
{
    bReturning = false;
    WantedDistance = FMath::Clamp(WantedDistance - Delta, Minimum, Maximum);
}
void AOrbitRig::Scroll(float Steps)
{
    // 不碰到距离边界时，前滚一格再后滚一格应当回到原处。
    const float Ratio = FMath::Pow(FMath::Clamp(WheelRatio, 1.01f, 1.25f), -Steps);
    Zoom(WantedDistance * (1.f - Ratio));
}
UHingeDrive *AOrbitRig::DoorAt(FVector2D Screen) const
{
    auto *PC = Cast<APlayerController>(GetController());
    FVector Start, Direction;
    if (!PC || !IsValid(Car) || !PC->DeprojectScreenPositionToWorld(Screen.X, Screen.Y, Start, Direction)) return nullptr;
    return Car->PickDoor(Start, Direction);
}
void AOrbitRig::Pointer(FVector2D At, bool Pressed)
{
    auto *OwnerPC = Cast<APlayerController>(GetController());
    auto *Panel = OwnerPC ? Cast<AShowroomHUD>(OwnerPC->GetHUD()) : nullptr;
    if (!Pressed)
    {
        if (bHeld && Panel && PressedButton != INDEX_NONE && Panel->FindButton(At) == PressedButton)
        {
            Command(PressedButton);
        }
        // 按下和松开要落在同一扇门上。移动中的门板可能已离开指针，所以松手时再查一次。
        else if (bHeld && bDragging && !bMoved && TapDoor.IsValid() && At.X >= 0 && At.Y >= 0)
        {
            const float Slop = bTouchUI ? 10.f : 4.f;
            if (FVector2D::Distance(TouchStart, At) * InputScale <= Slop && Panel && Panel->FindButton(At) == INDEX_NONE && DoorAt(At) == TapDoor.Get())
                TapDoor->SetOpen(!TapDoor->bOpening);
        }
        TapDoor.Reset();
        bHeld = false;
        bDragging = false;
        PressedButton = INDEX_NONE;
        return;
    }
    if (!bHeld)
    {
        PressedButton = Panel ? Panel->FindButton(At) : INDEX_NONE;
        bDragging = PressedButton == INDEX_NONE;
        TouchStart = At;
        bMoved = false;
        TapDoor = bDragging ? DoorAt(At) : nullptr;
        if (bDragging)
        {
            WantedAngle = Angle;
            WantedElevation = Elevation;
            bReturning = false;
        }
    }
    else if (bDragging)
    {
        const float Slop = bTouchUI ? 10.f : 4.f;
        // 越过阈值就认定为拖动。即使最后又绕回按下点，也不能再触发开门。
        if (!bMoved && FVector2D::Distance(TouchStart, At) * InputScale <= Slop) return;
        bMoved = true;
        TapDoor.Reset();
        Orbit((At - Previous) * InputScale);
    }
    else if (FVector2D::Distance(TouchStart, At) * InputScale > 24.f)
    {
        PressedButton = INDEX_NONE;
    }
    bHeld = true;
    Previous = At;
}
void AOrbitRig::TouchFrame(bool First, FVector2D A, bool Second, FVector2D B)
{
    if (First && Second)
    {
        const float Span = FVector2D::Distance(A, B);
        if (bPinching && LastPinch > 5 && Span > 5)
        {
            // 指距变成原来的两倍，目标半径就减半，大小屏使用同一个比例。
            Zoom(WantedDistance * (1.f - LastPinch / Span));
        }
        LastPinch = Span;
        bPinching = true;
        TapDoor.Reset();
        bHeld = false;
        PressedButton = INDEX_NONE;
    }
    // 捏合结束时两根手指通常不会同时抬起。等都松开再接受下一次旋转。
    else if (bPinching)
    {
        if (!First && !Second)
        {
            bPinching = false;
            LastPinch = 0;
        }
    }
    else if (First || Second)
    {
        Pointer(First ? A : B, true);
    }
    else if (bWasTouch)
    {
        Pointer(Previous, false);
    }
    bWasTouch = First || Second;
    if (bWasTouch)
    {
        IgnoreMouse = .22f;
    }
}
void AOrbitRig::UpdateInput(APlayerController *PC)
{
    int32 W = 0, H = 0;
    PC->GetViewportSize(W, H);
    // 统一按 1280 宽的参考坐标计算手势，避免换成高分屏后轻点也被判为拖动。
    InputScale = 1280.f / FMath::Max(W, 1);
    #if !UE_BUILD_SHIPPING
    // 自动测试会注入自己的输入，真实鼠标一动就会改变后续射线的落点。
    if (FParse::Param(FCommandLine::Get(), TEXT("AsterCheck"))) return;
    #endif
    const FKey Keys[] = {EKeys::D, EKeys::H, EKeys::L, EKeys::R, EKeys::S, EKeys::O, EKeys::Q};
    for (int32 I = 0; I < 7; ++I)
    {
        if (PC->WasInputKeyJustPressed(Keys[I]))
        {
            Command(I);
        }
    }
    const FKey Swatches[] = {EKeys::One, EKeys::Two,   EKeys::Three, EKeys::Four, EKeys::Five,
                             EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine};
    for (int32 I = 0; I < 9; ++I)
    {
        if (PC->WasInputKeyJustPressed(Swatches[I]))
        {
            Command(10 + I);
        }
    }
    // 滚轮轴和按键可能在同一帧都有值。优先用轴，没读到再看按键，避免滚一格算两次。
    const float Steps = PC->GetInputAnalogKeyState(EKeys::MouseWheelAxis);
    if (!FMath::IsNearlyZero(Steps))
    {
        Scroll(Steps);
    }
    else if (PC->WasInputKeyJustPressed(EKeys::MouseScrollUp))
    {
        Scroll(1);
    }
    else if (PC->WasInputKeyJustPressed(EKeys::MouseScrollDown))
    {
        Scroll(-1);
    }
    float X = 0, Y = 0, X2 = 0, Y2 = 0;
    bool T1 = false, T2 = false;
    PC->GetInputTouchState(ETouchIndex::Touch1, X, Y, T1);
    PC->GetInputTouchState(ETouchIndex::Touch2, X2, Y2, T2);
    if (T1 || T2 || bWasTouch || bPinching)
    {
        TouchFrame(T1, {X, Y}, T2, {X2, Y2});
        return;
    }
    if (IgnoreMouse > 0)
    {
        return;
    }
    if (PC->GetMousePosition(X, Y))
    {
        Pointer({X, Y}, PC->IsInputKeyDown(EKeys::LeftMouseButton) || PC->WasInputKeyJustPressed(EKeys::LeftMouseButton));
    }
    else
    {
        Pointer({-1, -1}, false);
    }
}
void AOrbitRig::Tick(float Dt)
{
    Super::Tick(Dt);
    if (auto *PC = Cast<APlayerController>(GetController()))
    {
        UpdateInput(PC);
    }
    NoticeTime -= Dt;
    IgnoreMouse = FMath::Max(0.f, IgnoreMouse - Dt);
#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(), TEXT("AsterCheck")))
    {
        CheckShowroom(Dt);
    }
#endif
    Follow(Dt);
}
void AOrbitRig::Follow(float Dt)
{
    const float Turn = bReturning ? ResetRate : OrbitRate;
    const float Travel = bReturning ? ResetRate : (bPinching ? OrbitRate : ZoomRate);
    // 指数跟随按经过的秒数消掉误差。转角走最短路径，跨过 ±180° 时不会绕远路。
    const float Blend = 1 - FMath::Exp(-FMath::Max(Turn, 1.f) * Dt);
    Angle = FMath::UnwindDegrees(Angle + FMath::FindDeltaAngleDegrees(Angle, WantedAngle) * Blend);
    Elevation = FMath::Lerp(Elevation, WantedElevation, Blend);
    Distance = FMath::Lerp(Distance, WantedDistance, 1 - FMath::Exp(-FMath::Max(Travel, 1.f) * Dt));
}
void AOrbitRig::CalcCamera(float Dt, FMinimalViewInfo &POV)
{
    const FVector Center = (Car ? Car->GetActorLocation() : FVector::ZeroVector) + FVector(0, 0, 66);
    const FVector Direction = FRotator(Elevation, Angle, 0).Vector();
    // 安全半径按这辆车五个活动件全开时的范围取值，换车型后要重新量。
    POV.Location = Center + Direction * FMath::Max(Minimum, Distance);
    POV.Rotation = (-Direction).Rotation();
    POV.FOV = 56;
    if (auto *PC = Cast<APlayerController>(GetController()))
    {
        int32 W = 0, H = 0;
        PC->GetViewportSize(W, H);
        if (H > 0)
        {
            // 超宽屏按高度保留构图，避免水平视角固定后车顶被裁掉。
            POV.FOV = FMath::Max(56.f, 2.f * FMath::RadiansToDegrees(FMath::Atan(.295f * W / H)));
        }
    }
    POV.bConstrainAspectRatio = false;
    POV.PostProcessBlendWeight = 1;
    POV.PostProcessSettings.bOverride_AutoExposureBias = true;
    POV.PostProcessSettings.AutoExposureBias = 0;
    POV.PostProcessSettings.bOverride_ScreenSpaceReflectionIntensity = true;
    POV.PostProcessSettings.ScreenSpaceReflectionIntensity = bTouchUI ? 0 : 72;
    POV.PostProcessSettings.bOverride_ScreenSpaceReflectionQuality = true;
    POV.PostProcessSettings.ScreenSpaceReflectionQuality = 95;
    POV.PostProcessSettings.bOverride_AmbientOcclusionIntensity = true;
    POV.PostProcessSettings.AmbientOcclusionIntensity = .85f;
}
