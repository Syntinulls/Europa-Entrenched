#pragma once
#include "CoreMinimal.h"

// Where a thing can be. Worn holds the connected tank alone: it leaves only by a direct exchange with the spare.
enum class EStore : uint8 { Locker, Suit, Hands, Belt, Worn };

// Why a transfer was refused, in GPT's words (Art/Equipment/README.md, Proposed interactions).
enum class EDeny : uint8 { None, Occupied, Outside, NoFootprint, Mass, ToolsOnly, TankOnly, Dry, Sprint, BeltEmpty };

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
    int32 Spare() const;                                      // the tank that is not connected
    float Mass(EStore S) const;
    float Load() const { return Mass(EStore::Suit)+Mass(EStore::Hands)+Mass(EStore::Belt); }   // what the swimmer carries. The fitted assembly is baseline
    int32 Free(EStore S) const;                               // cells or positions left
    bool First(int32 Item,EStore S,FIntPoint& Out) const;     // the first contiguous free footprint, row by row
    EDeny Can(int32 Item,EStore S,int32 X,int32 Y,int32 Without=-1) const;   // Without: a thing that will have left by then

    // bLocker: the locker stands open within reach. Without it nothing enters or leaves it.
    EDeny Move(int32 Item,EStore S,int32 X,int32 Y,bool bLocker,bool bDry=true);   // onto an occupied hand or belt position: the two change places
    EDeny Quick(int32 Item,bool bLocker);                     // to the opposite storage
    EDeny Stow(int32 Item);                                   // into suit cargo
    EDeny Equip(int32 Position);                              // Hands and that belt position change places: draw, holster or swap
    EDeny Take(int32 Item,bool bLocker);                      // into Hands, whatever is there going where it came from
    EDeny Exchange(bool bDry,bool bLocker);                   // the connected tank and the spare change places. Each keeps its litres
    bool Sound(FString& Why) const;                           // every thing in one place, none overlapping, masses adding up

    static const TCHAR* Say(EDeny Why);
    static const TCHAR* Named(EStore S);

private:
    EDeny Refuse(EDeny Why) { Refusals++; return Why; }
    void Put(int32 Item,EStore S,int32 X,int32 Y) { Items[Item].In=S; Items[Item].X=X; Items[Item].Y=Y; Changes++; }
};
