#include "Sea.h"
#include "Components/AudioComponent.h"
#include "Hash/CityHash.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Sound/SoundWaveProcedural.h"

namespace
{
    struct FSeaCorner { FVector P,N; };

    FString SeaFile(const FString& Name)
    {
        return FPaths::ProjectContentDir() / TEXT("Dive") / Name;
    }

    // Splits a convex polygon at an axis plane. Beyond receives the part outside that face of the box.
    void SeaSplit(const TArray<FSeaCorner>& In,int32 Axis,double Plane,double Sign,TArray<FSeaCorner>& Beyond,TArray<FSeaCorner>& Rest)
    {
        for (int32 i=0;i<In.Num();i++)
        {
            const FSeaCorner& A=In[i];
            const FSeaCorner& B=In[(i+1)%In.Num()];
            const double DA=Sign*(A.P[Axis]-Plane), DB=Sign*(B.P[Axis]-Plane);
            (DA>0?Beyond:Rest).Add(A);
            if ((DA>0)!=(DB>0))
            {
                const double T=DA/(DA-DB);
                const FSeaCorner M{FMath::Lerp(A.P,B.P,T),FMath::Lerp(A.N,B.N,T).GetSafeNormal()};
                Beyond.Add(M);
                Rest.Add(M);
            }
        }
    }
}

void USeaMesh::GetMeshId(FString& OutMeshId)
{
    uint64 Hash=GetNumSections();
    for (int32 i=0;i<GetNumSections();i++)
    {
        const FProcMeshSection* Section=GetProcMeshSection(i);
        if (!Section->bEnableCollision) continue;
        for (const FProcMeshVertex& Vertex:Section->ProcVertexBuffer)
            Hash=CityHash64WithSeed(reinterpret_cast<const char*>(&Vertex.Position),sizeof(Vertex.Position),Hash);
        Hash=CityHash64WithSeed(reinterpret_cast<const char*>(Section->ProcIndexBuffer.GetData()),Section->ProcIndexBuffer.Num()*Section->ProcIndexBuffer.GetTypeSize(),Hash);
    }
    OutMeshId=FString::Printf(TEXT("SEA_%016llX"),Hash);
}

void USeaMesh::Solidify()
{
    ClearCollisionConvexMeshes();   // the public call that rebuilds collision from the current sections
}

TArray<TObjectPtr<UMaterialInstanceDynamic>> Sea::Palette(UObject* Outer)
{
    auto* Base=LoadObject<UMaterial>(nullptr,TEXT("/Game/Surface/M_Dive.M_Dive"));
    if (!Base) UE_LOG(LogTemp,Fatal,TEXT("Run the material generation step before Play"));
    TArray<FString> Rows;
    FFileHelper::LoadFileToStringArray(Rows,*SeaFile(TEXT("palette.txt")));
    TArray<TObjectPtr<UMaterialInstanceDynamic>> Paint;
    for (const FString& Row:Rows)
    {
        TArray<FString> Fields;
        Row.ParseIntoArrayWS(Fields);
        if (Fields.Num()!=5) continue;
        auto* M=UMaterialInstanceDynamic::Create(Base,Outer);
        const FLinearColor Color=FLinearColor::FromSRGBColor(FColor::FromHex(Fields[1]));
        M->SetVectorParameterValue(TEXT("Tint"),Color);
        M->SetVectorParameterValue(TEXT("Glow"),Color*FCString::Atof(*Fields[2]));
        M->SetScalarParameterValue(TEXT("Metal"),FCString::Atof(*Fields[3]));
        M->SetScalarParameterValue(TEXT("Finish"),FCString::Atof(*Fields[4]));
        Paint.Add(M);
    }
    if (Paint.Num()<=Snow) UE_LOG(LogTemp,Fatal,TEXT("palette.txt is missing rows"));
    return Paint;
}

