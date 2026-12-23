#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Body.h"
#include "ReturnSound.h"
#include "Vitals.h"
#include "Visor.h"
#include "Dials.h"
#include "Pod.h"
#include "Stores.h"
#include "Pack.h"
#include "Haul.h"
#include "Return.generated.h"

class UBoxComponent;
class UCameraComponent;
class UExponentialHeightFogComponent;
class UInputAction;
class UInputMappingContext;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UProceduralMeshComponent;
class UReturnCues;
class UReturnPanels;
class UReturnWater;
class UTexture2D;
class USpotLightComponent;
struct FReturnRoute;

// Prototype 02, begun from the approved return swim of Prototype 01 (commit a0e929a). The default mode, also ?game=P02.
// Layout of the approved pod and Barrens (P01-A), in cm. X outbound, Y right, Z up, origin on the deck at the hatch centre.
namespace P02
{
    inline const double Deck=0;                                      // closed hatch and walking plane
    inline const double Keel=-117;                                   // underside of the trunk
    inline const double Water=-92.5;                                 // moon pool surface inside the trunk
    inline const FVector2D HatchMid(0,0), HatchHalf(50,50);          // clear opening
    inline const double Radius=30, StandHalf=90, CrouchHalf=60, SwimHalf=30;
    inline const double StandEye=168, CrouchEye=108, SwimEye=8;      // eye above the deck, and above the swim centre
    inline const FVector Top(-96,0,Deck+StandEye), Over(0,0,118), Below(0,0,-222.5); // eye path through the hatch
    inline const FVector Start(-258,0,Deck+StandHalf+2);
    // The cabin's faults and controls (Art/Cabin). Where each machine is heard from, and how far the locker's door slides down.
    inline const FVector FilterAt(101.6,31.8,129), FabricatorAt(-325,77.8,138), ClockAt(105.4,23.5,188);
    inline const double DoorDrop=76;
    inline const FVector Mineral(5400,-160,12), Call(10500,2700,-3000);
    inline const double Fov=105, HandFov=70;                         // world, and first-person body
}

UCLASS()
class AReturnMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AReturnMode();
};

UCLASS()
class AReturnHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void DrawHUD() override;
private:
    UPROPERTY() TObjectPtr<UTexture2D> Seal;      // P01-D glass: the compressed rim of the mask
    UPROPERTY() TObjectPtr<UTexture2D> Scuffs;    // and the fine scratches near it
    UPROPERTY() TArray<TObjectPtr<UTexture2D>> Exposure;   // frost, heat and failing breath, a first and a second layer of each
    UPROPERTY() TArray<TObjectPtr<class UMaterialInstanceDynamic>> Panes;   // what is on the glass, each through its band: scratches, then frost and heat
};

// Owns the Enhanced Input actions. Keyboard, mouse and controller share them, so the diver reads one set of values.
UCLASS(Config=Game)
class AReturnController : public APlayerController
{
    GENERATED_BODY()
public:
    AReturnController();
    virtual void BeginPlay() override;
    virtual bool InputKey(const FInputKeyEventArgs& Params) override;
    FVector Value(const UInputAction* Action) const;
    bool Held(const UInputAction* Action) const { return Value(Action).X>.5; }
    bool Down(const FKey& Key) const;             // a key itself, for the equipment screen, which reads its own
    void Buzz(float Strength,float Seconds);      // rumble, unless the player has switched it off (bForceFeedbackEnabled)
    int32 Buzzes=0;

