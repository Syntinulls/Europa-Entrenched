#include "Stores.h"

void FReturnStores::Reset(bool bHeld)
{
    // FIRST_HAUL.md, Locker and handling: footprints and trial masses. All eight loose things weigh 10 kg and fill 16 cells.
    const auto Make=[this](const TCHAR* Name,const TCHAR* Label,const TCHAR* Full,const TCHAR* Picture,int32 W,int32 H,float Kg,int32 X,int32 Y)
    {
        FReturnItem& I=Items.AddDefaulted_GetRef();
        I.Name=Name; I.Label=Label; I.Full=Full; I.Picture=Picture; I.W=W; I.H=H; I.Kg=Kg; I.X=X; I.Y=Y;
        return &I;
    };
    Items.Reset();
    Changes=Refusals=Exchanges=Eaten=0;
    for (int32& F:Fed) F=0;
    Excess=0;
    for (bool& K:Known) K=false;       // a new trial knows nothing (FIRST_HAUL.md, Blackout or manual restart)
    FReturnItem* Tank=Make(TEXT("Tank"),TEXT("Oxygen Tank"),TEXT("Oxygen Tank"),TEXT("tank"),2,3,5,0,0);
    Tank->bTank=true; Tank->Litres=200;
    FReturnItem* Lamp=Make(TEXT("Lamp"),TEXT("Torch"),TEXT("Flashlight"),TEXT("lamp"),1,2,1,2,0);
    Lamp->bTool=true;
    if (bHeld) { Lamp->In=EStore::Hands; Lamp->X=Lamp->Y=0; }
    Make(TEXT("Scanner"),TEXT("Scan"),TEXT("Field scanner"),TEXT("scanner"),1,2,1,3,0)->bTool=true;
    Make(TEXT("Kit"),TEXT("Medkit"),TEXT("Medical kit"),TEXT("kit"),2,1,1,4,0);
    Make(TEXT("Meal_1"),TEXT("Meal"),TEXT("Meal ration"),TEXT("food"),1,1,.5f,4,1)->Feeds=1;
    Make(TEXT("Meal_2"),TEXT("Meal"),TEXT("Meal ration"),TEXT("food"),1,1,.5f,5,1)->Feeds=1;
    Make(TEXT("Meal_3"),TEXT("Meal"),TEXT("Meal ration"),TEXT("food"),1,1,.5f,6,0)->Feeds=1;
    Make(TEXT("Water"),TEXT("H2O"),TEXT("Water ration"),TEXT("water"),1,1,.5f,6,1)->Feeds=2;
    FReturnItem* Worn=Make(TEXT("Tank"),TEXT("Oxygen Tank"),TEXT("Oxygen Tank"),TEXT("tank"),2,3,5,0,0);
    Worn->bTank=true; Worn->In=EStore::Worn; Worn->Litres=200;
}

FIntPoint FReturnStores::Size(EStore S)
{
    switch (S)
    {
    case EStore::Locker: return FIntPoint(LockerW,LockerH);
    case EStore::Suit: return FIntPoint(SuitW,SuitH);
    case EStore::Belt: return FIntPoint(BeltSlots,1);
    default: return FIntPoint(1,1);
    }
}

int32 FReturnStores::At(EStore S,int32 X,int32 Y) const
{
    for (int32 i=0;i<Items.Num();i++)
    {
        const FReturnItem& I=Items[i];
        if (I.In!=S) continue;
        if (Grid(S) ? X>=I.X && X<I.X+I.W && Y>=I.Y && Y<I.Y+I.H : X==I.X) return i;
    }
    return -1;
}

int32 FReturnStores::Find(const TCHAR* Name) const
{
    for (int32 i=0;i<Items.Num();i++)
        if (Items[i].In!=EStore::Worn && Items[i].In!=EStore::Filter && !FCString::Strcmp(Items[i].Name,Name)) return i;
    return -1;
}

