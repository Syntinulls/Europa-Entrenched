#include "Visor.h"
#include "Camera/CameraComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace { const int32 Frames=24; }               // of each delivered sequence

UReturnVisor::UReturnVisor()
{
    PrimitiveRenderMode=ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
    CaptureSource=ESceneCaptureSource::SCS_SceneColorHDR;   // alpha holds what is left of the world behind
    bCaptureEveryFrame=true;
    bCaptureOnMovement=false;
    bAlwaysPersistRenderingState=true;
    // The renderer's fog starts too far away to touch the arms. Their share of the water is added in M_Visor, see Soak.
    ShowFlags.SetFog(false);
    ShowFlags.SetVolumetricFog(false);
    ShowFlags.SetAtmosphere(false);
    ShowFlags.SetBloom(false);
    ShowFlags.SetMotionBlur(false);
    // Screen-space effects cost more than the arms themselves and change nothing that can be seen on them.
    ShowFlags.SetAmbientOcclusion(false);
    ShowFlags.SetScreenSpaceReflections(false);
    ShowFlags.SetLumenReflections(false);
    ShowFlags.SetLumenGlobalIllumination(false);
    ShowFlags.SetDistanceFieldAO(false);
    ShowFlags.SetContactShadows(false);
    ShowFlags.SetDecals(false);
}

