#pragma once
#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "Sea.generated.h"

class UAudioComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;

// A procedural mesh whose collision is cooked once, under a cache key of its own.
// UE 5.9 derives a body setup's key from its simple-collision content alone, so every procedural mesh that
// collides through its triangles shares one key. Editor-hosted runs then hand each large mesh whichever
// triangle mesh was cooked first. Naming the mesh by its own collision triangles gives each shape its own entry.
UCLASS()
class USeaMesh : public UProceduralMeshComponent
{
    GENERATED_BODY()
public:
    virtual void GetMeshId(FString& OutMeshId) override;
    void Solidify();   // one collision cook for every section that Sea::Load or Sea::Box marked as solid
};

// Loaders for the Blender streams in Content/Dive. First Sound keeps its own copies in Dive.cpp
// so the reference trial stays frozen while Prototype 01 changes.
namespace Sea
{
    // Rows of palette.txt, in forge.py order.
    enum EPaint {Ink,Titanium,Ceramic,Rescue,Rubber,Amber,Strip,Ice,Frost,Basalt,Polyp,Lure,Bell,Wing,Vein,Snow};

    TArray<TObjectPtr<UMaterialInstanceDynamic>> Palette(UObject* Outer);

    // Appends a .sea triangle stream. Cut is in component space, cm. Geometry inside it is clipped away,
    // which opens the underside hatch without editing the shared pod export.
    // Solid sections only collide after USeaMesh::Solidify.
    void Load(UProceduralMeshComponent* Mesh,const FString& Name,const TArray<TObjectPtr<UMaterialInstanceDynamic>>& Paint,bool bCollision,const FBox* Cut=nullptr);

    // Appends one box section. Used only for technical stand-ins.
    void Box(UProceduralMeshComponent* Mesh,const FVector& Center,const FVector& Half,UMaterialInterface* Paint,bool bCollision=false,const FRotator& Turn=FRotator::ZeroRotator);

    UAudioComponent* Play(AActor* Owner,const FString& Name,bool bLoop,const FVector& Position=FVector::ZeroVector);
}
