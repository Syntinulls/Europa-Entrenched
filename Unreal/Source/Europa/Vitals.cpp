#include "Vitals.h"

void UReturnVitals::Restore(float Litres)
{
    Oxygen=Litres;
    Use=0;
    Breathless=0;
    Body=Target=CabinTarget;
    Water=BaseWater;
    Health=100;
    Collapse=EReturnCollapse::None;
}

float UReturnVitals::WaterAt(const FVector& At) const
{
    // Each pocket is strongest at its centre and fades smoothly to the surrounding water at its edge.
    const auto Share=[this,&At](const FVector& Middle)
    {
        return FMath::SmoothStep(0.,1.,1-FVector::Dist(At,Middle)/PocketRadius);
    };
    return float(BaseWater+(ColdWater-BaseWater)*Share(ColdAt)+(HotWater-BaseWater)*Share(HotAt));
}

float UReturnVitals::TargetFor(float WaterDegrees,float Effort) const
{
    // D09: the suit moves the water toward comfort without overshooting it, then exertion adds warmth.
    const float Felt=WaterDegrees<ComfortWater ? FMath::Min(ComfortWater,WaterDegrees+SuitCold) : FMath::Max(ComfortWater,WaterDegrees-SuitHeat);
    return Neutral+(Felt-ComfortWater)*Coupling+EffortHeat*Effort;
}

void UReturnVitals::Advance(float Dt,bool bOnTank,bool bDry,float Effort,const FVector& At)
{
    if (Collapse!=EReturnCollapse::None) return;

    // D10: effort costs breathing gas. Cabin air costs the tank nothing and gives it nothing back.
    Use=bOnTank ? RestLitresPerMinute+EffortLitresPerMinute*Effort : 0;
    Oxygen=FMath::Max(0.f,Oxygen-Use/60*Dt);
    const bool bStarved=bOnTank && Oxygen<=0;
    Breathless=FMath::Clamp(Breathless+(bStarved?Dt/RescueWindow:-Dt/BreathRecovery),0.f,1.f);

    Water=bDry ? BaseWater : WaterAt(At);
    Target=bDry ? CabinTarget : TargetFor(Water,Effort);
    Body=Target+(Body-Target)*FMath::Exp(-Dt/(bDry?CabinSeconds:WaterSeconds));

    // D41: collapse comes from the exposure itself, with health untouched.
    if (Breathless>=1) Collapse=EReturnCollapse::Oxygen;
    else if (Body<=ColdCollapse) Collapse=EReturnCollapse::Cold;
    else if (Body>=HeatCollapse) Collapse=EReturnCollapse::Heat;
}

int32 UReturnVitals::AirStage() const
{
    const float Left=Oxygen/FMath::Max(TankLitres,1.f);
    return Oxygen<=0 ? 3 : Left<=CriticalFraction ? 2 : Left<=LowFraction ? 1 : 0;
}

float UReturnVitals::Frost() const
{
    return FMath::Clamp((FrostFrom-Body)/(FrostFrom-FrostFull),0.f,1.f);
}

float UReturnVitals::Chill() const
{
    return FMath::Clamp((ChillFrom-Body)/(ChillFrom-ColdCollapse),0.f,1.f);
}

float UReturnVitals::Swelter() const
{
    return FMath::Clamp((Body-SwelterFrom)/(HeatCollapse-SwelterFrom),0.f,1.f);
}

float UReturnVitals::Stroke() const
{
    return (1-BreathStrokeLoss*Breathless)*(1-ThermalStrokeLoss*FMath::Max(Chill(),Swelter()));
}
