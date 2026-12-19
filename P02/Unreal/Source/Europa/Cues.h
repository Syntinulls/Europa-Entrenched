#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Pen.h"
#include "Templates/Function.h"
#include "Cues.generated.h"

class UCanvas;
class UMaterialInstanceDynamic;
class UTextureRenderTarget2D;
class UTexture2D;

enum class EReturnOffer : uint8 { None, Inspect, Enter, Exit, Open, Close, Gather, Interact };

// What the glass says about the world outside: where the pod calls from (WORLD-04, D48) and what can be done with the thing aimed at (D46).
// Drawn on the visor itself, so water never softens them, and they leave with it. In the pod, with the helmet open, the prompt alone
// stands at the aim: the director wants the key with the reticle everywhere and the screens of the pod for status only.
// Layout from Art/Instruments: Trace-Ahead (its pulse is whole, Trace-Peak's is not), Interaction/Focus and the interaction study.
UCLASS(Config=Game)
class UReturnCues : public UObject, public FReturnPen
{
    GENERATED_BODY()
public:
    void Begin();
    void Read(float Bearing,float SincePulse,EReturnOffer Offered,bool bPad);   // Bearing: degrees to the right of the view, -180 to 180
    void Glass(UCanvas* Screen,float Drop,const class UReturnVisor* Lens);   // Lens: the glass that carries the trace, if it is down. The prompt is at the aim and stays flat

    UPROPERTY(Config) float TraceFade=2.2f;                        // seconds from the peak of a pulse to the quiet scale

    float Peak=0;                                                  // 1 at the onset of a pulse, 0 on the quiet scale
    float Middle=160;                                              // of the pulse on the 320 wide scale
    EReturnOffer Offer=EReturnOffer::None;                         // the words at the aim right now
    bool bPadShown=false;
    FVector2D Row=FVector2D(0,OfferRow+13);                        // set before Read: the middle of the key and its word, from the aim. Elsewhere than under it only for a lit screen
    bool bLit=false;                                               // set before Read: the aim rests on a lit screen of the pod, whose own words run behind the prompt

    // Step 04, set every frame by the diver. Nothing of it is in the visor's lettering: the equipment screen draws it in its own clean
    // style (director, 18 December: what the game tells the player is no instrument). Only the key and its verb stay here, at the aim.
    int32 Readout=0;                                               // of the scanner, by EHaulSay: 0 nothing, 1 hold, 2 scanning, 3 complete, 4 known
    float Filled=0;                                                // of the sweep, 0 to 1
    FString Sample;                                                // the name of what was scanned
    UPROPERTY() TObjectPtr<UTexture2D> SampleIcon;
    bool bStrip=false, bFlip=false;                                // the controls along the bottom are shown, and the wrist's pages have the buttons
    FString KeyScan;                                               // as bound on the device in use
    static constexpr float StripHigh=58;                           // of 720 lines at the bottom, which the visor's instruments stand clear of

    static constexpr float TraceTop=4.8f, TraceWide=320, TraceHigh=48;   // of the 1280 x 720 reference frame, centred at 4%
    static constexpr float OfferWide=200, OfferHigh=92, OfferAim=22, OfferRow=32, OfferSplit=44;     // the aim's place in the second picture, and how far below it the words begin

private:
    void Trace();
    void Prompt();
    void Into(UTextureRenderTarget2D* Sheet,const FLinearColor& Ground,TFunctionRef<void(UCanvas*)> Draw);

    float Fine=0, DrawnPeak=-1, DrawnMiddle=-1;
    bool bLitShown=false;
    UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Marks[2];       // trace, prompt
    UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Shade[2];       // the dark edge that keeps them readable over lit stone and frost
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Over[2];
};
