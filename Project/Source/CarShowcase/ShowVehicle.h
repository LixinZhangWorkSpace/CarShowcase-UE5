#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/SaveGame.h"
#include "VehicleSystems.h"
#include "ShowVehicle.generated.h"

UCLASS()
class CARSHOWCASE_API UShowroomSave : public USaveGame
{
    GENERATED_BODY()
  public:
    UPROPERTY(SaveGame) int32 FinishIndex = 0;
    UPROPERTY(SaveGame) bool bLights = false;
    UPROPERTY(SaveGame) bool bDoors = false;
    // 位序从低到高为左前、右前、左后、右后。比如左前和右后同时开，值是 9。
    UPROPERTY(SaveGame) int32 DoorBits = -1;
    UPROPERTY(SaveGame) bool bHatch = false;
};

UCLASS(Blueprintable)
class CARSHOWCASE_API AShowVehicle : public AActor
{
    GENERATED_BODY()
  public:
    AShowVehicle();
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "01 Vehicle") TObjectPtr<UStaticMesh> WheelAsset;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Parts") TObjectPtr<UStaticMeshComponent> Wheels;
    int32 DoorMask() const;
    UHingeDrive *PickDoor(const FVector &Start, const FVector &Direction) const;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "01 Vehicle") TObjectPtr<UStaticMesh> BodyAsset;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "01 Vehicle") TObjectPtr<UStaticMesh> LeftAsset;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "01 Vehicle") TObjectPtr<UStaticMesh> RearLeftAsset;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "01 Vehicle") TObjectPtr<UStaticMesh> RightAsset;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "01 Vehicle") TObjectPtr<UStaticMesh> RearRightAsset;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "01 Vehicle") TObjectPtr<UStaticMesh> HatchAsset;
    // 安装位置用车身局部坐标，单位为厘米。导出门板时先把网格原点放在铰链上。
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "02 Hinges") FVector LeftPivot = FVector(113, -90, 66);
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "02 Hinges") FVector RearLeftPivot = FVector(2, -94, 66);
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "02 Hinges") FVector RightPivot = FVector(113, 90, 66);
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "02 Hinges") FVector RearRightPivot = FVector(2, 94, 66);
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "02 Hinges") FVector HatchPivot = FVector(-200, 0, 111);
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Parts") TObjectPtr<UStaticMeshComponent> Body;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Parts") TObjectPtr<UStaticMeshComponent> Left;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Parts") TObjectPtr<UStaticMeshComponent> RearLeft;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Parts") TObjectPtr<UStaticMeshComponent> Right;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Parts") TObjectPtr<UStaticMeshComponent> RearRight;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Parts") TObjectPtr<UStaticMeshComponent> Hatch;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Control") TObjectPtr<UHingeDrive> Port;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Control") TObjectPtr<UHingeDrive> RearPort;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Control") TObjectPtr<UHingeDrive> Starboard;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Control") TObjectPtr<UHingeDrive> RearStarboard;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Control") TObjectPtr<UHingeDrive> Boot;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Control") TObjectPtr<UFinishDrive> Paint;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Control") TObjectPtr<ULampDrive> Lamps;
    UFUNCTION(BlueprintCallable, Category = "Control") void Doors(bool bOpen);
    UFUNCTION(BlueprintCallable, Category = "Control") bool Store();
    UFUNCTION(BlueprintCallable, Category = "Control") bool Restore();
    virtual void OnConstruction(const FTransform &Transform) override;
    virtual void BeginPlay() override;

  private:
    void ApplyParts();
};