int32 FReturnStores::Spare() const
{
    int32 LockerTank=-1;
    for (int32 i=0;i<Items.Num();i++)
    {
        if (!Items[i].bTank) continue;
        if (Items[i].In==EStore::Suit) return i;
        if (Items[i].In==EStore::Locker) LockerTank=i;
    }
    return LockerTank;
}

float FReturnStores::Mass(EStore S) const
{
    float Sum=0;
    for (const FReturnItem& I:Items) if (I.In==S) Sum+=I.Kg;
    return Sum;
}

int32 FReturnStores::Free(EStore S) const
{
    int32 Used=0;
    for (const FReturnItem& I:Items) if (I.In==S) Used+=Grid(S)?I.W*I.H:1;
    return Size(S).X*Size(S).Y-Used;
}

EDeny FReturnStores::Can(int32 Item,EStore S,int32 X,int32 Y,int32 Without,bool bDry) const
{
    if (!Items.IsValidIndex(Item) || Items[Item].In==EStore::Filter) return EDeny::Outside;
    if (Items[Item].In==EStore::Worn)
    {
        if (!Grid(S)) return EDeny::TankOnly;
        if (!bDry) return EDeny::Dry;
    }
    return Fit(Item,S,X,Y,Without);
}

EDeny FReturnStores::Fit(int32 Item,EStore S,int32 X,int32 Y,int32 Without) const
{
    const FReturnItem& I=Items[Item];
    if (S==EStore::Worn) return EDeny::TankOnly;
    if (S==EStore::Tray || S==EStore::Filter) return EDeny::Outside;
    if (I.In==EStore::Tray && (I.bPending || S!=EStore::Suit)) return EDeny::TrayEmpty;   // and what it made is collected, into suit cargo
    if ((S==EStore::Hands || S==EStore::Belt) && !I.bTool) return EDeny::ToolsOnly;
    const FIntPoint Room=Size(S);
    const int32 W=Grid(S)?I.W:1, H=Grid(S)?I.H:1;
    if (X<0 || Y<0 || X+W>Room.X || Y+H>Room.Y) return EDeny::Outside;
    for (int32 y=Y;y<Y+H;y++)
        for (int32 x=X;x<X+W;x++)
            if (const int32 There=At(S,x,y); There>=0 && There!=Item && There!=Without) return EDeny::Occupied;
    // Count mass only when crossing into cargo or into the locker.
    const float Gone=Without>=0 ? Items[Without].Kg : 0;
    if (Carried(S) && !Carried(I.In) && Load()-(Without>=0 && Carried(Items[Without].In)?Gone:0)+I.Kg>SuitKg+1e-3f) return EDeny::Mass;
    if (S==EStore::Locker && I.In!=EStore::Locker && Mass(EStore::Locker)-(Without>=0 && Items[Without].In==EStore::Locker?Gone:0)+I.Kg>LockerKg+1e-3f) return EDeny::Mass;
    return EDeny::None;
}

bool FReturnStores::First(int32 Item,EStore S,FIntPoint& Out) const
{
    return Items.IsValidIndex(Item) && Items[Item].In!=EStore::Filter && Items[Item].In!=EStore::Worn && FirstFit(Item,S,Out);
}

bool FReturnStores::FirstFit(int32 Item,EStore S,FIntPoint& Out) const
{
    const FIntPoint Room=Size(S);
    for (int32 y=0;y<Room.Y;y++)
        for (int32 x=0;x<Room.X;x++)
        {
            const EDeny Why=Fit(Item,S,x,y);
            if (Why==EDeny::None) { Out=FIntPoint(x,y); return true; }
            if (Why!=EDeny::Occupied && Why!=EDeny::Outside) return false;   // no place will do
        }
    return false;
}

