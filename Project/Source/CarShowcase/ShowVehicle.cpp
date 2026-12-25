#include "ShowVehicle.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

namespace
{
FString SlotName()
{
    // 自动检查会反复写入和读回，单独用一个槽，别覆盖玩家保存的搭配。
    return FParse::Param(FCommandLine::Get(), TEXT("AsterCheck")) ? TEXT("Maybach_IsolatedCheck") : TEXT("Maybach_Showcase_01");
}
} // 匿名命名空间
AShowVehicle::AShowVehicle()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Origin")));
    auto MakePart = [this](const TCHAR *Name) {
        auto *M = CreateDefaultSubobject<UStaticMeshComponent>(Name);
        M->SetupAttachment(RootComponent);
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetMobility(EComponentMobility::Movable);
        return M;
    };
    Wheels = MakePart(TEXT("RunningGear"));
    Wheels->SetupAttachment(RootComponent);
    Body = MakePart(TEXT("Chassis"));
    Left = MakePart(TEXT("LeftDoor"));
    Right = MakePart(TEXT("RightDoor"));
    Hatch = MakePart(TEXT("Liftgate"));
    RearLeft = MakePart(TEXT("RearLeftDoor"));
    RearRight = MakePart(TEXT("RearRightDoor"));
    Port = CreateDefaultSubobject<UHingeDrive>(TEXT("LeftMotion"));
    Starboard = CreateDefaultSubobject<UHingeDrive>(TEXT("RightMotion"));
    RearPort = CreateDefaultSubobject<UHingeDrive>(TEXT("RearLeftMotion"));
    RearStarboard = CreateDefaultSubobject<UHingeDrive>(TEXT("RearRightMotion"));
    RearPort->OpenRotation = FRotator(0, 54, 0);
    RearStarboard->OpenRotation = FRotator(0, -54, 0);
    Boot = CreateDefaultSubobject<UHingeDrive>(TEXT("HatchMotion"));
    Port->OpenRotation = FRotator(0, 61, 0);
    Starboard->OpenRotation = FRotator(0, -61, 0);
    Boot->OpenRotation = FRotator(-73, 0, 0);
    Boot->Seconds = 1.f;
    Paint = CreateDefaultSubobject<UFinishDrive>(TEXT("Finishes"));
    Lamps = CreateDefaultSubobject<ULampDrive>(TEXT("Lighting"));
    for (int32 I = 0; I < 4; ++I)
    {
        bool Front = I < 2;
        const TCHAR *Labels[] = {TEXT("LowBeamL"), TEXT("LowBeamR"), TEXT("StopL"), TEXT("StopR")};
        auto *L = CreateDefaultSubobject<USpotLightComponent>(Labels[I]);
        L->SetupAttachment(RootComponent);
        L->SetMobility(EComponentMobility::Movable);
        // 光源位置按车身中线左右对称布置。换车后先对齐灯罩，再调光锥落点。
        L->SetRelativeLocation(FVector(Front ? 255 : -265, (I % 2 ? 1 : -1) * 66, Front ? 71 : 86));
        L->SetRelativeRotation(FRotator(Front ? -23 : -39, Front ? 0 : 180, 0));
        L->SetLightColor(Front ? FLinearColor(.79f, .92f, 1) : FLinearColor(1, .018f, .007f));
        L->IntensityUnits = ELightUnits::Candelas;
        L->SetIntensity(Front ? 56 : 23);
        L->SetAttenuationRadius(Front ? 580 : 260);
        L->SetInnerConeAngle(Front ? 13 : 24);
        L->SetOuterConeAngle(Front ? 26 : 44);
        L->SetCastShadows(false);
        L->SetVisibility(false);
    }
}
void AShowVehicle::OnConstruction(const FTransform &Transform)
{
    Super::OnConstruction(Transform);
    ApplyParts();
}
void AShowVehicle::ApplyParts()
{
    Wheels->SetStaticMesh(WheelAsset);
    Body->SetStaticMesh(BodyAsset);
    Left->SetStaticMesh(LeftAsset);
    Right->SetStaticMesh(RightAsset);
    Hatch->SetStaticMesh(HatchAsset);
    Left->SetRelativeLocation(LeftPivot);
    Right->SetRelativeLocation(RightPivot);
    Hatch->SetRelativeLocation(HatchPivot);
    RearLeft->SetStaticMesh(RearLeftAsset);
    RearRight->SetStaticMesh(RearRightAsset);
    RearLeft->SetRelativeLocation(RearLeftPivot);
    RearRight->SetRelativeLocation(RearRightPivot);
}
void AShowVehicle::BeginPlay()
{
    Super::BeginPlay();
    ApplyParts();
    // 编辑器可能反复执行构造逻辑。事件和动态材质留到游戏开始时再绑定一次。
    for (auto *M : {Body.Get(), Left.Get(), Right.Get(), RearLeft.Get(), RearRight.Get(), Hatch.Get(), Wheels.Get()})
    {
        M->AttachToComponent(RootComponent.Get(), FAttachmentTransformRules::KeepRelativeTransform);
        // 门要能点，车壳和轮胎也要挡住射线，否则会点到另一侧的门。
        M->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        M->SetCollisionResponseToAllChannels(ECR_Ignore);
        M->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    }
    Port->AttachPanel(Left);
    Starboard->AttachPanel(Right);
    Boot->AttachPanel(Hatch);
    RearPort->AttachPanel(RearLeft);
    RearStarboard->AttachPanel(RearRight);
    for (auto *M : {Body.Get(), Left.Get(), Right.Get(), RearLeft.Get(), RearRight.Get(), Hatch.Get()})
    {
        Paint->RegisterPaint(M);
        Lamps->RegisterLens(M);
    }
    TInlineComponentArray<USpotLightComponent *> Spots(this);
    for (auto *L : Spots)
    {
        Lamps->RegisterLight(L);
    }
    Lamps->SwitchLights(false);
    Paint->Choose(0, true);
    UE_LOG(LogTemp, Display, TEXT("ASTER parts: %d paint surfaces, %d lenses, %d spots"), Paint->SurfaceCount(), Lamps->LensCount(),
           Spots.Num());
}
int32 AShowVehicle::DoorMask() const
{
    return (Port->bOpening ? 1 : 0) | (Starboard->bOpening ? 2 : 0) | (RearPort->bOpening ? 4 : 0) | (RearStarboard->bOpening ? 8 : 0);
}
UHingeDrive *AShowVehicle::PickDoor(const FVector &Start, const FVector &Direction) const
{
    FHitResult Hit;
    // 按当前网格的三角面命中。车门转开后，原来的门洞就能点穿。
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ShowcaseDoorPick), true);
    if (!GetWorld()->LineTraceSingleByChannel(Hit, Start, Start + Direction * 3000., ECC_Visibility, Query)) return nullptr;
    auto *Part = Hit.GetComponent();
    if (Part == Left) return Port;
    if (Part == Right) return Starboard;
    if (Part == RearLeft) return RearPort;
    if (Part == RearRight) return RearStarboard;
    if (Part == Hatch) return Boot;
    return nullptr;
}
void AShowVehicle::Doors(bool bOpen)
{
    Port->SetOpen(bOpen);
    Starboard->SetOpen(bOpen);
    RearPort->SetOpen(bOpen);
    RearStarboard->SetOpen(bOpen);
}
bool AShowVehicle::Store()
{
    auto *State = Cast<UShowroomSave>(UGameplayStatics::CreateSaveGameObject(UShowroomSave::StaticClass()));
    if (!State)
    {
        return false;
    }
    State->FinishIndex = Paint->Selected;
    State->bLights = Lamps->bOn;
    // 存的是开关目标。动画中途保存，下次读取仍会走到原来的终点。
    State->DoorBits = DoorMask();
    State->bDoors = State->DoorBits == 15;
    State->bHatch = Boot->bOpening;
    return UGameplayStatics::SaveGameToSlot(State, SlotName(), 0);
}
bool AShowVehicle::Restore()
{
    if (!UGameplayStatics::DoesSaveGameExist(SlotName(), 0))
    {
        return false;
    }
    auto *State = Cast<UShowroomSave>(UGameplayStatics::LoadGameFromSlot(SlotName(), 0));
    if (!State || !Paint->Palette.IsValidIndex(State->FinishIndex))
    {
        return false;
    }
    Paint->Choose(State->FinishIndex);
    Lamps->SwitchLights(State->bLights);
    // 旧存档只存了四门总开关。-1 表示缺少新字段，0 则明确表示全关。
    const int32 Bits = State->DoorBits < 0 ? (State->bDoors ? 15 : 0) : State->DoorBits;
    Port->SetOpen((Bits & 1) != 0);
    Starboard->SetOpen((Bits & 2) != 0);
    RearPort->SetOpen((Bits & 4) != 0);
    RearStarboard->SetOpen((Bits & 8) != 0);
    Boot->SetOpen(State->bHatch);
    return true;
}
