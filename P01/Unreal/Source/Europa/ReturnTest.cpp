#include "Return.h"
#include "Cues.h"
#include "Panels.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/HUD.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "ProceduralMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMeshActor.h"
#include "UObject/UObjectIterator.h"
#include "AudioMixerBlueprintLibrary.h"
#include "Components/AudioComponent.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/Paths.h"
#include "DynamicRHI.h"
#include "RenderTimer.h"
#include "UnrealClient.h"

// -ReturnTest runs one scripted trial. It presses the real keyboard, mouse and controller bindings through
// the engine input stack, times the D37 and D49 responses and checks the MOV-02 hatch rules every frame.
// A survival section then measures oxygen and temperature (SUR-09) and takes each exposure to its rescue and blackout.
// Results go to the log as "P01 ..." lines and screenshots as P01-*.png. Physical devices are ignored meanwhile.
// -ReturnQuiet skips the screenshots so frame pacing can be read without them.
struct FReturnRoute
{
    AReturnDiver* D=nullptr;
    AReturnController* PC=nullptr;
    TArray<TFunction<bool(float)>> Steps;   // each receives seconds since it began and returns true when finished
    int32 Step=0, Checks=0, Failed=0, Breaches=0, Flips=0, Turns=0;
    float Since=0, Dt=0, NextFlip=0, Worst=0, SwingWorst=0;
    bool bDone=false, bShot=false;
    uint64 LastTap=0;
    TMap<FKey,float> Sticks;                // controller axes held this frame
    TArray<FKey> Release;                   // taps to let go on the next frame
    FVector2D Mouse=FVector2D::ZeroVector;  // degrees to send this frame
    FVector Mark=FVector::ZeroVector;
    double Peak=0, PeakArm=0, T90=0, Top=0, Sum=0, Settle=0, Sent=0, Turned=0, LastAngle=0, Clock=0, LastGone=0, LastTime=0, Ended=0, Asked=0;
    int32 Samples=0, Sign=0, Hitches=0, ShotHitches=0, FlashHitches=0, Pinched=0, Scraped=0, Moves=0, Short=0, Early=0;
    FVector Grip=FVector::ZeroVector;
    double Drift=0, Loose=0, Widest=0;
    int32 Gaping=0, Rushed=0, Hasty=0, Surfaces=0, Splashes=0, Necks=0, Doubled=0, Unlike=0, Idle=0, Own=0, Others=0;
    double Torn=0, TornMost=0;              // cm the suit's own arms left their shoulders, in this passage and in the whole trial
    FVector Joined[2]={FVector::ZeroVector,FVector::ZeroVector};
    bool bUnderWas=false, bWetWas=false;
    double PassageWas=0;
    FVector Seated=FVector::ZeroVector;
    TWeakObjectPtr<ACameraActor> Outside;   // looks at the suit in the last stage
    // The crossing, watched on every frame: what was felt, where the body was, and what was foretold.
    int32 Falls=0, LandedAtStart=0, BlowsAtStart[3]={0,0,0}, BuzzAtStart=0, Lifted=0, Covered=0, Afloat=0, LeftDeck=0;
    float DeepestLeaf=0;
    bool bBelowDeck=false, bStarted=false;
    EReturnPlace PlaceWas=EReturnPlace::Cabin;
    double Foretold=-1, Wrong=0, Lurch=0, LurchMost=0, SagMost=0, Stray=0;
    FVector JointWas[3]={FVector::ZeroVector,FVector::ZeroVector,FVector::ZeroVector}, EyeWas=FVector::ZeroVector;
    int32 Cloudy=0;                         // frames with water before the eye long after leaving it
    int32 Calm=0;                           // frames to pass over after a test moved the diver by hand
    TMap<FString,double> When;              // seconds from the key press to each event of one crossing
    bool bPanesWere=false;
    uint64 ShotFrame=0;
    int32 Leaks=0, Refills=0, HealthLost=0, LastResets=0, Before=0;   // survival rules watched on every frame
    float LastOxygen=-1;
    double PeakBeam=0, Entry=0, TFrost=0, TWeak=0, THalf=0, Half=0;
    bool bQuiet=false;
    TMap<FString,double> Result;
    FString Undo;
    FRandomStream Random{7};

    UReturnMovement* Swim() const { return D->Swimmer; }
    UReturnVitals* V() const { return D->Vitals; }
    void Note(const FString& Text) { UE_LOG(LogTemp,Display,TEXT("P01 %s"),*Text); }
    void Check(bool bOk,const FString& Text)
    {
        Checks++;
        if (!bOk) Failed++;
        UE_LOG(LogTemp,Display,TEXT("P01 %s  %s"),bOk?TEXT("PASS"):TEXT("FAIL"),*Text);
    }
    // Each capture is logged with its camera and lamp state so comparisons can be repeated (D07a).
    void Shot(const TCHAR* Name)
    {
        if (bQuiet) return;
        ShotFrame=GFrameCounter;
        const FVector Eye=D->EyeAt();
        Note(FString::Printf(TEXT("capture  P01-%s.png   eye %.0f %.0f %.0f cm   yaw %.0f pitch %.0f   lamp %s, reaching %.1f m at %.2f of its power"),Name,Eye.X,Eye.Y,Eye.Z,D->Aim.Yaw,D->Aim.Pitch,D->Beam->IsVisible()?TEXT("on"):TEXT("off"),D->Reached/100,D->Near));
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("P01-%s.png"),Name),true,false);
    }
    // The same view again with the lamp switched off, then on again.
    void Pair(const TCHAR* Lit,const TCHAR* Dark)
    {
        Do([this,Lit]{ Shot(Lit); });
        Wait(.3f);
        Do([this]{ Tap(EKeys::F); });
        Wait(.5f);
        Do([this,Dark]{ Shot(Dark); });
        Wait(.3f);
        Do([this]{ Tap(EKeys::F); });
        Wait(.3f);
    }

    void Key(const FKey& K,bool bDown) { PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,bDown?IE_Pressed:IE_Released,bDown?1.f:0.f)); }
    bool CanTap() const { return GFrameCounter>=LastTap+3; }   // leaves a released frame between presses
    void Tap(const FKey& K) { Key(K,true); Release.Add(K); LastTap=GFrameCounter; }
    void Stick(const FKey& K,float Value)
    {
        if (Value!=0) Sticks.Add(K,Value);
        else if (Sticks.Remove(K)) PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,IE_Axis,0.f,1));
    }
    // Steers with the mouse toward a heading. True once within a third of a degree.
    bool Face(double Yaw,double Pitch)
    {
        const double Limit=360*Dt;
        const double Y=FRotator::NormalizeAxis(Yaw-D->Aim.Yaw), P=FMath::Clamp(Pitch,-87.,87.)-D->Aim.Pitch;
        Mouse+=FVector2D(FMath::Clamp(Y,-Limit,Limit),FMath::Clamp(P,-Limit,Limit));
        return FMath::Abs(Y)<.3 && FMath::Abs(P)<.3;
    }
    // The same with the right stick, for checks that must be the controller's alone.
    bool FacePad(double Yaw,double Pitch)
    {
        const double Y=FRotator::NormalizeAxis(Yaw-D->Aim.Yaw), P=FMath::Clamp(Pitch,-87.,87.)-D->Aim.Pitch;
        const auto Push=[this](const FKey& K,double Error)
        {
            const double Rate=FMath::Clamp(Error*6,-double(PC->StickDegrees),double(PC->StickDegrees));
            Stick(K,FMath::Abs(Rate)<1 ? 0.f : float(FMath::Sign(Rate)*(.16+.84*FMath::Abs(Rate)/PC->StickDegrees)));
        };
        Push(EKeys::Gamepad_RightX,Y);
        Push(EKeys::Gamepad_RightY,P);
        return FMath::Abs(Y)<1.5 && FMath::Abs(P)<1.5;
    }
    bool FaceAt(const FVector& Point)
    {
        const FRotator R=(Point-D->EyeAt()).Rotation();
        return Face(R.Yaw,R.Pitch);
    }
    FVector HatchPoint() const
    {
        return FVector(P01::HatchMid.X,P01::HatchMid.Y,D->Place==EReturnPlace::Cabin?P01::Deck:P01::Keel);
    }
    // Test setup only: places the swimmer at rest with a fresh body.
    void Put(const FVector& At,double Yaw,double Pitch)
    {
        D->SetActorLocation(At,false,nullptr,ETeleportType::TeleportPhysics);
        D->Aim=FRotator(Pitch,Yaw,0);
        D->LookRate=D->Sway=FVector2D::ZeroVector;
        Swim()->Velocity=FVector::ZeroVector;
        Swim()->Fatigue=0;
        Swim()->Bumps=0;
    }
    // Test setup only: afloat at rest in the standard trial with a chosen amount of air and a settled body.
    void Float(const FVector& At,double Yaw,double Pitch,float Litres)
    {
        D->Trial=EReturnTrial::Standard;
        if (D->Place!=EReturnPlace::Water || D->Ended>=0)
        {
            D->ResetTrial();
            D->Afloat(At,Yaw);
        }
        Put(At,Yaw,Pitch);
        V()->Restore(Litres);
        LastOxygen=-1;
    }
    void Pace(float Times) { UGameplayStatics::SetGlobalTimeDilation(D,Times); }   // long exposures run on a faster clock
    void Forward(int32 Device,bool bOn)
    {
        if (Device==0) Key(EKeys::W,bOn);
        else Stick(EKeys::Gamepad_LeftY,bOn?1.f:0.f);
    }

    void Do(TFunction<void()> F) { Steps.Add([F](float){ F(); return true; }); }
    void Wait(float Seconds) { Steps.Add([Seconds](float T){ return T>=Seconds; }); }
    void Run(float Seconds,TFunction<void(float)> F) { Steps.Add([Seconds,F](float T){ F(T); return T>=Seconds; }); }
    void Until(const TCHAR* What,float Limit,TFunction<bool()> F)
    {
        Steps.Add([this,What,Limit,F](float T)
        {
            if (F()) return true;
            if (T<Limit) return false;
            Check(false,FString::Printf(TEXT("%s (gave up after %.0f s)"),What,Limit));
            return true;
        });
    }

    void Cabin();
    void Hatch();
    void Swimming();
    void Leg(const TCHAR* Name,const FVector& From,double Pitch,TFunction<void(bool)> Input);
    void Swing(const TCHAR* Name,int32 Device,int32 Axis,double Rate,float Seconds,const TCHAR* Picture=nullptr);
    void Swaying();
    void Return();
    void Stretch(const TCHAR* Name,const FVector& From,double Pitch,TFunction<void(bool)> Input);
    void Exposure(const TCHAR* Name,EReturnTrial Which,EReturnCollapse Expect,double Homeward);
    void Survival();
    FVector InView(const TCHAR* Joint) const { return D->Eye->GetComponentTransform().InverseTransformPosition(D->Body->Where(Joint)); }
    void View(const TCHAR* Name,const FVector& Eye,const FVector& Toward,const FVector& Lamp,float Angle,bool bDark);
    void Scenery();
    void Assets();
    void Suit();
    void Surface();
    void Readout();
    void Tape(const TCHAR* Name,float Seconds);
    void Tape(const TCHAR* Name);
    void Sounds();
    void Pacing();
    FString Tweak(const FString& Name,const FString& Value);   // sets one of the diver's or the visor's settings and returns what it was
    void Pane();
    void Impact();
    void Depths();
    // Step 3: the pod's call on the visor and its lamps, the prompts, the two panels and the wrist's timing.
    void Step3();
    // Step 4: the thermometer on both displays, the lamps going dark with distance, and the way home without them.
    void Step4();
    void Arrows();                          // its first half: the thermometer alone, with the speed and the running light of its arrows
    int32 Level(double X0,double Y0,double X1,double Y1,double Rank) const;   // 0 to 255, of the pixel that Rank of the part is no brighter than
    void Beat();
    void Onset() { Until(TEXT("wait for the call"),6,[this]{ return D->Sound->SinceBeacon>=0 && D->Sound->SinceBeacon<.05f; }); }
    void Legible(const TCHAR* Say,double X0,double X1);
    double Contrast(double X0,double Y0,double X1,double Y1,double Lit) const;   // pixels of the 1280 x 720 frame
    double Lead[3]={-1,-1,-1};              // when each arrow was last fully lit
    float BeatWas=0;
    int32 Beats=0, Late=0, Heard=0, Stale=0, Surplus=0, Plain=0, Spoken[4]={0,0,0,0};
    void Listen() { const TCHAR* N[]={TEXT("Helmet_Low"),TEXT("Helmet_Critical"),TEXT("Helmet_Depleted"),TEXT("Low_Air")}; for (int32 i=0;i<4;i++) Spoken[i]=D->Sound->Heard(N[i]); }
    FString Told() { int32 W[4]; FMemory::Memcpy(W,Spoken,sizeof(W)); Listen(); return FString::Printf(TEXT("%d%d%d%d"),Spoken[0]-W[0],Spoken[1]-W[1],Spoken[2]-W[2],Spoken[3]-W[3]); }   // low, critical, depleted, old cue since the last look
    double BeatAt=0, Uneven=0;
    TWeakObjectPtr<UAudioComponent> PulseWas;
    TWeakObjectPtr<AActor> Block;
    TArray<TObjectPtr<UMaterialInterface>> Panes;
    TArray<FColor> Earlier;
    TArray<FColor> Taken;                   // the last picture read back, with the HUD on it
    FIntPoint TakenSize=FIntPoint(1,1);
    FDelegateHandle Handed;
    // Two steps: ask for the picture on the screen, then wait until it has been handed over instead of written to a file.
    void Look()
    {
        Do([this]
        {
            Taken.Reset();
            ShotFrame=GFrameCounter;
            Handed=UGameViewportClient::OnScreenshotCaptured().AddLambda([this](int32 X,int32 Y,const TArray<FColor>& Bits){ TakenSize=FIntPoint(X,Y); Taken=Bits; });
            FScreenshotRequest::RequestScreenshot(TEXT("P01-measured.png"),true,false);
        });
        Until(TEXT("read the screen"),3,[this]{ return Taken.Num()>0; });
        Do([this]{ UGameViewportClient::OnScreenshotCaptured().Remove(Handed); Taken.SetNumZeroed(FMath::Max(TakenSize.X*TakenSize.Y,1)); });
    }
    // Linear light of the pixels in a part of the picture given in shares of its width and height.
    TArray<FLinearColor> Part(double X0,double Y0,double X1,double Y1) const
    {
        TArray<FLinearColor> Out;
        for (int32 Y=FMath::Max(0,int32(Y0*TakenSize.Y));Y<FMath::Min(TakenSize.Y,int32(Y1*TakenSize.Y));Y++)
            for (int32 X=FMath::Max(0,int32(X0*TakenSize.X));X<FMath::Min(TakenSize.X,int32(X1*TakenSize.X));X++) Out.Add(FLinearColor(Taken[Y*TakenSize.X+X]));
        return Out;
    }
    static double Bright(const FLinearColor& C) { return .2126*C.R+.7152*C.G+.0722*C.B; }
    static FLinearColor Mean(const TArray<FLinearColor>& In)
    {
        FLinearColor Sum(0,0,0,0);
        for (const FLinearColor& C:In) Sum+=C;
        return Sum/float(FMath::Max(In.Num(),1));
    }
    static double Share(const TArray<FLinearColor>& In,double At)   // the brightness that this share of the pixels stays below
    {
        TArray<double> All;
        for (const FLinearColor& C:In) All.Add(Bright(C));
        All.Sort();
        return All[FMath::Clamp(int32(At*All.Num()),0,All.Num()-1)];
    }
    void Watch();
    void Tick(float InDt);
};

void FReturnRoute::Cabin()
{
    Wait(1.5f);
    Do([this]
    {
        const FVector At=D->GetActorLocation();
        Note(FString::Printf(TEXT("stand  capsule radius %.0f half-height %.0f / crouched %.0f / swimming %.0f cm, eye %.0f cm above deck, hatch opening %.0f x %.0f cm, trunk %.0f cm below deck"),
            P01::Radius,P01::StandHalf,P01::CrouchHalf,P01::SwimHalf,D->EyeAt().Z-P01::Deck,P01::HatchHalf.X*2,P01::HatchHalf.Y*2,P01::Deck-P01::Keel));
        Check(D->Place==EReturnPlace::Cabin && D->Seal==0 && !D->OnTank(),TEXT("starts dry with the helmet open on cabin air"));
        Check(FMath::Abs(At.Z-(P01::Deck+P01::StandHalf))<4,FString::Printf(TEXT("stands on the deck (centre %.1f cm above it)"),At.Z-P01::Deck));
        Shot(TEXT("01-cabin"));
    });
    Wait(.3f);
    Do([this]{ Peak=0; Key(EKeys::W,true); });
    Run(.9f,[this](float){ Peak=FMath::Max(Peak,D->GetVelocity().Size2D()); });
    Do([this]
    {
        Key(EKeys::W,false);
        Check(FMath::IsNearlyEqual(Peak,double(Swim()->Walk),8.),FString::Printf(TEXT("keyboard W walks at %.0f cm/s"),Peak));
        Peak=0; Key(EKeys::S,true); Key(EKeys::LeftShift,true);
    });
    Run(.9f,[this](float){ Peak=FMath::Max(Peak,D->GetVelocity().Size2D()); });
    Do([this]
    {
        Key(EKeys::S,false); Key(EKeys::LeftShift,false);
        Check(FMath::IsNearlyEqual(Peak,double(Swim()->WalkFast),12.),FString::Printf(TEXT("keyboard Shift sprints at %.0f cm/s"),Peak));
        Key(EKeys::LeftControl,true);
    });
    Wait(.7f);
    Do([this]
    {
        Check(D->bIsCrouched && FMath::Abs(D->EyeAt().Z-P01::Deck-P01::CrouchEye)<6,FString::Printf(TEXT("keyboard Ctrl crouches, eye %.0f cm above deck"),D->EyeAt().Z-P01::Deck));
        Key(EKeys::LeftControl,false);
    });
    Wait(.7f);
    Do([this]
    {
        Check(!D->bIsCrouched && FMath::Abs(D->EyeAt().Z-P01::Deck-P01::StandEye)<6,TEXT("stands again on release"));
        Peak=0; Stick(EKeys::Gamepad_LeftY,1);
    });
    Run(1.f,[this](float){ Peak=FMath::Max(Peak,D->GetVelocity().Size2D()); });
    Do([this]
    {
        Stick(EKeys::Gamepad_LeftY,0);
        Check(FMath::IsNearlyEqual(Peak,double(Swim()->Walk),8.) && PC->bGamepad,FString::Printf(TEXT("controller left stick walks at %.0f cm/s and switches prompts to the controller"),Peak));
        Stick(EKeys::Gamepad_LeftY,-.5f);
    });
    Run(.6f,[this](float){});
    Do([this]{ Stick(EKeys::Gamepad_LeftY,0); Key(EKeys::Gamepad_FaceButton_Right,true); });
    Wait(.7f);
    Do([this]
    {
        Check(D->bIsCrouched && FMath::Abs(D->EyeAt().Z-P01::Deck-P01::CrouchEye)<6,TEXT("controller B crouches"));
        Key(EKeys::Gamepad_FaceButton_Right,false);
    });
    Wait(.7f);
    Do([this]{ Check(!D->bIsCrouched,TEXT("controller stands again on release")); Peak=0; Stick(EKeys::Gamepad_LeftY,-1); Key(EKeys::Gamepad_RightShoulder,true); });
    Run(.6f,[this](float){ Peak=FMath::Max(Peak,D->GetVelocity().Size2D()); });
    Do([this]
    {
        Stick(EKeys::Gamepad_LeftY,0); Key(EKeys::Gamepad_RightShoulder,false);
        Check(FMath::IsNearlyEqual(Peak,double(Swim()->WalkFast),12.),FString::Printf(TEXT("controller RB sprints at %.0f cm/s"),Peak));
        Key(EKeys::W,true);
    });
    Until(TEXT("walk to the hatch"),6,[this]{ Face(0,0); return D->GetActorLocation().X>=-100; });
    Do([this]{ Key(EKeys::W,false); Key(EKeys::Q,true); });
    Wait(.9f);
    Do([this]
    {
        const FBox2D Small=D->Glass(FVector2D(1280,720)), Large=D->Glass(FVector2D(1920,1080));
        Note(FString::Printf(TEXT("wrist  glass 10.2 x 6.2 cm, readable area %.0f x %.0f px at 720p (centre %.0f%%, %.0f%%), %.0f x %.0f px at 1080p, housing %.0f%% of screen width"),
            Small.GetSize().X,Small.GetSize().Y,Small.GetCenter().X/12.8,Small.GetCenter().Y/7.2,Large.GetSize().X,Large.GetSize().Y,Small.GetSize().X/10.2*14/12.8));
        Check(D->Raise>=1 && !D->OnTank(),TEXT("keyboard Q raises the wrist in the cabin, reading cabin air"));
        Shot(TEXT("02-wrist-cabin"));
    });
    Wait(.4f);
    Do([this]{ Key(EKeys::Q,false); });
    Until(TEXT("aim at the hatch"),4,[this]{ return FaceAt(HatchPoint()) && D->bTarget; });
    Do([this]{ Check(D->bTarget && !PC->bGamepad,TEXT("looking at the hatch within reach raises the keyboard prompt")); Shot(TEXT("03-hatch-prompt")); });
    Wait(.4f);
}

void FReturnRoute::Hatch()
{
    Do([this]{ Tap(EKeys::E); Clock=D->Time; bShot=false; });
    Until(TEXT("dive through the hatch"),5,[this]
    {
        if (!bShot && D->Passage>.5) { bShot=true; Shot(TEXT("04-crossing")); }
        return D->Place==EReturnPlace::Water;
    });
    Do([this]
    {
        Note(FString::Printf(TEXT("hatch  keyboard E dive took %.2f s"),D->Time-Clock));
        Check(D->Sealed() && D->OnTank(),TEXT("arrives in the water sealed and on the tank"));
    });
    Wait(.6f);
    Do([this]{ Shot(TEXT("05-below")); });
    Wait(.3f);

    // Reversals. Sixteen interruptions at uneven moments, alternating keyboard and controller, restarting
    // a crossing from whichever side it ends on.
    Do([this]{ Flips=0; NextFlip=0; Turns=0; });
    Steps.Add([this](float T)
    {
        const bool bCrossing=D->Place==EReturnPlace::Hatch;
        if (!bCrossing && Flips>=16) return true;
        if (T>60) { Check(false,TEXT("reversal burst finished")); return true; }
        if (!bCrossing) FaceAt(HatchPoint());
        if ((bCrossing || D->bTarget) && T>=NextFlip && CanTap())
        {
            Tap(Turns++%2 ? EKeys::Gamepad_FaceButton_Left : EKeys::E);
            if (bCrossing) Flips++;
            NextFlip=T+Random.FRandRange(.12f,.7f);
        }
        return false;
    });
    Do([this]
    {
        Check(Breaches==0,FString::Printf(TEXT("%d reversals: the eye was never under water with the helmet open (%d breaches)"),Flips,Breaches));
        Note(FString::Printf(TEXT("hatch  reversal burst ended in the %s"),D->Place==EReturnPlace::Cabin?TEXT("cabin"):TEXT("water")));
    });
    Until(TEXT("come back inside with the controller"),10,[this]
    {
        if (D->Place==EReturnPlace::Cabin) return true;
        if (D->Place==EReturnPlace::Water && FaceAt(HatchPoint()) && D->bTarget && CanTap()) Tap(EKeys::Gamepad_FaceButton_Left);
        return false;
    });
    Wait(1.f);
    Do([this]{ Check(D->Seal==0 && !D->OnTank() && D->Wet<.05f,TEXT("back in the cabin the helmet is open and breathing is on cabin air")); Key(EKeys::W,true); });
    // Review answer 2: leaving needs the hatch control. Walking the length of the cabin over the opening must not dive.
    Until(TEXT("walk across the opening"),8,[this]{ Face(0,0); return D->GetActorLocation().X>58; });
    Do([this]
    {
        Key(EKeys::W,false);
        Check(D->Place==EReturnPlace::Cabin && FMath::Abs(D->GetActorLocation().Z-(P01::Deck+P01::StandHalf))<4,TEXT("walking across the opening does not dive or drop the walker"));
    });
    // Review answer 4: the wrist lowers during a crossing and can be raised again on the far side.
    Until(TEXT("aim at the hatch from the bow side"),4,[this]{ return FaceAt(HatchPoint()) && D->bTarget; });
    Do([this]{ Key(EKeys::Q,true); });
    Wait(.5f);
    Do([this]{ Tap(EKeys::E); });
    Until(TEXT("begin the dive with the wrist raised"),3,[this]{ return D->Place==EReturnPlace::Hatch && D->Passage>.35; });
    Do([this]{ Check(D->Raise>=1,TEXT("the wrist stays readable into the crossing while held")); Key(EKeys::Q,false); });
    Until(TEXT("finish the dive"),4,[this]{ return D->Place==EReturnPlace::Water; });
    Do([this]{ Check(D->Raise<=0 && D->Sealed(),TEXT("the wrist lowers during the crossing on release")); Key(EKeys::Q,true); });
    Wait(.5f);
    Do([this]{ Check(D->Raise>=1 && D->OnTank(),TEXT("the wrist rises again on the water side")); Key(EKeys::Q,false); });
    // Review answer 6: crouch and descend share a control. Hold it through a round trip and record what the body does.
    Until(TEXT("aim up at the hatch"),4,[this]{ return FaceAt(HatchPoint()) && D->bTarget; });
    Do([this]{ Key(EKeys::LeftControl,true); Tap(EKeys::E); });
    Until(TEXT("enter with descend held"),5,[this]{ return D->Place==EReturnPlace::Cabin; });
    Wait(.6f);
    Do([this]{ Note(FString::Printf(TEXT("held control  Ctrl held through an entry: the diver arrives %s"),D->bIsCrouched?TEXT("and crouches at once"):TEXT("standing"))); });
    Until(TEXT("aim at the hatch while crouched"),4,[this]{ return FaceAt(HatchPoint()) && D->bTarget; });
    Do([this]{ Tap(EKeys::E); });
    Until(TEXT("dive with crouch held"),5,[this]{ return D->Place==EReturnPlace::Water; });
    Do([this]{ Mark=D->GetActorLocation(); });
    Wait(1.5f);
    Do([this]
    {
        Note(FString::Printf(TEXT("held control  Ctrl held through a dive: the diver keeps sinking, %.0f cm in the first 1.5 s"),Mark.Z-D->GetActorLocation().Z));
        Check(Breaches==0 && D->Sealed(),TEXT("a control held through both crossings leaves the helmet rules intact"));
        Key(EKeys::LeftControl,false);
    });
    Wait(.3f);
}