EDeny FReturnStores::Move(int32 Item,EStore S,int32 X,int32 Y,bool bLocker,bool bDry)
{
    if (!Items.IsValidIndex(Item)) return Refuse(EDeny::Outside);
    FReturnItem& I=Items[Item];
    if (I.In==EStore::Filter || S==EStore::Filter) return Refuse(EDeny::Outside);
    if (!Grid(S)) Y=0;
    if (S==EStore::Hands) X=0;
    if (I.In==S && I.X==X && I.Y==Y) return EDeny::None;   // put back where it was: nothing happened
    if (!bLocker && (S==EStore::Locker || I.In==EStore::Locker)) return Refuse(EDeny::Outside);
    // A spare dropped on the connected tank, or the other way round, is the exchange.
    if (I.bTank && S==EStore::Worn) return ExchangeTank(Item,bLocker);
    if (I.In==EStore::Worn && Grid(S))
    {
        const int32 Other=At(S,X,Y);
        if (Other>=0 && Items[Other].bTank) return ExchangeTank(Other,bLocker);
    }
    const int32 There=Grid(S) ? -1 : At(S,X,0);
    if (There>=0 && There!=Item)
    {
        // An occupied hand or belt position: the displaced tool goes to the incoming tool's former place. Both, or neither.
        const EStore Was=I.In; const int32 WasX=I.X, WasY=I.Y;
        const EDeny In=Can(Item,S,X,0,There), Out=Can(There,Was,WasX,WasY,Item);
        if (In!=EDeny::None) return Refuse(In);
        if (Out!=EDeny::None) return Refuse(Out);
        Put(Item,S,X,0);
        Put(There,Was,WasX,WasY);
        Changes--;
        return EDeny::None;
    }
    const EDeny Why=Can(Item,S,X,Y,-1,bDry);
    if (Why==EDeny::Mass) Excess=(Carried(S)?Load()-SuitKg:Mass(EStore::Locker)-LockerKg)+I.Kg;
    if (Why!=EDeny::None) return Refuse(Why);
    Put(Item,S,X,Y);
    return EDeny::None;
}

EDeny FReturnStores::Quick(int32 Item,bool bLocker)
{
    if (!Items.IsValidIndex(Item)) return Refuse(EDeny::Outside);
    const FReturnItem& I=Items[Item];
    if (I.In==EStore::Filter) return Refuse(EDeny::Outside);
    if (I.In==EStore::Worn) return Refuse(EDeny::TankOnly);
    if (!bLocker) return Stow(Item);
    const EStore To=I.In==EStore::Locker ? EStore::Suit : EStore::Locker;
    FIntPoint Cell;
    if (!First(Item,To,Cell))
    {
        const bool bHeavy=(To==EStore::Suit ? Load()+I.Kg>SuitKg+1e-3f : Mass(EStore::Locker)+I.Kg>LockerKg+1e-3f);
        if (bHeavy) Excess=(To==EStore::Suit?Load()-SuitKg:Mass(EStore::Locker)-LockerKg)+I.Kg;
        return Refuse(bHeavy?EDeny::Mass:EDeny::NoFootprint);
    }
    Put(Item,To,Cell.X,Cell.Y);
    return EDeny::None;
}

EDeny FReturnStores::Stow(int32 Item)
{
    if (!Items.IsValidIndex(Item) || Items[Item].In==EStore::Filter || Items[Item].In==EStore::Locker) return Refuse(EDeny::Outside);
    return StowInSuit(Item);
}

EDeny FReturnStores::StowInSuit(int32 Item)
{
    const FReturnItem& I=Items[Item];
    if (I.In==EStore::Worn) return Refuse(EDeny::TankOnly);
    if (I.In==EStore::Suit) return EDeny::None;
    FIntPoint Cell;
    if (!FirstFit(Item,EStore::Suit,Cell))
    {
        const bool bHeavy=!Carried(I.In) && Load()+I.Kg>SuitKg+1e-3f;
        if (bHeavy) Excess=Load()+I.Kg-SuitKg;
        return Refuse(bHeavy?EDeny::Mass:EDeny::NoFootprint);
    }
    Put(Item,EStore::Suit,Cell.X,Cell.Y);
    return EDeny::None;
}

