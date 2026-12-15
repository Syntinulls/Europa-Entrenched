#include "Dive.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/Canvas.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/Material.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "UnrealClient.h"

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, Europa, "Europa");

static FString DiveFile(const FString& Name)
{
    return FPaths::ProjectContentDir() / TEXT("Dive") / Name;
}
ADiveMode::ADiveMode()
{
    DefaultPawnClass=ADiver::StaticClass();
    HUDClass=ADiveHUD::StaticClass();
}
void ADiveHUD::DrawHUD()
{
    Super::DrawHUD();
    if (auto* D=Cast<ADiver>(GetOwningPawn()))
    {
        const FString Message=D->Caption();
        if (Message.IsEmpty()) return;
        float W,H;
        GetTextSize(Message,W,H,nullptr,1.15f);
        const float Scale=FMath::Min(1.f,(Canvas->SizeX-60.f)/FMath::Max(W,1.f));
        DrawRect(FLinearColor(.002f,.01f,.02f,.76f),18,17,W*Scale+24,H*Scale+16);
        DrawText(Message,FLinearColor(.68f,.96f,1),30,25,nullptr,1.15f*Scale);
    }
}
ADiver::ADiver()
{
    PrimaryActorTick.bCanEverTick=true;
    auto* Body=CreateDefaultSubobject<USphereComponent>(TEXT("Suit"));
    Body->InitSphereRadius(26);
    Body->SetCollisionProfileName(TEXT("Pawn"));
    SetRootComponent(Body);
    Eye=CreateDefaultSubobject<UCameraComponent>(TEXT("Visor"));
    Eye->SetupAttachment(Body);
    Eye->SetFieldOfView(105.f);
    Beam=CreateDefaultSubobject<USpotLightComponent>(TEXT("Lamp"));
    Beam->SetupAttachment(Eye);
    Beam->SetRelativeLocation(FVector(0,14,-12));
    Beam->SetOuterConeAngle(24);
    Beam->SetInnerConeAngle(9);
    Beam->SetAttenuationRadius(2100);
    Beam->SetLightColor(FLinearColor(.72f,.94f,1));
    Beam->SetCastShadows(true);
    Beam->SetVolumetricScatteringIntensity(.35f);
}

UProceduralMeshComponent* ADiver::Model(const FString& Name, bool Collision, USceneComponent* Parent)
{
    // Independent actors keep terrain stationary and make each region disposable.
    AActor* OwnerActor=Parent ? Parent->GetOwner() : GetWorld()->SpawnActor<AActor>();
    auto* Mesh=NewObject<UProceduralMeshComponent>(OwnerActor);
    if (Parent) Mesh->SetupAttachment(Parent);
    else OwnerActor->SetRootComponent(Mesh);
    Mesh->SetCollisionProfileName(Collision ? TEXT("BlockAll") : TEXT("NoCollision"));
    Mesh->bUseComplexAsSimpleCollision=true;
    Mesh->bUseAsyncCooking=Time>0;
    Mesh->RegisterComponent();
    TArray<uint8> Bytes;
    if (!FFileHelper::LoadFileToArray(Bytes,*DiveFile(Name+TEXT(".sea"))))
        UE_LOG(LogTemp,Fatal,TEXT("Missing model %s"),*Name);
    int32 Offset=0, Section=0;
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
        for (int32 k=0;k<Count*3;k++,Offset+=24)
        {
            float P[6];
            FMemory::Memcpy(P,Bytes.GetData()+Offset,24);
            V.Emplace(P[1]*100,P[0]*100,P[2]*100);
            N.Emplace(P[4],P[3],P[5]);
            I.Add(k);
        }
        Mesh->CreateMeshSection(Section,V,I,N,TArray<FVector2D>(),TArray<FColor>(),TArray<FProcMeshTangent>(),Collision);
        Mesh->SetMaterial(Section++,Paint[Mat]);
    }
    return Mesh;
}

