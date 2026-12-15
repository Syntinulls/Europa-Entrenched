#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "Dive.generated.h"

class UProceduralMeshComponent;
class UAudioComponent;
class UCameraComponent;
class UMaterialInstanceDynamic;
class USpotLightComponent;
class UExponentialHeightFogComponent;

UCLASS()
class ADiveMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ADiveMode();
};

UCLASS()
class ADiveHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};

UCLASS()
class ADiver : public APawn
{
    GENERATED_BODY()
public:
    ADiver();
    virtual void BeginPlay() override;
    virtual void Tick(float Delta) override;
    FString Caption() const;
private:
    UPROPERTY() TObjectPtr<UCameraComponent> Eye;
    UPROPERTY() TObjectPtr<USpotLightComponent> Beam;
    UPROPERTY() TObjectPtr<UExponentialHeightFogComponent> Fog;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Paint;
    UPROPERTY() TMap<int32,TObjectPtr<UProceduralMeshComponent>> Regions;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Ray;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> LeftFin;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> RightFin;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Snow;
    UPROPERTY() TObjectPtr<UAudioComponent> Water;
    UPROPERTY() TObjectPtr<UAudioComponent> Cabin;
    UProceduralMeshComponent* Model(const FString& Name, bool Collision=false, USceneComponent* Parent=nullptr);
    UAudioComponent* Play(const FString& Name, bool Loop, FVector Position=FVector::ZeroVector);
    void Stream();
    void ResetDive();
    FVector Swim=FVector::ZeroVector;
    FRotator Aim=FRotator::ZeroRotator;
    float Time=0, Frame=0;
    int Phase=0;
    bool Detail=false;
};