EDeny FReturnStores::Equip(int32 Position)
{
    // One transaction, also with suit cargo full. An empty hand draws and leaves the position vacant. An empty position holsters the
    // held tool (director, 18 December). Only with both empty is there nothing to do. Nothing else is touched.
    if (Position<0 || Position>=BeltSlots) return Refuse(EDeny::BeltEmpty);
    const int32 Tool=At(EStore::Belt,Position,0), Hand=Held();
    if (Tool<0 && Hand<0) return Refuse(EDeny::BeltEmpty);
    if (Tool>=0) Put(Tool,EStore::Hands,0,0);
    if (Hand>=0) Put(Hand,EStore::Belt,Position,0);
    if (Tool>=0 && Hand>=0) Changes--;
    return EDeny::None;
}

EDeny FReturnStores::Take(int32 Item,bool bLocker)
{
    return Move(Item,EStore::Hands,0,0,bLocker);
}

EDeny FReturnStores::Exchange(bool bLocker)
{
    return ExchangeTank(Spare(),bLocker);
}

EDeny FReturnStores::ExchangeTank(int32 Item,bool bLocker)
{
    if (!Items.IsValidIndex(Item) || !Items[Item].bTank) return Refuse(EDeny::TankOnly);
    const EStore Was=Items[Item].In;
    if (Was!=EStore::Suit && !(Was==EStore::Locker && bLocker)) return Refuse(EDeny::Outside);
    const int32 Worn=WornTank();
    // Directly, also with no cell to spare: the removed tank takes the spare's old place. Neither is ever set down or lost.
    const int32 X=Items[Item].X, Y=Items[Item].Y;
    Put(Item,EStore::Worn,0,0);
    if (Worn>=0)
    {
        Put(Worn,Was,X,Y);
        Changes--;
        Exchanges++;
    }
    return EDeny::None;
}

EDeny FReturnStores::UnequipTank(bool bDry)
{
    if (!bDry) return EDeny::Dry;
    const int32 Item=WornTank();
    if (Item<0 || !Items[Item].bTank) return EDeny::TankOnly;
    FIntPoint Cell;
    if (!FirstFit(Item,EStore::Suit,Cell))
        return Load()+Items[Item].Kg>SuitKg+1e-3f ? EDeny::Mass : EDeny::NoFootprint;
    Put(Item,EStore::Suit,Cell.X,Cell.Y);
    return EDeny::None;
}

EDeny FReturnStores::DockTank(int32 Item)
{
    if (!Items.IsValidIndex(Item) || !Items[Item].bTank) return Refuse(EDeny::TankOnly);
    if (FilterTank()>=0) return Refuse(EDeny::Occupied);
    if (Items[Item].In!=EStore::Suit && Items[Item].In!=EStore::Worn) return Refuse(EDeny::Outside);
    Put(Item,EStore::Filter,0,0);
    return EDeny::None;
}

EDeny FReturnStores::FilterDrop(FIntPoint Cell) const
{
    const int32 Item=FilterTank();
    return Item<0 ? EDeny::TankOnly : Fit(Item,EStore::Suit,Cell.X,Cell.Y,-1);
}

EDeny FReturnStores::UndockTank(bool bEquip,FIntPoint Cell)
{
    const int32 Item=FilterTank();
    if (Item<0 || !Items[Item].bTank) return Refuse(EDeny::TankOnly);
    if (!bEquip)
    {
        if (Cell==FIntPoint(-1,-1)) return StowInSuit(Item); // controller quick transfer
        if (const EDeny Deny=FilterDrop(Cell); Deny!=EDeny::None) return Refuse(Deny);
        Put(Item,EStore::Suit,Cell.X,Cell.Y);
        return EDeny::None;
    }
    const int32 Worn=WornTank();
    Put(Item,EStore::Worn,0,0);
    if (Worn>=0)
    {
        Put(Worn,EStore::Filter,0,0);
        Changes--; // one exchange
    }
    return EDeny::None;
}

