#include "ReturnWater.h"
#include "Return.h"
#include "ReturnSound.h"
#include "Components/DecalComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
    template<class T> T* Picked(const FString& Name)
    {
        T* Found=LoadObject<T>(nullptr,*FString::Printf(TEXT("/Game/P02/Art/%s.%s"),*Name,*Name));
        if (!Found) UE_LOG(LogTemp,Error,TEXT("P02 art  %s is missing. Run Build-Unreal.ps1 -Step Art"),*Name);
        return Found;
    }
    const double TrunkHalf=44;                             // cm a bubble may stray from the middle of the trunk

    void Contain(FVector& At)
    {
        if (At.Z<P02::Keel-20) return;
        At.X=FMath::Clamp(At.X,P02::HatchMid.X-TrunkHalf,P02::HatchMid.X+TrunkHalf);
        At.Y=FMath::Clamp(At.Y,P02::HatchMid.Y-TrunkHalf,P02::HatchMid.Y+TrunkHalf);
    }
}

UInstancedStaticMeshComponent* UReturnWater::Cards(const FString& Color,const FString& Bump,float Grid,int32 Count)
{
    auto* Set=NewObject<UInstancedStaticMeshComponent>(GetOwner());
    Set->SetMobility(EComponentMobility::Movable);
    Set->SetStaticMesh(Picked<UStaticMesh>(TEXT("Water_Card")));
    Set->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Set->SetCastShadow(false);
    Set->bReceivesDecals=false;
    Set->SetNumCustomDataFloats(2);                        // cell of the atlas, and how much of it shows
    auto* Look=UMaterialInstanceDynamic::Create(Picked<UMaterialInterface>(TEXT("M_Water")),this);
    Look->SetTextureParameterValue(TEXT("Color"),Picked<UTexture2D>(Color));
    Look->SetTextureParameterValue(TEXT("Normal"),Picked<UTexture2D>(Bump));
    Look->SetScalarParameterValue(TEXT("Grid"),Grid);
    Set->SetMaterial(0,Look);
    Set->SetVisibility(false);
    Set->RegisterComponent();                              // loose in the world: the water does not travel with the diver
    TArray<FTransform> Places;
    Places.Init(FTransform(FQuat::Identity,FVector(0,0,-5000),FVector(1e-3)),Count);
    Set->AddInstances(Places,false,true);
    return Set;
}

void UReturnWater::Begin()
{
    // Everything is loaded now, so the first crossing shows nothing late.
    for (int32 i=0;i<3;i++) Sets.Add(Cards(FString::Printf(TEXT("Water_Cluster_%d"),i),FString::Printf(TEXT("Water_Cluster_%d_N"),i),8,Most));
    for (int32 i=0;i<4;i++) Sets.Add(Cards(FString::Printf(TEXT("Water_Single_%d"),i),FString::Printf(TEXT("Water_Single_%d_N"),i),1,Most));
    for (int32 i=0;i<RingFrames;i++) Rings.Add(Picked<UTexture2D>(FString::Printf(TEXT("Water_Ring_%02d"),i)));
    Surface=Cards(TEXT("Water_Ring_00"),TEXT("T_Flat"),1,1);
    Surface->SetTranslucentSortPriority(2);
    for (const auto& Set:Sets)
    {
        // Some of them pass right in front of the lamp, and the rest pass where no lamp reaches.
        auto* Look=CastChecked<UMaterialInstanceDynamic>(Set->GetMaterial(0));
        Look->SetScalarParameterValue(TEXT("Bright"),PlumeBright);
        Look->SetScalarParameterValue(TEXT("Fill"),PlumeFill);
    }
    SurfaceLook=CastChecked<UMaterialInstanceDynamic>(Surface->GetMaterial(0));
    Surface->UpdateInstanceTransform(0,FTransform(FQuat::Identity,FVector(P02::HatchMid.X,P02::HatchMid.Y,P02::Water+.6),FVector(1)),true,true,true);
    Deck=NewObject<UDecalComponent>(GetOwner());
    Deck->DecalSize=FVector(5,100,100);                    // the deck and the raised frame, and nothing taller
    DeckLook=UMaterialInstanceDynamic::Create(Picked<UMaterialInterface>(TEXT("M_Wet")),this);
    Deck->SetDecalMaterial(DeckLook);
    Deck->SetWorldLocationAndRotation(FVector(P02::HatchMid.X,P02::HatchMid.Y,P02::Deck+1.5),FRotator(-90,0,0));
    Deck->SetVisibility(false);
    Deck->RegisterComponent();
    Restart();
}