    UPROPERTY() TObjectPtr<UInputAction> Move;
    UPROPERTY() TObjectPtr<UInputAction> Look;        // mouse, degrees gathered since the last frame
    UPROPERTY() TObjectPtr<UInputAction> LookStick;   // right stick, degrees for this frame
    UPROPERTY() TObjectPtr<UInputAction> Rise;
    UPROPERTY() TObjectPtr<UInputAction> Fast;
    UPROPERTY() TObjectPtr<UInputAction> Use;
    UPROPERTY() TObjectPtr<UInputAction> Lamp;
    UPROPERTY() TObjectPtr<UInputAction> Wrist;
    UPROPERTY() TObjectPtr<UInputAction> Detail;
    UPROPERTY() TObjectPtr<UInputAction> Restart;
    UPROPERTY() TObjectPtr<UInputAction> Sway;
    UPROPERTY() TObjectPtr<UInputAction> Roll;
    UPROPERTY() TObjectPtr<UInputAction> Trial;
    UPROPERTY() TObjectPtr<UInputAction> Stow;
    UPROPERTY() TObjectPtr<UInputAction> Quit;
    UPROPERTY() TObjectPtr<UInputAction> Back;        // the wrist's page before this one, while the wrist is raised
    UPROPERTY() TObjectPtr<UInputAction> Forth;       // and the one after
    UPROPERTY() TObjectPtr<UInputAction> Skip;        // test control: the clock jumps ahead
    UPROPERTY() TObjectPtr<UInputMappingContext> Map;

    UPROPERTY(Config) float MouseDegrees=.115f;   // per count
    UPROPERTY(Config) float StickDegrees=120;     // per second at full deflection
    bool bGamepad=false;                          // last device used, for prompts
    bool bScripted=false;                         // route test: ignore physical devices
    // Step 03. Both are the director's choice (desk answer of 18 December: Tab and X) and can be set under [/Script/Europa.ReturnController].
    UPROPERTY(Config) FName PackKey=TEXT("Tab");    // opens and closes the equipment screen. The controller uses View
    UPROPERTY(Config) FName BeltKey=TEXT("X");    // held for the belt's wheel. The controller holds the right stick down
    bool bEarlier=false;                          // a check of an earlier step is running: its controls and its lamp in hand are kept as they were
};

// D37 swimming. Walking uses the stock character modes.
// Override any value under [/Script/Europa.ReturnMovement] in DefaultGame.ini. Units are cm and seconds.
UCLASS(Config=Game)
class UReturnMovement : public UCharacterMovementComponent
{
    GENERATED_BODY()
public:
    UReturnMovement();
    virtual void PhysCustom(float Dt,int32 Iterations) override;

    UPROPERTY(Config) float Walk=150;
    UPROPERTY(Config) float WalkFast=260;
    UPROPERTY(Config) float Cruise=220;
    UPROPERTY(Config) float Sprint=360;
    UPROPERTY(Config) float Thrust=1.4f;          // 1/s approach to the wanted speed while stroking
    UPROPERTY(Config) float Grip=3;               // 1/s loss of sideways slip while stroking
    UPROPERTY(Config) float Drag=.9f;             // 1/s decay while coasting
    UPROPERTY(Config) float BackScale=.6f;
    UPROPERTY(Config) float StrafeScale=.75f;
    UPROPERTY(Config) float VerticalSlow=.35f;    // speed lost on a straight ascent or descent
    UPROPERTY(Config) float VerticalDemand=.5f;   // extra effort on a straight ascent or descent
    UPROPERTY(Config) float CruiseDemand=.4f;     // effort as a fraction of an accelerated level swim
    UPROPERTY(Config) float Sustainable=.5f;      // effort that can be held indefinitely
    UPROPERTY(Config) float TireTime=20;          // seconds of accelerated level swimming to full fatigue
    UPROPERTY(Config) float RecoverTime=8;
    UPROPERTY(Config) float FatigueLoss=.3f;      // speed lost at full fatigue

    FVector Wish=FVector::ZeroVector;             // world space, length up to 1
    bool bFast=false;
    float Strength=1;                             // swim strength left by the diver's condition, set each frame
    float Demand=0;                               // current effort. Oxygen use and body heat are drawn from this.
    float Fatigue=0;                              // 0 fresh, 1 spent
    // Step 03, first proposals: what is carried beyond LoadFree kg counts, in full at the suit's 14 kg. It costs speed and effort, and warmth only through that effort.
    UPROPERTY(Config) float LoadFree=4;
    UPROPERTY(Config) float LoadSlow=.3f;         // speed lost under a full load
    UPROPERTY(Config) float LoadDemand=.5f;       // effort added under a full load
    float Load=0;                                 // 0 light, 1 full, set each frame
    int32 Bumps=0;                                // blocking hits while swimming
    FBox Limits=FBox(FVector(-2500,-1100,-2300),FVector(23500,1100,300));
};

