#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Vitals.generated.h"

UENUM()
enum class EReturnCollapse : uint8 { None, Oxygen, Cold, Heat };

// SUR-09. Tank oxygen (D10), body temperature (D09) and the emergencies that follow (D41).
// Nothing here touches health: exposure weakens the stroke, then ends in a blackout.
// Every value is a first proposal. Override under [/Script/Europa.ReturnVitals] in DefaultGame.ini.
UCLASS(Config=Game)
class UReturnVitals : public UActorComponent
{
    GENERATED_BODY()
public:
    void Restore(float Litres);
    void Advance(float Dt,bool bOnTank,bool bDry,float Effort,const FVector& At);
    float WaterAt(const FVector& At) const;
    float TargetFor(float WaterDegrees,float Effort) const;

    int32 AirStage() const;                 // 0 fine, 1 low, 2 critical, 3 empty
    float Frost() const;                    // 0 to 1, cold shown at the edges of the view
    float Chill() const;                    // 0 to 1, cold weakening the stroke
    float Swelter() const;                  // 0 to 1, heat weakening the stroke
    float Stroke() const;                   // swim strength that remains, 1 when well
    bool HeatWarned() const { return Body>=HeatWarn; }

    // Oxygen, in litres of breathing gas. Nothing here fills a tank: the pod's filter does, in the cabin (Step 06, AReturnDiver::Filtrate).
    UPROPERTY(Config) float TankLitres=200;
    UPROPERTY(Config) float RestLitresPerMinute=12;
    UPROPERTY(Config) float EffortLitresPerMinute=32;   // added per unit of swimming effort
    UPROPERTY(Config) float LowFraction=.25f;
    UPROPERTY(Config) float CriticalFraction=.1f;
    UPROPERTY(Config) float RescueWindow=15;            // seconds from an empty tank to blackout
    UPROPERTY(Config) float BreathRecovery=4;           // seconds of breathable air to clear it again
    UPROPERTY(Config) float BreathStrokeLoss=.6f;       // swim strength lost just before blackout

    // Temperature, in degrees. Body values follow familiar clinical marks so reports are easy to read.
    // Water values are trial numbers chosen for the response they produce, not a claim about Europa.
    UPROPERTY(Config) float Neutral=37;
    UPROPERTY(Config) float ComfortWater=20;            // water the bare model would hold neutral in
    UPROPERTY(Config) float BaseWater=2;
    UPROPERTY(Config) float SuitCold=14;                // degrees of cold the starting suit takes off
    UPROPERTY(Config) float SuitHeat=6;                 // degrees of heat it takes off
    UPROPERTY(Config) float Coupling=.25f;              // body degrees per felt degree away from comfort
    UPROPERTY(Config) float EffortHeat=2;               // body degrees added per unit of effort
    UPROPERTY(Config) float WaterSeconds=120;           // how slowly the body follows its target in water
    UPROPERTY(Config) float CabinSeconds=60;
    UPROPERTY(Config) float CabinTarget=36.8f;
    UPROPERTY(Config) float FrostFrom=35.5f;
    UPROPERTY(Config) float FrostFull=33;
    UPROPERTY(Config) float ChillFrom=34.5f;
    UPROPERTY(Config) float ColdCollapse=32;
    UPROPERTY(Config) float HeatWarn=38.8f;
    UPROPERTY(Config) float SwelterFrom=39.3f;
    UPROPERTY(Config) float HeatCollapse=40.5f;
    UPROPERTY(Config) float ThermalStrokeLoss=.5f;      // swim strength lost just before collapse

    // Controlled exposure for testing: one cold and one hot pocket, both off the opening route.
    UPROPERTY(Config) FVector ColdAt=FVector(-1800,0,-690);
    UPROPERTY(Config) FVector HotAt=FVector(13200,0,-690);
    UPROPERTY(Config) float PocketRadius=450;
    UPROPERTY(Config) float ColdWater=-18;
    UPROPERTY(Config) float HotWater=60;

    float Oxygen=0;                         // litres left
    float Use=0;                            // litres per minute being drawn now
    float Breathless=0;                     // 0 to 1 across the rescue window
    float Body=37, Target=37, Water=2;
    float Health=100;                       // held steady: no system in this trial may change it
    EReturnCollapse Collapse=EReturnCollapse::None;
};
