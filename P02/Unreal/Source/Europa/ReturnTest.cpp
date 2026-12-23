#include "Return.h"
#include "Cues.h"
#include "Panels.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/HUD.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "ProceduralMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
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
// Results go to the log as "P02 ..." lines and screenshots as P02-*.png. Physical devices are ignored meanwhile.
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
    double HeadWas=0;
    int32 BackTurns=0;                      // crossings that changed direction on the way
    int32 Calm=0;                           // frames to pass over after a test moved the diver by hand
    TMap<FString,double> When;              // seconds from the key press to each event of one crossing
    bool bPanesWere=false;
    uint64 ShotFrame=0;
    int32 Leaks=0, Refills=0, HealthLost=0, LastResets=0, Before=0;   // survival rules watched on every frame
    float LastOxygen=-1;
    double PeakBeam=0, Entry=0, TFrost=0, TWeak=0, THalf=0, Half=0;
    bool bQuiet=false, bNeedful=false;
    TMap<FString,double> Result;
    FString Undo;
    FRandomStream Random{7};

    UReturnMovement* Swim() const { return D->Swimmer; }
    UReturnVitals* V() const { return D->Vitals; }
    void Note(const FString& Text) { UE_LOG(LogTemp,Display,TEXT("P02 %s"),*Text); }
    void Check(bool bOk,const FString& Text)
    {
        Checks++;
        if (!bOk) Failed++;
        UE_LOG(LogTemp,Display,TEXT("P02 %s  %s"),bOk?TEXT("PASS"):TEXT("FAIL"),*Text);
    }
    // Each capture is logged with its camera and lamp state so comparisons can be repeated (D07a).
    void Shot(const TCHAR* Name)
    {
        if (bQuiet) return;
        ShotFrame=GFrameCounter;
        const FVector Eye=D->EyeAt();
        Note(FString::Printf(TEXT("capture  P02-%s.png   eye %.0f %.0f %.0f cm   yaw %.0f pitch %.0f   lamp %s, reaching %.1f m at %.2f of its power"),Name,Eye.X,Eye.Y,Eye.Z,D->Aim.Yaw,D->Aim.Pitch,D->Beam->IsVisible()?TEXT("on"):TEXT("off"),D->Reached/100,D->Near));
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("P02-%s.png"),Name),true,false);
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
        return FVector(P02::HatchMid.X,P02::HatchMid.Y,D->Place==EReturnPlace::Cabin?P02::Deck:P02::Keel);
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
    void Rocks();                           // -ReturnFrom=rocks: pictures of the seven clusters of deposits, from afar and from near, no checks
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
    // Step 2 of Prototype 02: one clock for the whole pod, the two stations, the cell bank that only reports, the locker and the diver's log.
    void Step2();
    void Post(EPodPart Which,const TCHAR* Name,bool bPad);
    void Dive();
    void Home();
    void Thinks(const TCHAR* Say,const FString& Title,const FString& Words);
    void Reads();                           // raises the wrist and turns it to the log, as a player does
    void Waking();                          // a new standard trial, with everything counted from here
    void Rebase();
    FVector Spot(EPodPart Which) const;
    FVector Sight(EPodPart Which) const;
    FVector2D OnScreen(const FVector& At) const;                                  // in the 1280 x 720 frame
    double Tall(const UStaticMeshComponent* Screen,double Em,double High) const;    // pixels there of type Em high on a picture High
    bool Untouched() const;                 // nothing in the pod is mended or held
    bool Unaware() const;                   // no station was asked and the locker never opened
    FString Redrawn() const;                // pictures drawn since the count began: hatch, filter, fabricator, cells
    int32 Failing() const;                  // and times a machine was heard to fail
    // The third revision (Art/Cabin/Revision3/README.md): the cell bank answers nothing, one warning serves both thresholds of the clock,
    // and its face breathes through the last five minutes. The log is the wrist's second page since 18 December (director).
    int32 Machines() const;                 // every cue the cabin can answer with so far: both stations, the locker, the clock, the log
    void FindBank();                        // the cell display and its two sockets, which stay in the model for Step 09
    TArray<TWeakObjectPtr<UStaticMeshComponent>> Bank;
    int32 Banked=0, Through=0, Sounded=0;   // directions of the sweep that meet the bank within reach, and stations taken through it
    double FlashFirst=-1, FlashAfter=0, FlashLeast=1, FlashMost=0, FlashSteep=0, FlashRound=-1, LightWas=1, LeftWas=0;
    int32 Presteady=0, Resounded=0, Unsteady=0;
    // The instruments of 18 December (Art/Cabin/TerminalStudies): the wrist's two pages and the visor's corner, in pictures for the eye,
    // the warning words of each tank stage on both, and how tall the log's letters stand on the screen.
    void Wrist();
    FVector2D OnWrist(double X,double Y) const;   // a point of the wrist's 960 x 576 plate, in pixels of the 1280 x 720 frame
    double Lettered(double X0,double X1,double Y0,double Cap,double Slack) const;   // pixels from the first lit row of a line of the plate to its last, in the last picture read back
    FString Leafed;                         // what each turn of the wrist's pages left behind
    FIntPoint Began=FIntPoint(1280,720);
    // The lens of the faceplate (director, 18 December; Visor.h, Curve and Bent): with the faceplate down, the sea, the arms and what is
    // on the glass are seen drawn in, the sea and the arms in a band along the rim. Whatever a check looks for on the glass, it looks for where the lens shows it.
    void Lens();                            // -ReturnFrom=lens: six pictures, and the drawing against UReturnVisor::Bent
    FVector2D Lensed(const FVector2D& Place,bool bBehind=false) const;                               // where a place of the flat 1280 x 720 frame is seen: through the lens with the faceplate down, unmoved with it away
    FBox2D LensedBox(double X0,double Y0,double X1,double Y1,bool bBehind=false) const;              // what holds a part of the flat frame as it is seen
    TArray<FLinearColor> Glassed(double X0,double Y0,double X1,double Y1) const;   // Part, for a part of the flat faceplate in pixels of the frame: each of its pixels taken from where the lens shows it
    static int32 Ranked(const TArray<FLinearColor>& In,double Rank);              // 0 to 255, of the pixel that Rank of them is no brighter than
    double Tone8(const TArray<FColor>& In,const FVector2D& At) const;             // the brightest channel of a picture at a place of the frame, between its pixels
    double Crossed(const TArray<FColor>& In,const FVector2D& At,const FVector2D& Way,double Reach) const;   // px along Way from At to the middle of the lit stroke crossed there, within Reach. None: 1e6
    FVector2D Blob(const TArray<FColor>& In,const FVector2D& Mid,double Reach) const;   // the middle of the light in a square of a picture, in pixels of the frame. None: far off the frame
    double Differs(const TArray<FColor>& A,const TArray<FColor>& B,double X0,double Y0,double X1,double Y1) const;   // mean difference of two pictures over a part of the frame, of 255
    void Curve();                           // what the screen shows of the countdown at fixed shares of its light (AReturnDiver::TestClock)
    TArray<int32> Plated(double X0,double Y0,double X1,double Y1) const;   // the pixels of the last picture that lie wholly in a part of the countdown's 1080 x 336 plate
    TArray<int32> Brightest(TArray<int32> Of,double Keep) const;          // that share of them, by their brightest channel
    double Reading(const TArray<FColor>& In,const TArray<int32>& Of) const;   // the mean of their brightest channel in a picture, of 255
    int32 Mislit=0, Flashing=0, Unheld=0;   // frames on which the countdown's light is not what its brightness asks for, on which it flashes, and all that were looked at
    float DimmestLight=1;
    TArray<int32> CurveDigits, CurveHeading, CurveGround, CurveStrip;   // the pixels of its lit digits, its lit heading, its bare ground, and the whole row of digits
    FString CurveSaid;
    // The revision after the 17:00 build (Art/Cabin/README.md, Fable 2 to 4): the locker's cues, the valve's own time, the prompt beside a lit screen.
    static FVector2D UnderAim() { return FVector2D(0,UReturnCues::OfferRow+13); }   // the key and its word where every other prompt has them
    FBox2D Outline(const FBox& Face) const;                                        // a screen's box as the player's view shows it, in pixels of the 720 line frame from the aim
    void Placed(const FString& Say,EPodPart Which);                                // the row against that outline
    void Centred(const FString& Say);                                              // the row under the aim, for everything that is no lit screen
    int32 Slides[2]={0,0}, Unlit=0;
    double ValveFrom=-1, ValveTo=0, LongFrame=0;
    int32 Pictures[UReturnPanels::Faces]={0,0,0,0,0}, Faults=0, Struck[2]={0,0}, Paged[2]={0,0}, Met[5]={0,0,0,0,0};
    int32 Ticked=0, Drew=0, Changes=0, Misdrawn=0, Astray=0, Overlap=0, Blind=0, Turning=0;
    double RealFrom=0, LeftFrom=0, HadLeft=0, LeastLeft=0;
    bool bEmptied=false;
    // Step 3: the pod's call on the visor and its lamps, the prompts, the two panels and the wrist's timing.
    void Step3();
    // Step 4: the thermometer on both displays, the lamps going dark with distance, and the way home without them.
    void Step4();
    void Baseline();
    void Arrows();                          // its first half: the thermometer alone, with the speed and the running light of its arrows
    int32 Level(double X0,double Y0,double X1,double Y1,double Rank) const;   // 0 to 255, of the pixel that Rank of the part is no brighter than
    void Beat();
    void Onset() { Until(TEXT("wait for the call"),6,[this]{ return D->Sound->SinceBeacon>=0 && D->Sound->SinceBeacon<.05f; }); }
    void Legible(const FString& Say,double X0,double X1);   // X0 to X1: the word when it stands under the aim. Both follow the row to where it is
    void Clear(const FString& Say,double X0,double X1);
    TArray<FLinearColor> WordBand;
    FVector2D WordAt=FVector2D::ZeroVector;  // how far the row stood from its place under the aim when the first picture was taken
    double Contrast(double X0,double Y0,double X1,double Y1,double Lit,bool bGlass=false) const;   // pixels of the 1280 x 720 frame. bGlass: of the flat faceplate, seen through the lens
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
            FScreenshotRequest::RequestScreenshot(TEXT("P02-measured.png"),true,false);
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
    // Step 3 of Prototype 02 (-ReturnFrom=equip): the rules of the stores asked directly, then the equipment screen, the belt, the hand, the tanks
    // and a loaded swim through the real keys.
    void Equip();
    // Step 4 of Prototype 02 (-ReturnFrom=haul): the authored pieces, the held scan and its drain, the shared knowledge, the hand with its
    // immediate pickup, refusals, depletion, the strip, the wrist's headers and the repairs stated in the pod.
    void Haul();
    // Step 5 of Prototype 02 (-ReturnFrom=fab): the manual repair short, interrupted, repeated and completed with the exact haul, the two
    // recipes, the one tray, a full and a heavy pack, a job that finishes while the wrist is read, and the restart.
    void Fab();
    // Step 06 checks a persistent filter tank, the reservoir, production, emergency supply and actual inventory input.
    void Filter();
    // Step 7 of Prototype 02 (-ReturnFrom=vitals): food and hydration on a fast clock, each want alone, the rations and the water recipe
    void Needs();
    float Docked() const
    {
        const int32 Item=D->Stores.FilterTank();
        return Item>=0 ? D->Stores.Items[Item].Litres : -1.f;
    }
    int32 FreeWas=0;
    float DockWas=0, ReserveWas=0;
    float TankWas=0, SpareWas=0, FilterWas=0, GivenWas=0, StoreWas=0, MadeWas=0, SparedWas=0;
    int32 MendsWas=0, BreaksWas=0;
    FVector StoodAt=FVector::ZeroVector;
    double FabAt=0;
    double YawWas=0;
    float SweepWas=0;
    int32 ItemsWas=0;
    int32 LastWorn=-1; // only compare litres on the same worn tank
    int32 PlacedWas=0, BlockWas=0, DeniedWas=0, GrantWas=0, RefuseWas=0, CancelWas=0, ResetsWas=0;
    double Course[2][3]={{0,0,0},{0,0,0}};  // light and heavy: cm swum, litres breathed, the most effort
    double IceLit[4]={0,0,0,0}, IceAt[2]={0,0}; // the ice overhead as the screen shows it: empty hand near, scanner near, scanner far, lamp far. And how far it was
    double DrawFrom=0;
    TArray<FReturnItem> StoresWas;               // the stores as they were before the wheel's four cases
    int32 CueWas[3]={0,0,0}, LitWas=-1;     // draws, swaps and stows heard before a release, and the position that was lit
    float LoadWas=0, LockerWas=0;
    double KickWas=0, HandOut=0;            // the fins' beat before a change of the hand, and the wrist's widest place in the hatch
    bool bMidShot=false;
    FRotator AimWas=FRotator::ZeroRotator;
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
            P02::Radius,P02::StandHalf,P02::CrouchHalf,P02::SwimHalf,D->EyeAt().Z-P02::Deck,P02::HatchHalf.X*2,P02::HatchHalf.Y*2,P02::Deck-P02::Keel));
        Check(D->Place==EReturnPlace::Cabin && D->Seal==0 && !D->OnTank(),TEXT("starts dry with the helmet open on cabin air"));
        Check(FMath::Abs(At.Z-(P02::Deck+P02::StandHalf))<4,FString::Printf(TEXT("stands on the deck (centre %.1f cm above it)"),At.Z-P02::Deck));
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
        Check(D->bIsCrouched && FMath::Abs(D->EyeAt().Z-P02::Deck-P02::CrouchEye)<6,FString::Printf(TEXT("keyboard Ctrl crouches, eye %.0f cm above deck"),D->EyeAt().Z-P02::Deck));
        Key(EKeys::LeftControl,false);
    });
    Wait(.7f);
    Do([this]
    {
        Check(!D->bIsCrouched && FMath::Abs(D->EyeAt().Z-P02::Deck-P02::StandEye)<6,TEXT("stands again on release"));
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
        Check(D->bIsCrouched && FMath::Abs(D->EyeAt().Z-P02::Deck-P02::CrouchEye)<6,TEXT("controller B crouches"));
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

    // Sixteen presses at uneven moments of crossings, alternating keyboard and controller, starting the next
    // crossing from whichever side the last one ends on.
    Do([this]{ Flips=0; NextFlip=0; Turns=0; });
    Steps.Add([this](float T)
    {
        const bool bCrossing=D->Place==EReturnPlace::Hatch;
        if (!bCrossing && Flips>=16) return true;
        if (T>60) { Check(false,TEXT("button burst finished")); return true; }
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
        Check(Breaches==0,FString::Printf(TEXT("%d presses in crossings: the eye was never under water with the helmet open (%d breaches)"),Flips,Breaches));
        Note(FString::Printf(TEXT("hatch  button burst ended in the %s"),D->Place==EReturnPlace::Cabin?TEXT("cabin"):TEXT("water")));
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
        Check(D->Place==EReturnPlace::Cabin && FMath::Abs(D->GetActorLocation().Z-(P02::Deck+P02::StandHalf))<4,TEXT("walking across the opening does not dive or drop the walker"));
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
        const FVector Under(P02::HatchMid.X,P02::HatchMid.Y,-350);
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
            const FRotator Up=(FVector(P02::HatchMid.X,P02::HatchMid.Y,P02::Water)-D->EyeAt()).Rotation();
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
        Check(FMath::Abs(At.Z-(P02::Deck+P02::StandHalf))<4 && !D->bIsCrouched,TEXT("standing on the deck beside the hatch"));
        Shot(TEXT("12-wrist-returned"));
    });
    Wait(.4f);
    Do([this]{ Key(EKeys::Q,false); Tap(EKeys::R); });
    Wait(.5f);
    Do([this]{ Check(FVector::Dist2D(D->GetActorLocation(),P02::Start)<5 && D->Place==EReturnPlace::Cabin,TEXT("restart returns to the starting position")); });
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
        // Crossings around the waterline on the nearly empty tank, with ten presses during them.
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
        Note(FString::Printf(TEXT("low tank  crossings with %d presses in them: %.1f L -> %.1f L over %d frames on the tank"),Flips,Entry,V()->Oxygen,Samples));
        Check(Leaks==0 && Refills==0 && Samples>0 && V()->Oxygen<Entry,TEXT("across the crossings the tank only falls, and only while breathing from it"));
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
        Float(FVector(P02::HatchMid.X,P02::HatchMid.Y,-300),0,87,1);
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
        Float(FVector(P02::HatchMid.X,P02::HatchMid.Y,-300),0,87,1);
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
        else D->Afloat(Eye-FVector(0,0,P02::SwimEye),Aim.Yaw);
        Put(Eye-FVector(0,0,bDry?P02::StandEye-P02::StandHalf:P02::SwimEye),Aim.Yaw,Aim.Pitch);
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
    Do([this]{ D->Eye->SetFieldOfView(P02::Fov); D->TestBeam=FVector::ZeroVector; D->ResetTrial(); });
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
    View(TEXT("36-return-105"),Eye,Toward,Lamp,P02::Fov,true);
    for (int32 Far:{25,40,60}) View(*FString::Printf(TEXT("37-home-from-%d-m"),Far),FVector(Far*100,0,-250),FVector(0,0,-120),FVector(0,0,-120),P02::Fov,true);
}

// The deposits as a swimmer comes on them: each group from 7 m off at swimming depth, from 3 m below it, and its first mineral from arm's length.
void FReturnRoute::Rocks()
{
    Do([this]{ Waking(); Float(FVector(600,0,-300),0,0,V()->TankLitres); D->Stores.Take(D->Stores.Find(TEXT("Lamp")),true); });   // test setup: the lamp in the hand, lit
    Wait(2);
    for (int32 Group=0;Group<7;Group++)   // as many as UReturnHaul places, which the haul route checks
    {
        const auto Middle=[this,Group]
        {
            FVector Sum=FVector::ZeroVector;
            int32 Count=0;
            for (const FHaulPiece& P:D->Haul->Pieces) if (P.Landmark==Group) { Sum+=P.At; Count++; }
            return Sum/FMath::Max(Count,1);
        };
        static const FVector From[]={FVector(-650,0,-230),FVector(-190,60,-260),FVector(-70,-25,-75)};
        static const TCHAR* Names[]={TEXT("far"),TEXT("below"),TEXT("near")};
        for (int32 k=0;k<3;k++)
        {
            Do([this,Group,Middle,k]
            {
                FVector To=Middle();
                if (k==2) for (const FHaulPiece& P:D->Haul->Pieces) if (P.Landmark==Group) { To=P.At; break; }
                const FVector Eye=To+From[k];
                const FRotator Look=(To-Eye).Rotation();
                Float(Eye-FVector(0,0,P02::SwimEye),Look.Yaw,Look.Pitch,V()->TankLitres);
            });
            Wait(1.4f);
            Do([this,Group,k]{ Shot(*FString::Printf(TEXT("Rocks-%d-%s"),Group+1,Names[k])); });
            Wait(.4f);
        }
    }
    // The scattered ice as it is come upon between two clusters: swimming outbound, the lamp turned up at the crust.
    for (int32 Metres:{17,52,82,120,168})
    {
        Do([this,Metres]{ Float(FVector(Metres*100,0,-300-P02::SwimEye),0,30,V()->TankLitres); });
        Wait(1.4f);
        Do([this,Metres]{ Shot(*FString::Printf(TEXT("Rocks-ice-%d-m"),Metres)); });
        Wait(.4f);
    }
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
    Do([this]{ D->ResetTrial(); Put(FVector(-200,0,P02::StandHalf),0,-86); });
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
        Do([this,Stage]{ D->ResetTrial(); D->Swimmer->DisableMovement(); Put(FVector(-62,30,P02::StandHalf),-25,-62); D->TestOpen=Stage/60.f; });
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
        // The wrist pose approved with Step 3 (Art/Carryover/P01-Step3/Wrist) shows a screen 343 px wide, from about 317 328 to 661 571.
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
        Do([this,Dev]{ Forward(Dev,false); if (Dev) { Stick(EKeys::Gamepad_RightX,0); Stick(EKeys::Gamepad_RightY,0); } Entry=FVector::Dist(D->EyeAt(),P02::Mineral); });
        Do([this]{ Check(Swim()->Bumps==0,FString::Printf(TEXT("the mineral is in reach from %.0f cm, before touching the ice (%d contacts)"),Entry,Swim()->Bumps)); });
        Run(1.5f,[this](float){ FaceAt(D->Stone->Bounds.Origin); });
        Do([this,Dev]
        {
            Note(FString::Printf(TEXT("mineral  in reach from %.0f cm, came to rest %.0f cm away, %d contacts with the ice"),Entry,FVector::Dist(D->EyeAt(),P02::Mineral),Swim()->Bumps));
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
    Until(TEXT("rush up into the cabin"),15,[this]{ if (D->Place==EReturnPlace::Water) { const FRotator Up=(FVector(0,0,P02::Water)-D->EyeAt()).Rotation(); Face(D->EyeAt().Z>-250?D->Aim.Yaw:Up.Yaw,87); } return D->Place==EReturnPlace::Cabin; });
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
    Do([this]{ D->ResetTrial(); Put(FVector(-110,0,P02::StandHalf),0,-40); });
    for (int32 i=0;i<6;i++)
    {
        Until(TEXT("aim at the hatch"),4,[this]{ return FaceAt(HatchPoint()) && D->bTarget && D->Seal==0; });
        Do([this]{ Tap(EKeys::E); Clock=D->Time; Entry=0; bShot=false; });
        Until(TEXT("dive"),5,[this,i]
        {
            if (Entry==0 && D->EyeAt().Z<P02::Water) Entry=D->Time;
            if (!bShot && i<4 && (DownAt[i]<0 ? D->Seal>.4f && D->Seal<1 : D->Visor->Running() && D->Visor->Since()>=DownAt[i])) { bShot=true; Shot(Down[i]); }
            return D->Place==EReturnPlace::Water && !D->Visor->Running();
        });
        Do([this]{ Note(FString::Printf(TEXT("hatch  dive: at the surface after %.2f s, in the water and free to swim by %.2f s"),Entry-Clock,D->Time-Clock)); });
        Wait(.6f);
        Until(TEXT("aim at the hatch from below"),6,[this]{ return FaceAt(HatchPoint()) && D->bTarget; });
        Do([this]{ Tap(EKeys::E); Clock=D->Time; Entry=0; bShot=false; });
        Until(TEXT("rise"),6,[this,i]
        {
            if (Entry==0 && D->EyeAt().Z>P02::Water) Entry=D->Time;
            const bool bNow=UpAt[i]==-1 ? D->Place==EReturnPlace::Cabin && !D->Visor->Running() : UpAt[i]==-2 ? D->Seal>.3f && D->Seal<.7f : D->Visor->Running() && D->Visor->Since()>=UpAt[i];
            if (!bShot && bNow) { bShot=true; Shot(Up[i]); }
            if (D->Place!=EReturnPlace::Water && D->EyeAt().Z>P02::Deck+60) Face(0,-25);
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
    Do([this]{ Put(FVector(-260,0,P02::StandHalf),0,0); });
    Look(TEXT("60-suit-standing"),Side,Head,1);
    Whole(TEXT("standing"));
    Do([this]{ Key(EKeys::W,true); });
    Look(TEXT("61-suit-walking"),Side,Head,.45f);
    Whole(TEXT("walking"));
    Do([this]{ Key(EKeys::W,false); Put(FVector(-260,0,P02::StandHalf),0,0); Key(EKeys::LeftControl,true); });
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
    Do([this]{ D->ResetTrial(); Put(FVector(-260,0,P02::StandHalf),0,0); Tap(EKeys::H); });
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
    Do([this,Name]{ UAudioMixerBlueprintLibrary::StopRecordingOutput(D,EAudioRecordingExportType::WavFile,Name,TEXT("P02")); });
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
    const auto Ready=[this](bool bDry){ D->ResetTrial(); if (bDry) Put(FVector(-95,0,P02::StandHalf),0,-40); else Float(FVector(0,0,-320),0,87,V()->TankLitres); };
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

    Tape(TEXT("Turns"),30);
    // Back in the water while the suit still drips.
    Do([Ready]{ Ready(false); });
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

    // The cues must match the crossings, not the button.
    Tape(TEXT("Reversals"),30);
    Steps.Add([this](float T)
    {
        const bool bUnder=D->EyeAt().Z<P02::Water;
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
        Note(FString::Printf(TEXT("sound  %d presses in crossings: under %.0f times, out %d times, %d rushes of water, %d pulls, %d pours, %d landings"),
            Flips,Entry,Samples,Since(TEXT("Water_Rush")),Since(TEXT("Surface_Suck")),Since(TEXT("Pour_Off")),Since(TEXT("Boot_Blend"))));
        Check(Since(TEXT("Pour_Off"))==Samples && Since(TEXT("Water_Rush"))>=Entry,TEXT("repeated crossings pour once each time the glass comes out, and water meets it each time it goes under"));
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
    static const struct { const TCHAR* Name; FVector At; double Yaw,Pitch; bool bDry=false; } Views[]=
    {
        {TEXT("open water, level"),FVector(1550,150,-1750),0,0}, {TEXT("open water, up 60"),FVector(1550,150,-1750),0,60},
        {TEXT("open water, down 60"),FVector(1550,150,-1750),0,-60}, {TEXT("route, level"),FVector(2000,0,-500),0,0},
        {TEXT("route, toward the pod"),FVector(2000,0,-500),180,0}, {TEXT("under the hatch, up"),FVector(0,0,-350),0,87},
        {TEXT("under the hatch, level"),FVector(0,0,-350),0,0}, {TEXT("cabin, waking view"),P02::Start,0,0,true},
        {TEXT("cabin, aft view"),FVector(-158,0,P02::StandHalf),180,-13.5,true},
    };
    for (const auto& View:Views)
    {
        Do([this,&View]
        {
            if (View.bDry) { D->Trial=EReturnTrial::Standard; D->ResetTrial(); Put(View.At,View.Yaw,View.Pitch); LastOxygen=-1; }
            else Float(View.At,View.Yaw,View.Pitch,V()->TankLitres);
            Samples=0;
            LastGone=Hitches;
        });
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
        {TEXT("83-dials-024-low"),23.8f,33.2f,TEXT("024"),TEXT("O2 LOW"),TEXT("COLD"),TEXT("O2 LOW")},
        {TEXT("83-dials-050-low"),50,37,TEXT("050"),TEXT("O2 LOW"),TEXT(""),TEXT("O2 LOW")},
        {TEXT("84-dials-020-critical"),20,37,TEXT("020"),TEXT("CRITICAL"),TEXT(""),TEXT("CRITICAL")},
        {TEXT("84-dials-008-hot"),7.8f,39.9f,TEXT("008"),TEXT("CRITICAL"),TEXT("HEAT"),TEXT("CRITICAL")},
        {TEXT("85-dials-000"),0,37,TEXT("000"),TEXT("O2 EMPTY"),TEXT(""),TEXT("O2 EMPTY")}};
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
    static const FDry Dries[]={{40,TEXT("O2 LOW"),TEXT("88-wrist-cabin-low")},{15,TEXT("CRITICAL"),TEXT("88-wrist-cabin-critical")},{0,TEXT("O2 EMPTY"),TEXT("88-wrist-cabin-empty")}};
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
    Do([this]{ Necks=0; D->ResetTrial(); Put(FVector(-200,0,P02::StandHalf),0,0); });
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
    Do([this]{ Key(EKeys::LeftControl,false); Key(EKeys::Q,true); Put(FVector(-250,0,P02::StandHalf),0,-70); Key(EKeys::W,true); });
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
        Do([this,L]{ Put(L.At+FVector(0,0,P02::StandHalf),L.Yaw,L.Pitch); });
        Wait(1);
        Pair(L.Name,L.Dark);
    }
    Do([this]{ Put(FVector(-330,0,P02::StandHalf),-8,-24); Key(EKeys::W,true); });
    Wait(.8f);
    Do([this]{ Shot(TEXT("103-pane-walking")); Key(EKeys::W,false); });
    Wait(.3f);
    for (const FLook& L:Wet)
    {
        Do([this,L]{ Float(L.At-FVector(0,0,P02::SwimEye),L.Yaw,L.Pitch,V()->TankLitres); });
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
        Do([this,S]{ Float(S.Eye-FVector(0,0,P02::SwimEye),S.Yaw,S.Pitch,V()->TankLitres); Key(EKeys::Q,S.bWrist); });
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
        Do([this,Far]{ Float(FVector(Far*100,0,-250-P02::SwimEye),180,0,V()->TankLitres); });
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
            FBox2D G=D->Glass(FVector2D(1280,720));
            G=LensedBox(G.Min.X,G.Min.Y,G.Max.X,G.Max.Y,true);   // the arms are behind the glass and bend with the sea
            G.Min/=FVector2D(1280,720); G.Max/=FVector2D(1280,720);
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
        Do([this,Way]{ D->Trial=EReturnTrial::Standard; if (Way>0) { D->ResetTrial(); Put(FVector(-96,0,P02::StandHalf),0,-40); } else Float(FVector(0,0,-222.5-P02::SwimEye),0,60,V()->TankLitres); Calm=3; });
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

    // Pressed again at each stage, by key and by pad. The crossing goes on to its end as if nothing had been pressed.
    static const struct { int32 Way; float At; } Again[]={{1,.1f},{1,.45f},{1,.8f},{1,1.02f},{1,1.3f},{-1,.1f},{-1,.3f},{-1,.6f},{-1,.95f},{-1,1.22f}};
    for (const auto& T:Again)
    {
        Ready(T.Way);
        Do([this,Begin]{ Tap(EKeys::E); Begin(); Sign=0; });
        Until(TEXT("press again"),6,[this,T]
        {
            if (!Sign && D->Time-Clock>=T.At) { Sign=1; Tap(T.Way>0?EKeys::E:EKeys::Gamepad_FaceButton_Left); }
            return Sign && D->Time-Clock>2;
        });
        Do([this,T,Felt]
        {
            const bool bDive=T.Way>0;
            Check(D->Place==(bDive?EReturnPlace::Water:EReturnPlace::Cabin) && Felt(0)==(bDive?1:0) && Felt(1)==1 && Felt(2)==(bDive?0:1),
                FString::Printf(TEXT("pressed again %.2f s into a %s: it goes on, boots %d, glass %d, deck %d"),T.At,bDive?TEXT("dive"):TEXT("return"),Felt(0),Felt(1),Felt(2)));
            Check(Lurch<1400,FString::Printf(TEXT("and no joint jumps: %.0f cm/s at most"),Lurch));
        });
    }
    // Hammered throughout, always aiming at the hatch: the next crossing waits for the plates to close.
    for (int32 Way:{1,-1})
    {
        Ready(Way);
        Do([this,Begin]{ Tap(EKeys::E); Begin(); Sign=0; Flips=0; Entry=0; });
        Until(TEXT("hammer the hatch"),8,[this]
        {
            const bool bIn=D->Place==EReturnPlace::Hatch;
            if (!bIn && D->Time-Clock>.5) Sign=1;                                   // across
            if (Sign && bIn) return true;                                          // and away again
            if (Sign) { FaceAt(HatchPoint()); Entry=D->Open; if (D->bTarget && D->Open>0) Flips=1000; }
            if (CanTap()) { Tap(EKeys::E); Flips++; }
            return false;
        });
        Do([this,Way]{ Check(Flips>20 && Flips<1000 && Entry<=0 && D->Time-Clock>(Way>0?1.9:1.65),FString::Printf(TEXT("%d presses through a %s: the next crossing began after %.2f s, with the plates %.2f s from closed and no prompt before that"),Flips,Way>0?TEXT("dive"):TEXT("return"),D->Time-Clock,Entry)); });
        Wait(2);
    }
    // Away again as soon as the hatch allows it.
    Ready(-1);
    Do([this,Begin]{ Tap(EKeys::E); Begin(); Sign=0; });
    Until(TEXT("dive again at once"),8,[this]
    {
        if (D->EyeAt().Z>P02::Deck+60 && D->Place!=EReturnPlace::Water) FaceAt(HatchPoint());
        if (!Sign && D->Place==EReturnPlace::Cabin && D->Seal<.6f && D->bTarget && CanTap()) { Sign=1; Tap(EKeys::E); }
        return Sign && D->Place==EReturnPlace::Water && D->Time-Clock>4;
    });
    Do([this,Felt]{ Check(Felt(0)==1 && Felt(1)==2 && Felt(2)==1 && Lurch<1400,FString::Printf(TEXT("a dive straight after a return: boots %d, glass %d, deck %d, no joint faster than %.0f cm/s"),Felt(0),Felt(1),Felt(2),Lurch)); });

    // Walking off the moment the boots are down takes the body along, knees and all.
    Ready(-1);
    Do([this,Begin]{ Tap(EKeys::E); Begin(); });
    Until(TEXT("land walking"),6,[this]{ if (D->EyeAt().Z>P02::Deck+60 && D->Place!=EReturnPlace::Water) { Face(180,-10); if (D->Time-Clock>1.1) Key(EKeys::W,true); } return D->Time-Clock>2.6; });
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
        Do([this,&W,Begin]{ D->Trial=EReturnTrial::Standard; if (W.Way>0) { D->ResetTrial(); Put(FVector(-96,0,P02::StandHalf),0,0); } else Float(FVector(0,0,-222.5-P02::SwimEye),0,0,V()->TankLitres); Calm=3; });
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

double FReturnRoute::Contrast(double X0,double Y0,double X1,double Y1,double Lit,bool bGlass) const
{
    const TArray<FLinearColor> In=bGlass ? Glassed(X0,Y0,X1,Y1) : Part(X0/1280,Y0/720,X1/1280,Y1/720);
    return (Share(In,1-Lit)+.05)/(Share(In,.5)+.05);
}

// The words of the prompt as they are, and again over a scene faded to black, which is the most the approved bleed between the letters allows.
// The floor of 4 is fixed: the approved pictures measured 4.38 to 4.54, and no bright scene can come near the figure for black.
// Legible is fooled where the scene behind the prompt has bright words of its own: its brightest pixels may be theirs.
// This takes the letters alone from a scene faded to black, and sets them against the brightest tenth of what else shows in their band.
// Beside a lit screen the key and its word are set clear of it (Cues.h, Row), and the band read here goes with them.
void FReturnRoute::Clear(const FString& Say,double X0,double X1)
{
    Look();
    Do([this,X0,X1]
    {
        WordAt=D->Cues->Row-UnderAim();
        WordBand=Part((X0+WordAt.X)/1280,(397+WordAt.Y)/720.,(X1+WordAt.X)/1280,(412+WordAt.Y)/720.);
        PC->PlayerCameraManager->SetManualCameraFade(1,FLinearColor::Black,false);
    });
    Wait(.1f);
    Look();
    Do([this,Say,X0,X1]
    {
        PC->PlayerCameraManager->StopCameraFade();
        const TArray<FLinearColor> Words=Part((X0+WordAt.X)/1280,(397+WordAt.Y)/720.,(X1+WordAt.X)/1280,(412+WordAt.Y)/720.);
        TArray<FLinearColor> Behind;
        for (int32 i=0;i<FMath::Min(WordBand.Num(),Words.Num());i++) Behind.Add(FLinearColor(FMath::Max(0.f,WordBand[i].R-Words[i].R),FMath::Max(0.f,WordBand[i].G-Words[i].G),FMath::Max(0.f,WordBand[i].B-Words[i].B)));
        const double Ink=Share(Words,.92), Rest=Behind.Num()?Share(Behind,.9):1, C=(Ink+.05)/(Rest+.05);
        Check(WordBand.Num()==Words.Num() && Words.Num()>0 && Ink>.3 && C>=3,FString::Printf(TEXT("%s: INSPECT stands %.1f to 1 over the brightest of what is behind it, %.0f %.0f px from its place under the aim (letters %.2f, behind them %.2f)"),*Say,C,WordAt.X,WordAt.Y,Ink,Rest));
    });
    Wait(.1f);
}

void FReturnRoute::Legible(const FString& Say,double X0,double X1)
{
    Look();
    Do([this,X0,X1]
    {
        WordAt=D->Cues->Row-UnderAim();
        Half=Contrast(X0+WordAt.X,397+WordAt.Y,X1+WordAt.X,412+WordAt.Y,.08);
        PC->PlayerCameraManager->SetManualCameraFade(1,FLinearColor::Black,false);
    });
    Wait(.1f);
    Look();
    Do([this,Say,X0,X1]
    {
        PC->PlayerCameraManager->StopCameraFade();
        const double Best=Contrast(X0+WordAt.X,397+WordAt.Y,X1+WordAt.X,412+WordAt.Y,.08);
        const double Around=Mean(Part((X0+WordAt.X)/1280,(424+WordAt.Y)/720.,(X1+WordAt.X)/1280,(434+WordAt.Y)/720.)).G;
        Check(Around<.01 && Half>=4,FString::Printf(TEXT("%s: contrast %.2f, over pure black %.2f"),*Say,Half,Best));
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
            const FBox2D Strip=LensedBox(480,5,800,52);   // the trace is on the glass: all of it as the lens shows it, and its parts where the lens puts them
            for (int32 Y=FMath::Max(0,int32(Strip.Min.Y*K));Y<FMath::Min(TakenSize.Y,FMath::CeilToInt32(Strip.Max.Y*K));Y++) for (int32 X=FMath::Max(0,int32(Strip.Min.X*K));X<FMath::Min(TakenSize.X,FMath::CeilToInt32(Strip.Max.X*K));X++)
                Most=FMath::Max(Most,FMath::Abs(Bright(FLinearColor(Taken[Y*TakenSize.X+X]))-Bright(FLinearColor(Earlier[Y*TakenSize.X+X]))));
            const double Left=Mean(Glassed(483,10,510,50)).G, Right=Mean(Glassed(770,10,797,50)).G, Other=Mean(Glassed(570,10,597,50)).G;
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
    Do([this]{ const double X=480+D->Cues->Middle, C=Contrast(X-28,14,X+28,46,.1,true); Check(C>=3,FString::Printf(TEXT("the pulse over ice: contrast %.1f"),C)); Shot(TEXT("116-trace-ice")); });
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
    // Pressed again on the way in: nothing is left on the glass while the hatch has the diver.
    for (float At:{.1f,.45f,.75f})
    {
        Until(TEXT("take the hatch"),4,[this]{ Beat(); FaceAt(HatchPoint()); if (D->Place==EReturnPlace::Water && D->bTarget && CanTap()) { Tap(EKeys::E); return true; } return false; });
        Until(TEXT("press again"),4,[this,At]{ Beat(); if (D->Place==EReturnPlace::Hatch && 1-D->Passage>At && CanTap()) { Tap(EKeys::E); return true; } return false; });
        Until(TEXT("arrive all the same"),5,[this]{ Beat(); return D->Place==EReturnPlace::Cabin; });
        Run(.5f,[this](float){ Beat(); });
        Do([this]{ Float(FVector(0,30,-290),0,80,V()->TankLitres); Calm=3; });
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
        Do([this,i]{ const double C=Contrast(612,14,668,46,.1,true); Check(C>=3,FString::Printf(TEXT("the pulse over %s: contrast %.1f"),i?TEXT("full frost"):TEXT("black water"),C)); });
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
        Do([this,At]{ D->Trial=EReturnTrial::Standard; D->ResetTrial(); V()->Restore(60); LastOxygen=-1; Put(FVector(At.X,At.Y,P02::StandHalf),0,0); });
        Wait(.3f);
        if (bPad) { Do([this]{ Stick(EKeys::Gamepad_RightX,.5f); }); Wait(.05f); Do([this]{ Stick(EKeys::Gamepad_RightX,0); }); Wait(.1f); }
        else { Do([this]{ Mouse.X+=.5; }); Wait(.05f); }
        Do([this,Panel]{ D->Aim=(Panel->Bounds.Origin-D->EyeAt()).Rotation(); });
        Wait(.5f);
    };
    Stand(FVector2D(-150,50),D->ExitFace,false);
    Do([this,Offers]{ Check(D->bTarget && !D->Targeting() && D->Aimed==EPodPart::None,TEXT("looking at the deck control itself takes it, outside the hatch")); Offers(EReturnOffer::Exit,TEXT("at the deck control")); Centred(TEXT("EXIT POD at the deck control")); Check(!D->Cues->bPadShown,TEXT("the keyboard's key is shown in the cabin")); Shot(TEXT("120-exit-focus")); });
    Wait(.2f);
    Legible(TEXT("EXIT POD over the deck control"),619,696);
    Do([this]{ D->Aim.Yaw+=90; });
    Wait(.1f);
    Do([this,Offers]{ Check(!D->bTarget && D->Aimed==EPodPart::None,TEXT("looking away lets it go")); Offers(EReturnOffer::None,TEXT("looking away in the cabin")); Shot(TEXT("121-no-focus")); D->Aim=(D->ExitFace->Bounds.Origin-D->EyeAt()).Rotation(); });
    Wait(.2f);
    Do([this]{ Tap(EKeys::E); });
    Until(TEXT("leave from the deck control"),6,[this]{ Beat(); return D->Place==EReturnPlace::Water; });
    Do([this]{ D->ResetTrial(); Put(FVector(-120,0,P02::StandHalf),0,0); D->Aim=(HatchPoint()-D->EyeAt()).Rotation(); });
    Wait(.5f);
    Do([this,Offers]{ Check(D->bTarget,TEXT("aiming at the hatch still takes it")); Offers(EReturnOffer::Exit,TEXT("at the hatch in the cabin")); Centred(TEXT("EXIT POD at the hatch")); Shot(TEXT("122-hatch-cabin")); });
    Wait(.2f);
    Legible(TEXT("EXIT POD over the hatch"),619,696);
    Do([this]{ D->Swimmer->DisableMovement(); const FVector C=D->ExitFace->Bounds.Origin; Put(FVector(C.X-3,C.Y,C.Z+60-(P02::StandEye-P02::StandHalf)),0,-87); });
    Wait(.4f);
    Do([this]{ Check(D->bTarget,TEXT("the deck control keeps its focus from close above")); Shot(TEXT("131-exit-close")); });
    Wait(.2f);
    Stand(FVector2D(0,32),D->FilterFace,false);
    Do([this,Offers]
    {
        Check(D->Aimed==EPodPart::Filter && !D->bTarget && D->Answered==EPodPart::None,TEXT("looking at the filter takes the filter alone"));
        Offers(EReturnOffer::Inspect,TEXT("at the filter"));
        Entry=V()->Oxygen;
        Before=D->Panels->Drawn[UReturnPanels::Filter];
        Shot(TEXT("123-filter-focus"));
    });
    Wait(.2f);
    Legible(TEXT("INSPECT beside the filter screen"),624,691);
    Do([this]{ Tap(EKeys::E); });
    Wait(.4f);
    Do([this,Offers]
    {
        Check(D->Answered==EPodPart::Filter && D->Place==EReturnPlace::Cabin && V()->Oxygen==Entry && D->Inspect<0,TEXT("asking the filter confirms its fault and fills nothing"));
        // The panel is drawn when what it says changes, and at no other time: once for NO FILTER, and once more when that goes.
        Check(Before>0 && D->Panels->Drawn[UReturnPanels::Filter]==Before+1 && D->Panels->Told[UReturnPanels::Filter]==1,TEXT("its panel said OFFLINE before, and is drawn once more to say NO FILTER while the valve answers"));
        Offers(EReturnOffer::None,TEXT("once the filter has answered"));
        Shot(TEXT("124-filter-confirmed"));
    });
    Wait(.2f);
    Do([this]{ D->Aim.Yaw+=90; });
    Wait(.1f);
    Do([this]
    {
        Check(D->Aimed==EPodPart::None && D->Answered==EPodPart::None,TEXT("the answer goes with the look"));
        Check(D->Panels->Drawn[UReturnPanels::Filter]==Before+2 && D->Panels->Told[UReturnPanels::Filter]==0,TEXT("and its panel is drawn once more, back at OFFLINE"));
    });
    Stand(FVector2D(0,32),D->FilterFace,true);
    Do([this]{ Check(D->Aimed==EPodPart::Filter && PC->bGamepad && D->Cues->Offer==EReturnOffer::Inspect && D->Cues->bPadShown,TEXT("the filter with the controller offers its button")); Shot(TEXT("125-filter-pad")); });
    Wait(.2f);
    Do([this]{ Put(FVector(-200,32,P02::StandHalf),0,0); D->Aim=(D->FilterFace->Bounds.Origin-D->EyeAt()).Rotation(); });
    Wait(.2f);
    Do([this]{ Check(D->Aimed==EPodPart::None,TEXT("the filter is out of reach from across the cabin")); });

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
            if (W.bWet) Float(Far,0,0,V()->TankLitres); else { D->Trial=EReturnTrial::Standard; D->ResetTrial(); Put(FVector(-200,0,P02::StandHalf),0,0); }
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
    View(TEXT("128-glass-cabin"),FVector(-188,20,132),FVector(-188,130,132),FVector::ZeroVector,float(P02::Fov),false);
    static const struct { const TCHAR* Name; FVector Eye; } Outer[]={{TEXT("129-glass-water"),FVector(-188,380,132)},{TEXT("130-glass-water-side"),FVector(-365,307,132)},{TEXT("132-plate-close"),FVector(359,0,117)}};
    for (const auto& O:Outer)
    {
        Do([this,O]{ const FRotator R=((O.Eye.X>0?FVector(159,0,117):FVector(-188,130,132))-O.Eye).Rotation(); Float(O.Eye-FVector(0,0,P02::SwimEye),R.Yaw,R.Pitch,V()->TankLitres); });
        Wait(1);
        Do([this,O]{ Shot(O.Name); });
        Wait(.3f);
    }
    Do([this]{ D->ResetTrial(); Put(FVector(-330,0,P02::StandHalf),-8,-24); Key(EKeys::W,true); });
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
                auto* Old=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/P02/Art/MI_port_glass.MI_port_glass"));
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

int32 FReturnRoute::Ranked(const TArray<FLinearColor>& In,double Rank)
{
    TArray<int32> All;
    for (const FLinearColor& C:In) { const FColor B=C.ToFColor(true); All.Add(FMath::Max3(B.R,B.G,B.B)); }
    All.Sort();
    return All.Num() ? All[FMath::Clamp(int32(Rank*All.Num()),0,All.Num()-1)] : 0;
}

int32 FReturnRoute::Level(double X0,double Y0,double X1,double Y1,double Rank) const
{
    return Ranked(Part(X0,Y0,X1,Y1),Rank);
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
                // The thermometer is on the glass, 100 x 100 at 193, 584 of the flat faceplate. Each part of it is read where the lens shows it.
                const auto At=[&](double X0,double Y0,double X1,double Y1,double Rank){ return Ranked(Glassed(X+X0,Y+Y0,X+X1,Y+Y1),Rank); };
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
                    const double B=FMath::Max(0.,Bright(Mean(Glassed(193+14+i,584+30+j,194+14+i,585+30+j)))-.08);   // counted on the flat faceplate, read through the lens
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
    Do([this]{ D->ResetTrial(); Put(FVector(-200,0,P02::StandHalf),0,0); V()->Body=34; LastOxygen=-1; Key(EKeys::Q,true); });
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
            Put(Eye-FVector(0,0,P02::SwimEye),0,0);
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

// The four reference views of Art/Baseline/README.md, from fixed places, so that two builds can be laid side by side.
// Where one stands to use each station, and what one looks at there: the capsule's middle, and the middle of its screen or door.
FVector FReturnRoute::Spot(EPodPart Which) const
{
    switch (Which)
    {
    case EPodPart::Filter: return FVector(0,32,P02::StandHalf);
    case EPodPart::Fabricator: return FVector(-325,-40,P02::StandHalf);
    case EPodPart::Cells: return FVector(-236,0,P02::StandHalf);
    default: return FVector(-300,25,P02::StandHalf);
    }
}

FVector FReturnRoute::Sight(EPodPart Which) const
{
    switch (Which)
    {
    case EPodPart::Filter: return D->FilterFace->Bounds.Origin;
    case EPodPart::Fabricator: return D->FabricatorFace->Bounds.Origin;
    case EPodPart::Cells: return D->CellsFace->Bounds.Origin;
    default: return D->Parts[int32(EPodPart::Locker)].GetCenter();
    }
}

FVector2D FReturnRoute::OnScreen(const FVector& At) const
{
    const FVector Seen=D->Eye->GetComponentTransform().InverseTransformPosition(At);
    const double Deep=FMath::Max(Seen.X,1.)*FMath::Tan(FMath::DegreesToRadians(D->Eye->FieldOfView/2));
    return FVector2D(640+640*Seen.Y/Deep,360-640*Seen.Z/Deep);
}

double FReturnRoute::Tall(const UStaticMeshComponent* Screen,double Em,double High) const
{
    const FBox Box=Screen->Bounds.GetBox();
    const FVector Mid=Box.GetCenter();
    return (OnScreen(FVector(Mid.X,Mid.Y,Box.Min.Z)).Y-OnScreen(FVector(Mid.X,Mid.Y,Box.Max.Z)).Y)*Em/High;
}

bool FReturnRoute::Untouched() const
{
    const FReturnPod& P=D->Pod;
    return !P.Cell[0] && !P.Cell[1] && !P.bFiltering && !P.bFabricating && !P.bClimate && P.Copper==0 && P.Iron==0;
}

bool FReturnRoute::Unaware() const
{
    const FReturnPod& P=D->Pod;
    return !P.bKnowsFilter && !P.bKnowsFabricator && !P.bOpenedLocker && D->Answered==EPodPart::None;
}

int32 FReturnRoute::Machines() const
{
    int32 All=0;
    for (const TCHAR* Cue:{TEXT("Filter_Seat"),TEXT("Fabricator_Stall"),TEXT("Locker_Open"),TEXT("Locker_Close"),TEXT("Shutdown_Warning"),TEXT("Log_Open"),TEXT("Log_Close")}) All+=D->Sound->Heard(Cue);
    return All+D->Sound->Family(TEXT("Relay_"));   // the two retired relays would count as well
}

void FReturnRoute::FindBank()
{
    Bank.Reset();
    Bank.Add(D->CellsFace.Get());
    for (const TCHAR* Name:{TEXT("Cell_A"),TEXT("Cell_B")})
        for (TObjectIterator<UStaticMeshComponent> It;It;++It)
            if (It->GetWorld()==D->GetWorld() && It->GetStaticMesh() && It->GetStaticMesh()->GetName()==Name) { Bank.Add(*It); break; }
}

FString FReturnRoute::Redrawn() const
{
    const int32* N=D->Panels->Drawn;
    return FString::Printf(TEXT("%d%d%d%d"),N[UReturnPanels::Hatch]-Pictures[UReturnPanels::Hatch],N[UReturnPanels::Filter]-Pictures[UReturnPanels::Filter],
        N[UReturnPanels::Fabricator]-Pictures[UReturnPanels::Fabricator],N[UReturnPanels::Cells]-Pictures[UReturnPanels::Cells]);
}

int32 FReturnRoute::Failing() const
{
    return D->Sound->Heard(TEXT("Filter_Seat"))+D->Sound->Heard(TEXT("Fabricator_Stall"))-Faults;
}

void FReturnRoute::Rebase()
{
    for (int32 i=0;i<UReturnPanels::Faces;i++) Pictures[i]=D->Panels->Drawn[i];
    Faults=0;
    Faults=Failing();
}

void FReturnRoute::Waking()
{
    D->Trial=EReturnTrial::Standard;
    D->ResetTrial();
    D->Time=12;        // past the start-up help, which would stand in the pictures
    LastOxygen=-1;
    Rebase();
}

void FReturnRoute::Dive()
{
    Until(TEXT("take the hatch from the cabin"),10,[this]{ if (D->Place==EReturnPlace::Cabin && FaceAt(HatchPoint()) && D->bTarget && CanTap()) Tap(EKeys::E); return D->Place==EReturnPlace::Water; });
}

void FReturnRoute::Home()
{
    Until(TEXT("come home"),20,[this]{ if (D->Place==EReturnPlace::Water && FaceAt(HatchPoint()) && D->bTarget && CanTap()) Tap(EKeys::E); return D->Place==EReturnPlace::Cabin && D->Seal<=0; });
}

// A new trial before a station with the view on the roof, then down to it with the mouse or the stick.
void FReturnRoute::Post(EPodPart Which,const TCHAR* Name,bool bPad)
{
    Do([this,Which]
    {
        Waking();
        Put(Spot(Which),0,0);
        D->Aim=FRotator(60,(Sight(Which)-D->EyeAt()).Rotation().Yaw,0);
    });
    Wait(.25f);
    Do([this,Name]
    {
        Rebase();      // a page left open by the last trial has been put back by now
        Check(D->Aimed==EPodPart::None && !D->bTarget && D->Cues->Offer==EReturnOffer::None,FString::Printf(TEXT("%s: looking above it offers nothing"),Name));
    });
    Until(TEXT("look at the station"),6,[this,Which,bPad]
    {
        const FRotator R=(Sight(Which)-D->EyeAt()).Rotation();
        return bPad ? FacePad(R.Yaw,R.Pitch) : Face(R.Yaw,R.Pitch);
    });
    Do([this]{ Stick(EKeys::Gamepad_RightX,0); Stick(EKeys::Gamepad_RightY,0); });
    Wait(.15f);
}

// One thought, on the second page of the raised wrist: exactly these words, in the lines they were given in, and the page drawn from them.
// Three lines at most, in capitals, one width of letter for all of them and none squeezed below 26 px to fit the 852 px of the plate
// (UReturnDials::Step), under a title that fits there at its full 60.16 px a letter.
// Nothing on it points the way through the cabin (director, revision 3): the kit sentence is gone, wherever the diver stands or looks.
void FReturnRoute::Thinks(const TCHAR* Say,const FString& Title,const FString& Words)
{
    const UReturnDials& G=*D->Dials;
    Check(D->bWristUp && D->WristPage==1 && D->bReading && D->Headline==Title && D->Words==Words && G.Leaf==1 && G.Heading==Title && G.Lines==Words,
        FString::Printf(TEXT("the log with %s: %s / %s"),Say,*D->Headline,*D->Words.Replace(TEXT("\n"),TEXT(" / "))));
    TArray<FString> Rows;
    D->Words.ParseIntoArray(Rows,TEXT("\n"),false);
    int32 Longest=0;
    for (const FString& R:Rows) Longest=FMath::Max(Longest,R.Len());
    const float Each=UReturnDials::Step(D->Words);
    const bool bCapitals=D->Words.Equals(D->Words.ToUpper(),ESearchCase::CaseSensitive) && D->Headline.Equals(D->Headline.ToUpper(),ESearchCase::CaseSensitive);
    const bool bGuides=D->Words.Contains(TEXT("EMERGENCY KIT")) || D->Words.Contains(TEXT("PORT SIDE"));
    Check(Rows.Num()>0 && Rows.Num()<=3 && !Rows.Contains(FString()) && Each>=26 && Longest*Each<=852.01f && D->Headline.Len()*60.16f<=852 && bCapitals && !bGuides,
        FString::Printf(TEXT("the log with %s: %d lines in capitals, the longest of %d letters at %.2f px each, under a title of %d, and no way through the cabin given"),Say,Rows.Num(),Longest,Each,D->Headline.Len()));
}

// The player's own way to the log: the wrist held up, then one press to the right unless the log is the page it was left on.
void FReturnRoute::Reads()
{
    Do([this]{ Key(EKeys::Q,true); });
    Wait(.06f);
    Do([this]{ if (D->WristPage!=1) Tap(EKeys::RightMouseButton); });
    Wait(.12f);
}

// The plate lies on the wrist's screen from corner to corner, and the arms are seen through their own camera (AReturnDiver::Glass).
// With the faceplate down they are behind its glass, so the place is given as the lens shows it.
FVector2D FReturnRoute::OnWrist(double X,double Y) const
{
    FVector C[4];
    if (!D->Body->Glass(C)) return FVector2D(-1,-1);
    const double Tan=FMath::Tan(FMath::DegreesToRadians(P02::HandFov/2));
    const auto Seen=[this,Tan](const FVector& At)
    {
        const FVector In=D->Eye->GetComponentTransform().InverseTransformPosition(At);
        const double Deep=FMath::Max(In.X,1.)*Tan;
        return FVector2D(640+640*In.Y/Deep,360-640*In.Z/Deep);
    };
    // The corners go around from the upper left. Whichever way, the next one along the upper edge stands nearer its height on the screen.
    const bool bSecond=FMath::Abs(Seen(C[1]).Y-Seen(C[0]).Y)<=FMath::Abs(Seen(C[3]).Y-Seen(C[0]).Y);
    return Lensed(Seen(C[0]+(C[bSecond?1:3]-C[0])*(X/960)+(C[bSecond?3:1]-C[0])*(Y/576)),true);
}

// One line of the plate in the last picture read back: its own rows and Slack more above and below, each followed across the screen
// from X0 to X1. A row is lit when its brightest pixel has half the light of the brightest of them all. From the first lit row to the
// last, in pixels of the 1280 x 720 frame. Nothing lit: 0.
double FReturnRoute::Lettered(double X0,double X1,double Y0,double Cap,double Slack) const
{
    const double K=TakenSize.X/1280., Fine=.25;
    TArray<int32> Rows;
    int32 Most=0;
    for (double Y=Y0-Slack;Y<=Y0+Cap+Slack;Y+=Fine)
    {
        const FVector2D A=OnWrist(X0,Y)*K, B=OnWrist(X1,Y)*K;
        const int32 Count=FMath::Max(1,FMath::CeilToInt32(FVector2D::Distance(A,B)*2));
        int32 Row=0;
        for (int32 i=0;i<=Count;i++)
        {
            const FVector2D P=FMath::Lerp(A,B,double(i)/Count);
            const FIntPoint I(FMath::FloorToInt32(P.X),FMath::FloorToInt32(P.Y));
            if (I.X<0 || I.Y<0 || I.X>=TakenSize.X || I.Y>=TakenSize.Y) continue;
            const FColor C=Taken[I.Y*TakenSize.X+I.X];
            Row=FMath::Max(Row,int32(FMath::Max3(C.R,C.G,C.B)));
        }
        Rows.Add(Row);
        Most=FMath::Max(Most,Row);
    }
    int32 First=-1, Last=-1;
    for (int32 i=0;i<Rows.Num();i++) if (Most>=64 && Rows[i]*2>=Most) { if (First<0) First=i; Last=i; }
    if (First<0) return 0;
    const double Mid=(X0+X1)/2;
    return FVector2D::Distance(OnWrist(Mid,Y0-Slack+First*Fine),OnWrist(Mid,Y0-Slack+(Last+1)*Fine));
}

// The wrist's two pages and the visor's corner as delivered on 18 December, afloat on the route with the wrist held up. The pictures are for
// the eye. Each takes in the whole screen, so the visor's corner is in every one of them. Scripted with them: the one wording of the tank's
// warning on both displays at each of its stages, and how tall the log's letters stand on the screen (the floor of the clock's heading,
// letters 10.5 px tall, measured the same way and then looked for in the picture itself).
// -ReturnFrom=wrist runs this alone.
void FReturnRoute::Wrist()
{
    const FVector At(1500,0,-500);
    struct FTank { float Share; const TCHAR* Word; const TCHAR* Say; const TCHAR* Name; };
    static const FTank Tanks[]={{1,TEXT(""),TEXT("a full tank"),TEXT("W1-vitals-full")},{.2f,TEXT("O2 LOW"),TEXT("a low tank"),TEXT("W3-vitals-low")},
        {.08f,TEXT("CRITICAL"),TEXT("a critical tank"),TEXT("W4-vitals-critical")},{0,TEXT("O2 EMPTY"),TEXT("an empty tank"),TEXT("W5-vitals-empty")}};
    // The body is kept at the warmth it settles at in this water, so no arrow stands beside the thermometers until the last picture.
    const auto Settled=[this,At](float Litres){ Float(At,180,0,Litres); V()->Body=V()->TargetFor(V()->BaseWater,0); };
    Do([this,Settled]{ Settled(V()->TankLitres); D->Time=FMath::Max(D->Time,12.f); Half=V()->BaseWater; Key(EKeys::Q,true); });
    Until(TEXT("raise the wrist"),2,[this]{ return D->Raise>=1; });
    Wait(.4f);
    for (int32 i=0;i<int32(UE_ARRAY_COUNT(Tanks));i++)
    {
        const FTank T=Tanks[i];
        Do([this,T,Settled]{ Settled(V()->TankLitres*T.Share); });
        Wait(.3f);
        Do([this,T,i]
        {
            const UReturnDials& G=*D->Dials;
            Check(D->WristPage==0 && G.Leaf==0 && V()->AirStage()==i && G.Fault()==T.Word && G.Air()==T.Word,
                FString::Printf(TEXT("%s, %s L: the wrist warns \"%s\" and the visor \"%s\""),T.Say,*G.Volume(),*G.Fault(),*G.Air()));
            Shot(T.Name);
        });
        Wait(.25f);
        if (i) continue;
        // The log, while the tank is full.
        Do([this]{ Tap(EKeys::RightMouseButton); });
        Wait(.4f);
        Do([this]{ Shot(TEXT("W2-log")); });
        Wait(.25f);
        Look();
        Do([this]
        {
            const UReturnDials& G=*D->Dials;
            TArray<FString> Rows;
            G.Lines.ParseIntoArray(Rows,TEXT("\n"),false);
            const float Each=UReturnDials::Step(G.Lines);
            // As the clock's heading is measured: the height the letters are given on their plate, through the view. Then the lit rows themselves.
            const auto Laid=[this](double X,double Y,double Cap){ return FVector2D::Distance(OnWrist(X,Y),OnWrist(X,Y+Cap)); };
            double Least=1e6, LeastLit=1e6;
            FString Said;
            for (int32 k=0;k<Rows.Num();k++)
            {
                const double Wide=Rows[k].Len()*Each, Y=284+68*k, High=Laid(54+Wide/2,Y,30), Lit=Lettered(54,54+Wide,Y,30,15);
                Least=FMath::Min(Least,High);
                LeastLit=FMath::Min(LeastLit,Lit);
                Said+=FString::Printf(TEXT("%s%.1f (lit %.1f)"),k?TEXT(", "):TEXT(""),High,Lit);
            }
            const double Wide=G.Heading.Len()*FMath::Min(60.16,852./FMath::Max(G.Heading.Len(),1));
            const double Title=Laid(54+Wide/2,152,64), TitleLit=Lettered(54,54+Wide,152,64,24);
            const FVector2D A=OnWrist(0,0), B=OnWrist(960,0), C=OnWrist(960,576), E=OnWrist(0,576);
            Note(FString::Printf(TEXT("wrist  the plate stands at %.0f %.0f, %.0f %.0f, %.0f %.0f, %.0f %.0f of the 1280 x 720 frame, read back at %d x %d. Letters of the log's lines: %s px tall. Of its title: %.1f (lit %.1f)"),
                A.X,A.Y,B.X,B.Y,C.X,C.Y,E.X,E.Y,TakenSize.X,TakenSize.Y,*Said,Title,TitleLit));
            Check(D->bReading && G.Leaf==1 && Rows.Num()>0 && Least>=10.5 && FMath::Abs(LeastLit-Least)<3 && FMath::Abs(TitleLit-Title)<4,
                FString::Printf(TEXT("the log on the raised wrist at %d x %d: the letters of its lines stand %.1f px tall at the least, 10.5 asked for (lit in the picture over %.1f px), those of its title %.1f (lit over %.1f)"),
                    TakenSize.X,TakenSize.Y,Least,LeastLit,Title,TitleLit));
            Tap(EKeys::LeftMouseButton);
        });
        Wait(.2f);
    }
    // Cold and still cooling, by about three degrees a minute: the temperature's word on the visor, and the arrows beside both thermometers.
    // A calm view keeps them lit for the picture.
    Do([this,At]{ Float(At,180,0,V()->TankLitres); V()->BaseWater=-18; V()->Body=34.3f; D->Comfort=1; });
    Run(2.5f,[this](float){ V()->Body-=.03f*Dt; });
    Do([this]
    {
        const UReturnDials& G=*D->Dials;
        Note(FString::Printf(TEXT("wrist  cold at %.2f degrees: the visor says \"%s\", %d arrows %s, the column ends at %.1f"),V()->Body,*G.Heat(),G.Speed,G.Trend<0?TEXT("down"):G.Trend>0?TEXT("up"):TEXT("hidden"),G.Cap()));
        Shot(TEXT("W6-cold-arrows"));
    });
    Wait(.3f);
    Do([this]{ Key(EKeys::Q,false); D->Comfort=0; V()->BaseWater=float(Half); D->ResetTrial(); });
    Wait(.2f);
}

// bBehind: the place is of something behind the glass, the sea or the arms, worked out for flat glass and the eye's usual width of view. It
// goes through the lens (UReturnVisor::Through). Otherwise it is a mark on the glass, which keeps the slight curve of the study (Bent).
FVector2D FReturnRoute::Lensed(const FVector2D& Place,bool bBehind) const
{
    const FVector2D Frame(1280,720);
    return D->Seal<1 ? Place : (bBehind ? D->Visor->Through(Place/Frame) : D->Visor->Bent(Place/Frame))*Frame;
}

// Its corners, the middles of its sides and its own middle: a straight side bows through the lens.
FBox2D FReturnRoute::LensedBox(double X0,double Y0,double X1,double Y1,bool bBehind) const
{
    FBox2D Box(ForceInit);
    for (int32 j=0;j<3;j++) for (int32 i=0;i<3;i++) Box+=Lensed(FVector2D(FMath::Lerp(X0,X1,i/2.),FMath::Lerp(Y0,Y1,j/2.)),bBehind);
    return Box;
}

// With flat glass, or the faceplate away, these are the very pixels Part gives for the same part of the frame.
TArray<FLinearColor> FReturnRoute::Glassed(double X0,double Y0,double X1,double Y1) const
{
    const double K=TakenSize.X/1280.;
    TArray<FLinearColor> Out;
    for (int32 Y=FMath::Max(0,int32(Y0/720*TakenSize.Y));Y<FMath::Min(TakenSize.Y,int32(Y1/720*TakenSize.Y));Y++)
        for (int32 X=FMath::Max(0,int32(X0/1280*TakenSize.X));X<FMath::Min(TakenSize.X,int32(X1/1280*TakenSize.X));X++)
        {
            const FVector2D P=Lensed(FVector2D(X+.5,Y+.5)/K)*K;
            const FIntPoint I(FMath::Clamp(FMath::FloorToInt32(P.X),0,TakenSize.X-1),FMath::Clamp(FMath::FloorToInt32(P.Y),0,TakenSize.Y-1));
            Out.Add(FLinearColor(Taken[I.Y*TakenSize.X+I.X]));
        }
    return Out;
}

double FReturnRoute::Tone8(const TArray<FColor>& In,const FVector2D& At) const
{
    const double K=TakenSize.X/1280., X=At.X*K-.5, Y=At.Y*K-.5;
    const int32 I=FMath::FloorToInt32(X), J=FMath::FloorToInt32(Y);
    if (I<0 || J<0 || I+1>=TakenSize.X || J+1>=TakenSize.Y || In.Num()<TakenSize.X*TakenSize.Y) return 0;
    const auto Of=[this,&In](int32 x,int32 y){ const FColor C=In[y*TakenSize.X+x]; return double(FMath::Max3(C.R,C.G,C.B)); };
    return FMath::Lerp(FMath::Lerp(Of(I,J),Of(I+1,J),X-I),FMath::Lerp(Of(I,J+1),Of(I+1,J+1),X-I),Y-J);
}

// A stroke of the instruments carries the raster of its screen, so its light is not even across it. Its middle is taken as the middle of
// all the light along the way that stands above half of the brightest, counted from the ground beside the stroke.
double FReturnRoute::Crossed(const TArray<FColor>& In,const FVector2D& At,const FVector2D& Way,double Reach) const
{
    const double Fine=.25;
    const int32 N=FMath::RoundToInt32(Reach/Fine);
    TArray<double> Row;
    Row.SetNum(2*N+1);
    double Best=0, Least=255;
    for (int32 i=0;i<=2*N;i++)
    {
        Row[i]=Tone8(In,At+Way*((i-N)*Fine));
        Best=FMath::Max(Best,Row[i]);
        Least=FMath::Min(Least,Row[i]);
    }
    if (Best-Least<40) return 1e6;
    const double Midway=(Best+Least)/2;
    double Weight=0, Lever=0;
    for (int32 i=0;i<=2*N;i++)
    {
        const double W=FMath::Max(0.,Row[i]-Midway);
        Weight+=W;
        Lever+=W*(i-N);
    }
    return Lever/Weight*Fine;
}

// Of the light that stands above half of the brightest pixel, counted from what half of the square is no brighter than.
FVector2D FReturnRoute::Blob(const TArray<FColor>& In,const FVector2D& Mid,double Reach) const
{
    const FVector2D None(-1e6,-1e6);
    const double K=TakenSize.X/1280.;
    const int32 X0=FMath::Max(0,FMath::FloorToInt32((Mid.X-Reach)*K)), X1=FMath::Min(TakenSize.X-1,FMath::FloorToInt32((Mid.X+Reach)*K));
    const int32 Y0=FMath::Max(0,FMath::FloorToInt32((Mid.Y-Reach)*K)), Y1=FMath::Min(TakenSize.Y-1,FMath::FloorToInt32((Mid.Y+Reach)*K));
    if (In.Num()<TakenSize.X*TakenSize.Y) return None;
    TArray<int32> All;
    for (int32 Y=Y0;Y<=Y1;Y++) for (int32 X=X0;X<=X1;X++) { const FColor C=In[Y*TakenSize.X+X]; All.Add(FMath::Max3(C.R,C.G,C.B)); }
    if (All.Num()<16) return None;
    TArray<int32> Sorted=All;
    Sorted.Sort();
    const double Ground=Sorted[Sorted.Num()/2], Most=Sorted.Last(), Floor=(Ground+Most)/2;
    if (Most-Ground<30) return None;
    FVector2D Lever=FVector2D::ZeroVector;
    double Weight=0;
    int32 n=0;
    for (int32 Y=Y0;Y<=Y1;Y++) for (int32 X=X0;X<=X1;X++)
    {
        const double W=FMath::Max(0.,All[n++]-Floor);
        Weight+=W;
        Lever+=FVector2D(X+.5,Y+.5)*W;
    }
    return Lever/Weight/K;
}

double FReturnRoute::Differs(const TArray<FColor>& A,const TArray<FColor>& B,double X0,double Y0,double X1,double Y1) const
{
    const double K=TakenSize.X/1280.;
    if (A.Num()!=B.Num() || A.Num()<TakenSize.X*TakenSize.Y) return 255;
    double All=0;
    int32 Count=0;
    for (int32 Y=FMath::Max(0,int32(Y0*K));Y<FMath::Min(TakenSize.Y,int32(Y1*K));Y++)
        for (int32 X=FMath::Max(0,int32(X0*K));X<FMath::Min(TakenSize.X,int32(X1*K));X++)
        {
            const FColor P=A[Y*TakenSize.X+X], Q=B[Y*TakenSize.X+X];
            All+=FMath::Abs(int32(FMath::Max3(P.R,P.G,P.B))-int32(FMath::Max3(Q.R,Q.G,Q.B)));
            Count++;
        }
    return Count ? All/Count : 255;
}

// The faceplate's curve, against flat glass (UReturnVisor::Curve set to nothing, which both the picture and the marks on the glass follow in
// the next frame). Six pictures for the eye: cold water with a critical tank through the lens and flat, the hatch from below on the way
// home through the lens and flat, the raised wrist through the lens, and the cabin with the faceplate away. Scripted with them, because no
// playtest can measure it: (a) the instruments stand where Bent puts them, (b) the sea stands where the lens's own rule (Through) puts it,
// (c) the middle of the view keeps its place and size, (d) with the faceplate away nothing is bent, (e) frost still reaches the edge of
// the glass in its upper corners. Each view is held still and quiet (no sway, no pulse, no call of the pod) so two pictures of it differ by
// the glass alone. What two pictures through the same glass differ by anyway is measured with them, and allowed for.
// -ReturnFrom=lens runs this alone.
void FReturnRoute::Lens()
{
    struct FKeep
    {
        FVector2D Bow=FVector2D::ZeroVector, Bowed=FVector2D::ZeroVector;   // the lens and the curve of the marks as the game has them
        TArray<FColor> Seen[4][2], Again[4];               // cold water, the same warm, the hatch, the cabin: through the lens, with flat glass, and through the lens once more
        double Arc[2][5]={{0,0,0,0,0},{0,0,0,0,0}};        // px from the tank arc's place outward to where it is found, at five places around it
        FVector2D Lamp[2][2], Meant[2][2], Shown[2][2];    // each recovery lamp: by the game's projection, where the glass should show it, and where its light is
        bool bOffered[2]={false,false}, bAway[2]={false,false};
        FString Said;
    };
    const TSharedRef<FKeep> S=MakeShared<FKeep>();
    const FVector Out(1500,0,-500);
    // One view twice: through the lens, then with flat glass. Each is photographed if it has a name, read back, and measured while its glass stands.
    const auto Both=[this,S](int32 Which,const TCHAR* Curved,const TCHAR* Plane,bool bAgain,TFunction<void(int32)> Measure)
    {
        for (int32 g=0;g<(bAgain?3:2);g++)
        {
            Do([this,S,g]{ D->Visor->Curve=g==1?FVector2D::ZeroVector:S->Bow; D->Visor->Mark=g==1?FVector2D::ZeroVector:S->Bowed; });
            Wait(.12f);
            const TCHAR* Name=g==0?Curved:g==1?Plane:nullptr;
            if (Name) { Do([this,Name]{ Shot(Name); }); Wait(.2f); }
            Look();
            Do([this,S,Which,g,Measure]{ (g==2?S->Again[Which]:S->Seen[Which][g])=Taken; if (g<2 && Measure) Measure(g); });
        }
        Do([this,S]{ D->Visor->Curve=S->Bow; D->Visor->Mark=S->Bowed; });
    };
    const auto Quiet=[this]{ D->Sound->SinceBeacon=2.3f; };   // the trace has faded and the next call is two seconds off

    // Cold, on the last of the tank: frost, COLD and the reversed CRITICAL.
    Do([this,S,Out,Quiet]
    {
        S->Bow=D->Visor->Curve;
        S->Bowed=D->Visor->Mark;
        Float(Out,180,0,V()->TankLitres*.08f);
        V()->Body=33;
        D->Time=FMath::Max(D->Time,12.f);
        D->Comfort=2;
        Quiet();
        if (!D->Beam->IsVisible()) Tap(EKeys::F);
    });
    Wait(1);
    Both(0,TEXT("L1-water-curved"),TEXT("L2-water-flat"),false,[this](int32 g)
    {
        if (g) return;
        const UReturnDials& G=*D->Dials;
        Note(FString::Printf(TEXT("lens  the view is taken from %.3f half heights further out at the rim, in a band %.3f half heights wide that begins from nothing (corners %.3f, rim %.3f in, colours part by %.2f), unbent inside it. Cold water: faceplate %.0f%% down, lamp %s, frost %.0f%%, the visor says \"%s\" and \"%s\", read back at %d x %d"),
            D->Visor->Curve.X,D->Visor->Curve.Y,D->Visor->Edge.X,D->Visor->Edge.Y,D->Visor->Edge.Z,D->Seal*100,D->Beam->IsVisible()?TEXT("on"):TEXT("off"),V()->Frost()*100,*G.Air(),*G.Heat(),TakenSize.X,TakenSize.Y));
    });
    // The same view, warm and on a full tank: the whole arc of the tank is lit, and whatever differs from the cold pictures is frost.
    Do([this,Out,Quiet]{ Float(Out,180,0,V()->TankLitres); Quiet(); });
    Wait(.3f);
    Both(1,nullptr,nullptr,false,[this,S](int32 g)
    {
        // The arc as Dials.cpp draws it: about 128, 648.5 of the flat frame, 56.5 across and 57 up and down, 4.5 thick. Crossed from inside outward.
        static const float Around[]={270,315,0,45,90};
        for (int32 i=0;i<5;i++)
        {
            const FVector2D Spoke=Pen::Turn(Around[i]), Flat=FVector2D(128,648.5)+Spoke*FVector2D(56.5,57), Here=Lensed(Flat);
            S->Arc[g][i]=Crossed(Taken,Here,(Lensed(Flat+Spoke)-Here).GetSafeNormal(),8);
        }
        if (g) return;
        // And the thermometer as the arrows' checks read it: the lit column against the empty tube above its cap.
        const double X=193, Y=584, Cap=D->Dials->Cap();
        S->Said=FString::Printf(TEXT("the thermometer's column reads %d over the empty tube's %d"),Ranked(Glassed(X+48,Y+Cap+3,X+52,Y+86),.6),Ranked(Glassed(X+48,Y+16,X+52,Y+Cap-9),.5));
    });
    Do([this,S]
    {
        double Most[2]={0,0}, Moved[2]={1e6,0};
        FString Each[2];
        for (int32 g=0;g<2;g++) for (int32 i=0;i<5;i++)
        {
            Most[g]=FMath::Max(Most[g],FMath::Abs(S->Arc[g][i]));
            Each[g]+=FString::Printf(TEXT("%s%+.2f"),i?TEXT(" "):TEXT(""),S->Arc[g][i]);
        }
        static const float Around[]={270,315,0,45,90};
        for (float A:Around)
        {
            const FVector2D Flat=FVector2D(128,648.5)+Pen::Turn(A)*FVector2D(56.5,57);
            const double Far=FVector2D::Distance(Lensed(Flat),Flat);
            Moved[0]=FMath::Min(Moved[0],Far);
            Moved[1]=FMath::Max(Moved[1],Far);
        }
        Check(Most[0]<=2 && Most[1]<=2 && Moved[0]>5,FString::Printf(TEXT("the lens, the tank's arc at its left, upper left, top, upper right and right: through the lens it is found %s px outward of where Bent puts it, which is %.1f to %.1f px from its flat place. With flat glass %s px from the flat place. And %s"),
            *Each[0],Moved[0],Moved[1],*Each[1],*S->Said));

        // Frost. A pixel has it where the cold picture is brighter than the warm one. Lines run in from the edge of the frame near the upper
        // corners, 40 px deep: down from the top at six places, in from either side at three heights. Where flat glass shows frost all the
        // way, the longest stretch without it through the lens is counted. Frost is on the glass and goes through its band (M_Pane), which
        // takes it from further out near the rim and carries it on beyond its own edge, folded back.
        const double K=TakenSize.X/1280.;
        const double Squeeze=1;   // the band takes frost from further out and carries it on beyond its edge, so it is as deep through the lens as flat
        const auto Bare=[this,S,K,Squeeze](int32 g,const FVector2D& From,const FVector2D& Way)
        {
            int32 Longest=0, Now=0;
            for (int32 d=0;d<int32(40*K/(g?1:Squeeze));d++)
            {
                const FVector2D P=From*K+Way*(d+.5);
                const int32 n=FMath::Clamp(int32(P.Y),0,TakenSize.Y-1)*TakenSize.X+FMath::Clamp(int32(P.X),0,TakenSize.X-1);
                if (!S->Seen[0][g].IsValidIndex(n) || !S->Seen[1][g].IsValidIndex(n)) return 99.;
                const FColor C=S->Seen[0][g][n], W=S->Seen[1][g][n];
                Now=int32(FMath::Max3(C.R,C.G,C.B))-int32(FMath::Max3(W.R,W.G,W.B))>12 ? 0 : Now+1;
                Longest=FMath::Max(Longest,Now);
            }
            return Longest/K;
        };
        int32 Usable=0;
        double Worst2=0;
        FString Runs[2];
        const auto Line=[&](const FVector2D& From,const FVector2D& Way)
        {
            const double Level2=Bare(1,From,Way), Through2=Bare(0,From,Way);
            Runs[1]+=FString::Printf(TEXT(" %.0f"),Level2);
            Runs[0]+=FString::Printf(TEXT(" %.0f"),Through2);
            if (Level2>0) return;
            Usable++;
            Worst2=FMath::Max(Worst2,Through2);
        };
        for (double X:{40.,90.,150.,1130.,1190.,1240.}) Line(FVector2D(X,0),FVector2D(0,1));
        for (double Y:{40.,90.,150.}) { Line(FVector2D(0,Y),FVector2D(1,0)); Line(FVector2D(1280,Y),FVector2D(-1,0)); }
        // 6 px allowed. With the thin band (.036 and .05) the fold beyond the edge shows only the outermost 13 px of the frost picture a second
        // time, and that picture has holes of its own there. 5 px measured at the upper left, under the helmet's rim. A bare edge is 13 px and more.
        Check(Usable>=6 && Worst2<=6,FString::Printf(TEXT("the lens, frost in the upper corners: on %d of 12 lines flat glass shows frost from the edge of the frame 40 px in without a break, and through the lens the longest break on those is %.0f px. Breaks on every line, flat:%s, through the lens:%s"),
            Usable,Worst2,*Runs[1],*Runs[0]));
    });

    // The pod's two recovery lamps, turned up and to the right until they stand in the band along the top rim, where the lens draws the sea
    // in: the first shown four tenths of the band's width into it, a little more than one half height right of the middle. With Curve at
    // .1 and .139 that is about 5 px in from its flat place, which is about 37 px below the top of the flat view. Nearer the rim the bend
    // is greater, but the flat place would lie under the rim, where flat glass cannot show the lamp to measure the projection by. The
    // second lamp stands lower and is drawn in less.
    Do([this,Out,Quiet]
    {
        const FVector Eye=Out+FVector(0,0,P02::SwimEye), Mid(90,0,-82);
        const double Tall=FMath::Tan(FMath::DegreesToRadians(P02::Fov/2.))*9/16;   // the tangent of half the height of the view
        const double Up=(1-D->Visor->Edge.Y-.61*D->Visor->Curve.Y+D->Visor->Curve.X*.152)*Tall;
        FRotator Turn=(Mid-Eye).Rotation();
        for (int32 i=0;i<8;i++)
        {
            const FVector In=Turn.UnrotateVector(Mid-Eye);   // ahead, right, up
            Turn.Yaw+=FMath::RadiansToDegrees(FMath::Atan(In.Y/In.X)-FMath::Atan(Tall));
            Turn.Pitch+=FMath::RadiansToDegrees(FMath::Atan(In.Z/In.X)-FMath::Atan(Up));
        }
        Put(Out,Turn.Yaw,Turn.Pitch);
        Quiet();
    });
    Wait(.5f);
    Both(1,nullptr,nullptr,false,[this,S](int32 g)
    {
        FVector2D Size(1280,720);
        if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(Size);
        for (int32 s=0;s<2;s++)
        {
            FVector2D P(-1e6,-1e6);
            PC->ProjectWorldLocationToScreen(FVector(90,s?66:-66,-82),P);   // where AReturnDiver::Cloud tells the visor they are
            // The camera is opened for the lens just now. Where the lamp would stand at the eye's usual width, and where the lens then shows it.
            const double Opened=FMath::Tan(FMath::DegreesToRadians(D->Eye->FieldOfView/2))/FMath::Tan(FMath::DegreesToRadians(P02::Fov/2.));
            S->Lamp[g][s]=(P*1280/Size.X-FVector2D(640,360))*Opened+FVector2D(640,360);
            S->Meant[g][s]=Lensed(S->Lamp[g][s],true);
            S->Shown[g][s]=Blob(Taken,S->Meant[g][s],22);
        }
    });
    Do([this,S]
    {
        double Most=0, Least=1e6;
        // With the thin band a lamp deep enough in it to be moved has its flat place under the helmet's rim (14 px from the top measured), where
        // flat glass cannot show it. Such a lamp is measured through the lens only.
        for (int32 g=0;g<2;g++) for (int32 s=0;s<2;s++) if (g==0 || S->Lamp[0][s].Y>=24) Most=FMath::Max(Most,FVector2D::Distance(S->Shown[g][s],S->Meant[g][s]));
        Least=0;
        for (int32 s=0;s<2;s++) Least=FMath::Max(Least,FVector2D::Distance(S->Meant[0][s],S->Lamp[0][s]));   // the one deeper in the band
        const auto Off=[S](int32 g,int32 s){ const FVector2D O=S->Shown[g][s]-S->Meant[g][s]; return O.Size()>1e4 ? FString(TEXT("not found")) : FString::Printf(TEXT("%+.2f %+.2f"),O.X,O.Y); };
        // With the thin band of .036 and .05 the lamp is drawn in by about 2 px (5 px with .1 and .139), so the least asked is 1.
        Check(Most<=3 && Least>1,FString::Printf(TEXT("the lens, the sea: with flat glass the recovery lamps would stand at %.1f %.1f and %.1f %.1f of the frame, and the lens draws them in by %.1f and %.1f px. Through the lens their light is found %s and %s px from where its rule puts them, with flat glass %s and %s px from the projection"),
            S->Lamp[0][0].X,S->Lamp[0][0].Y,S->Lamp[0][1].X,S->Lamp[0][1].Y,FVector2D::Distance(S->Meant[0][0],S->Lamp[0][0]),FVector2D::Distance(S->Meant[0][1],S->Lamp[0][1]),*Off(0,0),*Off(0,1),*Off(1,0),*Off(1,1)));
    });

    // Home: the hatch from below, with its prompt at the aim and the straight sides of the trunk out toward the edges.
    Do([this,Quiet]{ Float(FVector(-70,0,-225-P02::SwimEye),0,0,V()->TankLitres); D->Aim=(FVector(0,0,-40)-D->EyeAt()).Rotation(); Quiet(); });
    Wait(1);
    Both(2,TEXT("L3-pod-curved"),TEXT("L4-pod-flat"),true,[this,S](int32 g){ S->bOffered[g]=D->Cues->Offer==EReturnOffer::Enter; });
    Do([this,S]
    {
        // The mark at the aim, the key and its word below it, and a strip 8 px wide along each centre line, clear of the trace. Beside them,
        // like strips 40 px in from the left and from the top, in the band along the rim where the lens does move the picture.
        struct FPart { const TCHAR* Name; double X0, Y0, X1, Y1; };
        static const FPart Parts[]={{TEXT("the mark at the aim"),620,340,660,380},{TEXT("the key and its word"),570,385,710,425},{TEXT("the upright centre line in the flat middle"),636,215,644,505},{TEXT("the level centre line in the flat middle"),370,356,910,364},
            {TEXT("an upright line in the band at the left"),36,120,44,600},{TEXT("a level line in the band at the top"),160,36,1120,44}};
        bool bSame=true;
        FString Each;
        for (int32 i=0;i<6;i++)
        {
            const FPart& P=Parts[i];
            const double Glass=Differs(S->Seen[2][0],S->Seen[2][1],P.X0,P.Y0,P.X1,P.Y1), Noise=Differs(S->Seen[2][0],S->Again[2],P.X0,P.Y0,P.X1,P.Y1);
            // 2 of 255 allowed: the middle is drawn from a wider picture, so the scene behind the mark is a little softer through the lens
            // (1.2 measured with the cameras opened by .4). A mark out of its place differs by tens.
            if (i<2) bSame&=Glass<=Noise+2;
            Each+=FString::Printf(TEXT("%s%s %.2f (%.2f)"),i==2?TEXT(". Told only, the middle being drawn from a wider picture: "):i?TEXT(", "):TEXT(""),P.Name,Glass,Noise);
        }
        // The lit hatch leaves above stand in the flat middle. Four marks on them tell the place and the size of the middle of the view: their
        // two pale bars by height, the dark seam between the leaves and the end of the light at the right by their place across.
        double Mark[2][4]={{0,0,0,0},{0,0,0,0}};
        for (int32 g=0;g<2;g++)
        {
            const TArray<FColor>& Seen=S->Seen[2][g];
            // Places are given in pixels of the 1280 x 720 frame. A larger picture (the game run full screen) is read at the matching pixel.
            const int32 Wide=TakenSize.X, Fine=FMath::Max(TakenSize.X/1280,1);
            const auto Lit=[&Seen,Wide,Fine](int32 X0,int32 X1,int32 Y0,int32 Y1)
            {
                double Sum=0;
                for (int32 y=Y0;y<Y1;y++) for (int32 x=X0;x<X1;x++) if (Seen.IsValidIndex(y*Fine*Wide+x*Fine)) { const FColor C=Seen[y*Fine*Wide+x*Fine]; Sum+=C.R+C.G+C.B; }
                return Sum;
            };
            // Where along From to To the light of a strip is gathered: the strip's own light for a bar, what it lacks for the seam.
            const auto Middle=[&Lit](bool bAcross,int32 From,int32 To,int32 A0,int32 A1,bool bDark)
            {
                TArray<double> Line;
                for (int32 i=From;i<To;i++) Line.Add(bAcross?Lit(i,i+1,A0,A1):Lit(A0,A1,i,i+1));
                int32 Best=0;
                for (int32 i=1;i<Line.Num();i++) if (bDark?Line[i]<Line[Best]:Line[i]>Line[Best]) Best=i;
                const double Edge=bDark?FMath::Max(Line):FMath::Min(Line);
                double Sum=0, Weight=0;
                for (int32 i=FMath::Max(Best-5,0);i<=FMath::Min(Best+5,Line.Num()-1);i++) { const double W=FMath::Abs(Line[i]-Edge); Sum+=W*(From+i+.5); Weight+=W; }
                return Weight>0?Sum/Weight:0.;
            };
            Mark[g][0]=Middle(false,315,360,560,620,false);
            Mark[g][1]=Middle(false,375,420,560,620,false);
            Mark[g][2]=Middle(true,610,670,FMath::RoundToInt32(Mark[g][0])-2,FMath::RoundToInt32(Mark[g][0])+3,true);
            double Row[200], Most=0;
            for (int32 x=0;x<200;x++) { Row[x]=Lit(640+x,641+x,290,310); Most=FMath::Max(Most,Row[x]); }
            int32 b=198;
            while (b>1 && Row[b]<Most/2) b--;
            Mark[g][3]=640+b+(Row[b]-Most/2)/FMath::Max(Row[b]-Row[b+1],1e-6);
        }
        bool bPlaced=Mark[1][1]-Mark[1][0]>30 && Mark[1][3]-Mark[1][2]>50;
        for (int32 i=0;i<4;i++) bPlaced&=FMath::Abs(Mark[0][i]-Mark[1][i])<=2;
        Check(S->bOffered[0] && S->bOffered[1] && bSame && bPlaced,FString::Printf(TEXT("the lens, the middle of the view under the hatch with ENTER POD at the aim: the hatch's two bars stand %.1f and %.1f px down, its seam %.1f and the end of its light %.1f px across through the lens, and %.1f, %.1f, %.1f and %.1f with flat glass, each within 2 px. The mark and the prompt differ between the two, of 255, by no more than two pictures through the lens do (in brackets) and 2 more. %s"),Mark[0][0],Mark[0][1],Mark[0][2],Mark[0][3],Mark[1][0],Mark[1][1],Mark[1][2],Mark[1][3],*Each));
    });

    // The wrist, raised on its first page.
    Do([this,Out]{ Float(Out,180,0,V()->TankLitres); Key(EKeys::Q,true); });
    Until(TEXT("raise the wrist"),2,[this]{ return D->Raise>=1; });
    Wait(.4f);
    Do([this]{ Note(FString::Printf(TEXT("lens  the wrist is up on page %d"),D->WristPage+1)); Shot(TEXT("L5-wrist-curved")); });
    Wait(.25f);
    Do([this]{ Key(EKeys::Q,false); });

    // The cabin on waking, faceplate away: the lens is in the glass, so nothing is bent whatever the curve is set to.
    Do([this]{ Waking(); });
    Wait(1.2f);
    Both(3,TEXT("L6-cabin"),nullptr,true,[this,S](int32 g){ S->bAway[g]=D->Place==EReturnPlace::Cabin && D->Seal<=0; });
    Do([this,S]
    {
        // Near each corner, where the lens would move the picture most, and across the whole of it.
        struct FPart { const TCHAR* Name; double X0, Y0, X1, Y1; };
        static const FPart Parts[]={{TEXT("upper left"),40,40,140,140},{TEXT("upper right"),1140,40,1240,140},{TEXT("lower left"),40,580,140,680},{TEXT("lower right"),1140,580,1240,680},{TEXT("the whole frame"),0,0,1280,720}};
        bool bSame=true;
        FString Each;
        for (const FPart& P:Parts)
        {
            const double Glass=Differs(S->Seen[3][0],S->Seen[3][1],P.X0,P.Y0,P.X1,P.Y1), Noise=Differs(S->Seen[3][0],S->Again[3],P.X0,P.Y0,P.X1,P.Y1);
            bSame&=Glass<=Noise+1;
            Each+=FString::Printf(TEXT("%s%s %.2f (%.2f)"),Each.IsEmpty()?TEXT(""):TEXT(", "),P.Name,Glass,Noise);
        }
        Check(S->bAway[0] && S->bAway[1] && bSame,FString::Printf(TEXT("the lens, faceplate away in the cabin: with the curve as set and with none the picture differs, of 255, by no more than two pictures with the curve as set do (in brackets) and 1 more. %s"),*Each));
    });
    Do([this,S]{ D->Visor->Curve=S->Bow; D->Visor->Mark=S->Bowed; D->Comfort=0; D->ResetTrial(); });
    Wait(.2f);
}

TArray<int32> FReturnRoute::Plated(double X0,double Y0,double X1,double Y1) const
{
    const FBox Box=D->ClockFace->Bounds.GetBox();
    const FVector Size=Box.GetSize();
    const double K=TakenSize.X/1280.;
    const FVector2D A=OnScreen(FVector(Box.Min.X,Box.Min.Y+Size.Y*X0/1080,Box.Max.Z-Size.Z*Y0/336))*K, B=OnScreen(FVector(Box.Min.X,Box.Min.Y+Size.Y*X1/1080,Box.Max.Z-Size.Z*Y1/336))*K;
    TArray<int32> Out;
    for (int32 Y=FMath::Max(0,FMath::CeilToInt32(A.Y));Y<FMath::Min(TakenSize.Y,FMath::FloorToInt32(B.Y));Y++)
        for (int32 X=FMath::Max(0,FMath::CeilToInt32(A.X));X<FMath::Min(TakenSize.X,FMath::FloorToInt32(B.X));X++) Out.Add(Y*TakenSize.X+X);
    return Out;
}

TArray<int32> FReturnRoute::Brightest(TArray<int32> Of,double Keep) const
{
    Of.Sort([this](int32 A,int32 B){ const FColor P=Taken[A], Q=Taken[B]; return FMath::Max3(P.R,P.G,P.B)>FMath::Max3(Q.R,Q.G,Q.B); });
    Of.SetNum(FMath::Max(1,int32(Of.Num()*Keep)));
    return Of;
}

double FReturnRoute::Reading(const TArray<FColor>& In,const TArray<int32>& Of) const
{
    double Sum8=0;
    for (int32 i:Of) if (In.IsValidIndex(i)) Sum8+=FMath::Max3(In[i].R,In[i].G,In[i].B);
    return Sum8/FMath::Max(Of.Num(),1);
}

// For choosing the flash of the last five minutes: the countdown held at one share of its light after another, and what the screen then
// shows of it, as the 8-bit values a player's monitor is sent. The clock stands at 00:04:55 under PWR CUT, the heading the flash is seen with.
// The same pixels are read at every share: the brightest fifth of the row of digits at full light (their lit cores), the brightest fifth of
// the heading's row (07 and the lit block PWR CUT stands in), and the bare face to the right of the heading. Each is read twice, .4 s apart,
// to show that the picture had settled. Contrast is that of the wake check: the brightest tenth of the digits' row against its darkest.
void FReturnRoute::Curve()
{
    static const float Shares[]={1,.62f,.45f,.32f,.22f,.15f,.10f,.07f,.05f,.035f,.025f};
    // Mean of the brightest channel, then of red, green and blue, of 255.
    const auto Reads=[this](const TArray<int32>& Of)
    {
        double Most=0, R=0, G=0, B=0;
        for (int32 i:Of) { const FColor C=Taken[i]; Most+=FMath::Max3(C.R,C.G,C.B); R+=C.R; G+=C.G; B+=C.B; }
        const double N=FMath::Max(Of.Num(),1);
        return FString::Printf(TEXT("%5.1f (%5.1f %5.1f %5.1f)"),Most/N,R/N,G/N,B/N);
    };
    Do([this]{ Waking(); D->Pod.Left=295; D->Pod.Cell[0]=D->Pod.Cell[1]=true; D->TestClock=1; });
    Wait(1.5f);
    for (int32 i=0;i<int32(UE_ARRAY_COUNT(Shares));i++)
    {
        const float Light=Shares[i];
        Do([this,Light]{ D->TestClock=Light; });
        Wait(.7f);
        Look();
        Do([this,i,Reads]
        {
            if (!i)
            {
                CurveStrip=Plated(40,136,1046,312);
                CurveDigits=Brightest(CurveStrip,.2);
                CurveHeading=Brightest(Plated(30,12,800,120),.2);
                CurveGround=Plated(860,30,1040,105);
                Note(FString::Printf(TEXT("curve  at %s under its third heading, light as set and not as the clock says. Read: %d pixels of lit digits, %d of lit heading, %d of bare face, of a row of digits of %d. Values of 255: brightest channel (red green blue)"),
                    *D->Pod.Clock(),CurveDigits.Num(),CurveHeading.Num(),CurveGround.Num(),CurveStrip.Num()));
            }
            CurveSaid=Reads(CurveDigits);
        });
        Wait(.4f);
        Look();
        Do([this,Light,Reads]
        {
            TArray<FLinearColor> Row;
            for (int32 k:CurveStrip) Row.Add(FLinearColor(Taken[k]));
            const double C=Row.Num() ? (Share(Row,.9)+.05)/(Share(Row,.1)+.05) : 0;
            Note(FString::Printf(TEXT("curve  light %.3f (in the game %.3f): digits %s, .4 s earlier %s | heading %s | bare face %s | contrast %.1f"),Light,D->ClockLight,*Reads(CurveDigits),*CurveSaid,*Reads(CurveHeading),*Reads(CurveGround),C));
            Shot(*FString::Printf(TEXT("clock-%04d"),FMath::RoundToInt(Light*1000)));
        });
        Wait(.3f);
    }
    Do([this]{ D->TestClock=-1; D->ResetTrial(); });
    Wait(.2f);
}

// The eight corners of the screen's box, through the player's own view. Nothing if one of them is behind the eye.
FBox2D FReturnRoute::Outline(const FBox& Face) const
{
    FVector2D Size(1280,720);
    if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(Size);
    FVector Corner[8];
    Face.GetVertices(Corner);
    FBox2D Seen(ForceInit);
    for (const FVector& C:Corner)
    {
        FVector2D P;
        if (!PC->ProjectWorldLocationToScreen(C,P)) return FBox2D(ForceInit);
        Seen+=(P-Size/2)*720/Size.Y;
    }
    return Seen;
}

// Art/Cabin/README.md, 4: on a lit screen the key and INSPECT stand together clear of the screen as it is seen, 12 px from it: below, or
// above, or to a side, wherever the row (61 x 15 to either side of its middle, with its dark bed) stays 8 px inside the frame.
// Call it with the view at rest: the row is placed from the view of the frame before.
void FReturnRoute::Placed(const FString& Say,EPodPart Which)
{
    const UStaticMeshComponent* Screen=Which==EPodPart::Filter?D->FilterFace.Get():D->FabricatorFace.Get();   // the only two lit screens that are asked
    FVector2D Size(1280,720);
    if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(Size);
    const FVector2D Row=D->Cues->Row, Reach(61,15), Room(Size.X/2*720/Size.Y-8,352);
    const FBox2D Edge=Outline(Screen->Bounds.GetBox()), Box(Row-Reach,Row+Reach);
    // How far the two are apart, along whichever way they are clear of each other. Negative where the row lies on the screen.
    const double Between=Edge.bIsValid ? FMath::Max(FMath::Max(Box.Min.X-Edge.Max.X,Edge.Min.X-Box.Max.X),FMath::Max(Box.Min.Y-Edge.Max.Y,Edge.Min.Y-Box.Max.Y)) : -1;
    Check(D->Cues->bLit && Between>0,FString::Printf(TEXT("%s: the row at %.0f %.0f px from the aim does not touch the screen, seen from %.0f %.0f to %.0f %.0f: %.1f px between them"),*Say,Row.X,Row.Y,Edge.Min.X,Edge.Min.Y,Edge.Max.X,Edge.Max.Y,Between));
    Check(FMath::Abs(Row.X)+Reach.X<=Room.X+.5 && FMath::Abs(Row.Y)+Reach.Y<=Room.Y+.5,FString::Printf(TEXT("%s: the row lies inside the frame"),*Say));
}

void FReturnRoute::Centred(const FString& Say)
{
    const FVector2D Row=D->Cues->Row;
    Check(Row==UnderAim() && !D->Cues->bLit,FString::Printf(TEXT("%s: the key and its word stand under the aim as before (%.0f %.0f)"),*Say,Row.X,Row.Y));
}

void FReturnRoute::Step2()
{
    // The page as delivered (Art/Cabin/Revision3/Displays/Fields.csv: Log, Log-Filter, Log-Repair, Log-Water), its lines parted as there.
    static const TCHAR* Dying=TEXT("THE CELLS ARE FAILING.\nI NEED THE FABRICATOR RUNNING\nBEFORE THE POD GOES DARK.");
    static const TCHAR* Housing=TEXT("THE FILTER HOUSING IS EMPTY.\nI COULD MAKE A CASSETTE IF I CAN\nGET THE FABRICATOR RUNNING.");
    static const TCHAR* Stock=TEXT("I NEED RAW STOCK. CHECK THE ICE\nOUTSIDE THE POD.");
    static const TCHAR* Scanner=TEXT(" THERE SHOULD BE\nA SCANNER IN THE LOCKER.");
    static const TCHAR* Dated=TEXT("03.14.XX47");                  // every entry is titled by its day, the year half struck out (director, 18 December)
    // The clock's digits in the picture on the screen: six of 145 and two colons of 68, 176 tall, from 40 136 of the 1080 x 336 plate (Panels.cpp).
    // They and their bleed cover more than half of that strip, so its middle is no background. The darkest tenth, the gaps, is.
    const auto Figures=[this]
    {
        const FBox Box=D->ClockFace->Bounds.GetBox();
        const FVector Size=Box.GetSize();
        return FBox2D(OnScreen(FVector(Box.Min.X,Box.Min.Y+Size.Y*40/1080,Box.Max.Z-Size.Z*136/336)),OnScreen(FVector(Box.Min.X,Box.Min.Y+Size.Y*1046/1080,Box.Max.Z-Size.Z*312/336)));
    };
    const auto Readable=[this,Figures]
    {
        const FBox2D F=Figures();
        const TArray<FLinearColor> Digits=Part(F.Min.X/1280,F.Min.Y/720,F.Max.X/1280,F.Max.Y/720);
        return Digits.Num() ? (Share(Digits,.9)+.05)/(Share(Digits,.1)+.05) : 0.;
    };

    // The clock, from the first frame, beside the computer's own.
    const auto Begin=[this]{ RealFrom=FPlatformTime::Seconds(); LeftFrom=D->Pod.Left; };
    const auto Kept=[this](const TCHAR* Say)
    {
        const double Real=FPlatformTime::Seconds()-RealFrom, Gone=LeftFrom-D->Pod.Left;
        Check(FMath::Abs(Gone-Real)<.1,FString::Printf(TEXT("%s: the clock ran %.2f s in %.2f s"),Say,Gone,Real));
    };
    Do([this]
    {
        const double Gone=FReturnPod::Whole-D->Pod.Left;
        Check(FMath::Abs(Gone-D->Elapsed)<.05,FString::Printf(TEXT("the clock began with the trial (%.2f s gone, %.2f s played)"),Gone,D->Elapsed));
        Tap(EKeys::R);
    });
    Wait(.1f);
    Do([this]{ Check(D->Pod.Clock()==TEXT("01:00:00") && D->Pod.Left>3599.7 && D->Elapsed<.3f,FString::Printf(TEXT("a restart gives control back at %s"),*D->Pod.Clock())); });
    Wait(.5f);
    Do([this]{ Check(D->Pod.Clock()==TEXT("01:00:00"),TEXT("the waking view shows the whole hour")); Shot(TEXT("S2-wake")); });
    Wait(.5f);
    Do([this]{ D->Time=FMath::Max(D->Time,12.f); });
    Wait(.2f);
    Look();
    Do([this,Figures,Readable]
    {
        // Panel Meter is given by the height of its letters: the digits 176 of the plate's 336, its heading 82 since the third revision
        // (76 before, which came to 10.3 px). The floor was 15 px type before, in Plex, whose capitals are .7 of that. So the same floor
        // is letters 10.5 px tall.
        const FVector2D A=Figures().Min, B=Figures().Max;
        const double C=Readable(), Digit=Tall(D->ClockFace,176,336), Heading=Tall(D->ClockFace,82,336);
        Note(FString::Printf(TEXT("clock  at the waking view the digits cover %.0f %.0f to %.0f %.0f at 720p: %.1f px tall, the letters of the heading %.1f px tall"),A.X,A.Y,B.X,B.Y,Digit,Heading));
        Check(A.X>0 && A.Y>0 && B.X<1280 && B.Y<720 && Digit>=10.5 && Heading>=10.5,FString::Printf(TEXT("the clock is in the waking view, its letters no smaller than 10.5 px, the capitals of 15 px type (digits %.1f, heading %.1f)"),Digit,Heading));
        Check(C>=3,FString::Printf(TEXT("its digits stand out: contrast %.1f"),C));
    });
    Do([this,Begin]
    {
        Begin();
        Rebase();
        HadLeft=D->Pod.Left;
        Ticked=D->Pod.Shown();
        Drew=D->Panels->Drawn[UReturnPanels::Clock];
        Changes=Misdrawn=0;
    });
    Run(4,[this](float)
    {
        const int32 Now=D->Pod.Shown(), N=D->Panels->Drawn[UReturnPanels::Clock], New=Now!=Ticked?1:0;
        if (N-Drew!=New || D->Panels->Told[UReturnPanels::Clock]!=Now) Misdrawn++;
        Changes+=New;
        Ticked=Now;
        Drew=N;
    });
    Do([this,Kept]
    {
        Kept(TEXT("standing in the cabin"));
        Check(Misdrawn==0 && Changes>=3 && Changes<=5,FString::Printf(TEXT("%d changed seconds, the panel drawn once for each and never between and showing the second it is, but for %d frames"),Changes,Misdrawn));
        Check(Redrawn()==TEXT("0000"),FString::Printf(TEXT("and no other panel with it (hatch, filter, fabricator, cells %s)"),*Redrawn()));
    });
    Do([this]{ Key(EKeys::W,true); });
    Until(TEXT("walk until the hatch is in reach"),6,[this]{ FaceAt(HatchPoint()); return D->bTarget; });
    Do([this]{ Key(EKeys::W,false); });
    Do(Begin);
    Dive();
    Do([Kept]{ Kept(TEXT("through a crossing")); });
    Do(Begin);
    Wait(1.5f);
    Do([this,Kept]{ Kept(TEXT("in the water")); Check(D->Pod.Left<HadLeft-7,FString::Printf(TEXT("one clock through all of it, %.1f s since the cabin"),HadLeft-D->Pod.Left)); });

    // Both thresholds pass outside. Neither is made up for at home. One warning serves both since the third revision, so its plays are counted.
    const auto Warned=[this]{ return D->Sound->Heard(TEXT("Shutdown_Warning"))-Struck[0]; };
    const auto Forget=[this]{ Struck[0]=D->Sound->Heard(TEXT("Shutdown_Warning")); };
    Do([this,Forget]{ Forget(); D->Pod.Left=900.3; });
    Wait(.8f);
    Do([this,Warned]{ Check(D->Pod.Stage()==1 && Warned()==0,FString::Printf(TEXT("fifteen minutes pass outside in silence (warnings heard: %d)"),Warned())); D->Pod.Left=300.3; });
    Wait(.8f);
    Do([this,Warned]{ Check(D->Pod.Stage()==2 && Warned()==0,FString::Printf(TEXT("and so do five (%d)"),Warned())); });
    Home();
    Wait(1.5f);
    Do([this,Warned]{ Check(D->Place==EReturnPlace::Cabin && D->Pod.Stage()==2 && Warned()==0,FString::Printf(TEXT("back in the cabin neither is made up for (%d)"),Warned())); });

    // At home each crossing is heard once. From 05:00 the whole face breathes, in silence: full at the stroke of five, never under ClockLow,
    // never faster than its smooth beat allows, full again one beat later. The picture is drawn once a second as before, never for the light.
    // All of that is its brightness as it is meant to be seen (ClockSeen). The light that shows it (ClockLight) falls much further, because
    // the lit marks hold their brightness on the screen until most of the light is gone (AReturnDiver::ClockShare, measured with Curve).
    Do([this,Forget]{ Waking(); Forget(); D->Pod.Left=900.3; });
    Wait(.6f);
    Do([this,Warned]{ Check(D->Pod.Clock()==TEXT("00:15:00") && D->Pod.Stage()==1 && Warned()==1 && D->ClockSeen==1,FString::Printf(TEXT("at %s the warning sounds, the face steady (heard %d)"),*D->Pod.Clock(),Warned())); Shot(TEXT("S2-clock-15")); });
    Wait(1);
    Do([this,Warned]
    {
        Check(Warned()==1 && D->ClockSeen==1,FString::Printf(TEXT("once (%d)"),Warned()));
        D->Pod.Left=300.3;
        FlashFirst=FlashRound=-1; FlashLeast=1; FlashMost=FlashSteep=FlashAfter=0;
        Presteady=Resounded=Misdrawn=Changes=0;
        LightWas=1; LeftWas=D->Pod.Left; Ticked=-1;
    });
    Run(4.3f,[this,Warned](float)
    {
        const double Left=D->Pod.Left, Light=D->ClockSeen;
        const int32 Now=D->Pod.Shown(), N=D->Panels->Drawn[UReturnPanels::Clock];
        if (Ticked<0) { Ticked=Now; Drew=N; }
        const int32 New=Now!=Ticked?1:0;
        if (N-Drew!=New || D->Panels->Told[UReturnPanels::Clock]!=Now) Misdrawn++;
        Changes+=New;
        Ticked=Now;
        Drew=N;
        if (D->Pod.Stage()<2) { if (Light!=1) Presteady++; }
        else
        {
            if (FlashFirst<0) { FlashFirst=Light; FlashAfter=FReturnPod::Warning-Left; }
            else if (LeftWas>Left) FlashSteep=FMath::Max(FlashSteep,FMath::Abs(Light-LightWas)/(LeftWas-Left));
            if (FlashRound<0 && FReturnPod::Warning-Left>=D->ClockBeat) FlashRound=Light;
            FlashLeast=FMath::Min(FlashLeast,Light);
            FlashMost=FMath::Max(FlashMost,Light);
            if (Warned()!=2) Resounded++;
        }
        LightWas=Light;
        LeftWas=Left;
    });
    Do([this,Warned]
    {
        const double Steepest=(1-D->ClockLow)*PI/D->ClockBeat;   // of a cosine between ClockLow and 1 in ClockBeat seconds, a second
        Check(D->Pod.Stage()==2 && Warned()==2 && Resounded==0 && Presteady==0,FString::Printf(TEXT("at 00:05:00 the same warning sounds once more and nothing after it: heard %d in all, another count on %d frames of the flash, the face unsteady on %d frames before five"),Warned(),Resounded,Presteady));
        Check(FlashFirst>=1-Steepest*FlashAfter-.001 && FlashFirst<=1,FString::Printf(TEXT("the flash starts full: %.3f of its brightness %.0f ms after 05:00"),FlashFirst,FlashAfter*1000));
        Check(FlashLeast>=D->ClockLow-.001 && FlashLeast<=D->ClockLow+.02 && FlashMost<=1,FString::Printf(TEXT("and stays between %.2f and 1: %.3f to %.3f"),D->ClockLow,FlashLeast,FlashMost));
        Check(FlashSteep<=Steepest*1.02 && FlashRound>=.99,FString::Printf(TEXT("smoothly: by %.2f of its brightness a second at the most, where a %.1f s beat allows %.2f, and full again after one beat (%.3f)"),FlashSteep,D->ClockBeat,Steepest,FlashRound));
        Check(Misdrawn==0 && Changes>=3 && Changes<=6,FString::Printf(TEXT("meanwhile the picture is drawn once for each of %d changed seconds and never for the light, but for %d frames"),Changes,Misdrawn));
    });
    // The dimmest moment of it on the screen itself, as it passes. Then the clock is held in that second and the face is given its full
    // light (AReturnDiver::TestClock), nothing else changing, and the same pixels are read again: the brightest fifth of the row of digits
    // at full light, their lit cores. At the dimmest moment they must read ClockLow of that, within 6 of 100 either way, and the digits must
    // stand out as at waking. A dimmest moment well inside its second is taken. Both pictures go to GPT's page.
    Until(TEXT("the least of the flash"),4,[this]{ return D->ClockSeen<=D->ClockLow+.004f && FMath::Frac(D->Pod.Left)>.5; });
    Do([this]{ Entry=D->ClockSeen; });
    Look();
    Do([this,Readable]
    {
        Earlier=Taken;
        Half=Readable();
        Entry=FMath::Max(Entry,double(D->ClockSeen));
        Ticked=D->Pod.Shown();
        LeftWas=D->Pod.Left;
        Shot(TEXT("S2-clock-05"));
    });
    Wait(.05f);
    Do([this]{ D->TestClock=1; });
    Run(.8f,[this](float){ D->Pod.Left=float(LeftWas); });
    Look();
    Do([this,Readable]
    {
        const TArray<int32> Cores=Brightest(Plated(40,136,1046,312),.2);
        const double Full=Reading(Taken,Cores), Dim=Reading(Earlier,Cores), Seen=Full>0?Dim/Full*100:0;
        Check(D->ClockLight==1 && D->Pod.Shown()==Ticked && Earlier.Num()==Taken.Num() && Entry<=D->ClockLow+.05,FString::Printf(TEXT("the least of the flash was read at %.3f of its brightness as meant or under, and full light in the same second, %s"),Entry,*D->Pod.Clock()));
        Check(FMath::Abs(Seen-D->ClockLow*100)<=6,FString::Printf(TEXT("at the least of the flash the lit digits read %.1f of 255 on the screen, at full light %.1f: %.1f%%, where %.0f%% is meant, within 6 either way (%d pixels)"),Dim,Full,Seen,D->ClockLow*100,Cores.Num()));
        Check(Half>=3,FString::Printf(TEXT("and the digits stand out there: contrast %.1f, at full light %.1f"),Half,Readable()));
        Shot(TEXT("S2-clock-05-full"));
    });
    Wait(.3f);
    Do([this]{ D->TestClock=-1; });
    // With reduced motion, and with motion off, the face is steady at full light.
    Do([this]{ D->Comfort=1; Unsteady=0; });
    Run(1.6f,[this](float T){ if (D->ClockSeen!=1) Unsteady++; if (T>.8f) D->Comfort=2; });
    Do([this,Warned]
    {
        Check(Unsteady==0 && D->Pod.Stage()==2 && Warned()==2,FString::Printf(TEXT("with reduced motion, and with it off, the face keeps its full light through a whole beat, but for %d frames"),Unsteady));
        D->Comfort=0;
        D->Pod.Left=1.2; LeastLeft=1; Astray=Unsteady=0; bEmptied=false; FlashLeast=1;
    });
    // The last second, and zero. Nothing sounds there, the clock holds, and the flash ends at full light.
    Run(3,[this](float)
    {
        LeastLeft=FMath::Min(LeastLeft,D->Pod.Left);
        if ((D->Pod.Left>0)==(D->Pod.Clock()==TEXT("00:00:00"))) Astray++;
        if (D->Pod.Left>0) FlashLeast=FMath::Min(FlashLeast,double(D->ClockSeen));
        else if (D->ClockSeen!=1) Unsteady++;
        if (D->Pod.Left<=0 && !bEmptied) { bEmptied=true; Drew=D->Panels->Drawn[UReturnPanels::Clock]; }
    });
    Do([this,Warned]
    {
        Check(LeastLeft==0 && Astray==0 && D->Pod.Clock()==TEXT("00:00:00") && D->Pod.Stage()==3,FString::Printf(TEXT("the clock ends at %s, never below, and too early or late on %d frames"),*D->Pod.Clock(),Astray));
        Check(bEmptied && D->Panels->Drawn[UReturnPanels::Clock]==Drew && Warned()==2 && D->Ended<0 && D->Place==EReturnPlace::Cabin,TEXT("and holds it, drawn no more, without a sound"));
        Check(FlashLeast<.99 && Unsteady==0 && D->ClockSeen==1,FString::Printf(TEXT("back at normal motion the face flashes through the last second (down to %.3f), and from zero on it is steady at full light, but for %d frames"),FlashLeast,Unsteady));
        Check(D->Sound->Family(TEXT("Relay_"))==0,TEXT("neither of the two retired relay sounds was played"));
        Shot(TEXT("S2-clock-00"));
    });
    Wait(.3f);
    // The test key. K steps the clock to five seconds before each threshold and then back to the whole hour. A crossing made with it
    // sounds once like any other, and the wrap is silent and steady.
    Do([this]{ Tap(EKeys::K); });
    Wait(.15f);
    Do([this,Warned]{ Check(D->Pod.Left>3599 && D->Pod.Stage()==0 && D->ClockSeen==1 && Warned()==2,FString::Printf(TEXT("K at zero gives the whole hour back, steady and silent (%s, heard %d)"),*D->Pod.Clock(),Warned())); Tap(EKeys::K); });
    Wait(.15f);
    Do([this,Warned]{ Check(D->Pod.Clock()==TEXT("00:15:05") && Warned()==2,FString::Printf(TEXT("K again: %s, nothing heard (%d)"),*D->Pod.Clock(),Warned())); Tap(EKeys::K); });
    Wait(.15f);
    Do([this,Warned]{ Check(D->Pod.Clock()==TEXT("00:05:05") && D->Pod.Stage()==1 && Warned()==3 && D->ClockSeen==1,FString::Printf(TEXT("and again: %s, past fifteen, the warning once (%d)"),*D->Pod.Clock(),Warned())); Tap(EKeys::K); });
    Wait(.15f);
    Do([this,Warned]{ Check(D->Pod.Clock()==TEXT("00:00:05") && D->Pod.Stage()==2 && Warned()==4 && D->ClockSeen<1,FString::Printf(TEXT("and again: %s, past five, the warning once more and the face flashing (%d, %.2f of its brightness)"),*D->Pod.Clock(),Warned(),D->ClockSeen)); Tap(EKeys::K); });
    Wait(.15f);
    Do([this,Warned]{ Check(D->Pod.Left>3599 && D->ClockSeen==1 && Warned()==4,FString::Printf(TEXT("and the next wraps to the whole hour: steady, silent (%s, %d)"),*D->Pod.Clock(),Warned())); D->Pod.Left=250; });
    // A restart in the middle of the flash, and power that holds: both end it at full light.
    Wait(.3f);
    Do([this,Forget]{ Check(D->Pod.Stage()==2 && D->ClockSeen<1,FString::Printf(TEXT("flashing at %s (%.2f of its brightness)"),*D->Pod.Clock(),D->ClockSeen)); Forget(); Unsteady=0; Tap(EKeys::R); });
    Run(.5f,[this](float T){ if (T>.1f && D->ClockSeen!=1) Unsteady++; });
    Do([this,Warned]{ Check(Unsteady==0 && D->Pod.Left>3599 && D->Pod.Stage()==0 && Warned()==0,FString::Printf(TEXT("a restart ends the flash at full light without a sound, but for %d frames"),Unsteady)); D->Pod.Left=250; });
    Wait(.3f);
    Do([this,Forget]{ Check(D->ClockSeen<1,TEXT("flashing once more")); Forget(); Unsteady=0; D->Pod.Cell[0]=D->Pod.Cell[1]=true; LeftFrom=D->Pod.Left; });
    Run(.4f,[this](float){ if (D->ClockSeen!=1) Unsteady++; });
    Do([this,Warned]{ Check(Unsteady==0 && D->Pod.Left==LeftFrom && Warned()==0,FString::Printf(TEXT("with both cells in, the clock stands at %s and its face is steady at full light, but for %d frames"),*D->Pod.Clock(),Unsteady)); });
    Do([this]
    {
        const float Floor=AReturnDiver::ClockShare(D->ClockLow);
        Check(Mislit==0 && Flashing>0 && DimmestLight>=Floor-.0001f && DimmestLight<=Floor+.01f,FString::Printf(TEXT("on every frame so far the light given to the face is ClockShare of its brightness as meant, 1 exactly when that is 1, and never under ClockShare(%.2f) = %.4f: wrong on %d of %d frames, %d of them flashing, the least light %.4f"),
            D->ClockLow,Floor,Mislit,Unheld,Flashing,DimmestLight));
    });

    // The wrist's warning of a nearly empty tank goes first. The clock's waits for it.
    Do([this,Forget]{ Waking(); Forget(); Before=D->Sound->Heard(TEXT("Wrist_Alert")); Astray=0; D->Pod.Left=900.06; V()->Oxygen=V()->TankLitres*.05f; LastOxygen=-1; });
    Run(5,[this,Warned](float){ if (D->Sound->Live(TEXT("Wrist_Alert")) && Warned()!=0) Astray++; });
    Do([this,Warned]{ Check(D->Sound->Heard(TEXT("Wrist_Alert"))==Before+1 && Warned()==1 && Astray==0,FString::Printf(TEXT("the clock's warning waits behind the oxygen warning, then sounds once (%d, over it on %d frames)"),Warned(),Astray)); });

    // The stations, each from a place one would stand in. The controller's button is the same for both, and is tried at the first.
    // Asked, After: the panels drawn by the answer, and by its end as well. The filter's is drawn for NO FILTER and again for OFFLINE.
    // Cap, High: the height of its smallest letters on its plate (Fields.csv). Screen, Shows, Says: what its own panel tells while it answers, 0 at all other times.
    struct FStop { EPodPart Which; const TCHAR* Name; const TCHAR* Cue; const TCHAR* Asked; const TCHAR* After; const TCHAR* Picture; const TCHAR* Second; double Cap, High; int32 Screen, Shows; const TCHAR* Says; };
    static const FStop Stops[]={
        {EPodPart::Filter,TEXT("the filter"),TEXT("Filter_Seat"),TEXT("0100"),TEXT("0200"),TEXT("S2-filter"),TEXT("S2-filter-asked"),53,504,UReturnPanels::Filter,1,TEXT("NO FILTER in place of OFFLINE")},
        {EPodPart::Fabricator,TEXT("the fabricator"),TEXT("Fabricator_Stall"),TEXT("0000"),TEXT("0000"),TEXT("S2-fabricator"),TEXT("S2-fabricator-asked"),61,504,UReturnPanels::Fabricator,0,TEXT("0/2 and 0/1 as before")}};
    for (const FStop& S:Stops)
    {
        const int32 Loud=S.Cue?1:0;
        for (int32 Dev=0;Dev<(S.Which==EPodPart::Filter?2:1);Dev++)
        {
            const bool bPad=Dev==1;
            Post(S.Which,S.Name,bPad);
            Do([this,S,bPad]
            {
                Check(D->Aimed==S.Which && !D->bTarget && D->Answered==EPodPart::None && D->Cues->Offer==EReturnOffer::Inspect && D->Cues->bPadShown==bPad && PC->bGamepad==bPad,
                    FString::Printf(TEXT("%s with the %s: it alone is taken, and INSPECT offered"),S.Name,bPad?TEXT("controller"):TEXT("mouse")));
                Check(Failing()==0 && Redrawn()==TEXT("0000") && Unaware() && D->Panels->Told[S.Screen]==0,FString::Printf(TEXT("%s: looking at it does nothing yet"),S.Name));
                Entry=V()->Oxygen;
                Before=S.Cue?D->Sound->Heard(S.Cue):0;
                if (bPad) return;
                Placed(S.Name,S.Which);
                const UStaticMeshComponent* Screen=S.Which==EPodPart::Filter?D->FilterFace.Get():D->FabricatorFace.Get();
                Note(FString::Printf(TEXT("station  %s from %.0f cm: its smallest letters are %.1f px tall at 720p"),S.Name,FVector::Dist(D->EyeAt(),Screen->Bounds.Origin),Tall(Screen,S.Cap,S.High)));
                Shot(S.Picture);      // INSPECT beside the screen, and nothing of the screen under it: for the fabricator, its two counts
            });
            Wait(.25f);
            if (!bPad) Clear(S.Name,624,691);
            Do([this,bPad]{ Tap(bPad?EKeys::Gamepad_FaceButton_Left:EKeys::E); Asked=D->Elapsed; });
            Wait(.3f);
            Do([this,S,bPad,Loud]
            {
                Check(D->Answered==S.Which && D->Aimed==S.Which && D->Cues->Offer==EReturnOffer::None && Redrawn()==S.Asked,FString::Printf(TEXT("%s answers and INSPECT goes, panels redrawn %s"),S.Name,*Redrawn()));
                Check(D->Panels->Told[S.Screen]==S.Shows,FString::Printf(TEXT("%s: its panel shows %s"),S.Name,S.Says));
                Check(Failing()==Loud && (!S.Cue || D->Sound->Heard(S.Cue)==Before+1),FString::Printf(TEXT("%s: heard to fail %d times"),S.Name,Failing()));
                Check(Untouched() && V()->Oxygen==Entry && D->Place==EReturnPlace::Cabin && D->Inspect<0,FString::Printf(TEXT("%s: nothing is mended, and the tank holds %.1f L as before"),S.Name,V()->Oxygen));
                if (!bPad) Shot(S.Second);
            });
            Wait(.25f);
            if (bPad) continue;
            Do([this]{ Tap(EKeys::E); });
            Wait(.2f);
            Do([this,S,Loud]{ Check(D->Answered==S.Which && Failing()==Loud && Redrawn()==S.Asked,FString::Printf(TEXT("%s: pressing again while it answers changes nothing"),S.Name)); });
            // Away and back. It can be asked again at once, but a machine is not heard again before four seconds. The wait for that is made once.
            for (int32 Again=0;Again<(S.Which==EPodPart::Fabricator?2:1);Again++)
            {
                if (Again) Until(TEXT("wait for the machine"),6,[this]{ return D->Elapsed>Asked+4.1; });
                Until(TEXT("look away"),3,[this]{ return Face(D->Aim.Yaw,60); });
                Wait(.1f);
                Do([this,S,Again]{ Check(D->Aimed==EPodPart::None && D->Answered==EPodPart::None && D->Cues->Offer==EReturnOffer::None && D->Panels->Told[S.Screen]==0 && (Again || Redrawn()==S.After),FString::Printf(TEXT("%s: the answer goes with the look and its panel is as it was, panels redrawn %s"),S.Name,*Redrawn())); });
                Until(TEXT("look back"),3,[this,S]{ return FaceAt(Sight(S.Which)); });
                Wait(.1f);
                Do([this,S]{ Check(D->Answered==EPodPart::None && D->Cues->Offer==EReturnOffer::Inspect,FString::Printf(TEXT("%s: looked at again it offers INSPECT again"),S.Name)); Tap(EKeys::E); });
                Wait(.2f);
                Do([this,S,Again,Loud]
                {
                    const double After=D->Elapsed-Asked;
                    Check(D->Answered==S.Which && (Again?After>4:After<4) && Failing()==Loud+Again && D->Panels->Told[S.Screen]==S.Shows,FString::Printf(TEXT("%s: asked again after %.1f s it answers and shows the same, heard to fail %d times in all"),S.Name,After,Failing()));
                });
            }
        }
    }

    // The filter's answer ends by itself (Art/Cabin/README.md, 3): NO FILTER for the 1.65 s its valve takes, then the idle panel and INSPECT again,
    // the aim never off it. No picture is taken meanwhile, so that no slow frame stretches the time. S2-filter-asked above shows the answer.
    Post(EPodPart::Filter,TEXT("the filter's valve"),false);
    Do([this]{ Entry=V()->Oxygen; Before=D->Sound->Heard(TEXT("Filter_Seat")); Unlit=0; LongFrame=0; ValveFrom=-1; Tap(EKeys::E); });
    Steps.Add([this](float T)
    {
        const bool bAnswers=D->Answered==EPodPart::Filter;
        const int32 Shown=D->Panels->Told[UReturnPanels::Filter];
        if (ValveFrom<0)
        {
            if (!bAnswers && T<=1) return false;
            ValveFrom=ValveTo=D->Elapsed;
            if (!bAnswers) { Check(false,TEXT("the filter answers an inspection (gave up after 1 s)")); return true; }
        }
        LongFrame=FMath::Max(LongFrame,double(Dt));
        if (bAnswers ? Shown!=1 || D->Cues->Offer!=EReturnOffer::None || D->Aimed!=EPodPart::Filter : Shown!=0 || D->Cues->Offer!=EReturnOffer::Inspect) Unlit++;
        if (bAnswers && T<=4) return false;
        ValveTo=D->Elapsed;
        if (bAnswers) Check(false,TEXT("the filter's answer ends by itself (gave up after 4 s)"));
        return true;
    });
    Do([this]
    {
        const double Lasted=ValveTo-ValveFrom;
        Check(FMath::Abs(Lasted-D->ValveTime)<=LongFrame+.001,FString::Printf(TEXT("the filter answers for %.3f s, the %.2f s of its valve to within a frame of %.0f ms"),Lasted,D->ValveTime,LongFrame*1000));
        Check(Unlit==0 && D->Aimed==EPodPart::Filter && D->Answered==EPodPart::None && D->Cues->Offer==EReturnOffer::Inspect && D->Panels->Told[UReturnPanels::Filter]==0 && Redrawn()==TEXT("0200"),
            FString::Printf(TEXT("NO FILTER stands all that time with no prompt, then the aim still on it the panel is back at OFFLINE and INSPECT offered again, but for %d frames (panels redrawn %s)"),Unlit,*Redrawn()));
        Check(V()->Oxygen==Entry && Untouched() && D->Inspect<0 && D->Place==EReturnPlace::Cabin && D->Sound->Heard(TEXT("Filter_Seat"))==Before+1,FString::Printf(TEXT("the tank holds %.1f L as before, nothing is mended, and the valve was heard once"),V()->Oxygen));
    });

    // The cell bank only reports (revision 3, 4). Its display and its two sockets, each in the aim and within reach as a station would be:
    // nothing is taken, nothing is offered, and using them does nothing at all, with the key or the controller's button. Both sockets
    // stay in the model under their own names for Step 09.
    Post(EPodPart::Cells,TEXT("the cell bank"),false);
    Do([this]{ FindBank(); Check(Bank.Num()==3,FString::Printf(TEXT("the cell display and both sockets are in the pod (%d of 3 found)"),Bank.Num())); });
    for (int32 k=0;k<3;k++)
    {
        static const TCHAR* Names[]={TEXT("the cell display"),TEXT("cell socket A"),TEXT("cell socket B")};
        const auto Piece=[this,k]{ return Bank.IsValidIndex(k) && Bank[k].IsValid() ? Bank[k]->Bounds.GetBox() : D->CellsFace->Bounds.GetBox(); };
        Until(TEXT("look at the cell bank"),3,[this,Piece]{ return FaceAt(Piece().GetCenter()); });
        Wait(.15f);
        Do([this,k,Piece]
        {
            const double Along=D->Facing(Piece(),D->FilterReach);
            Check(Along>=0,FString::Printf(TEXT("%s is in the aim and within reach, as a station would be: %.0f cm"),Names[k],Along));
            Check(D->Aimed==EPodPart::None && !D->bTarget && D->Answered==EPodPart::None && D->Cues->Offer==EReturnOffer::None && !D->Cues->bLit,FString::Printf(TEXT("%s: no station is taken and nothing is offered"),Names[k]));
            Sounded=Machines();
            Entry=V()->Oxygen;
            if (!k) Shot(TEXT("S2-cells"));
            Tap(k==2?EKeys::Gamepad_FaceButton_Left:EKeys::E);
        });
        Wait(.3f);
        Do([this,k]
        {
            Check(D->Aimed==EPodPart::None && D->Answered==EPodPart::None && D->Cues->Offer==EReturnOffer::None && Unaware() && Untouched(),FString::Printf(TEXT("%s: using it answers nothing, and nothing is learned or mended"),Names[k]));
            Check(Machines()==Sounded && Failing()==0 && Redrawn()==TEXT("0000") && D->Panels->Told[UReturnPanels::Cells]==0 && V()->Oxygen==Entry && D->Inspect<0 && !D->bOpen && !D->bReading,
                FString::Printf(TEXT("%s: nothing is heard and no panel is drawn again (hatch, filter, fabricator, cells %s)"),Names[k],*Redrawn()));
        });
    }
    Reads();
    Do([this]{ Thinks(TEXT("the cell bank used three times"),Dated,Dying); Key(EKeys::Q,false); });
    Wait(.15f);

    // Looking about from where one can stand, the locker shut or open. Every direction is tried, and in each frame one of them for real.
    struct FStand { double X, Y; bool bOpen; };
    static const FStand Stands[]={{-258,0,false},{-300,0,true},{-325,25,false},{-325,-25,true},{-280,35,true},{-236,0,false},{-170,-40,false},{-120,0,true},{0,32,false},{45,-30,false},{48,32,false},{-150,50,false}};
    Do([this]{ Overlap=Astray=Blind=Banked=Through=0; for (int32& N:Met) N=0; FindBank(); });
    for (const FStand& S:Stands)
    {
        Do([this,S]{ Waking(); Put(FVector(S.X,S.Y,P02::StandHalf),0,60); D->bOpen=S.bOpen; D->Slid=S.bOpen?1.f:0.f; Turning=0; });
        Wait(.1f);
        Do([this]{ Rebase(); });
        Steps.Add([this,S](float)
        {
            if (Turning>0)
            {
                const EReturnOffer Want=D->bTarget ? EReturnOffer::Exit : D->Aimed==EPodPart::Locker ? (S.bOpen?EReturnOffer::Close:EReturnOffer::Open) : D->Aimed!=EPodPart::None ? EReturnOffer::Inspect : EReturnOffer::None;
                if ((D->bTarget && D->Aimed!=EPodPart::None) || D->Cues->Offer!=Want) Astray++;
            }
            if (Turning>=36) return true;
            const FVector From=D->EyeAt();
            FCollisionQueryParams Query;
            Query.AddIgnoredActor(D);
            Query.AddIgnoredComponent(D->Console.Get());   // invisible, and the game looks past it too
            FBox Cells(ForceInit);
            for (const auto& Piece:Bank) if (Piece.IsValid()) Cells+=Piece->Bounds.GetBox();
            for (double Tip=-85;Tip<=35;Tip+=5)
            {
                D->Aim=FRotator(Tip,Turning*10.,0);
                const bool bHatch=D->Targeting(), bExit=D->Facing(D->ExitFace->Bounds.GetBox(),D->ExitReach)>=0;
                const EPodPart Which=D->Station();
                if ((bHatch || bExit) && Which!=EPodPart::None) Overlap++;
                Met[int32(Which)]++;
                // The cell bank: met within reach it is no station, and no station is taken with the bank before it.
                FVector Near,Flat;
                float Enters=2;
                const FVector Ahead=From+D->Aim.Vector()*400;
                if (Cells.IsValid && FMath::LineExtentBoxIntersection(Cells,From,Ahead,FVector::ZeroVector,Near,Flat,Enters))
                {
                    if (Enters*400<=D->FilterReach) Banked++;
                    if (Which!=EPodPart::None)
                    {
                        FBox Its=D->Parts[int32(Which)];
                        if (Which==EPodPart::Locker && S.bOpen) Its+=D->Door->Bounds.GetBox();
                        float Meets=2;
                        if (!FMath::LineExtentBoxIntersection(Its,From,Ahead,FVector::ZeroVector,Near,Flat,Meets)) FMath::LineExtentBoxIntersection(Its,From,Ahead,FVector(D->PanelSlack),Near,Flat,Meets);
                        if (Enters<Meets) Through++;
                    }
                }
                if (!bHatch && !bExit && Which==EPodPart::None) continue;
                // The first solid thing in the way must be the part itself or what it is set into.
                FHitResult Seen;
                const FVector To=From+D->Aim.Vector()*400;
                if (!D->GetWorld()->LineTraceSingleByChannel(Seen,From,To,ECC_Visibility,Query)) continue;
                bool bHidden=Seen.ImpactPoint.Z>12;
                if (!bHatch)
                {
                    FBox Box=bExit ? D->ExitFace->Bounds.GetBox() : D->Parts[int32(Which)];
                    if (!bExit && Which==EPodPart::Locker && S.bOpen) Box+=D->Door->Bounds.GetBox();
                    FVector At,Out;
                    float Entering=1;
                    if (!FMath::LineExtentBoxIntersection(Box,From,To,FVector::ZeroVector,At,Out,Entering)) FMath::LineExtentBoxIntersection(Box,From,To,FVector(D->PanelSlack),At,Out,Entering);
                    bHidden=Seen.Distance<Entering*400-.5 && Box.ComputeSquaredDistanceToPoint(Seen.ImpactPoint)>12*12;
                }
                if (bHidden && Blind++<6) Note(FString::Printf(TEXT("hidden  from %.0f %.0f, yaw %d pitch %.0f: %s behind something %.0f cm away"),S.X,S.Y,Turning*10,Tip,bHatch?TEXT("the hatch"):bExit?TEXT("the deck control"):TEXT("a station"),Seen.Distance));
            }
            D->Aim=FRotator(-60.+10*(Turning%8),Turning*10.,0);
            Turning++;
            return false;
        });
        Do([this,S]{ Check(Failing()==0 && Redrawn()==TEXT("0000") && Unaware(),FString::Printf(TEXT("from %.0f %.0f: looking all around answers nothing and makes no sound"),S.X,S.Y)); });
    }
    Do([this]
    {
        Note(FString::Printf(TEXT("sweep  directions that take the filter %d, the fabricator %d, the locker %d, and none of them %d, of which on the cell bank within reach %d"),Met[1],Met[2],Met[4],Met[0],Banked));
        Check(Met[1]>0 && Met[2]>0 && Met[4]>0,TEXT("each of the three can be taken from somewhere"));
        Check(Met[3]==0 && Banked>0 && Through==0,FString::Printf(TEXT("the cell bank is met within reach from %d directions and taken from %d, and a station is taken through it from %d"),Banked,Met[3],Through));
        Check(Overlap==0,FString::Printf(TEXT("the hatch and a station in one aim: %d directions"),Overlap));
        Check(Astray==0,FString::Printf(TEXT("the prompt belongs to the one thing taken, but for %d frames"),Astray));
        Check(Blind==0,FString::Printf(TEXT("offered from behind something solid: %d directions"),Blind));
    });

    // The locker.
    // Its two cues are heard once each, as an accepted press starts the door, and at no other time (Art/Cabin/README.md, 2).
    const auto DoorAt=[this]{ return D->Door->GetRelativeLocation().Z; };
    const auto Doors=[this]{ return FString::Printf(TEXT("%d%d"),D->Sound->Heard(TEXT("Locker_Open"))-Slides[0],D->Sound->Heard(TEXT("Locker_Close"))-Slides[1]); };
    Post(EPodPart::Locker,TEXT("the locker"),false);
    Do([this,DoorAt]
    {
        Check(D->Aimed==EPodPart::Locker && !D->bTarget && D->Cues->Offer==EReturnOffer::Open && !D->Cues->bPadShown && DoorAt()==0,TEXT("a new trial finds it shut and offers OPEN, with the key"));
        Centred(TEXT("OPEN at the locker"));
        Slides[0]=D->Sound->Heard(TEXT("Locker_Open"));
        Slides[1]=D->Sound->Heard(TEXT("Locker_Close"));
        Shot(TEXT("S2-locker-shut"));
    });
    Wait(.25f);
    for (int32 Way=1;Way>=0;Way--)
    {
        Do([this]{ Tap(EKeys::E); });
        Wait(.12f);
        Do([this,Way,Doors]
        {
            Check(D->bOpen==(Way==1) && D->Slid>0 && D->Slid<1 && D->Cues->Offer==EReturnOffer::None && D->Answered==EPodPart::None,FString::Printf(TEXT("the door moves %s and offers nothing on the way"),Way?TEXT("down"):TEXT("up")));
            Check(Doors()==(Way?TEXT("10"):TEXT("11")),FString::Printf(TEXT("its cue is heard as it starts (opened and closed %s)"),*Doors()));
            Entry=D->Slid;
            Tap(EKeys::E);
        });
        Wait(.12f);
        Do([this,Way]{ Check(D->bOpen==(Way==1) && (D->Slid>Entry)==(Way==1),TEXT("pressing meanwhile does not turn it")); });
        Wait(.8f);
        Do([this,Way,DoorAt,Doors]
        {
            Check(D->bOpen==(Way==1) && D->Slid==float(Way) && FMath::Abs(DoorAt()+Way*P02::DoorDrop)<.01 && D->Cues->Offer==(Way?EReturnOffer::Close:EReturnOffer::Open),
                FString::Printf(TEXT("it stands %s, %.0f cm down, and offers %s"),Way?TEXT("open"):TEXT("shut"),FMath::Abs(DoorAt()),Way?TEXT("CLOSE"):TEXT("OPEN")));
            Check(Doors()==(Way?TEXT("10"):TEXT("11")),FString::Printf(TEXT("and nothing more was heard, for the press on the way or since (%s)"),*Doors()));
            if (Way) { Centred(TEXT("CLOSE at the open locker")); Shot(TEXT("S2-locker-open")); }
        });
        Wait(.25f);
    }
    // Open once more, then to the floor window and the hatch beside it.
    Do([this]{ Tap(EKeys::E); });
    Wait(1);
    Until(TEXT("turn from the locker"),3,[this]{ return Face(-25,-20); });
    Do([this,Doors]{ Check(D->bOpen && Doors()==TEXT("21"),FString::Printf(TEXT("open once more, with its cue (%s)"),*Doors())); Key(EKeys::W,true); });
    Until(TEXT("walk past the open locker"),5,[this]{ Face(-25,-20); return D->GetActorLocation().X>=-175; });
    Do([this]{ Key(EKeys::W,false); });
    Until(TEXT("look down through the floor window"),3,[this]{ return FaceAt(FVector(-162,-85,0)); });
    Wait(.3f);
    Do([this]
    {
        FHitResult Seen;
        FCollisionQueryParams Query;
        Query.AddIgnoredActor(D);
        const bool bMet=D->GetWorld()->LineTraceSingleByChannel(Seen,D->EyeAt(),D->EyeAt()+D->Aim.Vector()*400,ECC_Visibility,Query);
        const bool bInWay=D->Door->Bounds.GetBox().Intersect(FBox(FVector(-215,-125,0),FVector(-108,-50,180)));   // above the window
        Check(bMet && FMath::Abs(Seen.ImpactPoint.Z)<1 && !bInWay && D->Cues->Offer==EReturnOffer::None,TEXT("with the locker open one can stand at the floor window and look through"));
    });
    Until(TEXT("look to the hatch"),3,[this]{ return FaceAt(HatchPoint()); });
    Wait(.1f);
    Do([this,DoorAt]
    {
        Check(D->bTarget && D->Aimed==EPodPart::None && D->Cues->Offer==EReturnOffer::Exit,TEXT("and the hatch is offered from there"));
        Centred(TEXT("EXIT POD at the hatch"));
        Check(D->bOpen && D->Slid==1 && FMath::Abs(DoorAt()+P02::DoorDrop)<.01 && D->Pod.bOpenedLocker,TEXT("the locker is still open behind"));
        Tap(EKeys::R);
    });
    Wait(.1f);
    Do([this,DoorAt,Doors]
    {
        Check(!D->bOpen && D->Slid==0 && DoorAt()==0 && !D->Pod.bOpenedLocker && D->Pod.Left>3599.7,TEXT("a restart shuts it, forgets it and sets the clock back"));
        Check(Doors()==TEXT("21"),FString::Printf(TEXT("and shuts it without a sound (%s)"),*Doors()));
    });

    // The log, the second page of the raised wrist (director, 18 December). The left mouse button or the left trigger turns to the page on
    // the left, the right ones to the page on the right, round from the last to the first, each turn with the cue the log had.
    const auto Pages=[this]{ return FString::Printf(TEXT("%d%d"),D->Sound->Heard(TEXT("Log_Open"))-Paged[0],D->Sound->Heard(TEXT("Log_Close"))-Paged[1]); };
    const auto Hush=[this]{ Paged[0]=D->Sound->Heard(TEXT("Log_Open")); Paged[1]=D->Sound->Heard(TEXT("Log_Close")); Leafed.Reset(); };
    // One press, and what it left behind: the diver's page, the page drawn, whether the log is read, and the cues to and from the log since the count began.
    const auto Turn=[this,Pages](const FKey& K)
    {
        Do([this,K]{ Tap(K); });
        Wait(.1f);
        Do([this,Pages]{ Leafed+=FString::Printf(TEXT("%s%d%d%d %s"),Leafed.IsEmpty()?TEXT(""):TEXT(", "),D->WristPage,D->Dials->Leaf,D->bReading?1:0,*Pages()); });
    };
    Do([this,Hush]{ Waking(); Hush(); });
    Wait(.1f);
    for (const FKey& K:{EKeys::LeftMouseButton,EKeys::RightMouseButton,EKeys::Gamepad_LeftTrigger,EKeys::Gamepad_RightTrigger}) Turn(K);
    Do([this,Hush]
    {
        Check(!D->bWristUp && Leafed==TEXT("000 00, 000 00, 000 00, 000 00"),FString::Printf(TEXT("with the wrist down both buttons and both triggers turn no page and sound nothing (page, page drawn, read, cues after each: %s)"),*Leafed));
        Hush();
        Key(EKeys::Q,true);
    });
    Wait(.1f);
    for (const FKey& K:{EKeys::RightMouseButton,EKeys::RightMouseButton,EKeys::LeftMouseButton,EKeys::LeftMouseButton}) Turn(K);
    Do([this,Hush]
    {
        Check(D->bWristUp && Leafed==TEXT("111 10, 000 11, 111 21, 000 22"),FString::Printf(TEXT("raised, the right button turns to the log and round to the vitals, then the left one the same, each with one cue (%s)"),*Leafed));
        Hush();
    });
    for (const FKey& K:{EKeys::Gamepad_RightTrigger,EKeys::Gamepad_RightTrigger,EKeys::Gamepad_LeftTrigger,EKeys::Gamepad_LeftTrigger}) Turn(K);
    Do([this]{ Check(D->bWristUp && Leafed==TEXT("111 10, 000 11, 111 21, 000 22"),FString::Printf(TEXT("and so do the two triggers (%s)"),*Leafed)); Tap(EKeys::RightMouseButton); });
    Wait(.1f);
    // The page stays as it was left when the wrist comes down, and a restart begins with the vitals.
    Do([this,Hush]{ Hush(); Key(EKeys::Q,false); });
    Wait(.5f);
    Do([this]{ Before=D->WristPage*10+(D->bReading?1:0); Key(EKeys::Q,true); });
    Wait(.2f);
    Do([this,Pages]
    {
        Check(Before==10 && D->WristPage==1 && D->Dials->Leaf==1 && D->bReading && Pages()==TEXT("00"),FString::Printf(TEXT("lowered on the log and raised again, the wrist shows the log, read only while it is up, and no cue is heard (%s)"),*Pages()));
        Tap(EKeys::R);
    });
    Wait(.2f);
    Do([this,Pages]
    {
        Check(D->bWristUp && D->WristPage==0 && D->Dials->Leaf==0 && !D->bReading && Pages()==TEXT("00"),FString::Printf(TEXT("a restart with the wrist held up begins on the vitals, without a cue (%s)"),*Pages()));
        Key(EKeys::Q,false);
    });
    Wait(.2f);

    // What it says, in whatever order things were found. Nothing on it points the way through the cabin any more, wherever the diver
    // stands or looks. The scanner is mentioned until the locker has been opened: looking at the locker is not enough.
    // bGlance: the second of the two is looked at and not used.
    struct FFound { const TCHAR* Say; EPodPart Order[2]; bool bGlance; const TCHAR* Title; const TCHAR* Words; const TCHAR* More; };
    static const FFound Orders[]={
        {TEXT("nothing seen"),{EPodPart::None,EPodPart::None},false,Dated,Dying,TEXT("")},
        {TEXT("the filter first"),{EPodPart::Filter,EPodPart::None},false,Dated,Housing,TEXT("")},
        {TEXT("the fabricator first"),{EPodPart::Fabricator,EPodPart::None},false,Dated,Stock,Scanner},
        {TEXT("the locker first"),{EPodPart::Locker,EPodPart::None},false,Dated,Dying,TEXT("")},
        {TEXT("the filter, then the fabricator"),{EPodPart::Filter,EPodPart::Fabricator},false,Dated,Stock,Scanner},
        {TEXT("the fabricator, then the filter"),{EPodPart::Fabricator,EPodPart::Filter},false,Dated,Stock,Scanner},
        {TEXT("the filter, then the locker"),{EPodPart::Filter,EPodPart::Locker},false,Dated,Housing,TEXT("")},
        {TEXT("the fabricator, then the locker"),{EPodPart::Fabricator,EPodPart::Locker},false,Dated,Stock,TEXT("")},
        {TEXT("the locker, then the fabricator"),{EPodPart::Locker,EPodPart::Fabricator},false,Dated,Stock,TEXT("")},
        {TEXT("the fabricator, then the locker looked at and left shut"),{EPodPart::Fabricator,EPodPart::Locker},true,Dated,Stock,Scanner}};
    const auto StandAt=[this](EPodPart Which){ Put(Spot(Which),0,0); D->Aim=(Sight(Which)-D->EyeAt()).Rotation(); };
    for (const FFound& F:Orders)
    {
        Do([this]{ Waking(); });
        Wait(.1f);
        for (int32 k=0;k<2;k++)
        {
            const EPodPart Which=F.Order[k];
            if (Which==EPodPart::None) continue;
            Do([StandAt,Which]{ StandAt(Which); });
            Wait(.12f);
            if (!(F.bGlance && k==1)) Do([this]{ Tap(EKeys::E); });
            Wait(.12f);
        }
        Reads();
        Do([this,F]{ Thinks(F.Say,F.Title,FString(F.Words)+F.More); Key(EKeys::Q,false); });
    }
    // The log is held while it is read. What is learned meanwhile stands on it at the next look. The knowledge is given by hand,
    // so that nothing but the log is tried here.
    Do([this]{ Waking(); });
    Wait(.1f);
    Reads();
    Do([this]{ D->Pod.Learn(EPodPart::Fabricator); });
    Wait(.12f);
    Do([this]{ Thinks(TEXT("the fabricator learned of while reading"),Dated,Dying); Key(EKeys::Q,false); });
    Wait(.12f);
    Reads();
    Do([this]{ Thinks(TEXT("the wrist raised again after that"),Dated,FString(Stock)+Scanner); Key(EKeys::Q,false); });

    // Out at once, touching nothing.
    Do([this]{ Waking(); Key(EKeys::W,true); });
    Until(TEXT("straight to the hatch"),6,[this]{ FaceAt(HatchPoint()); return D->bTarget; });
    Do([this]{ Key(EKeys::W,false); });
    Dive();
    Wait(.5f);
    Do([this]{ Check(Unaware() && Untouched() && D->Aimed==EPodPart::None && Failing()==0 && Redrawn()==TEXT("0000"),FString::Printf(TEXT("the diver is out after %.1f s without asking anything"),D->Elapsed)); });
    Reads();
    Do([this]{ Thinks(TEXT("the pod left at once"),Dated,Dying); Key(EKeys::Q,false); });
    Wait(1);
    Home();
    Wait(.2f);
    Do([this]
    {
        Check(Unaware() && Untouched() && !D->bOpen && D->Slid==0 && !D->bReading && Failing()==0 && Redrawn()==TEXT("0000"),TEXT("and finds the pod as it was"));
        const double Gone=FReturnPod::Whole-D->Pod.Left;
        const int32 Draws=D->Panels->Drawn[UReturnPanels::Clock]-Pictures[UReturnPanels::Clock];
        Check(FMath::Abs(Gone-D->Elapsed)<.05 && FMath::Abs(Draws-FMath::FloorToInt32(Gone))<=1,FString::Printf(TEXT("with the clock at %s after %.1f s, drawn %d times"),*D->Pod.Clock(),D->Elapsed,Draws));
    });

    // The views GPT lays beside its own pictures (Art/Cabin/Review).
    Do([this]{ Waking(); Put(FVector(-158,0,P02::StandHalf),0,0); D->Aim=(FVector(-358,0,120)-FVector(-158,0,168)).Rotation(); });
    Wait(.5f);
    Do([this]{ Shot(TEXT("S2-aft")); });
    Wait(.25f);
    Do([this]{ Waking(); Put(FVector(-42,2,P02::StandHalf),0,0); D->Aim=(FVector(100,2,137)-FVector(-42,2,168)).Rotation(); });
    Wait(.5f);
    Do([this]{ Shot(TEXT("S2-service")); });
    Wait(.25f);
    Do([this]{ Waking(); Put(FVector(-239,14,P02::StandHalf),0,0); D->bOpen=true; D->Slid=1; D->Aim=(FVector(-328,-51,104)-FVector(-239,14,108)).Rotation(); Key(EKeys::LeftControl,true); });
    Wait(1.2f);
    Do([this]{ Shot(TEXT("S2-locker-open-low")); Key(EKeys::LeftControl,false); });
    Wait(.5f);
    // The window made larger in the run once left the thermometer's backing at the wrong scale (Dials.cpp). The pictures are for the eye:
    // the tube's dark inside behind the thermometer, under the lit trunk with frost on the glass, in a larger window and back in the first.
    const auto Room=[]
    {
        FVector2D Size(0,0);
        if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(Size);
        return FIntPoint(FMath::RoundToInt(Size.X),FMath::RoundToInt(Size.Y));
    };
    const auto Resize=[this](const FIntPoint& To){ GEngine->Exec(D->GetWorld(),*FString::Printf(TEXT("r.SetRes %dx%dw"),To.X,To.Y)); };
    Do([this,Room]{ Float(FVector(0,30,-290),0,80,V()->TankLitres); V()->Body=33; D->Time=12; Began=Room(); });
    Until(TEXT("aim up at the hatch"),3,[this]{ return FaceAt(HatchPoint()) && D->bTarget; });
    for (int32 i=0;i<2;i++)
    {
        Do([this,Resize,i]{ Resize(i?Began:FIntPoint(1920,1080)); });
        Until(i?TEXT("the window takes its first size again"):TEXT("the window takes its new size"),4,[this,Room,i]{ return Room()==(i?Began:FIntPoint(1920,1080)); });
        Wait(.4f);
        Do([this,i]{ Shot(i?TEXT("S2-visor-after-sizes"):TEXT("S2-visor-1920x1080")); });
        Wait(.3f);
    }
    Do([this]{ D->ResetTrial(); });
    Wait(.2f);
    // Last: the wrist's pages and the visor's corner in pictures, the tank's warnings on both, and the size of the log's letters.
    Wrist();
}

void FReturnRoute::Baseline()
{
    Do([this]{ D->Trial=EReturnTrial::Standard; D->ResetTrial(); });
    Wait(2);
    Do([this]{ Shot(TEXT("A1-waking")); });
    Wait(.4f);
    Until(TEXT("glance down to the left"),4,[this]{ return FaceAt(FVector(-162,-85,0)); });
    Wait(1);
    Do([this]{ Shot(TEXT("A2-floor-window")); });
    Wait(.4f);
    // The hatch from below, then the eye crossing under the rim 2 cm at a time at a grazing angle.
    for (int32 Wide=0;Wide<2;Wide++)
    {
        Do([this,Wide]{ Float(FVector(-70,0,-225-P02::SwimEye),0,0,V()->TankLitres); D->TestOpen=Wide?.6f:-1.f; D->Aim=(FVector(0,0,-40)-D->EyeAt()).Rotation(); });
        Wait(1.2f);
        Do([this,Wide]{ Shot(Wide?TEXT("B2-hatch-open"):TEXT("B1-hatch-closed")); });
        Wait(.4f);
    }
    Do([this]{ D->TestOpen=-1; });
    for (int32 k=0;k<8;k++)
    {
        Do([this,k]{ const FVector Eye(-62+2*k,0,-185); Put(Eye-FVector(0,0,P02::SwimEye),0,0); D->Aim=(FVector(50,0,-118)-Eye).Rotation(); V()->Restore(V()->TankLitres); LastOxygen=-1; });
        Wait(k?.15f:1.f);
        Do([this,k]{ Shot(*FString::Printf(TEXT("B3-rim-%d"),k)); });
        Wait(.25f);
    }
    // The instruments, with the body held where the thermometer points down, up, and nowhere.
    const auto Bathe=[this](float Degrees,float Body,bool bWrist){ Float(FVector(1500,0,-500),180,0,V()->TankLitres); V()->BaseWater=Degrees; V()->Body=Body; Key(EKeys::Q,bWrist); };
    Do([this]{ Float(FVector(1500,0,-500),180,0,V()->TankLitres); Half=V()->BaseWater; D->Comfort=1; });
    struct FState { const TCHAR* Visor; const TCHAR* Wrist; float Water, Body; };
    static const FState States[]={{TEXT("C1-steady"),TEXT("C2-steady-wrist"),6,37},{TEXT("C3-cooling"),TEXT("C4-cooling-wrist"),-18,34},{TEXT("C5-warming"),TEXT("C6-warming-wrist"),16,34},{TEXT("C7-hot"),TEXT("C8-hot-wrist"),60,39.9f}};
    for (const FState& C:States) for (int32 w=0;w<2;w++)
    {
        Do([Bathe,C,w]{ Bathe(C.Water,C.Body,w>0); });
        Wait(8);
        for (int32 k=5;k>0;k--) { Do([this,C,k]{ V()->Body+=(C.Body-V()->Body)/k; }); Wait(.02f); }
        Until(TEXT("a round begins"),4,[this]{ return !D->Dials->Trend || D->Dials->Run<.02f; });
        Do([this,C,w]{ Shot(w?C.Wrist:C.Visor); });
        Wait(.3f);
    }
    Do([this]{ V()->BaseWater=float(Half); D->ResetTrial(); Put(FVector(-200,0,P02::StandHalf),0,0); V()->Body=34; LastOxygen=-1; Key(EKeys::Q,true); });
    Wait(2.5f);
    Do([this]{ Shot(TEXT("C9-air-wrist")); });
    Wait(.3f);
    Do([this]{ Key(EKeys::Q,false); D->Comfort=0; });
    // Home, with the flashlight off and the lamps held at the height of a flash.
    Do([this]{ Float(FVector(2000,0,-500),180,0,V()->TankLitres); Entry=D->FlashTime; D->FlashTime=1.2f; if (D->Beam->IsVisible()) Tap(EKeys::F); });
    Wait(.5f);
    for (int32 Metres:{12,24,35,54})
    {
        Do([this,Metres]
        {
            const FVector Lamps(86,0,-82);
            const FVector Eye=Lamps+FVector(FMath::Sqrt(FMath::Square(Metres*100.+(Metres==35?2:0))-160000.),0,-400);
            Put(Eye-FVector(0,0,P02::SwimEye),0,0);
            D->Aim=(Lamps-Eye).Rotation();
            V()->Restore(V()->TankLitres); LastOxygen=-1;
        });
        Wait(.8f);
        Onset();
        Wait(.1f);
        Do([this,Metres]{ D->Aim=(FVector(86,0,-82)-D->EyeAt()).Rotation(); Note(FString::Printf(TEXT("home  %.1f m away, the lamps have %.2f of their light"),D->HomeFar/100,D->HomeSeen)); Shot(*FString::Printf(TEXT("D-home-%d-m"),Metres)); });
        Wait(.3f);
    }
    // The flashlight on, turning fast at 30 frames a second, and the same view once it is still.
    Do([this]{ D->FlashTime=float(Entry); Tap(EKeys::F); GEngine->SetMaxFPS(30); });
    struct FSweep { const TCHAR* Name; FVector Eye; double Yaw, Pitch; };
    static const FSweep Sweeps[]={{TEXT("ice"),FVector(1300,8,-263),150,20},{TEXT("hull"),FVector(621,-583,-314),140,12},{TEXT("open"),FVector(1500,0,-500),60,-5}};
    for (const FSweep& W:Sweeps) for (int32 Still=0;Still<2;Still++)
    {
        Do([this,W]{ Put(W.Eye-FVector(0,0,P02::SwimEye),W.Yaw-90,W.Pitch); V()->Restore(V()->TankLitres); LastOxygen=-1; });
        Wait(.6f);
        Run(.75f,[this,W](float T){ D->Aim=FRotator(W.Pitch,W.Yaw-90+120*FMath::Min(T,.75f),0); });
        if (Still) { Do([this,W]{ D->Aim=FRotator(W.Pitch,W.Yaw,0); }); Wait(1.2f); }
        Do([this,W,Still]{ D->Aim=FRotator(W.Pitch,W.Yaw,0); Shot(*FString::Printf(TEXT("D-sweep-%s-%s"),W.Name,Still?TEXT("still"):TEXT("moving"))); });
        Wait(.4f);
    }
    Do([this]{ GEngine->SetMaxFPS(120); D->ResetTrial(); });
}

void FReturnRoute::Watch()
{
    if (!bStarted)
    {
        bStarted=true;
        for (int32 i=0;i<3;i++) JointWas[i]=FVector::ZeroVector;
        PlaceWas=D->Place;
    }
    // The countdown's light follows its brightness as meant, unless a test holds it.
    if (D->TestClock<0)
    {
        const float Floor=AReturnDiver::ClockShare(D->ClockLow);
        Unheld++;
        if (D->ClockSeen<1) Flashing++;
        if (D->ClockLight!=AReturnDiver::ClockShare(D->ClockSeen) || (D->ClockLight==1)!=(D->ClockSeen==1) || D->ClockLight<Floor-.0001f || D->ClockSeen>1) Mislit++;
        DimmestLight=FMath::Min(DimmestLight,D->ClockLight);
    }
    const double At=D->Time-Clock;
    const auto Mark1=[this,At](const TCHAR* Name){ if (!When.Contains(Name)) When.Add(Name,At); };
    const bool bIn=D->Place==EReturnPlace::Hatch, bReset=D->Resets!=LastResets;
    if (bIn && PlaceWas==EReturnPlace::Hatch && !bReset && D->Heading!=HeadWas) BackTurns++;
    HeadWas=D->Heading;
    const FVector Boots=(D->Body->Where(TEXT("Boot_L"))+D->Body->Where(TEXT("Boot_R")))/2-FVector(0,0,D->Sole);
    // Landings counted by what the feet did, to compare with what the game announced.
    if (bReset) bBelowDeck=false;
    if (bIn && Boots.Z<P02::Deck-20) bBelowDeck=true;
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
        if (D->EyeAt().Z<P02::Water) Mark1(TEXT("glass in"));
    }
    if (bIn && D->Heading<0)
    {
        if (D->EyeAt().Z>=P02::Water) Mark1(TEXT("glass out"));
        if (!D->bBoots) Mark1(TEXT("boots out"));
    }
    if (D->Place==EReturnPlace::Cabin && D->Through>0)
    {
        if (D->Seal<1) Mark1(TEXT("visor lifts"));
        if (D->Seal<=0) Mark1(TEXT("visor open"));
        if (D->Sag>SagMost) { SagMost=D->Sag; When.Add(TEXT("knees deepest"),At); }
        if (D->GetVelocity().Size2D()<5 && !D->bIsCrouched && D->bFell) Stray=FMath::Max(Stray,FMath::Abs(Boots.Z-(D->GetActorLocation().Z-P02::StandHalf)));   // the capsule itself floats 2 cm up
    }
    // The promise made .2 s before the glass breaks the surface.
    const float Breach=D->Emerge();
    if (Breach>0 && Breach<=.2f && Foretold<0) Foretold=D->Time+Breach;
    if (Foretold>0 && bIn && D->Heading<0 && D->EyeAt().Z>=P02::Water && !When.Contains(TEXT("promise"))) { Wrong=FMath::Abs(D->Time-Foretold); Mark1(TEXT("promise")); }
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
                UE_LOG(LogTemp,Display,TEXT("P02 slow  %.0f ms at step %d, %s, x %.0f z %.0f, pitch %.0f yaw %.0f. Last frame: game %.1f, render %.1f, RHI %.1f, GPU %.1f ms"),Wall*1000,Step,
                    D->Place==EReturnPlace::Cabin?TEXT("cabin"):D->Place==EReturnPlace::Water?TEXT("water"):TEXT("hatch"),D->GetActorLocation().X,D->GetActorLocation().Z,D->Aim.Pitch,D->Aim.Yaw,
                    FPlatformTime::ToMilliseconds(GGameThreadTime),FPlatformTime::ToMilliseconds(GRenderThreadTime),FPlatformTime::ToMilliseconds(GRHIThreadTime),FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
        }
    }
    for (const FKey& K:Release) Key(K,false);
    Release.Reset();
    Mouse=FVector2D::ZeroVector;
    if ((D->EyeAt().Z<P02::Water || D->Place==EReturnPlace::Water) && !D->Sealed()) Breaches++;
    // The plates must be fully apart whenever a body passes between them.
    if (D->Place==EReturnPlace::Hatch && FMath::Abs(D->EyeAt().Z-P02::Deck)<30 && D->Open<(D->Track.Num()-1)/60.f-1e-4f) Pinched++;
    // The lamp hand keeps still while the helmet panes move, is out again before they open, and tucks only once they are shut.
    const bool bPanes=D->Seal>0 && D->Seal<1;
    const FVector Hand=InView(TEXT("Hand_R"));
    // The order the director asked for. Down: visor, drop, splash. Up: splash, footing, visor.
    if (D->Place==EReturnPlace::Hatch && D->Heading>0 && D->Seal<1 && D->Passage>PassageWas) Rushed++;
    PassageWas=D->Passage;
    if (D->Seal>0 && D->Seal<1 && (D->Visor->Running() || (D->Place==EReturnPlace::Cabin && D->Settled<D->SettleTime && !bPanesWere))) Hasty++;
    const bool bUnderNow=D->EyeAt().Z<P02::Water;
    if (D->Place==EReturnPlace::Hatch && bUnderNow!=bUnderWas && D->Resets==LastResets) { Surfaces++; if (D->Visor->Running() && D->Visor->Down()==bUnderNow && D->Visor->Since()<.12f) Splashes++; }
    bUnderWas=bUnderNow;
    if (bPanes && !bPanesWere)
    {
        Grip=Hand;
        Moves++;
        if (D->Place==EReturnPlace::Cabin && !D->bAway && D->Through>0 && D->RiseBeat<1.54f) Short++;
    }
    if (bPanes && !D->bAway) Drift=FMath::Max(Drift,FVector::Dist(Hand,Grip));   // a hand that holds a tool. An open one hangs free (Step 03)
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
    // A docked tank may fill anywhere. The same worn tank may rise only on the cabin emergency supply.
    if (LastOxygen>=0 && D->Resets==LastResets && D->Stores.WornTank()==LastWorn)
    {
        const bool bFed=D->Place==EReturnPlace::Cabin && D->Pod.bRescue;
        if (V()->Oxygen>LastOxygen && !bFed) Refills++;
        else if (V()->Oxygen<LastOxygen && !D->OnTank()) Leaks++;
    }
    LastOxygen=V()->Oxygen;
    LastResets=D->Resets;
    LastWorn=D->Stores.WornTank();
    if (!bNeedful && V()->Health!=100) HealthLost++;   // Step 07 alone starves the diver, on purpose
    if (Step<Steps.Num())
    {
        Since+=Dt;
        if (Steps[Step](Since)) { Step++; Since=0; }
    }
    else if (!bDone)
    {
        bDone=true;
        Check(Breaches==0,FString::Printf(TEXT("whole trial: helmet open under water on %d frames"),Breaches));
        Check(Refills==0 && Leaks==0,FString::Printf(TEXT("whole trial: the tank rose without the filter's feed on %d frames and drained off the tank on %d"),Refills,Leaks));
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
        Check(BackTurns==0,FString::Printf(TEXT("whole trial: the diver turned back in the hatch %d times"),BackTurns));
        Check(HealthLost==0,FString::Printf(TEXT("whole trial: health moved on %d frames"),HealthLost));
        Pace(1);
        Note(FString::Printf(TEXT("frames  %llu rendered, %d over 50 ms: %d at a capture, %d at a strobe flash, %d others, the longest of those %.0f ms (%s, %s)"),
            GFrameCounter,Hitches,ShotHitches,FlashHitches,Hitches-ShotHitches-FlashHitches,Worst*1000,WITH_EDITOR?TEXT("editor-hosted"):TEXT("packaged"),bQuiet?TEXT("captures off"):TEXT("captures on")));
        if (Failed) { UE_LOG(LogTemp,Error,TEXT("P02 route completed  checks=%d failed=%d"),Checks,Failed); }
        else { UE_LOG(LogTemp,Display,TEXT("P02 route completed  checks=%d failed=0"),Checks); }
        UKismetSystemLibrary::QuitGame(D,PC,EQuitPreference::Quit,false);
    }
    for (const auto& Held:Sticks) PC->InputKey(FInputKeyEventArgs::CreateSimulated(Held.Key,IE_Axis,Held.Value,1));
    if (Mouse.X!=0) PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseX,IE_Axis,float(Mouse.X/PC->MouseDegrees),1));
    if (Mouse.Y!=0) PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseY,IE_Axis,float(Mouse.Y/PC->MouseDegrees),1));
}

// -ReturnFrom=equip runs this alone. Step 03: every thing has one owner and one weight, a refusal moves nothing, and the hand shows what it owns.
void FReturnRoute::Equip()
{
    // Step 06 made the filter fill the connected tank in the cabin. These checks are about the stores, and give the tanks litres of their
    // own to follow through an exchange, so the feed is held here. The filter has its own route, -ReturnFrom=filter.
    D->TestFeed=false;
    const auto Head=[this](const TCHAR* Name){ const FReturnItem& I=D->Stores.Items[D->Stores.Find(Name)]; return UReturnPack::Slot(I.In,I.X,I.Y); };   // the first cell of a thing
    const auto Click=[this](const FKey& K){ Do([this,K]{ Key(K,true); }); Wait(.12f); Do([this,K]{ Key(K,false); }); Wait(.15f); };
    const auto Aim=[this](TFunction<FVector2D()> At){ Do([this,At]{ D->Pack->Cursor=At(); }); Wait(.08f); };   // test setup: the pointer put where a hand would bring it
    const auto Drag=[this,Aim](TFunction<FVector2D()> From,TFunction<FVector2D()> To,const TCHAR* Picture=nullptr)
    {
        Aim(From);
        Do([this]{ Key(EKeys::LeftMouseButton,true); });
        Wait(.12f);
        Aim(To);
        if (Picture) { Wait(.2f); Do([this,Picture]{ Shot(Picture); }); Wait(.3f); }
        Do([this]{ Key(EKeys::LeftMouseButton,false); });
        Wait(.15f);
    };
    const auto Tally=[this]
    {
        PlacedWas=D->Sound->Heard(TEXT("Item_Place")); BlockWas=D->Sound->Heard(TEXT("Item_Blocked"));
        GrantWas=D->Pack->Placed; RefuseWas=D->Pack->Blocked; CancelWas=D->Pack->Cancelled;
    };
    // Since the last mark: transfers granted and refused, drags let go, and the two cues heard.
    const auto Tallied=[this]{ return FString::Printf(TEXT("%d%d%d%d%d"),D->Pack->Placed-GrantWas,D->Pack->Blocked-RefuseWas,D->Pack->Cancelled-CancelWas,D->Sound->Heard(TEXT("Item_Place"))-PlacedWas,D->Sound->Heard(TEXT("Item_Blocked"))-BlockWas); };

    // The rules, asked of the stores directly.
    Do([this]
    {
        Waking();
        FReturnStores& S=D->Stores;
        FString Why;
        const int32 Meal=S.Find(TEXT("Meal_1")), Lamp=S.Find(TEXT("Lamp")), Scan=S.Find(TEXT("Scanner")), Tank=S.Find(TEXT("Tank")), Worn=S.WornTank();
        Check(S.Sound(Why) && S.Free(EStore::Locker)==44 && FMath::IsNearlyEqual(S.Mass(EStore::Locker),10.f) && S.Load()==0 && S.Held()<0 && D->Shown==0 && D->bAway && !D->Beam->IsVisible(),
            FString::Printf(TEXT("a new trial: eight things of %.1f kg in %d cells of the locker, %.1f kg carried, the hand empty and no beam %s"),S.Mass(EStore::Locker),60-S.Free(EStore::Locker),S.Load(),*Why));
        Check(S.Move(Meal,EStore::Hands,0,0,true)==EDeny::ToolsOnly && S.Move(Meal,EStore::Belt,1,0,true)==EDeny::ToolsOnly && S.Move(Lamp,EStore::Worn,0,0,true)==EDeny::TankOnly
            && S.Move(Worn,EStore::Suit,0,0,true,false)==EDeny::Dry && S.Quick(Worn,true)==EDeny::TankOnly && S.Items[Meal].In==EStore::Locker && S.Items[Lamp].In==EStore::Locker && S.WornTank()==Worn,
            TEXT("wrong slot: a meal is refused by the hand and the belt, a lamp by the tank's place, and the connected tank cannot be set down underwater"));
        Check(S.Move(Tank,EStore::Suit,4,0,true)==EDeny::Outside && S.Move(Tank,EStore::Suit,0,2,true)==EDeny::Outside && S.Items[Tank].In==EStore::Locker,TEXT("off the edge: the spare tank is refused where its footprint leaves the grid"));
        Check(S.Equip(0)==EDeny::BeltEmpty && S.Equip(1)==EDeny::BeltEmpty && S.Held()<0,TEXT("empty belt: either position is refused and the hand stays empty"));
        bool bAll=true;
        for (int32 i=0;i<8;i++) bAll&=S.Quick(i,true)==EDeny::None;
        Check(bAll && FMath::IsNearlyEqual(S.Load(),10.f) && S.Free(EStore::Suit)==4 && S.Free(EStore::Locker)==60 && S.Sound(Why),
            FString::Printf(TEXT("all eight packed: %.1f kg carried, %d cells of the suit free, the locker empty %s"),S.Load(),S.Free(EStore::Suit),*Why));
        Check(S.Move(Lamp,EStore::Suit,1,0,true)==EDeny::Occupied || S.Items[Lamp].X==1,TEXT("collision: a place under another thing is refused"));
        const int32 Free=S.Free(EStore::Suit);
        const bool bBelt=S.Move(Lamp,EStore::Belt,0,0,true)==EDeny::None;
        Check(bBelt && S.Free(EStore::Suit)==Free+2 && FMath::IsNearlyEqual(S.Load(),10.f),FString::Printf(TEXT("cargo to the belt: its two cells are free again, %d now, and its weight is still carried, %.1f kg"),S.Free(EStore::Suit),S.Load()));
        const bool bHand=S.Move(Scan,EStore::Hands,0,0,true)==EDeny::None;
        // Test weights of no mass fill what is left of the cargo, so the full pack can be asked about.
        for (int32 Y=0;Y<FReturnStores::SuitH;Y++)
            for (int32 X=0;X<FReturnStores::SuitW;X++)
                if (S.At(EStore::Suit,X,Y)<0) { FReturnItem F; F.Name=F.Label=TEXT("Filler"); F.In=EStore::Suit; F.X=X; F.Y=Y; S.Items.Add(F); }
        Check(bHand && S.Free(EStore::Suit)==0 && S.Stow(Scan)==EDeny::NoFootprint && S.Held()==Scan,TEXT("full pack: stowing the held scanner is refused for want of a footprint, and it stays in the hand"));
        Check(S.Equip(0)==EDeny::None && S.Held()==Lamp && S.At(EStore::Belt,0,0)==Scan && S.Free(EStore::Suit)==0 && FMath::IsNearlyEqual(S.Load(),10.f),TEXT("full pack: Hands and the belt tool change places in one move, with no cell free"));
        const bool bHolster=S.Equip(1)==EDeny::None && S.Held()<0 && S.At(EStore::Belt,1,0)==Lamp && S.At(EStore::Belt,0,0)==Scan && S.Free(EStore::Suit)==0 && FMath::IsNearlyEqual(S.Load(),10.f);
        Check(bHolster && S.Equip(1)==EDeny::None && S.Held()==Lamp && S.At(EStore::Belt,1,0)<0 && S.At(EStore::Belt,0,0)==Scan,
            TEXT("full pack: the empty belt position takes the held lamp and gives it back, the other position and the load unchanged"));
        FReturnStores Full=S;
        FReturnStores HeavyLoad=Full;
        HeavyLoad.Items.SetNum(FReturnStores::Fixed);
        Check(HeavyLoad.Free(EStore::Suit)>=6 && HeavyLoad.UnequipTank(true)==EDeny::Mass && HeavyLoad.WornTank()==Worn,
            TEXT("Unequip refuses 15 kg even with cargo cells open"));
        FReturnStores NoRoom=Full;
        NoRoom.Items[Lamp].Kg=0; // 9 kg plus the tank fits the mass limit, isolating the footprint refusal
        Check(NoRoom.Free(EStore::Suit)==0 && NoRoom.UnequipTank(true)==EDeny::NoFootprint && NoRoom.WornTank()==Worn,
            TEXT("full cargo blocks Unequip even at a legal weight"));
        FReturnStores TestTank;
        TestTank.Reset(false);
        const int32 Connected=TestTank.WornTank();
        Check(TestTank.Move(Connected,EStore::Suit,4,0,true,true)==EDeny::Outside &&
            TestTank.Move(Connected,EStore::Locker,7,3,false,true)==EDeny::Outside &&
            TestTank.Move(Connected,EStore::Locker,2,0,true,true)==EDeny::Occupied &&
            TestTank.WornTank()==Connected && TestTank.Items[Connected].Litres==200 && TestTank.Load()==0,
            TEXT("outside cargo, closed locker and obstructed locker drops leave the original tank connected"));
        TestTank.Items[TestTank.Find(TEXT("Lamp"))].Kg=10;
        TestTank.Quick(TestTank.Find(TEXT("Lamp")),true);
        Check(TestTank.Move(Connected,EStore::Suit,2,1,false,true)==EDeny::Mass && TestTank.WornTank()==Connected &&
            TestTank.Load()==10,TEXT("an overweight drag cannot disconnect the tank"));
        TestTank.Reset(false);
        Check(TestTank.UnequipTank(false)==EDeny::Dry && TestTank.WornTank()==Connected && TestTank.UnequipTank(true)==EDeny::None &&
            TestTank.WornTank()<0 && TestTank.Items[Connected].In==EStore::Suit && TestTank.Free(EStore::Suit)==14 && TestTank.Load()==5 &&
            TestTank.Sound(Why),TEXT("Unequip requires dry air and moves a tank into cargo with its mass and footprint"));
        Check(Full.Exchange(false)==EDeny::None && Full.WornTank()==Tank && Full.Free(EStore::Suit)==0 && Full.Items[Worn].Litres==200 &&
            FString(Full.Items[Worn].Label)==TEXT("Oxygen Tank") && FString(Full.Items[Tank].Label)==TEXT("Oxygen Tank"),TEXT("two full Oxygen Tanks exchange with no room in cargo"));
        S.Items.SetNum(9);
        FReturnItem Heavy; Heavy.Name=Heavy.Label=TEXT("Weight"); Heavy.Kg=5;
        S.Move(Lamp,EStore::Suit,0,0,true);   // out of the way
        S.Items.Add(Heavy);
        const bool bOver=S.Items[9].In==EStore::Locker && S.Quick(9,true)==EDeny::Mass && FMath::IsNearlyEqual(S.Excess,1.f) && S.Items[9].In==EStore::Locker;
        Check(bOver,FString::Printf(TEXT("mass limit: 5 kg more than the 10 carried is refused, %.1f kg over"),S.Excess));
        S.Items.SetNum(9);
        S.Items[Worn].Litres=96;
        const int32 X=S.Items[Tank].X, Y=S.Items[Tank].Y;
        Check(S.Exchange(false)==EDeny::None && S.WornTank()==Tank && S.Items[Tank].Litres==200 && S.Items[Worn].Litres==96 && S.Items[Worn].In==EStore::Suit && S.Items[Worn].X==X && S.Items[Worn].Y==Y
            && FMath::IsNearlyEqual(S.Load(),10.f) && S.Sound(Why),FString::Printf(TEXT("tanks: the spare is connected with its 200 L, the other lies in its place with its 96 L, and the load is %.1f kg %s"),S.Load(),*Why));
        Check(S.Exchange(false)==EDeny::None && S.WornTank()==Worn && S.Items[Worn].Litres==96 && S.Items[Tank].Litres==200,TEXT("tanks again: each comes back as itself"));
        Note(FString::Printf(TEXT("stores  %d changes and %d refusals asked directly"),S.Changes,S.Refusals));
        // The log follows where the scanner really is, not whether the locker was opened.
        D->Pod.Learn(EPodPart::Fabricator);
        D->Pod.Learn(EPodPart::Locker);
        FString Title, Words;
        D->Pod.bScannerStored=false;
        D->Pod.Thought(Title,Words);
        const bool bGone=!Words.Contains(TEXT("SCANNER"));
        D->Pod.bScannerStored=true;
        D->Pod.Thought(Title,Words);
        Check(bGone && Words.Contains(TEXT("SCANNER IN THE LOCKER")),TEXT("the log: with the locker opened it still names the scanner while that lies there, and no longer once it is taken"));
        Waking();   // nothing of this may reach the hand
    });

    // The player's way: the door, and the screen that comes up with it.
    Post(EPodPart::Locker,TEXT("the locker"),false);
    Do([this,Tally]{ ResetsWas=D->Resets; Tally(); Tap(EKeys::E); });
    Until(TEXT("the equipment screen comes up as the door reaches its stop"),3,[this]{ return D->Pack->bOpen; });
    Wait(.4f);
    Do([this]
    {
        int32 Lying=0;
        for (const auto& Part:D->Stock) if (Part.Value && Part.Value->IsVisible()) Lying++;
        Check(D->Slid>=1 && D->Scene.bLocker && Lying==8 && D->Cues->Offer==EReturnOffer::None && !D->Pod.bScannerStored==false,
            FString::Printf(TEXT("the open locker: %d of its 8 things lie in the insert, the screen shows it and the prompt is away"),Lying));
        AimWas=D->Aim;
        Shot(TEXT("S3-locker"));
    });
    Wait(.3f);
    // Put away at the locker, the screen takes the door with it, and one press at the locker brings both back (director, 18 December).
    Do([this]{ Slides[1]=D->Sound->Heard(TEXT("Locker_Close")); });
    Click(EKeys::Tab);
    Do([this]{ Check(!D->Pack->bOpen && !D->bOpen && D->Sound->Heard(TEXT("Locker_Close"))==Slides[1]+1,TEXT("Tab at the open locker: the screen goes and the door starts up, once with its cue")); });
    Until(TEXT("the door rises behind the closed screen and OPEN is offered"),3,[this]{ return D->Slid==0 && D->Cues->Offer==EReturnOffer::Open; });
    Do([this]{ Slides[0]=D->Sound->Heard(TEXT("Locker_Open")); Tap(EKeys::E); });
    Until(TEXT("one press at the shut locker brings the screen back"),3,[this]{ return D->Pack->bOpen; });
    Do([this]{ Check(D->bOpen && D->Slid>=1 && D->Scene.bLocker && D->Sound->Heard(TEXT("Locker_Open"))==Slides[0]+1,TEXT("opened again by one press: the door is down, the screen is up with the locker in reach, one cue")); });
    Wait(.3f);
    // The stock as it stands in the insert: the parked lamp is dark (GPT, revision 5). Test setup: the screen alone is lifted off for the picture.
    Do([this]{ D->Pack->Hide(); });
    Wait(.3f);
    Do([this]{ Check(!D->Pack->bOpen && D->bOpen && D->Stock[TEXT("Lamp")]->IsVisible() && !D->Beam->IsVisible(),TEXT("the stock behind the screen: the lamp stands in its cradle, unlit")); Shot(TEXT("S3-docked")); });
    Wait(.3f);
    Click(FKey(PC->PackKey));
    Do([this,Tally]{ Check(D->Pack->bOpen && D->Scene.bLocker,TEXT("Tab at the open locker brings the screen back with the locker in reach")); Tally(); });
    Wait(.3f);
    const auto TankSlot=[]{ return UReturnPack::Slot(EStore::Worn,0,0).GetCenter(); };
    const auto CargoDrop=[]{ return UReturnPack::Slot(EStore::Suit,2,1).GetCenter(); };
    const auto LockerDrop=[]{ return UReturnPack::Slot(EStore::Locker,7,3).GetCenter(); };
    Do([this]{ V()->Oxygen=96; LastOxygen=-1; });
    Drag(TankSlot,CargoDrop);
    Do([this]{
        const FReturnStores& S=D->Stores;
        const int32 Off=S.At(EStore::Suit,2,1);
        FString Why;
        Check(Off>=0 && S.Items[Off].Litres==96 && S.WornTank()<0 && V()->Oxygen==0 && S.Free(EStore::Suit)==14 &&
            S.Load()==5 && S.Sound(Why),TEXT("drag off into cargo at 2,1 disconnects the 96 L tank and uses six cells and 5 kg"));
        Shot(TEXT("S3-unequipped"));
    });
    Wait(.3f);
    Drag(CargoDrop,TankSlot);
    Do([this]{
        const FReturnStores& S=D->Stores;
        Check(S.WornTank()>=0 && V()->Oxygen==96 && S.Free(EStore::Suit)==20 && S.Load()==0,
            TEXT("drag from cargo onto the empty slot reconnects 96 L and frees the cargo"));
    });
    Drag(TankSlot,LockerDrop);
    Do([this]{
        const FReturnStores& S=D->Stores;
        const int32 Off=S.At(EStore::Locker,7,3), Other=S.At(EStore::Locker,0,0);
        FString Why;
        Check(Off>=0 && S.Items[Off].Litres==96 && Other>=0 && S.Items[Other].Litres==200 && S.WornTank()<0 &&
            V()->Oxygen==0 && S.Mass(EStore::Locker)==15 && S.Load()==0 && S.Sound(Why),
            TEXT("drag off into locker at 7,3 leaves independent 96 L and 200 L tanks in storage"));
    });
    Drag(LockerDrop,TankSlot);
    Do([this,Tally]{
        const FReturnStores& S=D->Stores;
        Check(S.WornTank()>=0 && V()->Oxygen==96 && S.At(EStore::Locker,7,3)<0 && S.Mass(EStore::Locker)==10 &&
            S.Exchanges==0,TEXT("drag the selected locker tank back onto the empty slot without swapping the spare"));
        V()->Oxygen=200; LastOxygen=-1;
        Tally();
    });
    Drag([Head]{ return Head(TEXT("Lamp")).GetCenter(); },[]{ return UReturnPack::Slot(EStore::Suit,0,0).GetCenter(); });
    Do([this,Tallied,Tally]
    {
        const FReturnItem& I=D->Stores.Items[D->Stores.Find(TEXT("Lamp"))];
        const auto* Part=D->Stock.Find(TEXT("Lamp"));
        Check(I.In==EStore::Suit && I.X==0 && I.Y==0 && Tallied()==TEXT("10010") && Part && *Part && !(*Part)->IsVisible() && D->Stores.Held()<0,
            FString::Printf(TEXT("dragged from the locker to the cargo: the lamp lies at 0,0, its cradle is empty, one transfer and one cue (%s)"),*Tallied()));
        Tally();
    });
    Drag([Head]{ return Head(TEXT("Tank")).GetCenter(); },[]{ return UReturnPack::Slot(EStore::Suit,4,0).GetCenter(); },TEXT("S3-conflict"));
    Drag([Head]{ return Head(TEXT("Scanner")).GetCenter(); },[]{ return UReturnPack::Slot(EStore::Suit,0,1).GetCenter(); });
    Do([this,Tallied,Tally]
    {
        const FReturnStores& S=D->Stores;
        Check(S.Items[S.Find(TEXT("Tank"))].In==EStore::Locker && S.Items[S.Find(TEXT("Scanner"))].In==EStore::Locker && Tallied()==TEXT("02002") && D->Pack->Why==EDeny::Occupied,
            FString::Printf(TEXT("wrong fit: the tank off the edge and the scanner onto the lamp are refused, each once with its cue, and both stay in the locker (%s, told %s)"),*Tallied(),*D->Pack->Reason(S)));
        Tally();
    });
    // A drag let go of with Esc.
    Aim([Head]{ return Head(TEXT("Scanner")).GetCenter(); });
    Do([this]{ Key(EKeys::LeftMouseButton,true); });
    Wait(.12f);
    Aim([]{ return UReturnPack::Slot(EStore::Suit,2,2).GetCenter(); });
    Click(EKeys::Escape);
    Do([this]{ Key(EKeys::LeftMouseButton,false); });
    Wait(.15f);
    Do([this,Tallied]
    {
        const FReturnStores& S=D->Stores;
        Check(S.Items[S.Find(TEXT("Scanner"))].In==EStore::Locker && !D->Pack->Busy() && !D->bOpen && D->Pack->Carry<0 && Tallied()==TEXT("00100"),FString::Printf(TEXT("Esc mid-drag closes storage and leaves the scanner in place (%s)"),*Tallied()));
    });
    Until(TEXT("locker ready after cancelling the drag"),3,[this]{ return D->Slid==0 && D->Cues->Offer==EReturnOffer::Open; });
    Do([this]{ Tap(EKeys::E); });
    Until(TEXT("locker reopens after Esc"),3,[this]{ return D->Pack->bOpen; });
    Do([this,Tally]
    {
        Tally();
        Key(EKeys::LeftControl,true);
    });
    Aim([Head]{ return Head(TEXT("Kit")).GetCenter(); });
    Click(EKeys::LeftMouseButton);
    Do([this]{ Key(EKeys::LeftControl,false); });
    // The scanner's own actions, and the belt's wheel for a place on it.
    Aim([Head]{ return Head(TEXT("Scanner")).GetCenter(); });
    Click(EKeys::RightMouseButton);
    Do([this,Tallied]
    {
        const FReturnStores& S=D->Stores;
        const FReturnItem& Kit=S.Items[S.Find(TEXT("Kit"))];
        const TArray<int32> Want={UReturnPack::InHands,UReturnPack::OnBelt,UReturnPack::TakeIt,UReturnPack::Inspect};
        Check(Kit.In==EStore::Suit && Kit.X==1 && Kit.Y==0 && Tallied()==TEXT("10010"),FString::Printf(TEXT("Ctrl and a click: the kit goes to the first free footprint of the cargo, 1,0 (%s)"),*Tallied()));
        Check(D->Pack->Menu==S.Find(TEXT("Scanner")) && D->Pack->Acts==Want,TEXT("the locker scanner offers Put in hands, Put on belt, Take and Inspect"));
        D->Pack->Cursor+=FVector2D(60,6+34*1.5);   // the second row
    });
    Wait(.1f);
    Click(EKeys::LeftMouseButton);
    Aim([]{ return FVector2D(690,450); });
    Do([this]{ Check(D->Pack->Wheel==2 && D->Pack->Chosen==0,TEXT("Put on belt: the wheel is up and the pointer is on position 01")); Shot(TEXT("S3-wheel")); });
    Wait(.3f);
    Click(EKeys::LeftMouseButton);
    Do([this,Tallied,Tally]
    {
        const FReturnStores& S=D->Stores;
        Check(S.At(EStore::Belt,0,0)==S.Find(TEXT("Scanner")) && D->Pack->Wheel==0 && Tallied()==TEXT("20020") && S.Held()<0,FString::Printf(TEXT("the scanner is on the belt at 01, out of the locker, with one cue of its own (%s)"),*Tallied()));
        Tally();
        Key(EKeys::LeftAlt,true);
    });
    Aim([Head]{ return Head(TEXT("Lamp")).GetCenter(); });
    Click(EKeys::LeftMouseButton);
    Do([this,Tallied]
    {
        const FReturnStores& S=D->Stores;
        Key(EKeys::LeftAlt,false);
        Check(S.Held()==S.Find(TEXT("Lamp")) && S.Free(EStore::Suit)==18 && Tallied()==TEXT("10000") && D->Sound->Heard(TEXT("Tool_Draw"))==1 && D->Shown==1 && !D->bAway,
            FString::Printf(TEXT("Alt and a click: the lamp is in the hand, its cells are free, and the hand's own cue sounds in place of the other (%s, drawn %d)"),*Tallied(),D->Sound->Heard(TEXT("Tool_Draw"))));
    });
    Wait(.6f);
    // Inspect the worn tank, then equip the locker tank over it.
    Do([this]{ V()->Oxygen=96; LastOxygen=-1; });
    Aim([]{ return UReturnPack::Slot(EStore::Worn,0,0).GetCenter(); });
    Click(EKeys::RightMouseButton);
    Do([this]{
        const TArray<int32> Want={UReturnPack::Unequip,UReturnPack::Inspect};
        Check(D->Pack->Acts==Want,TEXT("the worn tank offers Unequip and Inspect"));
        D->Pack->Cursor+=FVector2D(60,57);
    });
    Wait(.1f);
    Click(EKeys::LeftMouseButton);
    Do([this]{ Check(D->Pack->Inspected==D->Stores.WornTank() && V()->Oxygen==96,TEXT("Inspect opens details without moving the tank")); Shot(TEXT("S3-inspect")); });
    Click(EKeys::LeftMouseButton);
    Aim([Head]{ return Head(TEXT("Tank")).GetCenter(); });
    Click(EKeys::RightMouseButton);
    Do([this]{
        const TArray<int32> Want={UReturnPack::Equip,UReturnPack::TakeIt,UReturnPack::Inspect};
        Check(D->Pack->Acts==Want,TEXT("the locker tank offers Equip, Take and Inspect"));
        D->Pack->Cursor+=FVector2D(60,23);
    });
    Wait(.1f);
    Click(EKeys::LeftMouseButton);
    Do([this,Tally]
    {
        const FReturnStores& S=D->Stores;
        const FReturnItem& Off=S.Items[S.Spare()];
        FString Why;
        Check(D->HandClip==nullptr && D->Beam->IsVisible() && D->Shown==1,TEXT("the hand has settled with the lamp lit"));
        Check(V()->Oxygen==200 && FMath::IsNearlyEqual(Off.Litres,96.f,.01f) && Off.In==EStore::Locker && Off.X==0 && Off.Y==0 && S.Exchanges==1 && S.Sound(Why),
            FString::Printf(TEXT("exchange in the cabin: %.0f L connected, the tank taken off lies in the locker at %d,%d with %.1f L %s"),V()->Oxygen,Off.X,Off.Y,Off.Litres,*Why));
        Shot(TEXT("S3-packed"));
        Tally();
    });
    Wait(.3f);
    // Test setup: the screen alone is lifted off for the picture of the insert, and Tab puts it back.
    Do([this]{ D->Pack->Hide(); });
    Wait(.3f);
    Do([this]{ Shot(TEXT("S3-insert")); });
    Wait(.3f);
    Click(FKey(PC->PackKey));
    Do([this]{ Slides[1]=D->Sound->Heard(TEXT("Locker_Close")); });
    Click(EKeys::Escape);
    Do([this]{ Check(!D->Pack->bOpen && !D->bOpen && D->Aim.Equals(AimWas,.01) && D->Sound->Heard(TEXT("Locker_Close"))==Slides[1]+1,TEXT("Esc closes the screen and the door with it, once with its cue, and the view is where it was")); });
    Until(TEXT("the door rises and OPEN is offered again"),3,[this]{ return D->Slid==0 && D->Cues->Offer==EReturnOffer::Open; });
    // The controller: X at the locker, the D-pad, A to pick up and to place, X to send across, B to leave. None of its test controls may answer meanwhile.
    Click(EKeys::Gamepad_FaceButton_Left);
    Until(TEXT("controller: X at the shut locker brings the door down and the screen up"),3,[this]{ return D->Pack->bOpen; });
    Wait(.2f);
    for (int32 i=0;i<4;i++) Click(EKeys::Gamepad_DPad_Right);
    Click(EKeys::Gamepad_DPad_Down);
    Click(EKeys::Gamepad_FaceButton_Bottom);
    Do([this]{ Check(D->Pack->bOpen && D->bOpen && D->Pack->Carry==D->Stores.Find(TEXT("Meal_1")),TEXT("controller: X opens the locker and the screen on it, and A picks up the meal at 4,1")); });
    for (int32 i=0;i<5;i++) Click(EKeys::Gamepad_DPad_Left);
    Click(EKeys::Gamepad_FaceButton_Bottom);
    Do([this,Tallied,Tally]
    {
        const FReturnItem& I=D->Stores.Items[D->Stores.Find(TEXT("Meal_1"))];
        Check(I.In==EStore::Suit && I.X==4 && I.Y==1 && Tallied()==TEXT("10010"),FString::Printf(TEXT("controller: the D-pad crosses to the cargo and A places the meal at %d,%d (%s)"),I.X,I.Y,*Tallied()));
        Tally();
    });
    Click(EKeys::Gamepad_FaceButton_Left);
    Click(EKeys::Gamepad_FaceButton_Right);
    Do([this,Tallied]
    {
        const FReturnItem& I=D->Stores.Items[D->Stores.Find(TEXT("Meal_1"))];
        Check(I.In==EStore::Locker && !D->Pack->bOpen && !D->bOpen && Tallied()==TEXT("10010") && D->Resets==ResetsWas && D->Trial==EReturnTrial::Standard && D->Place==EReturnPlace::Cabin,
            FString::Printf(TEXT("controller: X sends it back, B closes the screen and the door, and no test control answered (%s, %d restarts)"),*Tallied(),D->Resets-ResetsWas));
    });

    // The belt in play. Hold, point, release: the hand's tool is replaced at frame 17 of its clip, never before.
    Do([this,Tally]{ Put(P02::Start,0,0); Tally(); AimWas=D->Aim; Key(FKey(PC->BeltKey),true); });
    Run(.25f,[this](float){ Mouse.X-=3; });
    Do([this]
    {
        Check(D->Pack->Wheel==1 && D->Pack->Chosen==0 && D->Aim.Equals(AimWas,.01) && D->Stores.Held()==D->Stores.Find(TEXT("Lamp")),TEXT("the belt held: the wheel takes the pointer, 01 is lit, the view stays and nothing has changed hands"));
        Shot(TEXT("S3-belt"));
    });
    Wait(.3f);
    Do([this]{ Key(FKey(PC->BeltKey),false); DrawFrom=D->Elapsed; });
    Until(TEXT("the scanner comes up in the hand"),2,[this]{ return D->Shown==2; });
    Do([this,Tallied,Tally]
    {
        const FReturnStores& S=D->Stores;
        const double Took=D->Elapsed-DrawFrom;
        Check(S.Held()==S.Find(TEXT("Scanner")) && S.At(EStore::Belt,0,0)==S.Find(TEXT("Lamp")) && Took>.26 && Took<.36 && !D->Beam->IsVisible() && D->Sound->Heard(TEXT("Tool_Swap"))==1 && Tallied()==TEXT("10000"),
            FString::Printf(TEXT("released on 01: scanner and lamp change places at once, the hand shows it %.2f s later, the beam is gone and one swap is heard (%s)"),Took,*Tallied()));
        Tally();
        Shot(TEXT("S3-swap-frame17"));
    });
    Wait(.5f);
    Do([this]{ Shot(TEXT("S3-scanner")); Tap(EKeys::LeftMouseButton); });
    Wait(.6f);
    Do([this]{ Check(!D->Beam->IsVisible() && D->HandClip==nullptr,TEXT("without the lamp in the hand its switch does nothing")); Key(FKey(PC->BeltKey),true); });
    Run(.25f,[this](float){ Mouse.X+=3; });
    Do([this]{ Check(D->Pack->Wheel==1 && D->Pack->Chosen==1,TEXT("the belt held with the scanner in the hand: the empty 02 is lit")); Shot(TEXT("S3-holster")); });
    Wait(.3f);
    Do([this]{ CueWas[2]=D->Sound->Heard(TEXT("Tool_Stow")); Key(FKey(PC->BeltKey),false); });
    Until(TEXT("the hand lets go of the scanner"),2,[this]{ return D->Shown==0 && !D->HandClip; });
    Do([this,Tallied,Tally]
    {
        const FReturnStores& S=D->Stores;
        Check(S.Held()<0 && S.At(EStore::Belt,1,0)==S.Find(TEXT("Scanner")) && S.At(EStore::Belt,0,0)==S.Find(TEXT("Lamp")) && !D->ScanBeam->IsVisible() && D->Sound->Heard(TEXT("Tool_Stow"))==CueWas[2]+1 && Tallied()==TEXT("10000"),
            FString::Printf(TEXT("released on the empty 02: the scanner is holstered there, the hand is empty, the lamp stays at 01 and one stow is heard (%s)"),*Tallied()));
        Tally();
        Key(FKey(PC->BeltKey),true);
    });
    Run(.25f,[this](float){ Mouse.X+=3; });
    Do([this]{ Key(FKey(PC->BeltKey),false); });
    Until(TEXT("the scanner comes back to the hand"),2,[this]{ return D->Shown==2 && !D->HandClip; });
    Do([this,Tallied,Tally]
    {
        const FReturnStores& S=D->Stores;
        Check(S.Held()==S.Find(TEXT("Scanner")) && S.At(EStore::Belt,1,0)<0 && S.At(EStore::Belt,0,0)==S.Find(TEXT("Lamp")) && Tallied()==TEXT("10000"),
            FString::Printf(TEXT("released on 02 with an empty hand: the scanner is drawn and 02 is empty again (%s)"),*Tallied()));
        Tally();
        Key(FKey(PC->BeltKey),true);
    });
    Run(.2f,[this](float){ Mouse.X-=3; });
    Click(EKeys::Escape);
    Do([this]{ Key(FKey(PC->BeltKey),false); });
    Wait(.2f);
    Do([this,Tallied,Tally]
    {
        Check(D->Stores.Held()==D->Stores.Find(TEXT("Scanner")) && D->Pack->Wheel==0 && Tallied()==TEXT("00100"),FString::Printf(TEXT("Esc with the wheel up: it goes, nothing is exchanged and the game is still running (%s)"),*Tallied()));
        Tally();
        Key(EKeys::W,true);
        Key(EKeys::LeftShift,true);
    });
    Wait(.45f);
    Do([this]{ Key(FKey(PC->BeltKey),true); });
    Run(.2f,[this](float){ Mouse.X-=3; });
    Do([this]{ Check(D->GetVelocity().Size2D()>D->Swimmer->Walk+20,FString::Printf(TEXT("running across the cabin at %.0f cm/s with the wheel up"),D->GetVelocity().Size2D())); Key(FKey(PC->BeltKey),false); });
    Wait(.15f);
    Do([this,Tallied,Tally]
    {
        Check(D->Stores.Held()==D->Stores.Find(TEXT("Scanner")) && D->Pack->Why==EDeny::Sprint && Tallied()==TEXT("01001"),FString::Printf(TEXT("a swap at a run: Slow down to swap, and the hand keeps the scanner (%s)"),*Tallied()));
        Tally();
        Put(P02::Start,0,0);
    });
    // The same at the empty 02: holstering at a run is refused as well.
    Wait(.45f);
    Do([this]{ Key(FKey(PC->BeltKey),true); });
    Run(.2f,[this](float){ Mouse.X+=3; });
    Do([this]{ Check(D->GetVelocity().Size2D()>D->Swimmer->Walk+20 && D->Pack->Chosen==1,FString::Printf(TEXT("running again at %.0f cm/s with the empty 02 lit"),D->GetVelocity().Size2D())); Key(FKey(PC->BeltKey),false); });
    Wait(.15f);
    Do([this,Tallied,Tally]
    {
        Check(D->Stores.Held()==D->Stores.Find(TEXT("Scanner")) && D->Stores.At(EStore::Belt,1,0)<0 && D->Pack->Why==EDeny::Sprint && Tallied()==TEXT("01001"),FString::Printf(TEXT("holstering at a run: Slow down to swap, the hand keeps the scanner and 02 stays empty (%s)"),*Tallied()));
        Tally();
        Key(EKeys::LeftShift,false);
        Key(EKeys::W,false);
        Put(P02::Start,0,0);
        Key(EKeys::W,true);
    });
    Wait(.4f);
    Do([this]{ Key(FKey(PC->BeltKey),true); });
    Run(.2f,[this](float){ Mouse.X-=3; });
    Do([this]{ Key(FKey(PC->BeltKey),false); });
    Wait(.7f);
    Do([this,Tallied]
    {
        Key(EKeys::W,false);
        Check(D->Stores.Held()==D->Stores.Find(TEXT("Lamp")) && D->Shown==1 && D->Beam->IsVisible() && Tallied()==TEXT("10000") && D->Sound->Heard(TEXT("Tool_Swap"))==2,
            FString::Printf(TEXT("a swap at a walk is allowed: the lamp is back in the hand and lit (%s)"),*Tallied()));
    });

    // The wheel's four cases (Art/Equipment/README.md, Radial belt; director, 18 December), each by key and mouse and by the controller, at
    // either position, with no cell of the cargo free. The stores are set up directly and put back as they were afterwards.
    Do([this]
    {
        FReturnStores& S=D->Stores;
        Put(P02::Start,0,0);
        StoresWas=S.Items;
        for (int32 Y=0;Y<FReturnStores::SuitH;Y++)
            for (int32 X=0;X<FReturnStores::SuitW;X++)
                if (S.At(EStore::Suit,X,Y)<0) { FReturnItem F; F.Name=F.Label=TEXT("Filler"); F.In=EStore::Suit; F.X=X; F.Y=Y; S.Items.Add(F); }
    });
    // With the test weights in the cargo there are more than nine things, so each is looked for by hand: one place each, none shared.
    const auto Whole=[](const FReturnStores& S,FString& Why)
    {
        for (int32 i=0;i<S.Items.Num();i++)
        {
            const FReturnItem& I=S.Items[i];
            const int32 W=FReturnStores::Grid(I.In)?I.W:1, H=FReturnStores::Grid(I.In)?I.H:1;
            for (int32 y=I.Y;y<I.Y+H;y++) for (int32 x=I.X;x<I.X+W;x++) if (S.At(I.In,x,y)!=i) { Why=FString::Printf(TEXT("%s shares a place"),I.Label); return false; }
        }
        return true;
    };
    static const TCHAR* Cases[]={TEXT("holster with both positions empty"),TEXT("draw"),TEXT("swap"),TEXT("both empty")};
    for (int32 Pad=0;Pad<2;Pad++)
        for (int32 P=0;P<2;P++)
            for (int32 Case=0;Case<4;Case++)
            {
                Do([this,P,Case]
                {
                    FReturnStores& S=D->Stores;
                    const int32 Lamp=S.Find(TEXT("Lamp")), Scan=S.Find(TEXT("Scanner"));
                    const auto Set=[&S](int32 i,EStore In,int32 X){ S.Items[i].In=In; S.Items[i].X=X; S.Items[i].Y=0; };
                    const auto Away=[&S](int32 i){ FIntPoint Cell; if (S.Items[i].In!=EStore::Locker && S.First(i,EStore::Locker,Cell)) { S.Items[i].In=EStore::Locker; S.Items[i].X=Cell.X; S.Items[i].Y=Cell.Y; } };
                    switch (Case)
                    {
                    case 0: Away(Scan); Set(Lamp,EStore::Hands,0); break;
                    case 1: Set(Lamp,EStore::Belt,P); Set(Scan,EStore::Belt,1-P); break;
                    case 2: Set(Lamp,EStore::Hands,0); Set(Scan,EStore::Belt,P); break;
                    default: Away(Lamp); Set(Scan,EStore::Belt,1-P);
                    }
                });
                Wait(.9f);
                Do([this,Pad]
                {
                    const FReturnStores& S=D->Stores;
                    CueWas[0]=D->Sound->Heard(TEXT("Tool_Draw")); CueWas[1]=D->Sound->Heard(TEXT("Tool_Swap")); CueWas[2]=D->Sound->Heard(TEXT("Tool_Stow"));
                    LoadWas=S.Load(); LockerWas=S.Mass(EStore::Locker);
                    PlacedWas=D->Sound->Heard(TEXT("Item_Place")); BlockWas=D->Sound->Heard(TEXT("Item_Blocked"));
                    GrantWas=D->Pack->Placed; RefuseWas=D->Pack->Blocked; CancelWas=D->Pack->Cancelled;
                    Key(Pad?EKeys::Gamepad_RightThumbstick:FKey(PC->BeltKey),true);
                });
                if (Pad) Run(.2f,[this,P](float){ Stick(EKeys::Gamepad_RightX,P?1.f:-1.f); });
                else Run(.25f,[this,P](float){ Mouse.X+=P?3:-3; });
                Do([this,Pad]{ LitWas=D->Pack->Wheel==1 ? D->Pack->Chosen : -2; Key(Pad?EKeys::Gamepad_RightThumbstick:FKey(PC->BeltKey),false); if (Pad) Stick(EKeys::Gamepad_RightX,0); });
                Wait(.9f);
                Do([this,Pad,P,Case,Tallied,Whole]
                {
                    const FReturnStores& S=D->Stores;
                    const int32 Lamp=S.Find(TEXT("Lamp")), Scan=S.Find(TEXT("Scanner")), Hand=S.Held(), Here=S.At(EStore::Belt,P,0), Other=S.At(EStore::Belt,1-P,0);
                    const int32 Draws=D->Sound->Heard(TEXT("Tool_Draw"))-CueWas[0], Swaps=D->Sound->Heard(TEXT("Tool_Swap"))-CueWas[1], Stows=D->Sound->Heard(TEXT("Tool_Stow"))-CueWas[2];
                    FString Why;
                    bool bOwn=false;
                    switch (Case)
                    {
                    case 0: bOwn=Hand<0 && Here==Lamp && Other<0 && S.Items[Scan].In==EStore::Locker && Draws==0 && Swaps==0 && Stows==1 && Tallied()==TEXT("10000") && D->Shown==0; break;
                    case 1: bOwn=Hand==Lamp && Here<0 && Other==Scan && Draws==1 && Swaps==0 && Stows==0 && Tallied()==TEXT("10000") && D->Shown==1; break;
                    case 2: bOwn=Hand==Scan && Here==Lamp && Other<0 && Draws==0 && Swaps==1 && Stows==0 && Tallied()==TEXT("10000") && D->Shown==2; break;
                    default: bOwn=Hand<0 && Here<0 && Other==Scan && S.Items[Lamp].In==EStore::Locker && Draws==0 && Swaps==0 && Stows==0 && Tallied()==TEXT("01001") && D->Pack->Why==EDeny::BeltEmpty && D->Shown==0;
                    }
                    Check(bOwn && LitWas==P && S.Free(EStore::Suit)==0 && FMath::IsNearlyEqual(S.Load(),LoadWas) && FMath::IsNearlyEqual(S.Mass(EStore::Locker),LockerWas) && Whole(S,Why),
                        FString::Printf(TEXT("wheel, %s, 0%d, %s: hand %s, 0%d %s, the other %s, cargo full, %.1f kg carried as before (%s, draw %d swap %d stow %d) %s"),Pad?TEXT("controller"):TEXT("keys"),P+1,Cases[Case],
                            Hand<0?TEXT("empty"):S.Items[Hand].Label,P+1,Here<0?TEXT("empty"):S.Items[Here].Label,Other<0?TEXT("empty"):S.Items[Other].Label,S.Load(),*Tallied(),Draws,Swaps,Stows,*Why));
                });
            }
    // Released with no position lit, by the controller: nothing changes hands.
    Do([this,Tally]{ D->Stores.Items=StoresWas; Tally(); });
    Wait(.9f);
    Click(EKeys::Gamepad_RightThumbstick);
    Wait(.3f);
    Do([this,Tallied]
    {
        const FReturnStores& S=D->Stores;
        FString Why;
        Check(S.Held()==S.Find(TEXT("Lamp")) && S.At(EStore::Belt,0,0)==S.Find(TEXT("Scanner")) && S.At(EStore::Belt,1,0)<0 && Tallied()==TEXT("00100") && S.Sound(Why) && D->Shown==1 && D->Beam->IsVisible(),
            FString::Printf(TEXT("released with no position lit: nothing changes hands, and the stores are as they were before the cases (%s) %s"),*Tallied(),*Why));
    });

    // The lowered door and the insert are things in the room: walked at for two seconds, the diver's body stops at the door's face.
    // Measured from the body's axis, since its bounding box grows as it turns. Test setup: in play the door is down only under the screen
    // or on its way, so it is set down here.
    Do([this]{ D->bOpen=true; D->Slid=1; });
    Wait(.2f);
    Until(TEXT("turn to the open locker"),3,[this]{ return FaceAt(D->Parts[int32(EPodPart::Locker)].GetCenter()); });
    Do([this]{ Key(EKeys::W,true); });
    Wait(2);
    Do([this]
    {
        Key(EKeys::W,false);
        const FVector Me=D->GetActorLocation();
        const double Wide=D->GetCapsuleComponent()->GetScaledCapsuleRadius();
        const FBox Leaf=D->Door->Bounds.GetBox();
        FBox Inside(ForceInit);
        for (const auto& Part:D->Stock) if (Part.Value) Inside+=Part.Value->Bounds.GetBox();
        const auto Gap=[&](const FBox& B){ return FVector2D(FMath::Max3(B.Min.X-Me.X,Me.X-B.Max.X,0.),FMath::Max3(B.Min.Y-Me.Y,Me.Y-B.Max.Y,0.)).Size()-Wide; };
        Check(D->bOpen && D->Slid==1 && Gap(Leaf)>-.2 && Gap(Leaf)<2 && Gap(Inside)>0,
            FString::Printf(TEXT("walked at the open locker: the body stops %.1f cm from the lowered door and %.1f cm from the stock, inside neither"),Gap(Leaf),Gap(Inside)));
        Put(P02::Start,0,0);
    });

    // In the water. The same course light and heavy, and the screen opened on the way.
    const auto Swim=[this](int32 Which,const TCHAR* Name)
    {
        Do([this]{ D->Afloat(FVector(1500,0,-600),0); Put(FVector(1500,0,-600),0,0); V()->Oxygen=180; V()->Body=V()->Target=37; LastOxygen=-1; });
        Wait(.5f);
        Do([this,Which]{ Course[Which][0]=D->GetActorLocation().X; Course[Which][1]=V()->Oxygen; Course[Which][2]=0; Key(EKeys::W,true); });
        Run(8,[this,Which](float){ Course[Which][2]=FMath::Max(Course[Which][2],double(D->Swimmer->Demand)); });
        Do([this,Which,Name]
        {
            Key(EKeys::W,false);
            Course[Which][0]=D->GetActorLocation().X-Course[Which][0];
            Course[Which][1]-=V()->Oxygen;
            Note(FString::Printf(TEXT("course  %s, %.1f kg carried, counted %.0f%%: %.1f m in 8 s, %.2f L breathed, effort %.2f at most"),Name,D->Stores.Load(),D->Swimmer->Load*100,Course[Which][0]/100,Course[Which][1],Course[Which][2]));
        });
    };
    Swim(0,TEXT("light"));
    // Test setup: the spare goes along in the suit's cargo, as if it had been carried out.
    Do([this,Tally]{ D->Stores.Quick(D->Stores.Spare(),true); SpareWas=D->Stores.Items[D->Stores.Spare()].Litres; Tally(); Key(EKeys::W,true); });
    Wait(1.2f);
    Click(FKey(PC->PackKey));
    Do([this]
    {
        Check(D->Pack->bOpen && !D->Scene.bLocker && !D->Scene.bDry && D->Swimmer->Wish.IsNearlyZero() && D->GetVelocity().Size()>40,
            FString::Printf(TEXT("the screen opened while swimming: the stroke stops with W still held, and the diver drifts on at %.0f cm/s"),D->GetVelocity().Size()));
        Asked=V()->Oxygen;
        LeftWas=D->Pod.Left;
    });
    Aim([this]{ return UReturnPack::Of(D->Stores.Items[D->Stores.Spare()]).GetCenter(); });
    Click(EKeys::RightMouseButton);
    Do([this]{ D->Pack->Cursor+=FVector2D(60,6+17); });
    Wait(.1f);
    Click(EKeys::LeftMouseButton);
    Do([this,Tallied]
    {
        // Director, 21 December: the tanks change places under water as in the cabin.
        const FReturnStores& S=D->Stores;
        const FReturnItem& Off=S.Items[S.Spare()];
        FString Why;
        Check(D->Pack->Why==EDeny::None && S.Exchanges==2 && Tallied()==TEXT("10010") && V()->Oxygen<=SpareWas && V()->Oxygen>SpareWas-2 && Off.In==EStore::Suit && Off.Litres<=Asked && Off.Litres>Asked-2
            && S.Sound(Why) && D->Pod.Left<LeftWas && D->Swimmer->Demand==0,
            FString::Printf(TEXT("exchange under water: the carried tank is connected with its %.1f L (%.1f now), the one taken off lies in the cargo with %.1f L of the %.1f breathed from, and the clock runs on (%s) %s"),SpareWas,V()->Oxygen,Off.Litres,Asked,*Tallied(),*Why));
        Shot(TEXT("S3-underwater"));
    });
    Wait(.3f);
    // The visor's tank dial stands where the screen's WORN panel ends. The screen lies over it (director, 18 December).
    // Looked for at the dial's own figures, above the green NO CONDITIONS of Step 07, which is the screen's.
    Look();
    Do([this]
    {
        int32 Green=0;
        for (const FLinearColor& C:Part(.07,.76,.15,.83)) if (C.G>.25f && C.G>1.8f*C.R && C.G>1.5f*C.B) Green++;
        Check(D->Seal>=1 && D->Pack->bOpen && Green==0,FString::Printf(TEXT("the screen under water covers the visor's tank dial: %d phosphor pixels show within its WORN panel"),Green));
    });
    Click(FKey(PC->PackKey));
    Do([this]
    {
        Key(EKeys::W,false);
        Check(!D->Pack->bOpen,TEXT("the same key closes the screen"));
        // Test setup: everything left in the locker goes into the pack, as if it had been carried out.
        for (int32 i=0;i<D->Stores.Items.Num();i++) if (D->Stores.Items[i].In==EStore::Locker) D->Stores.Quick(i,true);
    });
    Swim(1,TEXT("heavy"));
    Wait(1.5f);
    Do([this]
    {
        const double Way=Course[1][0]/FMath::Max(Course[0][0],1.), Air=Course[1][1]/FMath::Max(Course[0][1],.01);
        FString Why;
        Check(Way>.72 && Way<.9 && Air>1.08 && Air<1.25 && Course[1][2]>Course[0][2],FString::Printf(TEXT("the same course heavy: %.0f%% of the distance for %.0f%% of the air, with more effort"),Way*100,Air*100));
        Check(D->Swimmer->Demand==0 && FMath::IsNearlyEqual(V()->Target,V()->TargetFor(V()->Water,0),.001f),TEXT("the load at rest asks no effort, so it warms only a diver who works"));
        Check(D->Stores.Sound(Why) && D->Resets==ResetsWas,FString::Printf(TEXT("the stores at the end: every thing in one place with one weight, %.1f kg carried, after %d changes and %d refusals %s"),D->Stores.Load(),D->Stores.Changes,D->Stores.Refusals,*Why));
        Put(FVector(0,0,-330),0,80);
    });
    Home();
    Do([this]{ FString Why; Check(D->Place==EReturnPlace::Cabin && D->Stores.Held()==D->Stores.Find(TEXT("Lamp")) && D->Shown==1 && D->Stores.Sound(Why),TEXT("home through the hatch with the lamp still in the hand")); });
    // What was left behind is missed: without the lamp there is no beam out there, and the fins beat by the free-hand clips.
    Do([this]{ D->Stores.Stow(D->Stores.Find(TEXT("Lamp"))); });   // test setup: the lamp put away, as if it had never been taken up
    Wait(.8f);
    Do([this]{ D->Afloat(FVector(1500,0,-600),0); Put(FVector(1500,0,-600),0,0); LastOxygen=-1; Tap(EKeys::LeftMouseButton); });
    Wait(1);
    Do([this]
    {
        const FVector Hand=InView(TEXT("Hand_R"));
        Check(D->Shown==0 && !D->Beam->IsVisible() && D->bFreeHand && D->Body->Length(TEXT("Free_Fin_Sprint"))>0 && D->Body->Length(TEXT("Free_Hatch_Dive"))>0 && D->Body->Length(TEXT("Free_Hatch_Return"))>0,
            FString::Printf(TEXT("out with an empty hand: no beam, its switch does nothing, and the free-hand clips pose the arm, the open hand %.0f cm ahead, %.0f right and %.0f below the eye at rest"),Hand.X,Hand.Y,-Hand.Z));
        Shot(TEXT("S3-empty-swim"));
    });
    Wait(.4f);
    Do([this]{ KickWas=D->Kick; Key(EKeys::W,true); });
    Wait(1.3f);
    Do([this]
    {
        const FVector Hand=InView(TEXT("Hand_R"));
        Check(D->bFreeHand && D->Kick>KickWas+.5,FString::Printf(TEXT("stroking with an empty hand: the fins beat on, the open hand %.0f cm ahead, %.0f right and %.0f below the eye"),Hand.X,Hand.Y,-Hand.Z));
        Shot(TEXT("S3-empty-stroke"));
    });
    Wait(.3f);
    // A tool taken up and put away on the way: the clips change under cover of the hand's own, and the beat is not restarted.
    Do([this]{ KickWas=D->Kick; D->Stores.Take(D->Stores.Find(TEXT("Lamp")),false); });
    Wait(.9f);
    Do([this]{ Check(!D->bFreeHand && D->Shown==1 && D->Kick>KickWas+.3,TEXT("the lamp drawn while stroking: the grip's clips are back and the fins never stopped")); KickWas=D->Kick; D->Stores.Stow(D->Stores.Find(TEXT("Lamp"))); });
    Wait(.9f);
    Do([this]{ Check(D->bFreeHand && D->Shown==0 && D->Kick>KickWas+.3,TEXT("the lamp stowed while stroking: the free-hand clips are back and the fins never stopped")); Key(EKeys::W,false); Put(FVector(0,0,-330),0,80); HandOut=0; bMidShot=false; });
    // Home through the hatch with nothing in the hand. The opening is 100 cm square: the wrist's widest place inside it is kept.
    Until(TEXT("come home with an empty hand"),20,[this]
    {
        if (D->Place==EReturnPlace::Water && FaceAt(HatchPoint()) && D->bTarget && CanTap()) Tap(EKeys::E);
        if (D->Place==EReturnPlace::Hatch)
        {
            const FVector Hand=D->Body->Where(TEXT("Hand_R"),true);
            if (Hand.Z>P02::Keel && Hand.Z<P02::Deck) HandOut=FMath::Max3(HandOut,FMath::Abs(Hand.X),FMath::Abs(Hand.Y));
            if (!bMidShot && D->Passage<.5) { bMidShot=true; Shot(TEXT("S3-empty-hatch")); }
        }
        return D->Place==EReturnPlace::Cabin && D->Seal<=0;
    });
    Do([this]
    {
        Check(D->Shown==0 && D->Stores.Held()<0 && bMidShot && HandOut<P02::HatchHalf.X,FString::Printf(TEXT("home through the hatch with an empty hand: the right wrist comes no nearer than %.0f cm to the rim of the opening"),P02::HatchHalf.X-HandOut));
        D->Afloat(FVector(1500,0,-600),0); Put(FVector(1500,0,-600),0,0); LastOxygen=-1;
    });
    Wait(.6f);

    // The scanner's work light (director, 18 December). Under the ice, looking up: it shows what is within reach and little beyond,
    // where the lamp still lights the way. Measured above the aim, clear of the prompt and the instruments.
    const auto Beneath=[this](int32 Which,double Deep)
    {
        Do([this,Which,Deep]
        {
            Put(FVector(1550,150,-Deep),0,87);
            FHitResult Met;
            FCollisionQueryParams Query;
            Query.AddIgnoredActor(D);
            IceAt[Which]=D->GetWorld()->LineTraceSingleByChannel(Met,D->EyeAt(),D->EyeAt()+D->Aim.Vector()*4000,ECC_Visibility,Query) ? Met.Distance : 4000.;
        });
        Wait(1.2f);
    };
    const auto Gauge=[this](int32 Which){ Look(); Do([this,Which]{ IceLit[Which]=Bright(Mean(Part(.38,.26,.62,.44))); }); };
    Beneath(0,170);
    Do([this]{ Check(D->Shown==0 && !D->ScanBeam->IsVisible() && !D->Beam->IsVisible(),TEXT("an empty hand carries no light of either kind")); });
    Gauge(0);
    Do([this]{ Check(D->Stores.Equip(0)==EDeny::None && D->Stores.Held()==D->Stores.Find(TEXT("Scanner")),TEXT("test setup: the scanner comes from the belt into the hand")); });
    Until(TEXT("the scanner comes up in the hand"),2,[this]{ return D->Shown==2 && D->HandClip==nullptr; });
    Beneath(0,170);
    Do([this]
    {
        Check(D->ScanBeam->IsVisible() && !D->Beam->IsVisible() && D->ScanBeam->AttenuationRadius<=D->Beam->AttenuationRadius/4 && D->ScanBeam->Intensity<D->BeamWet/20,
            FString::Printf(TEXT("the scanner in the hand lights its own small light and not the lamp: it reaches %.0f cm where the lamp reaches %.0f"),D->ScanBeam->AttenuationRadius,D->Beam->AttenuationRadius));
        Check(D->Fill->Intensity>0 && D->Fill->Intensity<D->FillWet,FString::Printf(TEXT("and the arm that holds it is lit a little, %.0f against the lamp's %.0f"),D->Fill->Intensity,D->FillWet));
        Shot(TEXT("S3-scanner-light-near"));
        Tap(EKeys::LeftMouseButton);
    });
    Wait(.3f);
    Gauge(1);
    Beneath(1,800);
    Do([this]{ Check(D->ScanBeam->IsVisible(),TEXT("the lamp's switch leaves the scanner's light as it is")); Shot(TEXT("S3-scanner-light-far")); });
    Wait(.3f);
    Gauge(2);
    Do([this]
    {
        FReturnStores& S=D->Stores;
        const bool bBelt=S.Move(S.Find(TEXT("Lamp")),EStore::Belt,0,0,true)==EDeny::None;
        Check(bBelt && S.Equip(0)==EDeny::None && S.Held()==S.Find(TEXT("Lamp")),TEXT("test setup: the lamp changes places with the scanner"));
    });
    Until(TEXT("the lamp comes up in the hand"),2,[this]{ return D->Shown==1 && D->HandClip==nullptr; });
    Beneath(1,800);
    Do([this]{ Check(D->Beam->IsVisible() && !D->ScanBeam->IsVisible(),TEXT("with the lamp in the hand the scanner's light is out")); Shot(TEXT("S3-lamp-far")); });
    Wait(.3f);
    Gauge(3);
    Do([this]
    {
        Note(FString::Printf(TEXT("scanner light  ice %.0f cm overhead: %.4f with an empty hand, %.4f with the scanner. Ice %.0f cm overhead: %.4f with the scanner, %.4f with the lamp"),IceAt[0],IceLit[0],IceLit[1],IceAt[1],IceLit[2],IceLit[3]));
        Check(IceLit[1]>=.01 && IceLit[1]>=3*IceLit[0],FString::Printf(TEXT("the scanner lights the ice %.0f cm before it: %.4f against %.4f with nothing held"),IceAt[0],IceLit[1],IceLit[0]));
        Check(IceLit[2]<=.2*IceLit[1] && IceLit[3]>=4*IceLit[2],FString::Printf(TEXT("and is no lamp: ice %.0f cm away shows %.4f by it, a fifth or less of the near ice, where the lamp shows %.4f"),IceAt[1],IceLit[2],IceLit[3]));
    });
    Wait(.3f);
}

void FReturnRoute::Haul()
{
    const auto Piece=[this](int32 i) -> const FHaulPiece& { return D->Haul->Pieces[i]; };
    // Test setup: afloat below a piece and a little short of it, within the hand's reach.
    const auto Below=[this,Piece](int32 i){ Put(Piece(i).At+FVector(-62,0,-62)-FVector(0,0,P02::SwimEye),0,40); };
    const auto Aimed=[this,Piece](int32 i,float Limit=3){ Until(TEXT("aim at the piece"),Limit,[this,Piece,i]{ return FaceAt(Piece(i).At) && D->Haul->Aimed==i; }); Wait(.15f); };
    const auto Hold=[this](bool bDown){ Do([this,bDown]{ Key(EKeys::LeftMouseButton,bDown); }); };
    // The first copper, the first iron, the first loose ice and an iron of the second iron cluster, as UReturnHaul lays its clusters out:
    // five copper, five iron, five carbon, five copper, four ice, five iron, five carbon. The scattered ice comes after them all.
    const int32 Cu=0, Fe=5, Ice=20, RidgeFe=25;

    Do([this,Piece]
    {
        Waking();
        Float(Piece(0).At+FVector(-62,0,-70),0,40,V()->TankLitres);
        D->Time=12;
        FReturnStores& S=D->Stores;
        // Test setup: the scanner in the hand and the lamp on the belt, as a diver who packed at the locker.
        S.Take(S.Find(TEXT("Scanner")),true);
        S.Move(S.Find(TEXT("Lamp")),EStore::Belt,0,0,true);
        const UReturnHaul* H=D->Haul;
        bool bSeated=true, bApart=true;
        for (int32 i=0;i<H->Pieces.Num();i++)
        {
            bSeated&=H->Pieces[i].Loose.IsValid() && H->Pieces[i].Loose->IsVisible() && H->Pieces[i].At.Z>-450 && (H->Pieces[i].Kind==EOre::Ice || H->Pieces[i].Rock.IsValid());
            for (int32 k=0;k<i;k++) bApart&=FVector::Dist(H->Pieces[i].At,H->Pieces[k].At)>=30;
        }
        Check(H->Pieces.Num()==30+H->Left(EOre::Ice) && H->Left(EOre::Copper)==10 && H->Left(EOre::Iron)==10 && H->Left(EOre::Carbon)==10 && H->Left(EOre::Ice)>=54,
            FString::Printf(TEXT("authored placements: %d pieces, %d copper, %d iron, %d carbon and %d ice in the ice"),H->Pieces.Num(),H->Left(EOre::Copper),H->Left(EOre::Iron),H->Left(EOre::Carbon),H->Left(EOre::Ice)));
        // Re-placed (director, 19 December, 19:25): more common, each cluster of one kind, and no cluster within the lamp's sight of another.
        // The lamp's light ends at its attenuation radius, so nothing of one cluster may lie that near to anything of another, rock included.
        // Loose ice is excepted (director, 22 December): it lies between them all.
        {
            bool bPure=true, bInside=true;
            double Nearest=1e9, Widest=0, Rock=0;
            int32 Of[int32(EOre::Kinds)]={0,0,0,0};
            TArray<int32> First;
            for (int32 i=0;i<H->Pieces.Num();i++)
            {
                const FHaulPiece& P=H->Pieces[i];
                bInside&=D->Swimmer->Limits.ExpandBy(FVector(-100,-100,0)).IsInsideXY(P.At);
                if (P.Landmark<0) { bPure&=P.Kind==EOre::Ice; continue; }
                if (!First.IsValidIndex(P.Landmark)) { First.SetNum(P.Landmark+1); First[P.Landmark]=i; Of[int32(P.Kind)]++; }
                bPure&=P.Kind==H->Pieces[First[P.Landmark]].Kind;
                if (P.Kind==EOre::Ice) continue;
                if (P.Rock.IsValid()) Rock=FMath::Max(Rock,P.Rock->Bounds.SphereRadius);
                for (int32 k=0;k<i;k++)
                {
                    const double Far=FVector::Dist(P.At,H->Pieces[k].At);
                    if (H->Pieces[k].Kind==EOre::Ice) continue;
                    if (H->Pieces[k].Landmark==P.Landmark) Widest=FMath::Max(Widest,Far); else Nearest=FMath::Min(Nearest,Far);
                }
            }
            const double Reach=D->Beam->AttenuationRadius;
            Check(First.Num()==H->Clusters && H->Clusters==7 && bPure && Of[0]>=1 && Of[1]>=1 && Of[2]>=1 && Of[3]>=1,
                FString::Printf(TEXT("clusters by kind: %d clusters, each of one kind only: %d of copper, %d of iron, %d of carbon and %d of ice"),First.Num(),Of[0],Of[1],Of[2],Of[3]));
            Check(Nearest-2*Rock>=Reach && bInside,
                FString::Printf(TEXT("out of the lamp's sight: the nearest pieces of two ore clusters lie %.1f m apart and their rocks %.1f m at the least, the lamp reaches %.0f m. A cluster is %.1f m across at most, and all lie inside the swimmer's water"),Nearest/100,(Nearest-2*Rock)/100,Reach/100,Widest/100));
        }
        // Loose ice between the clusters (director, 22 December): its group near home, and single pieces strewn sparsely all the way out.
        {
            double Home=1e9, Step=0, Close=1e9, Rocky=1e9;
            int32 Strewn=0, Between[5]={0,0,0,0,0};
            TArray<double> Out;
            TArray<double> Ores;                          // the middle of each ore cluster along the way, outbound
            for (int32 g=0;g<H->Clusters;g++)
            {
                double Sum=0;
                int32 Count=0;
                for (const FHaulPiece& P:H->Pieces) if (P.Landmark==g && P.Kind!=EOre::Ice) { Sum+=P.At.X; Count++; }
                if (Count) Ores.Add(Sum/Count);
            }
            Ores.Sort();
            for (const FHaulPiece& P:H->Pieces)
            {
                if (P.Kind!=EOre::Ice) continue;
                Home=FMath::Min(Home,P.At.X);
                Out.Add(P.At.X);
                for (int32 k=0;k+1<Ores.Num() && k<5;k++) Between[k]+=P.At.X>Ores[k] && P.At.X<Ores[k+1];
                if (P.Landmark>=0) continue;
                Strewn++;
                for (const FHaulPiece& Q:H->Pieces)
                {
                    if (&Q==&P) continue;
                    double& Least=Q.Kind==EOre::Ice ? Close : Rocky;
                    Least=FMath::Min(Least,FVector::Dist2D(P.At,Q.At));
                }
            }
            Out.Sort();
            for (int32 k=1;k<Out.Num();k++) Step=FMath::Max(Step,Out[k]-Out[k-1]);
            Check(Ores.Num()==6 && Strewn>=50 && Between[0]>=8 && Between[1]>=8 && Between[2]>=8 && Between[3]>=16 && Between[4]>=8,
                FString::Printf(TEXT("loose ice between the ore clusters: %d scattered pieces and the group, %d, %d, %d, %d and %d from one cluster to the next, the first %.1f m out"),Strewn,Between[0],Between[1],Between[2],Between[3],Between[4],Home/100));
            Check(Close>=350 && Rocky>=220 && Step<=1000,
                FString::Printf(TEXT("scattered sparsely: a piece lies %.1f m or more from other ice and %.1f m or more from any ore, and never more than %.1f m farther out than the last"),Close/100,Rocky/100,Step/100));
        }
        // Solid to the swimmer (director, 22 December): a body's line meets each sample, and the bed behind it, and the swimmer's own round
        // is stopped by what stands there while the piece is still within the hand's reach.
        {
            UWorld* World=D->GetWorld();
            TSet<const UPrimitiveComponent*> Rocks;
            for (const FHaulPiece& P:H->Pieces) if (P.Rock.IsValid()) Rocks.Add(P.Rock.Get());
            int32 Soft=0, Hollow=0, Far=0;
            double Worst=0;
            for (const FHaulPiece& P:H->Pieces)
            {
                FHitResult Met;
                FCollisionQueryParams Body;
                Body.AddIgnoredActor(D);
                // Through to the foot of the sample: on the axis of copper B and C the surface lies 3 cm behind the middle.
                Soft+=!World->LineTraceSingleByChannel(Met,P.At+P.Out*90,P.At-P.Out*18,ECC_Pawn,Body) || Met.GetComponent()!=P.Loose.Get();
                double Stands=1e9;
                for (const FVector& Way:{P.Out,FVector(0,0,-1)})
                    if (World->SweepSingleByChannel(Met,P.At+Way*300,P.At,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(float(P02::Radius)),Body))
                        Stands=FMath::Min(Stands,FVector::Dist(Met.Location+FVector(0,0,P02::SwimEye),P.At));
                Far+=Stands>120;
                Worst=FMath::Max(Worst,Stands);
                if (!P.Rock.IsValid()) continue;
                Body.AddIgnoredComponent(P.Loose.Get());
                Hollow+=!World->LineTraceSingleByChannel(Met,P.At+P.Out*90,P.At-P.Out*60,ECC_Pawn,Body) || !Rocks.Contains(Met.GetComponent());
            }
            Check(Soft==0 && Hollow==0,FString::Printf(TEXT("solid: of %d pieces %d do not stop a body, and %d beds of rock do not"),H->Pieces.Num(),Soft,Hollow));
            Check(Far==0,FString::Printf(TEXT("solid and still in reach: a swimmer is stopped with the eye %.0f cm from a piece at most, %d out of the hand's reach"),Worst,Far));
        }
        Check(bSeated && bApart,TEXT("every piece sits under ice that was found over its place, the ores each with a rock, apart from the others"));
        // Deposits 10 (director, 19 December, 19:55): each ore is one of three beds of rock at the size it was modelled, 2.49 to 2.72 m
        // across, with one of three minerals of its kind, about 48.5 cm, standing on the floor of the bed's divot. The loose ice is one
        // of three samples of 24 cm on bare ice, with no rock. Every one of the fifteen models is in use.
        bool bRocks=true, bSizes=true;
        double Least=1000, Off=0;
        TSet<const UStaticMesh*> Beds, Samples;
        for (const FHaulPiece& P:H->Pieces)
        {
            FHitResult Met, Ice;
            FCollisionQueryParams Query;
            Query.bTraceComplex=true;
            const bool bOre=P.Kind!=EOre::Ice;
            const UStaticMesh* Sample=P.Loose->GetStaticMesh();
            const FVector Size=Sample->GetBoundingBox().GetSize();
            Samples.Add(Sample);
            bSizes&=P.Loose->GetComponentScale().Equals(FVector::OneVector,1e-4) && FMath::Abs(FMath::Max(Size.X,Size.Y)-(bOre ? 48.5 : 24.))<.2;
            bRocks&=bOre==P.Rock.IsValid();
            if (!bOre || !P.Rock.IsValid()) continue;
            const UStaticMesh* Bed=P.Rock->GetStaticMesh();
            const FVector Rock=Bed->GetBoundingBox().GetSize();
            Beds.Add(Bed);
            bSizes&=P.Rock->GetComponentScale().Equals(FVector::OneVector,1e-4) && FMath::Max(Rock.X,Rock.Y)>=248.9 && FMath::Max(Rock.X,Rock.Y)<=272.1;
            // The mineral on the bed's own axis, its lowest point 12 mm into the divot's floor, which lies 39 cm out from the bed's origin
            const FVector In=P.Rock->GetComponentTransform().InverseTransformPosition(P.At);
            Off=FMath::Max(Off,FMath::Max(In.Size2D(),FMath::Abs(In.Z+Sample->GetBoundingBox().Min.Z-37.8)));
            // How far the mineral's middle lies out from the ice straight over it
            const double Stands=D->GetWorld()->LineTraceSingleByChannel(Ice,P.At,P.At+FVector(0,0,400),ECC_Visibility,Query) ? Ice.Distance : 0;
            Least=FMath::Min(Least,Stands);
            bRocks&=P.Rock->IsVisible() && Stands>=5;
            bRocks&=!D->GetWorld()->LineTraceSingleByChannel(Met,P.At+P.Out*90,P.At+P.Out*(P.Radius*.5),ECC_Destructible,Query);   // no rock before the piece, seen from straight out of its bed
        }
        Check(bSizes && Beds.Num()==3 && Samples.Num()==12,FString::Printf(TEXT("Deposits 10 at the modelled size: %d beds of 2.49 to 2.72 m and %d samples in use, the ores 48.5 cm and the loose ice 24 cm across, none enlarged or stretched"),Beds.Num(),Samples.Num()));
        Check(bRocks && Off<.1,FString::Printf(TEXT("every ore stands in the divot of its own bed, within %.2f cm of its place there, its middle at least %.0f cm out from the ice, with no rock before it. The loose ice has no bed"),Off,Least));
        Check(!S.Known[0] && !S.Known[1] && !S.Known[2] && !S.Known[3] && S.Items.Num()==FReturnStores::Fixed,TEXT("a new trial knows no kind and carries no sample"));
    });
    Until(TEXT("the scanner comes to hand"),3,[this]{ return D->Shown==2 && !D->HandClip; });
    // Test setup: first from beyond the hand's reach, about 2 m off. The scanner reaches no farther than the hand (director, 19 December).
    Do([this,Piece,Cu]{ Put(Piece(Cu).At+FVector(-140,0,-140)-FVector(0,0,P02::SwimEye),0,40); });
    Run(.8f,[this,Piece,Cu](float){ FaceAt(Piece(Cu).At); });
    Hold(true);
    Run(.6f,[this,Piece,Cu](float){ FaceAt(Piece(Cu).At); });
    Do([this]{ Check(D->Haul->Aimed<0 && !D->Haul->bNear && D->Haul->bSeen && D->Haul->Progress==0 && D->Haul->Scanning<0 && D->Cues->Readout==0 && D->Cues->Offer!=EReturnOffer::Gather && D->Sound->Heard(TEXT("Scan_Loop"))==0,
        TEXT("an unknown piece beyond the hand's reach: no scan prompt, the held key scans nothing, and nothing is offered")); });
    Hold(false);
    Do([this,Below,Cu]{ Below(Cu); });
    Aimed(Cu);
    Do([this]
    {
        Check(D->Haul->bNear && D->Cues->Offer==EReturnOffer::Gather,TEXT("targeting: the fragment in the aim, within reach, is offered to the hand"));
        Check(D->Cues->Readout==int32(EHaulSay::Hold) && D->Cues->bStrip && !D->Cues->bFlip && D->Pack->bFoot && D->Pack->FootTool==2 && !D->Pack->bFootWrist,TEXT("with the scanner held the screen says how to scan, and the controls along the bottom name the hold and no page"));
        Shot(TEXT("Haul-01-aim"));
    });
    Wait(.3f);

    // The held scan: it fills while held, drains quickly when let go or when the aim leaves, and names the kind only when it is whole.
    Hold(true);
    Wait(.9f);
    Do([this]
    {
        SweepWas=D->Haul->Progress;
        Check(SweepWas>.3f && SweepWas<.6f && D->Haul->Scanning==0 && D->Cues->Readout==int32(EHaulSay::Scanning) && D->Sound->Heard(TEXT("Scan_Loop"))==1 && D->Haul->Scans==0,
            FString::Printf(TEXT("held for 0.9 s the sweep stands at %.0f%% of its two seconds, the loop sounds and nothing is named yet"),SweepWas*100));
        Shot(TEXT("Haul-02-sweep"));
    });
    Wait(.3f);
    Hold(false);
    Wait(.2f);
    Do([this]{ Check(D->Haul->Progress<SweepWas && D->Haul->Progress>0,FString::Printf(TEXT("let go, it drains: %.0f%% after 0.2 s"),D->Haul->Progress*100)); });
    Wait(.7f);
    Do([this]{ Check(D->Haul->Progress==0 && D->Haul->Scanning<0 && D->Haul->Scans==0 && !D->Stores.Known[0],TEXT("an early release ends with nothing scanned and nothing known")); });
    Hold(true);
    Wait(.8f);
    Run(.9f,[this](float){ Face(70,40); });
    Do([this]{ Check(D->Haul->Progress==0 && D->Haul->Scans==0 && D->Haul->Aimed<0,TEXT("lost focus: turned away with the key still down, the sweep drains and nothing is scanned")); });
    Hold(false);
    Aimed(Cu);
    Hold(true);
    Until(TEXT("the scan completes"),3,[this]{ FaceAt(D->Haul->Pieces[0].At); return D->Haul->Scans>0; });
    Wait(.25f);
    Do([this]
    {
        Check(D->Haul->Scans==1 && D->Stores.Known[0] && !D->Stores.Known[1] && D->Sound->Heard(TEXT("Scan_Complete"))==1 && D->Cues->Readout==int32(EHaulSay::Complete) && D->Cues->Sample==TEXT("COPPER ORE") && D->Cues->SampleIcon,
            FString::Printf(TEXT("held to the end: one scan, copper known and nothing else, one cue, SCAN COMPLETE over %s"),*D->Cues->Sample));
        Shot(TEXT("Haul-03-complete"));
    });
    Wait(1);
    Do([this]{ Check(D->Haul->Scans==1 && D->Haul->Progress==0 && D->Sound->Heard(TEXT("Scan_Complete"))==1,TEXT("repeated input: the key held on after the scan starts no second one")); });
    Hold(false);
    Run(.6f,[this](float){ Face(70,40); });
    Wait(2.5f);
    Aimed(Cu);
    Hold(true);
    Wait(.8f);
    Do([this]
    {
        Check(D->Haul->Notices==1 && D->Cues->Readout==int32(EHaulSay::Known) && D->Haul->Progress==0 && D->Haul->Scans==1 && D->Sound->Heard(TEXT("Scan_Complete"))==1 && D->Sound->Heard(TEXT("Scan_Loop"))==3,
            FString::Printf(TEXT("looked at again: %s is named without a heading, one notice, no sweep, no cue and no second scan"),*D->Cues->Sample));
        Shot(TEXT("Haul-04-known"));
    });
    Wait(.3f);
    Hold(false);

    // Check the first frame after input, before the hand could reach the fragment.
    Do([this]{ ItemsWas=D->Stores.Items.Num(); LoadWas=D->Stores.Load(); Tap(EKeys::E); });
    Do([this,Piece,Cu]
    {
        Check(D->Grasp>=0 && D->Haul->Taken==1 && Piece(Cu).bTaken && !Piece(Cu).Loose->IsVisible()
            && D->Stores.Items.Num()==ItemsWas+1 && !D->Stores.Items.Last().bPending && D->Stores.Count(EOre::Copper)==1
            && FMath::IsNearlyEqual(D->Stores.Load(),LoadWas+1),TEXT("the first E press removes the copper and adds its full kilogram to usable cargo as Gather begins"));
    });
    Wait(.12f);
    Do([this]{ Tap(EKeys::E); });
    Until(TEXT("Gather reaches the raised pose"),1,[this]{ return D->Grasp>=.3f; });
    Do([this]{ Check(D->Body->Length(TEXT("Gather"))>0 && D->Grasp>=.3f && D->Stores.Count(EOre::Copper)==1,TEXT("the raised hand plays Gather with the copper already carried")); Shot(TEXT("Haul-05-gather")); });
    Until(TEXT("Gather finishes"),2,[this]{ return D->Grasp<0; });
    Do([this,Piece,Cu]
    {
        FString Why;
        Check(D->Haul->Taken==1 && D->Stores.Count(EOre::Copper)==1 && D->Stores.Items.Num()==ItemsWas+1 && !D->Stores.Items.Last().bPending && FMath::IsNearlyEqual(D->Stores.Load(),LoadWas+1) && D->Stores.Sound(Why)
            && D->Sound->Heard(TEXT("Item_Pickup"))==1 && D->Haul->Refused==0,FString::Printf(TEXT("repeated input: two presses take one fragment of 1 kg, with one quiet cue. %.1f kg carried %s"),D->Stores.Load(),*Why));
        Check(Piece(Cu).bTaken && !Piece(Cu).Loose->IsVisible() && Piece(Cu).Rock->IsVisible() && D->Haul->Left(EOre::Copper)==9 && D->Haul->Aimed!=Cu
            && Piece(Cu).Loose->GetCollisionEnabled()==ECollisionEnabled::NoCollision && Piece(Cu).Rock->GetCollisionEnabled()==ECollisionEnabled::QueryOnly,TEXT("local depletion: the fragment is gone and stops nobody, its rock stays and is solid, and the place offers nothing more"));
        Shot(TEXT("Haul-05-depleted"));
    });
    Wait(.3f);
    Do([this]{ Tap(EKeys::E); });
    Wait(.6f);
    Do([this]{ Check(D->Haul->Taken==1 && D->Stores.Count(EOre::Copper)==1,TEXT("a press at the empty pocket takes nothing")); });

    // Move out of reach and turn away while Gather is still playing.
    Do([this,Below,Fe]{ Below(Fe); });
    Aimed(Fe);
    Do([this]{ ItemsWas=D->Stores.Items.Num(); LoadWas=D->Stores.Load(); Tap(EKeys::E); });
    Do([this,Piece,Fe]
    {
        Check(D->Grasp>=0 && Piece(Fe).bTaken && D->Stores.Count(EOre::Iron)==1,TEXT("the unscanned iron is carried on the first press"));
        Put(Piece(Fe).At+FVector(-140,0,-140)-FVector(0,0,P02::SwimEye),110,0);
    });
    Wait(.12f);
    Do([this,Piece,Fe]{ Check(D->Haul->Aimed!=Fe && D->Grasp>=0 && !Piece(Fe).Loose->IsVisible(),TEXT("Gather continues out of reach while facing away from the empty bed")); });
    Until(TEXT("Gather finishes away from the iron"),2,[this]{ return D->Grasp<0; });
    Do([this,Piece,Fe]{ Check(Piece(Fe).bTaken && D->Stores.Items.Num()==ItemsWas+1 && FMath::IsNearlyEqual(D->Stores.Load(),LoadWas+1.5f),TEXT("moving away leaves exactly one additional 1.5 kg fragment in cargo")); });

    // Collected before scanning: it is carried unnamed, and the scanner names it in the pack. What is known there is known in the ice.
    Do([this]
    {
        const FReturnItem& I=D->Stores.Items.Last();
        Check(D->Haul->Taken==2 && D->Stores.Count(EOre::Iron)==1 && !D->Stores.Known[1] && FString(D->Stores.Label(I))==TEXT("Unknown") && FString(D->Stores.Full(I))==TEXT("Unidentified sample") && D->Haul->Scans==1,
            TEXT("collect before scanning: the iron is carried as an unidentified sample and no scan was needed to take it"));
        Tap(EKeys::Tab);
    });
    Wait(.4f);
    Do([this]{ D->Pack->Cursor=UReturnPack::Of(D->Stores.Items.Last()).GetCenter(); });
    Wait(.2f);
    Do([this]{ Shot(TEXT("Haul-06-unknown")); });
    Wait(.3f);
    // Step 05 (director, 19 December, 16:33): scanning in the inventory. Scan on the scanner's own menu, then the sample is picked. The
    // scanner hums and a bar fills over the sample for two seconds, then it flashes and is named. Through the real buttons.
    const auto Press=[this](const FKey& K){ Do([this,K]{ Key(K,true); }); Wait(.12f); Do([this,K]{ Key(K,false); }); Wait(.15f); };
    const auto AskScan=[this,Press]
    {
        Do([this]{ D->Pack->Cursor=UReturnPack::Of(D->Stores.Items[D->Stores.Find(TEXT("Scanner"))]).GetCenter(); });   // test setup: the pointer put where a hand would bring it
        Wait(.1f);
        Press(EKeys::RightMouseButton);
        Do([this]{ D->Pack->Cursor+=FVector2D(60,6+34*(FMath::Max(D->Pack->Acts.Find(UReturnPack::Identify),0)+.5)); });   // the row that reads Scan
        Wait(.1f);
        Press(EKeys::LeftMouseButton);
    };
    const auto OnSample=[this]{ Do([this]{ D->Pack->Cursor=UReturnPack::Of(D->Stores.Items.Last()).GetCenter(); }); Wait(.1f); };
    Do([this]{ BlockWas=D->Sound->Heard(TEXT("Scan_Loop")); });
    AskScan();
    Do([this]
    {
        const FReturnStores& S=D->Stores;
        const TArray<int32> Want={UReturnPack::Identify,UReturnPack::OnBelt,UReturnPack::ToCargo,UReturnPack::Inspect};
        Check(S.Held()==S.Find(TEXT("Scanner")) && D->Pack->Acts==Want && FString(UReturnPack::Act(UReturnPack::Identify))==TEXT("Scan"),TEXT("inventory scan: the held scanner offers Scan, Put on belt, Put in cargo and Inspect"));
        Check(D->Pack->Probe==1 && D->Pack->Menu<0 && !S.Known[1] && D->Pack->Scanned==0 && D->Sound->Heard(TEXT("Scan_Loop"))==BlockWas,TEXT("inventory scan: Scan asks for a thing to scan. Nothing hums and nothing is known yet"));
    });
    Press(EKeys::LeftMouseButton);   // still on the scanner, which is nothing to scan
    Do([this]{ Check(D->Pack->Probe==1 && D->Pack->Carry<0 && D->Pack->Probes==0,TEXT("inventory scan: a click on a thing already known begins nothing and picks nothing up")); });
    OnSample();
    Do([this]{ Shot(TEXT("Haul-06-choose")); });
    Wait(.2f);
    Press(EKeys::LeftMouseButton);
    Wait(.7f);
    Do([this]
    {
        Check(D->Pack->Probe==2 && D->Pack->ProbeItem==D->Stores.Items.Num()-1 && D->Pack->Probed>.25f && D->Pack->Probed<.75f && D->Pack->Probes==1 && !D->Stores.Known[1] && D->Sound->Heard(TEXT("Scan_Loop"))==BlockWas+1,
            FString::Printf(TEXT("inventory scan: a click on the unidentified sample starts the scan with the scanner's loop, %.0f%% done after a second and nothing known yet"),D->Pack->Probed*100));
        Shot(TEXT("Haul-07-scanning"));
    });
    Wait(.2f);
    Press(EKeys::Escape);
    Do([this]{ Check(!D->Pack->Busy() && D->Pack->Probe==0 && !D->Stores.Known[1] && D->Pack->Scanned==0 && D->Sound->Heard(TEXT("Scan_Complete"))==1,TEXT("inventory scan: Esc gives the scan up. The screen closes, nothing is known and no cue sounds")); });
    Press(EKeys::Tab);
    AskScan();
    OnSample();
    Press(EKeys::LeftMouseButton);
    Wait(2.f);
    Do([this]
    {
        const FReturnItem& I=D->Stores.Items.Last();
        Check(D->Stores.Known[1] && D->Pack->Scanned==1 && FString(D->Stores.Label(I))==TEXT("Iron") && FString(D->Stores.Full(I))==TEXT("Iron ore") && D->Sound->Heard(TEXT("Scan_Complete"))==2 && D->Haul->Scans==1,
            TEXT("scanner on a carried item: after its two seconds the sample is named in the pack, with the scan's cue"));
        Check(D->Pack->Probe==0 && D->Pack->Flashed==1 && D->Pack->Flash>0 && D->Pack->Probes==2 && D->Sound->Heard(TEXT("Scan_Loop"))==BlockWas+2,
            FString::Printf(TEXT("inventory scan: the named sample flashes (%.2f s left), the loop has stopped and nothing more is asked for"),D->Pack->Flash));
        Shot(TEXT("Haul-07-named"));
    });
    Wait(.3f);
    Do([this]{ Tap(EKeys::Tab); });
    Wait(.4f);

    // Away and back: what was taken stays taken. And the knowledge holds at another landmark.
    // Test setup: first from beyond the hand's reach, about 2 m off.
    Do([this,Piece,RidgeFe]{ Put(Piece(RidgeFe).At+FVector(-140,0,-140)-FVector(0,0,P02::SwimEye),0,40); });
    Run(.9f,[this,Piece,RidgeFe](float){ FaceAt(Piece(RidgeFe).At); });
    Do([this]{ Check(D->Haul->Aimed<0 && !D->Haul->bNear && D->Haul->Notices==1 && D->Cues->Readout==0 && D->Cues->Offer!=EReturnOffer::Gather,TEXT("a known piece beyond the hand's reach is looked at and is not named: the name comes with the offer to take it")); });
    Do([this,Below,RidgeFe]{ Below(RidgeFe); });
    Aimed(RidgeFe);
    Do([this]
    {
        Check(D->Haul->Notices==2 && D->Cues->Readout==int32(EHaulSay::Known) && D->Cues->Sample==TEXT("IRON ORE") && D->Haul->Scans==1,TEXT("shared knowledge: iron named in the pack is named at once at the second group"));
        // Test setup: the spare tank, the kit, the meals, the water and one more copper in the pack, 13.5 kg carried.
        FReturnStores& S=D->Stores;
        for (const TCHAR* Name:{TEXT("Tank"),TEXT("Kit"),TEXT("Meal_1"),TEXT("Meal_2"),TEXT("Meal_3"),TEXT("Water")}) S.Quick(S.Find(Name),true);
        { int32 Item=-1; S.Reserve(EOre::Copper,Item); S.Keep(Item); }
        ItemsWas=S.Items.Num(); LoadWas=S.Load(); BlockWas=D->Sound->Heard(TEXT("Item_Blocked"));
        Tap(EKeys::E);
    });
    Wait(.7f);
    Do([this,Piece,RidgeFe]
    {
        Check(D->Haul->Refused==1 && D->Haul->Say==EHaulSay::TooHeavy && D->Cues->Readout==0 && D->Pack->Said(D->Stores)==TEXT("TOO HEAVY TO CARRY") && D->Stores.Items.Num()==ItemsWas && D->Stores.Load()==LoadWas && !Piece(RidgeFe).bTaken && Piece(RidgeFe).Loose->IsVisible() && D->Grasp<0
            && D->Sound->Heard(TEXT("Item_Blocked"))==BlockWas+1 && D->Sound->Heard(TEXT("Item_Pickup"))==2,
            FString::Printf(TEXT("a full pack by weight: with %.1f kg carried, 1.5 kg of iron is refused before the hand moves, and said so"),LoadWas));
        Check(D->Haul->Left(EOre::Iron)==9,TEXT("the refused fragment is still in the ice"));
        Shot(TEXT("Haul-08-heavy"));
    });
    Wait(.3f);
    Do([this,Below,Cu]
    {
        // Test setup: the tank and that copper to the locker and every free cell filled with carbon, half a kilogram to spare.
        FReturnStores& S=D->Stores;
        S.Quick(S.Find(TEXT("Tank")),true);
        S.Quick(S.Items.Num()-1,true);
        while (S.Free(EStore::Suit)>0) { int32 Item=-1; if (S.Reserve(EOre::Carbon,Item)!=EDeny::None) break; S.Keep(Item); }
        ItemsWas=S.Items.Num(); LoadWas=S.Load();
        Below(Cu);
    });
    Do([this,Piece,Cu]{ Check(Piece(Cu).bTaken && !Piece(Cu).Loose->IsVisible(),TEXT("revisited: the depleted pocket is still empty")); });
    Do([this,Below,Ice]{ Below(Ice); });
    Aimed(Ice);
    Wait(2.6f);
    Do([this]{ Tap(EKeys::E); });
    Wait(.7f);
    Do([this,Piece,Ice]
    {
        Check(D->Stores.Free(EStore::Suit)==0 && LoadWas<=13.5f+1e-3f && D->Haul->Refused==2 && D->Haul->Say==EHaulSay::NoRoom && D->Cues->Readout==0 && D->Pack->Said(D->Stores)==TEXT("NO ROOM IN SUIT CARGO") && D->Stores.Items.Num()==ItemsWas && D->Stores.Load()==LoadWas && !Piece(Ice).bTaken && Piece(Ice).Loose->IsVisible() && D->Grasp<0 && D->Sound->Heard(TEXT("Item_Pickup"))==2,
            FString::Printf(TEXT("a full pack by room: with no cell free at %.1f kg, an ice sample of 0.5 kg is refused before the hand moves"),LoadWas));
        Shot(TEXT("Haul-09-full"));
    });
    Wait(.3f);

    // The wrist under the strip: each page names itself and the other, and the strip adds how to turn it.
    Do([this]{ Tap(EKeys::Q); });
    Wait(.9f);
    Do([this]
    {
        Check(D->bWristUp && D->Cues->bFlip && D->Cues->bStrip && D->Pack->bFootWrist && D->Dials->bPaged && D->Dials->Leaf==0 && D->Haul->Aimed<0 && D->Cues->Readout!=int32(EHaulSay::Hold),TEXT("wrist raised: the strip adds the page hint, the vitals page is shown and the scanner rests"));
        Shot(TEXT("Haul-10-vitals"));
    });
    Wait(.3f);
    Do([this]{ Tap(EKeys::LeftMouseButton); });
    Wait(.5f);
    Do([this]{ Check(D->WristPage==1 && D->Haul->Progress==0,TEXT("the left button turns the page and does not scan while the wrist is up")); Shot(TEXT("Haul-11-log")); });
    Wait(.3f);
    Do([this]{ Tap(EKeys::RightMouseButton); });
    Wait(.2f);
    Do([this]{ Check(D->WristPage==0,TEXT("the right button turns it back")); Tap(EKeys::Q); });
    Wait(.6f);

    // The left button is the tool's (director, 18 December): it switches the lamp, and the raised wrist takes it for its pages.
    Do([this]{ Check(D->Stores.Equip(0)==EDeny::None && D->Stores.Held()==D->Stores.Find(TEXT("Lamp")),TEXT("test setup: the lamp comes from the belt into the hand")); });
    Until(TEXT("the lamp comes to hand"),3,[this]{ return D->Shown==1 && !D->HandClip; });
    Wait(.3f);
    Do([this]{ Check(D->Beam->IsVisible() && D->Pack->FootTool==1,TEXT("lamp in hand: it is lit and the controls name its switch")); Shot(TEXT("Haul-17-lamp")); Tap(EKeys::LeftMouseButton); });
    Wait(.3f);
    Do([this]{ Check(!D->Beam->IsVisible(),TEXT("the left button switches the lamp off")); Tap(EKeys::F); });
    Wait(.3f);
    Do([this]{ Check(!D->Beam->IsVisible(),TEXT("F no longer switches it")); Tap(EKeys::LeftMouseButton); });
    Wait(.3f);
    Do([this]{ Check(D->Beam->IsVisible(),TEXT("the left button switches it on again")); Tap(EKeys::Q); });
    Wait(.9f);
    Do([this]{ Tap(EKeys::LeftMouseButton); });
    Wait(.4f);
    Do([this]{ Check(D->bWristUp && D->WristPage==1 && D->Beam->IsVisible(),TEXT("wrist raised: the left button turns the page and leaves the lamp lit")); Tap(EKeys::RightMouseButton); });
    Wait(.3f);
    Do([this]{ Check(D->WristPage==0 && D->Beam->IsVisible(),TEXT("and the right button turns it back")); Tap(EKeys::Q); });
    Wait(.6f);

    // Swum straight at with the key held, an ore in its bed and a loose piece of ice both stop the body, and stay within reach.
    for (int32 i:{RidgeFe,Ice})
    {
        const TSharedRef<double> Least=MakeShared<double>(1e9);
        Do([this,Piece,i]
        {
            const FVector At=Piece(i).At+Piece(i).Out*220-FVector(0,0,P02::SwimEye);
            const FRotator Look=(Piece(i).At-At).Rotation();
            Float(At,Look.Yaw,FMath::Min(Look.Pitch,85.),V()->TankLitres);
            Forward(0,true);
        });
        Run(4,[this,Piece,i,Least](float){ FaceAt(Piece(i).At); *Least=FMath::Min(*Least,FVector::Dist(D->GetActorLocation(),Piece(i).At)); });
        Do([this,Piece,i,Least]
        {
            Forward(0,false);
            const bool bIce=Piece(i).Kind==EOre::Ice;
            Check(Swim()->Bumps>0 && *Least>=(bIce ? 33 : 40) && *Least<=115,FString::Printf(TEXT("swum into: the %s stops the body, whose middle comes no nearer than %.0f cm to its own, %d contacts"),bIce?TEXT("loose ice"):TEXT("iron in its bed"),*Least,Swim()->Bumps));
        });
        Wait(.3f);
    }

    // Fresh cargo for two distinct presses within one Gather clip.
    Do([this,Piece,Cu]
    {
        Waking();
        Float(Piece(Cu).At+FVector(-62,0,-70),0,40,V()->TankLitres);
        D->Time=12;
    });
    Aimed(Cu);
    Do([this]{ ItemsWas=D->Stores.Items.Num(); Tap(EKeys::E); });
    Do([this,Below,Fe]{ Below(Fe); });
    Aimed(Fe);
    Do([this]
    {
        Check(D->Grasp>=0 && D->Stores.Count(EOre::Copper)==1 && D->Cues->Offer==EReturnOffer::Gather,TEXT("a second fragment is offered while the first Gather is playing"));
        Tap(EKeys::E);
    });
    Do([this,Piece,Cu,Fe]
    {
        Check(Piece(Cu).bTaken && Piece(Fe).bTaken && D->Haul->Taken==2 && D->Stores.Items.Num()==ItemsWas+2
            && D->Stores.Count(EOre::Copper)==1 && D->Stores.Count(EOre::Iron)==1,TEXT("rapid E presses collect both distinct fragments immediately"));
    });
    Wait(.12f);
    Do([this]{ Tap(EKeys::Tab); });
    Wait(.5f);
    Do([this]
    {
        FString Why;
        Check(D->Pack->bOpen && D->Stores.Items.Num()==ItemsWas+2 && D->Stores.Count(EOre::Copper)==1 && D->Stores.Count(EOre::Iron)==1
            && D->Stores.Sound(Why),TEXT("opening equipment during pickup keeps both samples exactly once"));
        Tap(EKeys::Tab);
    });
    Wait(.4f);

    // The pod states its repairs and offers none that does not work.
    Do([this]
    {
        Waking();
        D->Time=12;
        Check(D->Haul->Taken==0 && D->Haul->Left(EOre::Copper)==10 && D->Haul->Left(EOre::Iron)==10 && D->Haul->Pieces[0].Loose->IsVisible() && D->Haul->Pieces[0].Loose->GetCollisionEnabled()==ECollisionEnabled::QueryOnly && !D->Stores.Known[0] && !D->Stores.Known[1] && D->Stores.Items.Num()==FReturnStores::Fixed,
            TEXT("restart: every fragment is back in its pocket, nothing is known and nothing gathered is carried"));
        Put(Spot(EPodPart::Fabricator),0,0);
    });
    Until(TEXT("look at the fabricator"),4,[this]{ return FaceAt(Sight(EPodPart::Fabricator)) && D->Aimed==EPodPart::Fabricator; });
    Wait(.3f);
    Do([this]
    {
        Check(D->Cues->Offer==EReturnOffer::Interact && D->Cues->Row==FVector2D(0,UReturnCues::OfferRow+13) && D->Pack->Said(D->Stores).IsEmpty() && D->Panels->Told[UReturnPanels::Fabricator]==0 && D->Scar && D->Scar->IsVisible(),
            TEXT("fabricator: INTERACT under the aim and nothing said of what is carried, its own screen counts 0 of 2 and 0 of 1, and the casing shows its damage"));
        BlockWas=D->Sound->Heard(TEXT("Item_Denied"));
        Tap(EKeys::E);
    });
    Wait(.4f);
    Do([this]
    {
        Check(D->Pack->Said(D->Stores)==TEXT("MISSING MATERIALS") && D->Sound->Heard(TEXT("Item_Denied"))==BlockWas+1 && D->Cues->Offer==EReturnOffer::Interact && !D->Pod.bFabricating,
            TEXT("pressed with nothing carried: MISSING MATERIALS in the refusal notice, one cue, and INTERACT stays"));
        Shot(TEXT("Haul-12-service-short"));
    });
    Wait(2.6f);
    Do([this]
    {
        // Test setup: two copper and one iron in the pack.
        FReturnStores& S=D->Stores;
        for (EOre Kind:{EOre::Copper,EOre::Copper,EOre::Iron}) { int32 Item=-1; S.Reserve(Kind,Item); S.Keep(Item); }
        Before=D->Sound->Heard(TEXT("Fabricator_Stall"));
    });
    Wait(.3f);
    Do([this]
    {
        Check(D->Pod.Copper==2 && D->Pod.Iron==1 && D->Panels->Told[UReturnPanels::Fabricator]==21 && !D->Pod.bFabricating && D->Cues->Offer==EReturnOffer::Interact && D->Pack->Said(D->Stores).IsEmpty(),
            TEXT("with 2 copper and 1 iron carried the machine's own screen counts them, and the aim still offers INTERACT alone"));
        Shot(TEXT("Haul-13-service-ready"));
        Tap(EKeys::E);
    });
    Wait(.4f);
    // Step 05 made the repair real: one press with the materials carried and identified mends the machine. These three were given
    // unidentified, so the press is refused and nothing is spent, and the log still speaks of what is carried. The repair itself is
    // checked by -ReturnFrom=fab.
    Do([this]{ Check(!D->Pod.bFabricating && D->Pod.Mending<0 && D->Mends==0 && D->Stores.Count(EOre::Copper)==2 && D->Stores.Count(EOre::Iron)==1 && D->Pack->Said(D->Stores)==TEXT("UNIDENTIFIED MATERIALS"),TEXT("pressed with everything carried but unidentified: refused with UNIDENTIFIED MATERIALS, nothing is repaired or spent")); Tap(EKeys::Q); });
    Wait(.8f);
    Do([this]{ Tap(EKeys::RightMouseButton); });
    Wait(.5f);
    Do([this]{ Check(D->Words.Contains(TEXT("ENOUGH")) && !D->Pod.bFabricating && D->Pod.Mending<0 && D->Stores.Count(EOre::Copper)==2 && D->Stores.Count(EOre::Iron)==1,FString::Printf(TEXT("still unrepaired with everything carried, and the log: %s"),*D->Words.Replace(TEXT("\n"),TEXT(" / ")))); Shot(TEXT("Haul-14-log-enough")); });
    Wait(.3f);
    Do([this]{ Tap(EKeys::RightMouseButton); });
    Wait(.2f);
    Do([this]{ Tap(EKeys::Q); });
    Wait(1.6f);
    Do([this]{ Put(Spot(EPodPart::Cells),0,0); BlockWas=D->Sound->Heard(TEXT("Item_Denied")); });
    Until(TEXT("look at the cell bank"),4,[this]{ return FaceAt(Sight(EPodPart::Cells)) && D->Aimed==EPodPart::Cells; });
    Wait(.3f);
    Do([this]{ Check(D->Cues->Offer==EReturnOffer::Interact && D->Cues->Row==FVector2D(0,UReturnCues::OfferRow+13) && D->Pack->Said(D->Stores).IsEmpty(),TEXT("cell bank: INTERACT under the aim, where the hatch has its prompt, and nothing said of cells")); Tap(EKeys::E); });
    Wait(.4f);
    Do([this]
    {
        Check(D->Sound->Heard(TEXT("Item_Denied"))==BlockWas+1 && D->Pack->Said(D->Stores)==TEXT("MISSING POWER CELLS") && D->Cues->Offer==EReturnOffer::Interact && !D->Pod.Cell[0] && !D->Pod.Cell[1] && D->Pod.Failing(),
            TEXT("the press is refused with MISSING POWER CELLS in the refusal notice, INTERACT stays and the bank is as it was"));
        Shot(TEXT("Haul-15-cell-short"));
        Put(FVector(-200,0,P02::StandHalf+2),0,0);
    });
    Until(TEXT("look at the clock"),4,[this]{ return FaceAt(P02::ClockAt); });
    Wait(.3f);
    Do([this]{ Shot(TEXT("Haul-16-clock")); });
    Wait(.3f);
}

// -ReturnFrom=fab runs this alone. Step 05: the machine is mended once, by hand, with exactly what it asks for. Every job takes its inputs
// once and has its place in the tray before it starts, and nothing made is lost to a full pack, a second press or a look elsewhere.
void FReturnRoute::Fab()
{
    const auto Give=[this](std::initializer_list<EOre> Kinds){ for (EOre K:Kinds) { int32 Item=-1; D->Stores.Reserve(K,Item); if (Item>=0) D->Stores.Keep(Item); } };
    const auto Carries=[this](int32 Cu,int32 Fe,int32 C,int32 M,int32 K)
    {
        const FReturnStores& S=D->Stores;
        return S.Count(EOre::Copper)==Cu && S.Count(EOre::Iron)==Fe && S.Count(EOre::Carbon)==C && S.Has(EMade::Medium)==M && S.Has(EMade::Cassette)==K;
    };
    // Every check of the stores also writes the ledger: what is carried, what the tray holds and what the machine is doing.
    const auto Sane=[this]
    {
        const FReturnStores& S=D->Stores;
        FString Why;
        const bool bOk=S.Sound(Why);
        Note(FString::Printf(TEXT("ledger  copper %d  iron %d  carbon %d  medium %d  cassette %d  /  tray %s  /  job %d  /  %.1f kg in %d things%s"),S.Count(EOre::Copper),S.Count(EOre::Iron),S.Count(EOre::Carbon),S.Has(EMade::Medium),S.Has(EMade::Cassette),
            S.Output()<0 ? TEXT("empty") : S.Items[S.Output()].bPending ? TEXT("kept") : S.Items[S.Output()].Full,D->Pod.Job,S.Load(),S.Items.Num(),bOk?TEXT(""):*(TEXT("  /  UNSOUND: ")+Why)));
        return bOk;
    };
    const auto Said=[this]{ return D->Pack->Said(D->Stores); };
    const auto Screen=[this]{ return D->Panels->Told[UReturnPanels::Fabricator]; };
    const auto Click=[this](const FKey& K){ Do([this,K]{ Key(K,true); }); Wait(.12f); Do([this,K]{ Key(K,false); }); Wait(.25f); };
    const auto Point=[this](int32 Which){ Do([this,Which]{ D->Pack->Cursor=UReturnPack::Card(Which==2?UReturnPack::Button:Which).GetCenter(); }); Wait(.1f); };   // test setup: the pointer put where a hand would bring it
    const auto Look=[this]{ Until(TEXT("look at the fabricator"),4,[this]{ return FaceAt(Sight(EPodPart::Fabricator)) && D->Aimed==EPodPart::Fabricator; }); Wait(.3f); };

    // Short by one fragment, then the exact haul (FIRST_HAUL.md: 2 copper, 2 iron and 2 carbon).
    Do([this,Give]
    {
        Waking();
        Give({EOre::Copper,EOre::Iron,EOre::Iron,EOre::Carbon,EOre::Carbon});
        Put(Spot(EPodPart::Fabricator),0,0);
    });
    Look();
    Do([this,Screen]
    {
        Check(Screen()==12 && D->Cues->Offer==EReturnOffer::Interact && D->Scar && D->Scar->IsVisible() && !D->Pod.bFabricating,TEXT("one copper short: the machine's screen counts 1 of 2 and 2 of 1, its casing shows the damage and the aim offers INTERACT"));
        BlockWas=D->Sound->Heard(TEXT("Item_Denied"));
        Tap(EKeys::E);
    });
    Wait(.4f);
    Do([this,Carries,Said]
    {
        Check(Said()==TEXT("MISSING MATERIALS") && D->Sound->Heard(TEXT("Item_Denied"))==BlockWas+1 && D->Sound->Heard(TEXT("Fabricator_Stall"))==0 && D->Pod.Mending<0 && !D->Pod.bFabricating && Carries(1,2,2,0,0),
            TEXT("pressed one copper short: MISSING MATERIALS once, no repair begun and nothing spent"));
        Shot(TEXT("Fab-01-short"));
    });
    Wait(2.6f);
    Do([this,Give]{ Give({EOre::Copper}); MendsWas=D->Mends; BreaksWas=D->Breaks; });
    Wait(.3f);
    Do([this,Screen,Said]
    {
        Check(Screen()==22 && Said().IsEmpty() && D->bService && !D->Stores.Known[0] && !D->Stores.Known[1],TEXT("the exact haul, none of it identified: the screen counts 2 of 2 and 2 of 1 and the materials are shown under the aim before any press"));
        Shot(TEXT("Fab-01-unidentified"));
        BlockWas=D->Sound->Heard(TEXT("Item_Denied"));
        Tap(EKeys::E);
    });
    Wait(.4f);
    Do([this,Carries,Said]
    {
        Check(Said()==TEXT("UNIDENTIFIED MATERIALS") && D->Sound->Heard(TEXT("Item_Denied"))==BlockWas+1 && D->Pod.Mending<0 && D->Mends==MendsWas && !D->Pod.bFabricating && Carries(2,2,2,0,0),
            TEXT("pressed with everything carried but unidentified: UNIDENTIFIED MATERIALS once, no repair begun and nothing spent"));
    });
    Wait(2.6f);
    // Test setup: the two materials identified, as the scanner or the pack's Identify would.
    Do([this]{ D->Stores.Known[int32(EOre::Copper)]=D->Stores.Known[int32(EOre::Iron)]=true; });
    Wait(.3f);
    Do([this,Said]
    {
        Check(D->bService && Said().IsEmpty() && D->Cues->Offer==EReturnOffer::Interact && D->Pod.Mending<0,TEXT("identified and carried: the materials are shown under the aim, INTERACT is offered and nothing has begun"));
        Shot(TEXT("Fab-02-ready"));
        CueWas[0]=D->Sound->Heard(TEXT("Fab_Engage")); CueWas[1]=D->Sound->Heard(TEXT("Fab_Lock"));
        Tap(EKeys::E);
    });
    Wait(1);
    // One press and the key let go: the repair runs on by itself. A step gives it up, with nothing spent.
    Do([this,Carries]
    {
        Check(D->Pod.Mending>.7f && D->Mends==MendsWas+1 && Carries(2,2,2,0,0) && D->Cues->Offer==EReturnOffer::None && D->bService,TEXT("one press, key released: the repair runs on by itself, nothing is spent yet, nothing is offered and its bar is shown"));
        Check(D->Sound->Live(TEXT("Fab_Engage")) || !D->GetWorld()->GetAudioDeviceRaw(),TEXT("the repair is heard for as long as it runs"));
        StoodAt=D->GetActorLocation();
        Key(EKeys::S,true);
    });
    Wait(.3f);
    Do([this,Carries]
    {
        Key(EKeys::S,false);
        Check(D->Pod.Mending<0 && D->Breaks==BreaksWas+1 && !D->Pod.bFabricating && Carries(2,2,2,0,0) && D->Sound->Heard(TEXT("Fab_Lock"))==CueWas[1] && FVector::Dist2D(D->GetActorLocation(),StoodAt)>.5,
            FString::Printf(TEXT("a step back after 1 s: the diver moves (%.1f cm), the repair is given up, no lock is heard and every fragment is still carried"),FVector::Dist2D(D->GetActorLocation(),StoodAt)));
    });
    Wait(3.2f);
    Do([this]{ Check(!D->Sound->Live(TEXT("Fab_Engage")),TEXT("the repair falls silent when it is given up")); });
    Do([this,Carries]{ Check(D->Pod.Mending<0 && !D->Pod.bFabricating && Carries(2,2,2,0,0),TEXT("standing still afterwards repairs nothing: a given-up repair needs a new press")); Put(Spot(EPodPart::Fabricator),0,0); });
    Look();
    Do([this]{ FabAt=D->Elapsed; Tap(EKeys::E); });
    Wait(1.2f);
    // Standing still, the view stays free and the hands stay busy: the mouse turns the head, and the pack, the wrist and a second
    // press are asked for and do nothing.
    Do([this]{ Shot(TEXT("Fab-02-repairing")); YawWas=D->Aim.Yaw; Key(EKeys::Tab,true); Key(EKeys::Q,true); Key(EKeys::E,true); });
    Run(.5f,[this](float){ Mouse=FVector2D(4,0); });
    Do([this,Carries]
    {
        Check(D->Pod.Mending>1.4f && D->Mends==MendsWas+2 && D->Breaks==BreaksWas+1 && Carries(2,2,2,0,0) && FMath::Abs(FRotator::NormalizeAxis(D->Aim.Yaw-YawWas))>.05 && !D->Pack->Busy() && !D->bWristUp && D->bService,
            FString::Printf(TEXT("pressed again and standing still: looking about (%.1f deg) does not give it up, and Tab, Q and E during the repair open nothing and start nothing"),FRotator::NormalizeAxis(D->Aim.Yaw-YawWas)));
        Key(EKeys::Tab,false); Key(EKeys::Q,false); Key(EKeys::E,false);
    });
    Until(TEXT("the manual repair completes"),5,[this]{ return D->Pod.bFabricating; });
    Do([this,Carries,Sane]
    {
        Check(D->Sound->Heard(TEXT("Fab_Lock"))==CueWas[1]+1 && D->Sound->Heard(TEXT("Fab_Engage"))==CueWas[0]+2 && D->Breaks==BreaksWas+1,TEXT("one lock for the one repair, and the repair loop begun once for each of the two presses"));
        Check(!D->Sound->Live(TEXT("Fab_Engage")),TEXT("the repair loop is let go as the lock is heard"));
        Check(FMath::Abs(D->Elapsed-FabAt-3)<.25 && D->Pod.Repairs==1 && Carries(0,1,2,0,0) && Sane(),
            FString::Printf(TEXT("repaired %.2f s after the second press for exactly 2 copper and 1 iron, leaving 1 iron and 2 carbon"),D->Elapsed-FabAt));
    });
    Wait(.4f);
    Do([this]{ Check(!D->Pack->Busy() && !D->bWristUp,TEXT("the keys held through the repair opened nothing afterwards either")); });
    Look();
    Do([this,Screen]
    {
        Check(Screen()==-2 && !D->Scar->IsVisible() && D->Cues->Offer==EReturnOffer::Interact && !D->bService,TEXT("repaired: the screen reads ONLINE, the casing's damage is gone, the materials are no longer shown and the aim still offers INTERACT"));
        Shot(TEXT("Fab-03-online"));
        Key(EKeys::E,true);
    });
    Wait(3.3f);
    Do([this,Carries]
    {
        Key(EKeys::E,false);
        Check(D->Pack->bBench && D->Pod.Repairs==1 && D->Pod.Mending<0 && D->Mends==MendsWas+2 && Carries(0,1,2,0,0) && D->Cues->Offer==EReturnOffer::None,
            TEXT("E held for three seconds on the running machine: its screen opens once, there is no second repair and nothing is spent"));
    });
    Wait(.3f);
    Do([this]{ Check(D->Pack->bBench && D->Pack->BenchLit<0 && D->Pack->BenchPicks==0 && D->Pack->BenchSel==0,TEXT("letting go of E leaves the screen open, with the first recipe shown and nothing asked")); Shot(TEXT("Fab-04-screen")); YawWas=D->Aim.Yaw; });
    Run(.3f,[this](float){ Mouse=FVector2D(3,1); });
    Do([this]{ Check(FMath::Abs(FRotator::NormalizeAxis(D->Aim.Yaw-YawWas))<.01 && D->Pack->Cursor!=FVector2D(791,560),TEXT("the mouse moves the screen's pointer and not the view")); Tap(EKeys::E); });
    Wait(.4f);
    Do([this]{ Check(!D->Pack->bBench && !D->Pack->Busy(),TEXT("E closes the screen again")); });
    Wait(.3f);
    Do([this]{ Check(!D->Pack->bBench && D->Cues->Offer==EReturnOffer::Interact,TEXT("and it stays closed, with INTERACT offered again")); Tap(EKeys::E); });
    Wait(.4f);
    Do([this]{ Check(D->Pack->bBench,TEXT("the next press opens it")); CueWas[0]=D->Sound->Heard(TEXT("Fab_Cycle")); CueWas[1]=D->Sound->Heard(TEXT("Fab_Ready")); BlockWas=D->Sound->Heard(TEXT("Item_Blocked")); DeniedWas=D->Sound->Heard(TEXT("Item_Denied")); });

    // The recipes, chosen on the screen with the mouse and asked for with its button: what each takes and gives, and what a second press does.
    Point(1);
    Click(EKeys::LeftMouseButton);
    Do([this,Carries]{ Check(D->Pack->BenchSel==1 && D->Pack->BenchPicks==0 && Carries(0,1,2,0,0) && D->Pod.Jobs==0,TEXT("a pick on the cassette's row chooses it and spends nothing")); });
    Point(2);
    Click(EKeys::LeftMouseButton);
    Do([this,Carries,Said]
    {
        Check(Said()==TEXT("MISSING MATERIALS") && D->Sound->Heard(TEXT("Item_Denied"))==DeniedWas+1 && D->Sound->Heard(TEXT("Item_Blocked"))==BlockWas && Carries(0,1,2,0,0) && D->Pod.Job<0 && D->Stores.Output()<0 && D->Pack->bBench,
            TEXT("Craft for the cassette without a medium: refused with MISSING MATERIALS once, nothing spent, the tray left free and the screen still open"));
        Shot(TEXT("Fab-05-refused"));
    });
    Point(0);
    Click(EKeys::LeftMouseButton);
    Do([this,Carries]{ Check(D->Pack->BenchSel==0 && Carries(0,1,2,0,0),TEXT("the medium chosen instead: still nothing spent")); });
    Point(2);
    Click(EKeys::LeftMouseButton);
    Do([this,Carries]
    {
        Check(Carries(0,1,0,0,0) && D->Pod.Tray==0 && D->Pod.Job<0 && D->Pod.Jobs==1 && D->Stores.Output()>=0 && !D->Stores.Items[D->Stores.Output()].bPending,TEXT("Craft: two carbon are taken and one filter medium lies in the tray at once"));
        Check(D->Sound->Heard(TEXT("Fab_Ready"))==CueWas[1]+1 && D->Sound->Heard(TEXT("Fab_Cycle"))==CueWas[0],TEXT("one ready cue for the medium, and no cycle for a job done at once"));
        Check(D->Sound->Heard(TEXT("Fab_Select"))==2 && D->Sound->Heard(TEXT("Fab_Press"))==1,FString::Printf(TEXT("a tick for each of the two changes of recipe and one press for the one accepted Craft, none for the refused one (%d, %d)"),D->Sound->Heard(TEXT("Fab_Select")),D->Sound->Heard(TEXT("Fab_Press"))));
    });
    Wait(2.8f);   // the notice of the refusal has gone
    Do([this,Screen]{ Check(Screen()==-10,TEXT("the machine's own screen reads OUTPUT READY with the filter medium")); Shot(TEXT("Fab-06-medium-ready")); });
    // A filled tray locks both recipes until collection.
    Point(1);
    Click(EKeys::LeftMouseButton);
    Do([this,Carries,Said]{
        Check(D->Pack->BenchSel==0 && Carries(0,1,0,0,0) && D->Pod.Tray==0 && D->Pod.Jobs==1 &&
            Said()==TEXT("COLLECT THE OUTPUT FIRST") && D->Sound->Heard(TEXT("Item_Blocked"))==BlockWas+1 &&
            D->Sound->Heard(TEXT("Fab_Select"))==2,TEXT("occupied tray blocks recipe clicks with an alert and no selection tick"));
        BlockWas=D->Sound->Heard(TEXT("Item_Blocked"));
        Shot(TEXT("Fab-06-locked"));
    });
    Point(2);
    Click(EKeys::LeftMouseButton);
    Do([this,Carries,Sane]{ Check(Carries(0,1,0,1,0) && D->Pod.Tray<0 && D->Stores.Output()<0 && D->Pod.Collected==1 && D->Pod.Jobs==1 && Sane(),TEXT("the button collects: one iron and one medium are carried, as the haul sheet expects after refining, and no job has begun")); });
    Point(1);
    Click(EKeys::LeftMouseButton);
    Do([this]{ Check(D->Pack->BenchSel==1 && D->Pod.Tray<0 && D->Sound->Heard(TEXT("Fab_Select"))==3,TEXT("collection unlocks recipe selection")); });
    Point(2);
    Click(EKeys::LeftMouseButton);
    Do([this,Carries]
    {
        Check(Carries(0,0,0,0,0) && D->Pod.Job==1 && D->Pod.JobLeft>5.5f && D->Pod.Jobs==2 && D->Stores.Output()>=0 && D->Stores.Items[D->Stores.Output()].bPending,
            TEXT("Craft for the cassette: one medium and one iron are taken once, six seconds begin and the tray is kept for the cassette"));
        FabAt=D->Elapsed-(6-D->Pod.JobLeft);
    });
    Click(EKeys::LeftMouseButton);
    Click(EKeys::LeftMouseButton);
    Do([this,Carries,Said,Sane,Screen]
    {
        Check(Said()==TEXT("FABRICATOR BUSY") && D->Sound->Heard(TEXT("Item_Blocked"))==BlockWas+2 && D->Sound->Heard(TEXT("Item_Denied"))==DeniedWas+1 && D->Pod.Jobs==2 && D->Pod.Collected==1 && Carries(0,0,0,0,0) && Sane(),TEXT("pressed twice more while it works: FABRICATOR BUSY, nothing spent, and nothing to collect yet"));
        Check(Screen()<=-1100 && Screen()>-1200,TEXT("the machine's own screen reads WORKING with the cassette and its seconds"));
        Check(D->Sound->Live(TEXT("Fab_Cycle")) || !D->GetWorld()->GetAudioDeviceRaw(),TEXT("the motor turns while the job runs"));   // nothing turns in a run with -nosound
        Shot(TEXT("Fab-07-working"));
        Tap(EKeys::Tab);
    });
    Wait(.4f);
    Do([this]{ Check(!D->Pack->Busy() && D->Pod.Job==1,TEXT("Tab closes fabrication without opening inventory or interrupting the job")); Tap(EKeys::E); });
    Wait(.4f);
    Do([this]{ Check(D->Pack->bBench && D->Pod.Job==1,TEXT("the busy fabricator reopens")); Tap(EKeys::Escape); });
    Wait(.4f);
    Do([this]{ Check(!D->Pack->Busy() && D->Pod.Job==1,TEXT("Esc closes fabrication and the job goes on")); Tap(EKeys::Q); });
    Until(TEXT("the job finishes while the wrist is read"),8,[this]{ return D->Pod.Tray==1; });
    Do([this]
    {
        Check(D->bWristUp && D->Pod.Job<0 && FMath::Abs(D->Elapsed-FabAt-6)<.25,FString::Printf(TEXT("the cassette was finished after %.2f s with the wrist raised"),D->Elapsed-FabAt));
        Check(D->Sound->Heard(TEXT("Fab_Cycle"))==CueWas[0]+1 && D->Sound->Heard(TEXT("Fab_Ready"))==CueWas[1]+2,TEXT("one cycle for the assembly, started once, and a second ready cue as the cassette enters the tray"));
        Check(!D->Sound->Live(TEXT("Fab_Cycle")),TEXT("the motor is let go as the job ends"));
        Tap(EKeys::E);
    });
    Wait(.4f);
    Do([this]{ Check(!D->Pack->bBench,TEXT("E with the wrist raised opens nothing")); Tap(EKeys::Q); });
    Wait(.9f);
    Do([this,Screen]{ Check(Screen()==-11,TEXT("the screen reads OUTPUT READY with the filter cassette")); Shot(TEXT("Fab-08-cassette-ready")); D->Pack->BenchSel=0; });
    Wait(.3f);
    // Collected by controller: X opens, up and down choose a recipe, A presses the button, B closes.
    Do([this]{ Tap(EKeys::Gamepad_FaceButton_Left); });
    Wait(.4f);
    Do([this]{ Check(D->Pack->bBench && D->Pack->BenchSel==1,TEXT("controller: X opens the screen on what lies in the tray")); Tap(EKeys::Gamepad_DPad_Up); });
    Wait(.4f);
    Do([this,Said]{ Check(D->Pack->BenchSel==1 && D->Pod.Tray==1 && Said()==TEXT("COLLECT THE OUTPUT FIRST"),TEXT("occupied tray blocks D-pad recipe changes")); Tap(EKeys::Gamepad_DPad_Down); });
    Wait(.4f);
    Do([this]{ Check(D->Pack->BenchSel==1,TEXT("down keeps the finished cassette selected")); Shot(TEXT("Fab-09-collect")); Tap(EKeys::Gamepad_FaceButton_Bottom); });
    Wait(.4f);
    Do([this,Carries,Sane]
    {
        Check(Carries(0,0,0,0,1) && D->Pod.Collected==2 && D->Stores.Items.Num()==FReturnStores::Fixed+1 && Sane(),TEXT("A collects: exactly one cassette, and no fragment or medium of the exact haul is left"));
        Check(D->Sound->Heard(TEXT("Part_Pickup"))==2 && D->Sound->Heard(TEXT("Item_Pickup"))==0,TEXT("each part from the tray has its own quiet cue, not the breaking rock of a mineral"));
        Tap(EKeys::Gamepad_DPad_Up);
    });
    Wait(.4f);
    Do([this]{
        Check(D->Pack->BenchSel==0 && D->Pod.Tray<0,TEXT("collection unlocks D-pad selection"));
        Tap(EKeys::Gamepad_FaceButton_Right);
    });
    Wait(.4f);
    Do([this,Carries]
    {
        Check(!D->Pack->bBench && !D->Pack->Busy(),TEXT("B closes the screen"));
        // Step 06: the filter works from the start on its worn cassette. Making a new one changes nothing there until it is fitted.
        Check(D->Pod.bFabricating && D->Pod.Fits==0 && D->Pod.Share()<=20 && FMath::IsNearlyEqual(D->Pod.Filter+D->Pod.Made,200.f,.05f),FString::Printf(TEXT("the fabricator runs, and the filter still has its old cassette, at %d%%, until the new one is fitted"),D->Pod.Share()));
        // The diver leaves the panel.
        Put(FVector(-200,0,P02::StandHalf+2),0,0);
    });
    Wait(1);
    Do([this,Screen]
    {
        FString Title,Words;
        D->Pod.Thought(Title,Words);
        Check(D->Pod.bFabricating && D->Pod.Repairs==1 && Screen()==-2 && D->Aimed!=EPodPart::Fabricator,TEXT("away from the panel the machine stays repaired and idle"));
        Check(Words.Contains(TEXT("FIT THIS UNDER")),FString::Printf(TEXT("the log: %s"),*Words.Replace(TEXT("\n"),TEXT(" / "))));
    });

    // A full pack: the cassette needs two cells side by side. The job frees two that are apart.
    Do([this,Give,Carries]
    {
        Waking();
        D->Pod.bFabricating=true;      // test setup: the machine already runs
        Give({EOre::Carbon,EOre::Carbon});
        D->Make(EMade::Medium);
        D->Take();                     // the medium in the first cell
        Give({EOre::Ice,EOre::Iron});  // ice in the second, iron in the third
        for (int32 i=0;i<17;i++) Give({EOre::Ice});
        Check(D->Stores.Free(EStore::Suit)==0 && Carries(0,1,0,1,0),FString::Printf(TEXT("test setup: suit cargo is full with %.1f kg, a medium and an iron among it"),D->Stores.Load()));
        Check(D->Make(EMade::Cassette)==EDeny::None && D->Stores.Free(EStore::Suit)==2,TEXT("the job starts from a full pack and frees the two cells of its inputs"));
    });
    Until(TEXT("the cassette is finished"),8,[this]{ return D->Pod.Tray==1; });
    Do([this,Carries,Said,Sane]
    {
        FReturnStores& S=D->Stores;
        Check(D->Take()==EDeny::NoFootprint && Said()==TEXT("NO ROOM IN SUIT CARGO") && D->Pod.Tray==1 && S.Output()>=0 && Carries(0,0,0,0,0) && Sane(),TEXT("full pack: NO ROOM IN SUIT CARGO, and the finished cassette stays in the tray"));
        Check(D->Take()==EDeny::NoFootprint && D->Take()==EDeny::NoFootprint && S.Output()>=0 && D->Pod.Collected==1,TEXT("pressed twice more: still refused, still in the tray"));
        Check(D->Make(EMade::Medium)==EDeny::TrayFull && D->Pod.Job<0 && S.Free(EStore::Suit)==2,TEXT("and the occupied tray blocks a new job"));
        // Test setup: the ice sample between the two free cells is put away.
        S.Items.RemoveAt(S.At(EStore::Suit,1,0));
        Check(D->Take()==EDeny::None && Carries(0,0,0,0,1) && D->Pod.Tray<0 && S.Free(EStore::Suit)==1 && Sane(),TEXT("with room made the cassette is collected: exactly one, nothing lost"));
    });

    // A heavy pack refuses by weight, and a restart puts everything back.
    Do([this,Give,Said,Sane]
    {
        Waking();
        FReturnStores& S=D->Stores;
        D->Pod.bFabricating=true;      // test setup
        Give({EOre::Carbon,EOre::Carbon});
        D->Make(EMade::Medium);
        S.Quick(S.Spare(),true);       // test setup: the spare tank and six iron, 14 kg
        Give({EOre::Iron,EOre::Iron,EOre::Iron,EOre::Iron,EOre::Iron,EOre::Iron});
        Check(D->Take()==EDeny::Mass && Said()==TEXT("TOO HEAVY TO CARRY") && D->Pod.Tray==0 && S.Output()>=0 && Sane(),FString::Printf(TEXT("with %.1f kg carried the medium is refused as TOO HEAVY TO CARRY and stays in the tray"),S.Load()));
    });
    Do([this]
    {
        Waking();
        Check(!D->Pod.bFabricating && D->Pod.Job<0 && D->Pod.Tray<0 && D->Pod.Mending<0 && D->Stores.Output()<0 && D->Stores.Items.Num()==FReturnStores::Fixed,TEXT("restart with a part in the tray: the machine is broken again, its tray is empty and nothing made or gathered is carried"));
    });
    Wait(.5f);
    Do([this,Screen]{ Check(Screen()==0 && D->Scar->IsVisible(),TEXT("and its screen and casing say so")); });
    Wait(.3f);
}

// -ReturnFrom=vitals runs this alone. Step 07: the arithmetic of a whole hour on a body of its own, then the rations in the diver's hands.
void FReturnRoute::Needs()
{
    const auto Give=[this](std::initializer_list<EOre> Kinds){ for (EOre K:Kinds) { int32 Item=-1; D->Stores.Reserve(K,Item); if (Item>=0) D->Stores.Keep(Item); } };
    const auto Rations=[this](int32 What){ int32 Sum=0; for (const FReturnItem& I:D->Stores.Items) Sum+=I.Feeds==What && !I.bPending; return Sum; };
    const auto First=[this](int32 What){ for (int32 i=0;i<D->Stores.Items.Num();i++) if (D->Stores.Items[i].Feeds==What && D->Stores.Items[i].In==EStore::Suit) return i; return -1; };
    // Alt and a click on a thing do the first of its actions, which is Eat or Drink for a carried ration.
    const auto Use=[this,First](int32 What)
    {
        Do([this,First,What]{ const int32 i=First(What); if (i>=0) D->Pack->Cursor=UReturnPack::Of(D->Stores.Items[i]).GetCenter(); Key(EKeys::LeftAlt,true); });
        Wait(.12f);
        Do([this]{ Key(EKeys::LeftMouseButton,true); });
        Wait(.12f);
        Do([this]{ Key(EKeys::LeftMouseButton,false); Key(EKeys::LeftAlt,false); });
        Wait(.25f);
    };

    Do([this]
    {
        bNeedful=true;
        Waking();
        // A body apart from the diver's, stepped by the second. Two minutes of cabin and two of swimming in turn, on a full tank in mild water.
        const auto Fresh=[this]{ auto* B=NewObject<UReturnVitals>(D); B->Restore(B->TankLitres); return B; };
        const auto Second=[](UReturnVitals* B,int32 S)
        {
            const bool bOut=(S/120)%2==1;
            B->Oxygen=B->TankLitres;
            B->Body=B->CabinTarget;
            B->Advance(1,bOut,!bOut,bOut?.7f:0.f,FVector::ZeroVector);
        };
        {
            UReturnVitals* B=Fresh();
            TArray<double> Meals, Drinks;
            float Least=100;
            for (int32 S=0;S<3600 && B->Collapse==EReturnCollapse::None;S++)
            {
                Second(B,S);
                if (B->FoodStage()) { B->Eat(); Meals.Add(S/60.); }
                if (B->DrinkStage()) { B->Quench(); Drinks.Add(S/60.); }
                Least=FMath::Min(Least,B->Health);
            }
            const auto By=[](const TArray<double>& Of,double Minute){ int32 n=0; for (double M:Of) n+=M<=Minute; return n; };
            Check(Drinks.Num() && Meals.Num() && Drinks[0]>=8 && Drinks[0]<=12.5 && Meals[0]>=12 && Meals[0]<=16,FString::Printf(TEXT("normal run: the first drink is due at %.1f min and the first meal at %.1f"),Drinks.Num()?Drinks[0]:-1,Meals.Num()?Meals[0]:-1));
            Check(By(Meals,40)==2 && By(Drinks,40)==2,FString::Printf(TEXT("normal run: %d meals and %d drinks before the target finish at 40 min"),By(Meals,40),By(Drinks,40)));
            Check(Meals.Num()<=3 && Drinks.Num()<=5 && Least==100 && B->Collapse==EReturnCollapse::None,FString::Printf(TEXT("the whole hour: %d meals of 3 and %d drinks of 5 keep health at %.0f"),Meals.Num(),Drinks.Num(),Least));
        }
        {
            // A player who reads: every warning waits five minutes for an answer, as it would behind the log or the fabricator's screen.
            UReturnVitals* B=Fresh();
            int32 Meals=0, Drinks=0, Hungry=0, Thirsty=0;
            float Least=100, Weakest=1;
            for (int32 S=0;S<3600 && B->Collapse==EReturnCollapse::None;S++)
            {
                Second(B,S);
                Hungry=B->FoodStage() ? Hungry+1 : 0;
                Thirsty=B->DrinkStage() ? Thirsty+1 : 0;
                Least=FMath::Min(Least,B->Health);
                Weakest=FMath::Min(Weakest,B->Stroke());
                if (Hungry>300) { B->Eat(); Meals++; }
                if (Thirsty>300) { B->Quench(); Drinks++; }
            }
            Check(B->Collapse==EReturnCollapse::None && Least==100 && Weakest>.8f && Meals<=3 && Drinks<=5,
                FString::Printf(TEXT("reading: each warning answered five minutes late, the hour still ends with health never under %.0f and the stroke never under %.0f%%, on %d meals and %d drinks"),Least,Weakest*100,Meals,Drinks));
        }
        {
            // Forgotten provisions: one meal and one drink by minute 45, then out to the ice and back at the speed that is left, and the machine's
            // seconds. Steps 08 and 09 do not exist yet, so what remains of the hour stands in for their repairs.
            UReturnVitals* B=Fresh();
            bool bAte=false, bDrank=false;
            int32 S=0;
            for (;S<45*60 && B->Collapse==EReturnCollapse::None;S++)
            {
                Second(B,S);
                if (!bAte && B->FoodStage()) { B->Eat(); bAte=true; }
                if (!bDrank && B->DrinkStage()) { B->Quench(); bDrank=true; }
            }
            const float Before45=B->Health, Air45=B->Oxygen=B->TankLitres;
            double Metres=2*26;                           // to the group of loose ice and back (moved in from 126 m by the director, 22 December)
            for (;Metres>0 && S<3600 && B->Collapse==EReturnCollapse::None;S++) { B->Advance(1,true,false,.7f,FVector::ZeroVector); Metres-=Swim()->Cruise*B->Stroke()/100; }
            const float Used=Air45-B->Oxygen;
            for (const int32 Done=S+int32(FReturnStores::Recipe(EMade::Ration).Seconds)+30;S<Done && B->Collapse==EReturnCollapse::None;S++) B->Advance(1,false,true,0,FVector::ZeroVector);
            B->Quench();
            Check(B->Collapse==EReturnCollapse::None && Metres<=0 && S<55*60 && B->Health>0 && Used<B->TankLitres*.75f,
                FString::Printf(TEXT("late diversion: from minute 45 with health %.0f, ice is fetched and drunk by %.1f min on %.0f L, health %.0f, leaving %.1f min of the hour"),Before45,S/60.,Used,B->Health,60-S/60.));
        }
        // Each want alone, and both. What is not being watched is kept full.
        struct FWant { const TCHAR* Name; bool bFood, bDrink; EReturnCollapse End; };
        for (const FWant& W:{FWant{TEXT("hungry"),true,false,EReturnCollapse::Hunger},FWant{TEXT("thirsty"),false,true,EReturnCollapse::Thirst},FWant{TEXT("neither eaten nor drunk"),true,true,EReturnCollapse::Thirst}})
        {
            UReturnVitals* B=Fresh();
            double Warned=-1, Bare=-1, Died=-1;
            float AtBare=0, Toil=0, Stroke=0;
            for (int32 S=0;S<7200 && B->Collapse==EReturnCollapse::None;S++)
            {
                Second(B,S);
                if (!W.bFood) B->Food=80;
                if (!W.bDrink) B->Drink=80;
                if (Warned<0 && (B->FoodStage() || B->DrinkStage())) Warned=S/60.;
                if (Bare<0 && (B->FoodStage()==2 || B->DrinkStage()==2)) { Bare=S/60.; AtBare=B->Health; Toil=B->Toil(); Stroke=B->Stroke(); }
                Died=S/60.;
            }
            Check(B->Collapse==W.End && B->Health<=0 && Warned>0 && Bare>Warned+8 && AtBare>99 && Died>Bare+8,
                FString::Printf(TEXT("%s: warned at %.1f min, empty at %.1f with health %.0f, effort %.0f%% and stroke %.0f%%, health gone at %.1f"),W.Name,Warned,Bare,AtBare,Toil*100,Stroke*100,Died));
            Check((W.bFood ? Toil>1.1f : FMath::IsNearlyEqual(Toil,1.f)) && (W.bDrink ? Stroke<.85f : Stroke>.99f),FString::Printf(TEXT("%s: hunger costs effort, thirst costs the stroke, and neither does the other's part"),W.Name));
        }
        // Oxygen and temperature end a run by themselves and take no health (D41).
        {
            UReturnVitals* B=Fresh();
            B->Oxygen=0;
            for (int32 S=0;S<60 && B->Collapse==EReturnCollapse::None;S++) B->Advance(1,true,false,.7f,FVector::ZeroVector);
            Check(B->Collapse==EReturnCollapse::Oxygen && B->Health==100,TEXT("oxygen-starved: a blackout with health untouched"));
            B=Fresh();
            for (int32 S=0;S<1800 && B->Collapse==EReturnCollapse::None;S++) { B->Oxygen=B->TankLitres; B->Food=B->Drink=80; B->Advance(1,true,false,0,B->ColdAt); }
            Check(B->Collapse==EReturnCollapse::Cold && B->Health==100,TEXT("cold: a collapse with health untouched"));
        }
        // Healing is slow, and only for a diver who is fed, hydrated, warm and breathing.
        const auto Heals=[&Fresh](TFunctionRef<void(UReturnVitals*)> With)
        {
            UReturnVitals* B=Fresh();
            B->Food=B->Drink=80; B->Health=60;
            With(B);
            B->Advance(1,false,true,0,FVector::ZeroVector);
            return B->Health-60;
        };
        const float Well=Heals([](UReturnVitals*){});
        Check(Well>0 && Well<.1f && Heals([](UReturnVitals* B){ B->Food=20; })==0 && Heals([](UReturnVitals* B){ B->Drink=20; })==0
            && Heals([](UReturnVitals* B){ B->Body=34; })==0 && Heals([](UReturnVitals* B){ B->Breathless=.9f; })==0,FString::Printf(TEXT("health returns at %.1f a minute to a diver who is well, and not to one hungry, thirsty, cold or out of breath"),Well*60));

        // The rations in the stores: carried or in the open locker, once each, and nothing else can be eaten.
        FReturnStores S;
        S.Reset(false);
        FString Why;
        const int32 Meal=S.Find(TEXT("Meal_2"));
        Check(!S.Edible(Meal,false) && S.Edible(Meal,true) && !S.Edible(S.Find(TEXT("Kit")),true) && S.Feed(Meal,false)==0 && S.Items.Num()==FReturnStores::Fixed,TEXT("a meal in the shut locker and the medical kit are refused, and nothing is lost"));
        Check(S.Feed(Meal,true)==1 && S.Find(TEXT("Meal_2"))<0 && S.Items.Num()==FReturnStores::Fixed-1 && S.Sound(Why),FString::Printf(TEXT("one meal eaten is one thing fewer %s"),*Why));
        Waking();
    });

    // In the cabin, by the screen. Time goes on behind it.
    const TSharedRef<int32> PickupWas=MakeShared<int32>(0);   // pickup cues before the first ration. Eating and drinking add none
    Do([this,PickupWas]
    {
        *PickupWas=D->Sound->Heard(TEXT("Item_Pickup"));
        D->Stores.Quick(D->Stores.Find(TEXT("Meal_1")),true);   // test setup: carried, as the locker would give them
        D->Stores.Quick(D->Stores.Find(TEXT("Water")),true);
        V()->Food=20; V()->Drink=20;
        Tap(EKeys::Tab);
    });
    Wait(.5f);
    Do([this]{ Check(D->Pack->bOpen && D->Pack->Conditions.Num()==2,FString::Printf(TEXT("the screen is open and names %d conditions"),D->Pack->Conditions.Num())); Shot(TEXT("Vitals-01-conditions")); Half=V()->Drink; });
    Wait(2);
    Do([this]{ Check(V()->Drink<Half,TEXT("hydration goes on falling behind the open screen")); });
    Use(1);
    Do([this,Rations]
    {
        FString Why;
        Check(Rations(1)==2 && Rations(2)==1 && V()->Food>60 && V()->Food<66 && D->Stores.Fed[1]==1 && D->Stores.Sound(Why),FString::Printf(TEXT("Eat uses one meal, food is %.0f and two meals are left %s"),V()->Food,*Why));
        // Vitals 02: the clip puts the screen away, moves the left arm alone and lets go of it by itself.
        Check(D->FeedClip && !FCString::Strcmp(D->FeedClip,TEXT("Eat")) && !D->Pack->bOpen,TEXT("the left hand brings the meal to the helmet, with the screen out of its way"));
    });
    // The glove is over the lower edge of the view from .5 s into the clip to 1 s, and highest at .75. Before that it is still coming up.
    Until(TEXT("the glove is raised to eat"),2,[this]{ return D->FeedClip && D->FeedAt>=.72f; });
    Do([this,PickupWas]{ Check(D->Sound->Heard(TEXT("Eat"))==1 && D->Sound->Heard(TEXT("Drink"))==0 && D->Sound->Heard(TEXT("Item_Pickup"))==*PickupWas,TEXT("one meal is heard once, without the pickup cue")); Shot(TEXT("Vitals-09-eat")); });
    Wait(1.4f);
    Do([this]{ Check(!D->FeedClip,TEXT("and is free again when the clip has ended")); if (!D->Pack->bOpen) Tap(EKeys::Tab); });
    Wait(.7f);
    Use(2);
    Do([this]{ Check(D->FeedClip && !FCString::Strcmp(D->FeedClip,TEXT("Drink")),TEXT("the drink has a movement of its own")); });
    Until(TEXT("the glove is raised to drink"),2,[this]{ return D->FeedClip && D->FeedAt>=.85f; });
    Do([this,PickupWas]{ Check(D->Sound->Heard(TEXT("Drink"))==1 && D->Sound->Heard(TEXT("Eat"))==1 && D->Sound->Heard(TEXT("Item_Pickup"))==*PickupWas,TEXT("one drink is heard once, without the pickup cue")); Shot(TEXT("Vitals-10-drink")); });
    Do([this,Rations]{ Check(Rations(2)==0 && V()->Drink>65 && V()->Drink<71 && D->Stores.Fed[2]==1,FString::Printf(TEXT("Drink uses the one water ration, hydration is %.0f"),V()->Drink)); });
    Wait(2.5f);
    Do([this]{ if (!D->Pack->bOpen) Tap(EKeys::Tab); D->Stores.Quick(D->Stores.Find(TEXT("Meal_2")),true); V()->Food=95; });
    Wait(.5f);
    Use(1);
    Do([this,Rations]{ Check(Rations(1)==2 && !D->FeedClip && !D->bFeedDue && D->Sound->Heard(TEXT("Eat"))==1 && D->Pack->Said(D->Stores)==TEXT("NOT HUNGRY"),TEXT("a full diver keeps the meal, hears no eating and is told NOT HUNGRY")); Tap(EKeys::Escape); });
    Wait(.5f);

    // Time and the body go on behind the fabricator's screen and the log on the wrist.
    Do([this]{ Waking(); D->Pod.bFabricating=true; D->Pack->Bench(); Half=V()->Drink; Peak=D->Pod.Left; });   // test setup: the machine already runs
    Wait(2);
    Do([this]
    {
        Check(D->Pack->bBench && V()->Drink<Half-.05 && D->Pod.Left<Peak-1.5,TEXT("two seconds at the fabricator's screen cost two seconds of clock and body"));
        Tap(EKeys::Escape);
    });
    Wait(.4f);
    Do([this]{ Tap(EKeys::Q); });
    Wait(1);
    Do([this]{ D->WristPage=1; Half=V()->Drink; Peak=D->Pod.Left; });
    Wait(2);
    Do([this]{ Check(D->bWristUp && D->WristPage==1 && V()->Drink<Half-.05 && D->Pod.Left<Peak-1.5,TEXT("and so do two seconds of reading the log")); D->WristPage=0; });
    // All five readings at once, on the wrist and on the glass under frost, for comparing with the approved sheet.
    const auto Both=[this](const TCHAR* OnWrist,const TCHAR* OnGlass,float Litres,float Body,float Health,float Food,float Drink)
    {
        Do([this,Litres,Body,Health,Food,Drink]{ Float(FVector(2880,0,-580),180,0,Litres); V()->Body=Body; V()->Health=Health; V()->Food=Food; V()->Drink=Drink; if (!D->bWristUp) Tap(EKeys::Q); });
        Wait(1.2f);
        Do([this,OnWrist]
        {
            const UReturnDials* G=D->Dials;
            Check(G->Reserve[0]==FMath::CeilToInt32(V()->Health) && G->Reserve[1]==FMath::CeilToInt32(V()->Food) && G->Reserve[2]==FMath::CeilToInt32(V()->Drink)
                && G->Alarm[0]==V()->HealthStage() && G->Alarm[1]==V()->FoodStage() && G->Alarm[2]==V()->DrinkStage(),
                FString::Printf(TEXT("the dials tell health %d %s, food %d %s, water %d %s"),G->Reserve[0],UReturnDials::Trouble(0,G->Alarm[0]),G->Reserve[1],UReturnDials::Trouble(1,G->Alarm[1]),G->Reserve[2],UReturnDials::Trouble(2,G->Alarm[2])));
            Shot(OnWrist);
        });
        Wait(.3f);
        Do([this]{ Tap(EKeys::Q); });
        Wait(.9f);
        Do([this,OnGlass]{ Shot(OnGlass); });
        Wait(.3f);
    };
    Both(TEXT("Vitals-03-wrist-cruise"),TEXT("Vitals-04-visor-cruise"),148,37,100,78,65);
    Both(TEXT("Vitals-05-wrist-low"),TEXT("Vitals-06-visor-low"),50,36,32,21,29);
    Both(TEXT("Vitals-07-wrist-frost"),TEXT("Vitals-08-visor-frost"),20,34,18,0,0);

    // Water from ice, by the machine: one sample, one ration, one drink.
    Do([this,Give]
    {
        Waking();
        D->Pod.bFabricating=true;   // test setup: the machine already runs
        Check(D->Make(EMade::Ration)==EDeny::Short,TEXT("no ice, no water"));
        Give({EOre::Ice,EOre::Ice});
        Check(D->Make(EMade::Ration)==EDeny::None && D->Stores.Count(EOre::Ice)==1 && D->Pod.Job==int32(EMade::Ration),TEXT("one ice sample starts one water ration"));
    });
    Until(TEXT("the water ration is finished"),9,[this]{ return D->Pod.Tray==int32(EMade::Ration); });
    Do([this,First]
    {
        FString Why;
        Check(D->Take()==EDeny::None && D->Stores.Has(EMade::Ration)==1 && D->Stores.Sound(Why),FString::Printf(TEXT("collected into the pack %s"),*Why));
        V()->Drink=10;
        Check(D->Consume(First(2)) && D->Stores.Has(EMade::Ration)==0 && FMath::IsNearlyEqual(V()->Drink,60.f,.5f) && D->Stores.Sound(Why),FString::Printf(TEXT("and drunk, once: hydration %.0f %s"),V()->Drink,*Why));
        Check(!D->Consume(First(2)),TEXT("there is no second drink in it"));
    });
    Wait(2.5f);

    // Under water, sealed: the same screen feeds the diver.
    Do([this]
    {
        Float(FVector(2880,0,-580),180,0,150);
        D->Stores.Quick(D->Stores.Find(TEXT("Meal_1")),true);
        V()->Food=10;
        Tap(EKeys::Tab);
    });
    Wait(.5f);
    Use(1);
    Do([this,Rations]{ Check(D->Place==EReturnPlace::Water && Rations(1)==2 && V()->Food>50,FString::Printf(TEXT("a meal is eaten under water, food is %.0f"),V()->Food)); Shot(TEXT("Vitals-02-underwater")); if (D->Pack->bOpen) Tap(EKeys::Escape); });
    Wait(2.5f);

    // Health runs out: its own cause, then a new trial with everything back.
    Do([this]{ V()->Oxygen=150; LastOxygen=-1; V()->Food=80; V()->Drink=0; V()->Health=.1f; Before=D->Blackouts; });
    Until(TEXT("dehydration ends the run"),5,[this]{ return D->Ended>=0; });
    Do([this]{ Check(D->Cause==EReturnCollapse::Thirst && D->Blackouts==Before+1,TEXT("the run ends from dehydration and says so")); });
    Until(TEXT("the trial restarts"),8,[this]{ return D->Ended<0; });
    Wait(.3f);
    Do([this,Rations]{ Check(V()->Health==100 && V()->Food>69 && V()->Drink>69 && Rations(1)==3 && Rations(2)==1 && D->Stores.Eaten==0,TEXT("a new trial: health, food, hydration and all four rations are back")); });
}

// -ReturnFrom=filter runs this alone. Step 06 (director, 21 December): the filter works from the start on a worn cassette, which makes
// gas by itself into the filter's store. The wall only reports. E opens the filter's screen, merged with the suit's cargo: a carried
// cassette is fitted there, a tank is put in its slot and REFILL moves stored gas into it. Apart from all of that the emergency supply
// lifts the connected tank to 30 L in the cabin. Every litre a tank gains comes through the refill or the emergency supply, in the
// filter or at the emergency supply. The watch on every frame checks the worn tank separately.
void FReturnRoute::Filter()
{
    const auto Give=[this](std::initializer_list<EOre> Kinds){ for (EOre K:Kinds) { int32 Item=-1; D->Stores.Reserve(K,Item); if (Item>=0) D->Stores.Keep(Item); } };
    const auto Said=[this]{ return D->Pack->Said(D->Stores); };
    const auto Thought=[this]{ FString Title,Words; D->Pod.Thought(Title,Words); return Words.Replace(TEXT("\n"),TEXT(" ")); };
    // The filter's wall is drawn for what the pod holds now: the cassette's per cent and the whole litres stored.
    const auto Shows=[this]{ return D->Panels->Told[UReturnPanels::Filter]==UReturnPanels::Key(D->Pod); };
    const auto Tank=[this](float Litres){ V()->Oxygen=Litres; LastOxygen=-1; };   // test setup: the connected tank as a dive would have left it
    const auto Look=[this]{ Until(TEXT("look at the filter"),4,[this]{ return FaceAt(Sight(EPodPart::Filter)) && D->Aimed==EPodPart::Filter; }); Wait(.3f); };
    const auto Open=[this,Look]{ Look(); Do([this]{ Tap(EKeys::E); }); Wait(.4f); };
    const auto Close=[this]{ Do([this]{ Tap(EKeys::Escape); }); Wait(.4f); };
    const auto Click=[this](const FKey& K){ Do([this,K]{ Key(K,true); }); Wait(.12f); Do([this,K]{ Key(K,false); }); Wait(.25f); };
    // Test setup: the pointer put where a hand would bring it, then one click. 0 the socket, 1 the slot, 2 the connected tank's button,
    // 3 REFILL, 10 the spare tank in the cargo, 11 the cassette in the cargo.
    const auto PointAt=[this](int32 What)
    {
        Do([this,What]
        {
            FBox2D At=UReturnPack::Post(FMath::Min(What,3));
            if (What>=10) for (const FReturnItem& I:D->Stores.Items) if (I.In==EStore::Suit && (What==10 ? I.bTank : I.Made==int32(EMade::Cassette))) At=UReturnPack::Bin(I.X,I.Y,I.W,I.H);
            D->Pack->Cursor=At.GetCenter();
        });
        Wait(.1f);
    };
    const auto Pick=[PointAt,Click](int32 What)
    {
        PointAt(What);
        Click(EKeys::LeftMouseButton);
    };
    const auto DragCassette=[this,PointAt]
    {
        PointAt(11);
        Do([this]{ Key(EKeys::LeftMouseButton,true); });
        Wait(.2f);
        PointAt(0);
        Wait(.1f);
        Do([this]{ Key(EKeys::LeftMouseButton,false); });
        Wait(.25f);
    };
    const auto Rescued=[this]{ return D->Dials->Fault()==TEXT("EMERGENCY SUPPLY"); };
    const auto Spare=[this]{ const int32 Item=D->Stores.Spare(); return Item>=0 ? D->Stores.Items[Item].Litres : -1.f; };
    const auto TankMenu=[this,Click](bool bInsert)
    {
        Do([this,bInsert]{
            D->Pack->Cursor=UReturnPack::Post(1).GetCenter();
            if (bInsert) for (const auto& I:D->Stores.Items) if (I.In==EStore::Suit && I.bTank) D->Pack->Cursor=UReturnPack::Bin(I.X,I.Y,I.W,I.H).GetCenter();
        });
        Click(EKeys::RightMouseButton);
        Do([this,bInsert]{
            const TArray<int32> Want=bInsert ? TArray<int32>{UReturnPack::Insert,UReturnPack::Inspect} : TArray<int32>{UReturnPack::Equip,UReturnPack::TakeIt,UReturnPack::Inspect};
            Check(D->Pack->Menu>=0 && D->Pack->Acts==Want,bInsert ? TEXT("cargo tank offers Insert and Inspect") : TEXT("docked tank offers Equip, Take and Inspect"));
        });
    };
    const auto ChooseTank=[this,TankMenu,Click](int32 What)
    {
        TankMenu(What==UReturnPack::Insert);
        Do([this,What]{ D->Pack->Cursor+=FVector2D(60,What==UReturnPack::TakeIt?57:23); });
        Wait(.1f);
        Click(EKeys::LeftMouseButton);
    };
    const auto EquipSlot=[ChooseTank]{ ChooseTank(UReturnPack::Equip); };
    const auto DragOut=[this]
    {
        Do([this]{ D->Pack->Cursor=UReturnPack::Post(1).GetCenter(); Key(EKeys::LeftMouseButton,true); });
        Wait(.2f);
        Do([this]{ D->Pack->Cursor=UReturnPack::Bin(3,1,2,3).GetCenter(); });
        Wait(.2f);
        Do([this]{ Key(EKeys::LeftMouseButton,false); });
        Wait(.25f);
    };
    // Test setup: a cassette made by the machine from carried materials, as -ReturnFrom=fab checks it, and collected.
    const auto Cassette=[this,Give]
    {
        Do([this,Give]{ D->Pod.bFabricating=true; Give({EOre::Carbon,EOre::Carbon}); D->Make(EMade::Medium); D->Take(); Give({EOre::Iron}); D->Make(EMade::Cassette); });
        Until(TEXT("the cassette is made"),8,[this]{ return D->Pod.Tray==1; });
        Do([this]{ D->Take(); });
    };
    const float Whole=V()->TankLitres;

    if (FParse::Param(FCommandLine::Get(),TEXT("RefillAudio")))
    {
        // Record the game mix across a full loop with the window shut. No time scaling.
        Do([this,Tank]{ Waking(); Put(Spot(EPodPart::Filter),0,0); Tank(168); });
        Open();
        Pick(2);
        Tape(TEXT("P02-Refill"),13);
        Wait(.5f);
        Pick(3);
        Close();
        Wait(6);
        Do([this]{
            const auto* Voice=D->Sound->Last.Find(TEXT("Refill_Loop"));
            Check(!D->Pack->Busy() && D->Pod.bAsked && Voice && Voice->IsValid() && (*Voice)->IsPlaying() &&
                FVector::Dist((*Voice)->GetComponentLocation(),D->FilterFace->Bounds.Origin)<1 && D->Sound->Heard(TEXT("Refill_Loop"))==1,
                TEXT("one live flow loop at the filter with the screen shut"));
        });
        Wait(3);
        Do([this]{ Check(Docked()==200 && !D->Pod.bAsked && !D->Sound->Live(TEXT("Refill_Loop")) &&
            D->Sound->Heard(TEXT("Refill_Start"))==1 && D->Sound->Heard(TEXT("Refill_End"))==1,TEXT("one compression and one full-tank alert, no remaining loop")); });
        Tape(TEXT("P02-Refill"));
        return;
    }
    // Waking: online, a fifth of the cassette left, 100 L stored, both tanks full, nothing given to a tank by itself.
    Do([this]{ Waking(); Put(Spot(EPodPart::Filter),0,0); });
    Look();
    Do([this,Shows,Thought,Whole,Rescued]
    {
        const FReturnStores& S=D->Stores;
        const FReturnPod& P=D->Pod;
        Check(P.bCassette && P.bFiltering && P.Fits==0 && P.Made>0 && P.Made<2*D->Elapsed+1 && FMath::IsNearlyEqual(P.Filter+P.Made,200.f,.01f) && FMath::IsNearlyEqual(P.Stored-P.Made,100.f,.01f) && P.StoredWhole==1000 && P.Low(),
            FString::Printf(TEXT("the filter woke on a cassette with 200 L left to make and 100 L in a store of 1000 L: %.1f s on, %.1f L made, %d%% left and low, %.1f L stored"),D->Elapsed,P.Made,P.Share(),P.Stored));
        Check(V()->Oxygen==Whole && S.Items[S.Spare()].Litres==Whole && P.Feed==2 && !P.bAsked && P.Slot==0 && P.Given==0 && P.Spared==0,TEXT("both tanks are full, and nothing is moved without being asked for"));
        Check(Shows() && D->Dials->Volume()==TEXT("200") && !Rescued(),FString::Printf(TEXT("the wall is drawn for LOW %d%% and RESERVE %d / 1000 L, and the wrist reads %s"),P.Share(),P.Hold(),*D->Dials->Volume()));
        Check(D->Cues->Offer==EReturnOffer::Interact && D->Cues->Row!=FVector2D(0,UReturnCues::OfferRow+13),FString::Printf(TEXT("the aim offers INTERACT, clear of the screen and its readings (%.0f, %.0f from the aim)"),D->Cues->Row.X,D->Cues->Row.Y));
        Check(P.Failing() && !P.bClimate && !P.bFabricating && Thought().Contains(TEXT("CELLS ARE FAILING")),FString::Printf(TEXT("power, climate and fabricator are as damaged as before, and the log: %s"),*Thought()));
        Shot(TEXT("Filter-01-wall"));
        Tap(EKeys::E);
    });
    Wait(.5f);
    Do([this,Thought]
    {
        Check(D->Pack->bStation && D->Pack->Busy() && D->Pack->StationLit<0 && D->Pack->StationPicks==0 && D->Pod.Slot==0 && D->Cues->Offer==EReturnOffer::None,TEXT("E opens the filter's screen, with nothing picked and no tank in the slot"));
        Check(D->Pod.bKnowsFilter && Thought().Contains(TEXT("TOPPING UP ITS RESERVOIR")),FString::Printf(TEXT("and the log: %s"),*Thought()));
        Check(FMath::IsNearlyEqual(D->Pack->Feed.Stored,D->Pod.Stored,.2f) && D->Pack->Feed.Rate==2 && D->Pack->Feed.Share==D->Pod.Share() && D->Pack->Feed.Fit<0,FString::Printf(TEXT("it shows the store at %.0f L, 2 L a second being made and the cassette at %d%%"),D->Pack->Feed.Stored,D->Pack->Feed.Share));
        Shot(TEXT("Filter-02-screen"));
        DeniedWas=D->Sound->Heard(TEXT("Item_Denied")); BlockWas=D->Sound->Heard(TEXT("Item_Blocked"));
    });
    Pick(3);
    Do([this,Said]{ Check(Said()==TEXT("INSERT A TANK") && D->Sound->Heard(TEXT("Item_Denied"))==DeniedWas+1 && !D->Pod.bAsked,TEXT("REFILL with no tank in the slot: INSERT A TANK once, and nothing begun")); });
    Pick(1);
    Do([this,Said]{ Check(Said()==TEXT("CHOOSE A TANK") && D->Pod.Slot==0,TEXT("the empty slot picked: CHOOSE A TANK")); });
    Pick(2);
    Do([this]{ Check(D->Pod.Slot==1 && D->Pack->Feed.Slot==1 && !D->Pod.bAsked,TEXT("the button puts the connected tank in the slot, and nothing flows yet")); });
    Pick(3);
    Do([this,Said]{ Check(Said()==TEXT("TANK ALREADY FULL") && D->Sound->Heard(TEXT("Item_Blocked"))>BlockWas && !D->Pod.bAsked && D->Asks==0 && D->Pod.Given==0,TEXT("REFILL with a full tank: TANK ALREADY FULL, and nothing begun")); });
    Pick(1);
    Do([this]{ Check(Docked()==200 && D->Stores.WornTank()<0 && V()->Oxygen==0 && !D->Pod.bRescue,TEXT("plain click leaves the full tank docked and equipment empty without emergency oxygen")); });
    EquipSlot();
    Close();
    Do([this]{ Check(!D->Pack->bStation && !D->Pack->Busy() && D->Pod.Slot==0 && V()->Oxygen==200,TEXT("Equip reconnects the tank and clears the slot")); MadeWas=D->Pod.Made; FabAt=D->Elapsed; });

    // Passive production: 2 L a second into the store, and a tank that is not full gains nothing until a refill is asked for.
    Wait(3);
    Do([this,Tank]{ Tank(80); });
    Wait(7);
    Do([this]
    {
        const float Made=D->Pod.Made-MadeWas, Due=2*float(D->Elapsed-FabAt);
        Check(FMath::Abs(Made-Due)<.3f && FMath::IsNearlyEqual(D->Pod.Stored,100+D->Pod.Made,.02f) && FMath::IsNearlyEqual(D->Pod.Filter,200-D->Pod.Made,.02f),
            FString::Printf(TEXT("in %.1f s the cassette made %.1f L of the %.1f due at 2 L a second, all of it into the store: %.1f L stored, %.1f L left to make"),D->Elapsed-FabAt,Made,Due,D->Pod.Stored,D->Pod.Filter));
        Check(V()->Oxygen==80 && D->Pod.Given==0 && D->Pod.Feed==2,TEXT("a tank at 80 L has stood by the working filter for seven seconds and still holds 80 L: nothing is given unasked"));
    });

    // The refill asked for: 4 L a second from the store, the spare untouched. STOP holds it, and it stops by itself at capacity.
    Open();
    Pick(2);
    Do([this]{ TankWas=Docked(); });
    Wait(1);
    Do([this]{ Check(D->Pod.Slot==1 && Docked()==TankWas && !D->Pod.bAsked,TEXT("a tank in the slot gains nothing until REFILL is pressed")); });
    Pick(3);
    Do([this]{ FabAt=D->Elapsed; TankWas=Docked(); });
    Wait(10);
    Do([this,Spare]
    {
        const float Rose=Docked()-TankWas, Due=4*float(D->Elapsed-FabAt);
        Check(D->Asks==1 && D->Pod.bAsked && D->Pack->Feed.bRuns && D->Pod.Feed==1 && FMath::Abs(Rose-Due)<.6f && Docked()>118 && Docked()<125,
            FString::Printf(TEXT("REFILL starts the transfer: %.1f s on the tank has gained %.1f L of the %.1f due at 4 L a second and holds %.1f L"),D->Elapsed-FabAt,Rose,Due,Docked()));
        Check(FMath::Abs(D->Pod.Given-(Docked()-80))<.02f && FMath::Abs(D->Pod.Stored-(100+D->Pod.Made-D->Pod.Given))<.05f && Spare()==200,
            FString::Printf(TEXT("the store gave exactly that (%.1f L) and holds %.1f L, 100 L and the %.1f L made less what it gave. The spare still holds %.0f L"),D->Pod.Given,D->Pod.Stored,D->Pod.Made,Spare()));
        Shot(TEXT("Filter-03-refilling"));
    });
    Pick(3);
    Do([this]{ Check(!D->Pod.bAsked && D->Pod.Slot==1,TEXT("the same button, now STOP, ends the transfer and the tank stays in the slot")); TankWas=Docked(); });
    Wait(1.5f);
    Do([this]{ Check(Docked()==TankWas && D->Pod.Feed==2,FString::Printf(TEXT("stopped, the tank keeps exactly %.1f L: nothing resumes by itself"),Docked())); });
    Pick(3);
    Do([this]{ Check(D->Pod.bAsked && D->Asks==2,TEXT("pressed again it runs again")); Pace(4); });
    Until(TEXT("the tank is full"),40,[this]{ return D->Pod.Feed==2; });
    Do([this,Whole]
    {
        Pace(1);
        Check(Docked()==Whole && !D->Pod.bAsked && D->Pod.Slot==1 && FMath::Abs(D->Pod.Given-120)<.05f,FString::Printf(TEXT("the refill stops by itself at capacity: %.1f L in the tank, %.1f L taken from the store"),Docked(),D->Pod.Given));
        Check(D->Sound->Heard(TEXT("Refill_Start"))==2 && D->Sound->Heard(TEXT("Refill_Loop"))==2 &&
            D->Sound->Heard(TEXT("Refill_End"))==1,TEXT("STOP and resume give two starts and loops but only one completion"));
        Shot(TEXT("Filter-04-full"));
    });
    EquipSlot();
    Close();
    Wait(.3f);
    Do([this,Shows]{ Check(Shows() && D->Dials->Volume()==TEXT("200"),TEXT("the wall is drawn for what is stored now, and the wrist reads 200")); });

    // A full store stops the cassette and costs it nothing. Then the cassette is spent: what is stored stays.
    Do([this]{ D->Pod.Stored=D->Pod.StoredWhole-10; D->Pod.Filter=50; });   // test setup: 990 L stored, 50 L left to make
    Wait(8);
    Do([this,Shows]
    {
        Check(D->Pod.Stored==D->Pod.StoredWhole && FMath::Abs(D->Pod.Filter-40)<.05f && Shows(),FString::Printf(TEXT("with 990 L stored and 50 L left to make, eight seconds fill the store to %.0f L and stop there: the cassette still has %.1f L"),D->Pod.Stored,D->Pod.Filter));
        Shot(TEXT("Filter-05-store-full"));
        D->Pod.Stored=40; D->Pod.Filter=10;   // test setup: the last 10 L of the cassette
    });
    Wait(7);
    Do([this,Shows,Thought,Rescued]
    {
        Check(D->Pod.Filter==0 && D->Pod.Share()==0 && D->Pod.bSpent && FMath::Abs(D->Pod.Stored-50)<.05f && Shows() && !Rescued(),FString::Printf(TEXT("the cassette's last 10 L go into the store and it is spent: %.1f L stored, the wall drawn for EMPTY"),D->Pod.Stored));
        Check(Thought().Contains(TEXT("CASSETTE IS SPENT")),FString::Printf(TEXT("the log: %s"),*Thought()));
        Shot(TEXT("Filter-06-spent"));
    });
    Wait(.3f);
    Do([this]{ Tap(EKeys::Q); });
    Wait(.8f);
    Do([this]{ Tap(EKeys::RightMouseButton); });
    Wait(.5f);
    Do([this]{ Check(D->bWristUp && D->WristPage==1 && D->Words.Contains(TEXT("CASSETTE IS SPENT")),TEXT("and the wrist's log page carries it")); Shot(TEXT("Filter-06-log")); });
    Wait(.3f);
    Do([this]{ Tap(EKeys::RightMouseButton); });
    Wait(.2f);
    Do([this]{ Tap(EKeys::Q); });
    Wait(.8f);

    // Stored gas is still given after the cassette is spent, to the last litre, and then the press is refused.
    Do([this,Tank]{ Tank(100); GivenWas=D->Pod.Given; });
    Open();
    Pick(2);
    Pick(3);
    Do([this]{ Check(D->Pod.bAsked && D->Pod.Feed==1 && D->Pack->Feed.Rate==0,TEXT("with the cassette spent the screen shows nothing being made, and a refill is still granted from the store")); Pace(4); });
    Until(TEXT("the store is empty"),30,[this]{ return D->Pod.Feed==2; });
    Do([this]
    {
        Pace(1);
        Check(D->Pod.Stored==0 && !D->Pod.bAsked && FMath::Abs(Docked()-150)<.1f && FMath::Abs(D->Pod.Given-GivenWas-50)<.1f,FString::Printf(TEXT("it ends when the store is empty: the tank holds %.1f L, the 100 L it had and the 50 L stored"),Docked()));
        DeniedWas=D->Sound->Heard(TEXT("Item_Denied"));
    });
    Pick(3);
    Do([this,Said]{ Check(Said()==TEXT("NO STORED OXYGEN") && D->Sound->Heard(TEXT("Item_Denied"))==DeniedWas+1 && !D->Pod.bAsked && FMath::Abs(Docked()-150)<.1f,TEXT("pressed again: NO STORED OXYGEN once, and nothing begun")); Shot(TEXT("Filter-07-empty")); });
    Pick(0);
    Do([this,Said]{ Check(Said()==TEXT("NO CASSETTE IN CARGO") && D->Pod.Fitting<0 && D->Seats==0,TEXT("the socket picked with no cassette carried: NO CASSETTE IN CARGO, and nothing begun")); });
    EquipSlot();
    Close();

    // The emergency supply, whatever the cassette and the store: 40 L and 30 L are left alone, 29 L and 0 L are lifted to 30 L.
    Do([this,Tank]{ Tank(40); SparedWas=D->Pod.Spared; });
    Wait(3);
    Do([this,Tank,Rescued]{ Check(V()->Oxygen==40 && D->Pod.Spared==SparedWas && !D->Pod.bRescue && !Rescued() && D->Pod.Feed==2,TEXT("a tank at 40 L keeps exactly 40 L for three seconds: nothing is added and nothing taken")); Tank(30); });
    Wait(3);
    Do([this,Tank,Rescued]{ Check(V()->Oxygen==30 && D->Pod.Spared==SparedWas && !D->Pod.bRescue && !Rescued(),TEXT("a tank at 30 L keeps exactly 30 L, and the wrist says nothing of the emergency supply")); Tank(29); });
    Wait(.2f);
    Do([this,Rescued]{ Check(D->Pod.bRescue && Rescued() && D->Pod.Feed==3 && V()->Oxygen>29 && V()->Oxygen<30,FString::Printf(TEXT("a tank at 29 L is being lifted, %.2f L, and the wrist reads EMERGENCY SUPPLY"),V()->Oxygen)); });
    Wait(1.5f);
    Do([this,Tank,Rescued]
    {
        Check(FMath::Abs(V()->Oxygen-30)<.01f && FMath::Abs(D->Pod.Spared-SparedWas-1)<.01f && !D->Pod.bRescue && !Rescued() && D->Dials->Volume()==TEXT("030"),FString::Printf(TEXT("it stops at %.1f L with 1 L given, and the wrist's words are gone at 30"),V()->Oxygen));
        Tank(0); FabAt=D->Elapsed; SparedWas=D->Pod.Spared;
    });
    Wait(.3f);
    Do([this]{ Tap(EKeys::Q); });
    Wait(.9f);
    Do([this,Shows,Rescued]
    {
        Check(D->bWristUp && D->Pod.bRescue && Rescued() && D->Pod.Feed==3 && V()->Oxygen>0 && V()->Oxygen<30 && Shows() && D->Pod.Stored==0 && D->Pod.Filter==0,
            FString::Printf(TEXT("an empty tank, with the cassette spent and nothing stored: the emergency supply is giving, %.1f L, the wrist reads EMERGENCY SUPPLY and the wall only its own figures"),V()->Oxygen));
        Shot(TEXT("Filter-08-emergency"));
    });
    Until(TEXT("the emergency supply stops"),25,[this]{ return !D->Pod.bRescue; });
    Do([this,Rescued]
    {
        Check(FMath::Abs(V()->Oxygen-30)<.01f && FMath::Abs(D->Pod.Spared-SparedWas-30)<.05f && FMath::Abs(D->Elapsed-FabAt-15)<.8 && !Rescued(),
            FString::Printf(TEXT("it lifts the tank to %.1f L, 15%% of 200, in %.1f s with %.1f L of its own, and the wrist's words are gone"),V()->Oxygen,D->Elapsed-FabAt,D->Pod.Spared-SparedWas));
        TankWas=V()->Oxygen;
    });
    Wait(3);
    Do([this,Shows]{ Check(V()->Oxygen==TankWas && Shows() && D->Dials->Volume()==TEXT("030") && D->Pod.Feed==2,FString::Printf(TEXT("three seconds on it still holds %.1f L, and the wrist reads 30"),V()->Oxygen)); Tap(EKeys::Q); });
    Wait(.8f);
    Do([this]{ Put(FVector(-96,0,P02::StandHalf+2),0,-40); });

    // No litre under water, and the supply lifts the tank again on the return.
    Dive();
    Do([this,Tank]{ Tank(10); TankWas=10; SparedWas=D->Pod.Spared; });
    Wait(3);
    Do([this,Rescued]{ Check(D->Place==EReturnPlace::Water && V()->Oxygen<TankWas && D->Pod.Feed==0 && D->Pod.Spared==SparedWas && !Rescued(),FString::Printf(TEXT("under water with 10 L nothing is given and the wrist says nothing of it: %.1f L after three seconds"),V()->Oxygen)); });
    Home();
    Until(TEXT("the emergency supply stops again"),25,[this]{ return D->Place==EReturnPlace::Cabin && D->Pod.Feed==2; });
    Do([this]{ Check(FMath::Abs(V()->Oxygen-30)<.01f && D->Pod.Spared>SparedWas+15,FString::Printf(TEXT("back in the cabin it lifts the tank to %.1f L again, and no further"),V()->Oxygen)); D->Pod.Stored=120; });   // test setup: 120 L stored

    // Install from the menu or drag to the socket. Cancel by picking the socket or closing the screen.
    // Only a completed fitting takes the cassette. The store keeps its litres.
    Cassette();
    Do([this,Thought]{ Check(D->Stores.Has(EMade::Cassette)==1 && Thought().Contains(TEXT("FIT THIS UNDER")),FString::Printf(TEXT("test setup: one cassette carried, and the log: %s"),*Thought())); Put(Spot(EPodPart::Filter),0,0); });
    Open();
    Do([this]{ CueWas[0]=D->Sound->Heard(TEXT("Filter_Seat")); });
    Pick(11);
    Do([this]{
        Check(D->Pod.Fitting<0 && D->Seats==0 && D->Pod.Fits==0 && D->Stores.Has(EMade::Cassette)==1,
            TEXT("plain click leaves the cassette in cargo without starting installation"));
    });
    Click(EKeys::RightMouseButton);
    Do([this]{
        const auto& Pack=*D->Pack;
        Check(Pack.Menu>=0 && Pack.Acts.Num()>=2 && FString(UReturnPack::Act(Pack.Acts[0]))==TEXT("Install") && Pack.Acts.Last()==UReturnPack::Inspect && D->Seats==0,
            TEXT("right-click offers Install first and Inspect last without starting installation"));
        Shot(TEXT("Filter-09-install-menu"));
    });
    Wait(.3f);
    Do([this]{ D->Pack->Cursor+=FVector2D(60,23); });
    Wait(.1f);
    Click(EKeys::LeftMouseButton);
    Wait(.5f);
    Do([this]
    {
        Check(D->Pod.Fitting>.5f && D->Seats==1 && D->Pack->Feed.Fit>.25f && D->Stores.Has(EMade::Cassette)==1 && D->Pod.Filter==0 && D->Sound->Heard(TEXT("Filter_Seat"))==CueWas[0],
            TEXT("Install starts fitting while the cassette remains in cargo and the seat sound waits for completion"));
        Shot(TEXT("Filter-09-fitting"));
    });
    Pick(0);
    Do([this]{ Check(D->Pod.Fitting<0 && D->Slips==1 && D->Pod.Fits==0 && D->Pod.Filter==0 && D->Stores.Has(EMade::Cassette)==1 && D->Sound->Heard(TEXT("Filter_Seat"))==CueWas[0],TEXT("the socket picked after a second gives it up: nothing fitted, no seat heard and the cassette still carried")); });
    Wait(2.5f);
    Do([this]{ Check(D->Pod.Fits==0 && D->Pod.Fitting<0 && D->Stores.Has(EMade::Cassette)==1,TEXT("left alone afterwards nothing is fitted: a given-up fitting needs a new pick")); });
    Pick(0);
    Do([this,Said]{ Check(Said()==TEXT("INSTALL FROM SUIT CARGO") && D->Seats==1 && D->Pod.Fitting<0 && D->Stores.Has(EMade::Cassette)==1,
        TEXT("clicking the idle socket directs the player to cargo without fitting the cassette")); });
    DragCassette();
    Wait(.6f);
    Do([this]{ Check(D->Pod.Fitting>0 && D->Seats==2 && D->Stores.Has(EMade::Cassette)==1,TEXT("dragging the cassette onto the socket starts fitting")); });
    Close();
    Do([this]{ Check(!D->Pack->bStation && D->Pod.Fitting<0 && D->Slips==2 && D->Seats==2 && D->Pod.Fits==0 && D->Stores.Has(EMade::Cassette)==1,TEXT("closing the screen during a fitting gives it up the same way")); });
    Open();
    DragCassette();
    Wait(2.2f);
    Do([this,Thought,Shows]
    {
        const FReturnPod& P=D->Pod;
        Check(P.Fits==1 && D->Seats==3 && D->Stores.Has(EMade::Cassette)==0 && D->Stores.Items.Num()==FReturnStores::Fixed && D->Sound->Heard(TEXT("Filter_Seat"))==CueWas[0]+1 && !P.bSpent,
            TEXT("two seconds after the drop one cassette is taken, the seat is heard once and nothing made or gathered is left"));
        Check(P.Filter>990 && P.Share()>=99 && !P.Low() && P.Stored>=120 && P.Stored<123 && FMath::Abs((P.Stored-120)-(1000-P.Filter))<.05f && D->Pack->Feed.Rate==2,
            FString::Printf(TEXT("the store kept its 120 L through the fitting and the fresh cassette, 1000 L, is making again: %.1f L stored, %.1f L left to make"),P.Stored,P.Filter));
        Check(FMath::Abs(V()->Oxygen-30)<.01f && !P.bAsked && P.Slot==0 && !P.bFilled && Thought().Contains(TEXT("CELLS ARE FAILING")),
            FString::Printf(TEXT("fitting by itself fills no tank, %.1f L, and the filter's advice is gone from the log: %s"),V()->Oxygen,*Thought()));
        Shot(TEXT("Filter-10-fitted"));
        // Test setup: the spare is carried, with 50 L of its own, and 400 L are stored.
        FReturnStores& S=D->Stores;
        S.Quick(S.Spare(),true);
        S.Items[S.Spare()].Litres=50;
        D->Pod.Stored=StoreWas=400; MadeWas=P.Made; GivenWas=P.Given;
    });
    Pick(2);
    Pick(3);
    Wait(1.5f);
    Do([this,Thought]
    {
        Check(D->Pod.bAsked && D->Pod.Feed==1 && Docked()>31 && D->Pod.bFilled && Thought().Contains(TEXT("TANK IS FILLING")),FString::Printf(TEXT("a refill asked for with the fresh cassette fitted: %.1f L in the tank and rising, and the log: %s"),Docked(),*Thought()));
        Pace(4);
    });

    Until(TEXT("the docked tank is half full"),40,[this]{ return Docked()>=110; });
    Do([this]{ Pace(1); });
    Close();
    Do([this]{
        DockWas=Docked(); ReserveWas=D->Pod.Stored; FabAt=D->Elapsed;
        Check(!D->Pack->Busy() && D->Pod.bAsked && D->Stores.WornTank()<0 && V()->Oxygen==0 && !D->Pod.bRescue,TEXT("close keeps the refill active, with no connected tank and no emergency supply"));
    });
    Wait(5);
    Do([this]{
        const float Seconds=D->Elapsed-FabAt, Rise=Docked()-DockWas, Draw=ReserveWas-D->Pod.Stored;
        Check(D->Pod.bAsked && D->Panels->Told[UReturnPanels::Filter]==20000000+FMath::FloorToInt32(Docked()+.001f)*10000+D->Pod.Hold(),
            TEXT("REFILLING on the wall uses docked litres and reserve with the window closed"));
        Shot(TEXT("Filter-refilling-wall"));
        Check(FMath::Abs(Rise-4*Seconds)<.3f && FMath::Abs(Draw-2*Seconds)<.3f && V()->Oxygen==0 && !D->Pod.bRescue,
            FString::Printf(TEXT("closed for %.2f s: tank gained %.2f L, reserve fell %.2f L after generation"),Seconds,Rise,Draw));
    });
    Open();
    Do([this]{ Check(D->Pack->Feed.bRuns && FMath::Abs(D->Pack->Feed.Holds-Docked())<.3f,TEXT("reopening shows live litres and STOP")); Shot(TEXT("Filter-reopen")); });
    EquipSlot();
    Do([this]{ Check(D->Panels->Told[UReturnPanels::Filter]==10000000+D->Pod.Share()*10000+D->Pod.Hold(),TEXT("removal restores cassette status and reserve on the wall")); });
    Do([this]{ TankWas=V()->Oxygen; Check(!D->Pod.bAsked && Docked()<0 && TankWas>DockWas+19,TEXT("Equip stops the active transfer and retains the gain")); });
    Close();
    Do([this]{ Tap(FKey(PC->PackKey)); });
    Wait(.5f);
    Do([this]{ Check(D->Pack->bOpen && V()->Oxygen==TankWas,TEXT("equipment shows the retrieved tank")); D->Pack->Cursor=UReturnPack::Of(D->Stores.Items[D->Stores.Spare()]).GetCenter(); });
    Wait(.1f);
    Click(EKeys::RightMouseButton);
    Click(EKeys::Escape);
    Do([this]{ Check(!D->Pack->Busy() && D->Pack->Menu<0 && V()->Oxygen==TankWas && D->Stores.Exchanges==0,TEXT("Esc closes inventory directly from the spare menu without an exchange")); });
    Click(EKeys::Tab);
    Do([this]{ D->Pack->Cursor=UReturnPack::Of(D->Stores.Items[D->Stores.Spare()]).GetCenter(); });
    Click(EKeys::RightMouseButton);
    Do([this]{ D->Pack->Cursor+=FVector2D(60,6+17); });
    Wait(.1f);
    Click(EKeys::LeftMouseButton);
    Do([this,Spare]
    {
        SpareWas=Spare();
        Check(D->Stores.Exchanges==1 && SpareWas==TankWas && V()->Oxygen==50,FString::Printf(TEXT("exchanged halfway: the tank taken off holds its %.1f L and the one connected its own %.1f L"),SpareWas,V()->Oxygen));
    });
    Wait(3);
    Do([this,Spare]
    {
        Check(Spare()==SpareWas && V()->Oxygen==50,FString::Printf(TEXT("three seconds on the tank set down holds exactly %.1f L still and the connected one exactly %.1f L"),Spare(),V()->Oxygen));
        Tap(FKey(PC->PackKey));
    });
    Wait(.5f);

    Open();
    Do([this]{ FreeWas=D->Stores.Free(EStore::Suit); LoadWas=D->Stores.Load(); });
    TankMenu(true);
    Do([this]{ Shot(TEXT("Filter-Insert")); });
    Click(EKeys::Tab);
    Do([this]{ Check(!D->Pack->Busy() && D->Pack->Menu<0 && Docked()<0,TEXT("Tab from Insert closes the entire filter and leaves cargo untouched")); });
    Open();
    ChooseTank(UReturnPack::Insert);
    Do([this]{
        FReturnStores& S=D->Stores;
        FString Why;
        Check(S.Free(EStore::Suit)==FreeWas+6 && FMath::IsNearlyEqual(S.Load(),LoadWas-5) && S.Spare()<0 && Docked()==SpareWas && S.Sound(Why),
            TEXT("docking from cargo frees six cells and 5 kg, excluding the tank from Exchange"));
        Check(S.Exchange(false)!=EDeny::None && Docked()==SpareWas && V()->Oxygen==50,TEXT("remote Exchange cannot take a docked tank"));
    });
    TankMenu(false);
    Do([this]{ Shot(TEXT("Filter-Equip-Take")); });
    Click(EKeys::Escape);
    Do([this]{ Check(!D->Pack->Busy() && D->Pack->Menu<0 && Docked()==SpareWas,TEXT("Esc from the tank menu closes the whole filter without moving the tank")); });
    Open();
    ChooseTank(UReturnPack::TakeIt);
    Do([this,Spare]{ Check(Docked()<0 && Spare()==SpareWas && D->Stores.Free(EStore::Suit)==FreeWas,TEXT("Take returns the docked tank to free cargo with its original volume")); });
    ChooseTank(UReturnPack::Insert);
    Pick(3);
    Click(EKeys::Tab);
    Do([this]{ Check(!D->Pack->Busy() && D->Pod.bAsked,TEXT("Tab leaves no window open and the refill continues")); DockWas=Docked(); });
    Wait(5);
    Open();
    Do([this]{ Check(D->Pod.bAsked && Docked()>DockWas+19 && V()->Oxygen==50,TEXT("cargo refill continues while closed without changing the worn tank")); Shot(TEXT("Filter-11-cargo-tank")); DockWas=Docked(); });
    EquipSlot();
    Do([this]{
        Check(D->Sound->Heard(TEXT("Refill_End"))==1,TEXT("empty reserve, retrieval and exchange give no false completion cue"));
        Check(!D->Pod.bAsked && Docked()==50 && V()->Oxygen>=DockWas,TEXT("Equip exchanges with the worn tank and stops transfer"));
        TankWas=V()->Oxygen;
    });
    Wait(1);
    EquipSlot();
    Do([this]{ Check(Docked()==TankWas && V()->Oxygen==50 && !D->Pod.bAsked,TEXT("reverse exchange keeps both volumes without restarting the refill")); });
    Pick(3);
    Do([this]{ Pace(4); });
    Until(TEXT("the cargo tank is full"),60,[this]{ return D->Pod.Feed==2; });
    Do([this,Whole]{
        Pace(1);
        Check(Docked()==Whole && V()->Oxygen==50 && !D->Pod.bAsked && D->Stores.FilterTank()>=0,TEXT("full cargo tank remains docked with 50 L still worn"));
        FReturnStores& S=D->Stores;
        ItemsWas=S.Items.Num();
        for (int32 Y=0;Y<FReturnStores::SuitH;Y++) for (int32 X=0;X<FReturnStores::SuitW;X++)
            if (S.At(EStore::Suit,X,Y)<0) { FReturnItem F; F.In=EStore::Suit; F.X=X; F.Y=Y; F.Ore=int32(EOre::Ice); S.Items.Add(F); }
    });
    ChooseTank(UReturnPack::TakeIt);
    Do([this,Whole]{ Check(Docked()==Whole && D->Stores.Spare()<0 && D->Stores.Free(EStore::Suit)==0,TEXT("Take with no free cargo leaves the tank docked")); });
    DragOut();
    Do([this,Whole]{
        Check(Docked()==Whole && D->Stores.Spare()<0 && D->Stores.Free(EStore::Suit)==0,TEXT("dragging to full cargo leaves the entire tank safe in the filter"));
        D->Stores.Items.SetNum(ItemsWas);
    });
    DragOut();
    Do([this,Whole,Spare]{
        FString Why;
        Check(Docked()<0 && Spare()==Whole && D->Stores.At(EStore::Suit,3,1)==D->Stores.Spare() && D->Stores.Free(EStore::Suit)==FreeWas && FMath::IsNearlyEqual(D->Stores.Load(),LoadWas) && D->Stores.Sound(Why),TEXT("drag returns one full tank to the chosen footprint, restoring mass and cells"));
    });
    Pick(2);
    Pick(3);
    Do([this]{ Check(D->Pod.Slot==1 && D->Pod.bAsked,TEXT("then the connected tank is put in and refilled")); Pace(4); });
    Until(TEXT("the connected tank is full"),60,[this]{ return D->Pod.Feed==2; });
    Do([this,Whole]
    {
        Pace(1);
        const float Moved=D->Pod.Given-GivenWas, Gained=(SpareWas-30)+(Whole-SpareWas)+(Whole-50), Due=StoreWas+(D->Pod.Made-MadeWas)-Moved;
        Check(Docked()==Whole && FMath::Abs(Moved-Gained)<.2f && FMath::Abs(D->Pod.Stored-Due)<.3f,
            FString::Printf(TEXT("both full at %.0f L: the two tanks gained %.1f L between them, the store gave %.1f L and holds %.1f L of the %.1f L due"),Docked(),Gained,Moved,D->Pod.Stored,Due));
        Shot(TEXT("Filter-12-full"));
    });
    EquipSlot();
    Close();
    Wait(.3f);
    Do([this,Shows]{ Check(Shows() && D->Dials->Volume()==TEXT("200") && !D->Pod.Low(),FString::Printf(TEXT("the wall is drawn for %d%% and %d L stored, and the wrist reads 200"),D->Pod.Share(),D->Pod.Hold())); Shot(TEXT("Filter-13-wall")); });
    Wait(.3f);

    // Leave the cargo tank at the filter while breathing from a different tank outside.
    Do([this,Tank]{ Tank(100); D->Stores.Items[D->Stores.Spare()].Litres=40; });
    Open();
    Pick(10);
    Pick(3);
    Close();
    Do([this]{ Check(D->Pod.bAsked,TEXT("leaving the screen does not stop the transfer")); Put(FVector(-96,0,P02::StandHalf+2),0,-40); });
    Dive();
    Do([this]{ TankWas=V()->Oxygen; DockWas=Docked(); });
    Wait(2);
    Do([this]{ Check(D->Place==EReturnPlace::Water && Docked()>DockWas+7 && V()->Oxygen<TankWas,TEXT("the filter fills its own tank while the worn tank drains underwater")); });
    Home();
    Do([this]{ Put(Spot(EPodPart::Filter),0,0); });
    Open();
    DragOut();
    Do([this]{ Check(!D->Pod.bAsked && Docked()<0 && V()->Oxygen>30,TEXT("dragging out stops the running refill without touching the worn tank")); });
    Close();
    Look();
    Do([this]{ Tap(EKeys::Gamepad_FaceButton_Left); });
    Wait(.5f);
    Do([this]{ Check(D->Pack->bStation,TEXT("controller: X opens the filter's screen")); });
    for (int32 i=0;i<6;i++) { Do([this]{ if (D->Pack->StationLit!=2) Tap(EKeys::Gamepad_DPad_Down); }); Wait(.3f); }
    Do([this]{ Check(D->Pack->StationLit==2,TEXT("down steps through what can be picked to the connected tank's button")); Tap(EKeys::Gamepad_FaceButton_Bottom); });
    Wait(.4f);
    Do([this]{ Check(D->Pod.Slot==1,TEXT("A puts the connected tank in the slot")); Tap(EKeys::Gamepad_DPad_Down); });
    Wait(.3f);
    Do([this]{ Check(D->Pack->StationLit==3,TEXT("down again reaches REFILL")); Shot(TEXT("Filter-14-controller")); Tap(EKeys::Gamepad_FaceButton_Bottom); });
    Wait(.4f);
    Do([this]{ Check(D->Pod.bAsked && D->Pod.Feed==1,TEXT("A starts the refill again")); Pace(4); });
    Until(TEXT("the tank is full again"),60,[this]{ return D->Pod.Feed==2; });
    Do([this]{ Pace(1); Tap(EKeys::Gamepad_DPad_Up); });
    Wait(.3f);
    Do([this]{ Tap(EKeys::Gamepad_DPad_Up); });
    Wait(.3f);
    Do([this]{ Tap(EKeys::Gamepad_FaceButton_Top); });
    Wait(.3f);
    Do([this]{ Tap(EKeys::Gamepad_FaceButton_Bottom); });
    Wait(.3f);
    Do([this]{ Tap(EKeys::Gamepad_FaceButton_Right); });
    Wait(.4f);
    Do([this,Thought,Whole]
    {
        Check(!D->Pack->bStation && !D->Pack->Busy(),TEXT("B closes the screen"));
        Check(V()->Oxygen==Whole && D->Pod.Failing() && D->Pod.Left<FReturnPod::Whole-60 && !D->Pod.bClimate && !D->Pod.Cell[0] && !D->Pod.Cell[1],FString::Printf(TEXT("full again, and filtration alone leaves the countdown running at %s, and the cells and the climate as they were"),*D->Pod.Clock()));
        Check(Thought().Contains(TEXT("TANK IS FILLING")),FString::Printf(TEXT("the log: %s"),*Thought()));
        Tap(EKeys::Q);
    });
    Wait(.8f);
    Do([this]{ Tap(EKeys::RightMouseButton); });
    Wait(.5f);
    Do([this]{ Check(D->bWristUp && D->WristPage==1 && D->Words.Contains(TEXT("TANK IS FILLING")),TEXT("and the wrist's log page says so")); Shot(TEXT("Filter-15-log")); });
    Wait(.3f);
    Do([this]{ Tap(EKeys::RightMouseButton); });
    Wait(.2f);
    Do([this]{ Tap(EKeys::Q); });
    Wait(.8f);

    // Exercise the actual inventory menu while there is room beside the spare.
    Click(EKeys::Tab);
    Do([this]{ D->Pack->Cursor=UReturnPack::Slot(EStore::Worn,0,0).GetCenter(); });
    Click(EKeys::RightMouseButton);
    Do([this]{ D->Pack->Cursor+=FVector2D(60,23); });
    Click(EKeys::LeftMouseButton);
    Do([this,Whole]{
        FReturnStores& S=D->Stores;
        const int32 Removed=S.At(EStore::Suit,0,0);
        Check(S.WornTank()<0 && Removed>=0 && S.Items[Removed].bTank && S.Items[Removed].Litres==Whole &&
            V()->Oxygen==0 && !D->Pod.bRescue,TEXT("Unequip leaves the worn slot empty and the full tank in cargo alongside the spare"));
        if (Removed>=0) D->Pack->Cursor=UReturnPack::Of(S.Items[Removed]).GetCenter();
    });
    Click(EKeys::RightMouseButton);
    Do([this]{ D->Pack->Cursor+=FVector2D(60,23); });
    Click(EKeys::LeftMouseButton);
    Do([this,Whole]{ Check(D->Stores.WornTank()>=0 && V()->Oxygen==Whole && D->Stores.At(EStore::Suit,0,0)<0,TEXT("Equip reconnects the selected tank with its own litres")); });
    Close();

    // A cassette that is not low is not thrown away for another. Without power nothing is made and nothing moved. A restart puts the worn
    // cassette and the first 100 L back.
    Cassette();
    Do([this]{ D->Pod.Filter=.55f*D->Pod.FilterWhole; Put(Spot(EPodPart::Filter),0,0); });
    Open();
    Do([this]{
        const int32 Share=D->Pack->Feed.Share;
        Check(Share==D->Pod.Share() && Share>=53 && Share<=55 && D->Pack->Feed.Fit<0,
            FString::Printf(TEXT("outside the fitting animation the screen tracks partial cassette life at %d%%"),Share));
        Shot(TEXT("Filter-16-partial-life"));
    });
    Wait(.4f);
    Do([this]{ D->Pod.Filter=D->Pod.FilterWhole; });
    Wait(.2f);
    Do([this]{ BlockWas=D->Sound->Heard(TEXT("Item_Blocked")); });
    DragCassette();
    Do([this,Said,Tank]
    {
        Check(Said()==TEXT("FITTED CASSETTE NOT LOW") && D->Sound->Heard(TEXT("Item_Blocked"))==BlockWas+1 && D->Pod.Fitting<0 && D->Pod.Fits==1 && D->Stores.Has(EMade::Cassette)==1,TEXT("with a cassette fitted that is not low the drop is refused with FITTED CASSETTE NOT LOW, and the carried one is kept"));
    });
    Close();
    Do([this,Tank]
    {
        Tank(100);
        D->Pod.Left=0;   // test setup: the clock at zero
        MadeWas=D->Pod.Made; StoreWas=D->Pod.Stored;
    });
    Wait(1);
    Do([this]{ Check(V()->Oxygen==100 && D->Pod.Made==MadeWas && D->Pod.Stored==StoreWas,TEXT("with the pod's power gone the filter makes nothing and gives nothing")); });
    Do([this,Whole]
    {
        Waking();
        const FReturnPod& P=D->Pod;
        Check(P.Share()==20 && P.Stored==100 && P.Fits==0 && P.Made==0 && P.Given==0 && P.Spared==0 && !P.bAsked && P.Slot==0 && P.Fitting<0 && V()->Oxygen==Whole && D->Stores.Items.Num()==FReturnStores::Fixed,TEXT("restart: the worn cassette is back at 20% with 100 L stored, both tanks are full and nothing made is carried"));
    });
    Wait(.3f);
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
        // baseline photographs the four views every prototype is compared by: the cabin, the hatch, the instruments and the way home.
        // step2 checks the clock, the stations, the passive cell bank, the locker and the log on the wrist. wrist is its last part alone:
        // the wrist's two pages and the visor's corner in pictures, the tank's warning words and the size of the log's letters.
        // step3 checks the pod trace, the prompts, the panels and the wrist's timing.
        // lens photographs the faceplate's curve against flat glass and checks the drawing against UReturnVisor::Bent.
        // water photographs the sea from fixed places and measures it.
        // impact times the hatch against the delivered table and presses the button again at every stage of it.
        // equip is Step 03: the stores, the equipment screen, the belt, the tanks and a loaded swim. It alone starts with the lamp in the locker.
        FString From;
        FParse::Value(FCommandLine::Get(),TEXT("ReturnFrom="),From);
        const int32 First=From==TEXT("swim")?1:From==TEXT("sway")?2:From==TEXT("return")?3:From==TEXT("survival")?4:From==TEXT("idle")?5:From==TEXT("sound")?6:From==TEXT("pacing")?7:From==TEXT("look")?8:From==TEXT("assets")?9:From==TEXT("suit")?10:From==TEXT("surface")?11:From==TEXT("readout")?12:From==TEXT("pane")?13:From==TEXT("impact")?14:From==TEXT("water")?15:From==TEXT("step3")?16:From==TEXT("step4")?17:From==TEXT("arrows")?18:From==TEXT("baseline")?19:From==TEXT("step2")?20:From==TEXT("wrist")?21:From==TEXT("clock")?22:From==TEXT("lens")?23:From==TEXT("equip")?24:From==TEXT("haul")?25:From==TEXT("fab")?26:From==TEXT("rocks")?27:From==TEXT("filter")?28:From==TEXT("vitals")?29:0;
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
        if (First==19) Script->Baseline();
        if (First==20) Script->Step2();
        if (First==21) Script->Wrist();
        if (First==22) Script->Curve();   // a measurement for choosing the flash, with no checks of its own
        if (First==23) Script->Lens();
        if (First==24) Script->Equip();
        if (First==25) Script->Haul();
        if (First==26) Script->Fab();
        if (First==27) Script->Rocks();
        if (First==28) Script->Filter();
        if (First==29) Script->Needs();
        if (First==16) Script->Step3();   // for this step's changes only, not part of the whole trial
        UE_LOG(LogTemp,Display,TEXT("P02 route begins  %d steps"),Script->Steps.Num());
    }
    Script->Tick(Dt);
}