UAudioComponent* ADiver::Play(const FString& Name,bool Loop,FVector Position)
{
    // forge.py writes canonical 44-byte PCM headers and signed 16-bit mono samples.
    TArray<uint8> Data;
    if (!FFileHelper::LoadFileToArray(Data,*DiveFile(Name+TEXT(".wav"))) || Data.Num()<=44)
        UE_LOG(LogTemp,Fatal,TEXT("Missing audio %s"),*Name);
    auto* W=NewObject<USoundWaveProcedural>();
    W->SetSampleRate(32000);
    W->NumChannels=1;
    W->Duration=Loop ? INDEFINITELY_LOOPING_DURATION : (Data.Num()-44)/64000.f;
    W->bLooping=false;
    W->QueueAudio(Data.GetData()+44,Data.Num()-44);
    if (Loop)
    {
        W->OnSoundWaveProceduralUnderflow.BindLambda([PCM=MoveTemp(Data)](USoundWaveProcedural* S,int32)
        {
            S->QueueAudio(PCM.GetData()+44,PCM.Num()-44);
        });
    }
    auto* A=NewObject<UAudioComponent>(this);
    A->bAutoActivate=false;
    A->bAutoDestroy=!Loop;
    A->bAllowSpatialization=!Loop;
    if (!Loop)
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

void ADiver::BeginPlay()
{
    Super::BeginPlay();
    auto* Base=LoadObject<UMaterial>(nullptr,TEXT("/Game/Surface/M_Dive.M_Dive"));
    if (!Base) UE_LOG(LogTemp,Fatal,TEXT("Run the material generation step before Play"));
    TArray<FString> Rows;
    FFileHelper::LoadFileToStringArray(Rows,*DiveFile(TEXT("palette.txt")));
    for (auto& Row:Rows)
    {
        TArray<FString> Fields;
        Row.ParseIntoArrayWS(Fields);
        if (Fields.Num()!=5) continue;
        auto* M=UMaterialInstanceDynamic::Create(Base,this);
        const auto Color=FLinearColor::FromSRGBColor(FColor::FromHex(Fields[1]));
        M->SetVectorParameterValue(TEXT("Tint"),Color);
        M->SetVectorParameterValue(TEXT("Glow"),Color*FCString::Atof(*Fields[2]));
        M->SetScalarParameterValue(TEXT("Metal"),FCString::Atof(*Fields[3]));
        M->SetScalarParameterValue(TEXT("Finish"),FCString::Atof(*Fields[4]));
        Paint.Add(M);
    }
    Fog=GetWorld()->SpawnActor<AExponentialHeightFog>()->GetComponent();
    Fog->SetMobility(EComponentMobility::Movable);
    Fog->SetFogHeightFalloff(.001f);
    Fog->SetFogInscatteringColor(FLinearColor(.001f,.006f,.014f));
    Fog->SetVolumetricFog(true);
    Fog->SetVolumetricFogDistance(3200);
    Fog->SetVolumetricFogAlbedo(FColor(117,186,204));
    auto Light=[this](FVector Location,const TCHAR* Hex,float Power,float Radius)
    {
        auto* A=GetWorld()->SpawnActor<AActor>();
        auto* L=NewObject<UPointLightComponent>(A);
        A->SetRootComponent(L);
        L->SetMobility(EComponentMobility::Movable);
        L->SetIntensity(Power);
        L->SetAttenuationRadius(Radius);
        L->SetLightColor(FLinearColor::FromSRGBColor(FColor::FromHex(Hex)));
        L->SetCastShadows(false);
        L->SetVolumetricScatteringIntensity(.35f);
        L->RegisterComponent();
        L->SetWorldLocation(Location);
    };
    Light(FVector(-100,0,65),TEXT("c3ebff"),1800,400);
    Light(FVector(200,0,50),TEXT("ffa565"),1300,360);
    Light(FVector(400,0,100),TEXT("86eaff"),5400,900);
    for (int S:{-1,1}) Light(FVector(0,S*250,0),TEXT("ff672d"),2600,500);
    for (int k=0;k<6;k++)
    {
        Light(FVector(1000+k*2700,k%2?400:-400,-200),k%2?TEXT("4588ff"):TEXT("23daca"),34000,1200);
        Light(FVector(1600+k*2700,-300,600),TEXT("457caa"),58000,1700);
    }
    Model(TEXT("pod"),true);
    Ray=Model(TEXT("ray"));
    LeftFin=Model(TEXT("left"),false,Ray);
    RightFin=Model(TEXT("right"),false,Ray);
    Snow=Model(TEXT("snow"));
    Snow->SetCastShadow(false);
    Water=Play(TEXT("water"),true);
    Cabin=Play(TEXT("cabin"),true);
    ResetDive();
    Stream();
}
void ADiver::ResetDive()
{
    SetActorLocation(FVector(-125,0,12));
    Swim=FVector::ZeroVector;
    Aim=FRotator::ZeroRotator;
    Beam->SetVisibility(true);
    Phase=0;
    Time=0;
}
void ADiver::Stream()
{
    for (int32 K=0;K<6;K++)
    {
        const double Distance=FMath::Abs(GetActorLocation().X-K*2700);
        if (Distance<5400 && !Regions.Contains(K))
            Regions.Add(K,Model(FString::Printf(TEXT("reach%d"),K),true));
        if (Distance>6100 && Regions.Contains(K))
        {
            Regions[K]->GetOwner()->Destroy();
            Regions.Remove(K);
        }
    }
}
FString ADiver::Caption() const
{
    if (Detail) return FString::Printf(TEXT("FIRST SOUND  /  UNREAL    %.0f FPS     Range %.0f m     Elevation %+.1f m     Sectors %d"),
        1.f/FMath::Max(Frame,.0001f),GetActorLocation().Size()/100.,GetActorLocation().Z/100.,Regions.Num());
    return Time<8 ? TEXT("E U R O P A   /   01    FIRST SOUND      Swim beyond the shelf and return.     F   light     Tab   instruments     R   reset") : TEXT("");
}
void ADiver::Tick(float Dt)
{
    Super::Tick(Dt);
    auto* PC=Cast<APlayerController>(GetController());
    if (!PC) return;
    Time+=Dt;
    Frame=FMath::Lerp(Frame,Dt,.08f);
    auto Held=[PC](FKey Key){return PC->IsInputKeyDown(Key);};
    auto Press=[PC](FKey Key){return PC->WasInputKeyJustPressed(Key);};
    auto Axis=[PC](FKey Key){float V=PC->GetInputAnalogKeyState(Key);return FMath::Abs(V)>.16f?V:0.f;};
    if (Press(EKeys::R)||Press(EKeys::Gamepad_FaceButton_Top)) ResetDive();
    if (Press(EKeys::Tab)||Press(EKeys::Gamepad_Special_Left)) Detail=!Detail;
    if (Press(EKeys::F)||Press(EKeys::Gamepad_FaceButton_Left)) Beam->ToggleVisibility();
    if (Press(EKeys::Escape)||Press(EKeys::Gamepad_Special_Right))
        UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);
    float MX=0,MY=0;
    if (PC->PlayerInput)
    {
        MX=PC->PlayerInput->GetRawKeyValue(EKeys::MouseX);
        MY=PC->PlayerInput->GetRawKeyValue(EKeys::MouseY);
    }
    Aim.Yaw+=MX*.115f+Axis(EKeys::Gamepad_RightX)*Dt*120;
    Aim.Pitch=FMath::Clamp(Aim.Pitch+MY*.115+Axis(EKeys::Gamepad_RightY)*Dt*120,-87.,87.);
    Eye->SetWorldRotation(Aim);
    FVector Dir(Held(EKeys::W)-Held(EKeys::S)+Axis(EKeys::Gamepad_LeftY),Held(EKeys::D)-Held(EKeys::A)+Axis(EKeys::Gamepad_LeftX),0);
    Dir=Aim.RotateVector(Dir);
    Dir.Z+=(Held(EKeys::SpaceBar)||Held(EKeys::Gamepad_FaceButton_Bottom))-(Held(EKeys::LeftControl)||Held(EKeys::Gamepad_FaceButton_Right));
    const double Speed=(Held(EKeys::LeftShift)||Held(EKeys::Gamepad_RightShoulder))?600.:310.;
    Swim=FMath::Lerp(Swim,Dir.GetClampedToMaxSize(1)*Speed,1.f-FMath::Exp(-Dt*5));
    const bool Test=FParse::Param(FCommandLine::Get(),TEXT("DiveTest"));
    if (Test)
    {
        const float Elapsed=Time-Dt;
        const double Target=FMath::Clamp((Time-2.f)*6.f,0.f,144.f)-FMath::Clamp((Time-26.f)*6.f,0.f,144.f);
        Swim=FVector((Target*100-125-GetActorLocation().X)/FMath::Max(.001f,Dt),0,0);
        Eye->SetWorldRotation(FRotator(0,Time>26?180:0,0));
        for (int Moment:{1,4,8,26,49})
        {
            if (Elapsed<Moment && Time>=Moment)
            {
                UE_LOG(LogTemp,Display,TEXT("Dive %ds X=%.2f sectors=%d phase=%d"),Moment,GetActorLocation().X,Regions.Num(),Phase);
                FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("FirstSound%d.png"),Moment),false,false);
            }
        }
        if (Time>51)
        {
            UE_LOG(LogTemp,Display,TEXT("Dive completed phase=%d"),Phase);
            UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);
        }
    }
    FVector Goal=(GetActorLocation()+Swim*Dt).BoundToBox(FVector(-1000,-900,-1600),FVector(14500,900,900));
    FHitResult Hit;
    SetActorLocation(Goal,true,&Hit);
    if (Hit.bBlockingHit) AddActorWorldOffset(FVector::VectorPlaneProject(Goal-GetActorLocation(),Hit.Normal),true);
    Stream();
    FVector P=GetActorLocation();
    bool Inside=P.X<300 && P.X>-300 && FVector2D(P.Y,P.Z).Size()<200;
    if (Phase==0 && P.X>1400) { Phase=1; Play(TEXT("call"),false,FVector(2400,600,-1200)); }
    else if (Phase==1 && P.X<1000) { Phase=2; Play(TEXT("call"),false,FVector(1400,-300,-600)); }
    else if (Phase==2 && Inside && P.X<250) { Phase=3; Play(TEXT("hull"),false,FVector(0,0,100)); }
    Cabin->SetVolumeMultiplier(Inside?.45f:.001f);
    Water->SetVolumeMultiplier(Inside?.11f:.56f);
    Fog->SetFogDensity(Inside?.006f:.12f);
    Beam->SetIntensity(Inside?2000:86000);
    Snow->SetVisibility(!Inside);
    Snow->SetWorldLocation(FVector(FMath::RoundToDouble(P.X/800)*800,FMath::RoundToDouble(P.Y/500)*500,100*FMath::Sin(Time*.3f)));
    const float T=Time*.24f;
    Ray->SetWorldLocationAndRotation(FVector(3600-500*FMath::Cos(T),500*FMath::Sin(T),-190+100*FMath::Sin(Time*.68f)),FRotator(0,90-FMath::RadiansToDegrees(T),0));
    LeftFin->SetRelativeRotation(FRotator(0,0,-25*FMath::Sin(Time*2.4f)));
    RightFin->SetRelativeRotation(FRotator(0,0,25*FMath::Sin(Time*2.4f)));
}
