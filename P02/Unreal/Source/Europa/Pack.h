#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Pen.h"
#include "Stores.h"
#include "Pack.generated.h"

class UCanvas;
class UTexture2D;

// What the player holds down this frame, whichever device it came from. The screen finds the presses itself.
struct FPackKeys
{
    FVector2D Point=FVector2D::ZeroVector;   // the mouse, in its own counts
    float Tilt=0;                            // the right stick, left to right
    bool bPick=false, bMenu=false, bQuick=false, bCancel=false, bCtrl=false, bAlt=false;
    bool bUp=false, bDown=false, bLeft=false, bRight=false, bPrev=false, bNext=false;
    bool bPack=false, bBelt=false, bPad=false;
};

// What the screen needs to know of the world.
struct FPackScene
{
    bool bDry=true;          // breathable air around the diver: life support may change
    bool bLocker=false;      // the locker stands open within reach
    bool bSprint=false;      // no hand swaps now
    bool bAwake=true;
    FString Where, Alert;    // the header's right end, and what the instruments warn of
};

// Step 03. The equipment screen and the belt's wheel (Art/Equipment/README.md, Layout for Fable; the study's Packed, Belt and Conflict frames).
// A clean flat grid: no phosphor, no raster, no lens. It moves nothing itself. Every drop, action and swap is one request to FReturnStores,
// which grants it whole or refuses it with a reason. A thing being dragged still lies where it was until a drop is granted.
// Drawn in the study's 1600 x 900 frame, centred, on whole pixels.
UCLASS(Config=Game)
class UReturnPack : public UObject, public FReturnPen
{
    GENERATED_BODY()
public:
    void Begin();
    bool Busy() const { return bOpen || Wheel!=0; }          // the diver's own controls rest meanwhile
    void Show(bool bFocusLocker);
    void Hide();                                             // whatever was in progress is dropped where it was
    void Advance(float Dt,const FPackKeys& Keys,FReturnStores& Stores,const FPackScene& Scene);
    void Draw(UCanvas* To,const FReturnStores& Stores,const FPackScene& Scene);

    UPROPERTY(Config) float PointerSpeed=1;                  // frame units for each count of the mouse, at 900 lines
    UPROPERTY(Config) float WheelLean=14;                    // counts to either side before the wheel takes a position
    UPROPERTY(Config) float ToldFor=2.5f;                    // seconds a refusal stays

    bool bOpen=false;
    int32 Wheel=0;                                           // 0 away, 1 the quick draw held in play, 2 choosing a belt position for a thing
    int32 Chosen=-1;                                         // the wheel's position under the pointer
    int32 Placed=0, Blocked=0, Cancelled=0;                  // requests granted and refused so far, and drags let go
    EDeny Why=EDeny::None;                                   // the last refusal, while it is told
    float Told=0;
    FVector2D Cursor=FVector2D(800,450);                     // in the frame
    int32 Carry=-1;                                          // the thing under the pointer's hand, still in its place
    int32 Menu=-1;                                           // the thing whose actions are listed
    TArray<int32> Acts;                                      // by EAct
    int32 Lit=0;                                             // the action under the pointer
    int32 Scanned=0;                                         // Step 04: carried samples identified from this screen so far
    float Foot=0;                                            // pixels kept free at the bottom of the screen. None since the controls stand in the frame itself

    // Step 04 (director, 18 December; EUROPA_ENTRENCHED.md, Choosing the UI style). What the player manages and what the game tells the player
    // are in this screen's clean style, in play as well: the controls along the bottom, with nothing behind them, the one notice for
    // every refused action, and what the scanner reports. Set by the diver every frame.
    bool bFoot=false;                                        // the controls are shown in play
    int32 FootTool=0;                                        // the left button's use: 0 none, 1 the lamp's switch, 2 the scanner's hold
    bool bFootWrist=false;                                   // the wrist is raised: both buttons turn its pages instead
    FString FootBelt=TEXT("X"), FootPack=TEXT("Tab");        // the keyboard's keys for the belt and this screen, as bound
    void Tell(const FString& Text) { Note=Text; Why=EDeny::None; Told=ToldFor; Notes++; }   // a refusal from outside this screen, in the belt's notice
    FString Said(const FReturnStores& Stores) const { return Told>0 ? (Note.IsEmpty() ? Reason(Stores) : Note) : FString(); }   // the notice now
    int32 Notes=0;
    // The scanner's report under the aim: Head alone with the sweep's bar while Bar is not negative, else over a picture and a name.
    void Scan(UCanvas* To,const FString& Head,float Bar,UTexture2D* Picture,const FString& Name);

    enum EAct { Equip, OnBelt, StowIt, Trade, Transfer, Identify };
    static const TCHAR* Act(int32 Which);
    // Where things are in the frame, for the drawing and for checks.
    static FBox2D Slot(EStore S,int32 X,int32 Y,int32 W=1,int32 H=1);
    static FBox2D Of(const FReturnItem& I) { return Slot(I.In,I.X,I.Y,I.W,I.H); }
    bool Under(const FVector2D& At,bool bLocker,EStore& S,FIntPoint& Cell) const;
    FString Reason(const FReturnStores& Stores) const;       // the refusal as it is told

private:
    struct FSpot { EStore S=EStore::Suit; FIntPoint Cell=FIntPoint(0,0); };
    void Refuse(EDeny Because) { Why=Because; Note.Reset(); Told=ToldFor; Blocked++; }
    FString Note;
    void Cap(UCanvas* To,double& X,const FString& Key,bool bPad);   // one key of the bottom row, by its picture or drawn like one
    void Hint(UCanvas* To,double& X,const FString& Key,const FString& Second,const TCHAR* Word,bool bPad);
    void Ask(EDeny Result) { if (Result==EDeny::None) Placed++; else Refuse(Result); }
    void Step(int32 DX,int32 DY,bool bLocker);
    void List(const FReturnStores& Stores,int32 Item,bool bLocker);
    void Do(int32 Which,int32 Item,FReturnStores& Stores,const FPackScene& Scene);
    bool Aim(const FReturnStores& Stores,bool bLocker,FSpot& Out) const;    // where a carried thing would go
    FBox2D MenuBox() const;

    void Tile(UCanvas* To,const FBox2D& Box,const FLinearColor& Ink) const;
    void Edge(UCanvas* To,const FBox2D& Box,const FLinearColor& Ink,float Wide=1) const;
    void Image(UCanvas* To,UTexture2D* Picture,const FBox2D& Box,const FBox2D& Part,const FLinearColor& Ink) const;
    float Words(UCanvas* To,const FString& Text,FVector2D At,float Size,const FLinearColor& Ink,float Align=0,bool bBold=false) const;   // At: upper left of the line. Returns its length
    void Thing(UCanvas* To,const FReturnStores& Stores,const FReturnItem& I,const FBox2D& Box,float Strength,bool bLitres) const;
    FVector2D Px(const FVector2D& At) const;

    FSpot Focus;                                             // the controller's place
    FIntPoint Grab=FIntPoint(0,0);                           // the cell of the carried thing that is held
    FVector2D MenuAt=FVector2D::ZeroVector;
    int32 WheelItem=-1;
    float Lean=0;
    bool bPadNow=false;
    uint32 Was=0;
    UPROPERTY() TMap<FName,TObjectPtr<UTexture2D>> Pictures;
    UTexture2D* Icon(const TCHAR* Name) const;
    UPROPERTY() TObjectPtr<class UFont> Blank;                // a canvas draws no text without one
};
