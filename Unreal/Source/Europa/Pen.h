#pragma once
#include "CoreMinimal.h"
#include "Engine/Font.h"
#include "UObject/StrongObjectPtr.h"

class UCanvas;
class UMaterialInterface;
class UTextureRenderTarget2D;
struct FCanvasUVTri;
struct FCompositeFont;

// The colours of every green screen in the build. Pictures hold them as the approved files write them, so bleed and raster mix the way they do there.
namespace Pen
{
    inline FLinearColor Ink(uint8 R,uint8 G,uint8 B,float Strength=1) { return FLinearColor(R/255.f*Strength,G/255.f*Strength,B/255.f*Strength,1); }
    inline const FLinearColor Phosphor=Ink(0x65,0xF4,0x77), Faint=Ink(0x65,0xF4,0x77,.68f), Divider=Ink(0x32,0x8B,0x42), Urgent=Ink(0x94,0xFF,0x9F),
        Pointer=Ink(0x88,0xFF,0x96), Cold=Ink(0x43,0xCE,0x55), Back=Ink(0x02,0x10,0x05);
    inline FVector2D Turn(float Degrees) { double S,C; FMath::SinCos(&S,&C,FMath::DegreesToRadians(double(Degrees))); return FVector2D(S,-C); }   // clockwise from straight up
}

// Draws sharp marks and Plex type into a picture. M_Phosphor then adds the bleed and the raster once.
// Marks collect until Flush. Type is drawn at once, so flush before it.
class FReturnPen
{
public:
    void Ready();                                                  // loads the type. Call once before drawing
    static UMaterialInterface* Bleed();                            // M_Phosphor
    static UTextureRenderTarget2D* Sheet(UObject* Outer,int32 Wide,int32 High);

    void Line(FVector2D A,FVector2D B,float Width,const FLinearColor& Ink);
    void Path(const TArray<FVector2D>& Points,float Width,const FLinearColor& Ink);   // round ends and corners
    void Arc(FVector2D Middle,FVector2D Radius,float From,float To,float Width,const FLinearColor& Ink,float Dash=0,float Gap=0);
    void Solid(FVector2D A,FVector2D B,FVector2D C,const FLinearColor& Ink);
    void Alert(FVector2D At,const FLinearColor& Ink);              // the 24 x 24 warning triangle
    void Glyph(FVector2D Middle,float Size,bool bPad);             // the E key or the controller's X, Size units across
    void Flush(UCanvas* To);
    void Type(UCanvas* To,const FString& Text,FVector2D At,float Size,const FLinearColor& Ink,float Align=0,float Spacing=0);   // At: on the baseline

    float Scale=1;                                                 // pixels per unit of the approved layout
    FVector2D Origin=FVector2D::ZeroVector;
    float Zoom=1;

private:
    TArray<FCanvasUVTri> Marks;
    TSharedPtr<const FCompositeFont> Plex;
    TStrongObjectPtr<UFont> Carrier;                               // empty: a canvas draws no text without one, even when given Plex
};
