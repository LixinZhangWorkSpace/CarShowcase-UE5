#include "VehicleSystems.h"
#include "Components/StaticMeshComponent.h"
#include "Components/LightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

UHingeDrive::UHingeDrive()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled = false;
}
void UHingeDrive::AttachPanel(USceneComponent *InPanel)
{
    Panel = InPanel;
    if (Panel) Closed = Panel->GetRelativeRotation().Quaternion();
}
void UHingeDrive::SetOpen(bool bOpen)
{
    if (bOpening == bOpen) return;
    bOpening = bOpen;
    SetComponentTickEnabled(true);
}
void UHingeDrive::TickComponent(float Dt, ELevelTick Type, FActorComponentTickFunction *Fn)
{
    Super::TickComponent(Dt, Type, Fn);
    Advance(Dt);
}
void UHingeDrive::Advance(float Dt)
{
    if (!Panel || Dt < 0.f) return;
    const float Duration = FMath::Max(.1f, Seconds);
    // 中途反向只改变进度的方向，当前门角不会重置。
    Position = FMath::Clamp(Position + (bOpening ? Dt : -Dt) / Duration, 0.f, 1.f);
    const float Blend = FMath::SmoothStep(0.f, 1.f, Position);
    Panel->SetRelativeRotation(Closed * FQuat::Slerp(FQuat::Identity, OpenRotation.Quaternion(), Blend));
    // 到位后保持最终姿态，直到收到下一次开关命令。
    if (Position <= 0.f || Position >= 1.f) SetComponentTickEnabled(false);
}
UFinishDrive::UFinishDrive()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled = false;
    auto Add = [this](const TCHAR *Label, FColor Color) {
        FFinishOption &O = Palette.AddDefaulted_GetRef();
        O.Label = Label;
        O.Tint = FLinearColor::FromSRGBColor(Color);
    };
    // 色板只调下半车身，上半部的金色在车漆材质里单独设置。颜色按画面调过，未经原厂色卡标定。
    // 存档按下标记颜色。加新色放末尾，直接调换顺序会改变旧存档的配色。
    Add(TEXT("RUBY"), FColor(117, 16, 34));
    Add(TEXT("MIDNIGHT"), FColor(17, 39, 69));
    Add(TEXT("PORCELAIN"), FColor(231, 226, 205));
    Add(TEXT("JADE"), FColor(16, 74, 70));
    Add(TEXT("ONYX"), FColor(19, 20, 25));
}
void UFinishDrive::RegisterPaint(UStaticMeshComponent *Part)
{
    int32 I = Part->GetMaterialIndex(PaintSlot);
    if (I != INDEX_NONE)
    {
        if (auto *Mat = Part->CreateDynamicMaterialInstance(I))
        {
            Surfaces.Add(Mat);
        }
    }
}
void UFinishDrive::Choose(int32 Index, bool bInstant)
{
    if (!Palette.IsValidIndex(Index))
    {
        return;
    }
    Selected = Index;
    // 连点换色时，上一段过渡可能才走了一半。新过渡要从眼前的颜色开始。
    From = Current;
    Elapsed = 0;
    if (bInstant)
    {
        Current = Palette[Index].Tint;
        Apply();
    }
    SetComponentTickEnabled(!bInstant);
}
void UFinishDrive::Apply()
{
    for (const auto &Surface : Surfaces)
    {
        Surface->SetVectorParameterValue(ColorParameter, Current);
    }
}
void UFinishDrive::TickComponent(float Dt, ELevelTick Type, FActorComponentTickFunction *Fn)
{
    Super::TickComponent(Dt, Type, Fn);
    if (!Palette.IsValidIndex(Selected))
    {
        SetComponentTickEnabled(false);
        return;
    }
    Elapsed += Dt;
    const float T = FMath::SmoothStep(0.f, FMath::Max(.01f, BlendSeconds), Elapsed);
    Current = FMath::Lerp(From, Palette[Selected].Tint, T);
    Apply();
    if (T >= 1)
    {
        SetComponentTickEnabled(false);
    }
}
ULampDrive::ULampDrive()
{
    PrimaryComponentTick.bCanEverTick = false;
}
void ULampDrive::RegisterLens(UStaticMeshComponent *Part)
{
    for (FName Slot : {HeadSlot, TailSlot})
    {
        int32 I = Part->GetMaterialIndex(Slot);
        if (I == INDEX_NONE)
        {
            continue;
        }
        if (auto *Mat = Part->CreateDynamicMaterialInstance(I))
        {
            (Slot == HeadSlot ? Heads : Tails).Add(Mat);
        }
    }
}
void ULampDrive::RegisterLight(ULightComponent *Source)
{
    Sources.Add(Source);
}
void ULampDrive::SwitchLights(bool bEnable)
{
    bOn = bEnable;
    // 聚光灯负责地面光斑，灯罩亮度由自发光参数控制。开关时两边要同步。
    for (const auto &Lamp : Sources)
    {
        Lamp->SetVisibility(bOn);
    }
    for (const auto &Mat : Heads)
    {
        Mat->SetScalarParameterValue(GlowParameter, bOn ? WhiteGlow : .07f);
    }
    for (const auto &Mat : Tails)
    {
        Mat->SetScalarParameterValue(GlowParameter, bOn ? RedGlow : .08f);
    }
}