void FReturnRoute::Leg(const TCHAR* Name,const FVector& From,double Pitch,TFunction<void(bool)> Input)
{
    Do([this,From,Pitch]{ Put(From,0,Pitch); });
    Wait(.3f);
    Do([this,Input]{ Mark=D->GetActorLocation(); Sum=0; Samples=0; LastTime=LastGone=0; Input(true); });
    Steps.Add([this,Name,Input](float T)
    {
        // Interpolated to the mark, so one slow frame cannot stretch a leg.
        const double Gone=FVector::Dist(D->GetActorLocation(),Mark);
        Sum+=Swim()->Demand; Samples++;
        if (Gone<500 && T<15)
        {
            LastGone=Gone; LastTime=T;
            return false;
        }
        Input(false);
        const double Took=FMath::Lerp(LastTime,double(T),(500-LastGone)/FMath::Max(Gone-LastGone,.001));
        Result.Add(Name,Took);
        Note(FString::Printf(TEXT("5 m  %-22s %.2f s   mean effort %.2f   bumps %d"),Name,Took,Sum/FMath::Max(Samples,1),Swim()->Bumps));
        return true;
    });
}

void FReturnRoute::Swimming()
{
    static const TCHAR* Device[]={TEXT("keyboard W"),TEXT("controller stick")};
    for (int32 Dev=0;Dev<2;Dev++)
    {
        Do([this]{ Put(FVector(300,0,-500),0,0); });
        Wait(.3f);
        Do([this,Dev]{ T90=-1; Forward(Dev,true); });
        Run(5,[this](float T){ if (T90<0 && D->GetVelocity().Size()>=.9*Swim()->Cruise) T90=T; });
        Do([this,Dev]{ Top=D->GetVelocity().Size(); Mark=D->GetActorLocation(); Forward(Dev,false); });
        Steps.Add([this,Dev](float T)
        {
            if (D->GetVelocity().Size()>.1*Top && T<10) return false;
            const double Coast=FVector::Dist(D->GetActorLocation(),Mark);
            Note(FString::Printf(TEXT("swim  %s: 90%% of cruise in %.2f s, cruise %.0f cm/s, coasts %.0f cm over %.2f s after release"),Device[Dev],T90,Top,Coast,T));
            Check(FMath::IsNearlyEqual(Top,double(Swim()->Cruise),6.) && T90>1 && T90<2.5,FString::Printf(TEXT("%s builds speed gradually to cruise"),Device[Dev]));
            Check(Coast>120 && Coast<400 && T<4,FString::Printf(TEXT("%s coasts briefly and settles"),Device[Dev]));
            return true;
        });
    }

    // Equal 5 m swims from rest. Vertical travel must be slower and harder however it is asked for.
    Leg(TEXT("level, W"),FVector(2500,0,-600),0,[this](bool b){ Key(EKeys::W,b); });
    Leg(TEXT("descend, Ctrl"),FVector(2500,0,-350),0,[this](bool b){ Key(EKeys::LeftControl,b); });
    Leg(TEXT("ascend, Space"),FVector(2500,0,-880),0,[this](bool b){ Key(EKeys::SpaceBar,b); });
    Leg(TEXT("look 87 up, W"),FVector(2500,0,-880),87,[this](bool b){ Key(EKeys::W,b); });
    Leg(TEXT("look 60 down, W"),FVector(2500,0,-350),-60,[this](bool b){ Key(EKeys::W,b); });
    Leg(TEXT("look 60 up, W"),FVector(2500,0,-850),60,[this](bool b){ Key(EKeys::W,b); });
    Leg(TEXT("level, stick"),FVector(2500,0,-600),0,[this](bool b){ Stick(EKeys::Gamepad_LeftY,b?1.f:0.f); });
    Leg(TEXT("descend, B"),FVector(2500,0,-350),0,[this](bool b){ Key(EKeys::Gamepad_FaceButton_Right,b); });
    Leg(TEXT("ascend, A"),FVector(2500,0,-880),0,[this](bool b){ Key(EKeys::Gamepad_FaceButton_Bottom,b); });
    Do([this]
    {
        const auto R=[this](const TCHAR* Name){ return Result.FindRef(Name); };
        Check(R(TEXT("descend, Ctrl"))>R(TEXT("level, W"))*1.2 && R(TEXT("ascend, Space"))>R(TEXT("level, W"))*1.2,TEXT("ascent and descent are slower than a level swim"));
        Check(FMath::IsNearlyEqual(R(TEXT("descend, Ctrl")),R(TEXT("ascend, Space")),.1),TEXT("ascent and descent cost the same"));
        Check(FMath::IsNearlyEqual(R(TEXT("look 87 up, W")),R(TEXT("ascend, Space")),.15),TEXT("looking straight up and swimming costs the same as the ascend control"));
        Check(R(TEXT("look 60 up, W"))>R(TEXT("level, W")) && R(TEXT("look 60 up, W"))<R(TEXT("ascend, Space")),TEXT("a 60 degree climb falls between level and vertical"));
        Check(FMath::IsNearlyEqual(R(TEXT("look 60 up, W")),R(TEXT("look 60 down, W")),.1),TEXT("steep climbs and dives match"));
        Check(FMath::IsNearlyEqual(R(TEXT("level, stick")),R(TEXT("level, W")),.1) && FMath::IsNearlyEqual(R(TEXT("descend, B")),R(TEXT("descend, Ctrl")),.1)
            && FMath::IsNearlyEqual(R(TEXT("ascend, A")),R(TEXT("ascend, Space")),.1),TEXT("controller swims match the keyboard"));
    });

    // Sustained accelerated swimming, then recovery at cruise.
    Do([this]{ Put(FVector(300,0,-500),0,0); Key(EKeys::W,true); Key(EKeys::LeftShift,true); bShot=false; });
    Run(20,[this](float T)
    {
        if (T<3) Peak=D->GetVelocity().Size();
        if (!bShot && T>8) { bShot=true; Shot(TEXT("06-open-water")); }
    });
    Do([this]
    {
        Top=D->GetVelocity().Size();
        Note(FString::Printf(TEXT("swim  keyboard Shift+W: %.0f cm/s after 3 s, %.0f cm/s after 20 s, fatigue %.2f, bumps %d, reached %.0f m from the pod"),Peak,Top,Swim()->Fatigue,Swim()->Bumps,D->GetActorLocation().X/100));
        Check(Peak>Swim()->Cruise*1.4 && Top<Peak*.85 && Top>Swim()->Cruise,TEXT("accelerated swimming is clearly faster, then efficiency falls with sustained effort"));
        Key(EKeys::LeftShift,false);
    });
    Steps.Add([this](float T)
    {
        if (Swim()->Fatigue>.02f && T<20) return false;
        Key(EKeys::W,false);
        Note(FString::Printf(TEXT("swim  fatigue cleared after %.1f s at cruise, speed back to %.0f cm/s"),T,D->GetVelocity().Size()));
        Check(T>4 && T<12,TEXT("efficiency recovers within a short time"));
        return true;
    });
    Do([this]{ Put(FVector(300,0,-500),0,0); Stick(EKeys::Gamepad_LeftY,1); Key(EKeys::Gamepad_RightShoulder,true); });
    Wait(3);
    Do([this]
    {
        Check(D->GetVelocity().Size()>Swim()->Cruise*1.4,FString::Printf(TEXT("controller RB accelerates to %.0f cm/s"),D->GetVelocity().Size()));
        Stick(EKeys::Gamepad_LeftY,0); Key(EKeys::Gamepad_RightShoulder,false);
        Put(FVector(700,0,-500),0,-32);
    });
    Wait(.6f);
    Pair(TEXT("07-shelf-lip"),TEXT("07-shelf-lip-lamp-off"));
    Do([this]{ Put(FVector(600,0,-250),0,12); });
    Wait(.6f);
    Pair(TEXT("13-along-ice"),TEXT("13-along-ice-lamp-off"));
}

void FReturnRoute::Swing(const TCHAR* Name,int32 Device,int32 Axis,double Rate,float Seconds,const TCHAR* Picture)
{
    // Turns the view at a fixed rate, stops abruptly and watches the hands settle.
    static const FKey Sticks2[]={EKeys::Gamepad_RightX,EKeys::Gamepad_RightY};
    Do([this]{ Put(FVector(2000,0,-500),0,0); Peak=PeakArm=PeakBeam=0; SwingWorst=0; Settle=-1; Flips=0; Sign=0; Sent=Turned=LastAngle=Ended=Asked=0; bShot=false; });
    Wait(.5f);
    Steps.Add([this,Name,Device,Axis,Rate,Seconds,Picture](float T)
    {
        const double Lag=Axis==0?D->Sway.X:D->Sway.Y;
        SwingWorst=FMath::Max(SwingWorst,float(FApp::GetDeltaTime())>.05f?float(FApp::GetDeltaTime()):0.f);   // a slow frame is not a slow hand
        const double Angle=Axis==0?D->Aim.Yaw:D->Aim.Pitch;
        Turned+=FRotator::NormalizeAxis(Angle-LastAngle);
        LastAngle=Angle;
        Asked+=PC->Value(PC->Look)[Axis]+PC->Value(PC->LookStick)[Axis];   // look input the game received this frame
        if (Device==0 ? Sent<Rate*Seconds-1e-6 : T<Seconds)
        {
            const double Send=FMath::Min(Rate*Dt,Rate*Seconds-Sent);
            Sent+=Send;
            if (Device==0) Mouse[Axis]+=Send;
            else Stick(Sticks2[Axis],float(.16+.84*Rate/PC->StickDegrees));   // deflection that yields this rate past the dead zone
            Ended=T;
        }
        else
        {
            if (Device==1) Stick(Sticks2[Axis],0);
            // Two frames pass before a stopped device stops the view.
            if (T>Ended+2*Dt+.03f)
            {
                const int32 Side=Lag>.02?1:Lag<-.02?-1:0;
                if (Side && Sign && Side!=Sign) Flips++;
                if (Side) Sign=Side;
                if (Settle<0 && FMath::Abs(Lag)<.05) Settle=T-Ended;
            }
        }
        Peak=FMath::Max(Peak,FMath::Abs(Lag));
        PeakArm=FMath::Max(PeakArm,FMath::Abs(D->Arm->GetRelativeRotation().Yaw));
        PeakBeam=FMath::Max(PeakBeam,double(FMath::Max(FMath::Abs(D->BeamArm->GetRelativeRotation().Yaw),FMath::Abs(D->BeamArm->GetRelativeRotation().Pitch))));
        if (Picture && !bShot && T>Seconds*.6f) { bShot=true; Shot(Picture); }
        if (T<FMath::Max(double(Seconds),Ended)+1.5) return false;
        Result.Add(Name,Peak);
        Note(FString::Printf(TEXT("sway  %-34s hands trail %.2f deg, beam %.2f deg, wrist arm %.2f deg, settle %.2f s, rebounds %d, view turned %.1f of %.1f deg"),
            Name,Peak,PeakBeam,PeakArm,FMath::Max(Settle,0.),Flips,Turned,Rate*Seconds));
        Check(PeakBeam<=D->BeamLimit+.01 && PeakBeam<=Peak*D->BeamShare+.05 && FMath::Abs(D->BeamArm->GetRelativeRotation().Yaw)<.05,FString::Printf(TEXT("%s: the beam trails half as far as the hand, within its limit, and is back on the aim"),Name));
        Check(Flips==0 && Settle>=0 && Settle<.6+SwingWorst,FString::Printf(TEXT("%s: hands settle without a rebound"),Name));
        Check(FMath::IsNearlyEqual(Turned,Asked,.2),FString::Printf(TEXT("%s: the view turned exactly as far as the look input asked (%.1f deg), unaffected by sway"),Name,Asked));
        return true;
    });
}

void FReturnRoute::Swaying()
{
    // D37 banking: a steady turn at cruise speed rolls the view slightly and levels out afterwards.
    Do([this]{ Put(FVector(2000,0,-500),0,0); Key(EKeys::W,true); Peak=0; });
    Wait(3);
    Run(1.5f,[this](float){ Stick(EKeys::Gamepad_RightX,1); Peak=FMath::Max(Peak,double(FMath::Abs(D->Bank))); });
    Do([this]{ Stick(EKeys::Gamepad_RightX,0); Key(EKeys::W,false); });
    Wait(1.5f);
    Do([this]
    {
        Note(FString::Printf(TEXT("bank  cruising turn at 120 deg/s rolls %.2f deg, %.2f deg left 1.5 s after stopping"),Peak,FMath::Abs(D->Bank)));
        Check(Peak>1 && Peak<=D->BankMax+.01 && FMath::Abs(D->Bank)<.1f,TEXT("turns bank subtly and the horizon levels again"));
        Tap(EKeys::P);
    });
    Wait(.3f);
    // Review answer 8: roll has its own comfort setting. With it off the hands must still sway.
    Do([this]{ Tap(EKeys::Gamepad_DPad_Up); });
    Wait(.3f);
    Do([this]{ Put(FVector(2000,0,-500),0,0); Key(EKeys::W,true); Peak=PeakArm=0; });
    Wait(3);
    Run(1.5f,[this](float){ Stick(EKeys::Gamepad_RightX,1); Peak=FMath::Max(Peak,double(FMath::Abs(D->Bank))); PeakArm=FMath::Max(PeakArm,FMath::Abs(D->Sway.X)); });
    Do([this]
    {
        Stick(EKeys::Gamepad_RightX,0); Key(EKeys::W,false);
        Check(D->Roll==2 && Peak<.05 && PeakArm>1,FString::Printf(TEXT("with roll switched off the view stays level (%.2f deg) while the hands still sway (%.2f deg)"),Peak,PeakArm));
        Tap(EKeys::P);
    });
    Wait(1.5f);
    Do([this]{ Check(D->Roll==0,TEXT("roll setting cycles back to normal")); });
    Swing(TEXT("quick reversal, mouse 600/s"),0,0,600,.3f,TEXT("08-sway-reversal"));
    Swing(TEXT("turn and stop, stick 120/s"),1,0,120,1.5f);
    Swing(TEXT("turn and stop, mouse 120/s"),0,0,120,1.5f);
    Swing(TEXT("slow pan, mouse 20/s"),0,0,20,2);
    Swing(TEXT("look up, mouse 60/s"),0,1,60,1);
    Swing(TEXT("look up, stick 60/s"),1,1,60,1);
    Do([this]{ Key(EKeys::Gamepad_LeftShoulder,true); });
    Wait(.6f);
    Swing(TEXT("wrist raised, stick 120/s"),1,0,120,1.5f,TEXT("09-wrist-water"));
    Do([this]{ Check(D->Raise>=1 && D->OnTank(),TEXT("controller LB raises the wrist under water, reading the tank")); Tap(EKeys::F); });
    Wait(.5f);
    Do([this]{ Shot(TEXT("09-wrist-water-lamp-off")); });
    Wait(.3f);
    Do([this]{ Tap(EKeys::F); });
    Wait(.3f);
    Do([this]{ Key(EKeys::Gamepad_LeftShoulder,false); Tap(EKeys::O); });
    Wait(.4f);
    Swing(TEXT("reduced sway, stick 120/s"),1,0,120,1.5f);
    Do([this]{ Tap(EKeys::Gamepad_DPad_Right); });
    Wait(.4f);
    Swing(TEXT("sway off, stick 120/s"),1,0,120,1.5f);
    Do([this]
    {
        Tap(EKeys::O);
        const auto R=[this](const TCHAR* Name){ return Result.FindRef(Name); };
        const double Normal=R(TEXT("turn and stop, stick 120/s"));
        Check(Normal>1 && Normal<D->SwayYaw,FString::Printf(TEXT("a steady turn trails the hands by %.2f degrees"),Normal));
        Check(FMath::IsNearlyEqual(R(TEXT("turn and stop, mouse 120/s")),Normal,Normal*.1),TEXT("mouse and controller sway alike at the same turn rate"));
        Check(R(TEXT("quick reversal, mouse 600/s"))<=D->SwayYaw+.01,TEXT("a quick reversal stays within the sway limit"));
        Check(R(TEXT("look up, mouse 60/s"))<R(TEXT("turn and stop, mouse 120/s")) && FMath::IsNearlyEqual(R(TEXT("look up, mouse 60/s")),R(TEXT("look up, stick 60/s")),.1),TEXT("vertical response is smaller and matches across devices"));
        Check(FMath::IsNearlyEqual(R(TEXT("wrist raised, stick 120/s")),Normal*D->SwayClose,Normal*.08),TEXT("sway eases during a wrist check"));
        Check(FMath::IsNearlyEqual(R(TEXT("reduced sway, stick 120/s")),Normal*D->SwayReduced,Normal*.08),TEXT("the reduced setting scales sway down"));
        Check(R(TEXT("sway off, stick 120/s"))<.01,TEXT("sway can be switched off"));
    });
    Wait(.4f);
}

void FReturnRoute::Return()
{
    Do([this]{ Check(D->Comfort==0,TEXT("sway setting cycles back to normal")); Put(FVector(6000,0,-500),0,0); Clock=D->Time; bShot=false; });
    Wait(.3f);
    Until(TEXT("turn back toward the pod"),5,[this]{ return FaceAt(FVector(280,0,-500)); });
    Do([this]{ Note(FString::Printf(TEXT("return  turned around in %.2f s by mouse"),D->Time-Clock)); Key(EKeys::W,true); });
    Until(TEXT("swim back along the ice"),60,[this]
    {
        FaceAt(FVector(280,0,-500));
        if (!bShot && D->GetActorLocation().X<1500) { bShot=true; Shot(TEXT("10-approach")); }
        return D->GetActorLocation().X<420;
    });
    Do([this]{ bShot=false; });
    Until(TEXT("coast to a stop under the hatch"),20,[this]
    {
        const FVector Under(P01::HatchMid.X,P01::HatchMid.Y,-350);
        FaceAt(Under);
        if (!bShot && FVector::Dist(D->GetActorLocation(),Under)<230) { bShot=true; Key(EKeys::W,false); }
        return bShot && D->GetVelocity().Size()<8;
    });
    Until(TEXT("look up at the hatch"),4,[this]{ return FaceAt(HatchPoint()); });
    Pair(TEXT("11-under-hatch"),TEXT("11-under-hatch-lamp-off"));
    // The last stretch belongs to the controller alone: left stick to swim, right stick to steer, no hatch button.
    Do([this]{ Stick(EKeys::Gamepad_LeftY,1); });
    Until(TEXT("rise through the hatch with the controller"),20,[this]
    {
        if (D->Place==EReturnPlace::Water)
        {
            const FRotator Up=(FVector(P01::HatchMid.X,P01::HatchMid.Y,P01::Water)-D->EyeAt()).Rotation();
            FacePad(Up.Yaw,Up.Pitch);
        }
        return D->Place==EReturnPlace::Cabin;
    });
    Do([this]
    {
        Stick(EKeys::Gamepad_LeftY,0); Stick(EKeys::Gamepad_RightX,0); Stick(EKeys::Gamepad_RightY,0);
        Note(FString::Printf(TEXT("return  59 m back to the cabin in %.1f s including the pause for captures, bumps %d"),D->Time-Clock,Swim()->Bumps));
    });
    Until(TEXT("level the view"),4,[this]{ return Face(0,-8); });
    Do([this]{ Key(EKeys::Q,true); });
    Wait(1.2f);
    Do([this]
    {
        const FVector At=D->GetActorLocation();
        Check(D->Seal==0 && !D->OnTank() && D->Wet<.05f,TEXT("swimming up into the hatch by controller enters the pod, helmet open, cabin air"));
        Check(FMath::Abs(At.Z-(P01::Deck+P01::StandHalf))<4 && !D->bIsCrouched,TEXT("standing on the deck beside the hatch"));
        Shot(TEXT("12-wrist-returned"));
    });
    Wait(.4f);
    Do([this]{ Key(EKeys::Q,false); Tap(EKeys::R); });
    Wait(.5f);
    Do([this]{ Check(FVector::Dist2D(D->GetActorLocation(),P01::Start)<5 && D->Place==EReturnPlace::Cabin,TEXT("restart returns to the starting position")); });
}

void FReturnRoute::Stretch(const TCHAR* Name,const FVector& From,double Pitch,TFunction<void(bool)> Input)
{
    // One 12 m swim from rest on a full tank, with what it cost.
    Do([this,From,Pitch]{ Float(From,0,Pitch,V()->TankLitres); });
    Wait(.4f);
    Do([this,Input]{ Mark=D->GetActorLocation(); Sum=0; LastTime=LastGone=0; Top=Entry=V()->Oxygen; Peak=V()->Body; Swim()->Bumps=0; Input(true); });
    Steps.Add([this,Name,Input](float T)
    {
        const double Gone=FVector::Dist(D->GetActorLocation(),Mark);
        Sum+=Swim()->Demand*Dt;
        if (Gone<1200 && T<30)
        {
            LastGone=Gone; LastTime=T; Top=V()->Oxygen;
            return false;
        }
        Input(false);
        const double Part=(1200-LastGone)/FMath::Max(Gone-LastGone,.001);
        const double Took=FMath::Lerp(LastTime,double(T),Part), Used=Entry-FMath::Lerp(Top,double(V()->Oxygen),Part);
        Result.Add(Name,Used/12);
        Note(FString::Printf(TEXT("12 m  %-30s %5.2f s   %.2f L   %.3f L/m   %4.1f L/min   effort %.2f   body %+.3f   health %.0f   bumps %d"),
            Name,Took,Used,Used/12,Used/Took*60,Sum/FMath::Max(double(T),.01),V()->Body-Peak,V()->Health,Swim()->Bumps));
        Check(Swim()->Bumps==0 && Gone>=1200,FString::Printf(TEXT("%s: 12 m of clear water"),Name));
        return true;
    });
}

void FReturnRoute::Exposure(const TCHAR* Name,EReturnTrial Which,EReturnCollapse Expect,double Homeward)
{
    // Reach the test run with the restart control, wait in the pocket to collapse, then repeat and leave at the last moment.
    Until(TEXT("select the exposure run"),8,[this,Which]
    {
        if (D->Trial==Which && D->Ended<0) return true;
        if (CanTap() && GFrameCounter>LastTap+20) Tap(EKeys::T);
        return false;
    });
    Do([this,Name]
    {
        Note(FString::Printf(TEXT("%s  begins at %.0f %.0f %.0f in %.0f degree water, body %.2f, tank %.0f L"),Name,D->GetActorLocation().X,D->GetActorLocation().Y,D->GetActorLocation().Z,V()->WaterAt(D->EyeAt()),V()->Body,V()->Oxygen));
        Check(D->Place==EReturnPlace::Water && D->Sealed(),FString::Printf(TEXT("%s: the restart control begins the run in the pocket, sealed"),Name));
        TFrost=TWeak=THalf=-1; Before=D->Blackouts; Pace(5);
    });
    Steps.Add([this,Name,Expect](float T)
    {
        const bool bCold=Expect==EReturnCollapse::Cold;
        if (TFrost<0 && (bCold?V()->Frost()>0:V()->HeatWarned())) TFrost=T;
        if (TWeak<0 && (bCold?V()->Chill():V()->Swelter())>0) TWeak=T;
        if (THalf<0 && (bCold?V()->Chill():V()->Swelter())>=.5f) { THalf=T; Half=V()->Stroke(); Shot(bCold?TEXT("21-cold-half-way"):TEXT("22-heat-half-way")); }
        if (D->Blackouts==Before && T<600) return false;
        Note(FString::Printf(TEXT("%s  at rest: first sign %.0f s, stroke weakening from %.0f s, half-way at %.0f s with %.0f%% of the stroke left, blackout at %.0f s. Tank %.0f L, breath lost %.0f%%, health %.0f"),
            Name,TFrost,TWeak,THalf,Half*100,T,V()->Oxygen,V()->Breathless*100,V()->Health));
        Check(D->Cause==Expect && TFrost>=0 && TFrost<TWeak && TWeak<THalf && THalf<T,FString::Printf(TEXT("%s: a warning comes first, then a weakening stroke, then collapse"),Name));
        Check(V()->Health==100 && V()->Oxygen>V()->TankLitres*.25f && V()->Breathless==0,FString::Printf(TEXT("%s: health is untouched and air was not the cause"),Name));
        return true;
    });
    Until(TEXT("restart after the blackout"),12,[this]{ return D->Ended<0; });
    Do([this,Name,Which]{ Check(D->Trial==Which && D->Place==EReturnPlace::Water && V()->Collapse==EReturnCollapse::None,FString::Printf(TEXT("%s: the blackout restarts the same run"),Name)); Before=D->Blackouts; });
    Until(TEXT("wait for the last moment"),600,[this,Expect]
    {
        return Expect==EReturnCollapse::Cold ? V()->Body<=V()->ColdCollapse+.25f : V()->Body>=V()->HeatCollapse-.25f;
    });
    Do([this]{ Peak=V()->Body; Half=V()->Stroke(); Mark=D->GetActorLocation(); Key(EKeys::W,true); });
    Run(25,[this,Homeward,Expect](float)
    {
        Face(Homeward,0);
        Peak=Expect==EReturnCollapse::Cold ? FMath::Min(Peak,double(V()->Body)) : FMath::Max(Peak,double(V()->Body));
    });
    Do([this,Name,Expect]
    {
        Key(EKeys::W,false);
        Pace(1);
        const double Margin=Expect==EReturnCollapse::Cold ? Peak-V()->ColdCollapse : V()->HeatCollapse-Peak;
        Note(FString::Printf(TEXT("%s  rescue: left with %.0f%% of the stroke, came within %.2f degrees of collapse, 25 s later body %.2f in %.0f degree water, %.0f m from the pocket"),
            Name,Half*100,Margin,V()->Body,V()->Water,FVector::Dist(D->GetActorLocation(),Mark)/100));
        Check(D->Blackouts==Before && Margin>0 && FMath::Abs(V()->Body-Peak)>.3,FString::Printf(TEXT("%s: leaving at the last moment avoids the blackout and recovery begins"),Name));
    });
}

