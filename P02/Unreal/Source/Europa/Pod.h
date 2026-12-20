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

    bool Failing() const { return !(Cell[0] && Cell[1]); }
    int32 Shown() const { return FMath::Max(0,FMath::CeilToInt32(Left)); }                   // whole seconds on the clock. Zero only when nothing is left
    int32 Stage() const { const int32 S=Shown(); return S<=0?3:S<=Warning?2:S<=Reserve?1:0; } // 1 reserve, 2 warning, 3 nothing left
    FString Clock() const { const int32 S=Shown(); return FString::Printf(TEXT("%02d:%02d:%02d"),S/3600,S/60%60,S%60); }
    void Advance(double Dt) { if (Failing()) Left=FMath::Max(0.,Left-Dt); }
    void Learn(EPodPart Part);
    void Thought(FString& Title,FString& Words) const;             // the one thing on the diver's mind now (D47), its lines parted by \n
};
