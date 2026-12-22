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
    bool bPick=false, bMenu=false, bQuick=false, bCancel=false, bEscape=false, bCtrl=false, bAlt=false;
    bool bUp=false, bDown=false, bLeft=false, bRight=false, bPrev=false, bNext=false;
    bool bPack=false, bBelt=false, bPad=false;
    bool bUse=false;                         // the key that opened the fabricator's screen closes it again
};

// Step 05. What the fabricator is doing, for its screen.
struct FPackBench
{
    int32 Job=-1, Tray=-1;                   // by EMade: what it works on, and what lies finished in its tray
    float Left=0, Time=0;                    // seconds of the job left, and of the whole job
};

// Step 06. What the oxygen filter holds and does, for its screen.
struct FPackStation
{
    float Stored=0, StoredWhole=1000;        // litres in the filter's store
    float Rate=0;                            // litres a second its cassette is making now
    int32 Share=0;                           // per cent the cassette can still make
    float Fit=-1;                            // of a fitting done, 0 to 1. Negative: none under way
    int32 Slot=0;                            // the tank in the slot: 0 none, 1 the connected one, 2 the spare from the cargo
    bool bRuns=false;                        // a refill is running
    float Holds=0, TankWhole=200;            // contents and capacity of the filter's tank
};

// What the screen needs to know of the world.
struct FPackScene
{
    bool bDry=true;          // breathable air around the diver. Required to disconnect without a replacement.
    bool bLocker=false;      // the locker stands open within reach
    bool bSprint=false;      // no hand swaps now
    bool bAwake=true;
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
    bool Busy() const { return bOpen || Wheel!=0 || bBench || bStation; }          // the diver's own controls rest meanwhile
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

    // Step 05 (director, 19 December, 16:33): scanning in the inventory. Scan on the scanner's own menu, wherever the diver carries it,
    // then an unidentified thing is picked. The scanner hums and a bar fills above the thing for ProbeTime. Then every thing of its kind
    // flashes and is named, here, in the locker and in the fabricator's recipes, since what is known of a kind is known of all of it.
    // Esc or the right button gives it up with nothing learned, and so does closing the screen. Scan on an unidentified thing's own menu
    // begins the same scan on it at once.
    UPROPERTY(Config) float ProbeTime=2;                     // seconds, as a fragment in the ice takes (UReturnHaul::ScanSmall)
    UPROPERTY(Config) float FlashTime=.8f;                   // seconds the revealed things flash
    int32 Probe=0;                                           // 0 none, 1 choosing what to scan, 2 scanning
    int32 ProbeItem=-1;                                      // the thing being scanned
    float Probed=0;                                          // of the scan done, 0 to 1
    int32 Flashed=-1;                                        // the kind last revealed here, by EOre
    float Flash=0;                                           // seconds of its flash left
    int32 Probes=0;                                          // scans begun here so far
    bool Wanted(const FReturnStores& Stores,int32 Item,bool bLocker) const;   // a thing the scan can be put on: unidentified, owned and in sight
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
    void Scan(UCanvas* To,const FString& Head,float Bar,UTexture2D* Picture,const FString& Name,const FLinearColor* Ink=nullptr);   // Ink: another colour than the scanner's

    void Service(UCanvas* To,const FReturnStores& Stores,float Share);   // Step 05: what the manual repair takes, Share of its three seconds done or negative before it begins

    // Step 05 (director, 19 December): the repaired fabricator opens a screen of its own with E, in the inventory's clean look
    // (Art/Fabrication/README.md, Fabrication 03). Recipes on the left, chosen without spending anything. What the chosen one takes in
    // the middle, carried against required. Its one output on the right over a blue button: Craft, then Collect, with a bar above it
    // for a job that takes time. The screen starts and collects nothing itself: the button leaves its request in BenchAsk, and the
    // diver asks the machine, which grants it whole or refuses it in the game's notice.
    void Bench();                                            // opens it
    bool bBench=false;
    int32 BenchSel=0;                                        // the recipe chosen, by EMade
    int32 BenchLit=-1;                                       // under the pointer: a recipe by EMade, Button the button
    int32 BenchAsk=-1;                                       // asked with the button, for the diver to carry out and clear: a recipe by EMade, Button to collect
    int32 BenchPicks=0;
    FPackBench Works;                                        // set by the diver every frame
    static constexpr int32 Button=int32(EMade::Kinds);
    static FBox2D Card(int32 Which);                         // the recipes and the button, in the frame