UENUM()
enum class EReturnPlace : uint8 { Cabin, Hatch, Water };

// Test restarts. Each begins a separate run so one pressure can be judged at a time.
UENUM()
enum class EReturnTrial : uint8 { Standard, LowTank, Cold, Heat };

UCLASS(Config=Game)
class AReturnDiver : public ACharacter
{
    GENERATED_BODY()
public:
    AReturnDiver(const FObjectInitializer& Init);
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;

    bool Sealed() const { return Seal>=1; }
    bool OnTank() const { return Sealed(); }      // cabin air until the helmet is fully closed
    FVector EyeAt() const;

    // D49 look sway. Degrees of lag per degree-per-second of look, limits in degrees.
    UPROPERTY(Config) float SwayGain=.022f;
    UPROPERTY(Config) float SwayYaw=4.5f;
    UPROPERTY(Config) float SwayPitch=2.2f;
    UPROPERTY(Config) float SwayReduced=.4f;      // the reduced comfort setting
    UPROPERTY(Config) float SwayClose=.3f;        // wrist checks and targets within reach
    UPROPERTY(Config) float BankGain=.03f;        // degrees of roll per degree-per-second of turn at cruise speed
    UPROPERTY(Config) float BankMax=4;
    UPROPERTY(Config) float BeamShare=.5f;        // how much of the hand sway the lamp beam follows
    UPROPERTY(Config) float BeamLimit=2;          // degrees the beam may leave the aim
    UPROPERTY(Config) bool bWristToggle=true;     // press to raise, press again to lower (director, 18 December). Off: held up
    UPROPERTY(Config) float CrossTime=1.3f;       // seconds through the hatch
    UPROPERTY(Config) float SealTime=.3f;
    UPROPERTY(Config) float UnsealTime=.45f;
    UPROPERTY(Config) float SettleTime=.27f;      // seconds on deck, the knees straight and the glass clear, before the visor lifts
    // The blow of the surface, as the speed it gives the view. A spring brings it back. The comfort setting scales all of it.
    UPROPERTY(Config) FVector BootBlow=FVector(-34,-14,45);     // the boots, a smaller first one. Pitch and roll in degrees, then field of view
    UPROPERTY(Config) FVector PlungeBlow=FVector(-95,38,150);   // the glass
    UPROPERTY(Config) FVector BurstBlow=FVector(70,-30,110);
    UPROPERTY(Config) FVector LandBlow=FVector(-40,0,0);        // a nod on the deck. The knees of the clip lower the eye itself
    UPROPERTY(Config) float BootAgain=.25f;       // seconds before the boots can be felt again, so a wavering diver does not rattle
    UPROPERTY(Config) float WristUp=26/60.f;      // seconds to bring the monitor up, and to put it away. Either can turn back at any point
    UPROPERTY(Config) float WristDown=.33f;
    UPROPERTY(Config) bool bWristEase=false;      // the clip carries its own ease and plays straight through. On for a linear one
    UPROPERTY(Config) float ExitReach=220;        // cm from the eye at which the deck control and the filter answer
    UPROPERTY(Config) float FilterReach=170;      // and the fabricator, the cells and the locker
    UPROPERTY(Config) float DoorTime=.7f;         // seconds for the locker's door
    UPROPERTY(Config) float ValveTime=1.65f;      // seconds the filter's valve takes to answer, the length of its cue. Its panel says NO FILTER meanwhile
    UPROPERTY(Config) float ClockLow=.62f;        // the least of the countdown's brightness, as seen, while it flashes from five minutes to the last second
    UPROPERTY(Config) float ClockBeat=1.5f;       // seconds from full brightness to the least and back, smoothly. It starts full at 05:00
    UPROPERTY(Config) float FaultEvery=4;         // seconds before a machine can be heard to fail again
    UPROPERTY(Config) float PanelSlack=6;         // cm the aim may miss their screens by
    UPROPERTY(Config) float Reach=125;            // cm from the eye at which the mineral can be touched
    UPROPERTY(Config) float LowTankLitres=14;     // the low tank restart, about 30 m from the hatch
    // Step 06, first values (director, 21 December; FIRST_HAUL.md for the rate and the fitting time). Litres of breathing gas.
    UPROPERTY(Config) float RefillRate=4;         // a second from the filter's store into the tank in its slot, once asked for
    UPROPERTY(Config) float CassetteLitres=1000;  // what a fresh cassette makes before it is spent: five full tanks
    UPROPERTY(Config) float CassetteStart=.2f;    // share of that left in the one the trial begins with: one full tank
    UPROPERTY(Config) float CassetteLow=.2f;      // share from which its panel calls it low. The starter is low from the first
    UPROPERTY(Config) float MakeRate=2;           // litres a second a cassette makes into the store (director, 21 December: a full tank in just over 90 s)
    UPROPERTY(Config) float StoreLitres=1000;     // what the filter's store holds
    UPROPERTY(Config) float StoreStart=100;       // and what is in it at waking
    UPROPERTY(Config) float ReserveFloor=.15f;    // share of a tank the emergency supply lifts the connected tank to in the cabin, whatever the cassette
    UPROPERTY(Config) float ReserveRate=2;        // litres a second it gives up to there
    UPROPERTY(Config) float SeatLead=.0416f;      // seconds into Filter_Seat at which the cassette snaps home. The cue starts that much early
    UPROPERTY(Config) float FitTime=2;            // seconds to fit a carried cassette, standing still
    // Light and water, fitted to the approved lamp on and lamp off frames.
    UPROPERTY(Config) float FogWet=1;             // 1 takes about 5% of the light away every metre. Clear sea under ice
    UPROPERTY(Config) float FogDry=.006f;
    UPROPERTY(Config) float MurkIn=.25f;          // seconds for the water to close in once the glass is under, hidden by the bubbles
    UPROPERTY(Config) float MurkOut=.1f;          // and to clear on the way up, behind the sheet of water
    UPROPERTY(Config) float BeamWet=150000;
    UPROPERTY(Config) float BeamDry=2000;
    UPROPERTY(Config) float BeamVeil=.08f;        // how strongly the water scatters the beam itself back
    UPROPERTY(Config) float FogTurn=.25f;         // 0 scatters alike in all directions, 1 only forward
    UPROPERTY(Config) float ShaftLong=3000;       // cm the beam can be seen to go in open water
    UPROPERTY(Config) float RoomVeil=.04f;        // the same for the cabin's lights and the pod's beacons, seen from the water
    UPROPERTY(Config) float BeamEase=750;         // cm: the lamp is turned down on anything closer, so near surfaces keep their detail
    UPROPERTY(Config) float BeamClose=.56f;       // light on things nearer than 0.6 of that, as a share of the light on things that far away
    // The scanner's own work light (director, 18 December): enough for what is within reach of the hand, and no lamp to find a way by.
    UPROPERTY(Config) float ScanWet=1800;         // against the lamp's 150000 at its full throw
    UPROPERTY(Config) float ScanDry=500;
    UPROPERTY(Config) float ScanFar=400;          // cm at which it has faded to nothing. The lamp's is 2100
    UPROPERTY(Config) float ScanFill=.2f;         // of the lamp's light scattered back onto the arms
    UPROPERTY(Config) float ScanCone=30;         // degrees from its middle to its edge
    UPROPERTY(Config) float FillWet=1000;           // beam light scattered back onto the arms, and the cabin's own share
    UPROPERTY(Config) float FillDry=120;
    UPROPERTY(Config) float FlashTime=.08f;       // seconds the recovery lamps burn at every call of the pod
    UPROPERTY(Config) float PilotPower=380;       // steady light of the recovery lamps on the trunk around them
    UPROPERTY(Config) float FlashPower=1500;
    UPROPERTY(Config) float PilotGlow=60;         // and how bright their glass looks from afar
    UPROPERTY(Config) float FlashGlow=400;
    UPROPERTY(Config) float HomePower=.35f;       // the soft spot of light each makes in the water, from 10 m on
    UPROPERTY(Config) float HomeFlash=2.5f;       // times that in a flash
    UPROPERTY(Config) float HomeFull=1200;        // cm from the eye to the middle of the two lamps: as bright as ever up to here
    UPROPERTY(Config) float HomeGone=3500;        // and nothing left of either from here on. Beyond it only the call and its trace lead home
    UPROPERTY(Config) float CarryMost=200;        // at most this much brighter to make up for the water in between
    UPROPERTY(Config) float PodFull=2400;         // cm: the cabin's light in the hatch and windows is as approved up to here, and gone at HomeGone too
    // Fine matter in the water.
    UPROPERTY(Config) FVector SiltRange=FVector(45,480,1000);   // cm: first and last distance it is seen at, and the box it repeats in
    UPROPERTY(Config) FVector2D SiltSize=FVector2D(.07f,.45f);  // cm, half across
    UPROPERTY(Config) FVector SiltDrift=FVector(1.6f,-1,-.6f);  // cm a second
    UPROPERTY(Config) float SiltGlow=4.5f;         // brightness in the middle of the beam, close to the lamp
    UPROPERTY(Config) float SiltDark=0;           // and away from it
    UPROPERTY(Config) int32 SiltCount=24000;
    UPROPERTY(Config) float BodyBack=26;          // cm the suit stands behind the approved clips, so the neck is never in view
    UPROPERTY(Config) float SpillPower=8;
    UPROPERTY(Config) float ScreenGlow=1;         // brightness of the wrist screen
    UPROPERTY(Config) float BlackoutSeconds=4;    // dark time before the trial restarts

private:
    friend class AReturnHUD;
    friend struct FReturnRoute;
    UPROPERTY() TObjectPtr<UCameraComponent> Eye;
    UPROPERTY() TObjectPtr<USceneComponent> Hands;
    UPROPERTY() TObjectPtr<USceneComponent> Arm;
    UPROPERTY() TObjectPtr<USceneComponent> BeamArm;
    UPROPERTY() TObjectPtr<UReturnVitals> Vitals;
    UPROPERTY() TObjectPtr<UReturnBody> Body;
    UPROPERTY() TObjectPtr<UReturnDials> Dials;                       // the approved instruments on the wrist and in the visor
    UPROPERTY() TObjectPtr<UReturnCues> Cues;                         // the pod trace and the prompts on the visor
    UPROPERTY() TObjectPtr<UReturnPanels> Panels;                     // the live screens in the pod
    UPROPERTY() TObjectPtr<UStaticMeshComponent> ExitFace;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> FilterFace;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> ClockFace;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> FabricatorFace;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> CellsFace;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Door;                // of the emergency locker
    UPROPERTY() TObjectPtr<UBoxComponent> DoorStop;                   // Step 03: what the body meets of it. It slides with the door
    FVector DoorHome=FVector::ZeroVector;                             // where that stands with the door shut
    UPROPERTY() TMap<FName,TObjectPtr<UStaticMeshComponent>> Stock;   // Step 03: what lies in its insert, by node. Shown while that thing is in the locker
    UPROPERTY() TObjectPtr<UReturnPack> Pack;                         // the equipment screen and the belt's wheel
    UPROPERTY() TObjectPtr<UReturnHaul> Haul;                         // Step 04: the supply route under the ice, the scanner's work and the hand's
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Scar;            // Step 04: the damage on the fabricator's casing, around its screen
    int32 Identified=0;                                                   // carried samples scanned in the equipment screen, as last heard
    float Grasp=-1;                                                   // seconds into the left hand's reach for a fragment, negative when it rests
    int32 QueuedGrasps=0;
    // Step 07: a ration from the pack. It is used up and does its good at once, and the left hand's clip only shows it.
    bool Consume(int32 Item);
    const TCHAR* FeedClip=nullptr;                                    // Eat or Drink while one plays. A package without the clips shows none
    int32 FedWas=0;                                                   // rations used up, as last heard
    float FeedAt=0;                                                   // seconds into it
    bool bFeedDue=false;                                              // its sound is still to come
    // Seconds into the clip at which the sound begins, so the bite and the sip meet the raised glove (over the view from .5 to 1 s).
    // Both sounds end before the sigh of relief at 1.6 s.
    UPROPERTY(Config) float EatSoundAt=.2f;
    UPROPERTY(Config) float DrinkSoundAt=.5f;
    // Step 05: the fabricator. Mended by hand from what is carried, it then takes one job at a time and lays what it made in its tray.
    void Fabricate(float Dt);                                         // the repair under the hand, and the job in the machine
    EDeny Make(EMade What);                                           // asks the machine for a part. Refused, nothing is spent and the reason is told
    EDeny Take();                                                     // collects what lies in the tray, if the pack can hold it
    int32 Mends=0, Breaks=0;                                          // repairs begun and broken off, for the checks
    // Step 06: the filter. It fills the connected tank in the cabin, falls back on the emergency supply, and takes a fresh cassette by hand.
    void Filtrate(float Dt);
    void Serve(int32 Ask);                                            // carries out what the filter's screen asked for, by UReturnPack::AskFit and the rest
    bool bStationWas=false;
    int32 Seats=0, Slips=0;                                           // fittings begun and broken off, for the checks
    int32 Asks=0; // refills requested
    bool TestFeed=true;                                              // tests only: off, the filter gives nothing, so a check of another matter keeps its litres
    bool bService=false;                                              // what the repair takes is shown: the damaged machine is aimed at, or being mended
    UPROPERTY() TObjectPtr<UBoxComponent> Console;
    UPROPERTY() TObjectPtr<UReturnVisor> Visor;                       // the arms' own camera, and the water on the glass
    UPROPERTY() TObjectPtr<USpotLightComponent> Beam;
    UPROPERTY() TObjectPtr<USpotLightComponent> ScanBeam;             // the scanner's work light, lit while the scanner is in the hand
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Recovery;    // at the pod's two caged lights
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Pulse;           // their glowing glass
    UPROPERTY() TObjectPtr<UPointLightComponent> Spill;               // light of the wrist screen on the cuff
    UPROPERTY() TObjectPtr<UPointLightComponent> Fill;                // soft light on the arms and equipment alone
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Leaf[2];             // port and starboard deck plates
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Stone;
    UPROPERTY() TObjectPtr<UExponentialHeightFogComponent> Fog;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Silt[2];         // around the diver, and the few grains between the eye and the arms
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Grain[2];
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Shining;  // everything else on the pod that glows, and how brightly
    TArray<FLinearColor> Shine;
    TArray<float> RoomPower;                      // of the cabin's lights, one for each of Rooms
    float PodSeen=1;
    int32 ClockShine=-1;                          // the countdown's face among Shining
    float ClockSeen=1;                            // how bright its lit marks are meant to look now, of full. Below 1 only while it flashes
    float ClockLight=1, ClockLit=1;               // the share of its light that shows that, and as last set
    static float ClockShare(float Seen);          // the share of light for a brightness on the screen
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Rooms;       // the cabin's lights
    UPROPERTY() TObjectPtr<UReturnSound> Sound;
    UPROPERTY() TObjectPtr<UReturnWater> Water;                       // of a crossing, out in the world
    UPROPERTY() TObjectPtr<UReturnMovement> Swimmer;