void FReturnRoute::Survival()
{
    // Equal distances, from rest. What each way of swimming costs in air.
    const FVector Level(300,0,-500), Deep(1850,150,-1900), Shallow(1850,150,-700), Slope(1550,150,-1750);
    Stretch(TEXT("cruise, level"),Level,0,[this](bool b){ Key(EKeys::W,b); });
    Do([this]{ Tap(EKeys::Tab); });
    Stretch(TEXT("accelerated, level"),Level,0,[this](bool b){ Key(EKeys::W,b); Key(EKeys::LeftShift,b); if (!b) Shot(TEXT("19-readout-accelerated")); });
    Do([this]{ Tap(EKeys::Tab); });
    Stretch(TEXT("cruise, straight down"),Shallow,0,[this](bool b){ Key(EKeys::LeftControl,b); });
    Stretch(TEXT("cruise, straight up"),Deep,0,[this](bool b){ Key(EKeys::SpaceBar,b); });
    Stretch(TEXT("accelerated, straight up"),Deep,87,[this](bool b){ Key(EKeys::W,b); Key(EKeys::LeftShift,b); });
    Stretch(TEXT("cruise, 60 degree climb"),Slope,60,[this](bool b){ Key(EKeys::W,b); });
    Stretch(TEXT("accelerated, 60 degree climb"),Slope,60,[this](bool b){ Key(EKeys::W,b); Key(EKeys::LeftShift,b); });
    Stretch(TEXT("cruise, level, controller"),Level,0,[this](bool b){ Stick(EKeys::Gamepad_LeftY,b?1.f:0.f); });
    Do([this]
    {
        const auto R=[this](const TCHAR* Name){ return Result.FindRef(Name); };
        Check(R(TEXT("accelerated, level"))>R(TEXT("cruise, level"))*1.05,TEXT("accelerated swimming costs more air per metre than cruising"));
        Check(R(TEXT("cruise, straight up"))>R(TEXT("cruise, 60 degree climb")) && R(TEXT("cruise, 60 degree climb"))>R(TEXT("cruise, level")),TEXT("the steeper the swim, the more air each metre costs"));
        Check(FMath::IsNearlyEqual(R(TEXT("cruise, straight up")),R(TEXT("cruise, straight down")),.01),TEXT("ascent and descent cost the same air"));
        Check(FMath::IsNearlyEqual(R(TEXT("cruise, level, controller")),R(TEXT("cruise, level")),.005),TEXT("the controller spends air like the keyboard"));
    });

    // Exertion warms gradually and costs air. Rest lets the body cool again.
    Do([this]{ Float(FVector(300,0,-500),0,0,V()->TankLitres); V()->Body=V()->TargetFor(V()->BaseWater,0); Peak=V()->Body; Top=V()->Oxygen; Pace(4); Key(EKeys::W,true); Key(EKeys::LeftShift,true); });
    Wait(30);
    Do([this]
    {
        Key(EKeys::W,false); Key(EKeys::LeftShift,false);
        Half=V()->Body;
        Note(FString::Printf(TEXT("warmth  30 s accelerated from a rested %.2f: body %+.2f, tank %.1f L spent (rest alone would spend %.1f)"),Peak,Half-Peak,Top-V()->Oxygen,V()->RestLitresPerMinute/2));
        Check(Half-Peak>.25 && Half-Peak<1 && V()->Frost()==0 && !V()->HeatWarned(),TEXT("30 s of accelerated swimming warms the body gradually, with no warning in ordinary water"));
    });
    Wait(30);
    Do([this]
    {
        Pace(1);
        Note(FString::Printf(TEXT("warmth  30 s of rest afterwards: body %+.2f"),V()->Body-Half));
        Check(V()->Body<Half,TEXT("the body cools again at rest"));
    });

    // The low tank run: come home nearly empty, and the cabin neither spends nor refills what is left.
    Do([this]{ D->Trial=EReturnTrial::LowTank; D->ResetTrial(); Entry=V()->Oxygen; Key(EKeys::W,true); });
    Until(TEXT("swim home on a low tank"),40,[this]{ FaceAt(FVector(280,0,-500)); return D->GetActorLocation().X<420; });
    Until(TEXT("enter on a low tank"),20,[this]
    {
        if (D->Place==EReturnPlace::Cabin) return !D->OnTank();   // cabin air begins as the visor opens
        if (D->Place==EReturnPlace::Water && FaceAt(HatchPoint()) && D->bTarget && CanTap()) Tap(EKeys::E);
        return false;
    });
    Do([this]
    {
        Key(EKeys::W,false);
        Note(FString::Printf(TEXT("low tank  began 29 m out with %.1f L, entered the cabin with %.1f L after %.0f s"),Entry,V()->Oxygen,D->Elapsed));
        Entry=V()->Oxygen;
        Check(Entry>1 && Entry<V()->TankLitres*V()->CriticalFraction,TEXT("the low tank run reaches the cabin with a critical reserve"));
        Pace(4);
        Key(EKeys::Q,true);
    });
    Until(TEXT("level the view"),4,[this]{ return Face(0,-8); });
    Wait(38);
    Do([this]{ Shot(TEXT("20-low-tank-cabin-wrist")); });
    Wait(2);
    Do([this]
    {
        Pace(1);
        Key(EKeys::Q,false);
        Check(V()->Oxygen==Entry && !D->OnTank() && V()->Breathless==0,FString::Printf(TEXT("40 s on cabin air with the filter offline: the tank holds at exactly %.1f L"),V()->Oxygen));
        Flips=0; NextFlip=0; Samples=0;
    });
    Steps.Add([this](float T)
    {
        // Ten reversals around the waterline on the nearly empty tank.
        const bool bCrossing=D->Place==EReturnPlace::Hatch;
        if (D->OnTank()) Samples++;
        if ((!bCrossing && Flips>=10) || T>60) return true;
        if (!bCrossing) FaceAt(HatchPoint());
        if ((bCrossing || D->bTarget) && T>=NextFlip && CanTap())
        {
            Tap(EKeys::E);
            if (bCrossing) Flips++;
            NextFlip=T+Random.FRandRange(.12f,.7f);
        }
        return false;
    });
    Do([this]
    {
        Note(FString::Printf(TEXT("low tank  %d reversals at the waterline: %.1f L -> %.1f L over %d frames on the tank"),Flips,Entry,V()->Oxygen,Samples));
        Check(Leaks==0 && Refills==0 && Samples>0 && V()->Oxygen<Entry,TEXT("across the reversals the tank only falls, and only while breathing from it"));
    });

    // Running out in open water: warnings, a weakening stroke, then blackout and a restart.
    Do([this]{ Float(FVector(300,0,-500),0,0,6); Before=D->Blackouts; TFrost=THalf=-1; Key(EKeys::W,true); });
    Steps.Add([this](float T)
    {
        if (TFrost<0 && V()->AirStage()==3) TFrost=T;
        if (THalf<0 && V()->Breathless>=.5f) { THalf=T; Half=D->GetVelocity().Size(); Shot(TEXT("23-breath-half-way")); }
        if (D->Blackouts==Before && T<80) return false;
        Key(EKeys::W,false);
        Note(FString::Printf(TEXT("empty tank  cruising on 6 L: empty after %.1f s, swimming at %.0f cm/s half-way through the window, blackout %.1f s after empty. Body %.2f, health %.0f"),
            TFrost,Half,T-TFrost,V()->Body,V()->Health));
        Check(D->Cause==EReturnCollapse::Oxygen && FMath::IsNearlyEqual(T-TFrost,double(V()->RescueWindow),1.) && Half<Swim()->Cruise*.8,TEXT("an empty tank weakens the stroke, then blacks out at the end of the rescue window"));
        Check(V()->Health==100 && V()->Frost()==0 && !V()->HeatWarned(),TEXT("empty tank: health is untouched and temperature was not the cause"));
        return true;
    });
    Do([this]{ Tap(EKeys::Tab); bShot=false; });
    Until(TEXT("restart after the blackout"),12,[this]
    {
        if (!bShot && D->Ended>2.2f) { bShot=true; Shot(TEXT("24-blackout-card")); }
        return D->Ended<0;
    });
    Do([this]
    {
        Tap(EKeys::Tab);
        Check(D->Place==EReturnPlace::Cabin && D->Seal==0 && V()->Oxygen==V()->TankLitres && D->GetActorEnableCollision(),TEXT("the blackout ends the run and the standard trial restarts in the cabin"));
        // Last-second rescue: under the hatch on the last litre, enter with most of the window gone.
        Float(FVector(P01::HatchMid.X,P01::HatchMid.Y,-300),0,87,1);
        Before=D->Blackouts; Peak=0;
    });
    Until(TEXT("let the window run down"),40,[this]{ FaceAt(HatchPoint()); return V()->Breathless>=.85f && D->bTarget; });
    Do([this]{ Tap(EKeys::Gamepad_FaceButton_Left); });
    Until(TEXT("reach cabin air"),6,[this]{ Peak=FMath::Max(Peak,double(V()->Breathless)); return D->Place==EReturnPlace::Cabin; });
    Wait(5);
    Do([this]
    {
        Note(FString::Printf(TEXT("empty tank  entered with 85%% of the window gone: peaked at %.0f%%, clear again in the cabin, tank %.1f L"),Peak*100,V()->Oxygen));
        Check(D->Blackouts==Before && Peak<1 && V()->Breathless==0 && V()->Oxygen==0 && !D->OnTank(),TEXT("a last-second entry reaches cabin air in time, and the tank stays empty"));
        Float(FVector(P01::HatchMid.X,P01::HatchMid.Y,-300),0,87,1);
        Before=D->Blackouts;
    });
    Until(TEXT("leave it too late"),40,[this]{ FaceAt(HatchPoint()); return V()->Breathless>=.99f && D->bTarget; });
    Do([this]{ Tap(EKeys::E); });
    Until(TEXT("black out in the trunk"),5,[this]{ return D->Blackouts>Before; });
    Until(TEXT("restart after the blackout"),12,[this]{ return D->Ended<0; });
    Do([this]{ Check(D->Blackouts==Before+1 && D->Place==EReturnPlace::Cabin && D->Seal==0 && D->GetActorEnableCollision() && Breaches==0,TEXT("too late by a moment: the blackout comes during the crossing and the trial still restarts cleanly")); });

    Exposure(TEXT("cold"),EReturnTrial::Cold,EReturnCollapse::Cold,0);
    Exposure(TEXT("heat"),EReturnTrial::Heat,EReturnCollapse::Heat,180);
    Until(TEXT("return to the standard run"),8,[this]
    {
        if (D->Trial==EReturnTrial::Standard) return true;
        if (CanTap() && GFrameCounter>LastTap+20) Tap(EKeys::Gamepad_DPad_Left);
        return false;
    });
    Wait(.5f);
    Do([this]{ Check(D->Place==EReturnPlace::Cabin && V()->Oxygen==V()->TankLitres && V()->Collapse==EReturnCollapse::None,TEXT("the restart control cycles back to the standard run")); });
}

void FReturnRoute::View(const TCHAR* Name,const FVector& Eye,const FVector& Toward,const FVector& Lamp,float Angle,bool bDark)
{
    // Repeats the camera of an approved picture, with the lamp on the same point, so the two can be laid side by side.
    const FRotator Aim=(Toward-Eye).Rotation();
    Do([this,Eye,Aim,Lamp,Angle]
    {
        const bool bDry=Eye.Z>0;
        D->Trial=EReturnTrial::Standard;
        D->ResetTrial();
        if (bDry) D->Swimmer->DisableMovement();
        else D->Afloat(Eye-FVector(0,0,P01::SwimEye),Aim.Yaw);
        Put(Eye-FVector(0,0,bDry?P01::StandEye-P01::StandHalf:P01::SwimEye),Aim.Yaw,Aim.Pitch);
        D->Eye->SetFieldOfView(Angle);
        D->TestBeam=Lamp;
    });
    Wait(1.2f);
    Do([this,Title=FString(Name)]{ Shot(*Title); });
    Wait(.4f);
    if (bDark)
    {
        Do([this]{ Tap(EKeys::F); });
        Wait(.8f);
        Do([this,Title=FString(Name)]{ Shot(*(Title+TEXT("-dark"))); });
        Wait(.4f);
        Do([this]{ Tap(EKeys::F); });
        Wait(.2f);
    }
    Do([this]{ D->Eye->SetFieldOfView(P01::Fov); D->TestBeam=FVector::ZeroVector; D->ResetTrial(); });
}

void FReturnRoute::Scenery()
{
    const FVector Eye(1300,8,-263), Toward(400,253,-214), Lamp(800,337,21);
    View(TEXT("30-ref-return"),Eye,Toward,Lamp,71.5f,true);
    View(TEXT("31-ref-shelf"),FVector(1200,-354,-455),FVector(1300,100,-812),FVector(1060,12,-875),78.6f,false);
    View(TEXT("32-ref-mineral"),FVector(5338,-91,-27),FVector(5400,-160,11),FVector(5400,-158,10),55.8f,false);
    View(TEXT("33-ref-deck"),FVector(-195,-25,164),FVector(12,8,45),FVector(12,8,45),81.2f,true);
    View(TEXT("34-ref-hull"),FVector(621,-583,-314),FVector(-102,0,51),FVector(0,-60,-60),44.5f,true);
    View(TEXT("35-ref-filter"),FVector(-16,2,140),FVector(106,11,126),FVector(106,11,126),60,false);
    // The same return view as the game shows it, then the way home from further out.
    View(TEXT("36-return-105"),Eye,Toward,Lamp,P01::Fov,true);
    for (int32 Far:{25,40,60}) View(*FString::Printf(TEXT("37-home-from-%d-m"),Far),FVector(Far*100,0,-250),FVector(0,0,-120),FVector(0,0,-120),P01::Fov,true);
}

void FReturnRoute::Assets()
{
    // Space to move, measured against the solid copies alone.
    Do([this]
    {
        D->Trial=EReturnTrial::Standard;
        D->ResetTrial();
        UWorld* World=D->GetWorld();
        FCollisionQueryParams Query;
        Query.AddIgnoredActor(D);
        FHitResult Hit;
        double Clear=0;
        for (double R=30;R<=56;R+=.5)
        {
            if (World->SweepSingleByChannel(Hit,FVector(0,0,-300),FVector(0,0,-12-R),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(float(R)),Query)) break;
            Clear=R;
        }
        Check(Clear>=45,FString::Printf(TEXT("the trunk is clear from open water to the closed plates for a body %.0f cm across"),Clear*2));
        int32 Holes=0, Rays=0;
        for (int32 K=-1;K<=9;K++)
            for (double Side:{-.5,.5})
                for (double Y=-1050;Y<=1050;Y+=70)
                {
                    const double X=K*2700+Side;
                    if (X<-2490 || X>24290 || (FMath::Abs(X)<420 && FMath::Abs(Y)<160)) continue;
                    Rays++;
                    if (!World->LineTraceSingleByChannel(Hit,FVector(X,Y,-200),FVector(X,Y,500),ECC_Pawn,Query)) Holes++;
                }
        Check(Holes==0,FString::Printf(TEXT("the ice ceiling is solid across every section join (%d rays, %d gaps)"),Rays,Holes));
        int32 Leaky=0;
        for (double X:{-190.,25.}) for (double S:{-1.,1.})
            if (!World->SweepSingleByChannel(Hit,FVector(X,0,130),FVector(X,S*400,130),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(20),Query) || FMath::Abs(Hit.Location.Y)>140) Leaky++;
        Check(Leaky==0,TEXT("the cabin windows are solid"));
        const bool bShelf=World->LineTraceSingleByChannel(Hit,FVector(800,0,-400),FVector(800,0,-1200),ECC_Pawn,Query);
        Check(bShelf,FString::Printf(TEXT("the shelf is solid, %.1f m below the deck"),-Hit.Location.Z/100));
        Check(D->Body->Parts()==23 && D->Body->Clips()==18,FString::Printf(TEXT("the diver has %d parts and %d clips"),D->Body->Parts(),D->Body->Clips()));
        Check(D->Body->Worn().Num()==11 && D->Body->Unworn().Num()==14,FString::Printf(TEXT("%d of them are arms and equipment in view, and others see %d more: the same arms, helmet, visor and collar"),D->Body->Worn().Num(),D->Body->Unworn().Num()));
        FString Clip;
        const double Slip=D->Body->Loosest(Clip);
        Check(Slip<.1,FString::Printf(TEXT("the helmet keeps its seat on the neck in every frame of every clip (%.3f cm at most, %s)"),Slip,*Clip));
    });

    // Hands on deck: lamp held, then both hands free, then the lamp again because nobody leaves without it.
    Wait(.5f);
    Do([this]{ Key(EKeys::W,true); });
    Wait(.5f);
    Do([this]{ Shot(TEXT("40-cabin-walk-lamp")); });
    Wait(.2f);
    Do([this]{ Key(EKeys::W,false); Tap(EKeys::H); });
    Wait(.7f);
    Do([this]{ Check(D->bAway && !D->Beam->IsVisible(),TEXT("keyboard H puts the lamp away on deck")); Tap(EKeys::F); Peak=PeakArm=-999; Top=Half=999; bShot=false; });
    Run(1.6f,[this](float)
    {
        Stick(EKeys::Gamepad_LeftY,-.6f);
        Face(0,-55);
        // Free arms swing opposite each other beside the body.
        const double L=D->Body->GetComponentTransform().InverseTransformPosition(D->Body->Where(TEXT("Hand_L"))).X, R=D->Body->GetComponentTransform().InverseTransformPosition(D->Body->Where(TEXT("Hand_R"))).X;
        Peak=FMath::Max(Peak,L-R); Top=FMath::Min(Top,L-R);
        if (!bShot && Since>1) { bShot=true; Shot(TEXT("41-cabin-hands-free")); }
    });
    Do([this]
    {
        Stick(EKeys::Gamepad_LeftY,0);
        Check(!D->Beam->IsVisible(),TEXT("the light control does nothing while the lamp is away"));
        Check(Peak>8 && Top<-8,FString::Printf(TEXT("with both hands free the arms swing opposite each other (%.0f to %.0f cm apart)"),Top,Peak));
        Key(EKeys::LeftControl,true);
    });
    Wait(.8f);
    Do([this]{ Shot(TEXT("42-crouch-hands-free")); });
    Wait(.2f);
    Do([this]{ Key(EKeys::LeftControl,false); Key(EKeys::W,true); });
    Until(TEXT("walk to the hatch"),6,[this]{ Face(0,-40); return D->GetActorLocation().X>=-100; });
    Do([this]{ Key(EKeys::W,false); });
    Until(TEXT("aim at the hatch"),4,[this]{ return FaceAt(HatchPoint()) && D->bTarget; });
    Do([this]{ Tap(EKeys::E); bShot=false; });
    Until(TEXT("leave with free hands"),5,[this]{ if (D->Place==EReturnPlace::Hatch && !D->Sealed() && !D->bAway) Early++; if (!bShot && D->Open>.2f) { bShot=true; Shot(TEXT("43-plates-opening")); } return D->Place==EReturnPlace::Water; });
    Do([this]{ Check(Early==0,TEXT("the free hand stays free until then")); Check(!D->bAway && D->Beam->IsVisible(),TEXT("diving takes the lamp back in hand once the helmet is shut")); });
    Wait(.8f);
    Do([this]{ Check(D->Open==0,TEXT("the plates close behind the diver")); });

    // Arms against everything they used to sink into: the torso below, a wall and the ice at the distance a body can reach.
    Do([this]{ D->ResetTrial(); Put(FVector(-200,0,P01::StandHalf),0,-86); });
    Wait(.6f);
    Do([this]{ Shot(TEXT("49-near-down-lamp")); });
    Wait(.2f);
    Do([this]{ Key(EKeys::Q,true); });
    Wait(.6f);
    Do([this]{ Shot(TEXT("49-near-down-wrist")); });
    Wait(.2f);
    Do([this]{ D->Aim=FRotator(0,90,0); Key(EKeys::Q,false); Key(EKeys::W,true); });
    Wait(1.6f);
    Do([this]{ Shot(TEXT("49-near-wall-lamp")); Key(EKeys::Q,true); });
    Wait(.6f);
    Do([this]{ Shot(TEXT("49-near-wall-wrist")); });
    Wait(.2f);
    Do([this]{ Key(EKeys::Q,false); Float(FVector(2000,0,-250),0,60,V()->TankLitres); });
    Wait(3);
    Do([this]{ Shot(TEXT("49-near-ice-lamp")); Key(EKeys::Q,true); });
    Wait(.6f);
    Do([this]{ Shot(TEXT("49-near-ice-wrist")); });
    Wait(.2f);
    Do([this]{ Key(EKeys::Q,false); Key(EKeys::W,false); });

    // The plates, seen from standing height at stages of their travel. Nothing painted on them may show through the floor.
    for (int32 Stage:{5,9,12,24})
    {
        Do([this,Stage]{ D->ResetTrial(); D->Swimmer->DisableMovement(); Put(FVector(-62,30,P01::StandHalf),-25,-62); D->TestOpen=Stage/60.f; });
        Wait(.5f);
        Do([this,Stage]{ Shot(*FString::Printf(TEXT("48-plates-%02d"),Stage)); });
        Wait(.3f);
    }
    Do([this]{ D->TestOpen=-1; D->Trial=EReturnTrial::Standard; D->ResetTrial(); Float(FVector(2000,0,-250),0,0,V()->TankLitres); });
    Wait(.5f);

    // Posture. The approved loops trail the monitor arm beside the thigh, and a reading lifts it while the legs go on.
    Do([this]{ Put(FVector(2000,0,-250),0,0); Key(EKeys::W,true); });
    Wait(2);
    Do([this]
    {
        const FVector Hand=InView(TEXT("Hand_L")), Lamp=InView(TEXT("Lamp"));
        Check(Hand.X<0 && Hand.Z<-40 && Hand.Y<0,FString::Printf(TEXT("cruising, the monitor hand trails behind the eye (%.0f %.0f %.0f cm)"),Hand.X,Hand.Y,Hand.Z));
        Check(FVector::Dist(Lamp,FVector(38,20,-12))<2,FString::Printf(TEXT("the lamp stays in its approved grip (%.0f %.0f %.0f cm)"),Lamp.X,Lamp.Y,Lamp.Z));
        Shot(TEXT("44-cruise")); Key(EKeys::Q,true); Before=D->Strokes;
    });
    Wait(2.6f);
    Do([this]
    {
        const FBox2D G=D->Glass(FVector2D(1280,720));
        Note(FString::Printf(TEXT("wrist  screen at %.0f %.0f to %.0f %.0f px at 720p while cruising"),G.Min.X,G.Min.Y,G.Max.X,G.Max.Y));
        // The wrist pose approved with Step 3 (Art/P01-Step3/Wrist) shows a screen 343 px wide, from about 317 328 to 661 571.
        Check(FVector2D::Distance(G.Min,FVector2D(317,328))<22 && FVector2D::Distance(G.Max,FVector2D(661,571))<22,TEXT("the raised monitor sits where the approved Step 3 pose puts it"));
        Check(D->Strokes>Before,TEXT("the fins keep beating during a reading"));
        Shot(TEXT("45-wrist-cruise"));
    });
    Wait(.4f);
    Do([this]{ Key(EKeys::Q,false); });
    Wait(.6f);
    Do([this]{ Check(InView(TEXT("Hand_L")).X<0,TEXT("released, the arm goes back to the side")); Key(EKeys::W,false); });
    Wait(3);
    Do([this]{ Before=D->Strokes; });
    Wait(2);
    Do([this]{ Check(D->Strokes==Before,TEXT("no fin strokes while coasting")); });

    // The mineral, with each device. It must be reached before the ice, and it stays.
    for (int32 Dev=0;Dev<2;Dev++)
    {
        Do([this,Dev]{ Put(FVector(5700,-60,-170),180,0); Swim()->Bumps=0; D->Inspect=-1; Before=D->Inspected; bShot=false; Forward(Dev,true); });
        Until(TEXT("swim up to the mineral"),15,[this,Dev]
        {
            const FVector Near=D->Stone->Bounds.Origin;
            if (Dev) FacePad((Near-D->EyeAt()).Rotation().Yaw,(Near-D->EyeAt()).Rotation().Pitch); else FaceAt(Near);
            return D->bMineral;
        });
        Do([this,Dev]{ Forward(Dev,false); if (Dev) { Stick(EKeys::Gamepad_RightX,0); Stick(EKeys::Gamepad_RightY,0); } Entry=FVector::Dist(D->EyeAt(),P01::Mineral); });
        Do([this]{ Check(Swim()->Bumps==0,FString::Printf(TEXT("the mineral is in reach from %.0f cm, before touching the ice (%d contacts)"),Entry,Swim()->Bumps)); });
        Run(1.5f,[this](float){ FaceAt(D->Stone->Bounds.Origin); });
        Do([this,Dev]
        {
            Note(FString::Printf(TEXT("mineral  in reach from %.0f cm, came to rest %.0f cm away, %d contacts with the ice"),Entry,FVector::Dist(D->EyeAt(),P01::Mineral),Swim()->Bumps));
            Check(D->bMineral,FString::Printf(TEXT("the mineral is selected at rest, %s"),Dev?TEXT("controller"):TEXT("mouse")));
            if (!Dev) Shot(TEXT("46-mineral-prompt"));
        });
        Wait(.3f);
        Do([this,Dev]{ Tap(Dev?EKeys::Gamepad_FaceButton_Left:EKeys::E); });
        Until(TEXT("inspect"),3,[this]{ if (!bShot && D->Inspect>=.4f) { bShot=true; Note(FString::Printf(TEXT("mineral  at contact the glove is at %.0f %.0f %.0f cm in view"),InView(TEXT("Hand_L")).X,InView(TEXT("Hand_L")).Y,InView(TEXT("Hand_L")).Z)); Shot(TEXT("47-mineral-inspect")); } return D->Inspected>Before && D->Inspect<0; });
        Do([this]{ Check(D->Inspected==Before+1 && D->Stone->IsVisible() && D->Stone->IsRegistered(),TEXT("one inspection, and the mineral stays in place")); });
    }

    // A hurried ascent: full speed straight up from below with no button. The plates must be clear in time.
    Do([this]{ Float(FVector(0,0,-900+150),0,87,V()->TankLitres); Clock=D->Time; Key(EKeys::W,true); Key(EKeys::LeftShift,true); });
    Until(TEXT("rush up into the cabin"),15,[this]{ if (D->Place==EReturnPlace::Water) { const FRotator Up=(FVector(0,0,P01::Water)-D->EyeAt()).Rotation(); Face(D->EyeAt().Z>-250?D->Aim.Yaw:Up.Yaw,87); } return D->Place==EReturnPlace::Cabin; });
    Do([this]{ Key(EKeys::W,false); Key(EKeys::LeftShift,false); Check(Pinched==0 && D->Place==EReturnPlace::Cabin,FString::Printf(TEXT("an accelerated ascent enters through open plates (%.1f s from 7 m below)"),D->Time-Clock)); });
    Wait(1);

    // The whole route, out and back. Nothing may block a swimmer who keeps a few metres under the ice.
    Do([this]{ Float(FVector(300,0,-260),0,0,V()->TankLitres); Pace(4); Key(EKeys::W,true); Key(EKeys::LeftShift,true); });
    Until(TEXT("swim out to the end of the ice"),150,[this]{ V()->Oxygen=V()->TankLitres; LastOxygen=-1; Swim()->Fatigue=0; FaceAt(FVector(24000,0,-260)); return D->GetActorLocation().X>23400; });
    Do([this]{ Check(Swim()->Bumps==0,FString::Printf(TEXT("231 m outbound without touching anything (%d contacts)"),Swim()->Bumps)); Swim()->Bumps=0; });
    Until(TEXT("swim home"),150,[this]{ V()->Oxygen=V()->TankLitres; LastOxygen=-1; Swim()->Fatigue=0; FaceAt(FVector(200,-120,-300)); return D->GetActorLocation().X<400; });
    Do([this]{ Key(EKeys::W,false); Key(EKeys::LeftShift,false); Pace(1); Check(Swim()->Bumps==0,FString::Printf(TEXT("and back along the other side (%d contacts)"),Swim()->Bumps)); D->ResetTrial(); });
    Wait(.5f);
}

