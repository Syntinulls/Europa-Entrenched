#include "Haul.h"
#include "Body.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace
{
    // The deposits, re-placed (director, 19 December, 19:25): more of them, each cluster of one kind only, and no cluster within the lamp's
    // sight of another. The lamp reaches 21 m (AReturnDiver's Beam) and the swimmer's water is 22 m wide, so the clusters follow one
    // another outbound, 31 m apart from middle to middle and to either side by turns. In cm from the hatch, X outbound, Y right. The
    // first is the copper in sight of home, and what the first repairs need comes first: copper, iron, carbon. Wide is how far its
    // pieces lie from its middle, Count how many. The earlier four landmarks of mixed kinds are gone.
    // Loose ice is excepted from the lamp's sight (director, 22 December): its group lies between the first copper and the first iron, and
    // more is scattered along the whole route. The group keeps its place in this list, so that every draw by chance after it, and with it
    // every ore, its bed and its turn, stays as approved.
    struct FHaulMark { EOre Kind; double X,Y; int32 Count; double Wide; };
    const FHaulMark Marks[]={
        {EOre::Copper,1000,0,5,190},{EOre::Iron,4050,-600,5,190},{EOre::Carbon,6900,600,5,190},{EOre::Copper,9750,-600,5,190},
        {EOre::Ice,2550,300,4,110},{EOre::Iron,15450,-600,5,190},{EOre::Carbon,18300,600,5,190}};
    struct FHaulSpot { int32 Mark; EOre Kind; double X,Y; };   // Mark is INDEX_NONE for the scattered ice, X and Y from the hatch
    const TCHAR* Families[]={TEXT("Copper"),TEXT("Iron"),TEXT("Carbon"),TEXT("Ice")};
    const TCHAR Variants[]=TEXT("ABC");   // Art/Deposits, Deposits 10: three of every bed and of every sample
}
FString UReturnHaul::Named(const FReturnStores& Stores,EOre Kind)
{
    return Stores.Known[int32(Kind)] ? FString(FReturnStores::OreName(Kind)).ToUpper() : FString(TEXT("UNIDENTIFIED SAMPLE"));
}

UStaticMeshComponent* UReturnHaul::Put(UWorld* World,const TCHAR* Mesh,const FTransform& At,int32 How)
{
    AActor* Holder=World->SpawnActor<AActor>();
    auto* Shape=NewObject<UStaticMeshComponent>(Holder);
    Holder->SetRootComponent(Shape);
    Shape->SetStaticMesh(Art::Mesh(Mesh));
    Shape->SetMobility(EComponentMobility::Movable);
    Shape->SetCollisionProfileName(How==Solid ? TEXT("BlockAll") : TEXT("NoCollision"));
    if (How==Sighted)
    {
        // The aim, the lamp and the ceiling's own measure meet every slab of a landmark, however small. Only its large ones stop a swimmer.
        Shape->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Shape->SetCollisionResponseToAllChannels(ECR_Ignore);
        Shape->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    }
    Shape->SetVisibility(How!=Solid);
    Shape->SetCastShadow(How!=Solid);
    Shape->SetWorldTransform(At);
    Shape->RegisterComponent();
    return Shape;
}