void UReturnWater::Restart()
{
    Live.Reset();
    Chance.Initialize(71);
    Since=Circle=Out=-1;
    Fade=1;
    Soak=0;
    Owed[0]=Owed[1]=0;
    bCut=bRush=false;
    bFresh=true;
    for (const auto& Set:Sets) Set->SetVisibility(false);
    if (Surface) Surface->SetVisibility(false);
    if (Deck) Deck->SetVisibility(false);
}

void UReturnWater::Cut()
{
    Since=-1;
    bCut=true;
    for (FBubble& B:Live) B.Life=FMath::Min(B.Life,B.Age+CutTime);
}

void UReturnWater::Emit(float Dt,const FReturnHeard& Now)
{
    // A first handful as the boots break the surface, then the pocket of air behind the body closes and lets go of the rest.
    const float Burst=.5f*(1-FMath::SmoothStep(.02f,.12f,Since));
    const float Rate=FMath::Max(Burst,FMath::SmoothStep(.06f,PlumePeak,Since)*(1-FMath::SmoothStep(PlumePeak+.04f,PlumeLast,Since)));
    for (int32 i:{0,1})
    {
        Owed[i]+=(i?Singles:Clusters)*Rate*Dt;
        for (;Owed[i]>=1;Owed[i]--)
        {
            FBubble B;
            B.Kind=i ? 3+Chance.RandHelper(4) : Chance.RandHelper(3);
            // Inside the trunk they stay close to the body. Below it the pocket bursts outward and rises past the visor on every side,
            // a little more of it where the diver is looking.
            const bool bOpen=Now.Ear.Z<P02::Keel-20;
            const double Turn=Chance.FRand()<.45f ? FMath::DegreesToRadians(Now.Aim.Yaw+Chance.FRandRange(-62.f,62.f)) : Chance.FRandRange(0.f,2*PI);
            const double Far=bOpen ? Chance.FRandRange(42.f,130.f) : FMath::Sqrt(Chance.FRandRange(.06f,1.f))*36;
            // The pocket is as tall as the body that made it, so some of it is already half way up.
            const double Up=FMath::Square(Chance.FRand())*150*FMath::SmoothStep(.1f,.4f,Since);
            const FVector Root=bOpen ? FVector(Now.Ear.X,Now.Ear.Y,Now.Ear.Z-135) : Now.Boots;
            B.At=Root+FVector(FMath::Cos(Turn)*Far,FMath::Sin(Turn)*Far,Up-4);
            const bool bUnderHull=bOpen && (FMath::Abs(B.At.X-P02::HatchMid.X)>TrunkHalf || FMath::Abs(B.At.Y-P02::HatchMid.Y)>TrunkHalf);
            B.Top=bUnderHull ? P02::Keel-8 : P02::Water;
            B.At.Z=FMath::Min(B.At.Z,B.Top-6);
            if (!bUnderHull) Contain(B.At);
            B.Size=i ? Chance.FRandRange(1.6f,5.5f) : Chance.FRandRange(30.f,58.f);
            B.Rise=FVector(FMath::Cos(Turn)*Chance.FRandRange(0.f,26.f),FMath::Sin(Turn)*Chance.FRandRange(0.f,26.f),Chance.FRandRange(150.f,330.f));
            B.Life=FMath::Min(Chance.FRandRange(.42f,.8f),PlumeGone-Since);
            B.Phase=Chance.FRandRange(0.f,2*PI);
            if (B.Life>.12f) Live.Add(B);
        }
    }
}