bool FReturnStores::Sound(FString& Why) const
{
    int32 Tanks=0;
    float Sum=0;
    for (int32 i=0;i<Items.Num();i++)
    {
        const FReturnItem& I=Items[i];
        const FIntPoint Room=Size(I.In);
        const int32 W=Grid(I.In)?I.W:1, H=Grid(I.In)?I.H:1;
        Sum+=I.Kg;
        if (I.bTank) Tanks++;
        if (I.X<0 || I.Y<0 || I.X+W>Room.X || I.Y+H>Room.Y) { Why=FString::Printf(TEXT("%s lies outside %s"),I.Label,Named(I.In)); return false; }
        if ((I.In==EStore::Hands || I.In==EStore::Belt) && !I.bTool) { Why=FString::Printf(TEXT("%s is no tool"),I.Label); return false; }
        if ((I.In==EStore::Worn || I.In==EStore::Filter) && !I.bTank) { Why=FString::Printf(TEXT("%s is no tank in %s"),I.Label,Named(I.In)); return false; }
        if (I.In==EStore::Tray && I.Made<0) { Why=FString::Printf(TEXT("%s lies in the fabricator's tray"),I.Label); return false; }
        for (int32 y=I.Y;y<I.Y+H;y++) for (int32 x=I.X;x<I.X+W;x++)
            if (At(I.In,x,y)!=i) { Why=FString::Printf(TEXT("%s shares a cell of %s"),I.Label,Named(I.In)); return false; }
    }
    // Docking the connected tank can leave Worn empty, even after retrieval into cargo.
    if (Tanks!=2) { Why=FString::Printf(TEXT("%d oxygen tanks"),Tanks); return false; }
    const float Parts=Mass(EStore::Locker)+Load()+Mass(EStore::Worn)+Mass(EStore::Tray)+Mass(EStore::Filter);
    int32 Own=0;
    for (const FReturnItem& I:Items) Own+=I.Ore<0 && I.Made<0;
    if (FMath::Abs(Parts-Sum)>1e-3f || Own+Eaten!=Fixed) { Why=FString::Printf(TEXT("%d things weigh %.1f kg, their places hold %.1f"),Items.Num(),Sum,Parts); return false; }
    if (Load()>SuitKg+1e-3f) { Why=FString::Printf(TEXT("the diver carries %.1f kg"),Load()); return false; }
    return true;
}

// ---------------------------------------------------------------------------------------------- rations

bool FReturnStores::Edible(int32 Item,bool bLocker) const
{
    if (!Items.IsValidIndex(Item)) return false;
    const FReturnItem& I=Items[Item];
    return I.Feeds>0 && !I.bPending && (Carried(I.In) || (I.In==EStore::Locker && bLocker));
}

int32 FReturnStores::Feed(int32 Item,bool bLocker)
{
    // The ration leaves the list here and nowhere else, so none can be used twice. Whoever holds places of the list must let go of them.
    if (!Edible(Item,bLocker)) { Refuse(EDeny::Outside); return 0; }
    const int32 What=Items[Item].Feeds;
    if (Items[Item].Made<0) Eaten++;
    Fed[What]++;
    Items.RemoveAt(Item);
    Changes++;
    return What;
}

// ---------------------------------------------------------------------------------------------- the haul

float FReturnStores::OreKg(EOre Kind)
{
    static const float Kg[]={1,1.5f,.5f,.5f};   // copper ore, iron ore, carbon-rich rock, an ice sample
    return Kg[FMath::Clamp(int32(Kind),0,3)];
}

