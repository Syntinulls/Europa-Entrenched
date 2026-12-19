#include "Haul.h"
#include "Body.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace
{
    // The four landmarks, where each stands and what it holds, in cm from the hatch. X outbound, Y right (Art/Expedition/README.md, Ceiling
    // route: 10, 28, 68 and 74 m out, the band 9 m to the left and the spur 18 m to the right). The spur is drawn in to 9 m: the swimmer's
    // water ends 11 m to either side. The first three give 3 copper, 4 iron and 3 carbon. The practice seam is in sight of home, the band
    // and the spur lie beyond the recovery lamps.
    struct FHaulMark { const TCHAR* Mesh; double X,Y; };
    const FHaulMark Marks[]={{TEXT("Seam_Practice"),1000,0},{TEXT("Seam_Ridge"),2800,0},{TEXT("Seam_Band"),6800,-900},{TEXT("Seam_Spur"),7400,900}};
    // Each source sits on the ice crust around its landmark's place, at least 55 cm from the next. The formations themselves are not
    // placed any more (see Begin). The four ice samples lie loose beside the first group.
    struct FHaulSpot { int32 Mark; EOre Kind; double X,Y; };
    const FHaulSpot Spots[]={
        {0,EOre::Copper,-45,-10},{0,EOre::Iron,45,12},
        {0,EOre::Ice,-125,22},{0,EOre::Ice,-95,-26},{0,EOre::Ice,105,-24},{0,EOre::Ice,135,20},
        {1,EOre::Copper,-330,-40},{1,EOre::Iron,-120,45},{1,EOre::Copper,90,-35},{1,EOre::Iron,300,50},
        {2,EOre::Carbon,-300,-30},{2,EOre::Carbon,-100,35},{2,EOre::Carbon,100,-30},{2,EOre::Iron,300,30},
        {3,EOre::Copper,-40,-20},{3,EOre::Iron,70,22},{3,EOre::Carbon,180,-20},{3,EOre::Carbon,290,20}};   // the spur's slabs begin at its own place and run 3.8 m on
    const TCHAR* Families[]={TEXT("Copper"),TEXT("Iron"),TEXT("Carbon"),TEXT("Ice")};
    // Art/Expedition/Geology/README.md: the middle of each loose piece above the ice it sits on, cm. The ice samples rest on their own lowest point.
    const double Proud[]={7.42,8.59,6.03,0};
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
    // ice around them. The deposits keep their places and lie in their beds on the crust itself, which is the ground here.
    FRandomStream Dice(404);
    for (const FHaulSpot& S:Spots)
    {
        FHaulPiece& P=Pieces.AddDefaulted_GetRef();
        P.Kind=S.Kind;
        P.Landmark=S.Mark;
        const double X=Marks[S.Mark].X+S.X, Y=Marks[S.Mark].Y+S.Y;
        FVector On(X,Y,0), Out(0,0,-1);
        if (!Ceiling(World,X,Y,On,Out)) UE_LOG(LogTemp,Error,TEXT("P02 haul  no ice over the %s at %.0f %.0f"),Families[int32(S.Kind)],X,Y);
        // The pocket is modelled lying open upward. Here it opens the way out of the ice, turned about that by chance.
        const FVector Side=FVector::CrossProduct(Out,FRotator(0,Dice.FRandRange(0,360),0).Vector()).GetSafeNormal();
        const FQuat Turn=FRotationMatrix::MakeFromZX(Out,Side).ToQuat();
        const FString Family=Families[int32(S.Kind)];
        const bool bIce=S.Kind==EOre::Ice;
        if (!bIce) P.Bed=Put(World,*(TEXT("Ore_")+Family+TEXT("_Depleted")),FTransform(Turn,On),Plain);
        UStaticMesh* Mesh=Art::Mesh(*(TEXT("Ore_")+Family+TEXT("_Loose")));
        const FBox Size=Mesh->GetBoundingBox();
        P.At=On+Out*(bIce ? -Size.Min.Z : Proud[int32(S.Kind)]);
        P.Radius=FMath::Max(Size.GetExtent().Size2D()*.75,8.);
        P.Loose=Put(World,*(TEXT("Ore_")+Family+TEXT("_Loose")),FTransform(Turn,P.At),Plain);
        UE_LOG(LogTemp,Display,TEXT("P02 haul  %s at landmark %d: %.0f %.0f %.0f, %.1f m from the hatch"),*Family,S.Mark,P.At.X,P.At.Y,P.At.Z,FVector::Dist(P.At,FVector(0,0,-117))/100);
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
    }
    Light(-1);
    Aimed=Scanning=Reaching=Noticed=Reserved=-1;
    Progress=ReachAt=Flash=Sweep=SayLeft=0;
    Scans=Notices=Taken=Refused=Broken=0;
    Say=EHaulSay::None;
    bNear=bSeen=bBegan=bTook=bDone=bDenied=bNoticed=bActive=false;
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
    bBegan=bTook=bDone=bDenied=bNoticed=bActive=false;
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
            if (Along>Best) continue;
            Aimed=i;
            Best=Along;
        }
    bNear=Aimed>=0;

    // The hand. A reach already begun goes on while the fragment stays before the diver, and ends with it in the pack. Anything that
    // takes the diver's attention away breaks it off, and then nothing has changed. A second press meanwhile is not another reach.
    if (Reaching>=0)
    {
        const FVector To=Pieces[Reaching].At-S.Eye;
        if (!S.bFree || To.Size()>S.Reach+30 || (To.GetSafeNormal()|S.Aim)<.8)
        {
            Stores.Release(Reserved);
            Broken++;
            Reaching=Reserved=-1;
        }
        else if ((ReachAt+=Dt)>=GatherTime)
        {
            FHaulPiece& P=Pieces[Reaching];
            Stores.Keep(Reserved);
            P.bTaken=true;
            if (P.Loose.IsValid()) P.Loose->SetVisibility(false);
            if (Lit==Reaching) Light(-1);
            if (Scanning==Reaching) { Scanning=-1; Progress=0; }
            if (Aimed==Reaching) { Aimed=-1; bNear=false; }
            Taken++;
            bTook=true;
            UE_LOG(LogTemp,Display,TEXT("P02 haul  took %s at landmark %d, %d of its kind left in the ice, %.1f kg carried"),Families[int32(P.Kind)],P.Landmark,Left(P.Kind),Stores.Load());
            Reaching=Reserved=-1;
        }
    }
    else if (S.bUse && bNear)
    {
        const EDeny Why=Stores.Reserve(Pieces[Aimed].Kind,Reserved);
        if (Why==EDeny::None) { Reaching=Aimed; ReachAt=0; bBegan=true; }
        else
        {
            Refused++;
            bDenied=true;
            Say=Why==EDeny::Mass ? EHaulSay::TooHeavy : EHaulSay::NoRoom;
            SaidOf=Pieces[Aimed].Kind;
            SayLeft=RefusedFor;
            UE_LOG(LogTemp,Display,TEXT("P02 haul  refused %s: %s"),Families[int32(Pieces[Aimed].Kind)],FReturnStores::Say(Why));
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
