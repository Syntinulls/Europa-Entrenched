#include "Visor.h"
#include "Camera/CameraComponent.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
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
            Sheets.Add(LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/P02/Art/%s.%s"),*Name,*Name)));
            if (!Sheets.Last()) UE_LOG(LogTemp,Error,TEXT("P02 art  %s is missing. Run Build-Unreal.ps1 -Step Art"),*Name);
        }
    auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/P02/Art/M_Visor.M_Visor"));
    if (!Base) UE_LOG(LogTemp,Fatal,TEXT("Missing M_Visor. Run Build-Unreal.ps1 -Step Art"));
    Over=UMaterialInstanceDynamic::Create(Base,this);
    Over->SetTextureParameterValue(TEXT("Arms"),Picture);
    Eye->PostProcessSettings.AddBlendable(Over,1);
    Sight=Eye;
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
    // The place was worked out for the usual width of view. The pass works in the wider picture.
    Over->SetVectorParameterValue(TEXT("LampAt"),FLinearColor(.5f+(Lamp.X-.5f)/Wide,.5f+(Lamp.Y-.5f)/Wide,ArmReach/Wide));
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
    // The cameras open as the faceplate comes down, by as much as the lens takes from beyond the rim, and the pass brings the picture back to
    // size. So the middle of the view keeps its size all the way, and the band along the rim has real picture to bend.
    Wide=1+float(Curve.X)*FMath::SmoothStep(0.f,1.f,Seal);
    Shape=float(Size.X/FMath::Max(Size.Y,1.));
    Over->SetVectorParameterValue(TEXT("Lens"),FLinearColor(Curve.X,Curve.Y,1/Wide));
    Over->SetVectorParameterValue(TEXT("Rim"),FLinearColor(FMath::Max(Edge.X,Curve.Y),Edge.Y,Edge.Z));   // a band wider than the corners are round would meet itself
    Over->SetVectorParameterValue(TEXT("Glint"),FLinearColor(Gleam.X,Gleam.Y,Gleam.Z));
    static IConsoleVariable* const Sharpen=IConsoleManager::Get().FindConsoleVariable(TEXT("r.Tonemapper.Sharpen"));
    if (Sharpen) Sharpen->Set(Curve.X>0?Keen*(Wide-1)/float(Curve.X):0.f,ECVF_SetByCode);
    UTexture2D* Now=Frame<0 ? nullptr : Sheets[Frame+(bDown?0:Frames)].Get();
    if (Now && Now!=Shown) Over->SetTextureParameterValue(TEXT("Sheet"),Shown=Now);
    // Coming up, the first pictures differ only in how much of the glass is wet. Passing from one to the next hides the steps.
    const bool bWetting=Frame>=0 && Frame<4 && !bDown;
    if (bWetting) Over->SetTextureParameterValue(TEXT("Next"),Sheets[Frames+Frame+1]);
    Over->SetScalarParameterValue(TEXT("Mix"),bWetting?Exact-Frame:0.f);
}

namespace
{
    // The rim's inner outline as M_Visor has it: a rounded rectangle, Half from the middle to its sides. How far a place lies beyond it
    // (less than nothing inside), and the way straight out through it there. P and Half in half heights of the view.
    double Beyond(const FVector2D& P,const FVector2D& Half,double Round,FVector2D& Outward)
    {
        const FVector2D Corner=P.GetAbs()-(Half-FVector2D(Round,Round));
        Outward=Corner.X>0 && Corner.Y>0 ? Corner.GetSafeNormal() : Corner.X>Corner.Y ? FVector2D(1,0) : FVector2D(0,1);
        Outward*=FVector2D(P.X<0?-1:1,P.Y<0?-1:1);
        return FVector2D(FMath::Max(Corner.X,0.),FMath::Max(Corner.Y,0.)).Size()+FMath::Min(FMath::Max(Corner.X,Corner.Y),0.)-Round;
    }
}

FVector2D UReturnVisor::Taken(const FVector2D& P) const
{
    FVector2D Outward;
    const double Band=FMath::Max(Curve.Y,.001), Share=FMath::Clamp(1+Beyond(P,FVector2D(Shape-Edge.Y,1-Edge.Y),FMath::Max(Edge.X,Curve.Y),Outward)/Band,0.,1.);
    return P+Outward*(Wide-1)*Share*Share;
}

float UReturnVisor::Widened(float Degrees) const
{
    return float(FMath::RadiansToDegrees(2*FMath::Atan(FMath::Tan(FMath::DegreesToRadians(double(Degrees))/2)*Wide)));
}

FVector2D UReturnVisor::Bent(const FVector2D& Glass) const
{
    // The study takes the mark for a place P from P * (1 + Mark * the other axis squared), both measured from the centre in half widths
    // and half heights. This is that rule the other way round: a few rounds settle it far within a pixel.
    const FVector2D Q=Glass*2-FVector2D(1,1);
    FVector2D P=Q;
    for (int32 i=0;i<6;i++) P=FVector2D(Q.X/(1+Mark.X*P.Y*P.Y),Q.Y/(1+Mark.Y*P.X*P.X));
    return P*.5+FVector2D(.5,.5);
}

