#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Vitals.generated.h"

UENUM()
enum class EReturnCollapse : uint8 { None, Oxygen, Cold, Heat, Hunger, Thirst };

// SUR-09. Tank oxygen (D10), body temperature (D09) and the emergencies that follow (D41).
// Neither touches health: exposure weakens the stroke, then ends in a blackout.
// Step 07 (D40, D42; FIRST_HOUR.md, Five vitals): food and hydration fall all the time and faster with effort. Low food makes effort cost
// more, low hydration weakens the stroke, and only an empty one drains health. Health returns slowly to a diver who is fed, hydrated, warm and breathing.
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
    int32 FoodStage() const { return Food<=0 ? 2 : Food<=NeedLow ? 1 : 0; }        // 0 fine, 1 low, 2 empty
    int32 DrinkStage() const { return Drink<=0 ? 2 : Drink<=NeedLow ? 1 : 0; }
    int32 HealthStage() const { return Health<=HealthDanger ? 2 : Health<=HealthLow ? 1 : 0; }   // 0 fine, 1 low, 2 danger
    float Hunger() const { return FMath::Clamp(1-Food/FMath::Max(NeedLow,1.f),0.f,1.f); }        // 0 at the warning, 1 when empty
    float Thirst() const { return FMath::Clamp(1-Drink/FMath::Max(NeedLow,1.f),0.f,1.f); }
    float Frail() const { return FMath::Clamp(1-Health/FMath::Max(FrailFrom,1.f),0.f,1.f); }     // so a lasting want keeps getting worse once it is empty
    float Toil() const { return 1+HungerToil*Hunger(); }                                         // what a hungry diver's effort costs, 1 when fed
    bool Mending() const;                   // health is returning, or would if any were missing
    bool CanEat() const { return Collapse==EReturnCollapse::None && Food<NeedFull; }             // a ration is never wasted on a full diver
    bool CanDrink() const { return Collapse==EReturnCollapse::None && Drink<NeedFull; }
    void Eat() { Food=FMath::Min(100.f,Food+MealGives); }
    void Quench() { Drink=FMath::Min(100.f,Drink+DrinkGives); }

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

    // Food and hydration, 0 to 100, per minute. Set for the target run (FIRST_HOUR.md, Provisioning): the first drink is worth taking at
    // about 11 minutes and the first meal at about 14, then again at about 27 and 33, with half of the time spent swimming.
    UPROPERTY(Config) float FoodStart=70;
    UPROPERTY(Config) float DrinkStart=70;
    UPROPERTY(Config) float FoodRest=2;
    UPROPERTY(Config) float FoodEffort=1.2f;            // added per unit of swimming effort
    UPROPERTY(Config) float DrinkRest=2.6f;
    UPROPERTY(Config) float DrinkEffort=1.6f;
    UPROPERTY(Config) float MealGives=45;
    UPROPERTY(Config) float DrinkGives=50;
    UPROPERTY(Config) float NeedLow=35;                 // the warning. Its effects grow from here to empty
    UPROPERTY(Config) float NeedFull=90;                // from here on a ration is refused
    UPROPERTY(Config) float HungerToil=.4f;             // more breathing gas for the same effort, when empty
    UPROPERTY(Config) float ThirstStrokeLoss=.3f;       // swim strength lost when empty
    UPROPERTY(Config) float StarveLoss=2;               // health per minute with no food left
    UPROPERTY(Config) float ParchLoss=4;                // and with no hydration left. The two add up
    UPROPERTY(Config) float HealthGain=2;               // health per minute while well
    UPROPERTY(Config) float HealthLow=35;
    UPROPERTY(Config) float HealthDanger=12;
    UPROPERTY(Config) float FrailFrom=50;               // health below which the stroke weakens
    UPROPERTY(Config) float FrailStrokeLoss=.25f;       // swim strength lost just before health runs out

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
    float Health=100;                       // only an empty Food or Drink takes from it. Oxygen and temperature never do (D41)
    float Food=70, Drink=70;                // 0 to 100
    bool bNeeds=true;                       // off for the checks of earlier steps, which were timed without food and hydration
    EReturnCollapse Collapse=EReturnCollapse::None;
};