void Sea::Load(UProceduralMeshComponent* Mesh,const FString& Name,const TArray<TObjectPtr<UMaterialInstanceDynamic>>& Paint,bool bCollision,const FBox* Cut)
{
    TArray<uint8> Bytes;
    if (!FFileHelper::LoadFileToArray(Bytes,*SeaFile(Name+TEXT(".sea"))))
        UE_LOG(LogTemp,Fatal,TEXT("Missing model %s"),*Name);
    int32 Offset=0;
    TArray<FSeaCorner> Poly,Beyond,Rest;
    while (Offset+8<=Bytes.Num())
    {
        int32 Mat,Count;
        FMemory::Memcpy(&Mat,Bytes.GetData()+Offset,4);
        FMemory::Memcpy(&Count,Bytes.GetData()+Offset+4,4);
        Offset+=8;
        if (!Paint.IsValidIndex(Mat) || Count<=0 || Count>(Bytes.Num()-Offset)/72)
            UE_LOG(LogTemp,Fatal,TEXT("Bad model %s"),*Name);
        TArray<FVector> V,N;
        TArray<int32> I;
        V.Reserve(Count*3); N.Reserve(Count*3); I.Reserve(Count*3);
        const auto Emit=[&V,&N,&I](const TArray<FSeaCorner>& Fan)
        {
            for (int32 k=2;k<Fan.Num();k++)
                for (const FSeaCorner* C:{&Fan[0],&Fan[k-1],&Fan[k]})
                {
                    I.Add(V.Add(C->P));
                    N.Add(C->N);
                }
        };
        for (int32 T=0;T<Count;T++,Offset+=72)
        {
            float P[18];
            FMemory::Memcpy(P,Bytes.GetData()+Offset,72);
            Poly.Reset();
            FBox Bounds(ForceInit);
            for (int32 k=0;k<18;k+=6)
            {
                // Blender metres with +Y forward become Unreal centimetres with +X forward.
                Poly.Add({FVector(P[k+1]*100,P[k]*100,P[k+2]*100),FVector(P[k+4],P[k+3],P[k+5])});
                Bounds+=Poly.Last().P;
            }
            if (!Cut || !Cut->Intersect(Bounds))
            {
                Emit(Poly);
                continue;
            }
            for (int32 Axis=0;Axis<3;Axis++)
                for (double Sign:{-1.,1.})
                {
                    if (Poly.Num()<3) break;
                    Beyond.Reset(); Rest.Reset();
                    SeaSplit(Poly,Axis,Sign<0?Cut->Min[Axis]:Cut->Max[Axis],Sign,Beyond,Rest);
                    Emit(Beyond);
                    Poly=Rest;
                }
        }
        if (V.IsEmpty()) continue;
        const int32 Section=Mesh->GetNumSections();
        Mesh->CreateMeshSection(Section,V,I,N,TArray<FVector2D>(),TArray<FColor>(),TArray<FProcMeshTangent>(),false);
        Mesh->GetProcMeshSection(Section)->bEnableCollision=bCollision;
        Mesh->SetMaterial(Section,Paint[Mat]);
    }
}

void Sea::Box(UProceduralMeshComponent* Mesh,const FVector& Center,const FVector& Half,UMaterialInterface* Paint,bool bCollision,const FRotator& Turn)
{
    TArray<FVector> V,N;
    TArray<int32> I;
    const FQuat Q=Turn.Quaternion();
    static const double Corners[4][2]={{-1,-1},{1,-1},{1,1},{-1,1}};
    for (int32 Axis=0;Axis<3;Axis++)
        for (double Sign:{-1.,1.})
        {
            FVector Face=FVector::ZeroVector, U=FVector::ZeroVector, W=FVector::ZeroVector;
            Face[Axis]=Sign; U[(Axis+1)%3]=1; W[(Axis+2)%3]=1;
            const int32 Base=V.Num();
            for (const auto& C:Corners)
            {
                V.Add(Center+Q.RotateVector((Face+U*C[0]+W*C[1])*Half));
                N.Add(Q.RotateVector(Face));
            }
            I.Append({Base,Base+1,Base+2,Base,Base+2,Base+3});
        }
    const int32 Section=Mesh->GetNumSections();
    Mesh->CreateMeshSection(Section,V,I,N,TArray<FVector2D>(),TArray<FColor>(),TArray<FProcMeshTangent>(),false);
    Mesh->GetProcMeshSection(Section)->bEnableCollision=bCollision;
    Mesh->SetMaterial(Section,Paint);
}

UAudioComponent* Sea::Play(AActor* Owner,const FString& Name,bool bLoop,const FVector& Position)
{
    // forge.py writes canonical 44-byte PCM headers and signed 16-bit mono samples at 32 kHz.
    TArray<uint8> Data;
    if (!FFileHelper::LoadFileToArray(Data,*SeaFile(Name+TEXT(".wav"))) || Data.Num()<=44)
        UE_LOG(LogTemp,Fatal,TEXT("Missing audio %s"),*Name);
    auto* W=NewObject<USoundWaveProcedural>();
    W->SetSampleRate(32000);
    W->NumChannels=1;
    W->Duration=bLoop ? INDEFINITELY_LOOPING_DURATION : (Data.Num()-44)/64000.f;
    W->bLooping=false;
    W->QueueAudio(Data.GetData()+44,Data.Num()-44);
    if (bLoop)
    {
        W->OnSoundWaveProceduralUnderflow.BindLambda([PCM=MoveTemp(Data)](USoundWaveProcedural* S,int32)
        {
            S->QueueAudio(PCM.GetData()+44,PCM.Num()-44);
        });
    }
    auto* A=NewObject<UAudioComponent>(Owner);
    A->bAutoActivate=false;
    A->bAutoDestroy=!bLoop;
    A->bAllowSpatialization=!bLoop;
    if (!bLoop)
    {
        A->bOverrideAttenuation=true;
        A->AttenuationOverrides.bSpatialize=true;
        A->AttenuationOverrides.AttenuationShapeExtents=FVector(1000);
        A->AttenuationOverrides.FalloffDistance=2500;
    }
    A->RegisterComponent();
    A->SetWorldLocation(Position);
    A->SetSound(W);
    A->Play();
    return A;
}
