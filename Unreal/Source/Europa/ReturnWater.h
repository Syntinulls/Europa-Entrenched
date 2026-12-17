#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ReturnWater.generated.h"

class UDecalComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UTexture2D;
struct FReturnHeard;

// P01-C. The water of a crossing out in the world: bubbles, the ring in the trunk and the wet deck. The glass belongs to the visor.
// Going down: the ring and the bubbles, from the moment the boots go under. Coming up: the wet deck, from the moment the glass is out.
UCLASS(Config=Game)
class UReturnWater : public UActorComponent
{
    GENERATED_BODY()
public:
    void Begin();
    void Restart();                                        // a new trial: nothing carries over
    void Advance(float Dt,const FReturnHeard& Now);
    int32 Bubbles() const { return Live.Num(); }
    int32 Ring() const { return Circle<0 ? -1 : FMath::Min(FMath::FloorToInt(Circle/RingTime*RingFrames),RingFrames-1); }   // picture on show, or -1
    float Wet() const { return Soak; }                     // 0 to 1

    UPROPERTY(Config) float Clusters=70;                   // a second at the height of the plume
    UPROPERTY(Config) float Singles=170;
    UPROPERTY(Config) float PlumePeak=.37f;                // seconds after the boots: the pocket of air closes
    UPROPERTY(Config) float PlumeLast=.64f;                // nothing new after this
    UPROPERTY(Config) float PlumeGone=.95f;                // and nothing left after this
    UPROPERTY(Config) float PlumeBright=.5f;               // how strongly the bubbles answer the lamp and the cabin
    UPROPERTY(Config) float PlumeFill=.4f;                 // and what they show without either
    UPROPERTY(Config) float RingTime=.29f;
    UPROPERTY(Config) float CutTime=.12f;                  // seconds an interrupted effect takes to leave
    UPROPERTY(Config) float SoakTime=.6f;                  // the pour lands on the deck
    UPROPERTY(Config) float DryFrom=2;                     // seconds after the surface
    UPROPERTY(Config) float DryBy=5.5f;

private:
    static constexpr int32 RingFrames=16, Kinds=7, Most=40;   // three clusters, then four single bubbles
    struct FBubble { FVector At, Rise; float Age=0, Life=0, Size=0, Phase=0, Top=0; int32 Kind=0; };   // Top: where it ends, the surface or the hull
    void Cut();
    void Emit(float Dt,const FReturnHeard& Now);
    void Draw(const FReturnHeard& Now);
    UInstancedStaticMeshComponent* Cards(const FString& Color,const FString& Bump,float Grid,int32 Count);

    TArray<FBubble> Live;
    FRandomStream Chance;
    float Since=-1;                                        // seconds since the boots went under, negative when no plume is being made
    float Circle=-1, Fade=1;                               // the ring's clock, and what is left of it once interrupted
    float Out=-1, Soak=0;                                  // seconds since the glass came up, and how wet the deck is
    float Owed[2]={0,0};
    bool bCut=false, bRush=false;                          // the ring was interrupted, the deck dries early
    bool bFresh=true, bBoots=false, bUnder=false;

    UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Sets;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Surface;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> SurfaceLook;
    UPROPERTY() TArray<TObjectPtr<UTexture2D>> Rings;
    UPROPERTY() TObjectPtr<UDecalComponent> Deck;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> DeckLook;
};