// The surface, met from both sides. One picture is taken in each crossing, so taking it cannot disturb the next.
void FReturnRoute::Surface()
{
    static const TCHAR* Down[]={TEXT("70-dive-visor"),TEXT("71-dive-splash-1"),TEXT("72-dive-splash-2"),TEXT("73-dive-splash-3")};
    static const TCHAR* Up[]={TEXT("74-rise-splash-1"),TEXT("75-rise-splash-2"),TEXT("76-rise-splash-3"),TEXT("77-rise-splash-4"),TEXT("78-rise-settled"),TEXT("79-rise-visor")};
    static const float DownAt[]={-1,.1f,.24f,.42f}, UpAt[]={.07f,.2f,.4f,.55f,-1,-2};
    Do([this]{ D->ResetTrial(); Put(FVector(-110,0,P01::StandHalf),0,-40); });
    for (int32 i=0;i<6;i++)
    {
        Until(TEXT("aim at the hatch"),4,[this]{ return FaceAt(HatchPoint()) && D->bTarget && D->Seal==0; });
        Do([this]{ Tap(EKeys::E); Clock=D->Time; Entry=0; bShot=false; });
        Until(TEXT("dive"),5,[this,i]
        {
            if (Entry==0 && D->EyeAt().Z<P01::Water) Entry=D->Time;
            if (!bShot && i<4 && (DownAt[i]<0 ? D->Seal>.4f && D->Seal<1 : D->Visor->Running() && D->Visor->Since()>=DownAt[i])) { bShot=true; Shot(Down[i]); }
            return D->Place==EReturnPlace::Water && !D->Visor->Running();
        });
        Do([this]{ Note(FString::Printf(TEXT("hatch  dive: at the surface after %.2f s, in the water and free to swim by %.2f s"),Entry-Clock,D->Time-Clock)); });
        Wait(.6f);
        Until(TEXT("aim at the hatch from below"),6,[this]{ return FaceAt(HatchPoint()) && D->bTarget; });
        Do([this]{ Tap(EKeys::E); Clock=D->Time; Entry=0; bShot=false; });
        Until(TEXT("rise"),6,[this,i]
        {
            if (Entry==0 && D->EyeAt().Z>P01::Water) Entry=D->Time;
            const bool bNow=UpAt[i]==-1 ? D->Place==EReturnPlace::Cabin && !D->Visor->Running() : UpAt[i]==-2 ? D->Seal>.3f && D->Seal<.7f : D->Visor->Running() && D->Visor->Since()>=UpAt[i];
            if (!bShot && bNow) { bShot=true; Shot(Up[i]); }
            if (D->Place!=EReturnPlace::Water && D->EyeAt().Z>P01::Deck+60) Face(0,-25);
            return D->Place==EReturnPlace::Cabin && D->Seal==0;
        });
        Do([this]{ Note(FString::Printf(TEXT("hatch  rise: broke the surface after %.2f s, visor fully open by %.2f s"),Entry-Clock,D->Time-Clock)); });
        Wait(.4f);
    }
}

// The suit from outside, as another player would see it: arms joined at the shoulders, helmet on, and none of the view arms.
void FReturnRoute::Suit()
{
    Do([this]
    {
        D->Trial=EReturnTrial::Standard;
        D->ResetTrial();
        PC->GetHUD()->bShowHUD=false;
        Outside=D->GetWorld()->SpawnActor<ACameraActor>();
        Outside->GetCameraComponent()->SetFieldOfView(50);
        Outside->GetCameraComponent()->bConstrainAspectRatio=false;
        auto* Lamp=NewObject<UPointLightComponent>(Outside.Get());
        Lamp->SetupAttachment(Outside->GetRootComponent());
        Lamp->SetRelativeLocation(FVector(0,-60,50));
        Lamp->SetIntensityUnits(ELightUnits::Candelas);
        Lamp->SetIntensity(3.5f);
        Lamp->SetAttenuationRadius(700);
        Lamp->SetLightingChannels(true,true,false);
        Lamp->SetCastShadows(false);
        Lamp->RegisterComponent();
        PC->SetViewTarget(Outside.Get());
    });
    // From is relative to the eye along the heading of the body.
    const auto Look=[this](const TCHAR* Name,const FVector& From,const FVector& At,float Settle)
    {
        Run(Settle,[this,From,At](float)
        {
            const FRotator Heading(0,D->Aim.Yaw,0);
            const FVector Place=D->EyeAt()+Heading.RotateVector(From);
            Outside->SetActorLocationAndRotation(Place,(D->EyeAt()+Heading.RotateVector(At)-Place).Rotation());
        });
        Do([this,Name]{ Shot(Name); });
        Wait(.3f);
    };
    const auto Whole=[this](const TCHAR* Name)
    {
        Do([this,Name]{ Check(Torn<.5,FString::Printf(TEXT("%s, the arms stay within %.3f cm of their shoulders"),Name,Torn)); Torn=0; });
    };
    const FVector Side(85,-70,12), Front(120,-35,0), Head(0,0,-12);
    Do([this]{ Put(FVector(-260,0,P01::StandHalf),0,0); });
    Look(TEXT("60-suit-standing"),Side,Head,1);
    Whole(TEXT("standing"));
    Do([this]{ Key(EKeys::W,true); });
    Look(TEXT("61-suit-walking"),Side,Head,.45f);
    Whole(TEXT("walking"));
    Do([this]{ Key(EKeys::W,false); Put(FVector(-260,0,P01::StandHalf),0,0); Key(EKeys::LeftControl,true); });
    Look(TEXT("62-suit-crouched"),Side,Head,1);
    Whole(TEXT("crouching"));
    Do([this]{ Key(EKeys::LeftControl,false); Float(FVector(1500,0,-300),0,0,V()->TankLitres); Key(EKeys::W,true); });
    Look(TEXT("63-suit-cruise"),FVector(110,-130,20),FVector(-45,0,-25),2);
    Look(TEXT("64-suit-cruise-neck"),FVector(45,-85,10),FVector(-5,0,-12),.3f);
    Whole(TEXT("cruising"));
    Do([this]{ Key(EKeys::W,false); });
    // The visor half-way through each direction of its travel.
    for (int32 Way:{1,-1})
    {
        Do([this,Way]{ if (Way>0) D->ResetTrial(); else Float(FVector(0,0,-300),0,60,V()->TankLitres); D->Cross(Way); bShot=false; });
        Until(Way>0?TEXT("close the visor"):TEXT("open the visor"),8,[this,Way,Front,Head]
        {
            const FRotator Heading(0,D->Aim.Yaw,0);
            const FVector Place=D->EyeAt()+Heading.RotateVector(Front*.62);
            Outside->SetActorLocationAndRotation(Place,(D->EyeAt()-FVector(0,0,4)-Place).Rotation());
            if (!bShot && D->Seal>.3f && D->Seal<.7f) { bShot=true; Shot(Way>0?TEXT("65-suit-visor-closing"):TEXT("66-suit-visor-opening")); }
            return Way>0 ? D->Place==EReturnPlace::Water : D->Place==EReturnPlace::Cabin && D->Seal==0;
        });
        Whole(Way>0?TEXT("diving"):TEXT("rising"));
    }
    // The same changes of hand and wrist that the wearer sees, then back to the wearer's own view.
    Do([this]{ D->ResetTrial(); Put(FVector(-260,0,P01::StandHalf),0,0); Tap(EKeys::H); });
    Look(TEXT("67-suit-hands-free"),Front,Head,1);
    Do([this]{ Tap(EKeys::H); Key(EKeys::Q,true); });
    Look(TEXT("68-suit-wrist"),FVector(-45,-60,40),FVector(5,-5,-3),1);
    Whole(TEXT("changing hands and reading the wrist"));
    Do([this]{ PC->SetViewTarget(D); PC->GetHUD()->bShowHUD=true; });
    Wait(.5f);
    Do([this]{ Shot(TEXT("69-suit-own-view")); Key(EKeys::Q,false); });
    Wait(.5f);
}

void FReturnRoute::Tape(const TCHAR* Name,float Seconds)
{
    Do([this,Name,Seconds]{ Note(FString::Printf(TEXT("tape  %s begins"),Name)); UAudioMixerBlueprintLibrary::StartRecordingOutput(D,Seconds); });
}

void FReturnRoute::Tape(const TCHAR* Name)
{
    Do([this,Name]{ UAudioMixerBlueprintLibrary::StopRecordingOutput(D,EAudioRecordingExportType::WavFile,Name,TEXT("P01")); });
    Wait(.5f);
}

void FReturnRoute::Sounds()
{
    // Each passage is recorded from the game's own output and measured against the delivered files afterwards.
    // The offline audio device can render more than one frame's worth per frame. -ReturnAudioPace matches the trial to it.
    float AudioPace=1;
    FParse::Value(FCommandLine::Get(),TEXT("ReturnAudioPace="),AudioPace);
    Do([this,AudioPace]{ Pace(AudioPace); });
    // Beds alone, still, through three loop boundaries.
    Do([this]{ Float(FVector(3000,0,-500),0,0,V()->TankLitres); D->Sound->Solo=1; });
    Wait(1);
    Tape(TEXT("Beds"),225);
    Run(224,[this](float){ V()->Oxygen=V()->TankLitres; LastOxygen=-1; });   // topped up by the test, so the no-refill rule looks away
    Tape(TEXT("Beds"));

    // The beacon alone. Four bearings at 30 m, then the same heading at three distances.
    Do([this]{ D->Sound->Solo=2; });
    Wait(.2f);
    Tape(TEXT("Beacon"),70);
    static const double Bearings[]={180,90,0,-90}, Ranges[]={1000,6000,12000};
    for (double Yaw:Bearings)
    {
        Do([this,Yaw]{ Put(FVector(3000,0,-125),Yaw,0); D->Sound->SinceBeacon=3.4f; });
        Wait(3);
    }
    for (double Far:Ranges)
    {
        Do([this,Far]{ Put(FVector(Far,0,-125),180,0); D->Sound->SinceBeacon=3.4f; });
        Wait(3);
    }
    Tape(TEXT("Beacon"));

    // Breathing alone, from rest to an empty tank. The cycle must shorten with effort and settle again.
    Do([this]{ D->Sound->Solo=3; Float(FVector(300,0,-500),0,0,V()->TankLitres); });
    Wait(.2f);
    Tape(TEXT("Breath"),150);
    Wait(14);
    Do([this]{ Result.Add(TEXT("rest"),D->Sound->Cycle); Key(EKeys::W,true); });
    Wait(18);
    Do([this]{ Result.Add(TEXT("cruise"),D->Sound->Cycle); Key(EKeys::LeftShift,true); });
    Wait(20);
    Do([this]{ Result.Add(TEXT("sprint"),D->Sound->Cycle); Key(EKeys::W,false); Key(EKeys::LeftShift,false); });
    Wait(30);
    Do([this]{ Result.Add(TEXT("settled"),D->Sound->Cycle); V()->Oxygen=0; });
    Wait(13.5f);
    Do([this]
    {
        Result.Add(TEXT("empty"),D->Sound->Cycle);
        const auto R=[this](const TCHAR* Name){ return Result.FindRef(Name); };
        Note(FString::Printf(TEXT("sound  breath cycle: rest %.2f s, cruising %.2f s, accelerated %.2f s, 30 s later %.2f s, empty tank %.2f s"),R(TEXT("rest")),R(TEXT("cruise")),R(TEXT("sprint")),R(TEXT("settled")),R(TEXT("empty"))));
        Check(FMath::IsNearlyEqual(R(TEXT("rest")),5.,.25),TEXT("relaxed breathing is a five second cycle"));
        Check(R(TEXT("cruise"))<R(TEXT("rest")) && R(TEXT("sprint"))<R(TEXT("cruise")) && R(TEXT("empty"))<R(TEXT("sprint")),TEXT("breathing quickens with effort, and most of all on an empty tank"));
        Check(R(TEXT("settled"))>R(TEXT("sprint"))+.5,TEXT("breathing settles again after effort"));
    });
    Tape(TEXT("Breath"));

    // Each crossing by itself, from the key press, to lay beside the approved studies Entry-v2 and Exit-v6.
    static const TCHAR* Cues[]={TEXT("Helmet_Seal"),TEXT("Water_Rush"),TEXT("Surface_Suck"),TEXT("Pour_Off"),TEXT("Boot_Blend"),TEXT("Helmet_Release"),TEXT("Controlled_Out"),TEXT("Drip_")};
    const auto Zero=[this]{ for (const TCHAR* C:Cues) Result.Add(C,D->Sound->Family(C)); };
    const auto Told=[this]
    {
        FString Line;
        for (const TCHAR* C:Cues) Line+=FString::FromInt(D->Sound->Family(C)-int32(Result.FindRef(C)));
        return Line;                                  // one digit for each family, in the order above
    };
    const auto Ready=[this](bool bDry){ D->ResetTrial(); if (bDry) Put(FVector(-95,0,P01::StandHalf),0,-40); else Float(FVector(0,0,-320),0,87,V()->TankLitres); };
    Do([this,Ready]{ D->Sound->Solo=0; D->Trial=EReturnTrial::Standard; Ready(true); });
    Until(TEXT("aim at the hatch"),4,[this]{ return FaceAt(HatchPoint()) && D->bTarget; });
    Wait(1);
    Tape(TEXT("Entry"),12);
    Do([this,Zero]{ Zero(); D->Sound->SinceBeacon=-3; Tap(EKeys::E); });
    Wait(7);
    Tape(TEXT("Entry"));
    Do([this,Told,Ready]
    {
        Check(D->Place==EReturnPlace::Water && Told()==TEXT("11000000"),FString::Printf(TEXT("a dive plays one seal and one rush of water, nothing else (%s)"),*Told()));
        Ready(false);
    });
    Until(TEXT("aim at the hatch from below"),6,[this]{ return FaceAt(HatchPoint()) && D->bTarget; });
    Wait(2);
    Tape(TEXT("Exit"),12);
    Do([this,Zero]{ Zero(); D->Sound->SinceBeacon=-3; Tap(EKeys::E); });
    Wait(7);
    Tape(TEXT("Exit"));
    Do([this,Told]{ Check(D->Place==EReturnPlace::Cabin && Told()==TEXT("00111116"),FString::Printf(TEXT("a return plays one pull, one pour, one landing, one release, one breath out and six drips (%s)"),*Told())); });

    // Turned around once at a chosen point of the path. What has not happened stays silent, and what is no longer true fades.
    static const struct { const TCHAR* Name; bool bDive; double At; const TCHAR* Want; const TCHAR* Gone; } Reverses[]=
    {
        {TEXT("down, turned before the water"),true,.3,TEXT("10001110"),TEXT("Water_Rush")},
        {TEXT("down, turned with wet boots"),true,.55,TEXT("11001116"),TEXT("Water_Rush")},
        {TEXT("down, turned well under"),true,.85,TEXT("11111116"),TEXT("Water_Rush")},
        {TEXT("up, turned before the pull"),false,.85,TEXT("00000000"),TEXT("Surface_Suck")},
        {TEXT("up, turned in the pull"),false,.7,TEXT("00100000"),TEXT("Surface_Suck")},
        {TEXT("up, turned with wet boots"),false,.52,TEXT("01110000"),TEXT("Pour_Off")},
        {TEXT("up, turned before the deck"),false,.15,TEXT("01110000"),TEXT("Pour_Off")},
    };
    Tape(TEXT("Turns"),90);
    for (const auto& Turn:Reverses)
    {
        Do([&Turn,Ready]{ Ready(Turn.bDive); });
        Until(TEXT("aim at the hatch"),6,[this]{ return FaceAt(HatchPoint()) && D->bTarget; });
        Do([this,Zero]{ Zero(); D->Sound->SinceBeacon=-3; Tap(EKeys::E); });
        Until(TEXT("the turning point"),4,[this,&Turn]{ return D->Place==EReturnPlace::Hatch && (Turn.bDive ? D->Passage>=Turn.At : D->Passage<=Turn.At) && CanTap(); });
        Do([this]{ Tap(EKeys::E); });
        Wait(.06f);
        Do([this,&Turn]{ Check(!D->Sound->Live(Turn.Gone),FString::Printf(TEXT("%s: %s gives way at once"),Turn.Name,Turn.Gone)); });
        Wait(7.5f);
        Do([this,&Turn,Told]{ Check((D->Place==EReturnPlace::Cabin)==Turn.bDive && Told()==Turn.Want,FString::Printf(TEXT("%s: the cues are %s, expected %s"),Turn.Name,*Told(),Turn.Want)); });
    }
    // Back in the water while the suit still drips.
    Until(TEXT("up once more"),12,[this]{ if (D->Place==EReturnPlace::Water && FaceAt(HatchPoint()) && D->bTarget && CanTap()) Tap(EKeys::E); return D->Place==EReturnPlace::Cabin; });
    Until(TEXT("the first drip"),4,[this]{ FaceAt(HatchPoint()); return D->bTarget && D->Sound->Live(TEXT("Drip_")); });
    Do([this,Zero]{ Zero(); Tap(EKeys::E); });
    Wait(.06f);
    Do([this]{ Check(!D->Sound->Live(TEXT("Drip_")) && !D->Sound->Live(TEXT("Controlled_Out")),TEXT("a fresh dive ends the drips and the breath of the last return")); });
    Wait(6);
    Do([this,Told]{ Check(Told()==TEXT("11000000"),FString::Printf(TEXT("and no drip or breath of it follows the diver down (%s)"),*Told())); });
    Tape(TEXT("Turns"));

    // A whole trip with everything on: cabin, dive, out, turn, home.
    Do([this]{ D->Sound->Solo=0; D->Trial=EReturnTrial::Standard; D->ResetTrial(); });
    Wait(.5f);
    Tape(TEXT("Trip"),120);
    Wait(5);
    Do([this]{ Key(EKeys::W,true); });
    Until(TEXT("walk to the hatch"),6,[this]{ Face(0,0); return D->GetActorLocation().X>=-100; });
    Do([this,Zero]{ Key(EKeys::W,false); Zero(); });
    Until(TEXT("aim at the hatch"),4,[this]{ return FaceAt(HatchPoint()) && D->bTarget; });
    Do([this]{ Tap(EKeys::E); });
    Until(TEXT("dive"),5,[this]{ return D->Place==EReturnPlace::Water; });
    Until(TEXT("look along the route"),4,[this]{ return Face(0,0); });
    Do([this]{ Key(EKeys::LeftControl,true); });
    Wait(2);
    Do([this]{ Key(EKeys::LeftControl,false); Key(EKeys::W,true); });
    Wait(12);
    Do([this]{ Key(EKeys::LeftShift,true); });
    Wait(8);
    Do([this]{ Key(EKeys::LeftShift,false); Key(EKeys::W,false); Tap(EKeys::F); });
    Wait(6);
    Do([this]{ Tap(EKeys::F); });
    // A slow turn home, so the pulse is heard to move across.
    Run(6,[this](float){ Mouse.X+=30*Dt; });
    Do([this]{ Key(EKeys::W,true); });
    Until(TEXT("swim home"),60,[this]{ FaceAt(FVector(280,0,-500)); return D->GetActorLocation().X<460; });
    Until(TEXT("enter"),20,[this]
    {
        if (D->Place==EReturnPlace::Water && FaceAt(HatchPoint()) && D->bTarget && CanTap()) Tap(EKeys::E);
        return D->Place==EReturnPlace::Cabin;
    });
    Do([this]{ Key(EKeys::W,false); });
    Wait(7);
    Tape(TEXT("Trip"));
    Do([this,Zero,Told]
    {
        Check(Told()==TEXT("11111116"),FString::Printf(TEXT("a whole trip plays each crossing cue once (%s)"),*Told()));
        Zero();
        Samples=Flips=0; Entry=NextFlip=0; bShot=false;
    });

    // Reversals: the cues must match the crossings, not the button.
    Tape(TEXT("Reversals"),30);
    Steps.Add([this](float T)
    {
        const bool bUnder=D->EyeAt().Z<P01::Water;
        if (bUnder!=bShot) { bShot=bUnder; if (bUnder) Entry++; else Samples++; }
        const bool bCrossing=D->Place==EReturnPlace::Hatch;
        if ((!bCrossing && Flips>=12) || T>40) return true;
        if (!bCrossing) FaceAt(HatchPoint());
        if ((bCrossing || D->bTarget) && T>=NextFlip && CanTap())
        {
            Tap(EKeys::E);
            if (bCrossing) Flips++;
            NextFlip=T+Random.FRandRange(.12f,.7f);
        }
        return false;
    });
    Wait(2.5f);
    Tape(TEXT("Reversals"));
    Do([this]
    {
        const auto Since=[this](const TCHAR* C){ return D->Sound->Family(C)-int32(Result.FindRef(C)); };
        Note(FString::Printf(TEXT("sound  %d quick reversals: under %.0f times, out %d times, %d rushes of water, %d pulls, %d pours, %d landings"),
            Flips,Entry,Samples,Since(TEXT("Water_Rush")),Since(TEXT("Surface_Suck")),Since(TEXT("Pour_Off")),Since(TEXT("Boot_Blend"))));
        Check(Since(TEXT("Pour_Off"))==Samples && Since(TEXT("Water_Rush"))>=Entry,TEXT("quick reversals pour once each time the glass comes out, and water meets it each time it goes under"));
        FString Odd;
        for (const auto& C:D->Sound->Played())
            for (const TCHAR* Old:{TEXT("Waterline"),TEXT("Slap"),TEXT("Knock"),TEXT("Thump"),TEXT("Landing"),TEXT("Strike"),TEXT("Pair")})
                if (C.Key.Contains(Old)) Odd+=C.Key+TEXT(" ");
        Check(Odd.IsEmpty(),TEXT("no retired sound has played ")+Odd);
    });

    // The supplemental cues: kicks, hard breathing, the call, and each warning at the device that gives it.
    const auto Kicks=[this]{ return D->Sound->Heard(TEXT("Stroke_A"))+D->Sound->Heard(TEXT("Stroke_B"))+D->Sound->Heard(TEXT("Stroke_C")); };
    const auto Gasps=[this]{ return D->Sound->Heard(TEXT("Effort_In_A"))+D->Sound->Heard(TEXT("Effort_In_B")); };
    Do([this]{ D->Trial=EReturnTrial::Standard; D->ResetTrial(); Float(FVector(3000,0,-400),0,0,V()->TankLitres); Result.Add(TEXT("calls"),D->Sound->Heard(TEXT("Distant_Call"))); });
    Wait(1);
    Tape(TEXT("Cues"),150);
    Do([this,Kicks,Gasps]{ Samples=Kicks()-D->Strokes; Flips=Gasps(); Key(EKeys::W,true); });
    Wait(9);
    Do([this,Kicks,Gasps]
    {
        Check(Kicks()-D->Strokes==Samples && Kicks()>0,TEXT("one swell of water for each fin stroke"));
        Check(Gasps()==Flips,TEXT("cruising keeps the calm breaths"));
        Key(EKeys::LeftShift,true);
    });
    Wait(14);
    Do([this,Gasps]{ Check(Gasps()>Flips,TEXT("hard swimming brings the hard breaths")); Key(EKeys::LeftShift,false); Key(EKeys::W,false); Put(FVector(6900,0,-400),0,0); });
    Wait(28);
    Do([this]{ Check(D->Sound->Heard(TEXT("Distant_Call"))==int32(Result.FindRef(TEXT("calls")))+1,TEXT("the distant call sounds once beyond the mineral")); Samples=D->Sound->Heard(TEXT("Helmet_Low")); Surplus=D->Sound->Heard(TEXT("Helmet_Critical")); Plain=D->Sound->Heard(TEXT("Low_Air")); Flips=D->Sound->Heard(TEXT("Wrist_Alert")); Float(FVector(0,0,-320),0,87,V()->TankLitres*V()->LowFraction+.15f); });
    Wait(4);
    Do([this]{ Check(D->Sound->Heard(TEXT("Helmet_Low"))==Samples+1 && D->Sound->Heard(TEXT("Helmet_Critical"))==Surplus,TEXT("one spoken warning as the tank passes into reserve")); V()->Oxygen=V()->TankLitres*V()->CriticalFraction-.1f; });
    Wait(2);
    Do([this]{ Check(D->Sound->Heard(TEXT("Helmet_Low"))==Samples+1 && D->Sound->Heard(TEXT("Helmet_Critical"))==Surplus+1 && D->Sound->Heard(TEXT("Low_Air"))==Plain && D->Sound->Heard(TEXT("Wrist_Alert"))==Flips,TEXT("a second as it turns critical, never the old cue with it, and the wrist stays quiet under the helmet")); });
    Until(TEXT("enter on a critical tank"),20,[this]
    {
        if (D->Place==EReturnPlace::Water && FaceAt(HatchPoint()) && D->bTarget && CanTap()) Tap(EKeys::E);
        return D->Place==EReturnPlace::Cabin;
    });
    Wait(9);
    Do([this]
    {
        Check(D->Sound->Heard(TEXT("Wrist_Alert"))==Flips+1,TEXT("in the cabin the wrist chimes once for the nearly empty tank, and not again"));
    });
    Tape(TEXT("Cues"));
    Do([this]{ Pace(1); });
}

FString FReturnRoute::Tweak(const FString& Name,const FString& Value)
{
    FString Was;
    for (UObject* Holder:{static_cast<UObject*>(D),static_cast<UObject*>(D->Visor)})
        if (const FProperty* P=Holder->GetClass()->FindPropertyByName(*Name))
        {
            P->ExportText_InContainer(0,Was,Holder,nullptr,Holder,PPF_None);
            P->ImportText_InContainer(*Value,Holder,Holder,PPF_None);
        }
    if (Was.IsEmpty()) Note(TEXT("pacing  no such setting ")+Name);
    return Was;
}