// The swimmer cannot pass through a sample or a bed of rock (director, 22 December). Each is met by its own triangles, which art.py turns
// on. Only the body meets it: the aim, the scanner, the hand and the lamp's measure go on as before.
void UReturnHaul::Stop(UStaticMeshComponent* Shape,bool bOn)
{
    if (!Shape) return;
    Shape->SetCollisionResponseToChannel(ECC_Pawn,bOn ? ECR_Block : ECR_Ignore);
    Shape->SetCollisionEnabled(bOn ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
}

bool UReturnHaul::Ceiling(UWorld* World,double X,double Y,FVector& At,FVector& Out) const
{
    FHitResult Met;
    FCollisionQueryParams Query;
    Query.bTraceComplex=true;
    if (!World->LineTraceSingleByChannel(Met,FVector(X,Y,-450),FVector(X,Y,500),ECC_Visibility,Query)) return false;
    At=Met.ImpactPoint;
    Out=Met.ImpactNormal.Z<0 ? FVector(Met.ImpactNormal) : FVector(0,0,-1);
    return true;
}

void UReturnHaul::Begin(UWorld* World)
{
    Sea=World;
    // The four ice formations of the route are no longer placed (director, 18 December, 23:33): they read as smaller and finer than the
    // ice around them. The deposits lie on the crust itself, which is the ground here. Each cluster's pieces stand about its middle, turned
    // and unevenly spaced by chance, the same in every trial: 1.2 m or more from one to the next for the ores, whose rocks then run
    // together into one outcrop, and about as much for the loose ice.
    FRandomStream Lay(405);
    TArray<FHaulSpot> Spots;
    for (int32 m=0;m<UE_ARRAY_COUNT(Marks);m++)
    {
        // An ore cluster has one piece near its middle and the rest around it, so its rocks close into one outcrop and leave no ring
        // of rock about bare ice. The loose ice has no rock and stands in the ring alone.
        const int32 Middle=Marks[m].Kind!=EOre::Ice, Around=Marks[m].Count-Middle;
        const double First=Lay.FRandRange(0.f,float(2*PI));
        if (Middle) Spots.Add({m,Marks[m].Kind,Marks[m].X+Marks[m].Wide*Lay.FRandRange(-.15f,.15f),Marks[m].Y+Marks[m].Wide*Lay.FRandRange(-.15f,.15f)});
        for (int32 k=0;k<Around;k++)
        {
            const double Turned=First+k*2*PI/Around+Lay.FRandRange(-.12f,.12f), R=Marks[m].Wide*Lay.FRandRange(.85f,1.1f);
            Spots.Add({m,Marks[m].Kind,Marks[m].X+R*FMath::Cos(Turned),Marks[m].Y+R*FMath::Sin(Turned)});
        }
    }
    Clusters=UE_ARRAY_COUNT(Marks);
    // Loose ice scattered sparsely under the crust from the first cluster to the last (director, 22 December): one piece in every IceEvery
    // of the way out, anywhere over the width of the swimmer's water. A piece keeps clear of the ore clusters and of other ice. Of the
    // places drawn, the first on fairly level ice that a swimmer coming from the hatch can see is taken, or else the best of them.
    // Its own stream, and last in the list, so the clusters are drawn as before.
    FRandomStream Strew(407);
    const double Every=FMath::Max(double(IceEvery),100.);
    for (double From=Marks[0].X+IceFromOre;From+Every<=Marks[UE_ARRAY_COUNT(Marks)-1].X;From+=Every)
    {
        double Best=-1;
        FHaulSpot Pick={INDEX_NONE,EOre::Ice,0,0};
        for (int32 Try=0;Try<32 && Best<1.85;Try++)
        {
            const double X=From+Every*Strew.FRand(), Y=IceWide*Strew.FRandRange(-1.f,1.f);
            bool bClear=true;
            for (const FHaulMark& M:Marks) bClear&=M.Kind==EOre::Ice || FVector2D::Distance(FVector2D(X,Y),FVector2D(M.X,M.Y))>=IceFromOre;
            for (const FHaulSpot& S:Spots) bClear&=S.Kind!=EOre::Ice || FVector2D::Distance(FVector2D(X,Y),FVector2D(S.X,S.Y))>=IceApart;
            FVector On, Out;
            if (!bClear || !Ceiling(World,X,Y,On,Out)) continue;
            FHitResult Met;
            FCollisionQueryParams Query;
            Query.bTraceComplex=true;
            const bool bSeenFrom=!World->LineTraceSingleByChannel(Met,On+FVector(-300,0,-220),On+Out*12,ECC_Visibility,Query);
            const double Worth=-Out.Z+(bSeenFrom?1:0);   // how level the ice is, and whether nothing stands before it
            if (Worth<=Best) continue;
            Best=Worth;
            Pick.X=X;
            Pick.Y=Y;
        }
        if (Best>=0) Spots.Add(Pick);
        else UE_LOG(LogTemp,Warning,TEXT("P02 haul  no place for loose ice from %.0f to %.0f"),From,From+Every);
    }
    FRandomStream Dice(404);
    int32 Nth=0, Start=0;
    for (int32 i=0;i<Spots.Num();i++)
    {
        const FHaulSpot& S=Spots[i];
        FHaulPiece& P=Pieces.AddDefaulted_GetRef();
        P.Kind=S.Kind;
        P.Landmark=S.Mark;
        const bool bIce=S.Kind==EOre::Ice;
        const FString Family=Families[int32(S.Kind)];
        const double X=S.X, Y=S.Y;
        FVector On(X,Y,0), Out(0,0,-1);
        if (!Ceiling(World,X,Y,On,Out)) UE_LOG(LogTemp,Error,TEXT("P02 haul  no ice over the %s at %.0f %.0f"),*Family,X,Y);
        // Which of the three samples: by chance for the first of a cluster and in turn after it, so that every cluster shows all three.
        // Which of the three beds: by chance for each, whatever lies in it. The same in every trial, and so the same after gathering.
        Nth=i>0 && Spots[i-1].Mark==S.Mark ? Nth+1 : 0;
        if (!Nth) Start=Dice.RandRange(0,2);
        const FString Sample=FString::Printf(TEXT("Ore_%s_%c"),*Family,Variants[(Start+Nth)%3]);
        const FBox Size=Art::Mesh(*Sample)->GetBoundingBox();
        // Every piece is turned by chance about the way out of what it lies on, and the mineral again in its bed.
        const auto Turned=[&Dice](const FVector& Way){ return FRotationMatrix::MakeFromZX(Way,FVector::CrossProduct(Way,FRotator(0,Dice.FRandRange(0,360),0).Vector()).GetSafeNormal()).ToQuat(); };
        if (bIce)
        {
            // Loose ice lies on the ice itself, with no rock under it (director, 19 December, 19:56).
            P.Out=Out;
            P.At=On+Out*(-Size.Min.Z-IceSunk);
        }
        else
        {
            // The bed lies as the ice lies over its whole width, not as the one place over its middle does: two rings of the ceiling
            // are measured and a plane laid through them and the middle. The bed's origin lies on that plane, its root in the ice and
            // its face out in the water, at the size it was modelled. Where ice near the middle stands farther out than the divot
            // allows, the bed is moved out by the difference, so the mineral is never under ice.
            FVector Lie=Out;
            double Slope[2]={0,0}, Wide=0, Mean=0, Hollow=0, Bulge=0, Near=0;
            TArray<FVector,TInlineAllocator<16>> Found;
            for (int32 k=0;k<16;k++)
            {
                const double Angle=k*PI/4, R=k<8 ? BedReach : BedReach/2;
                FVector Ice, Way;
                if (!Ceiling(World,X+R*FMath::Cos(Angle),Y+R*FMath::Sin(Angle),Ice,Way)) break;
                Found.Add(Ice);
                Slope[0]+=(Ice.X-X)*(Ice.Z-On.Z);
                Slope[1]+=(Ice.Y-Y)*(Ice.Z-On.Z);
                Wide+=FMath::Square(Ice.X-X);
                Mean+=(Ice.Z-On.Z)/17;
            }
            FVector Base=On;
            if (Found.Num()==16)
            {
                Lie=FVector(Slope[0]/Wide,Slope[1]/Wide,-1).GetSafeNormal();
                Base.Z+=Mean;
            }
            Near=(On-Base)|Lie;
            for (int32 k=0;k<Found.Num();k++)
            {
                const double Stands=(Found[k]-Base)|Lie;
                Hollow=FMath::Max(Hollow,-Stands);
                Bulge=FMath::Max(Bulge,Stands);
                if (k>=8) Near=FMath::Max(Near,Stands);
            }
            const double Lift=FMath::Clamp(Near-BedClear,0.,double(BedLift));
            Base+=Lie*Lift;
            const FString Bed=FString::Printf(TEXT("Bed_%c"),Variants[Dice.RandRange(0,2)]);
            const FQuat Lain=Turned(Lie);
            P.Rock=Put(World,*Bed,FTransform(Lain,Base),Plain);
            // The swimmer alone meets the bed, not the aim or the lamp's measure. One channel of its own lets the checks ask whether
            // rock stands before a piece.
            P.Rock->SetCollisionResponseToAllChannels(ECR_Ignore);
            P.Rock->SetCollisionResponseToChannel(ECC_Destructible,ECR_Block);
            Stop(P.Rock.Get(),true);
            const FBox Rock=Art::Mesh(*Bed)->GetBoundingBox();
            P.Out=Lie;
            P.At=Base+Lie*(BedSeat-Size.Min.Z);
            UE_LOG(LogTemp,Display,TEXT("P02 haul  %s under the %s at landmark %d: %.0f x %.0f cm, %.0f cm in the ice and %.0f out, tipped %.0f degrees, ice drawn back %.0f and bulging %.0f cm at most, %.0f near the middle, moved out %.0f cm"),
                *Bed,*Family,S.Mark,Rock.GetSize().Y,Rock.GetSize().X,-Rock.Min.Z,Rock.Max.Z,FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Lie|Out,-1.,1.))),Hollow,Bulge,Near,Lift);
        }
        P.Radius=FMath::Max(Size.GetExtent().Size2D()*.75,8.);
        P.Loose=Put(World,*Sample,FTransform(Turned(P.Out),P.At),Plain);
        P.Loose->SetCollisionResponseToAllChannels(ECR_Ignore);
        Stop(P.Loose.Get(),true);
        UE_LOG(LogTemp,Display,TEXT("P02 haul  %s at landmark %d: %.0f %.0f %.0f, its middle %.0f cm out from the ice over its place%s, %.1f m from the hatch"),*Sample,P.Landmark,P.At.X,P.At.Y,P.At.Z,
            (P.At-On)|P.Out,bIce?TEXT(""):TEXT(", in its bed"),FVector::Dist(P.At,FVector(0,0,-117))/100);
    }
    auto* Holo=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/P02/Art/M_Scan.M_Scan"));
    auto* Beam=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/P02/Art/M_Ray.M_Ray"));
    if (!Holo || !Beam) UE_LOG(LogTemp,Fatal,TEXT("Missing M_Scan or M_Ray. Run Build-Unreal.ps1 -Step Art"));
    Glow=UMaterialInstanceDynamic::Create(Holo,this);
    Ray=UMaterialInstanceDynamic::Create(Beam,this);
    // The fan of light: one thin sheet from the scanner to the line it draws on the piece, given in world places every frame.
    AActor* Holder=World->SpawnActor<AActor>();
    Fan=NewObject<UProceduralMeshComponent>(Holder);
    Holder->SetRootComponent(Fan);
    Fan->SetCollisionProfileName(TEXT("NoCollision"));
    Fan->SetCastShadow(false);
    Fan->RegisterComponent();
    Fan->CreateMeshSection(0,{FVector::ZeroVector,FVector(1,0,0),FVector(0,1,0)},{0,1,2},{FVector::UpVector,FVector::UpVector,FVector::UpVector},
        {FVector2D(.5,0),FVector2D(0,1),FVector2D(1,1)},TArray<FColor>(),TArray<FProcMeshTangent>(),false);
    Fan->SetMaterial(0,Ray);
    Fan->SetVisibility(false);
    Restart();
}

