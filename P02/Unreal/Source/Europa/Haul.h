#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Stores.h"
#include "Haul.generated.h"

class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
class UStaticMeshComponent;

// One sample under the ice: an ore in the divot of its bed of rock, or loose ice on the ice itself. Taken, the divot stays behind, empty, for the rest of the trial.
struct FHaulPiece
{
    EOre Kind=EOre::Copper;
    int32 Landmark=0;                  // the cluster it belongs to, as UReturnHaul lists them. A cluster holds one kind only. INDEX_NONE for the scattered ice
    FVector At=FVector::ZeroVector;    // its middle
    FVector Out=FVector(0,0,-1);       // the way out of the ice there, into the water
    double Radius=9;                   // cm the aim may pass from that
    bool bTaken=false;
    TWeakObjectPtr<UStaticMeshComponent> Loose;
    TWeakObjectPtr<UStaticMeshComponent> Rock;   // the bed of rock the mineral lies in, which stays with its divot empty. The ice samples have none
};

// What the visor says beside the aim about the piece looked at. One at a time, the most pressing first.
enum class EHaulSay : uint8 { None, Hold, Scanning, Complete, Known, NoRoom, TooHeavy };

// What the diver brings to it each frame.
struct FHaulSight
{
    FVector Eye=FVector::ZeroVector, Aim=FVector::ForwardVector, Up=FVector::UpVector, Emitter=FVector::ZeroVector;
    bool bFree=false;                  // awake, no screen or wheel up, the wrist down
    bool bScanner=false;               // the scanner is what the right hand shows
    bool bHold=false;                  // the scan key is down
    bool bUse=false;                   // the use key was pressed in this frame
    double Reach=125;                  // cm at which the left hand can take something, and the scanner reads it
};

// Step 04. The deposits under the ice, the ores in clusters of one kind out of the lamp's sight of each other (director, 19 December) with loose ice
// scattered between them (director, 22 December), what the scanner learns there and what
// the hand takes. The scanner is held on a piece until its sweep has covered it (director, 18 December): letting go drains what was
// done, quickly. A kind once identified is known in every piece of it, in the ice and in the pack, and is only named when looked at again.
// Taking needs no scan. A successful press moves the fragment into cargo immediately.
// Nothing here grows back, and nothing here grants a design.
UCLASS(Config=Game)
class UReturnHaul : public UObject
{
    GENERATED_BODY()
public:
    void Begin(UWorld* World);
    void Restart();                                           // a new trial: every fragment back in its pocket, nothing reserved
    void Advance(float Dt,const FHaulSight& Sight,FReturnStores& Stores);
    static FString Named(const FReturnStores& Stores,EOre Kind);   // as the visor names it: its name once known

    UPROPERTY(Config) float SightReach=300;       // cm from the eye at which a fragment in the aim counts as seen, for the log. The scanner reaches as far as the hand, FHaulSight::Reach
    UPROPERTY(Config) float ScanSmall=2;          // seconds held for a hand-sized fragment (director, 18 December)
    UPROPERTY(Config) float ScanLarge=4;          // and for a source as large as the diver. None is placed yet
    UPROPERTY(Config) float DrainTime=.5f;        // seconds for a full sweep to drain once the key or the aim is let go
    UPROPERTY(Config) float FlashTime=.7f;        // seconds the finished piece flashes
    UPROPERTY(Config) float AimSlack=6;           // cm around a fragment that still count as aiming at it
    UPROPERTY(Config) float SaidFor=3;            // seconds a finished scan stays named
    UPROPERTY(Config) float RefusedFor=2.5f;      // and a refusal
    UPROPERTY(Config) FLinearColor Tint=FLinearColor(.117f,.905f,1);   // #60F4FF, as light (Art/Expedition/README.md, Identification)
    UPROPERTY(Config) float HoloGlow=2.2f;        // the swept part of the piece
    UPROPERTY(Config) float LineGlow=9;           // the line itself where it crosses the surface
    UPROPERTY(Config) float FlashGlow=7;
    UPROPERTY(Config) float RayGlow=1.1f;        // the fan of light from the scanner to that line
    // The beds of Deposits 10 (director, 19 December, 19:55): one of three beds of rock under each ore, at the size it was modelled,
    // with the mineral in the divot at its middle. Art/Deposits/README.md gives the measures. The loose ice has no bed.
    UPROPERTY(Config) float BedReach=110;         // cm from the bed's middle at which the lie of the ice is measured, and at half of that
    UPROPERTY(Config) float BedClear=20;          // cm the ice near the middle may stand over the bed's origin before the bed is moved out, so the divot stays clear
    UPROPERTY(Config) float BedLift=30;           // cm it is moved out at most
    UPROPERTY(Config) float BedSeat=37.8f;        // cm from the bed's origin, along its way out, to the lowest point of the mineral: 12 mm into the divot's floor
    UPROPERTY(Config) float IceSunk=1.2f;         // cm the lowest point of a loose ice sample lies in the ice it rests on
    // The loose ice scattered between the clusters (director, 22 December).
    UPROPERTY(Config) float IceEvery=300;         // cm of the way out that hold one piece. Less is more ice
    UPROPERTY(Config) float IceWide=950;          // cm to either side it may lie. The swimmer's water ends at 1100
    UPROPERTY(Config) float IceApart=400;         // cm at least from any other loose ice
    UPROPERTY(Config) float IceFromOre=500;       // cm at least from the middle of an ore cluster, whose rocks reach about 350

    TArray<FHaulPiece> Pieces;
    int32 Clusters=0;                             // how many clusters they stand in
    int32 Aimed=-1;                               // the piece in the aim within the hand's reach, which is the scanner's too
    bool bNear=false;                             // there is one
    int32 Scanning=-1;                            // the piece the sweep is on, also while it drains
    float Progress=0;                             // of that sweep, 0 to 1
    EHaulSay Say=EHaulSay::None;
    EOre SaidOf=EOre::Copper;
    bool bSeen=false;                             // a fragment has been in the aim at all in this trial
    bool bSaw[int32(EOre::Kinds)]={false,false,false,false};   // and of which kinds (Step 05: the log speaks of the dark band only once seen)
    // For the diver's sounds and the hand, true in the frame it happens. And counts for the checks.
    bool bTook=false, bDone=false, bDenied=false, bNoticed=false;
    bool bActive=false;                           // the sweep is filling in this frame: the scanner hums
    int32 Scans=0, Notices=0, Taken=0, Refused=0;
    int32 Left(EOre Kind) const;                  // still in the ice

private:
    enum { Plain, Sighted, Solid };               // seen and nothing else, met by the aim as well, or unseen and in a swimmer's way
    UStaticMeshComponent* Put(UWorld* World,const TCHAR* Mesh,const FTransform& At,int32 How);
    TWeakObjectPtr<UWorld> Sea;
    bool Ceiling(UWorld* World,double X,double Y,FVector& At,FVector& Out) const;   // the underside of the ice over a place, and the way out of it
    void Shine(int32 Piece,float Strength);       // the whole piece lights up and fades
    static void Stop(UStaticMeshComponent* Shape,bool bOn);   // whether a sample or a bed is in a swimmer's way
    void Light(int32 Piece);                      // moves the overlay to a piece, or takes it away with -1

    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Glow;    // M_Scan, laid over the piece being swept or flashed
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Ray;     // M_Ray
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Fan;
    int32 Lit=-1, Noticed=-1;
    float Flash=0, FlashFrom=1, Sweep=0, SayLeft=0;
};