void FReturnRoute::Pacing()
{
    // -ReturnTry="name=value;name=value" instead holds the worst view and changes one setting at a time: a console variable, or with
    // a dot before the name one of the water's own settings. "profile" writes the cost of each pass to the log.
    FString Try;
    if (FParse::Value(FCommandLine::Get(),TEXT("ReturnTry="),Try))
    {
        TArray<FString> Settings;
        Try.ParseIntoArray(Settings,TEXT(";"));
        Settings.Insert(TEXT("as shipped"),0);
        Settings.Add(TEXT("as shipped, again"));
        for (const FString& Setting:Settings)
        {
            Do([this,Setting]
            {
                Float(FVector(0,0,-350),0,87,V()->TankLitres);
                if (Setting==TEXT("profile")) return;
                FString Name,Value;
                if (Setting.StartsWith(TEXT(".")) && Setting.RightChop(1).Split(TEXT("="),&Name,&Value)) Undo=Tweak(Name,Value);
                else if (Setting.Split(TEXT("="),&Name,&Value))
                {
                    IConsoleVariable* Var=IConsoleManager::Get().FindConsoleVariable(*Name);
                    Undo=Var?Var->GetString():FString();
                    if (Var) Var->Set(*Value,ECVF_SetByConsole); else Note(TEXT("pacing  no such setting ")+Name);
                }
            });
            Wait(2);
            if (Setting==TEXT("profile")) { Do([this]{ GEngine->Exec(D->GetWorld(),TEXT("ProfileGPU")); }); Wait(1); continue; }
            Do([this]{ Samples=0; LastGone=Hitches; LastTime=Sum=0; });
            Run(4,[this](float){ Samples++; LastTime=FMath::Max(LastTime,FApp::GetDeltaTime()); Sum+=FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()); });
            Do([this,Setting]
            {
                Note(FString::Printf(TEXT("pacing  %-44s %4.0f frames a second, %d slow, longest %.0f ms, graphics card %.2f ms a frame"),*Setting,Samples/4.,Hitches-int32(LastGone),LastTime*1000,Sum/FMath::Max(Samples,1)));
                FString Name,Value;
                if (Setting.StartsWith(TEXT(".")) && Setting.RightChop(1).Split(TEXT("="),&Name,&Value)) { Tweak(Name,Undo); return; }
                if (Setting.Split(TEXT("="),&Name,&Value))
                    if (IConsoleVariable* Var=IConsoleManager::Get().FindConsoleVariable(*Name)) Var->Set(*Undo,ECVF_SetByConsole);
            });
        }
        return;
    }
    // Ten seconds on each of a set of fixed views, to separate where the diver looks from what the diver does.
    static const struct { const TCHAR* Name; FVector At; double Yaw,Pitch; } Views[]=
    {
        {TEXT("open water, level"),FVector(1550,150,-1750),0,0}, {TEXT("open water, up 60"),FVector(1550,150,-1750),0,60},
        {TEXT("open water, down 60"),FVector(1550,150,-1750),0,-60}, {TEXT("route, level"),FVector(2000,0,-500),0,0},
        {TEXT("route, toward the pod"),FVector(2000,0,-500),180,0}, {TEXT("under the hatch, up"),FVector(0,0,-350),0,87},
        {TEXT("under the hatch, level"),FVector(0,0,-350),0,0},
    };
    for (const auto& View:Views)
    {
        Do([this,&View]{ Float(View.At,View.Yaw,View.Pitch,V()->TankLitres); Samples=0; LastGone=Hitches; });
        Wait(2);
        Do([this]{ Samples=0; LastGone=Hitches; LastTime=Sum=0; });
        Run(10,[this](float){ Samples++; LastTime=FMath::Max(LastTime,FApp::GetDeltaTime()); Sum+=FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()); });
        Do([this,&View]{ Note(FString::Printf(TEXT("pacing  %-24s %4.0f frames a second, %d slow, longest %.0f ms, graphics card %.1f ms a frame"),View.Name,Samples/10.,Hitches-int32(LastGone),LastTime*1000,Sum/FMath::Max(Samples,1))); });
    }
}

// The dials say what the simulation holds, in each state the approved layouts show, and the body stays out of its own view.
void FReturnRoute::Readout()
{
    const auto Say=[this]{ const auto* R=D->Dials.Get(); Note(FString::Printf(TEXT("dials  %s L  draw %s L/min  fill %.3f  temperature %+.2f  wrist [%s]  visor [%s] [%s]   tank %.2f L  use %.2f L/min  body %.2f"),*R->Volume(),*R->Rate(),R->Share,R->Lean,*R->Fault(),*R->Air(),*R->Heat(),V()->Oxygen,V()->Use,V()->Body)); };
    struct FCase { const TCHAR* Name; float Litres, Body; const TCHAR* Volume; const TCHAR* Air; const TCHAR* Heat; const TCHAR* Fault; };
    static const FCase Cases[]={
        {TEXT("80-dials-184"),183.6f,37,TEXT("184"),TEXT(""),TEXT(""),TEXT("")},
        {TEXT("81-dials-100"),99.7f,37.6f,TEXT("100"),TEXT(""),TEXT(""),TEXT("")},
        {TEXT("82-dials-099-cold"),98.7f,34.6f,TEXT("099"),TEXT(""),TEXT("COLD"),TEXT("")},
        {TEXT("83-dials-024-low"),23.8f,33.2f,TEXT("024"),TEXT("LOW O\u2082"),TEXT("COLD"),TEXT("LOW RESERVE")},
        {TEXT("83-dials-050-low"),50,37,TEXT("050"),TEXT("LOW O\u2082"),TEXT(""),TEXT("LOW RESERVE")},
        {TEXT("84-dials-020-critical"),20,37,TEXT("020"),TEXT("CRITICAL"),TEXT(""),TEXT("CRITICAL")},
        {TEXT("84-dials-008-hot"),7.8f,39.9f,TEXT("008"),TEXT("CRITICAL"),TEXT("HEAT"),TEXT("CRITICAL")},
        {TEXT("85-dials-000"),0,37,TEXT("000"),TEXT("O\u2082 EMPTY"),TEXT(""),TEXT("O\u2082 EMPTY")}};
    for (int32 i=0;i<UE_ARRAY_COUNT(Cases);i++)
    {
        const FCase& C=Cases[i];
        Do([this,C]{ Float(FVector(1500,0,-500),180,0,C.Litres); V()->Body=C.Body; });
        Wait(.15f);
        Do([this,C,Say]
        {
            const auto* R=D->Dials.Get();
            Say();
            Check(R->Volume()==C.Volume && R->Air()==C.Air && R->Heat()==C.Heat && R->Fault()==C.Fault && FMath::Abs(R->Share-V()->Oxygen/V()->TankLitres)<.002,
                FString::Printf(TEXT("the dials read %s L%s%s"),C.Volume,*C.Air?TEXT(", tank warning"):TEXT(""),*C.Heat?TEXT(", temperature warning"):TEXT("")));
            Shot(C.Name);
        });
        Wait(.2f);
    }
    // Only the critical warning pulses, over 1.6 s between 62% and full, and not at all when less motion is asked for.
    struct FPulse { float Litres; int32 Comfort; bool bPulses; const TCHAR* Say; };
    static const FPulse Pulses[]={{15,0,true,TEXT("a critical tank")},{15,1,false,TEXT("a critical tank with reduced motion")},{40,0,false,TEXT("a low tank")},{0,0,false,TEXT("an empty tank")}};
    for (const FPulse& P:Pulses)
    {
        Do([this,P]{ Float(FVector(1500,0,-500),180,0,P.Litres); D->Comfort=P.Comfort; Peak=0; Sum=2; Flips=0; Sign=0; });
        Wait(.1f);
        Run(4.8f,[this](float)
        {
            const double Now=D->Dials->Pulse;
            Peak=FMath::Max(Peak,Now);
            Sum=FMath::Min(Sum,Now);
            if (Now<.7 && Sign==0) { Flips++; Sign=1; } else if (Now>.9) Sign=0;
        });
        Do([this,P]
        {
            D->Comfort=0;
            Check(P.bPulses ? Flips==3 && FMath::Abs(Sum-.62)<.005 && Peak>.995 : Sum==1 && Peak==1,FString::Printf(TEXT("%s: the warning runs between %.2f and %.2f, %d beats in 4.8 s"),P.Say,Sum,Peak,Flips));
        });
    }
    // In cabin air the same words report the tank alone: nothing is drawn and nobody suffocates.
    struct FDry { float Litres; const TCHAR* Word; const TCHAR* Name; };
    static const FDry Dries[]={{40,TEXT("LOW RESERVE"),TEXT("88-wrist-cabin-low")},{15,TEXT("CRITICAL"),TEXT("88-wrist-cabin-critical")},{0,TEXT("O\u2082 EMPTY"),TEXT("88-wrist-cabin-empty")}};
    for (const FDry& C:Dries)
    {
        Do([this,C]{ D->Trial=EReturnTrial::Standard; D->ResetTrial(); V()->Restore(C.Litres); LastOxygen=-1; Key(EKeys::Q,true); });
        Wait(1);
        Do([this,C]
        {
            Check(D->Dials->Fault()==C.Word && D->Dials->Rate()==TEXT("0.0") && V()->Breathless==0 && V()->Oxygen==C.Litres,FString::Printf(TEXT("in cabin air the wrist reads %s L, %s, draw %s"),*D->Dials->Volume(),*D->Dials->Fault(),*D->Dials->Rate()));
            Shot(C.Name);
        });
        Wait(.2f);
        Do([this]{ Key(EKeys::Q,false); });
        Wait(.3f);
    }
    // The raised wrist, at rest and then swimming: the draw on the glass is the rate that empties the tank.
    Do([this]{ Float(FVector(1500,0,-500),180,0,23.9f); Key(EKeys::Q,true); });
    Wait(.8f);
    Do([this]{ Check(D->Dials->Rate()==FString::Printf(TEXT("%.1f"),V()->RestLitresPerMinute),FString::Printf(TEXT("at rest the wrist shows a draw of %s L/min"),*D->Dials->Rate())); Shot(TEXT("86-wrist-low")); });
    Wait(.2f);
    Do([this]{ Float(FVector(4500,0,-500),180,0,150); Key(EKeys::W,true); Key(EKeys::LeftShift,true); });
    Wait(3);
    Do([this]{ Entry=V()->Oxygen; Clock=D->Time; Sum=0; Samples=0; });
    Run(6,[this](float){ Sum+=FCString::Atod(*D->Dials->Rate()); Samples++; });
    Do([this]
    {
        const double Spent=(Entry-V()->Oxygen)/(D->Time-Clock)*60, Shown=Sum/FMath::Max(Samples,1);
        Check(FMath::Abs(Spent-Shown)<.5 && Shown>V()->RestLitresPerMinute+5,FString::Printf(TEXT("accelerated, the wrist shows %.1f L/min and the tank loses %.1f"),Shown,Spent));
        Shot(TEXT("87-wrist-accelerated"));
    });
    Wait(.2f);
    // Through the hatch with the wrist up. Draw stops with the visor and the volume holds, then both resume outside.
    Do([this]{ Key(EKeys::W,false); Key(EKeys::LeftShift,false); D->Trial=EReturnTrial::Standard; D->ResetTrial(); V()->Restore(60); LastOxygen=-1; });
    Wait(.5f);
    Do([this,Say]
    {
        Say();
        Entry=V()->Oxygen;
        Check(D->Dials->Rate()==TEXT("0.0") && D->Dials->Volume()==TEXT("060") && D->Dials->Fault().IsEmpty(),TEXT("in the cabin the wrist shows no draw, and leaves the filter to the pod"));
        Shot(TEXT("88-wrist-cabin"));
    });
    Wait(.3f);
    Do([this]{ D->Cross(1); });
    Until(TEXT("dive with the wrist up"),6,[this]{ return D->Place==EReturnPlace::Water; });
    Wait(.6f);
    Do([this,Say]{ Say(); Check(V()->Use>0 && FCString::Atod(*D->Dials->Rate())>0 && V()->Oxygen<Entry && D->Dials->Fault().IsEmpty(),TEXT("outside again the draw resumes")); D->Cross(-1); });
    Until(TEXT("return with the wrist up"),6,[this]{ return D->Place==EReturnPlace::Cabin && D->Seal<=0; });
    Wait(.2f);
    Do([this,Say]{ Say(); Entry=V()->Oxygen; Check(D->Dials->Rate()==TEXT("0.0"),TEXT("the draw stops again in cabin air")); Key(EKeys::Q,false); });

    // Looking down at the suit, as steeply as the neck allows.
    Do([this]{ Necks=0; D->ResetTrial(); Put(FVector(-200,0,P01::StandHalf),0,0); });
    Wait(.4f);
    static const TCHAR* Lamp[]={TEXT("90-down-40"),TEXT("91-down-60"),TEXT("92-down-87")};
    static const TCHAR* Free[]={TEXT("93-down-40-free"),TEXT("94-down-60-free"),TEXT("95-down-87-free")};
    static const double Pitches[]={-40,-60,-87};
    for (int32 k=0;k<2;k++)
    {
        for (int32 i=0;i<3;i++)
        {
            Do([this,i]{ D->Aim.Pitch=Pitches[i]; });
            Wait(.4f);
            Do([this,k,i]{ Note(FString::Printf(TEXT("down  pitch %.0f, the body stands back %.0f cm"),D->Aim.Pitch,D->BodyBack)); Shot((k?Free:Lamp)[i]); });
            Wait(.2f);
        }
        if (!k) { Do([this]{ Tap(EKeys::H); }); Wait(.8f); }
    }
    Do([this]{ Key(EKeys::LeftControl,true); });
    Wait(.8f);
    Do([this]{ Shot(TEXT("96-down-87-crouched")); });
    Wait(.2f);
    Do([this]{ Key(EKeys::LeftControl,false); Key(EKeys::Q,true); Put(FVector(-250,0,P01::StandHalf),0,-70); Key(EKeys::W,true); });
    Wait(.7f);
    Do([this]{ Shot(TEXT("97-down-70-walking-wrist")); });
    Wait(.1f);
    Do([this]{ Key(EKeys::Q,false); Key(EKeys::W,false); D->Aim.Pitch=0; });
    Run(1.2f,[this](float){ Face(D->Aim.Yaw+90,-87+60*FMath::Abs(FMath::Sin(Since*6))); });
    Do([this]{ Check(Necks==0,TEXT("looking down from any pose shows the front of the suit and never the neck")); });
}

void FReturnRoute::Pane()
{
    // The window in the deck must read as glass: from on top of it, walking by, and from the water underneath.
    struct FLook { const TCHAR* Name; const TCHAR* Dark; FVector At; double Yaw, Pitch; };
    static const FLook Dry[]={
        {TEXT("100-pane-standing"),TEXT("100-pane-standing-dark"),FVector(-160,25,0),-90,-48},
        {TEXT("101-pane-from-aft"),TEXT("101-pane-from-aft-dark"),FVector(-300,0,0),-28,-38},
        {TEXT("102-pane-steep"),TEXT("102-pane-steep-dark"),FVector(-165,-45,0),-90,-80}};
    static const FLook Wet[]={
        {TEXT("104-pane-below"),TEXT("104-pane-below-dark"),FVector(-230,-10,-200),-48,62},
        {TEXT("105-pane-below-far"),TEXT("105-pane-below-far-dark"),FVector(-420,-330,-330),48,36}};
    Do([this]
    {
        D->Trial=EReturnTrial::Standard;
        D->ResetTrial();
        FHitResult Hit;
        FCollisionQueryParams Query;
        Query.AddIgnoredActor(D);
        int32 Soft=0;
        for (double X:{-120.,-160.,-205.}) for (double Y:{-115.,-85.,-55.})
            if (!D->GetWorld()->LineTraceSingleByChannel(Hit,FVector(X,Y,12),FVector(X,Y,-40),ECC_Pawn,Query) || FMath::Abs(Hit.Location.Z)>1) Soft++;
        Check(Soft==0,TEXT("the floor window carries weight at deck height"));
    });
    for (const FLook& L:Dry)
    {
        Do([this,L]{ Put(L.At+FVector(0,0,P01::StandHalf),L.Yaw,L.Pitch); });
        Wait(1);
        Pair(L.Name,L.Dark);
    }
    Do([this]{ Put(FVector(-330,0,P01::StandHalf),-8,-24); Key(EKeys::W,true); });
    Wait(.8f);
    Do([this]{ Shot(TEXT("103-pane-walking")); Key(EKeys::W,false); });
    Wait(.3f);
    for (const FLook& L:Wet)
    {
        Do([this,L]{ Float(L.At-FVector(0,0,P01::SwimEye),L.Yaw,L.Pitch,V()->TankLitres); });
        Wait(1);
        Pair(L.Name,L.Dark);
    }
    Do([this]{ D->ResetTrial(); });
    Wait(.3f);
}

// The water itself, from the places the earlier pictures were taken at, so that before and after can be laid side by side.
void FReturnRoute::Depths()
{
    struct FSpot { const TCHAR* Name; const TCHAR* Dark; FVector Eye; double Yaw, Pitch; bool bWrist; };
    static const FSpot Spots[]={
        {TEXT("05-below"),nullptr,FVector(0,0,-256),0,-61,false},
        {TEXT("06-open-water"),TEXT("06-open-water-lamp-off"),FVector(2777,0,-492),0,0,false},
        {TEXT("07-shelf-lip"),TEXT("07-shelf-lip-lamp-off"),FVector(702,0,-492),0,-32,false},
        {TEXT("09-wrist-water"),TEXT("09-wrist-water-lamp-off"),FVector(2000,0,-492),179,0,true},
        {TEXT("10-approach"),nullptr,FVector(1500,0,-498),180,0,false},
        {TEXT("13-along-ice"),TEXT("13-along-ice-lamp-off"),FVector(600,0,-242),0,12,false},
        {TEXT("105-pane-below-far"),TEXT("105-pane-below-far-dark"),FVector(-420,-330,-330),48,36,false}};
    for (const FSpot& S:Spots)
    {
        Do([this,S]{ Float(S.Eye-FVector(0,0,P01::SwimEye),S.Yaw,S.Pitch,V()->TankLitres); Key(EKeys::Q,S.bWrist); });
        Wait(1.4f);
        if (S.Dark) Pair(S.Name,S.Dark);
        else { Do([this,S]{ Shot(S.Name); }); Wait(.3f); }
    }
    Do([this]{ Key(EKeys::Q,false); Put(FVector(2000,0,-250),0,0); Key(EKeys::W,true); });
    Wait(2);
    Do([this]{ Shot(TEXT("44-cruise")); Key(EKeys::Q,true); });
    Wait(2.6f);
    Do([this]{ Shot(TEXT("45-wrist-cruise")); });
    Wait(.3f);
    Do([this]{ Key(EKeys::Q,false); Key(EKeys::W,false); Put(FVector(5700,-60,-170),180,0); D->Inspect=-1; Before=D->Inspected; bShot=false; Key(EKeys::W,true); });
    Until(TEXT("swim up to the mineral"),15,[this]{ FaceAt(D->Stone->Bounds.Origin); return D->bMineral; });
    Do([this]{ Key(EKeys::W,false); });
    Run(1.5f,[this](float){ FaceAt(D->Stone->Bounds.Origin); });
    Do([this]{ Shot(TEXT("46-mineral-prompt")); });
    Wait(.3f);
    Do([this]{ Tap(EKeys::E); });
    Until(TEXT("inspect"),3,[this]{ if (!bShot && D->Inspect>=.4f) { bShot=true; Shot(TEXT("47-mineral-inspect")); } return D->Inspected>Before && D->Inspect<0; });

    // What can be said about the look in numbers. Lamp off in open water: black with a trace of blue-green, no darker and no lighter.
    Do([this]{ Float(FVector(2777,0,-500),0,0,V()->TankLitres); Tap(EKeys::F); });
    Wait(1);
    Look();
    Do([this]
    {
        const auto P=Part(.3,.15,.9,.6);
        const FColor M=Mean(P).ToFColor(true);
        const FColor Most=FLinearColor(float(Share(P,.999)),0,0).ToFColor(true);
        Check(M.R<=2 && M.G<=7 && M.B<=10 && M.B>0 && Most.R<=12,FString::Printf(TEXT("with the lamp off the water is %d %d %d of 255, brightest %d"),M.R,M.G,M.B,Most.R));
        Tap(EKeys::F);
    });
    Wait(.8f);
    Look();
    Do([this]
    {
        const double Beam=Share(Part(.46,.42,.56,.56),.5), Aside=Share(Part(.72,.42,.82,.56),.5), Edge=Share(Part(.06,.2,.16,.5),.5), Hot=Share(Part(.4,.3,.62,.72),.99);
        Check(Beam>Aside*2.5 && Aside>Edge && Hot<.5,FString::Printf(TEXT("the beam is %.1f times as bright as the water beside it, that water %.1f times as bright as the far edge, and the beam at its brightest %.2f of white"),Beam/Aside,Aside/FMath::Max(Edge,1e-5),Hot));
    });
    // The recovery lamps, between flashes, with the lamp shining at them and without: seen from 25 m, and from 35 m on not at all (Step 4).
    for (int32 Far:{25,40,60,105}) for (bool bLamp:{true,false})
    {
        Do([this,Far]{ Float(FVector(Far*100,0,-250-P01::SwimEye),180,0,V()->TankLitres); });
        Until(TEXT("look home"),4,[this]{ return FaceAt(FVector(90,0,-82)); });
        if (!bLamp) Do([this]{ Tap(EKeys::F); });
        Wait(.8f);
        Until(TEXT("between two flashes"),5,[this]{ const double T=D->Sound->SinceBeacon; return T>.3 && T<1.2; });
        Look();
        Do([this,Far,bLamp]
        {
            double Best=0;
            FLinearColor Lit(0,0,0);
            for (const FLinearColor& C:Part(.47,.46,.53,.54)) if (C.R-C.B>Best) { Best=C.R-C.B; Lit=C; }
            const FLinearColor Around=Mean(Part(.42,.4,.46,.6));
            const FColor A=Lit.ToFColor(true), B=Around.ToFColor(true);
            Check(Far<35 ? A.R>=B.R+60 && A.R>A.G && A.G>A.B : Best<.0005,FString::Printf(TEXT("from %d m with the lamp %s a recovery lamp shows %d %d %d against water of %d %d %d"),Far,bLamp?TEXT("on"):TEXT("off"),A.R,A.G,A.B,B.R,B.G,B.B));
            if (Far==105) Shot(bLamp?TEXT("38-home-from-105-m"):TEXT("38-home-from-105-m-dark"));
        });
        Wait(.3f);
        if (!bLamp) Do([this]{ Tap(EKeys::F); });
        Wait(.3f);
    }
    // The same ceiling from near and far, each seen through the water and then with the water taken away. Near ice keeps its
    // detail and far ice loses it.
    for (int32 Deep:{170,1500})
    {
        Do([this,Deep]{ Float(FVector(1550,150,-Deep),0,87,V()->TankLitres); });
        Wait(1.2f);
        Do([this,Deep]{ Shot(Deep<1000?TEXT("39-ceiling-near"):TEXT("39-ceiling-far")); });
        Wait(.2f);
        // Bright light is squeezed together on its way to the screen, more so without the water, which would pass for lost detail.
        // So near ice is measured under a weaker lamp, as dark on the screen as the far ice.
        const auto Dim=[this](float Times){ D->BeamWet*=Times; D->Visor->ShaftPower*=Times; D->Visor->ArmHaze*=Times; };   // and the light in the water with it
        if (Deep<1000) Do([Dim]{ Dim(.12f); });
        Wait(.3f);
        for (bool bWet:{true,false})
        {
            Look();
            Do([this,Deep,bWet]
            {
                double Step=0, Sum=0;
                for (int32 Y=TakenSize.Y*40/100;Y<TakenSize.Y*54/100;Y++) for (int32 X=TakenSize.X*46/100;X<TakenSize.X*54/100;X++)
                {
                    const double Here=Bright(FLinearColor(Taken[Y*TakenSize.X+X])), Next=Bright(FLinearColor(Taken[Y*TakenSize.X+X+3]));
                    Step+=FMath::Abs(Here-Next);
                    Sum+=Here;
                }
                const double Fine=Step/FMath::Max(Sum,1e-6);
                D->TestMurk=bWet?0.f:-1.f;
                Note(FString::Printf(TEXT("water  %s %d cm: detail %.4f, brightness %.3f"),bWet?TEXT("through"):TEXT("without"),Deep,Fine,Sum/FMath::Max((TakenSize.Y*14/100)*(TakenSize.X*8/100),1)));
                if (bWet) { Half=Fine; return; }
                const double Kept=Half/FMath::Max(Fine,1e-6);
                if (Deep<1000) { Clock=Kept; return; }
                // Near ice has only a lower limit: it must stay crisp. More than all of the detail is no fault, it means that the
                // picture without the water was the brighter one and lost some of its own to the screen.
                Check(Clock>.85 && Kept<Clock*.7 && Kept>.05,FString::Printf(TEXT("the water leaves %.0f%% of the detail in ice 3 m away and %.0f%% at 16 m"),Clock*100,Kept*100));
            });
            Wait(.6f);
        }
        if (Deep<1000) Do([Dim]{ Dim(1/.12f); });
    }
    // The screen on the wrist, lamp on and off.
    for (bool bLamp:{true,false})
    {
        Do([this,bLamp]{ if (bLamp) Float(FVector(2000,0,-500),0,0,V()->TankLitres); else Tap(EKeys::F); Key(EKeys::Q,true); });
        Wait(1);
        Look();
        Do([this,bLamp]
        {
            FBox2D G=D->Glass(FVector2D(TakenSize));
            G.Min/=FVector2D(TakenSize); G.Max/=FVector2D(TakenSize);
            const auto P=Part(G.Min.X+.01,G.Min.Y+.02,G.Max.X-.01,G.Min.Y+(G.Max.Y-G.Min.Y)*.5);
            const double Text=Share(P,.97), Ground=Share(P,.4);
            Check((Text+.05)/(Ground+.05)>=4.5,FString::Printf(TEXT("lamp %s, the wrist reads at a contrast of %.1f to 1"),bLamp?TEXT("on"):TEXT("off"),(Text+.05)/(Ground+.05)));
        });
        Wait(.2f);
    }
    Do([this]{ Tap(EKeys::F); Key(EKeys::Q,false); });
    Wait(.6f);
    // The arms are tinted in the water and not in the cabin.
    Look();
    Do([this]{ Check(D->Murk==1,TEXT("the water is fully closed in while swimming")); Entry=Mean(Part(.66,.62,.78,.92)).R; Sum=Mean(Part(.66,.62,.78,.92)).B; D->TestMurk=0; });
    Wait(.5f);
    Look();
    Do([this]
    {
        const FLinearColor Dry=Mean(Part(.66,.62,.78,.92));
        D->TestMurk=-1;
        Check(Entry/Sum<Dry.R/Dry.B*.85,FString::Printf(TEXT("the water turns the lamp in hand from %.2f red to blue into %.2f"),Dry.R/Dry.B,Entry/Sum));
    });
    Do([this]{ D->ResetTrial(); });
    Wait(1);
    Do([this]{ Check(D->Murk==0 && Cloudy==0,FString::Printf(TEXT("no water is left before the eye in the cabin (%d frames)"),Cloudy)); Shot(TEXT("01-cabin-standing")); });
    Wait(.3f);
}