void UReturnHaul::Restart()
{
    for (FHaulPiece& P:Pieces)
    {
        P.bTaken=false;
        if (P.Loose.IsValid()) P.Loose->SetVisibility(true);
        Stop(P.Loose.Get(),true);
    }
    Light(-1);
    Aimed=Scanning=Noticed=-1;
    Progress=Flash=Sweep=SayLeft=0;
    Scans=Notices=Taken=Refused=0;
    Say=EHaulSay::None;
    bNear=bSeen=bTook=bDone=bDenied=bNoticed=bActive=false;
    for (bool& B:bSaw) B=false;
    if (Fan) Fan->SetVisibility(false);
}

int32 UReturnHaul::Left(EOre Kind) const
{
    int32 Sum=0;
    for (const FHaulPiece& P:Pieces) Sum+=P.Kind==Kind && !P.bTaken;
    return Sum;
}

void UReturnHaul::Light(int32 Piece)
{
    if (Piece==Lit) return;
    if (Pieces.IsValidIndex(Lit) && Pieces[Lit].Loose.IsValid()) Pieces[Lit].Loose->SetOverlayMaterial(nullptr);
    Lit=Piece;
    if (Pieces.IsValidIndex(Lit) && Pieces[Lit].Loose.IsValid()) Pieces[Lit].Loose->SetOverlayMaterial(Glow);
}

