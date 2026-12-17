#pragma once
#include "CoreMinimal.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Visor.generated.h"

class UCameraComponent;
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

    UPROPERTY(Config) float SheetTime=.6f;         // either delivered sequence, first picture to last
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
    bool bDown=false;
    UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Picture;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Over;
    UPROPERTY() TArray<TObjectPtr<UTexture2D>> Sheets;   // 24 going down, then 24 coming up. All in memory from the start
    UPROPERTY() TObjectPtr<UTexture2D> Shown;
};
