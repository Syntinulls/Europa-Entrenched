#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Pen.h"
#include "Panels.generated.h"

class UCanvas;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;
class UTextureRenderTarget2D;

// UX-08. The two live displays in the pod: LOWER HATCH on the deck and TANK FILTER on the bulkhead.
// Layout follows Art/P01-Final/Pod (Exit, Filter). They show status only. What can be done stands at the aim (Cues.h).
// Nothing here repairs or refills anything.
UCLASS()
class UReturnPanels : public UObject
{
    GENERATED_BODY()
public:
    void Begin(UStaticMeshComponent* Exit,UStaticMeshComponent* Filter);
    void Show(bool bInspected);                                    // every tick. Draws only when something changed

private:
    void Fit(int32 Face,UStaticMeshComponent* To,const TCHAR* Slot);
    void Draw(int32 Face,TFunctionRef<void(UCanvas*)> Marks);
    void Exit(UCanvas* To);
    void Filter(UCanvas* To,bool bInspected);

    // Face 0 is the hatch, face 1 the filter.
    UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Plain[2];
    UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Lit[2];
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Screen[2];
    int32 Told=-1;                                                 // whether the filter shows its answer now. -1 before the first drawing
    FReturnPen Nib;
};