void UReturnVisor::Begin(UCameraComponent* Eye,const TArray<UPrimitiveComponent*>& Worn)
{
    for (UPrimitiveComponent* P:Worn) ShowOnlyComponents.Add(P);
    Picture=NewObject<UTextureRenderTarget2D>(this);
    Picture->RenderTargetFormat=RTF_RGBA16f;
    Picture->ClearColor=FLinearColor(0,0,0,1);
    Picture->AddressX=Picture->AddressY=TA_Clamp;
    Picture->InitAutoFormat(1280,720);
    TextureTarget=Picture;

    for (const TCHAR* Way:{TEXT("Plunge"),TEXT("Exit")})
        for (int32 i=0;i<Frames;i++)
        {
            const FString Name=FString::Printf(TEXT("Glass_%s_%02d"),Way,i);
            Sheets.Add(LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/P01/Art/%s.%s"),*Name,*Name)));
            if (!Sheets.Last()) UE_LOG(LogTemp,Error,TEXT("P01 art  %s is missing. Run Build-Unreal.ps1 -Step Art"),*Name);
        }
    auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/P01/Art/M_Visor.M_Visor"));
    if (!Base) UE_LOG(LogTemp,Fatal,TEXT("Missing M_Visor. Run Build-Unreal.ps1 -Step Art"));
    Over=UMaterialInstanceDynamic::Create(Base,this);
    Over->SetTextureParameterValue(TEXT("Arms"),Picture);
    Eye->PostProcessSettings.AddBlendable(Over,1);
}

void UReturnVisor::TickComponent(float Dt,ELevelTick Type,FActorComponentTickFunction* Function)
{
    // Only the eye this picture belongs to can see it. From outside, or on another player's diver, it is not worth drawing.
    const bool bWanted=CastChecked<APawn>(GetOwner())->IsLocallyViewed();
    if (bWanted && !bCaptureEveryFrame) bCameraCutThisFrame=true;   // nothing of the last picture carries over
    bCaptureEveryFrame=bWanted;
    Super::TickComponent(Dt,Type,Function);
}

FVector UReturnVisor::Left(double Metres) const
{
    const double Way=FMath::Min(Metres,Absorb.Z);
    return FVector(FMath::Exp(-.2*Absorb.X*Way),FMath::Exp(-.2*Absorb.Y*Way),1);   // as M_Visor treats warm light
}

void UReturnVisor::Soak(float Murk,const FVector2D& Lamp,float Light)
{
    Over->SetScalarParameterValue(TEXT("Murk"),Murk);
    Over->SetScalarParameterValue(TEXT("Pale"),Pale);
    Over->SetScalarParameterValue(TEXT("Glare"),Glare);
    Over->SetScalarParameterValue(TEXT("ArmPale"),ArmPale);
    Over->SetVectorParameterValue(TEXT("Absorb"),FLinearColor(Absorb));
    Over->SetVectorParameterValue(TEXT("Soften"),FLinearColor(Soften));
    Over->SetVectorParameterValue(TEXT("Abyss"),Abyss);
    Over->SetVectorParameterValue(TEXT("ArmTint"),ArmTint);
    Over->SetVectorParameterValue(TEXT("ArmHaze"),ArmHaze*Light);
    Over->SetVectorParameterValue(TEXT("LampAt"),FLinearColor(Lamp.X,Lamp.Y,ArmReach));
}

void UReturnVisor::Shine(const FVector& From,const FVector& Aim,double Reach,float Light)
{
    Over->SetVectorParameterValue(TEXT("LampEye"),FLinearColor(From/100));
    Over->SetVectorParameterValue(TEXT("AimEye"),FLinearColor(Aim));
    Over->SetVectorParameterValue(TEXT("Shaft"),FLinearColor(FMath::Cos(FMath::DegreesToRadians(ShaftCone)),float(Reach/100),ShaftPower*Light));
    Over->SetVectorParameterValue(TEXT("ShaftTint"),ShaftTint);
}

void UReturnVisor::Beckon(const FVector& Port,const FVector& Starboard,float Strong)
{
    Over->SetVectorParameterValue(TEXT("Port"),FLinearColor(Port/100));
    Over->SetVectorParameterValue(TEXT("Starboard"),FLinearColor(Starboard/100));
    Over->SetVectorParameterValue(TEXT("Home"),HomeGlow*Strong);
}

void UReturnVisor::Splash(bool bGoingDown)
{
    Age=0;
    bDown=bGoingDown;
}

void UReturnVisor::Advance(float Dt,float Seal)
{
    FVector2D Size(1280,720);
    if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(Size);
    // Half as fine again as the screen at 720p for clean outlines. Large screens need less.
    const double Scale=FMath::Clamp(2560./FMath::Max(Size.X,1.),1.,double(Sharpness));
    const FIntPoint Want(FMath::Max(16,FMath::RoundToInt(Size.X*Scale)),FMath::Max(16,FMath::RoundToInt(Size.Y*Scale)));
    if (Picture->SizeX!=Want.X || Picture->SizeY!=Want.Y) Picture->ResizeTarget(Want.X,Want.Y);

    if (Age>=0) Age+=Dt;
    // The last bubbles are gone by themselves. Beads stay until the visor has carried them out of sight.
    if (Age>=SheetTime && (bDown || Seal<=0)) Age=-1;
    const float Exact=Age<0 ? -1.f : FMath::Min(Age/SheetTime*(Frames-1)+.01f,float(Frames-1));
    const int32 Frame=FMath::FloorToInt(Exact);
    Over->SetScalarParameterValue(TEXT("Frame"),Frame);
    Over->SetScalarParameterValue(TEXT("Sink"),bDown?1.f:0.f);
    Over->SetScalarParameterValue(TEXT("Lift"),1-FMath::SmoothStep(0.f,1.f,Seal));   // the travel of the mask on the HUD
    UTexture2D* Now=Frame<0 ? nullptr : Sheets[Frame+(bDown?0:Frames)].Get();
    if (Now && Now!=Shown) Over->SetTextureParameterValue(TEXT("Sheet"),Shown=Now);
    // Coming up, the first pictures differ only in how much of the glass is wet. Passing from one to the next hides the steps.
    const bool bWetting=Frame>=0 && Frame<4 && !bDown;
    if (bWetting) Over->SetTextureParameterValue(TEXT("Next"),Sheets[Frames+Frame+1]);
    Over->SetScalarParameterValue(TEXT("Mix"),bWetting?Exact-Frame:0.f);
}