// The hatch as a sequence. Every event is timed against the delivered table, then the crossing is turned back at each stage of it.
void FReturnRoute::Impact()
{
    const auto Begin=[this]
    {
        for (int32 i=0;i<3;i++) BlowsAtStart[i]=D->Blows[i];
        LandedAtStart=D->Landings;
        BuzzAtStart=PC->Buzzes;
        When.Reset();
        Wrong=Lurch=SagMost=Stray=0;
        Afloat=0;
        Foretold=-1;
        Clock=D->Time;
        bShot=false;
    };
    const auto Felt=[this](int32 i){ return D->Blows[i]-BlowsAtStart[i]; };
    const auto Time=[this](const TCHAR* Name){ const double* T=When.Find(Name); return T?*T:-1.; };
    const auto Near=[this,Time](const TCHAR* Name,double Want,double Slack)
    {
        Check(FMath::Abs(Time(Name)-Want)<=Slack,FString::Printf(TEXT("%s at %.3f s, %.2f in the table"),Name,Time(Name),Want));
    };
    const auto Ready=[this](int32 Way)
    {
        Do([this,Way]{ D->Trial=EReturnTrial::Standard; if (Way>0) { D->ResetTrial(); Put(FVector(-96,0,P01::StandHalf),0,-40); } else Float(FVector(0,0,-222.5-P01::SwimEye),0,60,V()->TankLitres); Calm=3; });
        Wait(.5f);
        Until(TEXT("aim at the hatch"),4,[this]{ return FaceAt(HatchPoint()) && D->bTarget; });
    };
    // Straight through, with each comfort setting on the way up.
    static const struct { const TCHAR* Name; double At; } Down[]={{TEXT("110-dive-brace"),.8},{TEXT("111-dive-boots"),.95},{TEXT("112-dive-end"),1.5}},
        Up[]={{TEXT("113-rise-pull"),.65},{TEXT("114-rise-landing"),1.37},{TEXT("115-rise-upright"),1.5}};
    for (int32 k=0;k<3;k++)
    {
        Ready(1);
        Do([this,Begin]{ Tap(EKeys::E); Begin(); });
        Until(TEXT("dive"),5,[this,k]{ if (!bShot && D->Time-Clock>=Down[k].At) { bShot=true; Shot(Down[k].Name); } return D->Time-Clock>2; });
        if (!k) Do([this,Near,Felt]
        {
            Near(TEXT("visor shut"),.3,.03); Near(TEXT("boots in"),.88,.03); Near(TEXT("glass in"),1.17,.03);
            Check(Felt(0)==1 && Felt(1)==1 && Felt(2)==0 && PC->Buzzes-BuzzAtStart==2,FString::Printf(TEXT("a dive is felt at the boots %d, at the glass %d and on a deck %d times, with %d rumbles"),Felt(0),Felt(1),Felt(2),PC->Buzzes-BuzzAtStart));
            Check(When.Contains(TEXT("in the water")) && D->DiveBeat>1.77f,FString::Printf(TEXT("free in the water after %.2f s, the dive clip unwound to %.2f s"),When.FindRef(TEXT("in the water")),D->DiveBeat));
        });
        Ready(-1);
        Do([this,Begin,k]{ D->Comfort=k; Tap(EKeys::E); Begin(); });
        Until(TEXT("rise"),6,[this,k]{ if (!bShot && D->Time-Clock>=Up[k].At) { bShot=true; Shot(Up[k].Name); } if (D->Time-Clock>.8 && !k) Face(0,-60); return D->Time-Clock>2.6; });
        Do([this,k,Near,Felt]
        {
            if (!k)
            {
                Near(TEXT("glass out"),.47,.04); Near(TEXT("boots out"),.72,.04); Near(TEXT("on the deck"),1.3,.03); Near(TEXT("knees deepest"),1.37,.03); Near(TEXT("visor lifts"),1.57,.03); Near(TEXT("visor open"),2.02,.04);
                Check(Felt(0)==0 && Felt(1)==1 && Felt(2)==1 && D->Landings-LandedAtStart==1 && PC->Buzzes-BuzzAtStart==2,FString::Printf(TEXT("a return is felt at the glass %d times and on the deck %d, with %d rumbles"),Felt(1),Felt(2),PC->Buzzes-BuzzAtStart));
                Check(Wrong<.02 && Foretold>=0,FString::Printf(TEXT("the glass left the water within %.0f ms of the moment foretold .2 s earlier"),Wrong*1000));
            }
            const double Want[]={12,4.8,0};
            Check(FMath::Abs(SagMost-Want[k])<1,FString::Printf(TEXT("comfort %d: the eye sinks %.1f cm with the knees"),k,SagMost));
            Check(Stray<2,FString::Printf(TEXT("comfort %d: the boots stay within %.1f cm of the deck after landing"),k,Stray));
            D->Comfort=0;
        });
    }
    // With rumble switched off there is none, and everything else goes on.
    Ready(1);
    Do([this,Begin]{ PC->bForceFeedbackEnabled=false; Tap(EKeys::E); Begin(); });
    Wait(2);
    Do([this,Felt]{ Check(Felt(0)==1 && Felt(1)==1 && PC->Buzzes==BuzzAtStart,TEXT("with rumble switched off the controller stays still")); PC->bForceFeedbackEnabled=true; });

    // Turned back at each stage. Boots, glass and deck count what a body at that place would meet.
    struct FTurn { int32 Way; float At; int32 Boots, Glass, Deck; const TCHAR* Say; };
    static const FTurn Backs[]={
        {1,.45f,0,0,0,TEXT("dive, at the edge")},{1,.8f,0,0,1,TEXT("dive, before the boots")},{1,1.02f,1,0,1,TEXT("dive, between boots and glass")},{1,1.3f,1,2,1,TEXT("dive, after the glass")},
        {-1,.3f,0,0,0,TEXT("return, before the glass")},{-1,.6f,0,2,0,TEXT("return, between glass and boots")},{-1,.95f,1,2,0,TEXT("return, after the boots")},{-1,1.22f,1,2,0,TEXT("return, just before landing")}};
    for (const FTurn& T:Backs)
    {
        Ready(T.Way);
        Do([this,Begin]{ Tap(EKeys::E); Begin(); Sign=0; });
        Until(TEXT("turn back"),6,[this,T]
        {
            if (!Sign && D->Time-Clock>=T.At) { Sign=1; Tap(EKeys::E); Entry=D->Time; }
            return Sign && D->Time-Entry>.3 && D->Place!=EReturnPlace::Hatch && D->Time-Clock>3;
        });
        Do([this,T,Felt]
        {
            Check(D->Place==(T.Way>0?EReturnPlace::Cabin:EReturnPlace::Water) && Felt(0)==T.Boots && Felt(1)==T.Glass && Felt(2)==T.Deck && D->Landings-LandedAtStart==T.Deck,
                FString::Printf(TEXT("turned back on a %s: boots %d, glass %d, deck %d"),T.Say,Felt(0),Felt(1),Felt(2)));
            Check(Lurch<1400,FString::Printf(TEXT("and no joint jumps: %.0f cm/s at most"),Lurch));
        });
    }
    // Away again while the visor is still opening, and again and again around the surface.
    Ready(-1);
    Do([this,Begin]{ Tap(EKeys::E); Begin(); Sign=0; });
    Until(TEXT("dive again as the visor opens"),8,[this]
    {
        if (D->EyeAt().Z>P01::Deck+60 && D->Place!=EReturnPlace::Water) FaceAt(HatchPoint());
        if (!Sign && D->Place==EReturnPlace::Cabin && D->Seal<.6f && D->bTarget && CanTap()) { Sign=1; Tap(EKeys::E); }
        return Sign && D->Place==EReturnPlace::Water && D->Time-Clock>4;
    });
    Do([this,Felt]{ Check(Felt(0)==1 && Felt(1)==2 && Felt(2)==1 && Lurch<1400,FString::Printf(TEXT("a dive out of the opening visor: boots %d, glass %d, deck %d, no joint faster than %.0f cm/s"),Felt(0),Felt(1),Felt(2),Lurch)); });

    // Walking off the moment the boots are down takes the body along, knees and all.
    Ready(-1);
    Do([this,Begin]{ Tap(EKeys::E); Begin(); });
    Until(TEXT("land walking"),6,[this]{ if (D->EyeAt().Z>P01::Deck+60 && D->Place!=EReturnPlace::Water) { Face(180,-10); if (D->Time-Clock>1.1) Key(EKeys::W,true); } return D->Time-Clock>2.6; });
    Do([this,Felt]{ Key(EKeys::W,false); Check(Felt(2)==1 && D->Seal<=0 && D->Through<=0 && Lurch<1400,FString::Printf(TEXT("walking off a landing: deck %d, the visor opens, no joint faster than %.0f cm/s"),Felt(2),Lurch)); });
    Wait(.4f);

    // The same moments from outside.
    Do([this]
    {
        PC->GetHUD()->bShowHUD=false;
        Outside=D->GetWorld()->SpawnActor<ACameraActor>();
        Outside->GetCameraComponent()->SetFieldOfView(75);
        Outside->GetCameraComponent()->bConstrainAspectRatio=false;
        const FVector From(-30,-108,95);
        Outside->SetActorLocationAndRotation(From,(FVector(-88,0,60)-From).Rotation());
        auto* Lamp=NewObject<UPointLightComponent>(Outside.Get());
        Lamp->SetupAttachment(Outside->GetRootComponent());
        Lamp->SetIntensityUnits(ELightUnits::Candelas);
        Lamp->SetIntensity(3);
        Lamp->SetAttenuationRadius(500);
        Lamp->SetCastShadows(false);
        Lamp->RegisterComponent();
        PC->SetViewTarget(Outside.Get());
    });
    static const struct { int32 Way; double At; const TCHAR* Name; } Seen[]={{1,.6,TEXT("116-outside-brace")},{-1,1.0,TEXT("117-outside-rise")},{-1,1.31,TEXT("118-outside-contact")},{-1,1.38,TEXT("119-outside-knees")},{-1,1.6,TEXT("120-outside-upright")}};
    for (const auto& W:Seen)
    {
        Do([this,&W,Begin]{ D->Trial=EReturnTrial::Standard; if (W.Way>0) { D->ResetTrial(); Put(FVector(-96,0,P01::StandHalf),0,0); } else Float(FVector(0,0,-222.5-P01::SwimEye),0,0,V()->TankLitres); Calm=3; });
        Wait(.4f);
        Do([this,&W,Begin]{ D->Cross(W.Way); Begin(); });
        Until(TEXT("pass the outside camera"),5,[this,&W]{ if (!bShot && D->Time-Clock>=W.At) { bShot=true; Shot(W.Name); } return D->Time-Clock>2.3; });
    }
    Do([this]{ PC->SetViewTarget(D); PC->GetHUD()->bShowHUD=true; D->ResetTrial(); });
    Wait(.3f);
}

// Light, trace and sound begin in the same frame, in every state the game can be in. Run on every frame of a stretch.
void FReturnRoute::Beat()
{
    const float Now=D->Sound->SinceBeacon;
    if (Now<BeatWas)
    {
        Beats++;
        bool bLamps=D->bFlash && D->Recovery.Num()==2;
        for (const auto& L:D->Recovery) bLamps&=L->Intensity==D->FlashPower*D->HomeSeen;
        if (!bLamps || D->Cues->Peak<.95f) Late++;
        if (D->Sound->Pulse.IsValid() && D->Sound->Pulse!=PulseWas) Heard++;
        PulseWas=D->Sound->Pulse;
        if (BeatAt>0) Uneven=FMath::Max(Uneven,FMath::Abs(D->Time-Now-BeatAt-D->Sound->BeaconEvery));
        BeatAt=D->Time-Now;
    }
    else if (D->bFlash && Now>D->FlashTime+Dt) Late++;
    BeatWas=Now;
    const EReturnOffer Says=D->Cues->Offer;
    const bool bFits=D->Place==EReturnPlace::Water ? Says!=EReturnOffer::Exit : D->Place==EReturnPlace::Cabin && D->Seal<=0 && Says!=EReturnOffer::Enter;
    if (Says!=EReturnOffer::None && (!bFits || D->Ended>=0 || D->Inspect>=0)) Stale++;
}

double FReturnRoute::Contrast(double X0,double Y0,double X1,double Y1,double Lit) const
{
    const TArray<FLinearColor> In=Part(X0/1280,Y0/720,X1/1280,Y1/720);
    return (Share(In,1-Lit)+.05)/(Share(In,.5)+.05);
}

// The words of the prompt as they are, and again over a scene faded to black, which is the most the approved bleed between the letters allows.
// The floor of 4 is fixed: the approved pictures measured 4.38 to 4.54, and no bright scene can come near the figure for black.
void FReturnRoute::Legible(const TCHAR* Say,double X0,double X1)
{
    Look();
    Do([this,X0,X1]{ Half=Contrast(X0,397,X1,412,.08); PC->PlayerCameraManager->SetManualCameraFade(1,FLinearColor::Black,false); });
    Wait(.1f);
    Look();
    Do([this,Say,X0,X1]
    {
        PC->PlayerCameraManager->StopCameraFade();
        const double Best=Contrast(X0,397,X1,412,.08);
        const double Around=Mean(Part(X0/1280,424/720.,X1/1280,434/720.)).G;
        Check(Around<.01 && Half>=4,FString::Printf(TEXT("%s: contrast %.2f, over pure black %.2f"),Say,Half,Best));
    });
    Wait(.1f);
}

