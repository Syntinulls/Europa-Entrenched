#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Stores.h"
#include "Haul.generated.h"

class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
class UStaticMeshComponent;

// One fragment frozen into the underside of the ice, in its pocket. Taken, the pocket stays behind, empty, for the rest of the trial.
struct FHaulPiece
{
    EOre Kind=EOre::Copper;
    int32 Landmark=0;                  // 0 the practice seam, 1 the split ridge, 2 the black band, 3 the spur
    FVector At=FVector::ZeroVector;    // its middle
    double Radius=9;                   // cm the aim may pass from that
    bool bTaken=false;
    TWeakObjectPtr<UStaticMeshComponent> Loose, Bed;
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

// Step 04. The authored supply route under the ice (FIRST_HAUL.md, Authored supply route; Art/Expedition), what the scanner learns there and what
// the hand takes. The scanner is held on a piece until its sweep has covered it (director, 18 December): letting go drains what was
// done, quickly. A kind once identified is known in every piece of it, in the ice and in the pack, and is only named when looked at again.
// Taking needs no scan. A place in the pack is reserved before the hand moves, and a reach broken off leaves the fragment in the ice.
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
    UPROPERTY(Config) float GatherTime=.4f;       // seconds from the press to the fragment in the hand
    UPROPERTY(Config) float AimSlack=6;           // cm around a fragment that still count as aiming at it
    UPROPERTY(Config) float SaidFor=3;            // seconds a finished scan stays named
    UPROPERTY(Config) float RefusedFor=2.5f;      // and a refusal
    UPROPERTY(Config) FLinearColor Tint=FLinearColor(.117f,.905f,1);   // #60F4FF, as light (Art/Expedition/README.md, Identification)
    UPROPERTY(Config) float HoloGlow=2.2f;        // the swept part of the piece
    UPROPERTY(Config) float LineGlow=9;           // the line itself where it crosses the surface
    UPROPERTY(Config) float FlashGlow=7;
    UPROPERTY(Config) float RayGlow=1.1f;        // the fan of light from the scanner to that line

    TArray<FHaulPiece> Pieces;
    int32 Aimed=-1;                               // the piece in the aim within the hand's reach, which is the scanner's too
    bool bNear=false;                             // there is one
    int32 Scanning=-1;                            // the piece the sweep is on, also while it drains
    float Progress=0;                             // of that sweep, 0 to 1
    int32 Reaching=-1;                            // the piece the hand is on its way to
    float ReachAt=0;
    EHaulSay Say=EHaulSay::None;
    EOre SaidOf=EOre::Copper;
    bool bSeen=false;                             // a fragment has been in the aim at all in this trial
    // For the diver's sounds and the hand, true in the frame it happens. And counts for the checks.
    bool bBegan=false, bTook=false, bDone=false, bDenied=false, bNoticed=false;
    bool bActive=false;                           // the sweep is filling in this frame: the scanner hums
    int32 Scans=0, Notices=0, Taken=0, Refused=0, Broken=0;
    int32 Left(EOre Kind) const;                  // still in the ice

private:
    enum { Plain, Sighted, Solid };               // seen and nothing else, met by the aim as well, or unseen and in a swimmer's way
    UStaticMeshComponent* Put(UWorld* World,const TCHAR* Mesh,const FTransform& At,int32 How);
    TWeakObjectPtr<UWorld> Sea;
    bool Ceiling(UWorld* World,double X,double Y,FVector& At,FVector& Out) const;   // the underside of the ice over a place, and the way out of it
    void Shine(int32 Piece,float Strength);       // the whole piece lights up and fades
    void Light(int32 Piece);                      // moves the overlay to a piece, or takes it away with -1

    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Glow;    // M_Scan, laid over the piece being swept or flashed
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Ray;     // M_Ray
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Fan;
    int32 Lit=-1, Noticed=-1, Reserved=-1;
    float Flash=0, FlashFrom=1, Sweep=0, SayLeft=0;
};