const TCHAR* FReturnStores::OreName(EOre Kind)
{
    static const TCHAR* Names[]={TEXT("Copper ore"),TEXT("Iron ore"),TEXT("Carbon-rich rock"),TEXT("Ice sample")};
    return Names[FMath::Clamp(int32(Kind),0,3)];
}

const TCHAR* FReturnStores::OreIcon(EOre Kind)
{
    static const TCHAR* Names[]={TEXT("Icon_Copper"),TEXT("Icon_Iron"),TEXT("Icon_Carbon"),TEXT("Icon_Ice")};
    return Names[FMath::Clamp(int32(Kind),0,3)];
}

const TCHAR* FReturnStores::Label(const FReturnItem& I) const
{
    static const TCHAR* Short[]={TEXT("Copper"),TEXT("Iron"),TEXT("Carbon"),TEXT("Ice")};
    return I.Ore<0 ? I.Label : Known[I.Ore] ? Short[I.Ore] : TEXT("Unknown");   // a made part carries its own
}

const TCHAR* FReturnStores::Full(const FReturnItem& I) const
{
    return I.Ore<0 ? I.Full : Known[I.Ore] ? OreName(EOre(I.Ore)) : TEXT("Unidentified sample");
}

EDeny FReturnStores::Reserve(EOre Kind,int32& Item)
{
    // The place is found and the weight counted before the hand moves, so a fragment is never loosened for a pack that cannot hold it.
    // The new thing is the last of the list, and stays so until it is kept or released.
    Item=-1;
    FReturnItem I;
    I.Name=TEXT("Ore"); I.Ore=int32(Kind); I.Kg=OreKg(Kind); I.bPending=true; I.In=EStore::Suit;
    if (Load()+I.Kg>SuitKg+1e-3f) { Excess=Load()+I.Kg-SuitKg; return Refuse(EDeny::Mass); }
    for (int32 y=0;y<SuitH;y++)
        for (int32 x=0;x<SuitW;x++)
            if (At(EStore::Suit,x,y)<0)
            {
                I.X=x; I.Y=y;
                Item=Items.Add(I);
                Changes++;
                return EDeny::None;
            }
    return Refuse(EDeny::NoFootprint);
}

int32 FReturnStores::Count(EOre Kind) const
{
    int32 Sum=0;
    for (const FReturnItem& I:Items) Sum+=I.Ore==int32(Kind) && !I.bPending && Carried(I.In);
    return Sum;
}

const TCHAR* FReturnStores::Say(EDeny Why)
{
    switch (Why)
    {
    case EDeny::Occupied: return TEXT("Space occupied");
    case EDeny::Outside: return TEXT("Outside grid");
    case EDeny::NoFootprint: return TEXT("No free footprint");
    case EDeny::Mass: return TEXT("Mass limit");
    case EDeny::ToolsOnly: return TEXT("Tools only");
    case EDeny::TankOnly: return TEXT("Tank only");
    case EDeny::Dry: return TEXT("Dry air required");
    case EDeny::Sprint: return TEXT("Slow down to swap");
    case EDeny::BeltEmpty: return TEXT("Belt empty");
    case EDeny::Short: return TEXT("Missing materials");
    case EDeny::TrayFull: return TEXT("Output tray occupied");
    case EDeny::TrayEmpty: return TEXT("Nothing to collect");
    default: return TEXT("");
    }
}

const TCHAR* FReturnStores::Named(EStore S)
{
    switch (S)
    {
    case EStore::Locker: return TEXT("Supply locker");
    case EStore::Suit: return TEXT("Suit cargo");
    case EStore::Hands: return TEXT("Hands");
    case EStore::Belt: return TEXT("Tool belt");
    case EStore::Tray: return TEXT("Output tray");
    case EStore::Filter: return TEXT("Filter");
    default: return TEXT("Worn");
    }
}

// ---------------------------------------------------------------------------------------------- the fabricator

