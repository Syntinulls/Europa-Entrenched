#pragma once
#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "Body.generated.h"

class UMaterialInstanceDynamic;

// One joint in eye space (X ahead, Y right, Z up, cm): where it is, how it is turned and how it is stretched first.
struct FReturnJoint
{
    FVector3f At;
    FQuat4f Turn;
    float Stretch[9];
};
using FReturnPose=TArray<FReturnJoint>;

// A rigid piece of the suit. The approved poses stretch and shear some segments to keep the joints closed.
// No component transform reaches the graphics card with its shear, so M_Suit applies the stretch to the vertices.
UCLASS()
class UReturnPart : public UStaticMeshComponent
{
    GENERATED_BODY()
public:
    FMatrix Stretch=FMatrix::Identity;
    void Pull(const FMatrix& By);
    FMatrix Placed() const { return Stretch*GetComponentTransform().ToMatrixWithScale(); }   // from the part to the world, as drawn
    virtual FBoxSphereBounds CalcBounds(const FTransform& LocalToWorld) const override { return Super::CalcBounds(LocalToWorld).ExpandBy(30); }
};

// P01-B/C. GPT's diver: its parts, its clips, and nothing about when to play them. Origin at the eye.
// Both come from Unreal/art.py. Every vertex follows one joint, so a pose is one matrix per part.
// The arms exist twice. The wearer sees the view arms, drawn over the world by the visor camera (Visor.h). Any other camera
// or player sees the suit's own, joined at the shoulders, with the helmet. The engine picks per viewer, so there is no mode to set.
UCLASS()
class UReturnBody : public USceneComponent
{
    GENERATED_BODY()
public:
    void Build();
    float Length(const TCHAR* Clip) const;
    FReturnPose Sample(const TCHAR* Clip,float Seconds,bool bLoop=false) const;
    static void Blend(FReturnPose& Into,const FReturnPose& From,float Weight,uint32 Joints=~0u);
    static void Move(FReturnPose& Pose,uint32 Joints,const FQuat& About,const FVector& Shift=FVector::ZeroVector);   // turns joints around the eye
    void Show(const FReturnPose& Suit,const FReturnPose& View);     // the whole suit as others see it, and the wearer's view of the arms
    void Empty(bool bEmpty) { Hold(bEmpty?0:1); }  // the open right glove in place of the lamp
    void Hold(int32 Tool);                         // Step 03: what the right hand shows. 0 the open glove, 1 the lamp, 2 the scanner. Never two
    bool Glass(FVector (&Corners)[4]) const;       // the wrist screen in world space, from its top left around
    FVector Where(const TCHAR* Joint,bool bSuit=false) const;       // world place of a joint: of an arm in view, or of the suit's own
    FVector Handle() const;                        // Step 04: the middle of the right hand as drawn in view, which closes on the tool's handle
    FVector Socket(const FReturnPose& Pose) const; // the neck socket of the torso as the helmet sees it: fixed while the two stay joined
    FVector Socket() const { return Socket(Shown); }
    double Ankle(const FReturnPose& Pose) const;   // height of the lower boot joint, cm from the eye
    void Crown(FReturnPose& Pose,float Shut) const; // seats the helmet on the torso and slides the visor by itself, 0 open to 1 closed
    FVector Shoulder(const FReturnPose& Pose,bool bRight) const;    // where an upper arm begins, as the torso sees it: the same in every clip
    FVector Shoulder(bool bRight) const;           // the same of the suit's own arm, as drawn
    void Join(FReturnPose& Pose,double Swing) const;                // seats both arms at the shoulders, the right one swung down by some degrees
    bool Necked(const FTransform& Eye,double Wide,double High) const;   // any of that top edge inside a view with these half-tangents
    double Ajar() const;                           // degrees the visor stands open in what is drawn
    double Loosest(FString& Clip) const;           // the most the helmet slides on its socket in any frame of any clip
    TArray<UPrimitiveComponent*> Worn() const;     // the arms and what they hold, seen only by the visor camera
    TArray<UPrimitiveComponent*> Unworn() const { return TArray<UPrimitiveComponent*>(Unseen); }   // what only others see: the same arms in the same order, then the helmet
    int32 Clips() const { return Book.Num(); }
    int32 Parts() const { return Pieces.Num(); }

    uint32 Right=0, Left=0;                        // joints of each arm
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Status;   // amber strip above the wrist screen
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Monitor;  // the wrist screen itself
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Lens;     // glowing part of the lamp

private:
    struct FPage { int32 Frames=0; TArray<FReturnJoint> Joints; };
    TMap<FString,FPage> Book;
    TArray<FString> Names;
    FVector Screen[4];
    FReturnPose Shown;
    TArray<int32> Bound;                           // joint of each piece
    UPROPERTY() TArray<TObjectPtr<UReturnPart>> Pieces;
    UPROPERTY() TArray<TObjectPtr<UReturnPart>> Twins;         // the suit's own copy of each arm piece, none for the others
    UPROPERTY() TArray<TObjectPtr<UReturnPart>> Unseen;        // hidden from the wearer alone: those copies, the helmet, its visor and their seat
    UPROPERTY() TObjectPtr<UReturnPart> Lamp;
    UPROPERTY() TObjectPtr<UReturnPart> Grip;
    UPROPERTY() TObjectPtr<UReturnPart> Open;
    UPROPERTY() TObjectPtr<UReturnPart> Dial;
    UPROPERTY() TObjectPtr<UReturnPart> Scan;                  // the scanner in the lamp's grip
};

namespace Art
{
    UStaticMesh* Mesh(const TCHAR* Name);                                                  // from /Game/P02/Art
    UMaterialInstanceDynamic* Paint(UStaticMeshComponent* Shape,const TCHAR* Slot);        // a live copy of one material
}
