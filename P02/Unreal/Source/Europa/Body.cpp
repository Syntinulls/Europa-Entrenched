#include "Body.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

UStaticMesh* Art::Mesh(const TCHAR* Name)
{
    auto* M=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/P02/Art/%s.%s"),Name,Name));
    if (!M) UE_LOG(LogTemp,Fatal,TEXT("Missing art %s. Run Build-Unreal.ps1 -Step Art"),Name);
    return M;
}

UMaterialInstanceDynamic* Art::Paint(UStaticMeshComponent* Shape,const TCHAR* Slot)
{
    const int32 Index=Shape->GetMaterialIndex(Slot);
    if (Index==INDEX_NONE) { UE_LOG(LogTemp,Error,TEXT("P02 art  no material %s on %s"),Slot,*GetNameSafe(Shape->GetStaticMesh())); return nullptr; }
    return Shape->CreateDynamicMaterialInstance(Index);
}

void UReturnPart::Pull(const FMatrix& By)
{
    if (By.Equals(Stretch,1e-5)) return;
    Stretch=By;
    for (int32 k=0;k<3;k++) SetCustomPrimitiveDataVector3(k*4,FVector(By.M[k][0]-(k==0),By.M[k][1]-(k==1),By.M[k][2]-(k==2)));
}

void UReturnBody::Build()
{
    TArray<uint8> Bytes;
    const FString File=FPaths::ProjectContentDir()/TEXT("P02Motion/Diver.clips");
    if (!FFileHelper::LoadFileToArray(Bytes,*File) || Bytes.Num()<60 || FMemory::Memcmp(Bytes.GetData(),"P02M",4))
        UE_LOG(LogTemp,Fatal,TEXT("Missing diver motion. Run Build-Unreal.ps1 -Step Art"));
    int32 At=4;
    const auto Take=[&Bytes,&At](void* Out,int32 Size)
    {
        if (At+Size>Bytes.Num()) UE_LOG(LogTemp,Fatal,TEXT("Diver.clips ends early"));
        FMemory::Memcpy(Out,Bytes.GetData()+At,Size);
        At+=Size;
    };
    const auto Word=[&Take]{ ANSICHAR Text[33]={}; Take(Text,32); return FString(ANSI_TO_TCHAR(Text)); };
    int32 Joints, Count;
    float Corner[12];
    Take(&Joints,4); Take(&Count,4); Take(Corner,48);
    // glTF counts pictures from the top, so the first corner is the upper left.
    for (int32 i=0;i<4;i++) Screen[i]=FVector(Corner[i*3],Corner[i*3+1],Corner[i*3+2]);
    for (int32 i=0;i<Joints;i++)
    {
        Names.Add(Word());
        if (Names[i]==TEXT("Lamp") || Names[i].EndsWith(TEXT("Hand_R")) || Names[i]==TEXT("Forearm_R") || Names[i]==TEXT("Bicep_R")) Right|=1u<<i;
        if (Names[i]==TEXT("WatchLED") || Names[i]==TEXT("Hand_L") || Names[i]==TEXT("Forearm_L") || Names[i]==TEXT("Bicep_L")) Left|=1u<<i;
    }
    TArray<float> Raw;   // place 3, turn 4, stretch 9 for each joint
    for (int32 i=0;i<Count;i++)
    {
        FPage& Page=Book.Add(Word());
        Take(&Page.Frames,4);
        Raw.SetNumUninitialized(Page.Frames*Joints*16);
        Take(Raw.GetData(),Raw.Num()*sizeof(float));
        Page.Joints.SetNum(Page.Frames*Joints);
        for (int32 k=0;k<Page.Joints.Num();k++)
        {
            const float* R=Raw.GetData()+k*16;
            FReturnJoint& J=Page.Joints[k];
            J.At=FVector3f(R[0],R[1],R[2]);
            J.Turn=FQuat4f(R[3],R[4],R[5],R[6]);
            FMemory::Memcpy(J.Stretch,R+7,sizeof(J.Stretch));
        }
    }

    const auto Make=[this](const TCHAR* Name,bool bView,bool bUnseen)
    {
        auto* P=NewObject<UReturnPart>(GetOwner());
        P->SetMobility(EComponentMobility::Movable);
        P->SetupAttachment(this);
        P->SetStaticMesh(Art::Mesh(*(FString(TEXT("Diver_"))+Name)));
        P->SetCollisionProfileName(TEXT("NoCollision"));
        P->SetCastShadow(false);
        // The legs and torso stand in the room, so the feet meet the deck. Arms and equipment are drawn by a camera of their own
        // and laid over the world (Visor.h). They also have their own lighting channel, out of the beam they hold.
        if (bView) { P->SetVisibleInSceneCaptureOnly(true); P->SetLightingChannels(false,true,false); }
        if (bUnseen) { P->SetOwnerNoSee(true); Unseen.Add(P); }
        P->RegisterComponent();
        return P;
    };
    const auto Piece=[this,&Make](const TCHAR* Name,const TCHAR* Joint,bool bUnseen=false)
    {
        const int32 Index=Names.IndexOfByKey(Joint);
        check(Index!=INDEX_NONE);
        const bool bArm=((Left|Right)&(1u<<Index))!=0;
        UReturnPart* P=Make(Name,bArm,bUnseen);
        Pieces.Add(P);
        Twins.Add(bArm ? Make(Name,false,true) : nullptr);
        Bound.Add(Index);
        return P;
    };
    for (const TCHAR* Name:{TEXT("Harness"),TEXT("Bicep_L"),TEXT("Forearm_L"),TEXT("Hand_L"),TEXT("WatchLED"),TEXT("Bicep_R"),TEXT("Forearm_R"),
        TEXT("Thigh_L"),TEXT("Shin_L"),TEXT("Boot_L"),TEXT("Fin_L"),TEXT("Thigh_R"),TEXT("Shin_R"),TEXT("Boot_R"),TEXT("Fin_R")}) Piece(Name,Name);
    Grip=Piece(TEXT("Hand_R"),TEXT("Hand_R"));
    Open=Piece(TEXT("Hand_R_Empty"),TEXT("Hand_R"));
    Lamp=Piece(TEXT("Lamp_Grip"),TEXT("Lamp"));
    // Step 03: the scanner shares the lamp's grip and its joint (Art/Equipment/Handling). Made here, among the arm's parts, so both sets of arms list it alike.
    if (LoadObject<UStaticMesh>(nullptr,TEXT("/Game/P02/Art/Diver_Scanner_Grip.Diver_Scanner_Grip"))) Scan=Piece(TEXT("Scanner_Grip"),TEXT("Lamp"));
    else UE_LOG(LogTemp,Error,TEXT("P02 art  missing Diver_Scanner_Grip. Run Build-Unreal.ps1 -Step Art"));
    Piece(TEXT("Wrist"),TEXT("Forearm_L"));
    Dial=Piece(TEXT("Screen"),TEXT("Forearm_L"));
    // The helmet surrounds the eye. Others see it, the wearer never does.
    for (const TCHAR* Name:{TEXT("Helmet"),TEXT("Faceplate")}) Piece(Name,Name,true);
    Piece(TEXT("Collar"),TEXT("Harness"),true);   // the seat the helmet closes on
    Monitor=Art::Paint(Dial,TEXT("screen"));
    if (UMaterialInstanceDynamic* M=Monitor)
    {
        M->SetVectorParameterValue(TEXT("Tint"),FLinearColor(.001f,.011f,.002f));   // unlit green phosphor
        M->SetScalarParameterValue(TEXT("Rough"),4);                                // a cabin lamp mirrored in the glass would hide the reading
    }
    Status=Art::Paint(Pieces[4],TEXT("Wrist_Status"));
    Lens=Art::Paint(Lamp,TEXT("strip"));
    // Four full charge marks. There is no battery in this trial, so they stay lit, at the softness of the approved picture.
    for (const TCHAR* Mark:{TEXT("Charge_1"),TEXT("Charge_2"),TEXT("Charge_3"),TEXT("Charge_4")})
        if (auto* M=Art::Paint(Lamp,Mark)) M->SetVectorParameterValue(TEXT("Glow"),FLinearColor(.28f,1,.76f)*.28f);
    // Both sets wear the same live materials, so a light or a reading is never set twice.
    for (int32 i=0;i<Pieces.Num();i++)
        if (Twins[i]) for (int32 k=0;k<Pieces[i]->GetNumMaterials();k++) Twins[i]->SetMaterial(k,Pieces[i]->GetMaterial(k));
    Empty(false);
}