    UStaticMeshComponent* Set(const TCHAR* Name,bool bShown,bool bSolid,const FVector& At=FVector::ZeroVector);
    UBoxComponent* Block(const FVector& Least,const FVector& Most);
    void BuildStand();
    void Embody(float Dt);
    void ResetTrial();
    void Afloat(const FVector& At,double Yaw);
    void End();
    void Cross(double Direction);
    void Pass(float Dt);
    static double Fall(double T);                 // share of the hatch path covered after a share of its time
    FVector Path(double T) const;                 // the eye on that path, before the fading offset
    float Emerge() const;                         // seconds until the glass leaves the water at this pace, negative when it is not on its way
    void Cloud(float Dt);                         // the water itself: its density, its color and what floats in it
    void Beat(float Dt);                          // moves both hatch clips to where the diver actually is
    double Shaken() const;                        // share of every shake the comfort setting allows
    double Give() const { return bFell?Shaken():0.; }   // and of the landing: none for a diver who turned back at the edge
    void Strike(const FVector& Blow);
    void Ring(float Dt);
    void Arrive(EReturnPlace Where,const FVector& At);
    bool Targeting() const;
    bool Touching() const;
    double Facing(const FBox& Part,double Far) const;   // cm along the aim to it, negative when it is not what is aimed at
    EPodPart Station() const;
    void PromptRow() const;                       // sets the prompt's row for this frame
    FVector2D Beside(const FBox& Face) const;     // where the prompt's key and word go for a lit screen                     // the nearest of the cabin's own parts in the aim
    void Attend(uint32 Hit,float Dt);             // the clock, the stations, the locker and the wrist's pages
    double Risen() const;                         // how far the monitor is up, eased
    FBox2D Glass(const FVector2D& Screen) const;
    void Route(float Dt);
    void Tend(AReturnController* PC,float Dt);    // Step 03: the equipment screen, the belt, the tanks and what the right hand shows
    void Gather(AReturnController* PC,uint32 Hit,float Dt);   // Step 04: the scanner, the hand and what the visor says of them
    int32 Tool() const;                           // what the right hand owns: 0 nothing, 1 the lamp, 2 the scanner
    bool LockerNear() const;                      // it stands open within reach

