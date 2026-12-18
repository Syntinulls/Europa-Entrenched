#pragma once
#include "CoreMinimal.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Visor.generated.h"

class UCameraComponent;
class UCanvas;
class FTexture;
class FMaterialRenderProxy;
class UMaterialInstanceDynamic;
class UTexture2D;
class UTextureRenderTarget2D;

// What lies between the world and the eye. A second camera sees only the arms and what they hold, at the narrower body view.
// M_Visor (Unreal/art.py) lays that picture over the finished world, so neither walls, ice, the torso nor the lamp's own beam
// can cover it. The same pass then lays the water on the glass over everything (P01-C): rising bubbles on the way down, or a sheet
// that washes off on the way up. There is one clock and one picture, so the two can never show together.
UCLASS(Config=Game)
class UReturnVisor : public USceneCaptureComponent2D
{
    GENERATED_BODY()
public:
    UReturnVisor();
    void Begin(UCameraComponent* Eye,const TArray<UPrimitiveComponent*>& Worn);
    virtual void TickComponent(float Dt,ELevelTick Type,FActorComponentTickFunction* Function) override;
    void Splash(bool bGoingDown);                  // at the moment the eye meets the surface. Whatever was on the glass is gone
    void Clear() { Age=-1; }
    void Advance(float Dt,float Seal=1);           // Seal: 1 with the visor down, 0 with it away
    void Soak(float Murk,const FVector2D& Lamp,float Light);   // water before the glass, 0 to 1, where the lamp is on screen and how strongly it burns
    void Shine(const FVector& From,const FVector& Aim,double Reach,float Light);   // the beam in the space of the eye, and the cm to what stops it
    void Beckon(const FVector& Port,const FVector& Starboard,float Strong);       // the recovery lamps in the space of the eye, and their brightness
    FVector Left(double Metres) const;             // how much of warm light's red, green and blue the color of the water leaves
    bool Running() const { return Age>=0 && Age<SheetTime; }   // the water is still moving. Beads left behind do not count
    bool Held() const { return Age>=SheetTime; }   // beads on the glass, which leave with the visor
    bool Down() const { return bDown; }
    float Since() const { return Age; }
    // The faceplate bends two things, each by its own rule. What is drawn on the glass (readings, scratches, frost) keeps the slight curve of
    // the approved study, Mark. What lies behind it (the sea, the arms) goes through the lens, Curve: unbent in the middle, squeezed in a
    // band along the rim.
    // Glass: a place on the flat faceplate, 0 to 1 across and down. Returns where a mark drawn there is seen.
    FVector2D Bent(const FVector2D& Glass) const;
    // Flat: where something in the sea or on the arms would stand in the picture with flat glass and the eye's usual width of view,
    // 0 to 1 across and down. Returns where the lens shows it.
    FVector2D Through(const FVector2D& Flat) const;
    // The same for a place the engine projects with the camera as it is now, widened for the lens.
    FVector2D Seen(const FVector2D& Projected) const { return Through((Projected-FVector2D(.5,.5))*Wide+FVector2D(.5,.5)); }
    float Widened(float Degrees) const;            // a width of view, opened as far as the lens needs at this moment
    // Lays a picture that is on the glass through the lens: a texture, or a material when Proxy is given. At and Size are where it would
    // lie on a flat faceplate, in pixels, before the faceplate's own travel of Drop pixels. Fold: pixels by which the picture is carried on
    // beyond its rim, folded back on itself, for what the lens draws in from the edges.
    void Lay(UCanvas* On,const FTexture* Still,const FMaterialRenderProxy* Proxy,FVector2D At,FVector2D Size,float Drop,
        const FLinearColor& Ink=FLinearColor::White,int32 Blend=-1,float Fold=0) const;