float UReturnBody::Length(const TCHAR* Clip) const
{
    const FPage* Page=Book.Find(Clip);
    return Page ? (Page->Frames-1)/60.f : 0.f;
}

FReturnPose UReturnBody::Sample(const TCHAR* Clip,float Seconds,bool bLoop) const
{
    FReturnPose Out;
    const FPage* Page=Book.Find(Clip);
    if (!Page) { UE_LOG(LogTemp,Fatal,TEXT("No diver clip %s"),Clip); return Out; }
    const int32 Last=Page->Frames-1;
    float F=Seconds*60;
    if (bLoop) F=FMath::Fmod(FMath::Fmod(F,float(Last))+Last,float(Last));   // the last frame repeats the first
    F=FMath::Clamp(F,0.f,float(Last));
    const int32 A=FMath::Min(int32(F),Last-1);
    Out.Append(Page->Joints.GetData()+A*Names.Num(),Names.Num());
    FReturnPose Next;
    Next.Append(Page->Joints.GetData()+(A+1)*Names.Num(),Names.Num());
    Blend(Out,Next,F-A);
    return Out;
}

void UReturnBody::Blend(FReturnPose& Into,const FReturnPose& From,float Weight,uint32 Joints)
{
    if (Weight<=0) return;
    for (int32 i=0;i<Into.Num();i++)
    {
        if (!(Joints&(1u<<i))) continue;
        FReturnJoint& A=Into[i];
        const FReturnJoint& B=From[i];
        A.At=FMath::Lerp(A.At,B.At,Weight);
        A.Turn=FQuat4f::Slerp(A.Turn,B.Turn,Weight);
        for (int32 k=0;k<9;k++) A.Stretch[k]=FMath::Lerp(A.Stretch[k],B.Stretch[k],Weight);
    }
}

