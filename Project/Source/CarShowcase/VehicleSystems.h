#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "VehicleSystems.generated.h"

class UStaticMeshComponent;
class ULightComponent;
class UMaterialInstanceDynamic;

UCLASS(ClassGroup = Showcase, meta = (BlueprintSpawnableComponent))
class CARSHOWCASE_API UHingeDrive : public UActorComponent
{
    GENERATED_BODY()
  public:
    UHingeDrive();
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion") FRotator OpenRotation;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion", meta = (ClampMin = "0.1")) float Seconds = .72f;
    UPROPERTY(BlueprintReadOnly, Category = "Motion") float Position = 0;
    UPROPERTY(BlueprintReadOnly, Category = "Motion") bool bOpening = false;
    UFUNCTION(BlueprintCallable, Category = "Motion") void SetOpen(bool bOpen);
    void AttachPanel(USceneComponent *InPanel);
    void Advance(float Dt);
    virtual void TickComponent(float DeltaTime, ELevelTick Type, FActorComponentTickFunction *Fn) override;

  private:
    UPROPERTY() TObjectPtr<USceneComponent> Panel;
    FQuat Closed = FQuat::Identity;
};

USTRUCT(BlueprintType)
struct FFinishOption
{
    GENERATED_BODY()
    // 界面按标签匹配色名，改名时记得同步更新图集映射。
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Label;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FLinearColor Tint = FLinearColor::White;
};

UCLASS(ClassGroup = Showcase, meta = (BlueprintSpawnableComponent))
class CARSHOWCASE_API UFinishDrive : public UActorComponent
{
    GENERATED_BODY()
  public:
    UFinishDrive();
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Finish") TArray<FFinishOption> Palette;
    // 先用槽名找到车漆材质，再用参数名修改颜色。换模型后两处都要核对。
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Finish") FName PaintSlot = "Paint";
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Finish") FName ColorParameter = "Tint";
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Finish") float BlendSeconds = .58f;
    UPROPERTY(BlueprintReadOnly, Category = "Finish") int32 Selected = 0;
    UPROPERTY(BlueprintReadOnly, Category = "Finish") FLinearColor Current = FLinearColor::White;
    UFUNCTION(BlueprintCallable, Category = "Finish") void Choose(int32 Index, bool bInstant = false);
    void RegisterPaint(UStaticMeshComponent *Part);
    int32 SurfaceCount() const
    {
        return Surfaces.Num();
    }
    virtual void TickComponent(float DeltaTime, ELevelTick Type, FActorComponentTickFunction *Fn) override;

  private:
    void Apply();
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Surfaces;
    FLinearColor From = FLinearColor::White;
    float Elapsed = 0;
};

UCLASS(ClassGroup = Showcase, meta = (BlueprintSpawnableComponent))
class CARSHOWCASE_API ULampDrive : public UActorComponent
{
    GENERATED_BODY()
  public:
    ULampDrive();
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lamps") FName HeadSlot = "Head";
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lamps") FName TailSlot = "Tail";
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lamps") FName GlowParameter = "Glow";
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lamps") float WhiteGlow = 9;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lamps") float RedGlow = 5;
    UPROPERTY(BlueprintReadOnly, Category = "Lamps") bool bOn = false;
    void RegisterLens(UStaticMeshComponent *Part);
    void RegisterLight(ULightComponent *Source);
    UFUNCTION(BlueprintCallable, Category = "Lamps") void SwitchLights(bool bEnable);
    int32 LensCount() const
    {
        return Heads.Num() + Tails.Num();
    }

  private:
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Heads;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Tails;
    UPROPERTY() TArray<TObjectPtr<ULightComponent>> Sources;
};