const FReturnRecipe& FReturnStores::Repair()
{
    // FIRST_HAUL.md, Transactions and expected result: the manual repair at the failed unit.
    static const FReturnRecipe R={TEXT("Manual repair"),{2,1,0,0},{0,0},3};
    return R;
}

const FReturnRecipe& FReturnStores::Recipe(EMade What)
{
    // The same table: two carbon give one filter medium at once, one medium and one iron give the cassette in six seconds.
    static const FReturnRecipe R[]={{TEXT("Filter medium"),{0,0,2,0},{0,0},0},{TEXT("Filter cassette"),{0,1,0,0},{1,0},6},
        {TEXT("Water ration"),{0,0,0,1},{0,0},6}};   // Step 07 (FIRST_HOUR.md, Provisioning): one ice sample, one drink
    return R[FMath::Clamp(int32(What),0,int32(EMade::Kinds)-1)];
}

int32 FReturnStores::Has(EMade What) const
{
    int32 Sum=0;
    for (const FReturnItem& I:Items) Sum+=I.Made==int32(What) && !I.bPending && Carried(I.In);
    return Sum;
}

bool FReturnStores::Enough(const FReturnRecipe& R) const
{
    for (int32 i=0;i<int32(EOre::Kinds);i++) if (Count(EOre(i))<R.Ore[i]) return false;
    for (int32 i=0;i<int32(EMade::Kinds);i++) if (Has(EMade(i))<R.Part[i]) return false;
    return true;
}

EDeny FReturnStores::Pay(const FReturnRecipe& R)
{
    if (!Enough(R)) return Refuse(EDeny::Short);
    // From the end of the list, so the places of the things before stay what they were.
    int32 Ore[int32(EOre::Kinds)], Part[int32(EMade::Kinds)];
    for (int32 i=0;i<int32(EOre::Kinds);i++) Ore[i]=R.Ore[i];
    for (int32 i=0;i<int32(EMade::Kinds);i++) Part[i]=R.Part[i];
    for (int32 i=Items.Num()-1;i>=0;i--)
    {
        const FReturnItem& I=Items[i];
        if (I.bPending || !Carried(I.In)) continue;
        if (I.Ore>=0 && Ore[I.Ore]>0) { Ore[I.Ore]--; Items.RemoveAt(i); }
        else if (I.Made>=0 && Part[I.Made]>0) { Part[I.Made]--; Items.RemoveAt(i); }
    }
    Changes++;
    return EDeny::None;
}

EDeny FReturnStores::Order(EMade What)
{
    static const FReturnItem Parts[]={
        {TEXT("Medium"),TEXT("Medium"),TEXT("Filter medium"),TEXT("medium"),1,1,.5f},
        {TEXT("Cassette"),TEXT("Cassette"),TEXT("Filter cassette"),TEXT("cassette"),2,1,2},
        {TEXT("Ration"),TEXT("H2O"),TEXT("Water ration"),TEXT("water"),1,1,.5f}};   // as the one from the locker, so the two are told apart by nothing
    if (Output()>=0) return Refuse(EDeny::TrayFull);
    if (const EDeny Why=Pay(Recipe(What)); Why!=EDeny::None) return Why;
    FReturnItem I=Parts[FMath::Clamp(int32(What),0,int32(EMade::Kinds)-1)];
    if (What==EMade::Ration) I.Feeds=2;
    I.Made=int32(What); I.In=EStore::Tray; I.X=I.Y=0; I.bPending=true;
    Items.Add(I);
    return EDeny::None;
}

void FReturnStores::Finish()
{
    if (const int32 Item=Output(); Item>=0) Items[Item].bPending=false;
}

EDeny FReturnStores::Collect()
{
    const int32 Item=Output();
    if (Item<0 || Items[Item].bPending) return Refuse(EDeny::TrayEmpty);
    return Stow(Item);   // a full or heavy pack refuses it, and it lies in the tray as before
}