void UReturnBody::Move(FReturnPose& Pose,uint32 Joints,const FQuat& About,const FVector& Shift)
{
    const FQuat4f Q(About);
    for (int32 i=0;i<Pose.Num();i++)
    {
        if (!(Joints&(1u<<i))) continue;
        Pose[i].At=Q.RotateVector(Pose[i].At)+FVector3f(Shift);
        Pose[i].Turn=Q*Pose[i].Turn;
    }
}

void UReturnBody::Show(const FReturnPose& Suit,const FReturnPose& View)
{
    Shown=Suit;
    const auto Put=[](UReturnPart* P,const FReturnJoint& J)
    {
        FMatrix S=FMatrix::Identity;
        for (int32 Row=0;Row<3;Row++)
            for (int32 Column=0;Column<3;Column++) S.M[Row][Column]=J.Stretch[Column*3+Row];   // Unreal multiplies rows
        P->Pull(S);
        P->SetRelativeLocationAndRotation(FVector(J.At),FQuat(J.Turn));
    };
    for (int32 i=0;i<Pieces.Num();i++)
    {
        Put(Pieces[i],(Twins[i]?View:Suit)[Bound[i]]);
        if (Twins[i]) Put(Twins[i],Suit[Bound[i]]);
    }
}

FVector UReturnBody::Socket(const FReturnPose& Pose) const
{
    const FReturnJoint& Torso=Pose[Names.IndexOfByKey(TEXT("Harness"))];
    const FReturnJoint& Head=Pose[Names.IndexOfByKey(TEXT("Helmet"))];
    const FVector3f Neck=Torso.At+Torso.Turn.RotateVector(FVector3f(0,0,21.6f));   // 216 mm along the torso (Diver/Notes.md)
    return FVector(Head.Turn.UnrotateVector(Neck-Head.At));
}

double UReturnBody::Ankle(const FReturnPose& Pose) const
{
    return FMath::Min(Pose[Names.IndexOfByKey(TEXT("Boot_L"))].At.Z,Pose[Names.IndexOfByKey(TEXT("Boot_R"))].At.Z);
}

void UReturnBody::Crown(FReturnPose& Pose,float Shut) const
{
    const int32 H=Names.IndexOfByKey(TEXT("Helmet")), G=Names.IndexOfByKey(TEXT("Faceplate"));
    const FReturnPose Own=Sample(TEXT("Helmet_Seal"),Shut*Length(TEXT("Helmet_Seal")));
    Pose[H].At+=Pose[H].Turn.RotateVector(FVector3f(Socket(Pose)-Socket(Own)));   // blends between clips leave it up to a centimetre off
    const FQuat4f Shell=Own[H].Turn.Inverse();
    Pose[G].At=Pose[H].At+Pose[H].Turn.RotateVector(Shell.RotateVector(Own[G].At-Own[H].At));
    Pose[G].Turn=Pose[H].Turn*Shell*Own[G].Turn;
}

FVector UReturnBody::Shoulder(const FReturnPose& Pose,bool bRight) const
{
    const FReturnJoint& Torso=Pose[Names.IndexOfByKey(TEXT("Harness"))];
    return FVector(Torso.Turn.UnrotateVector(Pose[Names.IndexOfByKey(bRight?TEXT("Bicep_R"):TEXT("Bicep_L"))].At-Torso.At));
}

FVector UReturnBody::Shoulder(bool bRight) const
{
    const UReturnPart* Torso=Pieces[Bound.IndexOfByKey(Names.IndexOfByKey(TEXT("Harness")))];
    return Torso->GetComponentTransform().InverseTransformPosition(Where(bRight?TEXT("Bicep_R"):TEXT("Bicep_L"),true));
}

