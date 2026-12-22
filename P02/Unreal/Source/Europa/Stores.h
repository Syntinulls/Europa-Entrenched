#pragma once
#include "CoreMinimal.h"

// Worn holds the connected tank. The filter holds one tank independently until it is retrieved at the station.
// Tray, Step 05: the fabricator's one output tray. Only the machine puts anything there, and only collection takes it out.
enum class EStore : uint8 { Locker, Suit, Hands, Belt, Worn, Tray, Filter };

// Why a transfer was refused, in GPT's words (Art/Equipment/README.md, Proposed interactions).
enum class EDeny : uint8 { None, Occupied, Outside, NoFootprint, Mass, ToolsOnly, TankOnly, Sprint, BeltEmpty, Short, TrayFull, TrayEmpty, Dry };

struct FReturnItem
{
    const TCHAR* Name=TEXT("");        // of its node in the locker's insert (Art/Equipment/Stores): the mesh Stores_<Name>
    const TCHAR* Label=TEXT("");       // on its cell
    const TCHAR* Full=TEXT("");        // in the detail line
    const TCHAR* Picture=TEXT("");     // Inv_<Picture>
    int32 W=1, H=1;                    // cells, fixed orientation
    float Kg=0;
    bool bTool=false, bTank=false;
    EStore In=EStore::Locker;
    int32 X=0, Y=0;                    // upper left cell of its footprint. In Hands 0, on the belt its position
    float Litres=0;                    // of a tank: its own, wherever it is
    int32 Ore=-1;                      // Step 04: a fragment gathered from the ice, by EOre. Its name is told by what is known of its kind
    bool bPending=false;               // reserved until pickup commits or fabrication completes
    int32 Made=-1;                     // Step 05: a part the fabricator made, by EMade
    int32 Feeds=0;                     // Step 07: a ration, used up at once and whole. 1 a meal, 2 drinking water
};

// Step 04. The three families of the first haul and the loose ice beside the practice seam (FIRST_HAUL.md, Locker and handling; Art/Expedition): each 1 x 1.
enum class EOre : uint8 { Copper, Iron, Carbon, Ice, Kinds };

// Step 05. What the fabricator makes in the first haul (FIRST_HAUL.md, Locker and handling; Transactions and expected result).
enum class EMade : uint8 { Medium, Cassette, Ration, Kinds };   // Ration, Step 07: drinking water from one ice sample

// What a transaction takes from the diver's own cargo, and for a recipe what it gives and how long the machine works on it.
struct FReturnRecipe
{
    const TCHAR* Name=TEXT("");
    int32 Ore[int32(EOre::Kinds)]={0,0,0,0};
    int32 Part[int32(EMade::Kinds)]={0,0,0};
    float Seconds=0;                   // 0: at once
};

// Step 03. Everything the diver can carry or leave behind in this trial: the eight loose things of the locker and the connected tank
// (FIRST_HAUL.md, Locker and handling). Each has one owner and one place. Every change is one transaction: it happens whole or not at all,
// so a refused, cancelled or interrupted transfer leaves the thing where it was. Nothing here knows about pictures, hands or sounds.
struct FReturnStores
{
    static constexpr int32 SuitW=5, SuitH=4, LockerW=10, LockerH=6, BeltSlots=2;
    static constexpr float SuitKg=14, LockerKg=60;

    TArray<FReturnItem> Items;
    int32 Changes=0, Refusals=0, Exchanges=0;
    float Excess=0;                    // kg over the limit in the last refusal for mass

    void Reset(bool bHeld);            // bHeld: the lamp begins in the hand, as in the earlier steps' own checks and the restarts afloat
    static FIntPoint Size(EStore S);
    static bool Grid(EStore S) { return S==EStore::Locker || S==EStore::Suit; }
    static bool Carried(EStore S) { return S==EStore::Suit || S==EStore::Hands || S==EStore::Belt; }
    int32 At(EStore S,int32 X,int32 Y) const;                 // the thing that covers a cell or fills a position. None: -1
    int32 Find(const TCHAR* Name) const;
    int32 Held() const { return At(EStore::Hands,0,0); }
    int32 WornTank() const { return At(EStore::Worn,0,0); }
    int32 FilterTank() const { return At(EStore::Filter,0,0); }
    int32 Spare() const;                                      // a loose tank, preferring suit cargo to the locker
    float Mass(EStore S) const;
    float Load() const { return Mass(EStore::Suit)+Mass(EStore::Hands)+Mass(EStore::Belt); }   // what the swimmer carries. The fitted assembly is baseline
    int32 Free(EStore S) const;                               // cells or positions left
    bool First(int32 Item,EStore S,FIntPoint& Out) const;     // the first contiguous free footprint, row by row
    EDeny Can(int32 Item,EStore S,int32 X,int32 Y,int32 Without=-1,bool bDry=false) const;   // Without: a thing that will have left by then

