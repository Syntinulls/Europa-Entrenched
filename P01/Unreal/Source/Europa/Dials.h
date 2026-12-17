#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Pen.h"
#include "Dials.generated.h"

class UCanvas;
class UMaterialInstanceDynamic;
class UTextureRenderTarget2D;
class UReturnVitals;

// P01-D. GPT's approved dials for the systems that work in this build: tank oxygen and body temperature.
// Layout, type and colour follow Art/Instruments (Return-review, Wrist-TANK, Wrist-CABIN, and Thermometer-review for the temperature). Every reading comes from UReturnVitals.
// Marks are drawn sharp into a picture, then M_Phosphor adds the bleed and the raster once.
// Health, food and water keep their places empty until something in the game drives them.
UCLASS()
class UReturnDials : public UObject, public FReturnPen
{
    GENERATED_BODY()
public:
    void Begin();
    void Read(const UReturnVitals& V,float Dt,bool bCalm);              // bCalm: nothing on the glass may pulse
    void Glass(UCanvas* Screen,float Drop);                        // the corner of the visor, moved down the screen by Drop pixels
    UTextureRenderTarget2D* Face() const { return Lit; }           // the finished wrist screen

    // What the dials say, for tests.
    FString Volume() const { return FString::Printf(TEXT("%03d"),Litres); }
    FString Rate() const { return FString::Printf(TEXT("%.1f"),Draw); }
    FString Fault() const;                                         // the wrist's bottom row
    FString Air() const;                                           // the visor's tank warning
    FString Heat() const;                                          // the visor's temperature warning
    float Pulse=1;                                                 // strength of the tank warning alone
    float Share=0;                                                 // of the tank, 0 to 1
    float Lean=0;                                                  // temperature, -1 cold collapse to 1 heat collapse, beyond a half once warned
    int32 Trend=0;                                                 // 1 while the body keeps warming, -1 while it keeps cooling, 0 when steady
    int32 Speed=0;                                                 // arrows shown: 0 steady, 1 slow, 2 from a degree a minute, 3 from two
    float Shine(int32 Arrow) const;                                // brightness of one arrow now, counted from the tail. The light runs from the tail to the tip, then rests
    float Cap() const;                                             // where the column ends, in the 100 x 100 gauge: 81 at cold collapse, 45 neutral, 9 at heat collapse

private:
    friend struct FReturnRoute;
    void Wrist();
    void Gauge();                                                  // the thermometer, the same on both displays, at the pen's origin

    int32 Litres=0, Stage=0;
    float Draw=0, Since=0, Beat=0;
    float BodyWas=-1, Drift=0;                                     // degrees a second, evened out
    float Run=0;                                                   // seconds into the arrows' present round
    bool bStill=false;                                             // the player asked for a calm view: the arrows stay lit
    bool bCold=false, bHot=false;
    FString Said;
    UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Corner;         // visor marks, sharp
    UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Well;           // the dark inside of the tube, under the visor marks
    UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Plain;          // wrist marks, sharp
    UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Lit;            // wrist with bleed and raster
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Over;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Screen;
};