void UReturnHaul::Shine(int32 Piece,float Strength)
{
    Light(Piece);
    Flash=1;
    FlashFrom=Strength;
}

void UReturnHaul::Advance(float Dt,const FHaulSight& S,FReturnStores& Stores)
{
    bTook=bDone=bDenied=bNoticed=bActive=false;
    UWorld* World=Sea.Get();
    // What the aim rests on: the nearest fragment it passes through, unless ice or the pod stands before it. One distance serves the
    // scanner and the hand (director, 19 December): what can be scanned or named can be taken, and nothing farther off answers at all.
    // A fragment farther off is only seen, for the log.
    Aimed=-1;
    double Best=S.Reach;
    if (S.bFree && World)
        for (int32 i=0;i<Pieces.Num();i++)
        {
            const FHaulPiece& P=Pieces[i];
            const FVector To=P.At-S.Eye;
            const double Along=To|S.Aim;
            if (P.bTaken || Along<=0 || Along>=SightReach || (To-S.Aim*Along).Size()>P.Radius+AimSlack) continue;
            FHitResult Met;
            FCollisionQueryParams Query;
            Query.bTraceComplex=true;
            if (World->LineTraceSingleByChannel(Met,S.Eye,P.At,ECC_Visibility,Query) && Met.Distance<To.Size()-P.Radius-12) continue;
            bSeen=true;
            bSaw[int32(P.Kind)]=true;
            if (Along>Best) continue;
            Aimed=i;
            Best=Along;
        }
    bNear=Aimed>=0;

    // Commit on the press so turning away during the hand animation cannot cancel a valid pickup.
    if (S.bUse && bNear)
    {
        FHaulPiece& P=Pieces[Aimed];
        int32 Item=-1;
        const EDeny Why=Stores.Reserve(P.Kind,Item);
        if (Why==EDeny::None)
        {
            Stores.Keep(Item);
            P.bTaken=true;
            if (P.Loose.IsValid()) P.Loose->SetVisibility(false);
            Stop(P.Loose.Get(),false);
            if (Lit==Aimed) Light(-1);
            if (Scanning==Aimed) { Scanning=-1; Progress=0; }
            Aimed=-1;
            bNear=false;
            Taken++;
            bTook=true;
            UE_LOG(LogTemp,Display,TEXT("P02 haul  took %s at landmark %d, %d of its kind left in the ice, %.1f kg carried"),Families[int32(P.Kind)],P.Landmark,Left(P.Kind),Stores.Load());
        }
        else
        {
            Refused++;
            bDenied=true;
            Say=Why==EDeny::Mass ? EHaulSay::TooHeavy : EHaulSay::NoRoom;
            SaidOf=P.Kind;
            SayLeft=RefusedFor;
            UE_LOG(LogTemp,Display,TEXT("P02 haul  refused %s: %s"),Families[int32(P.Kind)],FReturnStores::Say(Why));
        }
    }

    // The scanner. Held on an unknown piece its sweep fills. Let go, or turned away, it drains. A known piece is only named.
    const bool bOn=S.bScanner && Aimed>=0;
    const bool bOld=bOn && Stores.Known[int32(Pieces[Aimed].Kind)];
    const bool bKnown=bOld && bNear;
    if (!bKnown) Noticed=-1;
    else if (Noticed!=Aimed)
    {
        Noticed=Aimed;
        Notices++;
        bNoticed=true;                            // named and nothing more: no flash on a piece already known (director, 18 December, 23:33)
    }
    if (bOn && !bOld && S.bHold && (Scanning<0 || Scanning==Aimed))
    {
        Scanning=Aimed;
        bActive=true;
        Progress+=Dt/FMath::Max(ScanSmall,.05f);
        if (Progress>=1)
        {
            const EOre Kind=Pieces[Aimed].Kind;
            Stores.Known[int32(Kind)]=true;
            Scans++;
            bDone=true;
            Noticed=Aimed;                        // it has just been named
            Shine(Aimed,1);
            Say=EHaulSay::Complete;
            SaidOf=Kind;
            SayLeft=SaidFor;
            Scanning=-1;
            Progress=0;
            bActive=false;
            UE_LOG(LogTemp,Display,TEXT("P02 haul  scan complete: %s"),FReturnStores::OreName(Kind));
        }
    }
    else if (Scanning>=0 && (Progress-=Dt/FMath::Max(DrainTime,.05f))<=0)
    {
        Progress=0;
        Scanning=-1;
    }

    // What the visor says. A refusal or a finished scan stays for its time. Otherwise it follows the aim.
    if ((SayLeft=FMath::Max(0.f,SayLeft-Dt))<=0)
    {
        Say=Scanning>=0 ? EHaulSay::Scanning : bKnown ? EHaulSay::Known : bOn && !bOld ? EHaulSay::Hold : EHaulSay::None;
        if (Scanning>=0) SaidOf=Pieces[Scanning].Kind; else if (Aimed>=0) SaidOf=Pieces[Aimed].Kind;
    }
    else if (Scanning>=0 && Say!=EHaulSay::Scanning && S.bHold) { Say=EHaulSay::Scanning; SaidOf=Pieces[Scanning].Kind; SayLeft=0; }

    // The light. The line climbs the piece once along the diver's own upright, and the swept part stays lit behind it.
    Flash=FMath::Max(0.f,Flash-Dt/FMath::Max(FlashTime,.05f));
    const bool bSweeping=Scanning>=0 && Progress>0;
    if (bSweeping) Light(Scanning);
    else if (Flash<=0) Light(-1);
    if (Fan->IsVisible()!=bSweeping) Fan->SetVisibility(bSweeping);
    if (Lit<0) return;
    const FHaulPiece& P=Pieces[Lit];
    const double R=P.Radius;
    // One pass for the whole scan (GPT, 18 December, 19:39): the line, the end of the fan and the edge of what is revealed are the same place,
    // which is the progress itself. Let go, they run back together.
    const double Front=bSweeping ? -R+2*R*Progress : R;
    Glow->SetVectorParameterValue(TEXT("From"),FLinearColor(P.At));
    Glow->SetVectorParameterValue(TEXT("Axis"),FLinearColor(S.Up));
    Glow->SetVectorParameterValue(TEXT("Sweep"),FLinearColor(float(Front),float(Front),.6f,bSweeping?LineGlow:0.f));
    Glow->SetVectorParameterValue(TEXT("Levels"),FLinearColor(bSweeping?HoloGlow:0.f,Flash*Flash*FlashFrom*FlashGlow,0,0));
    Glow->SetVectorParameterValue(TEXT("Tint"),Tint);
    if (!bSweeping) return;
    // The line as a chord of the piece's round, seen from the eye, and the sheet from the scanner to its two ends.
    const FVector Across=FVector::CrossProduct(S.Up,(P.At-S.Eye).GetSafeNormal()).GetSafeNormal();
    const FVector Mid=P.At+S.Up*Front, Half=Across*(1.1*FMath::Sqrt(FMath::Max(R*R-Front*Front,1.)));   // a little past the round: M_Ray fades both sides to nothing and shows the end only on a surface
    const FVector Flat=FVector::CrossProduct(Half,Mid-S.Emitter).GetSafeNormal();
    Fan->UpdateMeshSection(0,{S.Emitter,Mid-Half,Mid+Half},{Flat,Flat,Flat},{FVector2D(.5,0),FVector2D(0,1),FVector2D(1,1)},TArray<FColor>(),TArray<FProcMeshTangent>());
    Ray->SetVectorParameterValue(TEXT("Tint"),Tint*RayGlow);
}
