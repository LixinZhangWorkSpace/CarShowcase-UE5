#include "Showroom.h"
#if !UE_BUILD_SHIPPING
#include "ShowVehicle.h"
#include "UnrealClient.h"
#include "GameFramework/PlayerController.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SpotLightComponent.h"

void AOrbitRig::CheckShowroom(float Dt)
{
    // 每次启动只跑一轮。退出前要查失败计数，程序正常退出也可能有断言没通过。
    static float Time = 0;
    static int32 Step = 0, Failures = 0;
    Time += FMath::Min(Dt, .15f);
    auto Assert = [&](bool OK, const TCHAR *Name) {
        if (!OK)
        {
            ++Failures;
        }
        UE_LOG(LogTemp, Display, TEXT("STUDIO %s %s"), OK ? TEXT("PASS") : TEXT("FAIL"), Name);
    };
    auto Capture = [](const TCHAR *Name) {
        FScreenshotRequest::RequestScreenshot(
            FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / FString(Name) + TEXT(".png")), false, false);
    };
    if (Step == 0 && Time > 3)
    {
        Assert(IsValid(Car), TEXT("vehicle"));
        if (!Car)
        {
            FPlatformMisc::RequestExit(false);
            return;
        }
        Assert(Car->Paint->SurfaceCount() == 6 && Car->Lamps->LensCount() == 3, TEXT("mesh bindings"));
        TInlineComponentArray<UHingeDrive *> Hinges(Car);
        Assert(Hinges.Num() == 5, TEXT("five hinge drives"));
        const FTransform BodyPose = Car->Body->GetComponentTransform();
        const FTransform WheelPose = Car->Wheels->GetComponentTransform();
        Assert(Car->Body->GetAttachParent() == Car->GetRootComponent() && Car->Hatch->GetAttachParent() == Car->GetRootComponent(), TEXT("fixed body hierarchy"));
        Assert(Car->Wheels->GetStaticMesh() && Car->Wheels->GetAttachParent() == Car->GetRootComponent(), TEXT("fixed rolling gear"));
        auto Parts = {Car->Left.Get(), Car->Right.Get(), Car->RearLeft.Get(), Car->RearRight.Get(), Car->Hatch.Get()};
        auto Swing = [](USceneComponent *Part) {
            return FMath::RadiansToDegrees(Part->GetRelativeRotation().Quaternion().GetAngle());
        };
        int32 PartIndex = 0;
        for (auto *Part : Parts)
        {
            auto *Hinge = PartIndex == 0 ? Car->Port.Get() : PartIndex == 1 ? Car->Starboard.Get() : PartIndex == 2 ? Car->RearPort.Get() : PartIndex == 3 ? Car->RearStarboard.Get() : Car->Boot.Get();
            Hinge->SetOpen(true);
            Hinge->Advance(Hinge->Seconds * .25f);
            const double Quarter = Swing(Part);
            Hinge->Advance(Hinge->Seconds * .25f);
            const double Half = Swing(Part);
            Hinge->Advance(Hinge->Seconds * .5f);
            const double Full = Swing(Part);
            Assert(Quarter > 0 && Quarter < Half * .4 && FMath::Abs(Half / Full - .5) < .001, TEXT("door ease in and out"));
            Hinge->SetOpen(false);
            double Last = Full;
            bool Monotonic = true;
            for (int32 I = 0; I < 180; ++I)
            {
                Hinge->Advance(1.f / 120.f);
                const double Current = Swing(Part);
                Monotonic &= Current <= Last + .0001;
                Last = Current;
            }
            Assert(Monotonic && Last < .001 && Hinge->Position == 0 && !Hinge->IsComponentTickEnabled(), TEXT("door closes and stays shut"));
            ++PartIndex;
        }
        Assert(BodyPose.Equals(Car->Body->GetComponentTransform(),.0001) && WheelPose.Equals(Car->Wheels->GetComponentTransform(),.0001), TEXT("body stays fixed"));
        // 这些射线按当前车型和关卡原点选取。换车后要一起调整门板和轮胎的采样点。
        const FVector Across(0,1,0);
        Assert(Car->PickDoor({52,-400,69},Across)==Car->Port,TEXT("left front trace"));
        Assert(Car->PickDoor({-58,-400,69},Across)==Car->RearPort,TEXT("left rear trace"));
        Assert(Car->PickDoor({52,400,69},-Across)==Car->Starboard,TEXT("right front trace"));
        Assert(Car->PickDoor({-58,400,69},-Across)==Car->RearStarboard,TEXT("right rear trace"));
        Assert(Car->PickDoor({-420,0,84},{1,0,0})==Car->Boot,TEXT("trunk trace"));
        Assert(Car->PickDoor({186,-400,36},Across)==nullptr,TEXT("wheel blocks taps"));
        Car->Port->SetOpen(true);
        Car->Port->Advance(1.f);
        // 从转开后的门板局部坐标发射线，才能测出碰撞体是否跟着铰链走。
        const FVector Facing = Car->Left->GetComponentQuat().RotateVector(-Across);
        const FVector OnDoor = Car->Left->GetComponentTransform().TransformPosition(FVector(-55,-4,3));
        Assert(Car->PickDoor(OnDoor + Facing*90., -Facing)==Car->Port,TEXT("moving door collision follows hinge"));
        Car->RearStarboard->SetOpen(true);
        const bool Saved=Car->Store();
        Car->Doors(false);
        Assert(Saved && Car->Restore() && Car->DoorMask()==9,TEXT("individual door persistence"));
        Command(0);
        Assert(Car->DoorMask()==0,TEXT("mixed to closed"));
        for(auto *Hinge : Hinges) Hinge->Advance(1.5f);
        Capture(TEXT("Studio"));
        Step++;
    }
    else if (Step == 1 && Time > 3.6f)
    {
        auto *PC = Cast<APlayerController>(GetController());
        int32 W = 0, H = 0;
        if (PC)
        {
            PC->GetViewportSize(W, H);
        }
        auto *HUD = PC ? Cast<AShowroomHUD>(PC->GetHUD()) : nullptr;
        if (!HUD)
        {
            Assert(false, TEXT("HUD instance"));
            FPlatformMisc::RequestExit(false);
            return;
        }
        UE_LOG(LogTemp, Display, TEXT("View %d x %d touch=%d"), W, H, bTouchUI);
        // 保持拖动距离和时长不变，只改采样步长。这里比较镜头跟随误差，不测显卡性能。
        for (int32 Hz : {30, 60, 90, 120})
        {
            const float Frame = 1.f / Hz;
            Angle = WantedAngle = 0;
            Distance = WantedDistance = 755;
            for (int32 Sample=0; Sample<Hz/2; ++Sample)
            {
                Orbit({640.f/Hz, 0});
                Follow(Frame);
            }
            const float Lag = FMath::Abs(Angle-WantedAngle);
            for (int32 Sample=0; Sample<Hz/10; ++Sample) Follow(Frame);
            const float Residual = FMath::Abs(Angle-WantedAngle);
            UE_LOG(LogTemp, Display, TEXT("FEEL %d Hz lag=%.4f residual=%.4f"), Hz, Lag, Residual);
            Assert(Lag<3.5f && Residual<.1f && FMath::IsNearlyEqual(WantedAngle,-80.f,.01f),TEXT("drag response"));
        }
        Distance = WantedDistance = 410;
        Scroll(1);
        Assert(FMath::IsNearlyEqual(WantedDistance,410.f / 1.065f,.01f),TEXT("proportional wheel"));
        Scroll(-1);
        Assert(FMath::IsNearlyEqual(WantedDistance,410.f,.01f),TEXT("reversible wheel"));
        Angle = WantedAngle = 0;
        Orbit({100,0});
        Assert(FMath::Abs(WantedAngle)<14.f,TEXT("detail gain"));
        Angle = WantedAngle = -51;
        Distance = WantedDistance = 755;
        FVector2D Target;
        // 先把门板上的点投到屏幕，再走实际点击路径，避免写死某个分辨率下的像素坐标。
        const bool Projected = PC->ProjectWorldLocationToScreen(FVector(50,-95,67),Target);
        Assert(Projected && DoorAt(Target)==Car->Port,TEXT("project and pick near door"));
        Pointer(Target,true);
        Pointer(Target,false);
        Assert(Car->DoorMask()==1,TEXT("single mouse click"));
        TouchFrame(true,Target,false,{});
        TouchFrame(false,{},false,{});
        Assert(Car->DoorMask()==0,TEXT("single touch close"));
        Pointer(Target,true);
        Pointer(Target+FVector2D(30/InputScale,0),true);
        Pointer(Target,true);
        Pointer(Target,false);
        Assert(Car->DoorMask()==0,TEXT("drag returning to origin cancels tap"));
        TouchFrame(true,Target,false,{});
        TouchFrame(true,Target,true,Target+FVector2D(120,0));
        TouchFrame(false,{},false,{});
        Assert(Car->DoorMask()==0,TEXT("pinch cancels door"));
        const FVector2D Button = HUD->ButtonCenter(0);
        Assert(Button.X > 0 && Button.Y < H, TEXT("visible door control"));
        const FVector2D A(W * .40, H * .4), B(W * .6, H * .4);
        const float OldAngle = WantedAngle, OldDistance = WantedDistance;
        TouchFrame(true, A, false, {});
        TouchFrame(true, A + FVector2D(60, 0), false, {});
        Assert(WantedAngle < OldAngle, TEXT("one finger orbit"));
        TouchFrame(true, A, true, B);
        TouchFrame(true, A, true, B + FVector2D(80, 0));
        Assert(WantedDistance < OldDistance, TEXT("two finger pinch"));
        float Frozen = WantedAngle;
        TouchFrame(false, {}, true, Button);
        TouchFrame(false, {}, false, {});
        Assert(WantedAngle == Frozen && !Car->Port->bOpening, TEXT("pinch release guard"));
        TouchFrame(true, Button, false, {});
        Assert(DownButton()==0 && !Car->Port->bOpening,TEXT("press before commit"));
        TouchFrame(true, A, false, {});
        TouchFrame(false, {}, false, {});
        Assert(!Car->Port->bOpening && WantedAngle == Frozen, TEXT("cancel UI drag"));
        TouchFrame(true, Button, false, {});
        TouchFrame(false, {}, false, {});
        Command(3);
        Assert(Car->Port->bOpening, TEXT("HUD pointer input"));
        Command(1);
        Command(2);
        Command(11);
        Step++;
    }
    else if (Step == 2 && Time > 3.95f)
    {
        const float T = Car->Port->Position;
        FLinearColor Old = Car->Paint->Current;
        Command(0);
        Command(13);
        Assert(T > 0 && T < 1 && Car->Port->Position == T, TEXT("reverse at partial opening"));
        Assert(Car->Paint->Current.Equals(Old), TEXT("interrupted finish transition"));
        Step++;
    }
    else if (Step == 3 && Time > 4.8f)
    {
        Assert(Car->Port->Position == 0 && Car->Starboard->Position == 0 && Car->RearPort->Position == 0 &&
                   Car->RearStarboard->Position == 0,
               TEXT("door return"));
        Command(0);
        Step++;
    }
    else if (Step == 4 && Time > 6.2f)
    {
        Assert(Car->Port->Position == 1 && Car->Starboard->Position == 1 && Car->Boot->Position == 1 &&
                   Car->RearPort->Position == 1 && Car->RearStarboard->Position == 1,
               TEXT("open panels"));
        Assert(Car->Paint->Palette.IsValidIndex(3) && Car->Paint->Current.Equals(Car->Paint->Palette[3].Tint, .001f),
               TEXT("color target"));
        TInlineComponentArray<USpotLightComponent *> Lights(Car);
        bool On = Lights.Num() == 4;
        for (auto *L : Lights)
        {
            On &= L->IsVisible();
        }
        Assert(On, TEXT("four spotlights on"));
        Capture(TEXT("Open"));
        Step++;
    }
    else if (Step == 5 && Time > 6.8f)
    {
        Assert(Car->Store(), TEXT("save"));
        Command(0);
        Command(1);
        Command(2);
        Command(11);
        const FVector2D DragStart(500/InputScale,240/InputScale);
        Pointer(DragStart, true);
        Pointer(DragStart + FVector2D(335 / InputScale, 10), true);
        Pointer({}, false);
        Assert(WantedAngle < -120, TEXT("pointer orbit"));
        Step++;
    }
    else if (Step == 6 && Time > 8.3f)
    {
        Assert(Car->Restore() && Car->Paint->Selected == 3 && Car->Lamps->bOn && Car->Boot->bOpening && Car->Port->bOpening,
               TEXT("restore"));
        Step++;
    }
    else if (Step == 7 && Time > 9.8f)
    {
        Capture(TEXT("Rear"));
        Step++;
    }
    else if (Step == 8 && Time > 10.4f)
    {
        Zoom(9999);
        Orbit({5000, 5000});
        Step++;
    }
    else if (Step == 9 && Time > 11.4f)
    {
        Assert(Distance >= Minimum - .01 && Distance < Minimum + 1 && Elevation <= 68.01f, TEXT("camera bounds"));
        Command(3);
        Command(0);
        Command(1);
        Command(11);
        Step++;
    }
    else if (Step == 10 && Time > 13.f)
    {
        Capture(TEXT("Lamps"));
        Step++;
    }
    else if (Step == 11 && Time > 13.6f)
    {
        Car->Port->SetOpen(true);
        Step++;
    }
    else if (Step == 12 && Time > 14.6f)
    {
        Capture(TEXT("Single"));
        Step++;
    }
    else if (Step == 13 && Time > 15.f)
    {
        UE_LOG(LogTemp, Display, TEXT("STUDIO CHECK END failures=%d"), Failures);
        FPlatformMisc::RequestExit(false);
        Step++;
    }
}
#endif