void UReturnWater::Advance(float Dt,const FReturnHeard& Now)
{
    const bool bDown=Now.bCrossing && !Now.bRising;
    if (bFresh) { bBoots=Now.bBoots; bUnder=Now.bUnder; bFresh=false; }
    if (Now.bRising) { if (Since>=0 || (Circle>=0 && !bCut)) Cut(); }
    else if (bDown && Now.bBoots && !bBoots)
    {
        Live.Reset();
        Since=Circle=0;
        Fade=1;
        bCut=false;
        Owed[0]=Owed[1]=0;
    }
    if (Now.bRising && bUnder && !Now.bUnder) { Out=0; bRush=false; }
    else if (bDown) bRush=true;                            // going back in: the deck may not stay wet for the next return
    bBoots=Now.bBoots;
    bUnder=Now.bUnder;

    if (Since>=0)
    {
        Emit(Dt,Now);
        if ((Since+=Dt)>PlumeLast) Since=-1;
    }
    for (int32 i=Live.Num()-1;i>=0;i--)
    {
        FBubble& B=Live[i];
        B.Age+=Dt;
        B.At+=B.Rise*((1-FMath::Exp(-B.Age/.09))*Dt);      // held by the body's wake at first, then free
        if (B.Top>P02::Keel) Contain(B.At);
        if (B.Age>=B.Life || B.At.Z>B.Top-1) Live.RemoveAtSwap(i,EAllowShrinking::No);
    }
    if (Circle>=0)
    {
        if (bCut) Fade-=Dt/CutTime;
        if ((Circle+=Dt)>=RingTime || Fade<=0) Circle=-1;
    }
    if (Out>=0)
    {
        Out+=Dt;
        const float Due=FMath::SmoothStep(0.f,SoakTime,Out)*(1-FMath::SmoothStep(DryFrom,DryBy,Out));
        Soak=FMath::Max(0.f,bRush ? Soak-Dt/.8f : Out<DryFrom ? FMath::Max(Soak,Due) : FMath::Min(Soak,Due));
        if (Soak<=0 && (bRush || Out>SoakTime)) Out=-1;
    }
    Draw(Now);
}

void UReturnWater::Draw(const FReturnHeard& Now)
{
    const FVector Side=FRotationMatrix(Now.Aim).GetUnitAxis(EAxis::Y);
    TArray<FTransform> Places[Kinds];
    TArray<float> Shown[Kinds];
    for (const FBubble& B:Live)
    {
        if (Places[B.Kind].Num()>=Most) continue;
        FVector Face=Now.Ear-B.At;
        if (!Face.Normalize()) continue;
        const FVector Right=(Side-Face*(Side|Face)).GetSafeNormal(1e-6,FVector::RightVector);
        const bool bCluster=B.Kind<3;
        const double Sway=bCluster ? .12*FMath::Sin(B.Age*7+B.Phase) : .25*FMath::Sin(B.Age*13+B.Phase);
        const FQuat Turn=FQuat(Face,Sway)*FQuat(FMatrix(Right,Face^Right,Face,FVector::ZeroVector));
        const float Size=B.Size*.01f*(.8f+.35f*B.Age/FMath::Max(B.Life,.01f));     // air swells as it rises
        Places[B.Kind].Add(FTransform(Turn,B.At,FVector(Size,Size,1)));
        const float Solid=FMath::SmoothStep(0.f,.05f,B.Age)*FMath::SmoothStep(0.f,FMath::Min(.1f,B.Life*.5f),B.Life-B.Age)*FMath::Clamp((B.Top-float(B.At.Z))/10,0.f,1.f);
        Shown[B.Kind].Add(bCluster ? float(FMath::Clamp(int32(B.Age/.9f*64),0,63)) : 0.f);
        Shown[B.Kind].Add(Solid);
    }
    for (int32 k=0;k<Kinds;k++)
    {
        auto* Set=Sets[k].Get();
        const int32 Count=Places[k].Num();
        if (Set->IsVisible()!=(Count>0)) Set->SetVisibility(Count>0);
        if (!Count) continue;
        // Under the surface they are behind it for an eye above, and in front of it for an eye below.
        const int32 Order=Now.bUnder?1:-1;
        if (Set->TranslucencySortPriority!=Order) Set->SetTranslucentSortPriority(Order);
        const FVector Rest=Places[k][0].GetLocation();
        while (Places[k].Num()<Most) { Places[k].Add(FTransform(FQuat::Identity,Rest,FVector(1e-3))); Shown[k].Add(0); Shown[k].Add(0); }
        for (int32 i=0;i<Most;i++) Set->SetCustomData(i,MakeArrayView(&Shown[k][i*2],2),false);
        Set->BatchUpdateInstancesTransforms(0,Places[k],true,true,true);
    }
    const int32 Frame=Ring();
    if (Surface->IsVisible()!=(Frame>=0)) Surface->SetVisibility(Frame>=0);
    if (Frame>=0)
    {
        SurfaceLook->SetTextureParameterValue(TEXT("Color"),Rings[Frame]);
        Surface->SetCustomDataValue(0,1,FMath::Clamp(Fade,0.f,1.f),true);
    }
    if (Deck->IsVisible()!=(Soak>.002f)) Deck->SetVisibility(Soak>.002f);
    if (Soak>.002f) DeckLook->SetScalarParameterValue(TEXT("Wet"),Soak);
}