void UReturnBody::Join(FReturnPose& Pose,double Swing) const
{
    const FReturnPose Own=Sample(TEXT("Lamp_Grip"),0);
    const FReturnJoint& Torso=Pose[Names.IndexOfByKey(TEXT("Harness"))];
    for (bool bRight:{false,true})
    {
        // An arm taken from another clip than the torso is left up to a few centimetres off.
        const FVector At(Torso.At+Torso.Turn.RotateVector(FVector3f(Shoulder(Own,bRight))));
        const FQuat Turn=FRotator(bRight?-Swing:0.,0,0).Quaternion();
        Move(Pose,bRight?Right:Left,Turn,At-Turn.RotateVector(FVector(Pose[Names.IndexOfByKey(bRight?TEXT("Bicep_R"):TEXT("Bicep_L"))].At)));
    }
}

// The torso in eye space (Diver.clips): its pivot, and the high points around the neck, collar and shoulder straps.
namespace { const FVector3f Core(-7.5f,0,-24.4f), Rim[]={{1.5f,0,-19.7f},{5.8f,0,-15},{6,0,-21},{6.4f,-17,-18},{6.4f,17,-18},{0,-27,-18},{0,27,-18},{5.7f,0,-26}}; }

bool UReturnBody::Necked(const FTransform& Eye,double Wide,double High) const
{
    const FReturnJoint& Torso=Shown[Names.IndexOfByKey(TEXT("Harness"))];
    for (const FVector3f& P:Rim)
    {
        const FVector At=Eye.InverseTransformPosition(GetComponentTransform().TransformPosition(FVector(Torso.At+Torso.Turn.RotateVector(P-Core))));
        if (At.X>1 && FMath::Abs(At.Y)<At.X*Wide && FMath::Abs(At.Z)<At.X*High) return true;
    }
    return false;
}

double UReturnBody::Ajar() const
{
    const FQuat4f Shell=Shown[Names.IndexOfByKey(TEXT("Helmet"))].Turn, Glass=Shown[Names.IndexOfByKey(TEXT("Faceplate"))].Turn;
    const FReturnPose Closed=Sample(TEXT("Helmet_Seal"),Length(TEXT("Helmet_Seal")));
    const FQuat4f Rest=Closed[Names.IndexOfByKey(TEXT("Helmet"))].Turn.Inverse()*Closed[Names.IndexOfByKey(TEXT("Faceplate"))].Turn;
    return FMath::RadiansToDegrees(double((Shell.Inverse()*Glass).AngularDistance(Rest)));
}

double UReturnBody::Loosest(FString& Clip) const
{
    const FVector Rest=Socket(Sample(TEXT("Lamp_Grip"),0));
    double Most=0;
    for (const auto& Page:Book)
        for (int32 F=0;F<Page.Value.Frames;F++)
        {
            FReturnPose Pose;
            Pose.Append(Page.Value.Joints.GetData()+F*Names.Num(),Names.Num());
            const double Slip=FVector::Dist(Socket(Pose),Rest);
            if (Slip>Most) { Most=Slip; Clip=Page.Key; }
        }
    return Most;
}

TArray<UPrimitiveComponent*> UReturnBody::Worn() const
{
    TArray<UPrimitiveComponent*> Out;
    for (int32 i=0;i<Pieces.Num();i++) if ((Left|Right)&(1u<<Bound[i])) Out.Add(Pieces[i]);
    return Out;
}

void UReturnBody::Hold(int32 Tool)
{
    for (UReturnPart* P:{Lamp.Get(),Grip.Get(),Open.Get(),Scan.Get()})
    {
        if (!P) continue;
        const bool bShown=P==Open ? Tool==0 : P==Grip ? Tool!=0 : P==Lamp ? Tool==1 : Tool==2;
        P->SetVisibility(bShown);
        Twins[Pieces.IndexOfByKey(P)]->SetVisibility(bShown);
    }
}

bool UReturnBody::Glass(FVector (&Corners)[4]) const
{
    if (!Dial) return false;
    const FMatrix M=Dial->Placed();
    for (int32 i=0;i<4;i++) Corners[i]=M.TransformPosition(Screen[i]);
    return true;
}

FVector UReturnBody::Handle() const
{
    return Grip ? Grip->Bounds.Origin : GetComponentLocation();
}

FVector UReturnBody::Where(const TCHAR* Joint,bool bSuit) const
{
    const int32 i=Bound.IndexOfByKey(Names.IndexOfByKey(Joint));
    return i==INDEX_NONE ? GetComponentLocation() : (bSuit && Twins[i] ? Twins[i] : Pieces[i])->GetComponentLocation();
}
