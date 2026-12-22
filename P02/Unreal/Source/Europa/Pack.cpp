#include "Pack.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GlobalRenderResources.h"
#include "Styling/CoreStyle.h"
#include "TextureResource.h"

namespace
{
    enum : uint32 { KPick=1,KMenu=2,KQuick=4,KCancel=8,KUp=16,KDown=32,KLeft=64,KRight=128,KPrev=256,KNext=512,KPack=1024,KBelt=2048,KUse=4096 };
    const double Pitch=66;
    const FVector2D SuitAt(412,194), LockerAt(847,194), Hub(800,450);
    // Colours as the study shows them on a screen. The canvas takes light, so each is brought there first.
    FLinearColor Tone(float R,float G,float B,float A=1) { return FLinearColor(FMath::Pow(R,2.2f),FMath::Pow(G,2.2f),FMath::Pow(B,2.2f),A); }
    const FLinearColor White(.93f,.95f,.96f,1), Dim(.56f,.62f,.66f,1), Accent(.93f,.62f,.22f,1), Panel=Tone(.1f,.13f,.16f,.92f), Cell=Tone(.045f,.06f,.075f,.94f),
        Rule=Tone(.2f,.235f,.26f), Bed=Tone(.17f,.215f,.25f,.97f), Rim=Tone(.37f,.43f,.48f), Good(.3f,.85f,.48f,1), Bad(1,.42f,.33f,1);
    const double Row=34, MenuWide=196;

    // Inventory/Textures.csv: the size of each plate and what of it is drawn on.
    struct FPlate { const TCHAR* Name; double W,H,X,Y,CW,CH; };
    const FPlate Plates[]={{TEXT("suit"),256,256,34,6,187,244},{TEXT("helmet"),256,256,6,10,244,235},{TEXT("tank"),256,384,71,6,113,372},{TEXT("lamp"),128,256,20,6,88,244},
        {TEXT("scanner"),128,256,6,13,116,230},{TEXT("kit"),256,128,40,6,175,116},{TEXT("food"),128,128,8,12,107,111},{TEXT("water"),128,128,10,1,109,123}};   // the last two: Art/Vitals, Step 07
    const FPlate* PlateOf(const TCHAR* Name) { for (const FPlate& P:Plates) if (!FCString::Strcmp(P.Name,Name)) return &P; return nullptr; }
}

const TCHAR* UReturnPack::Act(int32 Which)
{
    static const TCHAR* Names[]={TEXT("Equip"),TEXT("Unequip"),TEXT("Put in hands"),TEXT("Put on belt"),TEXT("Put in cargo"),TEXT("Stow"),TEXT("Take"),TEXT("Scan"),TEXT("Insert"),TEXT("Install"),TEXT("Eat"),TEXT("Drink"),TEXT("Inspect")};
    return Names[FMath::Clamp(Which,0,int32(Inspect))];
}

