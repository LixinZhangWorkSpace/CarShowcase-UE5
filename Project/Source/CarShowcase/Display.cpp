#include "Showroom.h"
#include "ShowVehicle.h"
#include "GameFramework/PlayerController.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "UObject/ConstructorHelpers.h"

AShowroomHUD::AShowroomHUD()
{
    static ConstructorHelpers::FObjectFinder<UTexture2D> Art(TEXT("/Game/CarShowcase/Textures/T_StudioUI.T_StudioUI"));
    Atlas = Art.Object;
}
int32 AShowroomHUD::FindButton(FVector2D At) const
{
    for (const auto &Pair : Buttons)
    {
        if (Pair.Value.IsInside(At))
        {
            return Pair.Key;
        }
    }
    return INDEX_NONE;
}
FVector2D AShowroomHUD::ButtonCenter(int32 Id) const
{
    const FBox2D *Box = Buttons.Find(Id);
    return Box ? Box->GetCenter() : FVector2D(-1, -1);
}
void AShowroomHUD::DrawHUD()
{
    Super::DrawHUD();
    Buttons.Reset();
    if (!Canvas || !PlayerOwner || !Atlas)
    {
        return;
    }
    auto *Rig = Cast<AOrbitRig>(PlayerOwner->GetPawn());
    if (!Rig || !Rig->Car)
    {
        return;
    }
    auto *Car = Rig->Car.Get();
    const float W = Canvas->SizeX, H = Canvas->SizeY;
    const bool Touch = Rig->bTouchUI;
    // 布局按设计尺寸计算，绘制和命中框共用同一份缩放。
    const float S = FMath::Min(W / 1280.f, H / (Touch ? 552.f : 720.f));
    if (S <= 0)
    {
        return;
    }
    const float Width = W / S, Height = H / S;
    const float Margin = Touch ? 48 : 34;
    auto Sprite = [&](float X, float Y, float A, float B, float U, float V, float DU, float DV,
                      FLinearColor C = FLinearColor::White) {
        DrawTexture(Atlas, X * S, Y * S, A * S, B * S, U / 2048, V / 2048, DU / 2048, DV / 2048, C, BLEND_Translucent);
    };
    auto Hit = [&](int32 Id, float X, float Y, float A, float B) {
        Buttons.Add(Id, FBox2D({X * S, Y * S}, {(X + A) * S, (Y + B) * S}));
    };
    float MX = -1, MY = -1;
    if (!Touch)
    {
        PlayerOwner->GetMousePosition(MX, MY);
    }
    auto Action = [&](int Id, float X, float Y, float A, float B, bool Active) {
        // 先记原始热区，再画按压缩小效果。否则按在边沿的手指会被缩出按钮。
        Hit(Id, X, Y, A, B);
        const bool Over = Buttons[Id].IsInside({MX, MY});
        if (Rig->DownButton() == Id)
        {
            X += A * .025f;
            Y += B * .025f;
            A *= .95f;
            B *= .95f;
        }
        // 图集每行四个按钮，亮态在同一列向下偏移 152 像素。
        const float V = 504 + (Id / 4) * 310 + (Active ? 152 : 0);
        const float U = (Id % 4) * 400;
        if (Touch)
        {
            // 手机上跳过键帽那一段，把右侧圆角接回文字后面。
            Sprite(X, Y, A * .85f, B, U, V, 252, 144);
            Sprite(X + A * .85f, Y, A * .15f, B, U + 348, V, 44, 144);
        }
        else
        {
            Sprite(X, Y, A, B, U, V, 392, 144);
        }
        if (Over)
        {
            DrawRect(FLinearColor(.94, .73, .43), S * (X + 18), S * (Y + B - 6), S * (A - 36), 2 * S);
        }
    };
    Sprite(Margin, 23, 328, 68, 0, 0, 808, 170);
    const float TopWidth = Touch ? 133 : 129;
    const int End = Touch ? 5 : 6;
    for (int Id = 3; Id <= End; ++Id)
    {
        Action(Id, Width - Margin - (End - Id + 1) * (TopWidth + 7), 30, TopWidth, Touch ? 65 : 49, Id == 6 && Rig->bUltra);
    }
    const float Bar = Touch ? 1160 : 1030;
    const float X0 = (Width - Bar) * .5f;
    const float BarH = Touch ? 100 : 88;
    const float Y = Height - BarH - (Touch ? 18 : 31);
    Sprite(X0, Y, Bar, BarH, 0, 182, 2048, 196);
    const int Count = Car->Paint->Palette.Num();
    const int Current = Car->Paint->Selected;
    const int Page = Current / 6;
    const int Visible = FMath::Min(6, Count - Page * 6);
    const float Step = Bar * .34f / FMath::Max(Visible, 1);
    const float Center = Y + BarH * .5f;
    if (Car->Paint->Palette.IsValidIndex(Current))
    {
        const FString &Name = Car->Paint->Palette[Current].Label;
        // 按配色标签查找图集里的中文名称。图集编号和存档中的色板下标是两套顺序。
        const TCHAR *Labels[] = {TEXT("RUBY"), TEXT("MIDNIGHT"), TEXT("PORCELAIN"), TEXT("JADE"), TEXT("ONYX")};
        int Label = 5;
        for (int I = 0; I < 5; ++I)
        {
            if (Name == Labels[I])
            {
                Label = I;
            }
        }
        Sprite(X0 + Bar * .027f, Center + 1, 110, 34, Label * 242, 403, 240, 75);
    }
    for (int I = 0; I < Visible; ++I)
    {
        const int Index = Page * 6 + I;
        const float X = X0 + Bar * .168f + Step * (I + .5f);
        // 整列都可以点，尤其是手机上，不要求手指正好压住小圆点。
        Hit(10 + Index, X - Step * .5f, Y + 3, Step, BarH - 6);
        const float Press = Rig->DownButton() == 10 + Index ? .88f : 1.f;
        const float D = FMath::Min(Step - 12, Touch ? 54.f : 46.f) * Press;
        Sprite(X - D / 2, Center - D / 2, D, D, 0, 1514, 208, 208, Car->Paint->Palette[Index].Tint);
        Sprite(X - D / 2, Center - D / 2, D, D, 440, 1514, 208, 208);
        if (Current == Index || Buttons[10 + Index].IsInside({MX, MY}))
        {
            Sprite(X - D / 2 - 5, Center - D / 2 - 5, D + 10, D + 10, 220, 1514, 208, 208);
        }
    }
    const bool States[] = {Car->DoorMask() != 0, Car->Boot->bOpening, Car->Lamps->bOn};
    for (int Id = 0; Id < 3; ++Id)
    {
        Action(Id, X0 + Bar * (.545f + Id * .147f), Y + BarH * .15f, Bar * .14f, BarH * .7f, States[Id]);
    }
    const int32 Bits = Car->DoorMask();
    // 只有部分车门打开时才画四个标记。上排是前门，左右按车辆自身方向排。
    if (Bits != 0 && Bits != 15)
    {
        for (int32 I = 0; I < 4; ++I)
        {
            const FLinearColor Mark = (Bits & (1 << I)) ? FLinearColor(.13f,.06f,.016f) : FLinearColor(.67f,.49f,.29f);
            DrawRect(Mark,(X0 + Bar*.615f + (I%2)*11 - 10)*S,(Y + BarH*.66f + (I/2)*4)*S,9*S,3*S);
        }
    }
    if (Rig->NoticeTime > 0)
    {
        const int N = Rig->Notice;
        Sprite(Width * .5f - 132, Y - 53, 264, 41, (N % 3) * 670, 1150 + (N / 3) * 114, 654, 104);
    }
}
