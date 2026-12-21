#pragma once
#include "CoreMinimal.h"

// What the diver can use in the cabin, apart from the hatch.
enum class EPodPart : uint8 { None, Filter, Fabricator, Cells, Locker };

// The state of the pod in one place: its clock, its faults and what the diver has learned of them. Every panel, the log and the sounds
// read this and nothing else, so they cannot disagree (FIRST_HOUR.md, One clock). Repairs arrive in later steps and only change the flags.
struct FReturnPod
{
    static constexpr double Whole=3600, Reserve=900, Warning=300;  // seconds of power, and what is left when each relay strikes

    double Left=Whole;                                             // runs wherever the diver is, and stops at zero
    bool Cell[2]={false,false};                                    // a replacement is installed. Both, and the clock is cleared
    bool bFiltering=false, bFabricating=false, bClimate=false;     // what works again. None depends on another
    int32 Copper=0, Iron=0;                                        // held for the manual repair, of 2 and 1

    // What the diver has found out, for the log. The cell bank only reports in Step 02: nothing is learned at it until cells can be installed (Step 09).
    bool bKnowsFilter=false, bKnowsFabricator=false, bOpenedLocker=false;
    bool bScannerStored=true;                                      // Step 03: the scanner still lies in the locker. The log follows where it really is
    bool bSeam=false;                                              // Step 04: a fragment in the ice has been in the diver's aim

    // Step 05. The fabricator: mended by hand once, then one job at a time into its one tray. The stores hold the things themselves
    // (FReturnStores::Order, Finish, Collect). These say what the machine is doing, for its screen, the log and the sounds.
    int32 Carbon=0, Medium=0, Cassette=0;                          // carried, as the recipes count them
    float Mending=-1;                                              // seconds into the manual repair, negative while no hand is on it
    int32 Job=-1;                                                  // what is being made, by EMade. -1: idle
    float JobLeft=0, JobTime=0;                                    // seconds of that job to go, and of the whole of it
    int32 Tray=-1;                                                 // what lies finished in the tray, by EMade. -1: empty
    bool bBand=false;                                              // carbon-rich rock has been in the diver's aim, in the ice
    int32 Repairs=0, Jobs=0, Collected=0;                          // counts, for the checks
    int32 Working() const { return Job<0 ? 0 : FMath::Max(1,FMath::CeilToInt32(JobLeft)); }   // whole seconds its screen counts down

    // Step 06 (director, 21 December). The filter works from the start, on a cassette that is nearly spent. While the pod has power the
    // cassette makes oxygen by itself into the filter's own store, until the cassette is spent or the store is full. A refill is asked
    // for at the filter and moves stored gas into the docked tank. Apart from all of that the pod's emergency supply lifts a
    // connected tank to a floor in the cabin, and no higher. A cassette from the fabricator, fitted by hand, replaces the old one.
    // The diver sets the sizes from its settings.
    bool bCassette=false;                                          // a cassette sits in the housing. Not in the checks of earlier steps, where it is empty
    float Filter=0, FilterWhole=1000, FilterLow=.2f;               // litres the fitted cassette can still make, of a fresh one, and the share called low
    float Stored=0, StoredWhole=1000;                              // litres in the filter's store, and what it holds
    bool bAsked=false;                                             // a refill was asked for and is still running
    int32 Slot=0;                                                  // source of the docked tank: 0 none, 1 equipment, 2 cargo
    bool bRescue=false;                                            // the emergency supply is giving, which only the wrist says
    float Fitting=-1;                                              // seconds into fitting a carried cassette, negative while no hand is on it
    int32 Feed=0;                                                  // 0 no tank in the cabin, 1 a refill runs, 2 standing by, 3 only the emergency supply gives
    int32 DockLitres=0;                                           // whole litres displayed while refilling
    float Tank=0, TankWhole=200;                                   // the connected tank, the same litres the wrist reads
    bool bSpent=false, bFilled=false;                              // the diver has stood by the spent cassette, and seen a tank rise with a fresh one fitted
    int32 Fits=0;                                                  // cassettes fitted in this trial
    float Made=0, Given=0, Spared=0;                               // litres made by cassettes, moved from the store into tanks and given by the emergency supply, for the checks
    int32 Hold() const { return FMath::Clamp(FMath::FloorToInt32(Stored+.001f),0,9999); }   // whole litres stored, never more than there are
    int32 Share() const { return FMath::Clamp(FMath::CeilToInt32(100*Filter/FMath::Max(FilterWhole,1.f)-.001f),0,100); }   // per cent left. Zero only when nothing is
    bool Low() const { return Filter>0 && Filter<=FilterLow*FilterWhole; }

    bool Failing() const { return !(Cell[0] && Cell[1]); }
    int32 Shown() const { return FMath::Max(0,FMath::CeilToInt32(Left)); }                   // whole seconds on the clock. Zero only when nothing is left
    int32 Stage() const { const int32 S=Shown(); return S<=0?3:S<=Warning?2:S<=Reserve?1:0; } // 1 reserve, 2 warning, 3 nothing left
    FString Clock() const { const int32 S=Shown(); return FString::Printf(TEXT("%02d:%02d:%02d"),S/3600,S/60%60,S%60); }
    void Advance(double Dt) { if (Failing()) Left=FMath::Max(0.,Left-Dt); }
    void Learn(EPodPart Part);
    void Thought(FString& Title,FString& Words) const;             // the one thing on the diver's mind now (D47), its lines parted by \n
};