    UPROPERTY(Config) float SheetTime=.6f;         // either delivered sequence, first picture to last
    // The lens before the view: glass whose rim turns back toward the face (director, 18 December, concept B of
    // Verification/Step-02/LensConcepts). Only a thin band along the rim is bent, and the bend grows from nothing with the square of the
    // depth into the band, so no line shows where it begins. All in half heights of the view. X: how much further out the view is taken
    // from at the rim, straight out through it. The cameras open by as much. Zero is flat glass. Y: the width of the band, the same all
    // round. At 720p these are 13 and 18 px: the director found 36 and 50 px too wide (18 December, 12:42) and asked for a thin rim
    // along the edge of the frame, so that hardly any of the view is bent. The squeeze at the rim is as in the concept, about 2.4 times.
    UPROPERTY(Config) FVector2D Curve=FVector2D(.036,.05);
    // The rim the band follows, and the colours. X: the radius of the corners of the rim's inner outline, in half heights. Y: how far that
    // outline lies in from the edge of the picture. At 720p these are 96 and 12 px, as the rim is drawn. Z: the share of the bend by
    // which red and blue part from green.
    UPROPERTY(Config) FVector Edge=FVector(.267,.033,.1);
    // What the turn of the glass does besides bending. X: the share of a softened picture at the rim. Y: the light it catches there, from
    // above and the left. Z: the share of the light it holds back there. Y and Z reach 1.6 times as far in as the bend.
    UPROPERTY(Config) FVector Gleam=FVector(.5,.02,.3);
    // What is drawn on the glass, its scratches, frost and amber edge, goes through the same band (director, 18 December: bend the
    // visor's overlay too). The share of the band's bend they take: 1 for all of it, 0 to leave them flat. The rim itself is the
    // helmet's edge, which the band lies within, and stays as it is drawn.
    UPROPERTY(Config) float Skin=1;
    // Lays one such picture over the whole faceplate, Drop pixels along its travel. Layer: an instance of M_Pane holding the picture.
    void Pane(UCanvas* On,UMaterialInstanceDynamic* Layer,float Drop,const FLinearColor& Ink=FLinearColor::White) const;
    // The curve of what is drawn on the glass (Art/Cabin/TerminalStudies/Instruments): how much further out a mark is taken from at the
    // middle of the side edges and of the top and bottom edges, as shares of the half width and half height, growing with the square of the
    // distance from the centre line.
    UPROPERTY(Config) FVector2D Mark=FVector2D(.041,.084);
    // The middle of the view is drawn from a wider picture and so from fewer pixels. This much of the renderer's sharpening makes up for it
    // with the faceplate down (r.Tonemapper.Sharpen).
    UPROPERTY(Config) float Keen=.7f;
    // The look of the water. The fog takes light of every color alike, and this pass takes the rest of the red and green.
    UPROPERTY(Config) FVector Absorb=FVector(.085f,.012f,14);   // lost every metre beyond what blue loses: red, green, and the metres after which it stays
    UPROPERTY(Config) FVector Soften=FVector(3,15,3);        // metres at which outlines begin to blur and are fully blurred, and how far, in pixels at 1080p
    UPROPERTY(Config) FLinearColor Abyss=FLinearColor(.0011f,.005f,.007f);   // what is left where no lamp reaches: black with a trace of blue-green
    UPROPERTY(Config) float Pale=.6f;                           // share of its color a thing has lost when it is fully blurred
    UPROPERTY(Config) float Glare=.45f;                         // share of a distant thing's light that strays and veils its surroundings
    UPROPERTY(Config) float ArmPale=.18f;                       // share of their color the arms lose
    UPROPERTY(Config) FLinearColor ArmTint=FLinearColor(.6f,.9f,1.05f);
    UPROPERTY(Config) FLinearColor ArmHaze=FLinearColor(.006f,.015f,.0205f);   // veil over the arms while the lamp burns
    UPROPERTY(Config) float ShaftPower=.024f;                    // the long soft part of the beam
    UPROPERTY(Config) float ShaftCone=27;                       // degrees, half across
    UPROPERTY(Config) FLinearColor ShaftTint=FLinearColor(.36f,.75f,1);
    UPROPERTY(Config) FLinearColor HomeGlow=FLinearColor(1,.3f,.035f);   // soft spot around a recovery lamp far off
    UPROPERTY(Config) float ArmReach=.36f;                      // how far from the lamp it is thick, in heights of the picture

    UPROPERTY(Config) float Sharpness=1.5f;          // capture pixels per screen pixel along each side

private:
    float Age=-1;                                  // seconds since the surface, negative when the glass is clear
    float Wide=1;                                  // how much wider than usual the cameras see now, for the lens: 1 with the faceplate away
    float Shape=16/9.f;                            // the view's width over its height
    FVector2D Taken(const FVector2D& P) const;     // a place on the glass, from its middle in half heights: where in the flat view the band takes its picture from
    TWeakObjectPtr<UCameraComponent> Sight;
    bool bDown=false;
    UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Picture;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Over;
    UPROPERTY() TArray<TObjectPtr<UTexture2D>> Sheets;   // 24 going down, then 24 coming up. All in memory from the start
    UPROPERTY() TObjectPtr<UTexture2D> Shown;
};
