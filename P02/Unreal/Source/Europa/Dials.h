#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Pen.h"
#include "Dials.generated.h"

class UCanvas;
class UMaterialInstanceDynamic;
class UTexture2D;
class UTextureRenderTarget2D;
class UReturnVitals;
class UReturnVisor;

// GPT's approved instruments for the systems that work in this build: tank oxygen and body temperature, on the visor and on the wrist.
// Layout, lettering and strengths follow Art/Cabin/TerminalStudies (Instruments/README.md, Delivery/README.md and Fields.csv: wrist A, 960 x 576,
// and the visor's plate, 624 x 380). Every reading comes from UReturnVitals. Marks are drawn sharp into a picture, then M_Phosphor adds the bleed
// and the raster once. The wrist has pages (director, 18 December): the vitals first, then the diver's own log.
UCLASS()
class UReturnDials : public UObject, public FReturnPen
{
    GENERATED_BODY()
public:
    void Begin();
    void Read(const UReturnVitals& V,float Dt,bool bCalm);              // bCalm: nothing on the glass may pulse
    void Glass(UCanvas* Screen,float Drop,const UReturnVisor& Lens);   // the corner of the visor, seen through its lens and moved down the screen by Drop pixels
    UTextureRenderTarget2D* Face() const { return Lit; }           // the finished wrist screen

    // What the dials say, for tests.
    FString Volume() const { return FString::Printf(TEXT("%03d"),Litres); }
    FString Rate() const { return FString::Printf(TEXT("%.1f"),Draw); }
    static const int32 Leaves=2;                                   // pages of the wrist: vitals, log
    int32 Leaf=0;                                                  // the page the wrist shows
    bool bRescue=false;                                            // Step 06: the pod's emergency supply is lifting the tank. Set by the diver, said by the wrist alone
    bool bPaged=false;                                            // Step 04, set before Begin: both pages under GPT's headers, each naming the other (Art/Expedition/Displays)
    FString Heading, Lines;                                        // the log's page: its title, and its lines parted by \n
    static float Step(const FString& Words);                       // from letter to letter on the log's page, one width for all its lines
    FString Fault() const;                                         // the wrist's bottom row
    FString Air() const;                                           // the visor's tank warning
    FString Heat() const;                                          // the visor's temperature warning
    float Pulse=1;                                                 // strength of the tank warning alone
    float Share=0;                                                 // of the tank, 0 to 1
    float Lean=0;                                                  // temperature, -1 cold collapse to 1 heat collapse, beyond a half once warned
    int32 Trend=0;                                                 // 1 while the body keeps warming, -1 while it keeps cooling, 0 when steady
    int32 Speed=0;                                                 // arrows shown: 0 steady, 1 slow, 2 from a degree a minute, 3 from two
    // Step 07 (Art/Vitals/Dials, Vitals 01, approved 22 December): health, food and hydration, on the wrist beside the first two instruments and
    // on the visor as a group of their own at the right edge (director, the same day). Oxygen and temperature stay where they were. Shown with bPaged.
    int32 Reserve[3]={100,100,100};                                // 0 to 100, as told. An empty one alone reads 0
    int32 Alarm[3]={0,0,0};                                        // 0 fine, 1 low, 2 danger or empty
    static const TCHAR* Trouble(int32 Which,int32 Grade);
    float Shine(int32 Arrow) const;                                // brightness of one arrow now, counted from the tail. The light runs from the tail to the tip, then rests
    float Cap() const;                                             // where the column ends, in the 100 x 100 gauge: 81 at cold collapse, 45 neutral, 9 at heat collapse

private:
    friend struct FReturnRoute;
    void Wrist();
    void Needs(UCanvas* To,int32 Which,FVector2D Middle,float Radius,float Tall,FVector2D Symbol,float Lift);   // one new dial: its arc, value and symbol
    void Squeeze(UCanvas* To,const FString& Text,FVector2D At,float Tall,float Wide,float Strength,bool bReversed=false);   // centred, no wider than Wide
    void Notes(UCanvas* To);                                       // the wrist's second page
    void Tank(FVector2D Middle,FVector2D Radius,float Width,float Rest);   // the oxygen arc: all of it at Rest, what is left of the tank lit
    void Gauge(UCanvas* To,FVector2D At,float Size);               // the thermometer, the same on both displays. At: upper left of its square

    int32 Litres=0, Stage=0;
    float Draw=0, Since=0, Beat=0;
    float BodyWas=-1, Drift=0;                                     // degrees a second, evened out
    float Run=0;                                                   // seconds into the arrows' present round
    bool bStill=false;                                             // the player asked for a calm view: the arrows stay lit
    bool bCold=false, bHot=false;
    bool bWell=false;                                              // the tube's dark inside is drawn
    FString Said;
    UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Corner;         // visor marks, sharp
    UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Trio;           // the visor's right-hand group, sharp
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> OverTrio;
    UPROPERTY() TObjectPtr<UTexture2D> Symbols[9];                 // Vital_<which>_<stage>, three stages of each
    UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Well;           // the dark inside of the tube, under the visor marks
    UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Plain;          // wrist marks, sharp
    UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Lit;            // wrist with bleed and raster
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Over;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Screen;
    UPROPERTY() TObjectPtr<UTexture2D> Tube;                       // the thermometer's fixed body: glass, bulb, heat strokes and snowflake
    UPROPERTY() TObjectPtr<UTexture2D> Up;                         // one arrow of the trend
    UPROPERTY() TObjectPtr<UTexture2D> Down;
    UPROPERTY() TObjectPtr<UTexture2D> Head[2];                    // Plate_Vitals and Plate_Log: 1280 x 720, the header of each page
};