FVector2D UReturnVisor::Through(const FVector2D& Flat) const
{
    // M_Visor takes the picture for a place P of the glass from Taken(P). This is that rule the other way round. The band moves a place
    // only along the way straight out through the rim, and that way is the same at P and at Q, so the place is found on it in one step.
    // Q lies Far beyond the rim's inner outline. P lies the share S of the band's width into the band, where
    // Band * (S - 1) + (Wide - 1) * S * S is Far. Beyond the outline the way is the full one.
    const FVector2D Half(Shape,1), Q=(Flat*2-FVector2D(1,1))*Half;
    FVector2D Outward;
    const double Band=FMath::Max(Curve.Y,.001), Far=Beyond(Q,Half-FVector2D(Edge.Y,Edge.Y),FMath::Max(Edge.X,Curve.Y),Outward), More=Wide-1;
    if (Far<=-Band || More<=0) return Flat;
    const double S=FMath::Min((FMath::Sqrt(Band*Band+4*More*(Band+Far))-Band)/(2*More),1.);
    const double Near=S<1 ? Band*(S-1) : Far-More;
    return (Q-Outward*(Far-Near))/Half*.5+FVector2D(.5,.5);
}

void UReturnVisor::Pane(UCanvas* On,UMaterialInstanceDynamic* Layer,float Drop,const FLinearColor& Ink) const
{
    // M_Pane works the band out for every pixel, as M_Visor does for the view behind it, so the two cannot part.
    Layer->SetVectorParameterValue(TEXT("Lens"),FLinearColor((Wide-1)*Skin,Curve.Y,0));
    Layer->SetVectorParameterValue(TEXT("Pane"),FLinearColor(On->SizeY>0?float(On->SizeX)/On->SizeY:Shape,FMath::Max(Edge.X,Curve.Y),Edge.Y));
    FCanvasTileItem Item(FVector2D(0,Drop),Layer->GetRenderProxy(),FVector2D(On->SizeX,On->SizeY));
    Item.SetColor(Ink);
    On->DrawItem(Item);
}

void UReturnVisor::Lay(UCanvas* On,const FTexture* Still,const FMaterialRenderProxy* Proxy,FVector2D At,FVector2D Size,float Drop,const FLinearColor& Ink,int32 Blend,float Fold) const
{
    // A net of small flat pieces, each corner put where the lens shows it. With Fold, more rings of pieces carry the picture on beyond its
    // rim, folded back on itself, so what the lens draws in from the edges is not left bare and nothing is drawn out in streaks.
    const FVector2D Whole(On->SizeX,On->SizeY);
    const double Cell=32*Whole.Y/720;
    const int32 Across=FMath::Clamp(FMath::CeilToInt(Size.X/Cell),1,64), Down=FMath::Clamp(FMath::CeilToInt(Size.Y/Cell),1,40);
    const FVector2D Step(Size.X/Across,Size.Y/Down);
    const int32 RingX=Fold>0?FMath::CeilToInt(Fold/Step.X):0, RingY=Fold>0?FMath::CeilToInt(Fold/Step.Y):0;
    const auto Corner=[&](int32 i,int32 j,FVector2D& Put,FVector2D& UV)
    {
        const FVector2D In(double(i-RingX)/Across,double(j-RingY)/Down);
        UV=FVector2D(In.X<0?-In.X:In.X>1?2-In.X:In.X,In.Y<0?-In.Y:In.Y>1?2-In.Y:In.Y);
        Put=Bent((At+In*Size)/Whole)*Whole+FVector2D(0,Drop);
    };
    TArray<FCanvasUVTri> Net;
    Net.Reserve((Across+2*RingX)*(Down+2*RingY)*2);
    for (int32 j=0;j<Down+2*RingY;j++)
        for (int32 i=0;i<Across+2*RingX;i++)
        {
            FVector2D P[4], T[4];
            Corner(i,j,P[0],T[0]); Corner(i+1,j,P[1],T[1]); Corner(i+1,j+1,P[2],T[2]); Corner(i,j+1,P[3],T[3]);
            for (const int32 k:{1,2})
            {
                FCanvasUVTri Piece;
                Piece.V0_Pos=P[0]; Piece.V1_Pos=P[k]; Piece.V2_Pos=P[k+1];
                Piece.V0_UV=T[0]; Piece.V1_UV=T[k]; Piece.V2_UV=T[k+1];
                Piece.V0_Color=Piece.V1_Color=Piece.V2_Color=Ink;
                Net.Add(Piece);
            }
        }
    FCanvasTriangleItem Item(Net,Still?Still:GWhiteTexture);
    Item.MaterialRenderProxy=Proxy;
    Item.BlendMode=Blend>=0 ? ESimpleElementBlendMode(Blend) : SE_BLEND_Translucent;   // a triangle item is opaque unless told otherwise
    On->DrawItem(Item);
}