void FReturnRoute::Step3()
{
    const FVector Far(2000,0,-500);
    // The call, through standing still, a full turn, and both crossings at the moment it sounds.
    Do([this,Far]{ Float(Far,180,0,V()->TankLitres); });
    Wait(.5f);
    const auto Fresh=[this]{ BeatWas=D->Sound->SinceBeacon; Beats=Late=Heard=0; BeatAt=Uneven=0; PulseWas=D->Sound->Pulse; };
    const auto Steady=[this](const TCHAR* When,int32 Least){ Check(Beats>=Least && Late==0 && Uneven<.02,FString::Printf(TEXT("%s: %d calls, lamps and trace peaked in the same frame but for %d, off the 4.4 s beat by %.0f ms at most, %d of them heard"),When,Beats,Late,Uneven*1000,Heard)); };
    Do(Fresh);
    Run(13.5f,[this](float){ Beat(); });
    Do([Steady]{ Steady(TEXT("at rest"),3); });
    Do(Fresh);
    Run(9,[this](float){ Mouse.X+=80*Dt; Beat(); });
    Do([Steady]{ Steady(TEXT("turning"),2); });
    Do([this,Fresh]{ Float(FVector(0,0,-300),0,87,V()->TankLitres); });
    Wait(.3f);
    Do(Fresh);
    for (int32 i=0;i<2;i++)
    {
        Until(TEXT("cross as the pod calls"),8,[this]{ Beat(); FaceAt(HatchPoint()); if (D->bTarget && D->Seal!=0.5f && D->Sound->SinceBeacon>4 && CanTap()) { Tap(EKeys::E); return true; } return false; });
        Until(TEXT("finish the crossing"),6,[this,i]{ Beat(); return D->Place==(i?EReturnPlace::Water:EReturnPlace::Cabin); });
        Run(1,[this](float){ Beat(); });
    }
    Do([Steady]{ Steady(TEXT("through both crossings"),2); });

    // Four bearings. Where the pod is above or below makes no difference.
    static const struct { const TCHAR* Name; double Yaw; float Middle; } Ways[]=
        {{TEXT("110-trace-ahead"),180,160},{TEXT("111-trace-left"),-90,82},{TEXT("112-trace-right"),90,238},{TEXT("113-trace-behind"),0,316}};
    for (const auto& W:Ways)
    {
        Do([this,W,Far]{ Float(Far,W.Yaw,0,V()->TankLitres); });
        Wait(.4f);
        Onset();
        Do([this,W]
        {
            const float Off=FMath::Abs(D->Cues->Middle-W.Middle), Apart=FMath::Min(Off,FMath::Abs(Off-312));
            Check(Apart<.5f,FString::Printf(TEXT("%s: the pulse stands at %.1f of 320"),W.Name,D->Cues->Middle));
            Shot(W.Name);
        });
        Wait(.3f);
    }
    Do([this]{ Entry=D->Cues->Middle; D->Aim.Pitch=60; });
    Wait(.1f);
    Do([this]{ const double Off=FMath::Abs(D->Cues->Middle-Entry); Check(FMath::Min(Off,312-Off)<.5,TEXT("looking up does not move the pulse")); });
    // Across straight behind, either way round, the picture is the same.
    for (int32 i=0;i<2;i++)
    {
        Do([this,i,Far]{ Float(Far,i?.02:-.02,0,V()->TankLitres); D->Sound->SinceBeacon=4; });
        Wait(.1f);
        Onset();
        Look();
        Do([this,i]
        {
            if (!i) { Earlier=Taken; return; }
            double Most=0;
            const double K=TakenSize.Y/720.;
            for (int32 Y=int32(5*K);Y<int32(52*K);Y++) for (int32 X=int32(480*K);X<int32(800*K);X++)
                Most=FMath::Max(Most,FMath::Abs(Bright(FLinearColor(Taken[Y*TakenSize.X+X]))-Bright(FLinearColor(Earlier[Y*TakenSize.X+X]))));
            const double Left=Mean(Part(483/1280.,10/720.,510/1280.,50/720.)).G, Right=Mean(Part(770/1280.,10/720.,797/1280.,50/720.)).G, Other=Mean(Part(570/1280.,10/720.,597/1280.,50/720.)).G;
            Check(FMath::Min(Left,Right)>Other*3 && FMath::Max(Left,Right)<FMath::Min(Left,Right)*1.3,FString::Printf(TEXT("straight behind, both ends carry the pulse: %.3f and %.3f, elsewhere %.3f"),Left,Right,Other));
            Check(Most<.25,FString::Printf(TEXT("crossing straight behind changes no point of the trace by more than %.2f"),Most));
        });
    }
    // Slowly around through it, in what is drawn: no step larger than the turn asks for.
    Do([this,Far]{ Float(Far,-40,0,V()->TankLitres); Entry=-1; Sum=0; });
    Run(2,[this](float)
    {
        Mouse.X+=40*Dt;
        if (Entry>=0) { const double Off=FMath::Abs(D->Cues->Middle-Entry); Sum=FMath::Max(Sum,FMath::Min(Off,312-Off)/FMath::Max(Dt,.001f)); }
        Entry=D->Cues->Middle;
    });
    Do([this]{ Check(Sum<40*156/180.*2.5,FString::Printf(TEXT("turning through straight behind moves the pulse by %.0f units a second at most"),Sum)); });

    // The mineral: brackets and words, the device in use, then nothing the moment aim, reach or the hand is gone.
    const auto Offers=[this](EReturnOffer Want,const TCHAR* Say){ Check(D->Cues->Offer==Want,FString::Printf(TEXT("%s: the aim %s"),Say,Want==EReturnOffer::None?TEXT("offers nothing"):Want==EReturnOffer::Enter?TEXT("offers ENTER POD"):Want==EReturnOffer::Exit?TEXT("offers EXIT POD"):TEXT("offers INSPECT"))); };
    Do([this]{ Float(FVector(5700,-60,-170),180,0,V()->TankLitres); D->Inspect=-1; Stale=0; Key(EKeys::W,true); });
    Until(TEXT("swim up to the mineral"),15,[this]{ Beat(); FaceAt(D->Stone->Bounds.Origin); return D->bMineral; });
    Do([this]{ Key(EKeys::W,false); });
    Run(1.5f,[this](float){ Beat(); FaceAt(D->Stone->Bounds.Origin); });
    Do([this,Offers]{ Offers(EReturnOffer::Inspect,TEXT("aimed at the mineral")); Check(!D->Cues->bPadShown,TEXT("the keyboard's key is shown")); Shot(TEXT("114-mineral")); });
    Wait(.2f);
    Legible(TEXT("INSPECT over the lit mineral"),624,691);
    Do([this]{ Stick(EKeys::Gamepad_RightX,.5f); });
    Wait(.05f);
    Do([this]{ Stick(EKeys::Gamepad_RightX,0); });
    Run(.4f,[this](float T){ if (T>.05f) D->Aim=(D->Stone->Bounds.Origin-D->EyeAt()).Rotation(); });   // by hand: the mouse would change the device back
    Do([this,Offers]{ Offers(EReturnOffer::Inspect,TEXT("with the controller")); Check(D->Cues->bPadShown,TEXT("the controller's button is shown")); Shot(TEXT("115-mineral-pad")); });
    Wait(.2f);
    Run(.2f,[this](float){ FaceAt(D->Stone->Bounds.Origin); Mouse.X+=.02; });
    Do([this]{ Check(D->Cues->Offer==EReturnOffer::Inspect && !D->Cues->bPadShown,TEXT("a touch of the mouse brings the key back")); Before=D->Inspected; Tap(EKeys::E); });
    Wait(.2f);
    Do([this,Offers]{ Check(D->Inspect>=0,TEXT("the inspection runs")); Offers(EReturnOffer::None,TEXT("during the inspection")); });
    Until(TEXT("inspect"),3,[this]{ Beat(); return D->Inspect<0; });
    Wait(.1f);
    Do([this,Offers]{ Check(D->Inspected==Before+1 && D->Stone->IsVisible() && D->Stone->IsRegistered(),TEXT("one inspection, and the mineral stays in place")); D->Aim.Yaw+=70; });
    Wait(.05f);
    Do([this,Offers]{ Offers(EReturnOffer::None,TEXT("aim turned away from the mineral")); Put(FVector(5700,-60,-170),0,0); D->Aim=(D->Stone->Bounds.Origin-D->EyeAt()).Rotation(); });
    Wait(.05f);
    Do([Offers]{ Offers(EReturnOffer::None,TEXT("the mineral out of reach")); });
    // The trace before lit ice, close by.
    Do([this]{ D->Aim.Pitch=15; D->Sound->SinceBeacon=4; });
    Onset();
    Look();
    Do([this]{ const double X=480+D->Cues->Middle, C=Contrast(X-28,14,X+28,46,.1); Check(C>=3,FString::Printf(TEXT("the pulse over ice: contrast %.1f"),C)); Shot(TEXT("116-trace-ice")); });
    Wait(.2f);

    // The hatch from below.
    Do([this]{ Float(FVector(0,30,-290),0,80,V()->TankLitres); });
    Until(TEXT("aim up at the hatch"),3,[this]{ Beat(); return FaceAt(HatchPoint()); });
    Wait(.4f);
    Do([this,Offers]{ Offers(EReturnOffer::Enter,TEXT("aimed at the hatch")); Shot(TEXT("117-hatch-below")); });
    Wait(.2f);
    Legible(TEXT("ENTER POD under the hatch"),614,701);
    Do([this]
    {
        auto* Cube=D->GetWorld()->SpawnActor<AStaticMeshActor>((D->EyeAt()+HatchPoint())/2,FRotator::ZeroRotator);
        Cube->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
        Cube->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
        Cube->SetActorScale3D(FVector(1,1,.1));
        Block=Cube;
    });
    Wait(.1f);
    Do([this,Offers]{ Offers(EReturnOffer::None,TEXT("a solid block before the hatch")); if (Block.IsValid()) Block->Destroy(); });
    Wait(.1f);
    Do([this,Offers]{ Offers(EReturnOffer::Enter,TEXT("the block gone")); Put(FVector(0,30,-500),0,80); D->Aim=(HatchPoint()-D->EyeAt()).Rotation(); });
    Wait(.05f);
    Do([this,Offers]{ Offers(EReturnOffer::None,TEXT("the hatch out of reach")); Float(FVector(0,30,-290),0,80,V()->TankLitres); Stale=0; });
    Until(TEXT("aim up again"),3,[this]{ return FaceAt(HatchPoint()) && D->bTarget; });
    // In, back at once, and again later: nothing is left on the glass while the hatch has the diver.
    for (float At:{.1f,.45f,.75f})
    {
        Until(TEXT("take the hatch"),4,[this]{ Beat(); FaceAt(HatchPoint()); if (D->Place==EReturnPlace::Water && D->bTarget && CanTap()) { Tap(EKeys::E); return true; } return false; });
        Until(TEXT("turn back"),4,[this,At]{ Beat(); if (D->Place==EReturnPlace::Hatch && 1-D->Passage>At && CanTap()) { Tap(EKeys::E); return true; } return false; });
        Until(TEXT("be back in the water"),5,[this]{ Beat(); return D->Place==EReturnPlace::Water; });
        Run(.5f,[this](float){ Beat(); FaceAt(HatchPoint()); });
    }
    Do([this]{ V()->Body=31; });
    Run(1,[this](float){ Beat(); });
    Do([this,Offers]{ Check(D->Ended>=0,TEXT("a blackout")); Offers(EReturnOffer::None,TEXT("blacked out")); Check(Stale==0,FString::Printf(TEXT("a prompt left over in a crossing, an inspection or a blackout on %d frames"),Stale)); });

    // Black water, then the worst glass there is: full frost and a low tank.
    for (int32 i=0;i<2;i++)
    {
        Do([this,i,Far]{ Float(Far,180,0,i?14:V()->TankLitres); if (i) V()->Body=33; D->Sound->SinceBeacon=3.6f; });
        Wait(.5f);
        Onset();
        Look();
        Do([this,i]{ const double C=Contrast(612,14,668,46,.1); Check(C>=3,FString::Printf(TEXT("the pulse over %s: contrast %.1f"),i?TEXT("full frost"):TEXT("black water"),C)); });
        if (i) { Onset(); Do([this]{ Shot(TEXT("118-trace-frost-low")); }); Wait(.2f); }
    }
    Do([this]{ Float(FVector(0,30,-290),0,80,14); V()->Body=33; });
    Until(TEXT("aim up through frost"),3,[this]{ return FaceAt(HatchPoint()) && D->bTarget; });
    Wait(.3f);
    Legible(TEXT("ENTER POD through full frost"),614,701);
    Do([this]{ Shot(TEXT("119-hatch-frost-low")); });
    Wait(.2f);

    // The cabin. The prompt stands at the aim as in the water, and the screens show status only.
    const auto Stand=[this](const FVector2D& At,const UStaticMeshComponent* Panel,bool bPad)
    {
        Do([this,At]{ D->Trial=EReturnTrial::Standard; D->ResetTrial(); V()->Restore(60); LastOxygen=-1; Put(FVector(At.X,At.Y,P01::StandHalf),0,0); });
        Wait(.3f);
        if (bPad) { Do([this]{ Stick(EKeys::Gamepad_RightX,.5f); }); Wait(.05f); Do([this]{ Stick(EKeys::Gamepad_RightX,0); }); Wait(.1f); }
        else { Do([this]{ Mouse.X+=.5; }); Wait(.05f); }
        Do([this,Panel]{ D->Aim=(Panel->Bounds.Origin-D->EyeAt()).Rotation(); });
        Wait(.5f);
    };
    Stand(FVector2D(-150,50),D->ExitFace,false);
    Do([this,Offers]{ Check(D->bTarget && !D->Targeting() && !D->bFilter,TEXT("looking at the deck control itself takes it, outside the hatch")); Offers(EReturnOffer::Exit,TEXT("at the deck control")); Check(!D->Cues->bPadShown,TEXT("the keyboard's key is shown in the cabin")); Shot(TEXT("120-exit-focus")); });
    Wait(.2f);
    Legible(TEXT("EXIT POD over the deck control"),619,696);
    Do([this]{ D->Aim.Yaw+=90; });
    Wait(.1f);
    Do([this,Offers]{ Check(!D->bTarget && !D->bFilter,TEXT("looking away lets it go")); Offers(EReturnOffer::None,TEXT("looking away in the cabin")); Shot(TEXT("121-no-focus")); D->Aim=(D->ExitFace->Bounds.Origin-D->EyeAt()).Rotation(); });
    Wait(.2f);
    Do([this]{ Tap(EKeys::E); });
    Until(TEXT("leave from the deck control"),6,[this]{ Beat(); return D->Place==EReturnPlace::Water; });
    Do([this]{ D->ResetTrial(); Put(FVector(-120,0,P01::StandHalf),0,0); D->Aim=(HatchPoint()-D->EyeAt()).Rotation(); });
    Wait(.5f);
    Do([this,Offers]{ Check(D->bTarget,TEXT("aiming at the hatch still takes it")); Offers(EReturnOffer::Exit,TEXT("at the hatch in the cabin")); Shot(TEXT("122-hatch-cabin")); });
    Wait(.2f);
    Legible(TEXT("EXIT POD over the hatch"),619,696);
    Do([this]{ D->Swimmer->DisableMovement(); const FVector C=D->ExitFace->Bounds.Origin; Put(FVector(C.X-3,C.Y,C.Z+60-(P01::StandEye-P01::StandHalf)),0,-87); });
    Wait(.4f);
    Do([this]{ Check(D->bTarget,TEXT("the deck control keeps its focus from close above")); Shot(TEXT("131-exit-close")); });
    Wait(.2f);
    Stand(FVector2D(0,32),D->FilterFace,false);
    Do([this,Offers]{ Check(D->bFilter && !D->bTarget && !D->bConfirmed,TEXT("looking at the filter takes the filter alone")); Offers(EReturnOffer::Inspect,TEXT("at the filter")); Entry=V()->Oxygen; Shot(TEXT("123-filter-focus")); });
    Wait(.2f);
    Legible(TEXT("INSPECT over the filter screen"),624,691);
    Do([this]{ Tap(EKeys::E); });
    Wait(.4f);
    Do([this,Offers]{ Check(D->bConfirmed && D->Place==EReturnPlace::Cabin && V()->Oxygen==Entry && D->Inspect<0,TEXT("asking the filter confirms its fault and fills nothing")); Offers(EReturnOffer::None,TEXT("once the filter has answered")); Shot(TEXT("124-filter-confirmed")); });
    Wait(.2f);
    Do([this]{ D->Aim.Yaw+=90; });
    Wait(.1f);
    Do([this]{ Check(!D->bFilter && !D->bConfirmed,TEXT("the answer goes with the look")); });
    Stand(FVector2D(0,32),D->FilterFace,true);
    Do([this]{ Check(D->bFilter && PC->bGamepad && D->Cues->Offer==EReturnOffer::Inspect && D->Cues->bPadShown,TEXT("the filter with the controller offers its button")); Shot(TEXT("125-filter-pad")); });
    Wait(.2f);
    Do([this]{ Put(FVector(-200,32,P01::StandHalf),0,0); D->Aim=(D->FilterFace->Bounds.Origin-D->EyeAt()).Rotation(); });
    Wait(.2f);
    Do([this]{ Check(!D->bFilter,TEXT("the filter is out of reach from across the cabin")); });

    // The tank, spoken. Each step once, a skipped step never, nothing in cabin air, nothing again after the hatch.
    const auto Say=[this](const TCHAR* Want,const TCHAR* What){ const FString Got=Told(); Check(Got==Want,FString::Printf(TEXT("%s: spoken low, critical, depleted and the old cue %s"),What,*Got)); };
    const auto Tank=[this](float Share){ V()->Oxygen=V()->TankLitres*Share; LastOxygen=-1; };
    Do([this]{ Float(FVector(0,0,-320),0,0,V()->TankLitres); });
    Wait(.3f);
    Do([this,Tank]{ Listen(); Tank(.2502f); });
    Wait(1);
    Do([Say]{ Say(TEXT("1000"),TEXT("the tank at a quarter")); });
    Wait(1);
    Do([this,Tank]{ Tank(.0995f); });
    Wait(1.9f);
    Do([this,Say,Tank]{ Say(TEXT("0100"),TEXT("at a tenth")); Tank(.0001f); });
    Wait(1.3f);
    Do([this,Say]{ Say(TEXT("0010"),TEXT("empty")); Float(FVector(0,0,-320),0,0,V()->TankLitres); });
    Wait(.2f);
    Do([this,Tank]{ Listen(); Tank(.05f); });
    Wait(.2f);
    Do([this,Say,Tank]{ Say(TEXT("0100"),TEXT("from full straight past low")); PulseWas=D->Sound->Speech; Tank(0); });
    Wait(.15f);
    Do([this,Say]{ Say(TEXT("0010"),TEXT("empty while the last warning still speaks")); Check(!PulseWas.IsValid() || !PulseWas->IsPlaying() || PulseWas->GetPlayState()==EAudioComponentPlayState::FadingOut,TEXT("and cuts it short")); });
    Do([this,Tank]{ Float(FVector(0,0,-320),0,0,V()->TankLitres); });
    Wait(.2f);
    Do([this]{ D->Sound->SinceBeacon=3.6f; PulseWas=D->Sound->Pulse; Listen(); });
    Until(TEXT("wait for the beat"),3,[this]{ return D->Sound->SinceBeacon>D->Sound->BeaconEvery-.02f; });
    Do([this,Tank]{ Tank(.09f); });
    Wait(.1f);
    Do([this,Say]
    {
        Say(TEXT("0100"),TEXT("on the beat of a call"));
        const auto& P=D->Sound->Pulse;
        Check(P.IsValid() && P!=PulseWas && P->bAllowSpatialization && D->Sound->Speech.IsValid() && !D->Sound->Speech->bAllowSpatialization && D->Sound->SinceBeacon<.15f,TEXT("the call begins on its beat and in its place, the voice in the middle"));
    });
    Until(TEXT("enter on a critical tank"),20,[this]{ if (D->Place==EReturnPlace::Water && FaceAt(HatchPoint()) && D->bTarget && CanTap()) Tap(EKeys::E); return D->Place==EReturnPlace::Cabin && D->Seal<=0; });
    Until(TEXT("leave again"),8,[this]{ if (D->Place==EReturnPlace::Cabin && FaceAt(HatchPoint()) && D->bTarget && CanTap()) Tap(EKeys::E); return D->Place==EReturnPlace::Water; });
    Wait(1);
    Do([this,Say]{ Say(TEXT("0000"),TEXT("in and out on the same critical tank")); D->ResetTrial(); Listen(); });
    Wait(.5f);
    Do([this,Tank]{ Tank(0); });
    Wait(2);
    Do([this,Say]{ Say(TEXT("0000"),TEXT("an empty tank in cabin air")); D->Sound->bSpeak=false; Float(FVector(0,0,-320),0,0,V()->TankLitres); });
    Wait(.3f);
    Do([this,Tank]{ Listen(); Tank(.2f); });
    Wait(.3f);
    Do([this,Say]{ Say(TEXT("0001"),TEXT("with the voice switched off")); D->Sound->bSpeak=true; });

    // The wrist: its times, and changes of mind on the way. Lamp held and put away in the cabin, lamp lit and dark at rest in the water, then swimming.
    static const struct { const TCHAR* Name; bool bWet, bBare, bDark, bSwim; } Worn[]=
        {{TEXT("126-wrist-air"),false,false,false,false},{TEXT("126-wrist-air-bare"),false,true,false,false},{TEXT("127-wrist-water"),true,false,false,false},
         {TEXT("127-wrist-water-dark"),true,false,true,false},{TEXT("127-wrist-swimming"),true,false,false,true}};
    for (const auto& W:Worn)
    {
        Do([this,W,Far]
        {
            Key(EKeys::W,false);
            if (W.bWet) Float(Far,0,0,V()->TankLitres); else { D->Trial=EReturnTrial::Standard; D->ResetTrial(); Put(FVector(-200,0,P01::StandHalf),0,0); }
            if (D->Beam->IsVisible()==W.bDark) Tap(EKeys::F);
            if (W.bBare) Tap(EKeys::H);
            if (W.bSwim) Key(EKeys::W,true);
        });
        Wait(W.bSwim?2.f:1.f);
        const auto Follow=[this]
        {
            const FVector Hand=InView(TEXT("Hand_L"));
            if (Dt>0 && !Mark.IsZero()) Top=FMath::Max(Top,FVector::Dist(Hand,Mark)/Dt);
            if (Dt>0) Sum=FMath::Max(Sum,FMath::Abs(D->Raise-Entry)/Dt);
            Mark=Hand;
            Entry=D->Raise;
            T90=FMath::Min(T90,FVector::Dist(Hand,InView(TEXT("Hand_R"))));
        };
        Do([this]{ Clock=D->Time; Entry=Sum=Top=0; T90=1e6; Mark=FVector::ZeroVector; Key(EKeys::Q,true); });
        Until(TEXT("raise the wrist"),2,[this,Follow]{ Follow(); return D->Raise>=1; });
        Do([this,W]{ const double T=D->Time-Clock; Check(FMath::Abs(T-D->WristUp)<.04,FString::Printf(TEXT("%s: up after %.3f s"),W.Name,T)); });
        Run(.5f,[Follow](float){ Follow(); });
        Do([this,W]{ Shot(W.Name); });
        Wait(.2f);
        Do([this]{ Mark=FVector::ZeroVector; Clock=D->Time; Key(EKeys::Q,false); });
        Until(TEXT("lower the wrist"),2,[this,Follow]{ Follow(); return D->Raise<=0; });
        Do([this,W]{ const double T=D->Time-Clock; Check(FMath::Abs(T-D->WristDown)<.04,FString::Printf(TEXT("%s: down after %.3f s"),W.Name,T)); Half=Top; Top=0; Key(EKeys::Q,true); });
        Run(.2f,[Follow](float){ Follow(); });
        Do([this]{ Key(EKeys::Q,false); });
        Run(.1f,[Follow](float){ Follow(); });
        Do([this]{ Key(EKeys::Q,true); });
        Run(.15f,[Follow](float){ Follow(); });
        Do([this]{ Key(EKeys::Q,false); });
        Run(.6f,[Follow](float){ Follow(); });
        Do([this,W]
        {
            Check(D->Raise<=0 && Sum<1.1/D->WristDown && Top<Half*1.15,FString::Printf(TEXT("%s: turned back three times, the hand moves at %.0f cm/s at most, uninterrupted %.0f"),W.Name,Top,Half));
            Note(FString::Printf(TEXT("wrist  %s: the hands come within %.1f cm of each other"),W.Name,T90));
        });
    }
    Do([this]{ Key(EKeys::W,false); Float(FVector(0,30,-290),0,80,V()->TankLitres); Key(EKeys::Q,true); });
    Until(TEXT("aim up with the wrist raised"),3,[this]{ return FaceAt(HatchPoint()) && D->bTarget && D->Raise>=1; });
    Do([this]{ Entry=1; bShot=false; Tap(EKeys::E); });
    Until(TEXT("come in with it"),6,[this]
    {
        Entry=FMath::Min(Entry,double(D->Raise));
        if (!bShot && D->Place==EReturnPlace::Hatch && D->Passage<.5) { bShot=true; Shot(TEXT("133-wrist-crossing")); }
        return D->Place==EReturnPlace::Cabin && D->Seal<=0;
    });
    Do([this]{ Check(Entry>=1,TEXT("the wrist stays up through a whole crossing while held")); Key(EKeys::Q,false); });
    Wait(.5f);
    Do([this]{ Check(D->Raise<=0,TEXT("and comes down after it")); });

    // The glass, square on from both sides and from an angle, the plate on the hull, and what the glass costs against the old look.
    View(TEXT("128-glass-cabin"),FVector(-188,20,132),FVector(-188,130,132),FVector::ZeroVector,float(P01::Fov),false);
    static const struct { const TCHAR* Name; FVector Eye; } Outer[]={{TEXT("129-glass-water"),FVector(-188,380,132)},{TEXT("130-glass-water-side"),FVector(-365,307,132)},{TEXT("132-plate-close"),FVector(359,0,117)}};
    for (const auto& O:Outer)
    {
        Do([this,O]{ const FRotator R=((O.Eye.X>0?FVector(159,0,117):FVector(-188,130,132))-O.Eye).Rotation(); Float(O.Eye-FVector(0,0,P01::SwimEye),R.Yaw,R.Pitch,V()->TankLitres); });
        Wait(1);
        Do([this,O]{ Shot(O.Name); });
        Wait(.3f);
    }
    Do([this]{ D->ResetTrial(); Put(FVector(-330,0,P01::StandHalf),-8,-24); Key(EKeys::W,true); });
    Wait(.8f);
    Do([this]{ Key(EKeys::W,false); });
    for (int32 i=0;i<3;i++)
    {
        Do([this,i]
        {
            for (TObjectIterator<UStaticMeshComponent> It;It;++It)
            {
                if (It->GetWorld()!=D->GetWorld() || !It->GetStaticMesh() || It->GetStaticMesh()->GetName()!=TEXT("Pod_Glass")) continue;
                const TArray<FName> Slots=It->GetMaterialSlotNames();
                if (!i) { Panes.Reset(); for (int32 k=0;k<Slots.Num();k++) Panes.Add(It->GetMaterial(k)); }
                auto* Old=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/P01/Art/MI_port_glass.MI_port_glass"));
                int32 Changed=0;
                for (int32 k=0;k<Slots.Num();k++) if (Slots[k].ToString().StartsWith(TEXT("window_glass_"))) { It->SetMaterial(k,i==1?Old:Panes[k].Get()); Changed++; }
                if (i==1) Check(Old && Changed==4,FString::Printf(TEXT("the old look is on %d panes for comparison"),Changed));
            }
        });
        Wait(2);
        Do([this]{ Samples=0; Sum=0; });
        Run(4,[this](float){ Samples++; Sum+=FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()); });
        Do([this,i]{ static const TCHAR* Say[]={TEXT("as they are"),TEXT("with the old look"),TEXT("as they are, again")}; Note(FString::Printf(TEXT("panes  %s: graphics card %.2f ms a frame, %.0f frames a second"),Say[i],Sum/FMath::Max(Samples,1),Samples/4.)); });
    }
    Do([this]{ D->ResetTrial(); });
    Wait(.3f);
}

int32 FReturnRoute::Level(double X0,double Y0,double X1,double Y1,double Rank) const
{
    TArray<int32> All;
    for (const FLinearColor& C:Part(X0,Y0,X1,Y1)) { const FColor B=C.ToFColor(true); All.Add(FMath::Max3(B.R,B.G,B.B)); }
    All.Sort();
    return All.Num() ? All[FMath::Clamp(int32(Rank*All.Num()),0,All.Num()-1)] : 0;
}

void FReturnRoute::Arrows()
{
    // The thermometer. The water is set around the diver, so the same body can be caught falling and recovering in one place.
    const auto Bathe=[this](float Degrees,float Body,bool bWrist){ Float(FVector(1500,0,-500),180,0,V()->TankLitres); V()->BaseWater=Degrees; V()->Body=Body; Key(EKeys::Q,bWrist); };
    Do([this]{ Float(FVector(1500,0,-500),180,0,V()->TankLitres); Half=V()->BaseWater; D->Comfort=1; });   // a calm view keeps the arrows lit, so they can be measured
    struct FState { const TCHAR* Say; const TCHAR* Visor; const TCHAR* Wrist; float Water, Body; int32 Trend, Speed; float Cap; };
    static const FState States[]={
        {TEXT("cooling at 34"),TEXT("140-cooling"),TEXT("141-cooling-wrist"),-18,34,-1,2,72.71f},
        {TEXT("recovering at 34"),TEXT("142-recovering"),TEXT("143-recovering-wrist"),16,34,1,2,72.71f},
        {TEXT("neutral and steady"),TEXT("144-neutral"),TEXT("145-neutral-wrist"),6,37,0,0,45},
        {TEXT("overheating at 39.9"),TEXT("146-hot"),TEXT("147-hot-wrist"),60,39.9f,1,3,14.12f},
        {TEXT("cooling down from 39.9"),TEXT("148-hot-recovering"),nullptr,-18,39.9f,-1,3,14.12f},
        {TEXT("the coldest, through full frost"),TEXT("149-frost"),TEXT("150-frost-wrist"),-18,32.3f,-1,1,79.76f}};
    for (const FState& C:States)
        for (int32 w=0;w<(C.Wrist?2:1);w++)
        {
            Do([Bathe,C,w]{ Bathe(C.Water,C.Body,w>0); });
            Wait(8);
            for (int32 k=5;k>0;k--) { Do([this,C,k]{ V()->Body+=(C.Body-V()->Body)/k; }); Wait(.02f); }   // in steps, so it does not pass for a restart
            Wait(.05f);
            Do([this,C,w]
            {
                Check(D->Dials->Trend==C.Trend && D->Dials->Speed==C.Speed && FMath::Abs(D->Dials->Cap()-C.Cap)<.4,FString::Printf(TEXT("%s, %s: the column ends at %.1f, %d arrows %s"),C.Say,w?TEXT("wrist up"):TEXT("visor"),D->Dials->Cap(),D->Dials->Speed,D->Dials->Trend>0?TEXT("up"):D->Dials->Trend<0?TEXT("down"):TEXT("hidden")));
                Shot(w?C.Wrist:C.Visor);
            });
            Wait(.2f);
            if (w) continue;
            // The bright column against the dark inside of its tube, below the cap, and the arrow against its own surroundings.
            Look();
            Do([this,C]
            {
                const double X=193, Y=584;
                const auto At=[&](double X0,double Y0,double X1,double Y1,double Rank){ return Level((X+X0)/1280,(Y+Y0)/720,(X+X1)/1280,(Y+Y1)/720,Rank); };
                const int32 Full=At(48,C.Cap+3,52,86,.6), Glass=C.Cap>30 ? At(48,16,52,C.Cap-9,.5) : 0, Arrow=At(18,44,36,56,.97), Beside=At(1,44,10,56,.5);
                Check(Full>=Glass+90 && (C.Trend ? Arrow>=Beside+90 : Arrow<=Beside+40),FString::Printf(TEXT("%s on the visor: column %d over empty tube %d, arrow's place %d over %d beside it"),C.Say,Full,Glass,Arrow,Beside));
            });
        }
    // The five readings the artwork names, and the arrow's place from one end of the scale to the other.
    struct FMark { float Body, Cap; };
    static const FMark Marks[]={{32.02f,81},{35.5f,66.5f},{37,45},{38.8f,23.5f},{40.45f,9}};
    for (int32 Way:{1,-1})
    {
        Do([this]{ Peak=-1; Sum=0; });
        for (const FMark& M:Marks)
        {
            Do([Bathe,M,Way]{ Bathe(Way>0?60:-30,M.Body+(Way>0?-.0f:.0f),false); });
            Wait(.05f);
            Do([this,M]{ Check(FMath::Abs(D->Dials->Cap()-M.Cap)<.7,FString::Printf(TEXT("a body at %.2f ends the column at %.1f, %.1f asked for"),M.Body,D->Dials->Cap(),M.Cap)); V()->Body=FMath::Clamp(M.Body,33.f,39.8f); });
            Wait(1.6f);
            Look();
            Do([this,Way]
            {
                double X=0, Y=0, All=0;
                for (int32 j=0;j<40;j++) for (int32 i=0;i<26;i++)
                {
                    const double B=FMath::Max(0.,Bright(Mean(Part((193+14+i)/1280.,(584+30+j)/720.,(194+14+i)/1280.,(585+30+j)/720.)))-.08);
                    X+=B*(14.5+i); Y+=B*(30.5+j); All+=B;
                }
                X/=FMath::Max(All,.001); Y/=FMath::Max(All,.001);
                if (Peak<0) { Peak=X; Entry=Y; }
                Sum=FMath::Max(Sum,FMath::Max(FMath::Abs(X-Peak),FMath::Abs(Y-Entry)));
                if (D->Dials->Trend!=Way) Sum=99;
            });
        }
        Do([this,Way]{ Check(Sum<.6 && FMath::Abs(Peak-27)<1 && FMath::Abs(Entry-50)<2.5,FString::Printf(TEXT("pointing %s from cold to hot, the middle of the arrows stays at %.1f, %.1f within %.2f px"),Way>0?TEXT("up"):TEXT("down"),Peak,Entry,Sum)); });
    }
    // Nothing points while nothing lasts: settled in the cabin, settled in the water, and swimming in short bursts about a settled warmth.
    const auto Count=[this](float){ if (D->Dials->Trend!=Sign) { Flips++; Sign=D->Dials->Trend; } };
    const auto Begin=[this]{ Flips=0; Sign=D->Dials->Trend; };
    Do([this,Begin]{ V()->BaseWater=float(Half); Key(EKeys::Q,false); D->ResetTrial(); });
    Wait(.1f);
    Do(Begin);
    Run(6,Count);
    Do([this]{ Check(Flips==0 && D->Dials->Trend==0,FString::Printf(TEXT("a fresh start in the cabin shows no arrow, %d changes"),Flips)); });
    Do([Bathe,this]{ Bathe(float(Half),V()->TargetFor(float(Half),0),false); });
    Wait(.2f);
    Do(Begin);
    Run(5,Count);
    Do([this]{ Check(Flips==0 && D->Dials->Trend==0,FString::Printf(TEXT("settled in the water shows no arrow, %d changes"),Flips)); });
    Do([Bathe,this]{ Bathe(float(Half),V()->TargetFor(float(Half),.35f),false); Put(FVector(1500,0,-500),0,0); });
    Wait(.2f);
    Do(Begin);
    Run(16,[this,Count](float T){ const bool bKick=FMath::Fmod(T,2.f)<1; if (bKick!=bShot) { bShot=bKick; Key(EKeys::W,bKick); } Count(T); });
    Do([this]{ Key(EKeys::W,false); bShot=false; Check(Flips<=2,FString::Printf(TEXT("16 s of short bursts change the arrow %d times"),Flips)); });
    // Coming in cold: the wrist turns from falling to recovering in breathable air, with no visor there to ask.
    Do([this]{ D->ResetTrial(); Put(FVector(-200,0,P01::StandHalf),0,0); V()->Body=34; LastOxygen=-1; Key(EKeys::Q,true); });
    Wait(2.5f);
    Do([this]{ Check(D->Place==EReturnPlace::Cabin && D->Seal<=0 && D->Dials->Trend==1,TEXT("in the cabin a cold diver's wrist points up")); Shot(TEXT("151-air-wrist")); });
    Wait(.3f);
    Do([this]{ Key(EKeys::Q,false); D->Comfort=0; });
    // How fast. Body and water are set so that the rate is known: .01, .022 and .045 degrees a second, both ways.
    struct FRate { float Gap; int32 Speed; float Rest; };
    static const FRate Rates[]={{1.2f,1,2.47f},{2.64f,2,1.47f},{5.4f,3,.57f}};
    for (int32 Way:{1,-1}) for (const FRate& R:Rates)
    {
        Do([Bathe,R,Way]{ Bathe(Way>0?26+4*R.Gap:6-4*R.Gap,37,false); });
        Wait(8);
        Until(TEXT("a round begins"),4,[this]{ return D->Dials->Run<.02f; });
        Do([this]{ Flips=0; Sign=D->Dials->Speed; Samples=0; LastGone=Sum=0; for (double& A:Lead) A=-1; });
        // One round of the running light, watched on every frame: each arrow in turn from the tail to the tip, then a rest.
        Run(8,[this](float T)
        {
            const UReturnDials& G=*D->Dials;
            if (G.Speed!=Sign) { Flips++; Sign=G.Speed; }
            bool bRest=true;
            for (int32 i=0;i<G.Speed;i++)
            {
                bRest&=G.Shine(i)<.31f;
                if (G.Shine(i)>=1 && T-Lead[i]>.5) { if (i && T-Lead[i-1]>.35) Flips+=100; Lead[i]=T; if (i==G.Speed-1) Samples++; }
            }
            Sum=bRest ? Sum+Dt : 0;
            LastGone=FMath::Max(LastGone,Sum);
        });
        Do([this,R,Way]
        {
            Check(D->Dials->Speed==R.Speed && D->Dials->Trend==Way && Flips==0 && Samples>=3 && FMath::Abs(LastGone-R.Rest)<.12,
                FString::Printf(TEXT("%s at %.1f degrees a minute: %d arrows, %d runs from tail to tip in 8 s, %.2f s of rest between, %d faults"),Way>0?TEXT("warming"):TEXT("cooling"),R.Gap/2,D->Dials->Speed,Samples,LastGone,Flips));
        });
        Until(TEXT("a new round"),4,[this]{ return D->Dials->Run<.02f; });
        for (int32 k=0;k<8;k++) { Do([this,R,Way,k]{ Shot(*FString::Printf(TEXT("run-%s%d-%d"),Way>0?TEXT("up"):TEXT("down"),R.Speed,k)); }); Wait(.1f); }
    }
    // A rate that wavers about a mark must not make an arrow come and go.
    Do([Bathe,this]{ Bathe(6-4*2.f,37,false); Flips=0; });
    Wait(8);
    Do([this]{ Sign=D->Dials->Speed; Flips=0; });
    Run(10,[this](float T){ V()->BaseWater=6-4*(2+.12f*FMath::Sin(T*2)); if (D->Dials->Speed!=Sign) { Flips++; Sign=D->Dials->Speed; } });
    Do([this]{ Check(Flips<=1,FString::Printf(TEXT("10 s of a rate wavering about one degree a minute change the number of arrows %d times"),Flips)); V()->BaseWater=float(Half); });
}