void UReturnPack::Begin()
{
    Ready();
    for (const TCHAR* Name:{TEXT("suit"),TEXT("helmet"),TEXT("tank"),TEXT("lamp"),TEXT("scanner"),TEXT("kit"),TEXT("food"),TEXT("water"),
        TEXT("Cell_Blocked"),TEXT("Cell_Empty"),TEXT("Cell_Focus"),TEXT("Cell_Place"),TEXT("Cell_Reserved"),
        TEXT("Key_A"),TEXT("Key_Alt"),TEXT("Key_B"),TEXT("Key_Ctrl"),TEXT("Key_D_pad"),TEXT("Key_Enter"),TEXT("Key_Esc"),TEXT("Key_LB"),TEXT("Key_LMB"),TEXT("Key_Q"),
        TEXT("Key_RB"),TEXT("Key_RMB"),TEXT("Key_RS"),TEXT("Key_Tab"),TEXT("Key_X"),TEXT("Key_Y")})
    {
        auto* T=LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/P02/Art/Inv_%s.Inv_%s"),Name,Name));
        if (!T) UE_LOG(LogTemp,Error,TEXT("P02 art  missing inventory picture Inv_%s. Run Build-Unreal.ps1 -Step Art"),Name);
        Pictures.Add(Name,T);
    }
    // Step 04: the gathered samples, by their own pictures. An earlier step's package has none, and none is asked for there.
    for (int32 i=0;i<int32(EOre::Kinds);i++)
        Pictures.Add(FReturnStores::OreIcon(EOre(i)),LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/P02/Art/%s.%s"),FReturnStores::OreIcon(EOre(i)),FReturnStores::OreIcon(EOre(i)))));
    // Step 05: the fabricator's service tray and lever, and the two parts it makes (Art/Fabrication).
    for (const TCHAR* Name:{TEXT("Fab_Tray"),TEXT("Fab_Lever"),TEXT("Fab_Medium"),TEXT("Fab_Cassette")})
        Pictures.Add(Name,LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/P02/Art/%s.%s"),Name,Name)));
    Blank=NewObject<UFont>(this);
    Blank->FontCacheType=EFontCacheType::Runtime;
}

UTexture2D* UReturnPack::Icon(const TCHAR* Name) const
{
    const TObjectPtr<UTexture2D>* Found=Pictures.Find(Name);
    return Found ? Found->Get() : nullptr;
}

void UReturnPack::Show(bool bFocusLocker)
{
    bOpen=true;
    Wheel=0;
    Carry=Menu=-1;
    Probe=0; ProbeItem=-1; Probed=0;
    Focus.S=bFocusLocker?EStore::Locker:EStore::Suit;
    Focus.Cell=FIntPoint(0,0);
    Cursor=bFocusLocker?FVector2D(1177,392):FVector2D(577,326);
}

void UReturnPack::Hide()
{
    if (Carry>=0 || Menu>=0 || Wheel==2) Cancelled++;
    Quit();   // a scan under way learns nothing
    bOpen=bBench=bStation=false;
    Inspected=-1;
    bStationDown=bBenchDown=bStationDrag=false;
    BenchAsk=FeedAsk=-1;
    StationAsk=0;
    Carry=Menu=-1;
    if (Wheel==2) Wheel=0;
}

void UReturnPack::Bench()
{
    bBench=true;
    bOpen=bBenchDown=false;
    Wheel=0;
    Carry=Menu=-1;
    BenchAsk=-1;
    BenchLit=-1;
    if (Works.Job>=0 || Works.Tray>=0) BenchSel=FMath::Clamp(FMath::Max(Works.Job,Works.Tray),0,Button-1);   // what the machine holds is what is shown
    Cursor=FVector2D(791,560);   // in the middle panel, under its rows: nothing is under the pointer until it is brought there
    Was|=KUse|KPick;             // the press that opened it does not close it
}

void UReturnPack::Station()
{
    bStation=true;
    bOpen=bBench=bStationDown=false;
    Wheel=0;
    Carry=Menu=-1;
    StationAsk=0;
    StationLit=StationItem=-1;
    bStationDrag=false;
    StationAt=0;
    Cursor=FVector2D(1050,300);   // between the store's bar and the two places: nothing is under the pointer until it is brought there
    Was|=KUse|KPick;              // the press that opened it does not close it
}

FBox2D UReturnPack::Post(int32 Which)
{
    const auto Box=[](double L,double T,double R,double B){ return FBox2D(FVector2D(L,T),FVector2D(R,B)); };
    switch (Which)
    {
    case 0: return Box(555,372,1040,628);
    case 1: return Box(1060,372,1545,628);
    case 2: return Box(555,648,1040,712);
    default: return Box(1060,648,1545,712);
    }
}

FBox2D UReturnPack::Bin(int32 X,int32 Y,int32 W,int32 H)
{
    return FBox2D(FVector2D(55+X*88.,194+Y*88.),FVector2D(55+(X+W)*88.,194+(Y+H)*88.));
}

FBox2D UReturnPack::Card(int32 Which)
{
    const auto Box=[](double L,double T,double R,double B){ return FBox2D(FVector2D(L,T),FVector2D(R,B)); };
    return Which<Button ? Box(55,194+Which*122,497,304+Which*122) : Box(1085,468,1545,532);
}

FBox2D UReturnPack::Slot(EStore S,int32 X,int32 Y,int32 W,int32 H)
{
    const auto Box=[](double L,double T,double Wide,double High){ return FBox2D(FVector2D(L,T),FVector2D(L+Wide,T+High)); };
    switch (S)
    {
    case EStore::Suit: return Box(SuitAt.X+X*Pitch,SuitAt.Y+Y*Pitch,W*Pitch,H*Pitch);
    case EStore::Locker: return Box(LockerAt.X+X*Pitch,LockerAt.Y+Y*Pitch,W*Pitch,H*Pitch);
    case EStore::Hands: return Box(412,538,102,138);
    case EStore::Belt: return Box(X?645:537,538,98,138);
    default: return Box(54,320,138,98);
    }
}

bool UReturnPack::Under(const FVector2D& At,bool bLocker,EStore& S,FIntPoint& C) const
{
    for (EStore Grid:{EStore::Suit,EStore::Locker})
    {
        if (Grid==EStore::Locker && !bLocker) continue;
        const FIntPoint Room=FReturnStores::Size(Grid);
        const FVector2D In=(At-(Grid==EStore::Suit?SuitAt:LockerAt))/Pitch;
        if (In.X>=0 && In.Y>=0 && In.X<Room.X && In.Y<Room.Y) { S=Grid; C=FIntPoint(int32(In.X),int32(In.Y)); return true; }
    }
    for (EStore One:{EStore::Hands,EStore::Belt,EStore::Worn})
        for (int32 X=0;X<FReturnStores::Size(One).X;X++)
            if (Slot(One,X,0).IsInside(At)) { S=One; C=FIntPoint(X,0); return true; }
    return false;
}

bool UReturnPack::Aim(const FReturnStores& Stores,bool bLocker,FSpot& Out) const
{
    if (Carry<0 || !Under(Cursor,bLocker,Out.S,Out.Cell)) return false;
    if (FReturnStores::Grid(Out.S)) Out.Cell-=Grab;
    return true;
}

void UReturnPack::Step(int32 DX,int32 DY,bool bLocker)
{
    // The controller's place moves cell by cell and crosses to the neighbouring region at an edge.
    FIntPoint& C=Focus.Cell;
    const FIntPoint Room=FReturnStores::Size(Focus.S);
    switch (Focus.S)
    {
    case EStore::Suit:
        if (C.X+DX<0) { Focus.S=EStore::Worn; C=FIntPoint(0,0); }
        else if (C.X+DX>=Room.X) { if (bLocker) { Focus.S=EStore::Locker; C=FIntPoint(0,C.Y); } }
        else if (C.Y+DY>=Room.Y) { Focus.S=C.X<2?EStore::Hands:EStore::Belt; C=FIntPoint(C.X<4?0:1,0); if (Focus.S==EStore::Hands) C.X=0; }
        else C=FIntPoint(C.X+DX,FMath::Max(C.Y+DY,0));
        break;
    case EStore::Locker:
        if (C.X+DX<0) { Focus.S=EStore::Suit; C=FIntPoint(Room.X>0?FReturnStores::SuitW-1:0,FMath::Min(C.Y,FReturnStores::SuitH-1)); }
        else C=FIntPoint(FMath::Min(C.X+DX,Room.X-1),FMath::Clamp(C.Y+DY,0,Room.Y-1));
        break;
    case EStore::Hands:
        if (DY<0) { Focus.S=EStore::Suit; C=FIntPoint(0,FReturnStores::SuitH-1); }
        else if (DX>0) { Focus.S=EStore::Belt; C=FIntPoint(0,0); }
        else if (DX<0) { Focus.S=EStore::Worn; C=FIntPoint(0,0); }
        break;
    case EStore::Belt:
        if (DY<0) { Focus.S=EStore::Suit; C=FIntPoint(C.X?4:2,FReturnStores::SuitH-1); }
        else if (C.X+DX<0) { Focus.S=EStore::Hands; C=FIntPoint(0,0); }
        else if (C.X+DX>=Room.X) { if (bLocker) { Focus.S=EStore::Locker; C=FIntPoint(0,FReturnStores::LockerH-1); } }
        else C.X+=DX;
        break;
    default:
        if (DX>0) { Focus.S=EStore::Suit; C=FIntPoint(0,1); }
        else if (DY>0) { Focus.S=EStore::Hands; C=FIntPoint(0,0); }
    }
}

void UReturnPack::List(const FReturnStores& Stores,int32 Item,bool bLocker)
{
    const FReturnItem& I=Stores.Items[Item];
    Acts.Reset();
    const int32 Tool=Stores.Find(TEXT("Scanner"));
    if (Tool>=0 && FReturnStores::Carried(Stores.Items[Tool].In) && (Item==Tool || Wanted(Stores,Item,bLocker))) Acts.Add(Identify);
    if (I.bTank) Acts.Add(I.In==EStore::Worn ? Unequip : Equip);
    if (I.bTool)
    {
        if (I.In!=EStore::Hands) Acts.Add(InHands);
        if (I.In!=EStore::Belt) Acts.Add(OnBelt);
        if (I.In==EStore::Hands || I.In==EStore::Belt) Acts.Add(ToCargo);
    }
    if (Stores.Edible(Item,bLocker)) Acts.Add(I.Feeds==1 ? Eat : DrinkIt);
    if (bLocker && I.In!=EStore::Worn) Acts.Add(I.In==EStore::Locker ? TakeIt : StowIt);
    Acts.Add(Inspect);
}

bool UReturnPack::Wanted(const FReturnStores& Stores,int32 Item,bool bLocker) const
{
    if (!Stores.Items.IsValidIndex(Item)) return false;
    const FReturnItem& I=Stores.Items[Item];
    return I.Ore>=0 && !Stores.Known[I.Ore] && !I.bPending && (I.In==EStore::Suit || (I.In==EStore::Locker && bLocker));
}

void UReturnPack::Do(int32 Which,int32 Item,FReturnStores& Stores,const FPackScene& Scene)
{
    const FReturnItem& I=Stores.Items[Item];
    if (Which==Inspect) { Inspected=Item; return; }
    if (Which==Eat || Which==DrinkIt) { FeedAsk=Item; return; }   // the diver knows whether there is need of it
    const bool bHand=I.bTool && (Which==InHands || I.In==EStore::Hands);
    if (bHand && Scene.bSprint && Which!=OnBelt && Which!=Identify) { Refuse(EDeny::Sprint); return; }
    switch (Which)
    {
    case Equip: Ask(Stores.Move(Item,EStore::Worn,0,0,Scene.bLocker)); break;
    case Unequip:
    {
        const EDeny Result=Stores.UnequipTank(Scene.bDry);
        if (Result==EDeny::Mass) Refuse(FReturnStores::Say(Result)); else Ask(Result);
        break;
    }
    case InHands: Ask(I.In==EStore::Belt ? Stores.Equip(I.X) : Stores.Take(Item,Scene.bLocker)); break;
    case OnBelt: Wheel=2; WheelItem=Item; Chosen=bPadNow?0:-1; break;
    case ToCargo: Ask(Stores.Stow(Item)); break;
    case TakeIt:
    case StowIt: Ask(Stores.Quick(Item,Scene.bLocker)); break;
    case Identify:
        if (Wanted(Stores,Item,Scene.bLocker)) { Probe=2; ProbeItem=Item; Probed=0; bProbeMore=false; Probes++; }   // asked on the thing itself
        else
        {
            // Asked on the scanner: the next pick is what it is put on. With nothing unidentified in sight there is nothing to pick.
            int32 First=-1;
            for (int32 i=0;i<Stores.Items.Num() && First<0;i++) if (Wanted(Stores,i,Scene.bLocker)) First=i;
            if (First<0) { Refuse(TEXT("NOTHING TO SCAN")); break; }
            Probe=1; ProbeItem=-1; Probed=0; bProbeMore=true;
            Focus.S=Stores.Items[First].In;   // the controller's place goes to the first of them
            Focus.Cell=FIntPoint(Stores.Items[First].X,Stores.Items[First].Y);
        }
        break;
    default: break;
    }
}

FBox2D UReturnPack::MenuBox() const
{
    const FVector2D At(FMath::Min(MenuAt.X,1600-MenuWide-8),FMath::Min(MenuAt.Y,900-Row*Acts.Num()-8));
    return FBox2D(At,At+FVector2D(MenuWide,Row*Acts.Num()));
}

int32 UReturnPack::MenuAction(bool bPad,uint32 Hit)
{
    const FBox2D Box=MenuBox();
    if (bPad)
    {
        if (Hit&KUp) Lit=(FMath::Max(Lit,0)+Acts.Num()-1)%Acts.Num();
        if (Hit&KDown) Lit=(Lit+1)%Acts.Num();
    }
    else Lit=Box.IsInside(Cursor) ? FMath::Clamp(int32((Cursor.Y-Box.Min.Y)/Row),0,Acts.Num()-1) : -1;
    if (Hit&(KCancel|KMenu)) { Menu=-1; Cancelled++; }
    else if (Hit&KPick)
    {
        Menu=-1;
        if (Acts.IsValidIndex(Lit)) return Acts[Lit];
        Cancelled++;
    }
    return -1;
}

FString UReturnPack::Reason(const FReturnStores& Stores) const
{
    if (Why==EDeny::None) return FString();
    return Why==EDeny::Mass ? FString::Printf(TEXT("%s  \u00B7  +%.1f kg"),FReturnStores::Say(Why),Stores.Excess) : FString(FReturnStores::Say(Why));
}

void UReturnPack::Advance(float Dt,const FPackKeys& K,FReturnStores& Stores,const FPackScene& Scene)
{
    const uint32 Now=(K.bPick?KPick:0)|(K.bMenu?KMenu:0)|(K.bQuick?KQuick:0)|(K.bCancel?KCancel:0)|(K.bUp?KUp:0)|(K.bDown?KDown:0)|(K.bLeft?KLeft:0)|(K.bRight?KRight:0)
        |(K.bPrev?KPrev:0)|(K.bNext?KNext:0)|(K.bPack?KPack:0)|(K.bBelt?KBelt:0)|(K.bUse?KUse:0);
    const uint32 Hit=Now&~Was, Let=Was&~Now;
    Was=Now;
    bPadNow=K.bPad;
    if ((Told=FMath::Max(0.f,Told-Dt))<=0) { Why=EDeny::None; Note.Reset(); }
    Flash=FMath::Max(0.f,Flash-Dt);
    // Close the entire window in one press even when a menu, scan, belt picker or drag owns the pointer.
    if ((bOpen || bStation || bBench) && ((Hit&KPack) || ((Hit&KCancel) && K.bEscape)))
    {
        Hide();
        return;
    }
    if (!Scene.bAwake)
    {
        Hide();
        Wheel=0;
        return;
    }
    if (Inspected>=0)
    {
        if ((Hit&(KCancel|KMenu|KPick|KUse)) || !Stores.Items.IsValidIndex(Inspected)) Inspected=-1;
        return;
    }
    if (bBench)
    {
        // The fabricator's screen. A recipe is chosen by pointing and picking, or up and down on the pad, and that spends nothing. Only
        // the button asks the machine: for the chosen recipe, or for what lies in the tray. The key that opened it, the screen's own
        // key and Esc close it.
        if (Hit&(KCancel|KPack|KUse)) { bBench=bBenchDown=false; return; }
        if (Works.Tray>=0) BenchSel=Works.Tray;
        if (K.bPad)
        {
            if (Works.Tray>=0 && (Hit&(KUp|KDown))) Refuse(TEXT("COLLECT THE OUTPUT FIRST"));
            else if (Hit&KUp) BenchSel=FMath::Max(BenchSel-1,0);
            else if (Hit&KDown) BenchSel=FMath::Min(BenchSel+1,Button-1);
            BenchLit=Button;
            Cursor=Card(Button).GetCenter();
        }
        else
        {
            Cursor=FVector2D(FMath::Clamp(Cursor.X+K.Point.X*PointerSpeed,0.,1600.),FMath::Clamp(Cursor.Y+K.Point.Y*PointerSpeed,0.,900.));
            BenchLit=-1;
            for (int32 i=0;i<=Button;i++) if (Card(i).IsInside(Cursor)) BenchLit=i;
        }
        bBenchDown=BenchLit==Button && (Now&KPick);
        if ((Hit&KPick) && BenchLit>=0)
        {
            if (BenchLit<Button && Works.Tray>=0) Refuse(TEXT("COLLECT THE OUTPUT FIRST"));
            else if (BenchLit<Button) BenchSel=BenchLit;
            else { Told=0; BenchAsk=Works.Tray>=0 ? Button : BenchSel; BenchPicks++; }
        }
        return;
    }
    if (bStation)
    {
        // The filter's screen. What can be picked: a cassette or the spare tank in the cargo, the socket, the slot and the two
        // buttons. The pointer picks what it is on. The controller steps through the same things in that order. Each pick leaves one
        // request for the diver. The key that opened it, the screen's own key and Esc close it.
        if (Hit&(KCancel|KPack|KUse))
        {
            if (!(Hit&KCancel) || (Menu<0 && Carry<0)) bStation=bStationDown=false;
            Menu=Carry=-1;
            bStationDrag=false;
            return;
        }
        TArray<int32> Can;
        for (int32 i=0;i<Stores.Items.Num();i++)
        {
            const FReturnItem& I=Stores.Items[i];
            if (I.In==EStore::Suit && !I.bPending && (I.bTank || I.Made==int32(EMade::Cassette))) Can.Add(100+i);
        }
        for (int32 i=0;i<4;i++) Can.Add(i);
        const auto Place=[&Stores](int32 Which){ return Which>=100 ? Bin(Stores.Items[Which-100].X,Stores.Items[Which-100].Y,Stores.Items[Which-100].W,Stores.Items[Which-100].H) : Post(Which); };
        if (K.bPad && Menu<0)
        {
            if (Hit&(KUp|KLeft|KPrev)) StationAt--;
            if (Hit&(KDown|KRight|KNext)) StationAt++;
            StationAt=(StationAt%Can.Num()+Can.Num())%Can.Num();
            StationLit=Can[StationAt];
            Cursor=Place(StationLit).GetCenter();
        }
        else
        {
            Cursor=FVector2D(FMath::Clamp(Cursor.X+K.Point.X*PointerSpeed,0.,1600.),FMath::Clamp(Cursor.Y+K.Point.Y*PointerSpeed,0.,900.));
            StationLit=-1;
            for (int32 Which:Can) if (Place(Which).IsInside(Cursor)) StationLit=Which;
        }
        bStationDown=StationLit==3 && (Now&KPick);
        if (Menu>=0)
        {
            const int32 Item=Menu;
            switch (MenuAction(K.bPad,Hit))
            {
            case Equip: StationAsk=AskEquip; break;
            case Inspect: Inspected=Item; break;
            case TakeIt: DropCell=FIntPoint(-1,-1); StationAsk=AskOut; break;
            case Insert: StationItem=Item; StationAsk=AskSpare; break;
            case Install: StationItem=Item; StationAsk=AskFit; break;
            default: break;
            }
            return;
        }
        if (Carry>=0)
        {
            if ((Hit&KMenu) || K.bPad) { Carry=-1; bStationDrag=false; return; }
            const FReturnItem& I=Stores.Items[Carry];
            bStationDrag|=(Cursor-PressAt).SizeSquared()>36;
            const bool bOverCargo=Bin(0,0,FReturnStores::SuitW,FReturnStores::SuitH).IsInside(Cursor);
            // Snap the centre of the footprint to the pointer, including along the grid edges.
            DropCell=FIntPoint(FMath::Clamp(FMath::RoundToInt32((Cursor.X-55)/88.-I.W*.5),0,FReturnStores::SuitW-I.W),
                               FMath::Clamp(FMath::RoundToInt32((Cursor.Y-194)/88.-I.H*.5),0,FReturnStores::SuitH-I.H));
            if (Let&KPick)
            {
                if (I.In==EStore::Filter)
                {
                    if (bStationDrag && bOverCargo) StationAsk=AskOut;
                }
                else if (!I.bTank)
                {
                    if (bStationDrag && StationLit==0) { StationItem=Carry; StationAsk=AskFit; }
                }
                else if (StationLit==1 || (!bStationDrag && StationLit==100+Carry))
                {
                    StationItem=Carry;
                    StationAsk=AskSpare;
                }
                Carry=-1;
                bStationDrag=false;
            }
            return;
        }
        const bool bDocked=StationLit==1 && Feed.Slot;
        if ((Hit&KMenu) && !K.bPad && !bDocked && StationLit<100)
            for (int32 i=0;i<Stores.Items.Num();i++)
            {
                const FReturnItem& I=Stores.Items[i];
                if (I.In==EStore::Suit && !I.bPending && Bin(I.X,I.Y,I.W,I.H).IsInside(Cursor)) StationLit=100+i;
            }
        if ((Hit&KMenu) && (bDocked || StationLit>=100))
        {
            Menu=bDocked ? Stores.FilterTank() : StationLit-100;
            Acts.Reset();
            if (bDocked) { Acts.Add(Equip); Acts.Add(TakeIt); }
            else if (Stores.Items[Menu].bTank) Acts.Add(Insert);
            else if (Stores.Items[Menu].Made==int32(EMade::Cassette)) Acts.Add(Install);
            Acts.Add(Inspect);
            MenuAt=Cursor+FVector2D(10,6);
            Lit=K.bPad?0:-1;
        }
        else if ((Hit&KPick) && StationLit>=0)
        {
            StationPicks++;
            if (StationLit==0)
            {
                if (Feed.Fit>=0) StationAsk=AskLoose;
                else if (!Stores.Has(EMade::Cassette)) StationAsk=AskFit;
                else Tell(TEXT("INSTALL FROM SUIT CARGO"));
            }
            else if (StationLit==2) StationAsk=AskWorn;
            else if (StationLit==3) StationAsk=AskRefill;
            else if (StationLit==1 && !Feed.Slot) Refuse(TEXT("CHOOSE A TANK"));
            else if (K.bPad)
            {
                DropCell=FIntPoint(-1,-1);
                StationItem=StationLit-100;
                StationAsk=StationLit==1 ? AskOut : Stores.Items[StationItem].bTank ? AskSpare : AskFit;
            }
            else
            {
                Carry=StationLit==1 ? Stores.FilterTank() : StationLit-100;
                PressAt=Cursor;
                bStationDrag=false;
            }
        }
        return;
    }
    if (!bOpen)
    {
        // The belt in play: hold, point, release. Nothing is exchanged before the release, and Esc or B lets go of it.
        if (Wheel==0 && (Hit&KBelt)) { Wheel=1; Lean=0; Chosen=-1; }
        if (Wheel!=1) return;
        Lean=FMath::Clamp(Lean+float(K.Point.X),-3*WheelLean,3*WheelLean);
        if (FMath::Abs(K.Tilt)>.5f) Lean=FMath::Sign(K.Tilt)*2*WheelLean;
        Chosen=Lean<-WheelLean ? 0 : Lean>WheelLean ? 1 : -1;
        if (Hit&KCancel) { Wheel=0; Cancelled++; }
        else if (!(Now&KBelt))
        {
            Wheel=0;
            if (Chosen<0) Cancelled++;
            else if (Scene.bSprint) Refuse(EDeny::Sprint);
            else Ask(Stores.Equip(Chosen));
        }
        return;
    }
    if (!K.bPad) Cursor=FVector2D(FMath::Clamp(Cursor.X+K.Point.X*PointerSpeed,0.,1600.),FMath::Clamp(Cursor.Y+K.Point.Y*PointerSpeed,0.,900.));

    if (Probe==2)
    {
        // The scan runs by itself. Nothing else is taken up meanwhile, and Esc or the right button gives it up with nothing learned.
        if (!Wanted(Stores,ProbeItem,Scene.bLocker) || (Hit&(KCancel|KMenu))) { Quit(); return; }
        if ((Probed+=Dt/FMath::Max(ProbeTime,.05f))>=1)
        {
            const int32 Kind=Stores.Items[ProbeItem].Ore;
            Stores.Known[Kind]=true;
            Scanned++;
            Flashed=Kind;
            Flash=FlashTime;
            ProbeItem=-1;
            Probed=0;
            // Asked on the scanner, the next unidentified thing can be picked straight away, if there is one.
            Probe=0;
            for (int32 i=0;bProbeMore && i<Stores.Items.Num() && !Probe;i++) if (Wanted(Stores,i,Scene.bLocker)) Probe=1;
        }
        return;
    }

    if (Wheel==2)
    {
        if (K.bPad) { if (Hit&KLeft) Chosen=0; if (Hit&KRight) Chosen=1; }
        else { const FVector2D Off=Cursor-Hub; Chosen=Off.Size()>42 && Off.Size()<200 ? (Off.X<0?0:1) : -1; }
        if (Hit&(KCancel|KMenu)) { Wheel=0; Cancelled++; }
        else if (Hit&KPick)
        {
            Wheel=0;
            if (Chosen<0) Cancelled++; else Ask(Stores.Move(WheelItem,EStore::Belt,Chosen,0,Scene.bLocker));
        }
        return;
    }
    if (Menu>=0)
    {
        const int32 Item=Menu, Which=MenuAction(K.bPad,Hit);
        if (Which>=0) Do(Which,Item,Stores,Scene);
        return;
    }
    if (K.bPad)
    {
        if (Hit&KLeft) Step(-1,0,Scene.bLocker);
        if (Hit&KRight) Step(1,0,Scene.bLocker);
        if (Hit&KUp) Step(0,-1,Scene.bLocker);
        if (Hit&KDown) Step(0,1,Scene.bLocker);
        if (Hit&(KPrev|KNext))
        {
            // Bumpers: worn, cargo, hands, belt, and the locker while it is there.
            static const EStore Order[]={EStore::Worn,EStore::Suit,EStore::Hands,EStore::Belt,EStore::Locker};
            const int32 Count=Scene.bLocker?5:4;
            int32 i=0;
            while (i<Count && Order[i]!=Focus.S) i++;
            Focus.S=Order[(i+((Hit&KNext)?1:Count-1))%Count];
            Focus.Cell=FIntPoint(0,0);
        }
        if (Focus.S==EStore::Locker && !Scene.bLocker) { Focus.S=EStore::Suit; Focus.Cell=FIntPoint(0,0); }
        Cursor=Slot(Focus.S,Focus.Cell.X,Focus.Cell.Y).GetCenter();
    }

    EStore Here=EStore::Suit;
    FIntPoint C(0,0);
    const bool bOn=Under(Cursor,Scene.bLocker,Here,C);
    const int32 Over=bOn ? Stores.At(Here,C.X,C.Y) : -1;
    if (Probe==1)
    {
        // Choosing what to scan: only an unidentified thing answers the pick. Nothing is moved or opened meanwhile.
        if (Hit&(KCancel|KMenu)) Quit();
        else if ((Hit&KPick) && Wanted(Stores,Over,Scene.bLocker)) { Probe=2; ProbeItem=Over; Probed=0; Probes++; }
        return;
    }
    if (Hit&KCancel)
    {
        if (Carry>=0) { Carry=-1; Cancelled++; } else Hide();
        return;
    }
    if (Carry>=0)
    {
        if (Hit&KMenu) { Carry=-1; Cancelled++; }
        else if (K.bPad ? (Hit&KPick)!=0 : (Let&KPick)!=0)
        {
            FSpot To;
            const bool bAimed=Aim(Stores,Scene.bLocker,To);
            const int32 Item=Carry;
            const FReturnItem& I=Stores.Items[Item];
            Carry=-1;
            // Let go over nothing, or over its own place: it stays, and nothing is said.
            if (!bAimed || (To.S==I.In && To.Cell.X==I.X && (To.Cell.Y==I.Y || !FReturnStores::Grid(To.S)))) Cancelled++;
            else if (I.bTool && Scene.bSprint && (To.S==EStore::Hands || I.In==EStore::Hands)) Refuse(EDeny::Sprint);
            else Ask(Stores.Move(Item,To.S,To.Cell.X,To.Cell.Y,Scene.bLocker,Scene.bDry));
        }
        return;
    }
    if (Over<0) return;
    const FReturnItem& I=Stores.Items[Over];
    if (((Hit&KPick) && K.bCtrl) || (Hit&KQuick)) Ask(Stores.Quick(Over,Scene.bLocker));
    else if ((Hit&KPick) && K.bAlt)
    {
        List(Stores,Over,Scene.bLocker);
        if (Acts.Num()) Do(Acts[0],Over,Stores,Scene);
    }
    else if (Hit&KPick)
    {
        Carry=Over;
        Grab=FReturnStores::Grid(Here) && !K.bPad ? C-FIntPoint(I.X,I.Y) : FIntPoint(0,0);
        if (K.bPad && FReturnStores::Grid(Here)) Focus.Cell=FIntPoint(I.X,I.Y);
    }
    else if (Hit&KMenu)
    {
        List(Stores,Over,Scene.bLocker);
        if (Acts.Num()) { Menu=Over; MenuAt=Cursor+FVector2D(10,6); Lit=K.bPad?0:-1; }
    }
}

// ---------------------------------------------------------------------------------------------- drawing

FVector2D UReturnPack::Px(const FVector2D& At) const
{
    const FVector2D P=(Origin+At)*Scale;
    return FVector2D(FMath::RoundToDouble(P.X),FMath::RoundToDouble(P.Y));   // whole pixels, so every boundary is sharp at 720 lines too
}

void UReturnPack::Tile(UCanvas* To,const FBox2D& Box,const FLinearColor& Ink) const
{
    const FVector2D A=Px(Box.Min), B=Px(Box.Max);
    FCanvasTileItem Item(A,GWhiteTexture,B-A,Ink);
    Item.BlendMode=SE_BLEND_Translucent;
    To->DrawItem(Item);
}

void UReturnPack::Edge(UCanvas* To,const FBox2D& Box,const FLinearColor& Ink,float Wide) const
{
    const FVector2D A=Px(Box.Min), B=Px(Box.Max);
    const double W=FMath::Max(1.,FMath::RoundToDouble(Wide*Scale));
    for (const FBox2D& Side:{FBox2D(A,FVector2D(B.X,A.Y+W)),FBox2D(FVector2D(A.X,B.Y-W),B),FBox2D(A,FVector2D(A.X+W,B.Y)),FBox2D(FVector2D(B.X-W,A.Y),B)})
    {
        FCanvasTileItem Item(Side.Min,GWhiteTexture,Side.GetSize(),Ink);
        Item.BlendMode=SE_BLEND_Translucent;
        To->DrawItem(Item);
    }
}

void UReturnPack::Image(UCanvas* To,UTexture2D* Shown,const FBox2D& Box,const FBox2D& Part,const FLinearColor& Ink) const
{
    if (!Shown || !Shown->GetResource()) return;
    const FVector2D A=Px(Box.Min), B=Px(Box.Max);
    FCanvasTileItem Item(A,Shown->GetResource(),B-A,Part.Min,Part.Max,Ink);
    Item.BlendMode=SE_BLEND_Translucent;
    To->DrawItem(Item);
}

float UReturnPack::Words(UCanvas* To,const FString& Text,FVector2D At,float Size,const FLinearColor& Ink,float Align,bool bBold) const
{
    // Plain sans for every row (Layout for Fable). Sizes are pixels per em of the frame: 15 there is 12 px at 720 lines.
    const FSlateFontInfo Font=FCoreStyle::GetDefaultFontStyle(bBold?TEXT("Bold"):TEXT("Regular"),FMath::Max(Size*Scale*.75f,6.f));
    const double Long=FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text,Font).X;
    const FVector2D P=Px(At);
    FCanvasTextItem Item(FVector2D(FMath::RoundToDouble(P.X-Long*Align),P.Y),FText::FromString(Text),Font,Ink);
    Item.Font=Blank;
    To->DrawItem(Item);
    return float(Long/Scale);
}

void UReturnPack::Thing(UCanvas* To,const FReturnStores& Stores,const FReturnItem& I,const FBox2D& Box,float Strength,bool bLitres) const
{
    if (I.bPending)
    {
        // A place kept for the fragment the hand is reaching for. Nothing lies in it yet.
        Image(To,Icon(TEXT("Cell_Reserved")),Box,FBox2D(FVector2D(0,0),FVector2D(1,1)),FLinearColor(1,1,1,.5f*Strength));
        return;
    }
    // One uninterrupted backdrop for the whole footprint, the picture between the label and the tank's live litres.
    Tile(To,Box,FLinearColor(Bed.R,Bed.G,Bed.B,Bed.A*Strength));
    Edge(To,Box,FLinearColor(Rim.R,Rim.G,Rim.B,Strength));
    if (const FPlate* P=PlateOf(I.Picture))
    {
        const FBox2D Room(Box.Min+FVector2D(6,20),Box.Max-FVector2D(6,bLitres?22:6));
        const double Fit=FMath::Min(Room.GetSize().X/P->CW,Room.GetSize().Y/P->CH);
        const FVector2D Half(P->CW*Fit/2,P->CH*Fit/2);
        Image(To,Icon(I.Picture),FBox2D(Room.GetCenter()-Half,Room.GetCenter()+Half),
            FBox2D(FVector2D(P->X/P->W,P->Y/P->H),FVector2D((P->X+P->CW)/P->W,(P->Y+P->CH)/P->H)),FLinearColor(1,1,1,Strength));
    }
    if (I.Made>=0 && I.Feeds==0)   // a made ration has the picture of the one from the locker, above
    {
        // A made part, on its whole delivered canvas: one cell square for the medium, two side by side for the cassette.
        const FBox2D Room(Box.Min+FVector2D(4,18),Box.Max-FVector2D(4,2));
        const double Fit=FMath::Min(Room.GetSize().X/(I.W*320.),Room.GetSize().Y/320.);
        const FVector2D Half(I.W*160*Fit,160*Fit);
        Image(To,Icon(I.Made==0?TEXT("Fab_Medium"):TEXT("Fab_Cassette")),FBox2D(Room.GetCenter()-Half,Room.GetCenter()+Half),FBox2D(FVector2D(0,0),FVector2D(1,1)),FLinearColor(1,1,1,Strength));
    }
    if (I.Ore>=0)
    {
        // Its own picture once its kind is known. Until then its outline alone, dark on a lit cell (Art/Expedition/README.md, Identification).
        const bool bKnown=Stores.Known[I.Ore];
        const FBox2D Room(Box.Min+FVector2D(9,20),Box.Max-FVector2D(9,4));
        const double Side=FMath::Min(Room.GetSize().X,Room.GetSize().Y);
        const FBox2D Seen(Room.GetCenter()-FVector2D(Side/2),Room.GetCenter()+FVector2D(Side/2));
        if (!bKnown) Tile(To,FBox2D(Box.Min+FVector2D(4,19),Box.Max-FVector2D(4,3)),FLinearColor(Rim.R,Rim.G,Rim.B,.55f*Strength));
        Image(To,Icon(FReturnStores::OreIcon(EOre(I.Ore))),Seen,FBox2D(FVector2D(0,0),FVector2D(1,1)),bKnown?FLinearColor(1,1,1,Strength):FLinearColor(0,0,0,Strength));
        if (I.Ore==Flashed && Flash>0)
        {
            // Just identified by the scan in this screen: two flashes in the scanner's colour over every thing of the kind, dying away.
            const FLinearColor Cyan(FColor(0x60,0xF4,0xFF));
            const float Left=Flash/FMath::Max(FlashTime,.05f);
            Tile(To,Box,FLinearColor(Cyan.R,Cyan.G,Cyan.B,.7f*Strength*FMath::Abs(FMath::Sin(2*PI*Left))*FMath::Sqrt(Left)));
            Edge(To,Box,FLinearColor(Cyan.R,Cyan.G,Cyan.B,Strength*FMath::Min(1.f,2*Left)),2);
        }
    }
    Words(To,Stores.Label(I),Box.Min+FVector2D(6,2),15,FLinearColor(White.R,White.G,White.B,Strength),0,true);
    if (bLitres) Words(To,FString::Printf(TEXT("%d L"),FMath::CeilToInt32(I.Litres)),Box.Max-FVector2D(6,21),15,FLinearColor(1,1,1,Strength),1,true);
}

void UReturnPack::Cap(UCanvas* To,double& X,const FString& Key,bool bPad)
{
    // The delivered pictures are the keys of the approved screen. The pad's X is round, so the keyboard's X, and any other key that has
    // no picture, is drawn the way they are: a rounded white outline 30 high around the key's name in Plex Mono.
    static const TCHAR* Board[]={TEXT("Tab"),TEXT("Q"),TEXT("LMB"),TEXT("RMB"),TEXT("Esc"),TEXT("Ctrl"),TEXT("Alt"),TEXT("Enter")};
    static const TCHAR* Stick[]={TEXT("A"),TEXT("B"),TEXT("X"),TEXT("Y"),TEXT("LB"),TEXT("RB"),TEXT("RS"),TEXT("D_pad")};
    bool bPictured=false;
    if (bPad) { for (const TCHAR* K:Stick) bPictured|=Key==K; } else { for (const TCHAR* K:Board) bPictured|=Key==K; }
    if (UTexture2D* Mark=bPictured ? Icon(*(TEXT("Key_")+Key)) : nullptr)
    {
        const double Wide=30.*Mark->GetSizeX()/FMath::Max(Mark->GetSizeY(),1);
        Image(To,Mark,FBox2D(FVector2D(X,834),FVector2D(X+Wide,864)),FBox2D(FVector2D(0,0),FVector2D(1,1)),FLinearColor::White);
        X+=Wide+6;
        return;
    }
    const double Wide=FMath::Max(40.,16+Key.Len()*8.6), L=X+1, R=X+Wide-1, T=835, B=863, C=3.5;
    Path({{L+C,T},{R-C,T},{R,T+C},{R,B-C},{R-C,B},{L+C,B},{L,B-C},{L,T+C},{L+C,T}},1.3f,FLinearColor::White);
    Flush(To);
    Type(To,Key,FVector2D(X+Wide/2,855),16,FLinearColor::White,.5f);
    X+=Wide+6;
}

void UReturnPack::Hint(UCanvas* To,double& X,const FString& Key,const FString& Second,const TCHAR* Word,bool bPad)
{
    Cap(To,X,Key,bPad);
    if (!Second.IsEmpty()) Cap(To,X,Second,bPad);
    X+=4+Words(To,Word,FVector2D(X,838),19,Dim,0,true)+34;
}

void UReturnPack::Scan(UCanvas* To,const FString& Head,float Bar,UTexture2D* Picture,const FString& Name,const FLinearColor* Ink)
{
    // Bold sans, centred at 62% of the height and clear of the aim and of the notice above it (Art/Expedition/README.md, Identification):
    // 20 and 28 px at 1080 lines are 17 and 23 in this frame.
    const FLinearColor Cyan=Ink ? *Ink : FLinearColor(FColor(0x60,0xF4,0xFF));
    const auto Box=[](double L,double T,double R,double B){ return FBox2D(FVector2D(L,T),FVector2D(R,B)); };
    if (Bar>=0)
    {
        Tile(To,Box(650,554,950,604),FLinearColor(0,.006f,.01f,.6f));
        Words(To,Head,FVector2D(800,560),17,Cyan,.5f,true);
        Tile(To,Box(690,590,910,594),FLinearColor(Cyan.R*.22f,Cyan.G*.22f,Cyan.B*.22f,1));
        Tile(To,Box(690,590,690+220*FMath::Clamp(Bar,0.f,1.f),594),Cyan);
        return;
    }
    // Without a heading the strip begins at the picture, which stays where it is.
    Tile(To,Box(650,Head.IsEmpty()?580:554,950,688),FLinearColor(0,.006f,.01f,.6f));
    if (!Head.IsEmpty()) Words(To,Head,FVector2D(800,560),17,Cyan,.5f,true);
    Image(To,Picture,Box(770,588,830,648),Box(0,0,1,1),FLinearColor::White);
    Words(To,Name,FVector2D(800,652),23,Cyan,.5f,true);
}

void UReturnPack::Service(UCanvas* To,const FReturnStores& Stores,float Share)
{
    // What the manual repair takes (Art/Fabrication/README.md, Service): the two materials carried against their cost, shown as soon
    // as the damaged machine is aimed at (director, 19 December, 13:26). A material not yet identified is its silhouette, and its
    // count is amber until it is both known and enough. The repair is one press at the aim, so there is no button here: only the bar,
    // which fills over its three seconds. Share is negative before the press. Below the aim and the refusal notice, in the frame of
    // Draw, which has set the scale for this picture.
    const auto Box=[](double L,double T,double R,double B){ return FBox2D(FVector2D(L,T),FVector2D(R,B)); };
    const FLinearColor Ice(FColor(0x82,0xD5,0xFC)), Track(FColor(0x34,0x46,0x51));
    const double L=580, R1=1020, T=600;
    Tile(To,Box(L-20,T-14,R1+20,T+152),Panel);
    Edge(To,Box(L-20,T-14,R1+20,T+152),Rule);
    Words(To,TEXT("MANUAL REPAIR"),FVector2D(L,T-4),17,White,0,true);
    Tile(To,Box(L,T+22,L+42,T+25),Accent);
    const FReturnRecipe& R=FReturnStores::Repair();
    int32 Bay=0;
    for (int32 i=0;i<int32(EOre::Kinds) && Bay<2;i++)
    {
        if (R.Ore[i]<=0) continue;
        const FBox2D C=Box(L+Bay*226,T+38,L+Bay*226+214,T+118);
        Bay++;
        const bool bKnown=Stores.Known[i];
        const int32 Held=Stores.Count(EOre(i));
        Tile(To,C,Cell);
        Edge(To,C,Rule);
        if (!bKnown) Tile(To,FBox2D(C.Min+FVector2D(8,8),C.Min+FVector2D(72,72)),FLinearColor(Rim.R,Rim.G,Rim.B,.55f));
        Image(To,Icon(FReturnStores::OreIcon(EOre(i))),FBox2D(C.Min+FVector2D(10,10),C.Min+FVector2D(70,70)),Box(0,0,1,1),bKnown?FLinearColor::White:FLinearColor(0,0,0,1));
        Words(To,FString::Printf(TEXT("%d / %d"),Held,R.Ore[i]),FVector2D(C.Max.X-14,C.Min.Y+26),22,Held<R.Ore[i]||!bKnown?Accent:White,1,true);
    }
    Tile(To,Box(L,T+130,R1,T+138),Track);
    if (Share>0) Tile(To,Box(L,T+130,L+(R1-L)*FMath::Clamp(Share,0.f,1.f),T+138),Ice);
}

void UReturnPack::Fabricator(UCanvas* To,const FReturnStores& Stores,const FPackScene& Scene)
{
    // Art/Fabrication/README.md, Fabrication 03, in the equipment screen's own frame, colours and type: three panels, short amber rules
    // under the headings, dark cells with fine borders, the chosen recipe outlined. Only sections, names, counts and the button are
    // worded (director, 19 December, 08:45): what the machine is doing is shown by the bar, the button and the part itself.
    const auto Box=[](double L,double T,double R,double B){ return FBox2D(FVector2D(L,T),FVector2D(R,B)); };
    const auto Title=[this,To,&Box](const TCHAR* Text,double X)
    {
        Words(To,Text,FVector2D(X,136),23,White,0,true);
        Tile(To,Box(X,170,X+42,173),Accent);
    };
    const FBox2D Whole(FVector2D(0,0),FVector2D(1,1));
    const FLinearColor Ice(FColor(0x82,0xD5,0xFC)), Hot(FColor(0xB4,0xEB,0xFF)), Down(FColor(0x51,0xB8,0xEB)), Ink(FColor(0x05,0x24,0x3B)), Track(FColor(0x34,0x46,0x51));
    const auto Part=[this](int32 Which){ return Icon(Which==0?TEXT("Fab_Medium"):TEXT("Fab_Cassette")); };
    // A part on its delivered canvas, as large as fits: the cassette's is twice as wide as the medium's.
    const auto Show=[&](int32 Which,const FBox2D& Room,float Strength)
    {
        if (Which==int32(EMade::Ration))
        {
            // The ration's own approved picture, trimmed to what is drawn on it.
            if (const FPlate* P=PlateOf(TEXT("water")))
            {
                const double Fill=FMath::Min(Room.GetSize().X/P->CW,Room.GetSize().Y/P->CH);
                const FVector2D Middle(P->CW*Fill/2,P->CH*Fill/2);
                Image(To,Icon(TEXT("water")),FBox2D(Room.GetCenter()-Middle,Room.GetCenter()+Middle),
                    FBox2D(FVector2D(P->X/P->W,P->Y/P->H),FVector2D((P->X+P->CW)/P->W,(P->Y+P->CH)/P->H)),FLinearColor(1,1,1,Strength));
            }
            return;
        }
        const double Wide=Which?2:1, Fit=FMath::Min(Room.GetSize().X/Wide,Room.GetSize().Y);
        const FVector2D Half(Wide*Fit/2,Fit/2);
        Image(To,Part(Which),FBox2D(Room.GetCenter()-Half,Room.GetCenter()+Half),Whole,FLinearColor(1,1,1,Strength));
    };
    Tile(To,Box(-Origin.X,0,1600+Origin.X,900),FLinearColor(0,.004f,.008f,.66f));
    Words(To,TEXT("FABRICATOR"),FVector2D(36,38),34,White,0,true);
    Tile(To,Box(36,82,236,86),Accent);
    Tile(To,Box(32,106,520,798),Panel);
    Tile(To,Box(532,106,1050,798),Panel);
    Tile(To,Box(1062,106,1568,798),Panel);
    const bool bReady=Works.Tray>=0, bWorks=Works.Job>=0;
    const int32 Sel=FMath::Clamp(BenchSel,0,int32(EMade::Kinds)-1);

    Title(TEXT("RECIPES"),55);
    for (int32 i=0;i<int32(EMade::Kinds);i++)
    {
        const FReturnRecipe& R=FReturnStores::Recipe(EMade(i));
        const FBox2D C=Card(i);
        const bool bCan=!bReady && (Stores.Enough(R) || Works.Job==i);
        Tile(To,C,!bReady && i==Sel?Bed:Cell);
        Edge(To,C,bReady?Rule:i==Sel?Accent:BenchLit==i?Rim:Rule,!bReady && i==Sel?2:1);
        Show(i,FBox2D(C.Min+FVector2D(14,18),C.Min+FVector2D(134,92)),bCan?1:.45f);
        Words(To,R.Name,C.Min+FVector2D(154,30),20,bCan?White:Dim,0,true);
        Words(To,R.Seconds>0 ? FString::Printf(TEXT("%d seconds"),FMath::RoundToInt32(R.Seconds)) : FString(TEXT("Instant")),C.Min+FVector2D(154,62),16,Dim,0,true);
    }

    // What the chosen recipe takes. While the machine works on it, what it took.
    Title(TEXT("MATERIALS"),555);
    {
        const FReturnRecipe& R=FReturnStores::Recipe(EMade(Sel));
        const bool bUsed=Works.Job==Sel;
        double Y=194;
        const auto Line=[&](TFunctionRef<void(const FBox2D&)> Picture,const FString& Name,int32 Held,int32 Needed)
        {
            const FBox2D C=Box(555,Y,1027,Y+110);
            Tile(To,C,Cell);
            Edge(To,C,Rule);
            Picture(FBox2D(C.Min+FVector2D(14,14),C.Min+FVector2D(134,96)));
            Words(To,Name,C.Min+FVector2D(154,43),18,White,0,true);
            Words(To,bUsed ? FString::Printf(TEXT("%d used"),Needed) : FString::Printf(TEXT("%d / %d"),Held,Needed),FVector2D(C.Max.X-18,C.Min.Y+40),22,!bUsed && Held<Needed?Accent:White,1,true);
            Y+=122;
        };
        for (int32 o=0;o<int32(EOre::Kinds);o++)
        {
            if (R.Ore[o]<=0) continue;
            const bool bKnown=Stores.Known[o];
            Line([&](const FBox2D& Room)
            {
                const FBox2D Seen(Room.GetCenter()-FVector2D(41),Room.GetCenter()+FVector2D(41));
                if (!bKnown) Tile(To,Seen.ExpandBy(3),FLinearColor(Rim.R,Rim.G,Rim.B,.55f));
                Image(To,Icon(FReturnStores::OreIcon(EOre(o))),Seen,Whole,bKnown?FLinearColor::White:FLinearColor(0,0,0,1));
            },bKnown ? FString(FReturnStores::OreName(EOre(o))).ToUpper() : FString(TEXT("UNKNOWN")),Stores.Count(EOre(o)),R.Ore[o]);
        }
        for (int32 p=0;p<int32(EMade::Kinds);p++)
            if (R.Part[p]>0) Line([&](const FBox2D& Room){ Show(p,Room,1); },FString(FReturnStores::Recipe(EMade(p)).Name).ToUpper(),Stores.Has(EMade(p)),R.Part[p]);
    }

    // The one output: what lies in the tray, what the machine works on, or faintly what the chosen recipe would give. A finished part
    // stays there, outlined, until the pack can take it.
    Title(TEXT("OUTPUT"),1085);
    {
        const int32 Out=bReady ? Works.Tray : bWorks ? Works.Job : Sel;
        const float Done=bWorks ? FMath::Clamp(1-Works.Left/FMath::Max(Works.Time,.1f),0.f,1.f) : 0;
        const FBox2D C=Box(1085,194,1545,430);
        Tile(To,C,Cell);
        Edge(To,C,bReady?Ice:Rule,bReady?2:1);
        Show(Out,FBox2D(C.Min+FVector2D(70,24),C.Max-FVector2D(70,56)),bReady ? 1 : bWorks ? .3f+.5f*Done : .28f);
        Words(To,FString(FReturnStores::Recipe(EMade(Out)).Name),FVector2D(C.GetCenter().X,C.Max.Y-44),19,bReady||bWorks?White:Dim,.5f,true);
        if (bWorks && Works.Time>0)
        {
            Tile(To,Box(1085,452,1545,460),Track);
            Tile(To,Box(1085,452,1085+460*Done,460),Ice);
        }
        const bool bCan=bReady || (!bWorks && Stores.Enough(FReturnStores::Recipe(EMade(Sel))));
        const FBox2D B=Card(Button);
        const FLinearColor& Face=!bCan ? Ice : bBenchDown ? Down : BenchLit==Button && !bPadNow ? Hot : Ice;
        Tile(To,B,FLinearColor(Face.R,Face.G,Face.B,bCan?1:.38f));
        Words(To,bReady ? TEXT("Collect") : bWorks ? TEXT("Crafting\u2026") : TEXT("Craft"),FVector2D(B.GetCenter().X,B.Min.Y+17),22,Ink,.5f,true);
        // What the diver carries, as the equipment screen counts it: a part needs its cells and its weight there.
        Words(To,TEXT("SUIT CARGO"),FVector2D(1085,708),16,Dim,0,true);
        Words(To,FString::Printf(TEXT("%.1f / %.0f kg"),Stores.Load(),FReturnStores::SuitKg),FVector2D(1085,738),18,White,0,true);
        Words(To,FString::Printf(TEXT("%d FREE"),Stores.Free(EStore::Suit)),FVector2D(1545,740),16,Dim,1,true);
        Tile(To,Box(1085,768,1545,772),Rule);
        Tile(To,Box(1085,768,1085+460*FMath::Clamp(Stores.Load()/FReturnStores::SuitKg,0.f,1.f),772),Accent);
    }

    const FString None;
    double X=38;
    if (bPadNow)
    {
        Hint(To,X,TEXT("A"),None,bReady?TEXT("Collect"):TEXT("Craft"),true);
        if (!bReady) Hint(To,X,TEXT("D_pad"),None,TEXT("Recipe"),true);
        Hint(To,X,TEXT("B"),None,TEXT("Close"),true);
    }
    else
    {
        Hint(To,X,TEXT("LMB"),None,bReady?TEXT("Collect"):TEXT("Select"),false);
        Hint(To,X,TEXT("Esc"),None,TEXT("Close"),false);
    }
}

void UReturnPack::Filter(UCanvas* To,const FReturnStores& Stores,const FPackScene& Scene)
{
    // Reports/Step-06, Station (Filtration 04), in the equipment screen's own frame, colours and type, as the fabricator's screen is:
    // the suit's cargo without the equipment on the left, the filter on the right. Every figure is live.
    const auto Box=[](double L,double T,double R,double B){ return FBox2D(FVector2D(L,T),FVector2D(R,B)); };
    const auto Title=[this,To,&Box](const TCHAR* Text,double X)
    {
        Words(To,Text,FVector2D(X,136),23,White,0,true);
        Tile(To,Box(X,170,X+42,173),Accent);
    };
    const FBox2D Whole(FVector2D(0,0),FVector2D(1,1));
    const FLinearColor Ice(FColor(0x82,0xD5,0xFC)), Hot(FColor(0xB4,0xEB,0xFF)), Down(FColor(0x51,0xB8,0xEB)), Ink(FColor(0x05,0x24,0x3B)), Track(FColor(0x34,0x46,0x51)), Latch(FColor(0x81,0xFF,0xDC));
    const bool bPoint=!bPadNow;
    Tile(To,Box(-Origin.X,0,1600+Origin.X,900),FLinearColor(0,.004f,.008f,.66f));
    Words(To,TEXT("OXYGEN FILTER"),FVector2D(36,38),34,White,0,true);
    Tile(To,Box(36,82,236,86),Accent);
    Tile(To,Box(32,106,520,798),Panel);
    Tile(To,Box(532,106,1568,798),Panel);

    // The suit's cargo, cell for cell as the equipment screen holds it. What this screen can take is at full strength.
    Title(TEXT("SUIT CARGO"),55);
    for (int32 Y=0;Y<FReturnStores::SuitH;Y++)
        for (int32 X=0;X<FReturnStores::SuitW;X++)
        {
            const FBox2D B=Bin(X,Y);
            Tile(To,B,Cell);
            Edge(To,B,Rule);
        }
    for (int32 i=0;i<Stores.Items.Num();i++)
    {
        const FReturnItem& I=Stores.Items[i];
        if (I.In!=EStore::Suit) continue;
        const FBox2D B=Bin(I.X,I.Y,I.W,I.H);
        const bool bCan=!I.bPending && (I.bTank || I.Made==int32(EMade::Cassette));
        const bool bGone=(i==Carry && bStationDrag) || (i==FittingItem && Feed.Fit>=0);
        Thing(To,Stores,I,B,bGone?.3f:bCan?1:.55f,I.bTank);
        if (StationLit==100+i) Edge(To,B,Accent,2);
    }
    Words(To,FString::Printf(TEXT("%.1f / %.0f kg"),Stores.Load(),FReturnStores::SuitKg),FVector2D(55,738),18,White,0,true);
    Words(To,FString::Printf(TEXT("%d FREE"),Stores.Free(EStore::Suit)),FVector2D(497,740),16,Dim,1,true);
    Tile(To,Box(55,768,497,772),Rule);
    Tile(To,Box(55,768,55+442*FMath::Clamp(Stores.Load()/FReturnStores::SuitKg,0.f,1.f),772),Accent);

    // The filter: what is stored of what the store holds, what the cassette makes now and has left, then its two places.
    Title(TEXT("OXYGEN FILTER"),555);
    Words(To,FString::Printf(TEXT("RESERVE   %d / %d L"),FMath::Clamp(FMath::FloorToInt32(Feed.Stored+.001f),0,9999),FMath::RoundToInt32(Feed.StoredWhole)),FVector2D(555,198),30,White,0,true);
    Tile(To,Box(555,250,1545,258),Track);
    Tile(To,Box(555,250,555+990*FMath::Clamp(Feed.Stored/FMath::Max(Feed.StoredWhole,1.f),0.f,1.f),258),Ice);
    Words(To,FString::Printf(TEXT("Generation   %d L/s"),FMath::RoundToInt32(Feed.Rate)),FVector2D(555,276),18,Ice,0,true);
    Words(To,TEXT("CASSETTE"),FVector2D(555,338),16,Dim,0,true);
    Words(To,TEXT("TANK SLOT"),FVector2D(1060,338),16,Dim,0,true);
    {
        // The socket with its cassette: seated, grey once it is spent. A fitting slides the new one home and lights the five latch
        // marks, one for each 0.4 s (README, Face and timing). The same picture serves the old and the new cassette.
        const FBox2D C=Post(0);
        const bool bFits=Feed.Fit>=0, bSpent=Feed.Share<=0;
        Tile(To,C,Cell);
        Edge(To,C,StationLit==0&&bPoint?Rim:Rule);
        const float Slid=bFits ? FMath::SmoothStep(0.f,1.f,FMath::Min(1.f,Feed.Fit*1.6f)) : 1;
        const FVector2D Mid(C.GetCenter().X-120*(1-Slid),C.GetCenter().Y-37);
        const float Glow=bFits ? .35f+.65f*Slid : bSpent ? .32f : 1;
        Image(To,Icon(TEXT("Fab_Cassette")),FBox2D(Mid-FVector2D(144,72),Mid+FVector2D(144,72)),Whole,FLinearColor(Glow,Glow,Glow,bFits?.4f+.6f*Slid:1));
        const int32 Percent=bFits ? FMath::FloorToInt32(Feed.Fit*100) : Feed.Share;
        const int32 Latched=bFits ? Percent/20 : (Percent+19)/20;
        Words(To,FString::Printf(TEXT("%d%%"),Percent),FVector2D(C.GetCenter().X,C.Max.Y-90),19,White,.5f,true);
        for (int32 i=0;i<5;i++) Tile(To,Box(C.GetCenter().X-101+i*42,C.Max.Y-62,C.GetCenter().X-101+i*42+31,C.Max.Y-53),i<Latched?Latch:Track);
        Words(To,bFits ? FString(TEXT("Installing")) : FString(bSpent?TEXT("Replace"):TEXT("Online")),FVector2D(C.GetCenter().X,C.Max.Y-38),19,bSpent&&!bFits?Accent:White,.5f,true);
    }
    {
        // The tank here is owned by the filter.
        const FBox2D C=Post(1);
        Tile(To,C,Cell);
        Edge(To,C,Feed.Slot?Ice:StationLit==1&&bPoint?Rim:Rule,Feed.Slot?2:1);
        if (const FPlate* P=PlateOf(TEXT("tank")))
        {
            const double Fit=190/P->CH;
            const FVector2D Mid(C.GetCenter().X,C.GetCenter().Y-22), Half(P->CW*Fit/2,95);
            Image(To,Icon(TEXT("tank")),FBox2D(Mid-Half,Mid+Half),FBox2D(FVector2D(P->X/P->W,P->Y/P->H),FVector2D((P->X+P->CW)/P->W,(P->Y+P->CH)/P->H)),FLinearColor(1,1,1,Feed.Slot?1:.16f));
        }
        const float Holds=Feed.Holds;
        Words(To,!Feed.Slot ? FString(TEXT("Insert tank")) : FString::Printf(TEXT("Oxygen Tank   %d / %d L"),FMath::CeilToInt32(Holds),FMath::RoundToInt32(Feed.TankWhole)),FVector2D(C.GetCenter().X,C.Max.Y-38),19,Feed.Slot?White:Dim,.5f,true);
        if (Feed.Slot)
        {
            Tile(To,Box(C.Min.X+24,C.Max.Y-10,C.Max.X-24,C.Max.Y-6),Track);
            Tile(To,Box(C.Min.X+24,C.Max.Y-10,C.Min.X+24+(C.GetSize().X-48)*FMath::Clamp(Holds/FMath::Max(Feed.TankWhole,1.f),0.f,1.f),C.Max.Y-6),Ice);
        }
    }
    {
        const FBox2D B=Post(2);
        Tile(To,B,Bed);
        Edge(To,B,StationLit==2?Accent:Rim,StationLit==2?2:1);
        Words(To,TEXT("Use equipped tank"),FVector2D(B.GetCenter().X,B.Min.Y+19),20,!Feed.Slot && Stores.WornTank()>=0?White:Dim,.5f,true);
    }
    {
        // Blue like the fabricator's: full strength when a press would start or stop a transfer.
        const FBox2D B=Post(3);
        const float Holds=Feed.Holds;
        const bool bCan=Feed.bRuns || (Feed.Slot && Holds<Feed.TankWhole-.05f && Feed.Stored>=.05f);
        const FLinearColor& Face=!bCan ? Ice : bStationDown ? Down : StationLit==3 && bPoint ? Hot : Ice;
        Tile(To,B,FLinearColor(Face.R,Face.G,Face.B,bCan?1:.38f));
        if (StationLit==3 && !bPoint) Edge(To,B,Accent,2);
        Words(To,Feed.bRuns?TEXT("STOP"):TEXT("REFILL"),FVector2D(B.GetCenter().X,B.Min.Y+17),22,Ink,.5f,true);
    }
    if (!bPoint && StationLit>=0 && StationLit<2) Edge(To,Post(StationLit),Accent,2);
    if (bStationDrag && Stores.Items.IsValidIndex(Carry))
    {
        const FReturnItem& I=Stores.Items[Carry];
        const FVector2D Half(I.W*44.,I.H*44.);
        FBox2D Target(Cursor-Half,Cursor+Half);
        if (I.In==EStore::Filter && Bin(0,0,FReturnStores::SuitW,FReturnStores::SuitH).IsInside(Cursor))
        {
            Target=Bin(DropCell.X,DropCell.Y,I.W,I.H);
            Edge(To,Target,Stores.FilterDrop(DropCell)==EDeny::None?Good:Bad,3);
        }
        else if (!I.bTank) Edge(To,Post(0),Rim,3);
        else if (I.In==EStore::Suit) Edge(To,Post(1),Feed.Slot?Bad:Good,3);
        Thing(To,Stores,I,Target,.78f,true);
    }

    const FString None;
    double X=38;
    if (bPadNow)
    {
        Hint(To,X,TEXT("A"),None,TEXT("Select"),true);
        Hint(To,X,TEXT("D_pad"),None,TEXT("Choose"),true);
        Hint(To,X,TEXT("Y"),None,TEXT("Actions"),true);
        Hint(To,X,TEXT("B"),None,TEXT("Close"),true);
    }
    else
    {
        Hint(To,X,TEXT("LMB"),None,TEXT("Select / Drag"),false);
        Hint(To,X,TEXT("RMB"),None,TEXT("Actions"),false);
        Hint(To,X,TEXT("Esc"),None,TEXT("Close"),false);
    }
}

void UReturnPack::Draw(UCanvas* To,const FReturnStores& Stores,const FPackScene& Scene)
{
    Scale=(To->SizeY-Foot)/900.f;
    Origin=FVector2D((To->SizeX/Scale-1600)/2,0);
    Zoom=1;
    const auto Box=[](double L,double T,double R,double B){ return FBox2D(FVector2D(L,T),FVector2D(R,B)); };
    const auto Title=[this,To,&Box](const TCHAR* Text,double X)
    {
        Words(To,Text,FVector2D(X,136),23,White,0,true);
        Tile(To,Box(X,170,X+42,173),Accent);
    };
    if (bOpen)
    {
        Tile(To,Box(-Origin.X,0,1600+Origin.X,900),FLinearColor(0,.004f,.008f,.66f));
        Words(To,TEXT("EQUIPMENT"),FVector2D(36,38),34,White,0,true);
        Tile(To,Box(36,82,214,86),Accent);
        Tile(To,Box(32,106,370,798),Panel);
        Tile(To,Box(382,106,772,798),Panel);
        Tile(To,Box(786,106,1568,798),Panel);

        // Worn: the fitted assembly, the connected tank and the places later equipment will take. Only the tank can be disconnected in this trial.
        Title(TEXT("WORN"),55);
        const auto Fitted=[this,To,&Box](double X,double Y,const TCHAR* Name,const TCHAR* Shown)
        {
            const FBox2D B=Box(X,Y,X+138,Y+98);
            Tile(To,B,Shown?Bed:Cell);
            Edge(To,B,Shown?Rim:Rule);
            if (const FPlate* P=Shown?PlateOf(Shown):nullptr)
            {
                const double Fit=FMath::Min(126/P->CW,90/P->CH);
                const FVector2D Half(P->CW*Fit/2,P->CH*Fit/2);
                Image(To,Icon(Shown),FBox2D(B.GetCenter()-Half,B.GetCenter()+Half),FBox2D(FVector2D(P->X/P->W,P->Y/P->H),FVector2D((P->X+P->CW)/P->W,(P->Y+P->CH)/P->H)),FLinearColor::White);
            }
            else if (!Shown) Tile(To,FBox2D(B.GetCenter()-FVector2D(9,1),B.GetCenter()+FVector2D(9,1)),Dim);
            Words(To,Name,FVector2D(X,Y+103),15,Dim,0,true);
        };
        Fitted(54,194,TEXT("HELMET"),TEXT("helmet"));
        Fitted(207,194,TEXT("PRESSURE SUIT"),TEXT("suit"));
        Fitted(54,320,TEXT("OXYGEN TANK"),nullptr);
        Fitted(207,320,TEXT("BREATHING UNIT"),nullptr);
        Fitted(54,446,TEXT("THERMAL LINING"),nullptr);
        Fitted(207,446,TEXT("FINS"),nullptr);
        Fitted(54,572,TEXT("AUXILIARY"),nullptr);
        Fitted(207,572,TEXT("SUIT MODULE"),nullptr);
        Tile(To,Box(55,708,341,709),Rule);
        // Step 07 (Vitals 01): the five readings in one line, then what ails the diver, the two gravest by name and the count of the rest.
        Type(To,Readings,FVector2D(341,744),16,White,1);
        FString Ails=Conditions.Num() ? Conditions[0] : bRecovering ? FString(TEXT("HEALTH RECOVERING")) : FString(TEXT("NO CONDITIONS"));
        if (Conditions.Num()>1) Ails+=TEXT(" \u00B7 ")+Conditions[1];
        if (Conditions.Num()>2) Ails+=FString::Printf(TEXT(" +%d"),Conditions.Num()-2);
        Words(To,Ails,FVector2D(341,756),18,Conditions.Num() ? Accent : Good,1,true);

        // The grids and the single positions, then whatever lies in them.
        Title(TEXT("SUIT CARGO"),412);
        Title(Scene.bLocker?TEXT("SUPPLY LOCKER"):TEXT("NO CONTAINER IN REACH"),847);
        Words(To,TEXT("HANDS"),FVector2D(412,492),18,White,0,true);
        Words(To,TEXT("TOOL BELT"),FVector2D(537,492),18,White,0,true);
        Words(To,TEXT("01"),FVector2D(541,686),16,Accent,0,true);
        Words(To,TEXT("02"),FVector2D(649,686),16,Accent,0,true);
        EStore Here=EStore::Suit;
        FIntPoint C(0,0);
        const bool bOn=Menu<0 && Wheel==0 && Under(Cursor,Scene.bLocker,Here,C);
        const FLinearColor Scanner(FColor(0x60,0xF4,0xFF));   // the scanner's own colour, as under the aim
        for (EStore S:{EStore::Suit,EStore::Locker,EStore::Hands,EStore::Belt})
        {
            if (S==EStore::Locker && !Scene.bLocker) continue;
            const FIntPoint Room=FReturnStores::Size(S);
            for (int32 Y=0;Y<Room.Y;Y++)
                for (int32 X=0;X<Room.X;X++)
                {
                    const FBox2D B=Slot(S,X,Y);
                    Tile(To,B,Cell);
                    Edge(To,B,Rule);
                    if (bOn && Carry<0 && S==Here && X==C.X && Y==C.Y && Stores.At(S,X,Y)<0) Edge(To,B,Accent,2);
                }
        }
        for (int32 i=0;i<Stores.Items.Num();i++)
        {
            const FReturnItem& I=Stores.Items[i];
            if ((I.In==EStore::Locker && !Scene.bLocker) || I.In==EStore::Tray || I.In==EStore::Filter) continue;
            // A carried thing still lies where it was, held back until a drop is granted.
            // While a scan is being placed or runs, what it cannot be put on stands back.
            const bool bWanted=Probe==1 ? Wanted(Stores,i,Scene.bLocker) : i==ProbeItem;
            const bool bTool=Probe && I.bTool && !FCString::Strcmp(I.Name,TEXT("Scanner"));   // the scanner itself stays lit: it is what does it
            Thing(To,Stores,I,Of(I),i==Carry || (Probe && !bWanted && !bTool)?.35f:1,I.bTank);
            if (i==Carry) Image(To,Icon(TEXT("Cell_Reserved")),Of(I),FBox2D(FVector2D(0,0),FVector2D(1,1)),FLinearColor(1,1,1,.5f));
            else if (Probe) { if (bWanted) Edge(To,Of(I),Scanner,Probe==2 || (bOn && Stores.At(Here,C.X,C.Y)==i)?3:1); }
            else if ((bOn && Carry<0 && Stores.At(Here,C.X,C.Y)==i) || i==Menu) Edge(To,Of(I),Accent,2);
        }
        if (Probe==2 && Stores.Items.IsValidIndex(ProbeItem))
        {
            // The scan's bar, above the thing it is on and as wide, over whatever lies there.
            const FBox2D B=Of(Stores.Items[ProbeItem]);
            Tile(To,Box(B.Min.X-2,B.Min.Y-14,B.Max.X+2,B.Min.Y-2),FLinearColor(0,.006f,.01f,.9f));
            Tile(To,Box(B.Min.X,B.Min.Y-11,B.Max.X,B.Min.Y-5),FLinearColor(Scanner.R*.22f,Scanner.G*.22f,Scanner.B*.22f,1));
            Tile(To,Box(B.Min.X,B.Min.Y-11,B.Min.X+(B.Max.X-B.Min.X)*FMath::Clamp(Probed,0.f,1.f),B.Min.Y-5),Scanner);
        }
        Words(To,FString::Printf(TEXT("%.1f / %.0f kg"),Stores.Load(),FReturnStores::SuitKg),FVector2D(412,738),18,White,0,true);
        Words(To,FString::Printf(TEXT("%d FREE"),Stores.Free(EStore::Suit)),FVector2D(742,740),16,Dim,1,true);
        Tile(To,Box(412,768,742,772),Rule);
        Tile(To,Box(412,768,412+330*FMath::Clamp(Stores.Load()/FReturnStores::SuitKg,0.f,1.f),772),Accent);
        if (Scene.bLocker)
        {
            Words(To,FString::Printf(TEXT("%.1f / %.0f kg"),Stores.Mass(EStore::Locker),FReturnStores::LockerKg),FVector2D(847,738),18,White,0,true);
            Words(To,FString::Printf(TEXT("%d FREE"),Stores.Free(EStore::Locker)),FVector2D(1507,740),16,Dim,1,true);
            Tile(To,Box(847,768,1507,772),Rule);
            Tile(To,Box(847,768,847+660*FMath::Clamp(Stores.Mass(EStore::Locker)/FReturnStores::LockerKg,0.f,1.f),772),Accent);
        }

        // The thing in hand, under the pointer or asked about.
        const int32 Told1=Probe==2 ? ProbeItem : Carry>=0 ? Carry : Menu>=0 ? Menu : Wheel==2 ? WheelItem : bOn ? Stores.At(Here,C.X,C.Y) : -1;
        if (Told1>=0)
        {
            const FReturnItem& I=Stores.Items[Told1];
            Words(To,Stores.Full(I),FVector2D(848,626),24,White,0,true);
            Words(To,FString::Printf(TEXT("%d \u00D7 %d    /    %.1f kg"),I.W,I.H,I.Kg),FVector2D(1507,630),20,White,1,true);
            Words(To,I.bTank ? FString::Printf(TEXT("%s    /    %d L"),FReturnStores::Named(I.In),FMath::CeilToInt32(I.Litres)) : FString(FReturnStores::Named(I.In)),FVector2D(848,668),17,Dim);
        }
        // Where a carried thing would go: a check where it may, a cross and the plain reason where it may not.
        FSpot Aimed;
        FString Because;
        if (Aim(Stores,Scene.bLocker,Aimed))
        {
            const FReturnItem& I=Stores.Items[Carry];
            const bool bSwap=!FReturnStores::Grid(Aimed.S) && I.bTool && Aimed.S!=EStore::Worn;
            EDeny Deny=Stores.Can(Carry,Aimed.S,Aimed.Cell.X,Aimed.Cell.Y,bSwap?Stores.At(Aimed.S,Aimed.Cell.X,0):-1,Scene.bDry);
            if (I.bTank && (Aimed.S==EStore::Worn || (I.In==EStore::Worn && Stores.Spare()>=0 && Stores.At(Aimed.S,Aimed.Cell.X,Aimed.Cell.Y)==Stores.Spare()))) Deny=EDeny::None;
            const FBox2D Full=Slot(Aimed.S,Aimed.Cell.X,Aimed.Cell.Y,I.W,I.H);
            FBox2D Seen=Full;
            if (FReturnStores::Grid(Aimed.S))
            {
                const FBox2D Whole=Slot(Aimed.S,0,0,FReturnStores::Size(Aimed.S).X,FReturnStores::Size(Aimed.S).Y);
                Seen=FBox2D(FVector2D::Max(Full.Min,Whole.Min),FVector2D::Min(Full.Max,Whole.Max));
            }
            const bool bFree=Deny==EDeny::None;
            Tile(To,Seen,FLinearColor(bFree?Good.R:Bad.R,bFree?Good.G:Bad.G,bFree?Good.B:Bad.B,.2f));
            Edge(To,Seen,bFree?Good:Bad,2);
            Image(To,Icon(bFree?TEXT("Cell_Place"):TEXT("Cell_Blocked")),FBox2D(Seen.GetCenter()-FVector2D(Pitch/2),Seen.GetCenter()+FVector2D(Pitch/2)),FBox2D(FVector2D(0,0),FVector2D(1,1)),FLinearColor::White);
            if (!bFree) Because=Deny==EDeny::Mass ? FString::Printf(TEXT("%s  \u00B7  +%.1f kg"),FReturnStores::Say(Deny),(FReturnStores::Carried(Aimed.S)?Stores.Load()-FReturnStores::SuitKg:Stores.Mass(EStore::Locker)-FReturnStores::LockerKg)+I.Kg) : FString(FReturnStores::Say(Deny));
        }
        if (Because.IsEmpty()) Because=Said(Stores);
        if (!Because.IsEmpty())
        {
            Tile(To,Box(848,700,1507,730),Tone(.34f,.1f,.08f,.92f));
            Words(To,FString(TEXT("\u00D7   "))+Because,FVector2D(860,704),18,Bad,0,true);
        }
        if (Carry>=0)
        {
            const FReturnItem& I=Stores.Items[Carry];
            const FVector2D At=Cursor-FVector2D((Grab.X+.5)*Pitch,(Grab.Y+.5)*Pitch);
            Thing(To,Stores,I,FBox2D(At,At+FVector2D(I.W*Pitch,I.H*Pitch)),.88f,I.bTank);
        }

        // Quick transfer follows the item under the pointer.
        const TCHAR* QuickLabel=!Scene.bLocker ? TEXT("Put in cargo") : bOn && Here==EStore::Locker ? TEXT("Take") : TEXT("Stow");
        const FString None;
        double X=38;
        if (Probe)
        {
            // Placing a scan, or waiting on it: only what works now.
            if (Probe==1) Hint(To,X,bPadNow?TEXT("A"):TEXT("LMB"),None,TEXT("Scan item"),bPadNow);
            if (Probe==1 && bPadNow) Hint(To,X,TEXT("D_pad"),None,TEXT("Move"),true);
            Hint(To,X,bPadNow?TEXT("B"):TEXT("Esc"),None,TEXT("Cancel"),bPadNow);
        }
        else if (bPadNow)
        {
            Hint(To,X,TEXT("A"),None,Carry>=0?TEXT("Place"):TEXT("Pick up"),true);
            Hint(To,X,TEXT("D_pad"),None,TEXT("Move"),true);
            Hint(To,X,TEXT("LB"),TEXT("RB"),TEXT("Region"),true);
            Hint(To,X,TEXT("X"),None,QuickLabel,true);
            Hint(To,X,TEXT("Y"),None,TEXT("Actions"),true);
            Hint(To,X,TEXT("B"),None,TEXT("Cancel"),true);
        }
        else
        {
            Hint(To,X,TEXT("LMB"),None,TEXT("Drag"),false);
            Hint(To,X,TEXT("Ctrl"),TEXT("LMB"),QuickLabel,false);
            Hint(To,X,TEXT("Alt"),TEXT("LMB"),TEXT("First action"),false);
            Hint(To,X,TEXT("RMB"),None,TEXT("Actions"),false);
            Hint(To,X,TEXT("Esc"),None,TEXT("Cancel"),false);
        }

    }
    if (bBench) Fabricator(To,Stores,Scene);
    if (bStation) Filter(To,Stores,Scene);
    if ((bOpen || bStation) && Stores.Items.IsValidIndex(Inspected))
    {
        const FReturnItem& I=Stores.Items[Inspected];
        const TCHAR* Detail=I.bTank ? TEXT("Supplies oxygen underwater. Refill at the pod filter.") :
            I.bTool ? (!FCString::Strcmp(I.Name,TEXT("Scanner")) ? TEXT("Identifies samples in the field or in your cargo.") : TEXT("Lights the way while held. Holster it on your belt.")) :
            I.Ore>=0 ? (Stores.Known[I.Ore] ? TEXT("A sample recovered from the ice.") : TEXT("Use the field scanner to identify this sample.")) :
            I.Made==int32(EMade::Cassette) ? TEXT("Fit to the pod filter to restore oxygen production.") :
            I.Made==int32(EMade::Medium) ? TEXT("Filter material for assembling a fresh cassette.") :
            !FCString::Strcmp(I.Name,TEXT("Kit")) ? TEXT("Medical supplies for treating injuries.") :
            I.Feeds==2 ? (I.Made>=0 ? TEXT("Drinking water made from ice. One serving.") : TEXT("Sealed drinking water from the pod supplies. One serving.")) : TEXT("A sealed food ration from the pod supplies. One serving.");
        Tile(To,Box(0,0,1600,900),FLinearColor(0,0,0,.65f));
        Tile(To,Box(385,295,1215,605),Panel);
        Edge(To,Box(385,295,1215,605),Rule);
        Thing(To,Stores,I,Box(410,325,590,575),1,I.bTank);
        Words(To,Stores.Full(I),FVector2D(624,340),28,White,0,true);
        Words(To,FString::Printf(TEXT("%s    /    %d x %d    /    %.1f kg"),FReturnStores::Named(I.In),I.W,I.H,I.Kg),FVector2D(624,395),18,Dim);
        Words(To,Detail,FVector2D(624,450),17,White);
        Words(To,bPadNow?TEXT("A   Back"):TEXT("Click to return"),FVector2D(624,540),16,Accent);
    }
    if ((bOpen || bStation) && Menu>=0)
    {
        const FBox2D M=MenuBox();
        Tile(To,M,Tone(.075f,.095f,.115f,.98f));
        for (int32 i=0;i<Acts.Num();i++)
        {
            if (i==Lit) Tile(To,FBox2D(M.Min+FVector2D(0,Row*i),FVector2D(M.Max.X,M.Min.Y+Row*(i+1))),FLinearColor(Accent.R,Accent.G,Accent.B,.38f));
            Words(To,Act(Acts[i]),M.Min+FVector2D(14,Row*i+7),17,White,0,i==Lit);
        }
        Edge(To,M,Accent);
    }
    if (Wheel)
    {
        // The belt's two positions as the halves of a wheel. Only the half under the pointer is lit, and nothing is taken before the release.
        if (!bOpen || Wheel==2) Tile(To,Box(-Origin.X,0,1600+Origin.X,900),FLinearColor(0,0,0,bOpen?.5f:.35f));
        for (int32 Half:{0,1})
        {
            const FLinearColor Ink=Half==Chosen ? Tone(.4f,.33f,.22f) : Tone(.14f,.165f,.17f);
            const FVector2D Mid=Hub+FVector2D(Half?4:-4,0);
            for (int32 a=0;a<180;a+=6) Solid(Mid,Mid+Pen::Turn(float(Half?a:a+180))*190,Mid+Pen::Turn(float(Half?a+6:a+186))*190,Ink);
        }
        for (int32 a=0;a<360;a+=12) Solid(Hub,Hub+Pen::Turn(float(a))*42,Hub+Pen::Turn(float(a+12))*42,Tone(.02f,.025f,.03f));
        Flush(To);
        Words(To,TEXT("BELT"),Hub+FVector2D(0,-10),16,White,.5f,true);
        for (int32 Half:{0,1})
        {
            const FVector2D Mid=Hub+FVector2D(Half?110:-110,0);
            const int32 Tool=Stores.At(EStore::Belt,Half,0);
            Words(To,Half?TEXT("02"):TEXT("01"),Mid+FVector2D(0,-100),15,White,.5f,true);
            if (Tool>=0)
            {
                const FReturnItem& I=Stores.Items[Tool];
                if (const FPlate* P=PlateOf(I.Picture))
                {
                    const double Fit=140/P->CH;
                    Image(To,Icon(I.Picture),FBox2D(Mid-FVector2D(P->CW*Fit/2,70),Mid+FVector2D(P->CW*Fit/2,70)),FBox2D(FVector2D(P->X/P->W,P->Y/P->H),FVector2D((P->X+P->CW)/P->W,(P->Y+P->CH)/P->H)),FLinearColor::White);
                }
                Words(To,I.Label,Mid+FVector2D(0,68),16,White,.5f,true);
            }
            else Words(To,TEXT("EMPTY"),Mid+FVector2D(0,68),16,White,.5f,true);
        }
        if (Wheel==1)
        {
            // In play the release exchanges Hands with the position: it draws, holsters or swaps by what the two hold (director, 18 December).
            const int32 Hand=Stores.Held(), There=Chosen<0 ? -1 : Stores.At(EStore::Belt,Chosen,0);
            Words(To,FString::Printf(TEXT("IN HAND    %s"),Hand<0?TEXT("EMPTY"):Stores.Items[Hand].Label),Hub+FVector2D(0,-236),16,White,.5f,true);
            const TCHAR* Does=Chosen<0 ? TEXT("Point at a position") : Hand>=0 && There>=0 ? TEXT("Release to swap") : Hand>=0 ? TEXT("Release to holster") : There>=0 ? TEXT("Release to draw") : TEXT("Nothing to exchange");
            Words(To,FString::Printf(TEXT("%s    /    %s cancels"),Does,bPadNow?TEXT("B"):TEXT("Esc")),Hub+FVector2D(0,222),19,White,.5f,true);
        }
        else Words(To,bPadNow?TEXT("A places    /    B cancels"):TEXT("Click places    /    Esc cancels"),Hub+FVector2D(0,222),19,White,.5f,true);
    }
    if (!bOpen && !bBench && !bStation && bFoot)
    {
        // The controls that always work, in the inventory's own row and style with nothing behind them (director, 18 December). The left
        // button belongs to the tool in the hand, and to the wrist's pages, with the right one, while the wrist is raised.
        const FString None;
        double X=38;
        Hint(To,X,bPadNow?FString(TEXT("RS")):FootBelt,None,TEXT("Hold for belt"),bPadNow);
        Hint(To,X,bPadNow?FString(TEXT("View")):FootPack,None,TEXT("Inventory"),bPadNow);
        Hint(To,X,bPadNow?TEXT("LB"):TEXT("Q"),None,TEXT("Wrist monitor"),bPadNow);
        if (bFootWrist) Hint(To,X,bPadNow?TEXT("LT"):TEXT("LMB"),bPadNow?TEXT("RT"):TEXT("RMB"),TEXT("Flip page"),bPadNow);
        else if (FootTool) Hint(To,X,bPadNow?TEXT("RT"):TEXT("LMB"),None,FootTool==2?TEXT("Hold to scan"):TEXT("Toggle flashlight"),bPadNow);
    }
    if (!bOpen && Told>0)
    {
        // The one notice for every action the game refuses the player, once, under the aim: a swap at the belt, a fragment the pack
        // cannot take, a repair without its parts (EUROPA_ENTRENCHED.md, Universal error presentation).
        const FString Text=Said(Stores);
        // With the fabricator's screen open it stands in the output panel, under the button it answers.
        const double Mid=bBench?1315:bStation?1050:800, Y=bBench?552:bStation?736:520;
        Tile(To,Box(Mid-150,Y,Mid+150,Y+32),FLinearColor(.02f,.02f,.02f,.7f));
        Words(To,Text,FVector2D(Mid,Y+5),18,Bad,.5f,true);
    }
    if ((bOpen || bBench || bStation) && !bPadNow)
    {
        // The pointer is the screen's own: the game keeps the mouse, so the view is where it was when the screen closes.
        const FVector2D P=Cursor;
        Solid(P+FVector2D(-2,-3),P+FVector2D(-2,22),P+FVector2D(17,15),FLinearColor(0,0,0,1));
        Solid(P,P+FVector2D(0,17),P+FVector2D(12,12),FLinearColor(1,1,1,1));
        Flush(To);
    }
}