    // bLocker: the locker stands open within reach. Without it nothing enters or leaves it.
    EDeny Move(int32 Item,EStore S,int32 X,int32 Y,bool bLocker,bool bDry=false);   // onto an occupied hand or belt position: the two change places
    EDeny Quick(int32 Item,bool bLocker);                     // to the opposite storage
    EDeny Stow(int32 Item);                                   // into suit cargo
    EDeny Equip(int32 Position);                              // Hands and that belt position change places: draw, holster or swap
    EDeny Take(int32 Item,bool bLocker);                      // into Hands, whatever is there going where it came from
    EDeny Exchange(bool bLocker);                             // fit the spare, returning any connected tank to its place
    EDeny UnequipTank(bool bDry);                             // disconnect into the first free suit footprint in dry air
    EDeny DockTank(int32 Item);                               // at the filter only, from suit cargo or the worn slot
    EDeny FilterDrop(FIntPoint Cell) const;
    EDeny UndockTank(bool bEquip,FIntPoint Cell);
    bool Sound(FString& Why) const;                           // every thing in one place, none overlapping, masses adding up

    // Step 04. What is known of each kind is shared by every piece of it, in the ice or carried, for the whole trial (D34a).
    bool Known[int32(EOre::Kinds)]={false,false,false,false};
    static constexpr int32 Fixed=9;                           // the things of Step 03. Whatever follows them was gathered
    int32 Eaten=0;                                            // of those, the rations used up
    int32 Fed[3]={0,0,0};                                     // rations used up so far, by FReturnItem::Feeds
    bool Edible(int32 Item,bool bLocker) const;               // a ration carried, or in the locker while it stands open
    int32 Feed(int32 Item,bool bLocker);                      // uses one up: gone in the same moment. Returns what it was, 0 if refused
    static float OreKg(EOre Kind);
    static const TCHAR* OreName(EOre Kind);                   // once identified
    static const TCHAR* OreIcon(EOre Kind);                   // its picture, Icon_<Family> (Art/Expedition/Geology/Icons)
    const TCHAR* Label(const FReturnItem& I) const;           // on its cell: its own, or of its kind as far as that is known
    const TCHAR* Full(const FReturnItem& I) const;
    EDeny Reserve(EOre Kind,int32& Item);                     // a place in suit cargo for a fragment about to be taken. Refused: nothing is added
    void Keep(int32 Item) { Items[Item].bPending=false; }     // the hand has it
    int32 Count(EOre Kind) const;                             // carried, not counting a reserved place

    // Step 05. The manual repair and the two recipes take only what the diver carries (FIRST_HAUL.md: for this trial only consume carried
    // materials). Each is one transaction: everything it needs is there and is taken, or nothing is touched. A recipe's output has its
    // place in the tray from the moment its inputs are taken, so nothing made can be lost, and an occupied tray refuses the next job.
    static const FReturnRecipe& Repair();                     // 2 copper and 1 iron
    static const FReturnRecipe& Recipe(EMade What);
    int32 Has(EMade What) const;                              // carried
    bool Enough(const FReturnRecipe& R) const;
    EDeny Pay(const FReturnRecipe& R);                        // takes the inputs, all or none
    EDeny Order(EMade What);                                  // pays for it and reserves the tray for it
    void Finish();                                            // the job is done: what the tray was kept for lies in it
    int32 Output() const { return At(EStore::Tray,0,0); }     // the thing in the tray or on its way there. None: -1
    EDeny Collect();                                          // from the tray into suit cargo. Refused, it stays in the tray

    static const TCHAR* Say(EDeny Why);
    static const TCHAR* Named(EStore S);

private:
    EDeny ExchangeTank(int32 Item,bool bLocker);
    EDeny StowInSuit(int32 Item);
    bool FirstFit(int32 Item,EStore S,FIntPoint& Out) const;
    EDeny Fit(int32 Item,EStore S,int32 X,int32 Y,int32 Without=-1) const;
    EDeny Refuse(EDeny Why) { Refusals++; return Why; }
    void Put(int32 Item,EStore S,int32 X,int32 Y) { Items[Item].In=S; Items[Item].X=X; Items[Item].Y=Y; Changes++; }
};