void FReturnRoute::Step4()
{
    Arrows();
    // The lamps, in a held flash, with the flashlight off. Distances are from the eye to the middle of the two.
    Do([this]{ Float(FVector(2000,0,-500),180,0,V()->TankLitres); Entry=D->FlashTime; D->FlashTime=1.2f; if (D->Beam->IsVisible()) Tap(EKeys::F); });
    Wait(.5f);
    struct FRange { double Metres, Side, Down, Least, Most; const TCHAR* Name; };   // Side and Down: cm off the line of the route, and below the lamps
    static const FRange Ranges[]={{6,0,200,1,1,TEXT("160-lamps-06")},{12,0,400,.999,1,TEXT("161-lamps-12")},{18,0,400,.7,.9,TEXT("162-lamps-18")},{24,0,400,.35,.6,TEXT("163-lamps-24")},{30,0,400,.05,.2,TEXT("164-lamps-30")},
        {33,0,400,0,.05,TEXT("165-lamps-33")},{35,0,400,0,0,TEXT("166-lamps-35")},{54,0,400,0,0,TEXT("167-lamps-54")},{36,950,60,0,0,TEXT("168-high-port")},{36,-950,60,0,0,TEXT("169-high-starboard")},{36,0,1500,0,0,TEXT("170-deep")},{36,700,1000,0,0,TEXT("173-deep-side")},{54,0,1900,0,0,TEXT("174-deep-far")},{23,0,1500,.5,.6,TEXT("175-deep-23")}};
    for (const FRange& R:Ranges)
    {
        Do([this,R]
        {
            const FVector Lamps(86,0,-82);
            const double Out=FMath::Sqrt(FMath::Square(R.Metres*100+(R.Metres==35?2:0))-R.Down*R.Down-R.Side*R.Side);
            const FVector Eye=Lamps+FVector(Out,R.Side,-R.Down);
            Put(Eye-FVector(0,0,P01::SwimEye),0,0);
            D->Aim=(Lamps-Eye).Rotation();
            V()->Restore(V()->TankLitres); LastOxygen=-1;
        });
        Wait(.8f);
        Onset();
        Wait(.1f);
        Do([this,R]{ D->Aim=(FVector(86,0,-82)-D->EyeAt()).Rotation(); Check(D->bFlash && FMath::Abs(D->HomeFar/100-R.Metres)<.3 && D->HomeSeen>=R.Least && D->HomeSeen<=R.Most && D->Recovery[0]->Intensity==D->FlashPower*D->HomeSeen && D->Recovery[1]->Intensity==D->Recovery[0]->Intensity,FString::Printf(TEXT("%.1f m away, %.0f cm aside, the flash has %.2f of its light"),D->HomeFar/100,R.Side,D->HomeSeen)); Shot(R.Name); });
        Wait(.2f);
        Look();
        Do([this,R]
        {
            // Around the aim, where the pod lies. Rank 1 is the single brightest pixel.
            const int32 Best=Level(.38,.34,.6,.6,1), Most=Level(.38,.34,.6,.6,.999), Usual=Level(.38,.34,.6,.6,.5);
            Note(FString::Printf(TEXT("lamps  %.1f m  %.0f cm aside, %.0f below: brightest %d, 99.9%% below %d, half below %d of 255"),D->HomeFar/100,R.Side,R.Down,Best,Most,Usual));
            if (R.Metres>=35) Check(Best<=Usual+6,FString::Printf(TEXT("nothing of the pod shows from %.0f m, %.0f cm aside, %.0f below: brightest pixel %d over %d"),R.Metres,R.Side,R.Down,Best,Usual));
        });
    }
    Do([this]{ D->FlashTime=float(Entry); Tap(EKeys::F); });
    Wait(.3f);

    // Home from the mineral, turned away at first, steering by the trace alone and only while a pulse stands on it.
    for (int32 Trip=0;Trip<2;Trip++)
    {
        Do([this,Trip]
        {
            Float(FVector(5300,-60,-500),20,0,V()->TankLitres);
            FApp::SetVolumeMultiplier(Trip?0.f:1.f);
            BeatWas=D->Sound->SinceBeacon; Beats=Late=Heard=0; BeatAt=Uneven=0; PulseWas=D->Sound->Pulse;
            Peak=0; Clock=D->Time; TFrost=-1; Half=20; bShot=false;
        });
        Wait(.1f);
        Do([this]{ Sum=0; Foretold=D->HomeSeen; });
        Until(Trip?TEXT("swim home by the trace, muted"):TEXT("swim home by the trace"),70,[this,Trip](){
            Beat();
            if (D->Cues->Peak>.3f) Half=D->Aim.Yaw+(D->Cues->Middle-160)/156*180;
            const bool bAhead=FMath::Abs(FRotator::NormalizeAxis(Half-D->Aim.Yaw))<25 && Beats>0;
            Face(Half,0);
            if (bAhead!=bShot) { bShot=bAhead; Key(EKeys::W,bAhead); }
            // Switching sound off and on again part of the way must not touch the beat either.
            if (!Trip) FApp::SetVolumeMultiplier(D->Time-Clock>9 && D->Time-Clock<14 ? 0.f : 1.f);
            Sum=FMath::Max(Sum,FMath::Abs(D->HomeSeen-Foretold)/FMath::Max(Dt,.001f));
            Foretold=D->HomeSeen;
            if (TFrost<0 && D->HomeSeen>.02f) TFrost=D->HomeFar/100;
            return D->HomeFar<900;
        });
        Do([this,Trip]
        {
            Key(EKeys::W,false);
            FApp::SetVolumeMultiplier(1);
            Check(D->HomeFar<900 && TFrost>30 && TFrost<35,FString::Printf(TEXT("home from 52 m in %.0f s by the trace alone%s. The lamps came back at %.1f m"),D->Time-Clock,Trip?TEXT(", muted"):TEXT(", muted between 9 and 14 s"),TFrost));
            Check(Sum<.35,FString::Printf(TEXT("they rise by %.2f of their light a second at most"),Sum));
            Check(Beats>=4 && Late==0 && Uneven<.02,FString::Printf(TEXT("%d calls on the way, lamps and trace in the same frame but for %d, off the 4.4 s beat by %.0f ms, %d pulses sounded"),Beats,Late,Uneven*1000,Heard));
            Shot(Trip?TEXT("172-home-muted"):TEXT("171-home"));
        });
        Wait(.3f);
    }
}

void FReturnRoute::Watch()
{
    if (!bStarted)
    {
        bStarted=true;
        for (int32 i=0;i<3;i++) JointWas[i]=FVector::ZeroVector;
        PlaceWas=D->Place;
    }
    const double At=D->Time-Clock;
    const auto Mark1=[this,At](const TCHAR* Name){ if (!When.Contains(Name)) When.Add(Name,At); };
    const bool bIn=D->Place==EReturnPlace::Hatch, bReset=D->Resets!=LastResets;
    const FVector Boots=(D->Body->Where(TEXT("Boot_L"))+D->Body->Where(TEXT("Boot_R")))/2-FVector(0,0,D->Sole);
    // Landings counted by what the feet did, to compare with what the game announced.
    if (bReset) bBelowDeck=false;
    if (bIn && Boots.Z<P01::Deck-20) bBelowDeck=true;
    if (PlaceWas==EReturnPlace::Hatch && D->Place==EReturnPlace::Cabin && !bReset)
    {
        if (bBelowDeck) Falls++;
        Mark1(TEXT("on the deck"));
    }
    if (D->Place==EReturnPlace::Cabin) bBelowDeck=false;
    if (D->Place==EReturnPlace::Water) { bBelowDeck=true; Mark1(TEXT("in the water")); }
    if (bIn && D->Heading>0)
    {
        if (D->Seal>=1) Mark1(TEXT("visor shut"));
        if (D->bBoots) Mark1(TEXT("boots in"));
        if (D->EyeAt().Z<P01::Water) Mark1(TEXT("glass in"));
    }
    if (bIn && D->Heading<0)
    {
        if (D->EyeAt().Z>=P01::Water) Mark1(TEXT("glass out"));
        if (!D->bBoots) Mark1(TEXT("boots out"));
    }
    if (D->Place==EReturnPlace::Cabin && D->Through>0)
    {
        if (D->Seal<1) Mark1(TEXT("visor lifts"));
        if (D->Seal<=0) Mark1(TEXT("visor open"));
        if (D->Sag>SagMost) { SagMost=D->Sag; When.Add(TEXT("knees deepest"),At); }
        if (D->GetVelocity().Size2D()<5 && !D->bIsCrouched && D->bFell) Stray=FMath::Max(Stray,FMath::Abs(Boots.Z-(D->GetActorLocation().Z-P01::StandHalf)));   // the capsule itself floats 2 cm up
    }
    // The promise made .2 s before the glass breaks the surface.
    const float Breach=D->Emerge();
    if (Breach>0 && Breach<=.2f && Foretold<0) Foretold=D->Time+Breach;
    if (Foretold>0 && bIn && D->Heading<0 && D->EyeAt().Z>=P01::Water && !When.Contains(TEXT("promise"))) { Wrong=FMath::Abs(D->Time-Foretold); Mark1(TEXT("promise")); }
    // The body never jumps: the pace of three joints as the diver sees them.
    const TCHAR* Joints[]={TEXT("Boot_L"),TEXT("Hand_L"),TEXT("Harness")};
    for (int32 i=0;i<3;i++)
    {
        const FVector Now=FRotator(0,D->Aim.Yaw,0).UnrotateVector(D->Body->Where(Joints[i])-D->EyeAt());
        if (!Calm && !bReset && !JointWas[i].IsZero() && (bIn || D->Through>0)) Lurch=FMath::Max(Lurch,FVector::Dist(Now,JointWas[i])/FMath::Clamp(Dt,.004f,.1f));
        JointWas[i]=Now;
    }
    if (Calm>0) Calm--;
    LurchMost=FMath::Max(LurchMost,Lurch);
    // The plates sink once, by what was delivered, and only rise when they have met.
    for (const auto& L:D->Leaf)
    {
        DeepestLeaf=FMath::Max(DeepestLeaf,float(-L->GetRelativeLocation().Z));
        if (FMath::Abs(L->GetRelativeLocation().Y)>.05 && L->GetRelativeLocation().Z>-1.35) this->Lifted++;
    }
    // A reach for the mineral keeps the wrist off the temperature dial (193 548 to 296 686 at 720p).
    if (D->Inspect>=0)
    {
        const FBox2D G=D->Glass(FVector2D(1280,720)).ExpandBy(FVector2D(20,20));
        if (G.bIsValid && G.Intersect(FBox2D(FVector2D(193,548),FVector2D(296,686)))) Covered++;
    }
    PlaceWas=D->Place;
}

void FReturnRoute::Tick(float InDt)
{
    Dt=InDt;
    Watch();
    const float Wall=float(FApp::GetDeltaTime());   // real seconds, whatever clock the trial is running on
    if (GFrameCounter>600 && Wall>.05f)
    {
        Hitches++;
        if (GFrameCounter<=ShotFrame+6) ShotHitches++;
        else if (GFrameCounter<=D->FlashFrame+2) FlashHitches++;
        else
        {
            Worst=FMath::Max(Worst,Wall);
            if (Hitches-ShotHitches-FlashHitches<=120)
                UE_LOG(LogTemp,Display,TEXT("P01 slow  %.0f ms at step %d, %s, x %.0f z %.0f, pitch %.0f yaw %.0f. Last frame: game %.1f, render %.1f, RHI %.1f, GPU %.1f ms"),Wall*1000,Step,
                    D->Place==EReturnPlace::Cabin?TEXT("cabin"):D->Place==EReturnPlace::Water?TEXT("water"):TEXT("hatch"),D->GetActorLocation().X,D->GetActorLocation().Z,D->Aim.Pitch,D->Aim.Yaw,
                    FPlatformTime::ToMilliseconds(GGameThreadTime),FPlatformTime::ToMilliseconds(GRenderThreadTime),FPlatformTime::ToMilliseconds(GRHIThreadTime),FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
        }
    }
    for (const FKey& K:Release) Key(K,false);
    Release.Reset();
    Mouse=FVector2D::ZeroVector;
    if ((D->EyeAt().Z<P01::Water || D->Place==EReturnPlace::Water) && !D->Sealed()) Breaches++;
    // The plates must be fully apart whenever a body passes between them.
    if (D->Place==EReturnPlace::Hatch && FMath::Abs(D->EyeAt().Z-P01::Deck)<30 && D->Open<(D->Track.Num()-1)/60.f-1e-4f) Pinched++;
    // The lamp hand keeps still while the helmet panes move, is out again before they open, and tucks only once they are shut.
    const bool bPanes=D->Seal>0 && D->Seal<1;
    const FVector Hand=InView(TEXT("Hand_R"));
    // The order the director asked for. Down: visor, drop, splash. Up: splash, footing, visor.
    if (D->Place==EReturnPlace::Hatch && D->Heading>0 && D->Seal<1 && D->Passage>PassageWas) Rushed++;
    PassageWas=D->Passage;
    if (D->Seal>0 && D->Seal<1 && (D->Visor->Running() || (D->Place==EReturnPlace::Cabin && D->Settled<D->SettleTime && !bPanesWere))) Hasty++;
    const bool bUnderNow=D->EyeAt().Z<P01::Water;
    if (D->Place==EReturnPlace::Hatch && bUnderNow!=bUnderWas && D->Resets==LastResets) { Surfaces++; if (D->Visor->Running() && D->Visor->Down()==bUnderNow && D->Visor->Since()<.12f) Splashes++; }
    bUnderWas=bUnderNow;
    if (bPanes && !bPanesWere)
    {
        Grip=Hand;
        Moves++;
        if (D->Place==EReturnPlace::Cabin && !D->bAway && D->Through>0 && D->RiseBeat<1.54f) Short++;
    }
    if (bPanes) Drift=FMath::Max(Drift,FVector::Dist(Hand,Grip));
    bPanesWere=bPanes;
    // The same seat in what is actually drawn, through every blend between clips.
    if (Seated.IsZero()) Seated=D->Body->Socket(D->Body->Sample(TEXT("Lamp_Grip"),0));
    Loose=FMath::Max(Loose,FVector::Dist(D->Body->Socket(),Seated));
    // The visor itself: shut before any water, and its travel belongs to the seal alone.
    const double Ajar=D->Body->Ajar();
    Widest=FMath::Max(Widest,Ajar);
    if (D->Place==EReturnPlace::Water && Ajar>.5) Gaping++;
    // Nobody sees down into their own neck, at any angle, on deck, in the hatch or in the water.
    const double Wide=FMath::Tan(FMath::DegreesToRadians(D->Eye->FieldOfView/2));
    if (PC->GetViewTarget()==D && D->Body->Necked(D->Eye->GetComponentTransform(),Wide,Wide*9/16) && Necks++%60==0)
        Note(FString::Printf(TEXT("neck in view at step %d, %s, pitch %.0f, passage %.2f, speed %.0f"),Step,D->Place==EReturnPlace::Cabin?TEXT("cabin"):D->Place==EReturnPlace::Water?TEXT("water"):TEXT("hatch"),D->Aim.Pitch,D->Passage,D->GetVelocity().Size()));
    // Two sets of arms, one for each kind of viewer. The wearer must never see both, and nobody else the view arms.
    const AActor* Viewer=PC->GetViewTarget();
    const bool bOwn=Viewer==D;
    (bOwn?Own:Others)++;
    const auto View=D->Body->Worn(), Suit=D->Body->Unworn();
    for (int32 i=0;i<Suit.Num();i++)
    {
        const UPrimitiveComponent* P=Suit[i];
        const bool bDrawn=P->IsVisible() && !(P->bOwnerNoSee && P->GetOwner()->IsOwnedBy(Viewer));
        const bool bWant=i>=View.Num() || View[i]->IsVisible();   // the lamp and the empty hand change places in both sets at once
        if (bOwn ? bDrawn : bDrawn!=bWant) Doubled++;
        if (P->IsVisible()!=bWant || P->bVisibleInSceneCaptureOnly || P->CastShadow || !P->LightingChannels.bChannel0 || D->Visor->ShowOnlyComponents.Contains(P)) Unlike++;
        if (i<View.Num()) for (int32 k=0;k<P->GetNumMaterials();k++) if (P->GetMaterial(k)!=View[i]->GetMaterial(k)) Unlike++;
    }
    for (UPrimitiveComponent* P:View) if (!P->bVisibleInSceneCaptureOnly || !D->Visor->ShowOnlyComponents.Contains(P)) Unlike++;
    if (D->Visor->ShowOnlyComponents.Num()!=View.Num()+1 || !D->Visor->ShowOnlyComponents.Contains(static_cast<UPrimitiveComponent*>(D->Silt[1]))) Unlike++;   // and the grains before the arms
    if (D->Place==EReturnPlace::Cabin && D->Settled>.15f && D->Murk>0) Cloudy++;
    if (D->Visor->bCaptureEveryFrame!=bOwn) Idle++;
    for (int32 i:{0,1})
    {
        // Every clip joins them at the same point of the torso, so one frame of one clip is the measure for all.
        if (Joined[i].IsZero()) Joined[i]=D->Body->Shoulder(D->Body->Sample(TEXT("Lamp_Grip"),0),i==1);
        Torn=FMath::Max(Torn,FVector::Dist(D->Body->Shoulder(i==1),Joined[i]));
    }
    TornMost=FMath::Max(TornMost,Torn);
    // Their stripes stand 3 mm proud and the floor covers are 1 cm thick. The tread begins 9 mm in from the edge.
    for (const auto& L:D->Leaf) if (FMath::Abs(L->GetRelativeLocation().Y)>.9 && L->GetRelativeLocation().Z+.3>-1) Scraped++;
    // SUR-09 rules that must hold on every frame: nothing refills the tank, cabin air spends none of it, health never moves.
    if (LastOxygen>=0 && D->Resets==LastResets)
    {
        if (V()->Oxygen>LastOxygen) Refills++;
        else if (V()->Oxygen<LastOxygen && !D->OnTank()) Leaks++;
    }
    LastOxygen=V()->Oxygen;
    LastResets=D->Resets;
    if (V()->Health!=100) HealthLost++;
    if (Step<Steps.Num())
    {
        Since+=Dt;
        if (Steps[Step](Since)) { Step++; Since=0; }
    }
    else if (!bDone)
    {
        bDone=true;
        Check(Breaches==0,FString::Printf(TEXT("whole trial: helmet open under water on %d frames"),Breaches));
        Check(Refills==0 && Leaks==0,FString::Printf(TEXT("whole trial: the tank refilled on %d frames and drained off the tank on %d"),Refills,Leaks));
        Check(Drift<.5,FString::Printf(TEXT("whole trial: the right hand moved %.2f cm at most while the helmet panes moved, %d times"),Drift,Moves));
        Check(Short==0,FString::Printf(TEXT("whole trial: the helmet opened before the lamp was extended %d times"),Short));
        Check(Loose<.5,FString::Printf(TEXT("whole trial: the helmet left its neck socket by %.2f cm at most"),Loose));
        Check(Gaping==0 && FMath::Abs(Widest-62)<1,FString::Printf(TEXT("whole trial: the visor travels %.1f degrees and stood open in the water on %d frames"),Widest,Gaping));
        Check(Necks==0,FString::Printf(TEXT("whole trial: the top of the torso in view on %d frames"),Necks));
        Check(Doubled==0,FString::Printf(TEXT("whole trial: the wrong arms or helmet drawn %d times, over %d frames in first person and %d from outside"),Doubled,Own,Others));
        Check(Unlike==0,FString::Printf(TEXT("whole trial: the two sets of arms differed, or strayed into the other's camera, %d times"),Unlike));
        Check(Idle==0,FString::Printf(TEXT("whole trial: the arms' camera ran without its eye, or rested with it, on %d frames"),Idle));
        Check(TornMost<.5,FString::Printf(TEXT("whole trial: the suit's own arms left their shoulders by %.3f cm at most"),TornMost));
        Check(Rushed==0,FString::Printf(TEXT("whole trial: the diver dropped before the visor was down on %d frames"),Rushed));
        Check(Hasty==0,FString::Printf(TEXT("whole trial: the visor moved with water on it or before landing on %d frames"),Hasty));
        Check(Splashes==Surfaces,FString::Printf(TEXT("whole trial: %d crossings of the surface, %d splashes"),Surfaces,Splashes));
        Check(Falls==D->Landings && D->Blows[2]==D->Landings,FString::Printf(TEXT("whole trial: %d landings from the hatch, %d announced, %d felt"),Falls,D->Landings,D->Blows[2]));
        Check(D->Blows[1]==Surfaces,FString::Printf(TEXT("whole trial: the glass was struck %d times in %d crossings of the surface"),D->Blows[1],Surfaces));
        Check(((DeepestLeaf>1.3f && DeepestLeaf<1.45f) || (Surfaces==0 && DeepestLeaf==0)) && Lifted==0,FString::Printf(TEXT("whole trial: the plates sank %.2f cm at most and rose before meeting on %d frames"),DeepestLeaf,Lifted));
        Check(Covered==0,FString::Printf(TEXT("whole trial: the reaching wrist covered the temperature dial on %d frames"),Covered));
        Check(Scraped==0,FString::Printf(TEXT("whole trial: hatch stripes cutting into the floor on %d frames"),Scraped));
        Check(Pinched==0,FString::Printf(TEXT("whole trial: a body between moving hatch plates on %d frames"),Pinched));
        Check(HealthLost==0,FString::Printf(TEXT("whole trial: health moved on %d frames"),HealthLost));
        Pace(1);
        Note(FString::Printf(TEXT("frames  %llu rendered, %d over 50 ms: %d at a capture, %d at a strobe flash, %d others, the longest of those %.0f ms (%s, %s)"),
            GFrameCounter,Hitches,ShotHitches,FlashHitches,Hitches-ShotHitches-FlashHitches,Worst*1000,WITH_EDITOR?TEXT("editor-hosted"):TEXT("packaged"),bQuiet?TEXT("captures off"):TEXT("captures on")));
        if (Failed) { UE_LOG(LogTemp,Error,TEXT("P01 route completed  checks=%d failed=%d"),Checks,Failed); }
        else { UE_LOG(LogTemp,Display,TEXT("P01 route completed  checks=%d failed=0"),Checks); }
        UKismetSystemLibrary::QuitGame(D,PC,EQuitPreference::Quit,false);
    }
    for (const auto& Held:Sticks) PC->InputKey(FInputKeyEventArgs::CreateSimulated(Held.Key,IE_Axis,Held.Value,1));
    if (Mouse.X!=0) PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseX,IE_Axis,float(Mouse.X/PC->MouseDegrees),1));
    if (Mouse.Y!=0) PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseY,IE_Axis,float(Mouse.Y/PC->MouseDegrees),1));
}

void AReturnDiver::Route(float Dt)
{
    if (!Script)
    {
        auto* PC=Cast<AReturnController>(GetController());
        PC->bScripted=true;
        Script=MakeShared<FReturnRoute>();
        Script->D=this;
        Script->PC=PC;
        // -ReturnFrom=swim|sway|return|survival skips ahead while iterating on one part. idle only stands and counts frames.
        // sound records the mix for measurement (use -DeterministicAudio). pacing holds fixed views to find slow frames.
        // suit looks at the diver from outside, as another player would. surface photographs the splash in both directions.
        // readout checks the dials against the values behind them and looks down at the suit. pane looks at the window in the deck.
        // step3 checks the pod trace, the prompts, the panels and the wrist's timing.
        // water photographs the sea from fixed places and measures it.
        // impact times the hatch against the delivered table and turns the diver back at every stage of it.
        FString From;
        FParse::Value(FCommandLine::Get(),TEXT("ReturnFrom="),From);
        const int32 First=From==TEXT("swim")?1:From==TEXT("sway")?2:From==TEXT("return")?3:From==TEXT("survival")?4:From==TEXT("idle")?5:From==TEXT("sound")?6:From==TEXT("pacing")?7:From==TEXT("look")?8:From==TEXT("assets")?9:From==TEXT("suit")?10:From==TEXT("surface")?11:From==TEXT("readout")?12:From==TEXT("pane")?13:From==TEXT("impact")?14:From==TEXT("water")?15:From==TEXT("step3")?16:From==TEXT("step4")?17:From==TEXT("arrows")?18:0;
        Script->bQuiet=FParse::Param(FCommandLine::Get(),TEXT("ReturnQuiet"));
        if (First==0) { Script->Cabin(); Script->Hatch(); }
        else if (First==5) Script->Wait(60);   // a minute standing in the cabin: the frame pacing baseline for this machine
        else
        {
            Script->Wait(1);
            if (First<4)
            {
                Script->Do([this]{ Cross(1); });
                Script->Until(TEXT("dive"),5,[this]{ return Place==EReturnPlace::Water; });
            }
        }
        if (First<=1) Script->Swimming();
        if (First<=2) Script->Swaying();
        if (First<=3) Script->Return();
        if (First<=4) Script->Survival();
        if (First==6) Script->Sounds();
        if (First==7) Script->Pacing();
        if (First==0 || First==9) Script->Assets();
        if (First==8) Script->Scenery();
        if (First==10) Script->Suit();
        if (First==11) Script->Surface();
        if (First==0 || First==12) Script->Readout();
        if (First==0 || First==13) Script->Pane();
        if (First==0 || First==14) Script->Impact();
        if (First==0 || First==15) Script->Depths();
        if (First==17) Script->Step4();   // likewise
        if (First==18) Script->Arrows();
        if (First==16) Script->Step3();   // for this step's changes only, not part of the whole trial
        UE_LOG(LogTemp,Display,TEXT("P01 route begins  %d steps"),Script->Steps.Num());
    }
    Script->Tick(Dt);
}
