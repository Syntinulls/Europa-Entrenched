#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Pen.h"
#include "Pod.h"
#include "Panels.generated.h"

class UCanvas;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;
class UTexture2D;
class UTextureRenderTarget2D;

// UX-08. The live displays in the pod, in the layouts the director selected (Art/Cabin/TerminalStudies: countdown B, filter A, fabricator C,
// power bank C, deck hatch D). Fixed plates and layers come from its Delivery and from Art/Cabin/Revision3/Displays, live readings are set in
// Panel Meter at the places of their Fields.csv.
// They report facts and nothing else. What can be done stands at the aim (Cues.h), and what it means is in the log, on the wrist (Dials.h).
UCLASS()
class UReturnPanels : public UObject
{
    GENERATED_BODY()
public:
    enum EFace { Hatch, Filter, Clock, Fabricator, Cells, Faces };
    void Begin(UStaticMeshComponent* const (&Glass)[Faces],bool bStep04);   // bStep04: the plates of Art/Expedition/Displays and their states
    void Show(const FReturnPod& Pod,EPodPart Answered);            // every tick. Draws only what changed. Answered: the station answering now
    // Reserve is always visible. The second reading is either cassette condition or docked litres.
    static int32 Key(const FReturnPod& Pod)
    {
        const int32 State=Pod.bAsked ? 20000000+FMath::Clamp(Pod.DockLitres,0,9999)*10000 : 10000000+Pod.Share()*10000;
        return State+FMath::Min(Pod.Hold(),9999);
    }
    int32 Told[Faces]={-1,-1,-1,-1,-1};                           // what each shows now. -1 before the first drawing
    int32 Drawn[Faces]={0,0,0,0,0};                                // times each was drawn, for tests

private:
    void Fit(int32 Face,UStaticMeshComponent* To,const TCHAR* Slot);
    void Draw(int32 Face,int32 State,TFunctionRef<void(UCanvas*)> Marks);

    UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Plain[5];
    UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Lit[5];
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Screen[5];
    UPROPERTY() TObjectPtr<UTexture2D> Deck;
    UPROPERTY() TObjectPtr<UTexture2D> Filtering[2];               // OFFLINE, and NO FILTER while the valve answers
    UPROPERTY() TObjectPtr<UTexture2D> Header[3];                  // SHUTDOWN, CUT PEND from fifteen minutes, PWR CUT from five
    UPROPERTY() TObjectPtr<UTexture2D> Service;
    UPROPERTY() TObjectPtr<UTexture2D> Bank;                       // both cells failed and the climate off. One face: it is not asked in Step 02
    // Step 04 (Art/Expedition/Displays): every state has a whole plate of its own, with its fixed words. The game sets the live readings alone.
    bool bPlates=false;
    UPROPERTY() TObjectPtr<UTexture2D> Hours[5];                   // Clock, Reserve, Trip, Zero, Stable
    UPROPERTY() TObjectPtr<UTexture2D> Seats[3];                   // Filter, Filter-Inspect, Filter-Online
    UPROPERTY() TObjectPtr<UTexture2D> Works[2];                   // Fabricator, Fabricator-Online
    UPROPERTY() TObjectPtr<UTexture2D> Sockets[4];                 // Cells, Cells-A, Cells-B, Cells-Stable
    FReturnPen Nib;
};