    EReturnPlace Place=EReturnPlace::Cabin;
    FRotator Aim=FRotator::ZeroRotator;
    FVector2D LookRate=FVector2D::ZeroVector;     // filtered degrees per second
    FVector2D Sway=FVector2D::ZeroVector;         // degrees the hands trail the view
    FVector Offset=FVector::ZeroVector;           // fading difference between the eye and the hatch path
    double Passage=0, Heading=0;                  // 0 in the cabin, 1 in the water, and which way we are going
    FVector LampFrom=FVector::ZeroVector;         // where the beam starts, in eye space
    double Throw=800;                             // cm ahead at which the beam crosses the aim
    FReturnPose Gripped;                          // the right arm as it was in view when the helmet began to move
    float Steady=0;                               // and how firmly it is kept there
    bool bPanes=false;
    double Reached=3000;                          // cm the beam goes before something stops it
    float Near=1;                                 // share of full power the lamp gives at this distance
    FVector Knock=FVector::ZeroVector, KnockRate=FVector::ZeroVector;   // pitch, roll and field of view off the aim
    double Sag=0;                                 // cm the knees give on landing, taken from the clip
    float Settled=0;                              // seconds back on deck
    float DiveBeat=0, RiseBeat=0;                 // seconds into Hatch_Dive and Hatch_Return
    double Sole=0;                                // cm from a boot joint down to its sole
    float SinceBoots=9;                           // seconds since the boots last struck the water
    bool bWasUnder=false, bBoots=false;           // the glass, and the soles, below the surface
    bool bFell=false;                             // the soles have been well below the deck in this crossing
    int32 Landings=0, Blows[3]={0,0,0};           // and how often the boots, the glass and the deck were felt
    float Seal=0, Wet=0, Murk=0, Raise=0, Bank=0, EyeLift=0;
    float Time=0, Frame=0, LastReal=1/60.f, Slowest=0;   // Slowest: longest recent frame, fading over a few seconds
    uint32 Buttons=0;
    int32 Comfort=0;                              // 0 normal sway, 1 reduced, 2 off
    int32 Roll=0;                                 // 0 normal banking, 1 half, 2 off
    EReturnTrial Trial=EReturnTrial::Standard;
    EReturnCollapse Cause=EReturnCollapse::None;
    float Ended=-1;                               // seconds since a blackout, negative while awake
    float Elapsed=0;                              // seconds since this trial began
    float TripFrom=-1, TripOxygen=0, TripLow=0, TripHigh=0;   // one excursion, for the log
    int32 Blackouts=0, Resets=0, Signs=0;
    float HomeFar=0, HomeSeen=1;                  // cm to the recovery lamps, and the share of their light left at that distance
    uint64 FlashFrame=0;                          // last frame the strobe switched on or off
    bool bTarget=false, bDetail=false, bRoute=false, bWristUp=false, bFlash=false;
    float TestMurk=-1;                            // tests only: holds the water at one strength
    float TestOpen=-1;                            // tests only: holds the plates at one moment of their travel
    float TestClock=-1;                           // tests only: holds the countdown's light at one share
    TArray<FVector2f> Track;                      // travel of a leaf and how far it is sunk, cm, 60 steps a second
    float Open=0;                                 // seconds into that travel
    bool bMineral=false, bAway=false;             // mineral in reach, and the lamp put away
    FReturnPod Pod;
    FReturnStores Stores;                         // Step 03: every thing the diver can carry or leave, each in one place
    FPackScene Scene;                             // what the equipment screen was told this frame
    bool bEarlier=false;                          // a check of an earlier step: the lamp is in the hand from the start and the old test controls work
    int32 Shown=0;                                // what the right hand is seen to hold. It follows Tool() at the moment its clip hides the change
    const TCHAR* HandClip=nullptr;                // Tool_Take, Tool_Swap or Tool_Stow while one plays
    float HandAt=0;                               // seconds into it
    int32 HandNext=0;                             // what it ends with
    bool bBenchWas=false;                         // Step 05: the fabricator's screen as it was, for the log
    bool bLampOn=true, bPackKey=false;            // the lamp's own switch, and the screen's key as it was
    FBox Parts[5];                                // what the aim must meet, by EPodPart
    EPodPart Aimed=EPodPart::None, Answered=EPodPart::None;   // the station in the aim, and the one that has told its fault while it is looked at
    double AnswerEnds=0;                          // Elapsed at which the filter's answer is over. The fabricator answers for as long as it is looked at
    float Failed[5]={0,0,0,0,0};                  // Elapsed at which each machine was last heard to fail, plus the wait. By EPodPart
    bool bReading=false, bOpen=false;             // the log is before the diver, on the raised wrist. And the locker
    int32 WristPage=0;                            // the wrist's page: 0 vitals, 1 the log
    float Slid=0;                                 // the door, 0 shut to 1 down
    bool bFreeHand=false;                         // Step 03: the fins and the hatch are shown by the free-hand clips
    FString Headline, Words;                      // the log's page, as it was when it was last turned to or raised
    const TCHAR* Relay=nullptr;                   // the warning of a threshold of the clock that has passed in the cabin and waits to be heard
    float Inspect=-1, Draw=0;                     // seconds into an inspection, and into a hand change
    int32 Inspected=0;
    float Stride=0, Going=0, Kick=0, Power=0, Quick=0, Afar=0, Through=0, Way=0, Follow=0;   // blends between the diver's clips
    int32 Strokes=0;                              // propulsive fin strokes so far
    FVector TestBeam=FVector::ZeroVector;         // tests only: a fixed point for the lamp, to repeat a reference picture
    TSharedPtr<FReturnRoute> Script;
};