    // Step 06 (director, 21 December, 10:07; Art/Filtration/README.md, Filtration 04; Reports/Step-06, Station): the oxygen filter
    // opens a screen of its own with E, merged with the suit's cargo and without the equipment. On the left what the suit carries.
    // On the right the store, what the cassette makes, the cassette's socket and the tank's slot, with two buttons under them. A
    // carried cassette is dragged to the socket or installed from Actions. A tank moves into the filter until dragged to cargo or equipped.
    enum EAsk { AskNone, AskFit, AskLoose, AskWorn, AskSpare, AskOut, AskEquip, AskRefill };
    int32 StationItem=-1;
    FIntPoint DropCell=FIntPoint(-1,-1);
    FVector2D PressAt=FVector2D::ZeroVector;
    bool bStationDrag=false;
    int32 FittingItem=-1;
    void Station();                                          // opens it
    bool bStation=false;
    int32 StationLit=-1;                                     // under the pointer: 0 the socket, 1 the slot, 2 the connected tank's button, 3 REFILL, 100 and up a thing of the cargo
    int32 StationAsk=0;                                      // by EAsk, for the diver to carry out and clear
    int32 StationPicks=0;
    FPackStation Feed;                                       // set by the diver every frame
    static FBox2D Post(int32 Which);                         // the socket, the slot and the two buttons, in the frame
    static FBox2D Bin(int32 X,int32 Y,int32 W=1,int32 H=1);  // cells of the cargo as this screen shows it

    enum EAct { Equip, Unequip, InHands, OnBelt, ToCargo, StowIt, TakeIt, Identify, Insert, Install, Eat, DrinkIt, Inspect };
    int32 FeedAsk=-1;                                        // Step 07: the ration asked for, for the diver to use up and clear
    TArray<FString> Conditions;                              // Step 07: what ails the diver, set by the diver every frame. Empty: none
    FString Readings;                                        // and the five readings above them, in one line
    bool bRecovering=false;                                  // health is on its way back
    int32 Inspected=-1;
    static const TCHAR* Act(int32 Which);
    // Where things are in the frame, for the drawing and for checks.
    static FBox2D Slot(EStore S,int32 X,int32 Y,int32 W=1,int32 H=1);
    static FBox2D Of(const FReturnItem& I) { return Slot(I.In,I.X,I.Y,I.W,I.H); }
    bool Under(const FVector2D& At,bool bLocker,EStore& S,FIntPoint& Cell) const;
    FString Reason(const FReturnStores& Stores) const;       // the refusal as it is told

private:
    struct FSpot { EStore S=EStore::Suit; FIntPoint Cell=FIntPoint(0,0); };
    void Refuse(EDeny Because) { Why=Because; Note.Reset(); Told=ToldFor; Blocked++; }
    void Refuse(const TCHAR* Text) { Note=Text; Why=EDeny::None; Told=ToldFor; Blocked++; }   // a refusal of this screen's own, in its words
    FString Note;
    void Cap(UCanvas* To,double& X,const FString& Key,bool bPad);   // one key of the bottom row, by its picture or drawn like one
    void Hint(UCanvas* To,double& X,const FString& Key,const FString& Second,const TCHAR* Word,bool bPad);
    void Ask(EDeny Result) { if (Result==EDeny::None) Placed++; else Refuse(Result); }
    void Step(int32 DX,int32 DY,bool bLocker);
    void List(const FReturnStores& Stores,int32 Item,bool bLocker);
    void Do(int32 Which,int32 Item,FReturnStores& Stores,const FPackScene& Scene);
    bool Aim(const FReturnStores& Stores,bool bLocker,FSpot& Out) const;    // where a carried thing would go
    FBox2D MenuBox() const;
    int32 MenuAction(bool bPad,uint32 Hit);
    void Fabricator(UCanvas* To,const FReturnStores& Stores,const FPackScene& Scene);
    void Filter(UCanvas* To,const FReturnStores& Stores,const FPackScene& Scene);
    int32 StationAt=0;                                       // the controller's place among what can be picked
    bool bStationDown=false;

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
    bool bPadNow=false, bBenchDown=false;
    bool bProbeMore=false;                                   // the scan was asked on the scanner: once it is done the next thing can be picked
    void Quit() { if (Probe) Cancelled++; Probe=0; ProbeItem=-1; Probed=0; }   // the scan is given up
    uint32 Was=0;
    UPROPERTY() TMap<FName,TObjectPtr<UTexture2D>> Pictures;
    UTexture2D* Icon(const TCHAR* Name) const;
    UPROPERTY() TObjectPtr<class UFont> Blank;                // a canvas draws no text without one
};
