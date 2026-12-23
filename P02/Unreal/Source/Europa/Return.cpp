#include "Return.h"
#include "Cues.h"
#include "Panels.h"
#include "ReturnWater.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/Canvas.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/Engine.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedPlayerInput.h"
#include "InputAction.h"
#include "InputKeyEventArgs.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"

namespace
{
    enum EReturnButton : uint32 {BUse=1,BLamp=2,BWrist=4,BDetail=8,BRestart=16,BSway=32,BQuit=64,BFast=128,BRoll=256,BTrial=512,BStow=1024,BBack=2048,BSkip=4096,BForth=8192};

    // Front of the lamp in the approved grip, in eye space (cm).
    const FVector ReturnLampHead(61,19,-15);
    const float ReturnUpright=93/60.f;   // seconds into Hatch_Return at which the knees are straight again

    // A check written for an earlier step is running (-ReturnTest without -ReturnFrom=equip). Those start with the lamp in the hand and use
    // the test controls of their day, so they are given both. Everything else is Step 03: the lamp lies in the locker.
    bool ReturnEarlier()
    {
        FString From;
        FParse::Value(FCommandLine::Get(),TEXT("ReturnFrom="),From);
        return FParse::Param(FCommandLine::Get(),TEXT("ReturnTest")) && From!=TEXT("equip") && From!=TEXT("haul") && From!=TEXT("fab") && From!=TEXT("rocks") && From!=TEXT("filter") && From!=TEXT("vitals");
    }
}

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl,Europa,"Europa");

AReturnMode::AReturnMode()
{
    DefaultPawnClass=AReturnDiver::StaticClass();
    HUDClass=AReturnHUD::StaticClass();
    PlayerControllerClass=AReturnController::StaticClass();
}

// ---------------------------------------------------------------------------------------------- input

AReturnController::AReturnController()
{
    const auto Make=[this](const TCHAR* Name,EInputActionValueType Type)
    {
        auto* A=CreateDefaultSubobject<UInputAction>(Name);
        A->ValueType=Type;
        return A;
    };
    Move=Make(TEXT("Move"),EInputActionValueType::Axis2D);
    Look=Make(TEXT("Look"),EInputActionValueType::Axis2D);
    LookStick=Make(TEXT("LookStick"),EInputActionValueType::Axis2D);
    Rise=Make(TEXT("Rise"),EInputActionValueType::Axis1D);
    Fast=Make(TEXT("Fast"),EInputActionValueType::Boolean);
    Use=Make(TEXT("Use"),EInputActionValueType::Boolean);
    Lamp=Make(TEXT("Lamp"),EInputActionValueType::Boolean);
    Wrist=Make(TEXT("Wrist"),EInputActionValueType::Boolean);
    Detail=Make(TEXT("Detail"),EInputActionValueType::Boolean);
    Restart=Make(TEXT("Restart"),EInputActionValueType::Boolean);
    Sway=Make(TEXT("Sway"),EInputActionValueType::Boolean);
    Roll=Make(TEXT("Roll"),EInputActionValueType::Boolean);
    Trial=Make(TEXT("Trial"),EInputActionValueType::Boolean);
    Stow=Make(TEXT("Stow"),EInputActionValueType::Boolean);
    Quit=Make(TEXT("Quit"),EInputActionValueType::Boolean);
    Back=Make(TEXT("Back"),EInputActionValueType::Boolean);
    Forth=Make(TEXT("Forth"),EInputActionValueType::Boolean);
    Skip=Make(TEXT("Skip"),EInputActionValueType::Boolean);
}

void AReturnController::BeginPlay()
{
    Super::BeginPlay();
    Map=NewObject<UInputMappingContext>(this);
    bEarlier=ReturnEarlier();
    enum {Swap=1,Flip=2,Dead=4,PerSecond=8};
    const auto Bind=[this](UInputAction* Action,FKey Key,int32 How=0,double Scale=1)
    {
        FEnhancedActionKeyMapping& M=Map->MapKey(Action,Key);
        if (How&Dead)
        {
            auto* D=NewObject<UInputModifierDeadZone>(Map);
            D->LowerThreshold=.16f;
            D->Type=EDeadZoneType::Axial;
            M.Modifiers.Add(D);
        }
        if (How&Swap) M.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(Map));
        if (How&Flip) M.Modifiers.Add(NewObject<UInputModifierNegate>(Map));
        if (Scale!=1)
        {
            auto* S=NewObject<UInputModifierScalar>(Map);
            S->Scalar=FVector(Scale);
            M.Modifiers.Add(S);
        }
        if (How&PerSecond) M.Modifiers.Add(NewObject<UInputModifierScaleByDeltaTime>(Map));
    };
    // Look arrives as degrees from either device. They stay separate so sway can time each correctly.
    Bind(Look,EKeys::MouseX,0,MouseDegrees);
    Bind(Look,EKeys::MouseY,Swap,MouseDegrees);
    Bind(LookStick,EKeys::Gamepad_RightX,Dead|PerSecond,StickDegrees);
    Bind(LookStick,EKeys::Gamepad_RightY,Dead|Swap|PerSecond,StickDegrees);
    Bind(Move,EKeys::W,Swap);
    Bind(Move,EKeys::S,Swap|Flip);
    Bind(Move,EKeys::D);
    Bind(Move,EKeys::A,Flip);
    Bind(Move,EKeys::Gamepad_LeftX,Dead);
    Bind(Move,EKeys::Gamepad_LeftY,Dead|Swap);
    Bind(Rise,EKeys::SpaceBar);
    Bind(Rise,EKeys::LeftControl,Flip);
    Bind(Rise,EKeys::Gamepad_FaceButton_Bottom);
    Bind(Rise,EKeys::Gamepad_FaceButton_Right,Flip);
    Bind(Fast,EKeys::LeftShift);
    Bind(Fast,EKeys::Gamepad_RightShoulder);
    Bind(Use,EKeys::E);
    Bind(Use,EKeys::Gamepad_FaceButton_Left);
    // Step 04 (director, 18 December): the left button, or the right trigger, is the use of whatever tool the hand holds. It switches the
    // lamp as it holds the scanner's sweep. The checks of earlier steps keep F and Y.
    Bind(Lamp,bEarlier?EKeys::F:EKeys::LeftMouseButton);
    Bind(Lamp,bEarlier?EKeys::Gamepad_FaceButton_Top:EKeys::Gamepad_RightTrigger);
    Bind(Wrist,EKeys::Q);
    Bind(Wrist,EKeys::Gamepad_LeftShoulder);
    // Director, 18 December: Tab opens the equipment screen, X holds the belt's wheel, Q stays the wrist. The test readout moves to F1.
    Bind(Detail,bEarlier?EKeys::Tab:EKeys::F1);
    if (bEarlier) Bind(Detail,EKeys::Gamepad_Special_Left);   // Step 03: View opens the equipment screen. The readout is the keyboard's
    Bind(Restart,EKeys::R);
    Bind(Restart,EKeys::Gamepad_DPad_Down);
    Bind(Sway,EKeys::O);
    Bind(Sway,EKeys::Gamepad_DPad_Right);
    Bind(Roll,EKeys::P);
    Bind(Roll,EKeys::Gamepad_DPad_Up);
    Bind(Trial,EKeys::T);
    Bind(Trial,EKeys::Gamepad_DPad_Left);
    if (bEarlier)
    {
        // The empty-handed study of Step 02. Step 03 stows through the belt, and the right stick holds its wheel.
        Bind(Stow,EKeys::H);
        Bind(Stow,EKeys::Gamepad_RightThumbstick);
    }
    // The wrist's pages, left and right (director, 18 December). They do nothing with the wrist down.
    Bind(Back,EKeys::LeftMouseButton);
    Bind(Back,EKeys::Gamepad_LeftTrigger);
    Bind(Forth,EKeys::RightMouseButton);
    Bind(Forth,EKeys::Gamepad_RightTrigger);
    Bind(Skip,EKeys::K);
    Bind(Quit,EKeys::Escape);
    Bind(Quit,EKeys::Gamepad_Special_Right);
    if (PlayerInput)
    {
        // The legacy axis table would otherwise rescale these keys before the modifiers above see them.
        PlayerInput->SetMouseSensitivity(1.f);
        for (const FKey& Axis:{EKeys::Gamepad_LeftX,EKeys::Gamepad_LeftY,EKeys::Gamepad_RightX,EKeys::Gamepad_RightY})
        {
            FInputAxisProperties Plain;
            Plain.DeadZone=0;
            Plain.Sensitivity=1;
            Plain.Exponent=1;
            PlayerInput->SetAxisProperties(Axis,Plain);
        }
    }
    if (const ULocalPlayer* Local=GetLocalPlayer())
        if (auto* Input=Local->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
            Input->AddMappingContext(Map,0);
}

bool AReturnController::InputKey(const FInputKeyEventArgs& Params)
{
    if (bScripted && !Params.IsSimulatedInput()) return false;
    // Sticks report every frame and a resting mouse can twitch, so only a deliberate movement switches the prompts.
    const bool bPad=Params.Key.IsGamepadKey();
    if (Params.Event==IE_Pressed || (Params.Event==IE_Axis && FMath::Abs(Params.AmountDepressed)>(bPad?.3f:1.f)))
        bGamepad=bPad;
    return Super::InputKey(Params);
}

bool AReturnController::Down(const FKey& Key) const
{
    return PlayerInput && Key.IsValid() && PlayerInput->IsPressed(Key);
}

FVector AReturnController::Value(const UInputAction* Action) const
{
    const auto* Input=Cast<UEnhancedPlayerInput>(PlayerInput);
    return Input ? Input->GetActionValue(Action).Get<FVector>() : FVector::ZeroVector;
}

void AReturnController::Buzz(float Strength,float Seconds)
{
    if (!bForceFeedbackEnabled) return;
    Buzzes++;
    PlayDynamicForceFeedback(Strength,Seconds,true,true,true,true);
}

// ---------------------------------------------------------------------------------------------- swimming

UReturnMovement::UReturnMovement()
{
    NavAgentProps.bCanCrouch=true;
    SetCrouchedHalfHeight(P02::CrouchHalf);
    MaxWalkSpeedCrouched=80;
    MaxStepHeight=30;
    MaxAcceleration=1200;
    BrakingDecelerationWalking=1400;
}

void UReturnMovement::PhysCustom(float Dt,int32 Iterations)
{
    Super::PhysCustom(Dt,Iterations);
    if (Dt<UE_KINDA_SMALL_NUMBER || !UpdatedComponent) return;
    const double Amount=FMath::Min(Wish.Size(),1.);
    // D37: the same cost applies whether the diver looks along a slope or uses the vertical controls.
    const double Steep=Amount>.01 ? FMath::Abs(Wish.Z)/Wish.Size() : 0.;
    // Step 03: a heavy pack asks more of every stroke and gives less for it. At rest it costs nothing, so its warmth comes through effort alone.
    Demand=float(Amount*(bFast?1.:CruiseDemand)*(1+VerticalDemand*Steep)*(1+LoadDemand*Load));
    const double Change=Demand>Sustainable ? (Demand-Sustainable)/((1-Sustainable)*TireTime) : -1./RecoverTime;
    Fatigue=float(FMath::Clamp(Fatigue+Dt*Change,0.,1.));
    if (Amount>.01)
    {
        // Speed builds gradually along the stroke while fins shed sideways slip sooner.
        const double Top=Amount*(bFast?Sprint:Cruise)*(1-FatigueLoss*Fatigue)*(1-VerticalSlow*Steep)*Strength*(1-LoadSlow*Load);
        const FVector Dir=Wish.GetSafeNormal();
        const double Along=Velocity|Dir;
        const FVector Side=Velocity-Dir*Along;
        Velocity=Dir*(Top+(Along-Top)*FMath::Exp(-Dt*Thrust))+Side*FMath::Exp(-Dt*Grip);
    }
    else Velocity*=FMath::Exp(-Dt*Drag);   // neutral buoyancy: coast and settle, no sinking

    const FVector Delta=Velocity*Dt;
    FHitResult Hit(1.f);
    SafeMoveUpdatedComponent(Delta,UpdatedComponent->GetComponentQuat(),true,Hit);
    if (Hit.IsValidBlockingHit())
    {
        Bumps++;
        Velocity=FVector::VectorPlaneProject(Velocity,Hit.Normal);
        SlideAlongSurface(Delta,1.f-Hit.Time,Hit.Normal,Hit,true);
    }
    const FVector Here=UpdatedComponent->GetComponentLocation();
    const FVector Kept=Here.BoundToBox(Limits.Min,Limits.Max);
    if (!Kept.Equals(Here,.01))
    {
        for (int32 Axis=0;Axis<3;Axis++)
            if (Kept[Axis]!=Here[Axis]) Velocity[Axis]=0;
        UpdatedComponent->SetWorldLocation(Kept);
    }
}

// ---------------------------------------------------------------------------------------------- diver

AReturnDiver::AReturnDiver(const FObjectInitializer& Init)
    : Super(Init.SetDefaultSubobjectClass<UReturnMovement>(ACharacter::CharacterMovementComponentName))
{
    PrimaryActorTick.bCanEverTick=true;
    bUseControllerRotationYaw=false;
    GetCapsuleComponent()->InitCapsuleSize(P02::Radius,P02::StandHalf);
    Eye=CreateDefaultSubobject<UCameraComponent>(TEXT("Visor"));
    Eye->SetupAttachment(GetCapsuleComponent());
    Eye->SetFieldOfView(P02::Fov);
    Hands=CreateDefaultSubobject<USceneComponent>(TEXT("Hands"));
    Hands->SetupAttachment(Eye);
    Arm=CreateDefaultSubobject<USceneComponent>(TEXT("Arm"));
    Arm->SetupAttachment(Eye);
    Body=CreateDefaultSubobject<UReturnBody>(TEXT("Body"));
    Body->SetupAttachment(Eye);
    Body->SetUsingAbsoluteRotation(true);
    Visor=CreateDefaultSubobject<UReturnVisor>(TEXT("ArmsView"));
    Visor->SetupAttachment(Eye);
    Visor->FOVAngle=P02::HandFov;
    BeamArm=CreateDefaultSubobject<USceneComponent>(TEXT("BeamArm"));
    BeamArm->SetupAttachment(Eye);
    Vitals=CreateDefaultSubobject<UReturnVitals>(TEXT("Vitals"));
    Sound=CreateDefaultSubobject<UReturnSound>(TEXT("Sound"));
    Water=CreateDefaultSubobject<UReturnWater>(TEXT("Water"));
    Beam=CreateDefaultSubobject<USpotLightComponent>(TEXT("Lamp"));
    Beam->SetupAttachment(BeamArm);
    Beam->SetOuterConeAngle(24);
    Beam->SetInnerConeAngle(4);
    Beam->SetAttenuationRadius(2100);
    Beam->SetLightColor(FLinearColor(.64f,.9f,1));
    Beam->SetCastShadows(true);
    Beam->SetVolumetricScatteringIntensity(BeamVeil);
    ScanBeam=CreateDefaultSubobject<USpotLightComponent>(TEXT("ScanLight"));
    ScanBeam->SetupAttachment(BeamArm);
    ScanBeam->SetLightColor(FLinearColor(.5f,1,.86f));   // the scanner's own screen, not the lamp's white
    ScanBeam->SetCastShadows(true);
    ScanBeam->SetVolumetricScatteringIntensity(BeamVeil);
    ScanBeam->SetVisibility(false);
}

FVector AReturnDiver::EyeAt() const
{
    return Eye->GetComponentLocation();
}

UStaticMeshComponent* AReturnDiver::Set(const TCHAR* Name,bool bShown,bool bSolid,const FVector& At)
{
    AActor* Holder=GetWorld()->SpawnActor<AActor>();
    auto* Shape=NewObject<UStaticMeshComponent>(Holder);
    Holder->SetRootComponent(Shape);
    Shape->SetStaticMesh(Art::Mesh(Name));
    Shape->SetMobility(EComponentMobility::Movable);
    Shape->SetCollisionProfileName(bSolid ? TEXT("BlockAll") : TEXT("NoCollision"));
    Shape->SetVisibility(bShown);
    Shape->SetCastShadow(bShown);
    Shape->SetRelativeLocation(At);
    Shape->RegisterComponent();
    return Shape;
}

UBoxComponent* AReturnDiver::Block(const FVector& Least,const FVector& Most)
{
    AActor* Holder=GetWorld()->SpawnActor<AActor>();
    auto* Shape=NewObject<UBoxComponent>(Holder);
    Holder->SetRootComponent(Shape);
    Shape->SetBoxExtent((Most-Least)/2);
    Shape->SetCollisionProfileName(TEXT("BlockAll"));
    Shape->SetRelativeLocation((Least+Most)/2);
    Shape->RegisterComponent();
    return Shape;
}

void AReturnDiver::BuildStand()
{
    // The approved look is near black with the lamp off: light scatters where a lamp shines and nowhere else.
    Fog=GetWorld()->SpawnActor<AExponentialHeightFog>()->GetComponent();
    Fog->SetMobility(EComponentMobility::Movable);
    Fog->SetFogHeightFalloff(.001f);
    Fog->SetFogInscatteringColor(FLinearColor(.00004f,.0001f,.00015f));
    Fog->SetVolumetricFog(true);
    Fog->SetVolumetricFogDistance(3200);
    Fog->SetVolumetricFogAlbedo(FColor(84,110,124));
    Fog->SetVolumetricFogScatteringDistribution(FogTurn);
    Beam->SetVolumetricScatteringIntensity(BeamVeil);   // again, now that the settings file has been read
    const auto Light=[this](const FVector& At,const FLinearColor& Color,float Strong,float Radius,bool bShadow)
    {
        AActor* Holder=GetWorld()->SpawnActor<AActor>();
        auto* L=NewObject<UPointLightComponent>(Holder);
        Holder->SetRootComponent(L);
        L->SetMobility(EComponentMobility::Movable);
        L->SetIntensity(Strong);
        L->SetAttenuationRadius(Radius);
        L->SetLightColor(Color);
        L->SetCastShadows(bShadow);
        L->SetVolumetricScatteringIntensity(.35f);
        L->SetRelativeLocation(At);
        L->SetLightingChannels(true,true,false);   // the room and the body
        L->RegisterComponent();
        Rooms.Add(L);
        return L;
    };
    // Cabin, after the lights of the approved deck view. Shadows keep it inside the hull.
    Light(FVector(-68,-80,196),FLinearColor(1,.65f,.34f),2600,420,true);
    Light(FVector(40,70,184),FLinearColor(1,.71f,.45f),1700,380,true);
    Light(FVector(-191,46,195),FLinearColor(.52f,.7f,1),1300,400,true);
    Light(FVector(-320,0,195),FLinearColor(1,.65f,.34f),1100,300,true);
    for (int S:{-1,1})
    {
        auto* L=Light(FVector(86,S*66,-82),FLinearColor(1,.38f,.099f),0,700,false);
        L->SetSourceRadius(8);
        Recovery.Add(L);
    }

    TArray<UStaticMeshComponent*> Lit={Set(TEXT("Pod_Shell"),true,false)};
    Set(TEXT("Pod_Solid"),false,true);
    for (const TCHAR* Name:{TEXT("Pod_Glass"),TEXT("Trunk_Water")}) { Lit.Add(Set(Name,true,false)); Lit.Last()->SetCastShadow(false); }
    FilterFace=Set(TEXT("Display_Filter"),true,false);
    ExitFace=Set(TEXT("Display_Exit"),true,false);
    ClockFace=Set(TEXT("Display_Clock"),true,false);
    FabricatorFace=Set(TEXT("Display_Fabricator"),true,false);
    CellsFace=Set(TEXT("Display_Cells"),true,false);
    Door=Set(TEXT("Locker_Door"),true,false);
    if (!bEarlier)
    {
        // Step 03: the locker's insert at the bay's own origin, its cradle fixed and each of the eight things a part of its own (Art/Equipment/Stores).
        // A part is shown while its thing lies in the locker and at no other time, so nothing is ever seen twice.
        const auto Stocked=[this](const TCHAR* Name) -> UStaticMeshComponent*
        {
            const FString Mesh=FString(TEXT("Stores_"))+Name;
            if (LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/P02/Art/%s.%s"),*Mesh,*Mesh))) return Set(*Mesh,true,false);
            UE_LOG(LogTemp,Error,TEXT("P02 art  missing %s. Run Build-Unreal.ps1 -Step Art"),*Mesh);
            return nullptr;
        };
        UStaticMeshComponent* Cradle=Stocked(TEXT("Cradle"));
        for (const TCHAR* Name:{TEXT("Tank"),TEXT("Lamp"),TEXT("Scanner"),TEXT("Kit"),TEXT("Meal_1"),TEXT("Meal_2"),TEXT("Meal_3"),TEXT("Water")}) Stock.Add(Name,Stocked(Name));
        // The door stands 10 cm proud of what the body meets of the wall, so the body meets the door too, wherever it has slid to. The
        // insert lies 2 cm behind the wall and has a stop of its own in case the wall's ever moves. Only the body: looking, reaching and the
        // lamp go on as before.
        const auto Stop=[this](const FBox& Around)
        {
            UBoxComponent* Shape=Block(Around.Min,Around.Max);
            Shape->SetCollisionResponseToAllChannels(ECR_Ignore);
            Shape->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
            Shape->CanCharacterStepUpOn=ECB_No;   // walked up to, not onto
            return Shape;
        };
        FBox Inside(ForceInit);
        if (Cradle) Inside+=Cradle->Bounds.GetBox();
        for (const auto& Part:Stock) if (Part.Value) Inside+=Part.Value->Bounds.GetBox();
        if (Inside.IsValid) Stop(Inside);
        DoorStop=Stop(Door->Bounds.GetBox());
        DoorHome=Door->Bounds.GetBox().GetCenter();   // shut, as it is built
    }
    UStaticMeshComponent* Tray=Set(TEXT("Fabricator_Tray"),true,false);
    UStaticMeshComponent* Cells[2]={Set(TEXT("Cell_A"),true,false),Set(TEXT("Cell_B"),true,false)};
    Parts[int32(EPodPart::Filter)]=FilterFace->Bounds.GetBox();
    Parts[int32(EPodPart::Fabricator)]=FabricatorFace->Bounds.GetBox()+Tray->Bounds.GetBox();
    Parts[int32(EPodPart::Locker)]=Door->Bounds.GetBox();
    Pulse=Art::Paint(Set(TEXT("Recovery_Beacons"),true,false),TEXT("Recovery_pulse"));
    Leaf[0]=Set(TEXT("Hatch_Port"),true,false);
    Leaf[1]=Set(TEXT("Hatch_Starboard"),true,false);
    Lit.Append({FilterFace.Get(),ExitFace.Get(),ClockFace.Get(),FabricatorFace.Get(),CellsFace.Get(),Door.Get(),Tray,Cells[0],Cells[1],Leaf[0].Get(),Leaf[1].Get()});
    for (UStaticMeshComponent* Part:Lit)
        for (int32 k=0;k<Part->GetNumMaterials();k++)
        {
            FLinearColor Glow(0,0,0);
            UMaterialInterface* M=Part->GetMaterial(k);
            if (!M || !M->GetVectorParameterValue(FName(TEXT("Glow")),Glow) || Glow.R+Glow.G+Glow.B<=0) continue;
            if (Part==ClockFace) ClockShine=Shining.Num();
            Shining.Add(Part->CreateDynamicMaterialInstance(k));
            Shine.Add(Glow);
        }
    for (const auto& L:Rooms) RoomPower.Add(L->Intensity);
    UE_LOG(LogTemp,Display,TEXT("P02 art  %d glowing parts of the pod fade with distance, the countdown is number %d"),Shining.Num(),ClockShine);
    TArray<uint8> Bytes;
    if (!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("P02Motion/Hatch.track"))) || Bytes.Num()<16 || Bytes.Num()%8)
        UE_LOG(LogTemp,Fatal,TEXT("Missing hatch motion. Run Build-Unreal.ps1 -Step Art"));
    Track.SetNumUninitialized(Bytes.Num()/8);
    FMemory::Memcpy(Track.GetData(),Bytes.GetData(),Track.Num()*8);
    // GPT's track carries the drop as well. An import from before that holds travel alone and would sink the plates out of sight.
    if (Track.Last().X<40 || Track.Last().Y<.5f || Track.Last().Y>3)
        UE_LOG(LogTemp,Fatal,TEXT("Old hatch motion. Run Build-Unreal.ps1 -Step Art"));
    // One flat walking plane. The frame, markers and drains on it are a few centimetres tall and would only jolt the eye.
    // The plates stay walkable at all times: leaving takes the hatch control, and a crossing follows its own path.
    Block(FVector(-408,-125,-13),FVector(-50,125,0));
    Block(FVector(50,-125,-13),FVector(160,125,0));
    Block(FVector(-50,-125,-13),FVector(50,-50,0));
    Block(FVector(-50,50,-13),FVector(50,125,0));
    Block(FVector(-50,-50,-8),FVector(50,50,0));
    Console=Block(FVector(-81,61,0),FVector(-55,104,80));
    Console->CanCharacterStepUpOn=ECB_No;   // deck station: walked around, not over

    for (const TCHAR* Name:{TEXT("IceNear"),TEXT("Route_00"),TEXT("Route_01"),TEXT("Route_02"),TEXT("Route_03"),TEXT("Route_04"),TEXT("Route_05"),TEXT("Route_06"),TEXT("Route_07"),TEXT("Route_08"),
        TEXT("ReturnScarp"),TEXT("Chisel"),TEXT("Find"),TEXT("BasaltLip"),TEXT("SpalledBlocks")})
    {
        Set(Name,true,false);
        Set(*(FString(Name)+TEXT("_Solid")),false,true);
    }
    Stone=Set(TEXT("Loose_Silicate"),true,true,P02::Mineral);
    if (!bEarlier)
    {
        // Step 04. The landmarks hang from the ice that is now in place, and the fragments sit in it.
        Haul=NewObject<UReturnHaul>(this);
        Haul->Begin(GetWorld());
        // The cell bank can be aimed at now. It tells what a repair needs and answers nothing until cells exist (Step 09).
        Parts[int32(EPodPart::Cells)]=CellsFace->Bounds.GetBox()+Cells[0]->Bounds.GetBox()+Cells[1]->Bounds.GetBox();
        // The fabricator's casing is damaged around its screen: GPT's overlay, 72.2 x 40.8 cm about the screen's middle, its aperture clear
        // (Art/Expedition/Displays/README.md, Fabricator). It lies just proud of the screen, facing the cabin, until the machine is repaired.
        if (auto* Torn=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/P02/Art/M_Damage.M_Damage")))
        {
            const FBox Face=FabricatorFace->Bounds.GetBox();
            const FVector Half=Face.GetExtent(), Mid=Face.GetCenter();
            FVector Out=Half.X<Half.Y ? FVector(1,0,0) : FVector(0,1,0);
            if ((FVector(-150,0,Mid.Z)-Mid|Out)<0) Out=-Out;
            const FVector Right=FVector::CrossProduct(FVector::UpVector,-Out), Up=FVector::UpVector, At=Mid+Out*(FMath::Min(Half.X,Half.Y)+.4);
            AActor* Holder=GetWorld()->SpawnActor<AActor>();
            Scar=NewObject<UProceduralMeshComponent>(Holder);
            Holder->SetRootComponent(Scar);
            Scar->SetCollisionProfileName(TEXT("NoCollision"));
            Scar->SetCastShadow(false);
            Scar->RegisterComponent();
            Scar->CreateMeshSection(0,{At-Right*36.1+Up*20.4,At+Right*36.1+Up*20.4,At+Right*36.1-Up*20.4,At-Right*36.1-Up*20.4},{0,1,2,0,2,3},{Out,Out,Out,Out},
                {FVector2D(0,0),FVector2D(1,0),FVector2D(1,1),FVector2D(0,1)},TArray<FColor>(),TArray<FProcMeshTangent>(),false);
            Scar->SetMaterial(0,Torn);
        }
        else UE_LOG(LogTemp,Error,TEXT("P02 art  missing M_Damage. Run Build-Unreal.ps1 -Step Art"));
    }

    Body->Build();
    Sole=P02::StandEye+Body->Ankle(Body->Sample(TEXT("Cabin_Crouch"),0));
    Visor->Begin(Eye,Body->Worn());
    // Fine matter. Every grain is a card whose corners share one seed, and M_Silt moves it to its place around the eye.
    auto* Fine=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/P02/Art/M_Silt.M_Silt"));
    if (!Fine) UE_LOG(LogTemp,Fatal,TEXT("Missing M_Silt. Run Build-Unreal.ps1 -Step Art"));
    for (int32 i:{0,1})
    {
        FRandomStream Dice(11+i);
        TArray<FVector> V,N;
        TArray<FVector2D> Corner,Luck,None;
        TArray<int32> I;
        const double Room=i ? 110. : SiltRange.Z;
        for (int32 k=i?70:SiltCount;k>0;k--)
        {
            const FVector Seed(Dice.FRand()*Room,Dice.FRand()*Room,Dice.FRand()*Room);
            const FVector2D Own(Dice.FRand(),Dice.FRand());
            const int32 Base=V.Num();
            for (int32 c=0;c<4;c++)
            {
                V.Add(Seed);
                N.Add(FVector::UpVector);
                Corner.Add(FVector2D(c==1||c==2,c>1));
                Luck.Add(Own);
            }
            I.Append({Base,Base+1,Base+2,Base,Base+2,Base+3});
        }
        AActor* Holder=GetWorld()->SpawnActor<AActor>();
        Silt[i]=NewObject<UProceduralMeshComponent>(Holder);
        Holder->SetRootComponent(Silt[i]);
        Silt[i]->SetCollisionProfileName(TEXT("NoCollision"));
        Silt[i]->SetCastShadow(false);
        Silt[i]->SetBoundsScale(1000);   // it is always around the eye, wherever the seeds are
        Silt[i]->SetVisibleInSceneCaptureOnly(i==1);
        Silt[i]->RegisterComponent();
        Silt[i]->CreateMeshSection(0,V,I,N,Corner,Luck,None,None,TArray<FColor>(),TArray<FProcMeshTangent>(),false);
        Grain[i]=UMaterialInstanceDynamic::Create(Fine,this);
        Silt[i]->SetMaterial(0,Grain[i]);
        Grain[i]->SetVectorParameterValue(TEXT("Range"),i ? FLinearColor(16,52,float(Room)) : FLinearColor(SiltRange));
        Grain[i]->SetVectorParameterValue(TEXT("Sizes"),FLinearColor(SiltSize.X,i?SiltSize.Y*.5f:SiltSize.Y,SiltDark));
    }
    Visor->ShowOnlyComponents.Add(Silt[1]);
    Dials=NewObject<UReturnDials>(this);
    Dials->bPaged=!bEarlier;
    Dials->Begin();
    Cues=NewObject<UReturnCues>(this);
    Cues->Begin();
    Panels=NewObject<UReturnPanels>(this);
    Panels->Begin({ExitFace.Get(),FilterFace.Get(),ClockFace.Get(),FabricatorFace.Get(),CellsFace.Get()},!bEarlier);
    Pack=NewObject<UReturnPack>(this);
    Pack->Begin();
    if (Body->Monitor)
    {
        Body->Monitor->SetTextureParameterValue(TEXT("Shine"),Dials->Face());
        Body->Monitor->SetVectorParameterValue(TEXT("Glow"),FLinearColor(1,1,1)*ScreenGlow);
    }
    Spill=NewObject<UPointLightComponent>(this);
    Spill->SetupAttachment(Eye);
    Spill->SetMobility(EComponentMobility::Movable);
    Spill->SetIntensity(0);
    Spill->SetAttenuationRadius(34);
    Spill->SetLightColor(FLinearColor(.45f,1,.8f));
    Spill->SetCastShadows(false);
    Spill->SetVolumetricScatteringIntensity(0);
    Spill->SetLightingChannels(false,true,false);
    Spill->SetSpecularScale(0);
    Spill->RegisterComponent();
    // The body is on its own lighting channel. The beam would burn out the lamp's own rim, so the arms take a soft share instead.
    Fill=NewObject<UPointLightComponent>(this);
    Fill->SetupAttachment(Eye);
    Fill->SetMobility(EComponentMobility::Movable);
    Fill->SetRelativeLocation(FVector(10,-20,45));
    Fill->SetSourceRadius(20);
    Fill->SetIntensity(0);
    Fill->SetAttenuationRadius(260);
    Fill->SetCastShadows(false);
    Fill->SetVolumetricScatteringIntensity(0);
    Fill->SetLightingChannels(false,true,false);
    Fill->SetSpecularScale(.12f);   // no second lamp reflected in the wrist glass
    Fill->RegisterComponent();

    // The body renders at a narrower field of view than the world, so the beam leaves from where the lamp head appears.
    // It starts part of the way along that line, inside the swimmer's own radius, so it cannot begin behind a wall.
    const double Wide=FMath::Tan(FMath::DegreesToRadians(P02::Fov/2))/FMath::Tan(FMath::DegreesToRadians(P02::HandFov/2));
    const FVector Seen=FVector(ReturnLampHead.X,ReturnLampHead.Y*Wide,ReturnLampHead.Z*Wide)*.45;
    LampFrom=Seen;
    Beam->SetRelativeLocationAndRotation(Seen,(FVector(800,0,0)-Seen).Rotation());   // on its own arm: it trails less than the hand
}

void AReturnDiver::BeginPlay()
{
    Super::BeginPlay();
    GNearClippingPlane=3;   // the shoulders and the raised wrist come closer to the eye than the engine's 10 cm
    Swimmer=CastChecked<UReturnMovement>(GetCharacterMovement());
    bEarlier=ReturnEarlier();
    BuildStand();
    Sound->Begin();
    Water->Begin();
    ResetTrial();
    bRoute=FParse::Param(FCommandLine::Get(),TEXT("ReturnTest"));
    // Uncapped, this light scene outruns the render threads and they stall for up to a third of a second.
    // The launcher asks for 120. Match it when the game is started any other way.
    if (GEngine && GEngine->GetMaxFPS()<=0) GEngine->SetMaxFPS(120);
    UE_LOG(LogTemp,Display,TEXT("P02 art  loaded the pod, two hatch leaves, 15 route pieces, the mineral, %d diver parts and %d clips"),Body->Parts(),Body->Clips());
    UKismetSystemLibrary::SetWindowTitle(FText::FromString(TEXT("Europa Entrenched - Prototype 02")));
}

void AReturnDiver::ResetTrial()
{
    Aim=FRotator::ZeroRotator;
    LookRate=Sway=FVector2D::ZeroVector;
    Offset=FVector::ZeroVector;
    Passage=Heading=0;
    Seal=Wet=Raise=Bank=0;
    Time=Elapsed=0;
    Ended=-1;
    Cause=EReturnCollapse::None;
    TripFrom=-1;
    Signs=0;
    bWristUp=bAway=false;
    Pod=FReturnPod();
    // Step 06 (director, 21 December): the filter works from the first moment, on a cassette with a fifth of its life left. The checks of
    // the earlier steps keep the empty housing they were written for.
    Pod.bCassette=Pod.bFiltering=!bEarlier;
    Pod.FilterWhole=FMath::Max(CassetteLitres,1.f);
    Pod.FilterLow=CassetteLow;
    Pod.Filter=Pod.bCassette ? Pod.FilterWhole*FMath::Clamp(CassetteStart,0.f,1.f) : 0;
    Pod.StoredWhole=FMath::Max(StoreLitres,1.f);
    Pod.Stored=Pod.bCassette ? FMath::Clamp(StoreStart,0.f,Pod.StoredWhole) : 0;
    Aimed=Answered=EPodPart::None;
    for (float& F:Failed) F=0;
    WristPage=0;
    bReading=false;
    bOpen=false;
    Slid=0;
    Relay=nullptr;
    Open=Draw=Afar=Through=Follow=Steady=0;
    bPanes=false;
    Inspect=-1;
    Inspected=0;
    // Step 03: everything back in the locker. The restarts afloat and the earlier steps' checks keep the lamp in the hand.
    Stores.Reset(bEarlier || Trial!=EReturnTrial::Standard);
    Pack->Hide();
    Pack->Wheel=0;
    if (Haul) Haul->Restart();
    Grasp=-1;
    QueuedGrasps=0;
    FeedClip=nullptr;
    bFeedDue=false;
    Vitals->bNeeds=!bEarlier;
    Shown=Tool();
    HandClip=nullptr;
    bLampOn=true;
    bAway=Shown==0;
    Body->Hold(Shown);
    Resets++;
    Sound->Restart();
    Water->Restart();
    Swimmer->Fatigue=0;
    Swimmer->Bumps=0;
    Beam->SetVisibility(Shown==1);
    Vitals->Restore(Trial==EReturnTrial::LowTank?LowTankLitres:Vitals->TankLitres);
    switch (Trial)
    {
    case EReturnTrial::LowTank: Afloat(FVector(2880,0,-580),180); break;   // facing the pod, 29 m out
    case EReturnTrial::Cold: Afloat(Vitals->ColdAt,0); break;
    case EReturnTrial::Heat: Afloat(Vitals->HotAt,180); break;
    default: Arrive(EReturnPlace::Cabin,P02::Start);
    }
    Knock=KnockRate=FVector::ZeroVector;
    Sag=Settled=DiveBeat=RiseBeat=0;
    SinceBoots=9;
    bWasUnder=bBoots=bFell=Place==EReturnPlace::Water;
    Visor->Clear();
}

void AReturnDiver::Afloat(const FVector& At,double Yaw)
{
    // A restart that begins in the water, already sealed and on the tank.
    Aim.Yaw=Yaw;
    Seal=Wet=Afar=Follow=1;
    Arrive(EReturnPlace::Water,At);
    Swimmer->Velocity=FVector::ZeroVector;
    TripFrom=0;
    TripOxygen=Vitals->Oxygen;
    TripLow=TripHigh=Vitals->Body;
}

void AReturnDiver::End()
{
    // For the prototypes only: a blackout ends the run and the trial restarts. Campaign recovery is D43.
    static const TCHAR* Causes[]={TEXT("none"),TEXT("empty tank"),TEXT("cold"),TEXT("heat"),TEXT("starvation"),TEXT("dehydration")};
    Ended=0;
    Cause=Vitals->Collapse;
    Blackouts++;
    UE_LOG(LogTemp,Display,TEXT("P02 vitals  blackout from %s after %.0f s: tank %.1f L, body %.2f, health %.0f, food %.0f, hydration %.0f"),
        Causes[int32(Cause)],Elapsed,Vitals->Oxygen,Vitals->Body,Vitals->Health,Vitals->Food,Vitals->Drink);
}

// ---------------------------------------------------------------------------------------------- hatch

void AReturnDiver::Cross(double Direction)
{
    // One continuous move along a fixed path. Nothing the player presses stops it or turns it back.
    const FVector From=EyeAt();
    bFell=Direction<0;
    Swimmer->bWantsToCrouch=false;
    if (bIsCrouched) Swimmer->UnCrouch();
    Place=EReturnPlace::Hatch;
    Heading=Direction;
    Passage=Direction>0?0:1;
    Offset=From-(Direction>0?P02::Top:P02::Below);
    Swimmer->DisableMovement();
    Swimmer->Velocity=FVector::ZeroVector;
    SetActorEnableCollision(false);
}

double AReturnDiver::Fall(double T)
{
    // The body gathers speed until the surface and the water takes it away again. Read backwards it is a kick up through the
    // surface that is spent on reaching the deck. One curve serves both, so a reversal never jumps.
    const double Surface=.79, When=.66;
    return T<When ? Surface*FMath::Pow(T/When,1.6) : 1-(1-Surface)*FMath::Pow(1-(T-When)/(1-When),3.1);
}

FVector AReturnDiver::Path(double T) const
{
    const double S=Fall(T);
    return FMath::Lerp(FMath::Lerp(P02::Top,P02::Over,S),FMath::Lerp(P02::Over,P02::Below,S),S);
}

float AReturnDiver::Emerge() const
{
    // Walks the rest of the path ahead of time. The plates cannot hold the diver back down here, so the pace is known.
    if (Place!=EReturnPlace::Hatch || Heading>=0 || EyeAt().Z>=P02::Water) return -1;
    for (float T=0;T<=CrossTime;T+=1/240.f)
        if (Path(FMath::Max(Passage-T/CrossTime,0.)).Z+Offset.Z*FMath::Exp(-T/.18)>=P02::Water) return T;
    return -1;
}

void AReturnDiver::Beat(float Dt)
{
    // GPT's clips are timed from the key press: the visor takes the first .3 s of a dive, and the landing is at 1.3 s of a return.
    // They are read at the place the diver has really reached, so a held crossing holds the body.
    const float Seconds=1.3f;
    float Down=0, Up=0;
    switch (Place)
    {
    case EReturnPlace::Hatch:
        Down=Passage>0 ? .3f+float(Passage)*Seconds : .3f*Seal;
        Up=float(1-Passage)*Seconds;
        break;
    case EReturnPlace::Water: Down=DiveBeat+Dt; break;                            // the last of the dive unwinds into the cruise
    default: Up=Seconds+Settled+Dt;                                               // and the last of the return straightens the knees
    }
    // Outside the path a clip may have run on. It is brought back quickly, never in one frame.
    const auto Toward=[this,Dt](float& At,float To){ At=Through<=0 ? To : FMath::FInterpConstantTo(At,To,Dt,3.f); };
    Toward(DiveBeat,FMath::Min(Down,Body->Length(TEXT("Hatch_Dive"))));
    Toward(RiseBeat,FMath::Min(Up,Body->Length(TEXT("Hatch_Return"))));
}

double AReturnDiver::Shaken() const
{
    return Comfort==0?1.:Comfort==1?SwayReduced:0.;
}

void AReturnDiver::Strike(const FVector& Blow)
{
    KnockRate+=Blow*Shaken();
}

void AReturnDiver::Ring(float Dt)
{
    // A stiff spring that swings back once or twice and is still within a second. Small steps keep it steady in a slow frame.
    const double Stiff=16, Loss=.35;
    for (float Left=Dt;Left>1e-5f;)
    {
        const float H=FMath::Min(Left,.008f);
        Left-=H;
        KnockRate+=(-Stiff*Stiff*Knock-2*Loss*Stiff*KnockRate)*H;
        Knock+=KnockRate*H;
    }
}

void AReturnDiver::Pass(float Dt)
{
    Offset*=FMath::Exp(-Dt/.18);
    const auto At=[this](double T){ return Path(T)+Offset; };
    double Next=FMath::Clamp(Passage+Heading*Dt/CrossTime,0.,1.);
    // MOV-02: the eye cannot go under until the helmet has closed, however soon a dive follows a return.
    // The diver steps to the edge while the visor comes down, and only then drops.
    if (Heading>0 && !Sealed()) Next=Passage;
    // The plates are never pushed through. They start with the crossing and are clear before a body reaches them, even on a hurried ascent.
    const bool bClear=Open>=(Track.Num()-1)/60.f-1e-4f;
    if (!bClear && (Heading>0 ? At(Next).Z<P02::Deck+95 : At(Next).Z>P02::Deck-30)) Next=Passage;
    Passage=Next;
    SetActorLocation(At(Passage)-FVector(0,0,Eye->GetRelativeLocation().Z),false,nullptr,ETeleportType::TeleportPhysics);
    if (Offset.SizeSquared()>9) return;
    if (Passage>=1 && Heading>0)
    {
        Arrive(EReturnPlace::Water,P02::Below-FVector(0,0,P02::SwimEye));
        if (TripFrom<0)
        {
            TripFrom=Elapsed;
            TripOxygen=Vitals->Oxygen;
            TripLow=TripHigh=Vitals->Body;
        }
    }
    else if (Passage<=0 && Heading<0)
    {
        if (bFell) Landings++;
        Arrive(EReturnPlace::Cabin,FVector(P02::Top.X,P02::Top.Y,P02::Deck+P02::StandHalf+.5));
        if (TripFrom>=0 && Elapsed-TripFrom>5)   // QA-05 record. Brief dips at the hatch are not excursions.
            UE_LOG(LogTemp,Display,TEXT("P02 trip  %.0f s out, tank %.1f -> %.1f L, body between %.2f and %.2f, back at %.2f"),
                Elapsed-TripFrom,TripOxygen,Vitals->Oxygen,TripLow,TripHigh,Vitals->Body);
        TripFrom=-1;
    }
}

void AReturnDiver::Arrive(EReturnPlace Where,const FVector& At)
{
    const bool bSwim=Where==EReturnPlace::Water;
    Place=Where;
    Swimmer->bWantsToCrouch=false;
    if (bIsCrouched) Swimmer->UnCrouch();
    GetCapsuleComponent()->SetCapsuleSize(P02::Radius,bSwim?P02::SwimHalf:P02::StandHalf);
    EyeLift=P02::StandEye;
    Eye->SetRelativeLocation(FVector(0,0,bSwim?P02::SwimEye:P02::StandEye-P02::StandHalf));
    SetActorLocation(At,false,nullptr,ETeleportType::TeleportPhysics);
    SetActorEnableCollision(true);
    Swimmer->SetMovementMode(bSwim?MOVE_Custom:MOVE_Walking);
    Swimmer->Velocity=bSwim?FVector(0,0,-70):FVector::ZeroVector;   // carry a little of the drop into the water
}

bool AReturnDiver::Targeting() const
{
    // D46: the aim itself selects the hatch. Hands and sway play no part in it.
    if (Place==EReturnPlace::Hatch) return false;
    const bool bDry=Place==EReturnPlace::Cabin;
    const FVector From=EyeAt(), Dir=Aim.Vector();
    if ((bDry?-Dir.Z:Dir.Z)<.1) return false;
    const double Along=((bDry?P02::Deck:P02::Keel)-From.Z)/Dir.Z;
    if (Along<0 || Along>(bDry?260.:300.)) return false;
    const FVector At=From+Dir*Along;
    if (FMath::Abs(At.X-P02::HatchMid.X)>=P02::HatchHalf.X+15 || FMath::Abs(At.Y-P02::HatchMid.Y)>=P02::HatchHalf.Y+15) return false;
    if (bDry) return true;
    // Nothing is offered through ice or hull. The rim of the trunk itself may be in the way of an aim at its edge.
    FHitResult Met;
    FCollisionQueryParams Query;
    Query.AddIgnoredActor(this);
    return !GetWorld()->LineTraceSingleByChannel(Met,From,At,ECC_Visibility,Query) || Met.Distance>Along-25;
}

double AReturnDiver::Facing(const FBox& Part,double Far) const
{
    // The aim must meet a part of the cabin, give or take a little, before anything else.
    if (Place!=EReturnPlace::Cabin) return -1;
    const FVector From=EyeAt(), To=From+Aim.Vector()*Far;
    FVector At,Out;
    float Share;
    if (!FMath::LineExtentBoxIntersection(Part,From,To,FVector(PanelSlack),At,Out,Share)) return -1;
    FHitResult Met;
    FCollisionQueryParams Query;
    Query.AddIgnoredActor(this);
    Query.AddIgnoredComponent(Console.Get());   // stands higher than the station it keeps the diver off
    return !GetWorld()->LineTraceSingleByChannel(Met,From,To,ECC_Visibility,Query) || Met.Distance>Share*Far-PanelSlack ? Share*Far : -1;
}

EPodPart AReturnDiver::Station() const
{
    EPodPart Best=EPodPart::None;
    double Least=FilterReach+1;
    // The cell bank is not among them. It only reports until cells can be installed (Step 09), and whatever stands behind it cannot be reached through it.
    for (EPodPart Part:{EPodPart::Filter,EPodPart::Fabricator,EPodPart::Locker,EPodPart::Cells})
    {
        if (Part==EPodPart::Cells && bEarlier) continue;
        FBox Box=Parts[int32(Part)];
        if (Part==EPodPart::Locker && bOpen) Box+=Door->Bounds.GetBox();   // open, both the shelves and the lowered door close it
        const double Far=Facing(Box,FilterReach);
        if (Far>=0 && Far<Least) { Best=Part; Least=Far; }
    }
    return Best;
}

float AReturnDiver::ClockShare(float Seen)
{
    // The countdown's lit marks are far brighter than a screen can show. They hold their brightness until most of the light is gone: with .62
    // of the light they still read 98% and only turn from near white to green, so a flash set in light could hardly be seen.
    // Brightness on the screen, of full, and the share of light that gives it. Measured on the packaged face from the waking view,
    // 1280 x 720 (-ReturnTest -ReturnFrom=clock, 18 December 2026). Measure again if the face, the exposure or the tone curve changes.
    static const float Rows[][2]={{1,1},{.983f,.62f},{.965f,.45f},{.940f,.32f},{.903f,.22f},{.848f,.15f},{.771f,.10f},{.687f,.07f},{.604f,.05f},{.518f,.035f},{.447f,.025f}};
    for (int32 i=1;i<UE_ARRAY_COUNT(Rows);i++)
        if (Seen>=Rows[i][0]) return FMath::Lerp(Rows[i][1],Rows[i-1][1],(Seen-Rows[i][0])/(Rows[i-1][0]-Rows[i][0]));
    return Rows[UE_ARRAY_COUNT(Rows)-1][1];
}

void AReturnDiver::PromptRow() const
{
    // As the prompt is drawn, with the view of this very frame. Worked out in the tick it would trail a turning view by one.
    // INTERACT stays under the aim at the cell bank and the fabricator, where the hatch and the locker have theirs (director, 18 December),
    // on its dark bed. The filter's INSPECT, and the fabricator's in the checks of earlier steps, stand clear of the screen as approved.
    // Step 06: the filter's INTERACT keeps that place clear of its screen, whose lines are the tank's and the cassette's readings.
    const bool bClear=Cues->bLit && (Aimed==EPodPart::Filter || (Aimed==EPodPart::Fabricator && bEarlier));
    Cues->Row=bClear ? Beside((Aimed==EPodPart::Filter?FilterFace:FabricatorFace)->Bounds.GetBox()) : FVector2D(0,UReturnCues::OfferRow+13);
}

FVector2D AReturnDiver::Beside(const FBox& Face) const
{
    // The key and its word for a lit screen, in pixels of the 720 line frame from the aim: 12 clear of the screen as it is seen, below it if
    // there is room, else above, else on a free side (Art/Cabin/README.md, 4). Under the aim as everywhere else when the screen fills the view.
    const FVector2D Under(0,UReturnCues::OfferRow+13), Half(66,15);   // the row with its dark bed, as long as INTERACT
    const APlayerController* PC=Cast<APlayerController>(GetController());
    FVector2D Size(1280,720);
    if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(Size);
    if (!PC || Size.Y<1) return Under;
    const double Unit=Size.Y/720, Gap=12;
    const FVector2D Room(Size.X/2/Unit-8,352);
    FVector Corners[8];
    Face.GetVertices(Corners);
    FBox2D Seen(ForceInit);
    for (const FVector& C:Corners)
    {
        FVector2D P;
        if (!PC->ProjectWorldLocationToScreen(C,P)) return Under;   // a corner behind the eye
        Seen+=(P-Size/2)/Unit;
    }
    if (Seen.Max.Y+Gap+Half.Y*2<=Room.Y) return FVector2D(0,Seen.Max.Y+Gap+Half.Y);
    if (Seen.Min.Y-Gap-Half.Y*2>=-Room.Y) return FVector2D(0,Seen.Min.Y-Gap-Half.Y);
    if (Seen.Max.X+Gap+Half.X*2<=Room.X) return FVector2D(Seen.Max.X+Gap+Half.X,0);
    if (Seen.Min.X-Gap-Half.X*2>=-Room.X) return FVector2D(Seen.Min.X-Gap-Half.X,0);
    return Under;
}

void AReturnDiver::Attend(uint32 Hit,float Dt)
{
    // One clock, wherever the diver is. It stands still only with the game itself, and with the trial once that has ended.
    const int32 Before=Pod.Stage();
    if (Ended<0) Pod.Advance(Dt);
    if (Hit&BSkip) Pod.Left=Pod.Left>905 ? 905 : Pod.Left>305 ? 305 : Pod.Left>5 ? 5 : FReturnPod::Whole;
    if (const int32 Stage=Pod.Stage(); Stage>Before)
    {
        UE_LOG(LogTemp,Display,TEXT("P02 pod  clock at %s, %s"),*Pod.Clock(),Place==EReturnPlace::Cabin?TEXT("diver in the cabin"):TEXT("diver outside"));
        // One warning at fifteen minutes and the same one at five, each once. Nothing repeats: the flash of the last five minutes is silent.
        // Zero has no outcome yet. The clock holds it, and the shutdown itself is Step 09.
        Relay=Stage==1 || Stage==2 ? TEXT("Shutdown_Warning") : nullptr;
    }
    if (Place!=EReturnPlace::Cabin || !Pod.Failing()) Relay=nullptr;   // a threshold passed outside is not made up for
    if (Relay && Seal<=0 && !Sound->Warning())
    {
        Sound->Machine(Relay,P02::ClockAt,false);
        Relay=nullptr;
    }

    // The stations. Asking one only confirms what is wrong with it, and the answer stays while it is looked at. Nothing is mended or filled.
    Aimed=Ended<0 && !bTarget ? Station() : EPodPart::None;
    if (Answered!=Aimed || (Answered==EPodPart::Filter && Elapsed>=AnswerEnds)) Answered=EPodPart::None;
    if ((Hit&BUse) && Seal<=0 && Aimed==EPodPart::Locker)
    {
        if (Slid==(bOpen?1.f:0.f))
        {
            bOpen=!bOpen;
            Pod.Learn(Aimed);
            Sound->Machine(bOpen?TEXT("Locker_Open"):TEXT("Locker_Close"),Door->Bounds.Origin,false);   // once, as it starts. Its end stop is in the cue
            UE_LOG(LogTemp,Display,TEXT("P02 pod  locker %s at %s"),bOpen?TEXT("opened"):TEXT("closed"),*Pod.Clock());
        }
    }
    else if ((Hit&BUse) && Seal<=0 && Aimed==EPodPart::Cells)
    {
        // Step 04: the bank says REPLACE POWER CELL, and a socket takes a whole cell and nothing else (director, 18 December). None can be
        // made yet, so the press is refused in the game's own notice and nothing changes. The fabricator makes them, Step 09 installs.
        Sound->Cue(TEXT("Item_Denied"));   // the error sound of a press that lacks what it takes (director, 19 December, Art/Interaction)
        Pack->Tell(TEXT("MISSING POWER CELLS"));
        UE_LOG(LogTemp,Display,TEXT("P02 pod  cell refused at %s: no power cell carried"),*Pod.Clock());
    }
    else if ((Hit&BUse) && Seal<=0 && Aimed==EPodPart::Fabricator && !bEarlier && Pod.bFabricating)
    {
        // Repaired, the machine opens its own screen in the inventory's clean style: the two recipes and the output tray (director's
        // desk answer, 19 December). Tend() carries out what is picked there.
        if (!Pack->Busy() && !bWristUp)
        {
            Pod.Learn(Aimed);
            Pack->Bench();
        }
    }
    else if ((Hit&BUse) && Seal<=0 && Aimed==EPodPart::Fabricator && !bEarlier && !Pod.bFabricating)
    {
        // The damaged fabricator is repaired by hand, with what its own screen counts (D19a). Short of that the press is refused in the
        // game's notice and the machine stalls. So is a press while a material it takes is still an unidentified sample: it has to be
        // found and identified first (director, 19 December, 13:26). With everything carried and known, one press begins the repair and
        // holds the diver at the machine for its three seconds: Fabricate() carries it through and takes the materials when it is done.
        Pod.Learn(Aimed);
        const FReturnRecipe& Needs=FReturnStores::Repair();
        bool bNamed=true;
        for (int32 i=0;i<int32(EOre::Kinds);i++) bNamed&=Needs.Ore[i]<=0 || Stores.Known[i];
        if (Pod.Mending>=0 || Pack->Busy() || bWristUp) {}
        else if (!Stores.Enough(Needs) || !bNamed)
        {
            // The error sound alone, once for each refused press: the stall and the general refusal would only lie over it.
            Sound->Cue(TEXT("Item_Denied"));
            Pack->Tell(Stores.Enough(Needs) ? TEXT("UNIDENTIFIED MATERIALS") : TEXT("MISSING MATERIALS"));
            UE_LOG(LogTemp,Display,TEXT("P02 pod  fabricator repair refused at %s: %d of 2 copper, %d of 1 iron"),*Pod.Clock(),Pod.Copper,Pod.Iron);
        }
        else
        {
            Pod.Mending=0;
            Mends++;
            UE_LOG(LogTemp,Display,TEXT("P02 pod  manual repair begun at %s with %d copper and %d iron carried"),*Pod.Clock(),Pod.Copper,Pod.Iron);
        }
    }
    else if ((Hit&BUse) && Seal<=0 && Aimed==EPodPart::Filter && !bEarlier)
    {
        // Step 06 (director, 21 December, 10:07): the filter opens a screen of its own, merged with the suit's cargo like the
        // fabricator's. The wall only reports. Tend() carries out what is picked there, through Serve().
        if (!Pack->Busy() && !bWristUp && Pod.Mending<0)
        {
            Pod.Learn(Aimed);
            Pack->Station();
        }
    }
    else if ((Hit&BUse) && Seal<=0 && Aimed!=EPodPart::None && Answered==EPodPart::None)
    {
        static const TCHAR* Names[]={TEXT(""),TEXT("filter"),TEXT("fabricator")};
        const int32 i=int32(Aimed);
        Answered=Aimed;
        AnswerEnds=Elapsed+ValveTime;
        Pod.Learn(Aimed);
        UE_LOG(LogTemp,Display,TEXT("P02 pod  %s inspected at %s"),Names[i],*Pod.Clock());
        const bool bFails=Aimed==EPodPart::Filter ? !Pod.bFiltering : !Pod.bFabricating;
        if (bFails && Elapsed>=Failed[i])
        {
            Failed[i]=Elapsed+FaultEvery;
            Sound->Machine(Aimed==EPodPart::Filter?TEXT("Filter_Seat"):TEXT("Fabricator_Stall"),Aimed==EPodPart::Filter?P02::FilterAt:P02::FabricatorAt,true);
        }
    }
    Fabricate(Dt);
    Filtrate(Dt);
    const float SlidWas=Slid;
    Slid=FMath::FInterpConstantTo(Slid,bOpen?1.f:0.f,Dt,1/FMath::Max(DoorTime,.02f));
    // Step 03: the player opened it to get at what is inside, so the equipment screen comes up as the door reaches its stop.
    if (!bEarlier && bOpen && SlidWas<1 && Slid>=1 && Ended<0 && !Pack->Busy()) Pack->Show(true);
    Door->SetRelativeLocation(FVector(0,0,-P02::DoorDrop*FMath::SmoothStep(0.f,1.f,Slid)));
    if (DoorStop) DoorStop->SetWorldLocation(DoorHome+Door->GetRelativeLocation());
    Panels->Show(Pod,Answered);

    // The wrist's pages (director, 18 December): the vitals, then the diver's own log. With the wrist raised, one press turns to the page
    // on the left or on the right, round from the last to the first. The page stays as it was left when the wrist comes down.
    if (bWristUp && Ended<0)
        if (const int32 Turn=((Hit&BForth)?1:0)-((Hit&BBack)?1:0))
        {
            WristPage=(WristPage+Turn+UReturnDials::Leaves)%UReturnDials::Leaves;
            Sound->Page(WristPage==1);
        }
    // The log is held while it is read. The next look at it starts from what is known by then.
    const bool bShown=bWristUp && WristPage==1 && Ended<0;
    if (!bShown || !bReading) Pod.Thought(Headline,Words);
    if (bShown && !bReading) UE_LOG(LogTemp,Display,TEXT("P02 log  %s at %s: %s"),*Headline,*Pod.Clock(),*Words.Replace(TEXT("\n"),TEXT(" / ")));
    bReading=bShown;
}

// ---------------------------------------------------------------------------------------------- the fabricator

void AReturnDiver::Fabricate(float Dt)
{
    if (bEarlier) return;
    // What the recipes and the log go by: only what the diver really carries, as for the repair.
    Pod.Carbon=Stores.Count(EOre::Carbon);
    Pod.Medium=Stores.Has(EMade::Medium);
    Pod.Cassette=Stores.Has(EMade::Cassette);
    Pod.bBand=Haul && Haul->bSaw[int32(EOre::Carbon)];
    // The manual repair (FIRST_HAUL.md: 3 s, committed once on completion). One press began it and it runs while the diver stands
    // still (director, 19 December, 13:26 and 14:01): Tick() breaks it off at the first step, and the trial's end does here. Broken
    // off, every fragment is still in the pack. Done, the materials are taken in one transaction, the lock is heard to seat and
    // the machine runs for the rest of the trial.
    if (Pod.Mending>=0)
    {
        const bool bStays=Ended<0 && Place==EReturnPlace::Cabin && !Pod.bFabricating;
        if (!bStays)
        {
            UE_LOG(LogTemp,Display,TEXT("P02 pod  manual repair broken off after %.1f s at %s, nothing spent"),Pod.Mending,*Pod.Clock());
            Pod.Mending=-1;
            Breaks++;
        }
        else if ((Pod.Mending+=Dt)>=FReturnStores::Repair().Seconds)
        {
            Pod.Mending=-1;
            if (Stores.Pay(FReturnStores::Repair())==EDeny::None)
            {
                Pod.bFabricating=true;
                Pod.Repairs++;
                Sound->Machine(TEXT("Fab_Lock"),P02::FabricatorAt,false);     // on the commit only
                UE_LOG(LogTemp,Display,TEXT("P02 pod  fabricator repaired by hand at %s: 2 copper and 1 iron spent, %d copper %d iron %d carbon left"),*Pod.Clock(),Stores.Count(EOre::Copper),Stores.Count(EOre::Iron),Stores.Count(EOre::Carbon));
            }
        }
    }
    // The job runs on the pod's own time, wherever the diver is and whatever they look at (FIRST_HAUL.md: allow leaving a timed job
    // running). Its output has had its place in the tray since the inputs were taken.
    if (Pod.Job>=0 && Ended<0 && (Pod.JobLeft-=Dt)<=0)
    {
        Stores.Finish();
        Pod.Tray=Pod.Job;
        Pod.Job=-1;
        Pod.JobLeft=0;
        if (Place==EReturnPlace::Cabin) Sound->Machine(TEXT("Fab_Ready"),P02::FabricatorAt,true);   // once, as a part enters the tray. Nobody hears it from the water
        UE_LOG(LogTemp,Display,TEXT("P02 pod  fabricator finished %s at %s, in the tray"),FReturnStores::Recipe(EMade(Pod.Tray)).Name,*Pod.Clock());
    }
    Sound->Run(TEXT("Fab_Engage"),P02::FabricatorAt,Pod.Mending>=0,false);                              // for the whole of the hand repair (director, 23 December)
    Sound->Run(TEXT("Fab_Cycle"),P02::FabricatorAt,Pod.Job>=0 && Pod.JobTime>0 && Ended<0,true);   // for the whole of an assembly, also when the diver looks away
}

// ---------------------------------------------------------------------------------------------- the filter

void AReturnDiver::Filtrate(float Dt)
{
    if (bEarlier) return;
    // Fitting a cassette (FIRST_HAUL.md: 2 s, committed once on completion). It is begun in the filter's screen and runs while that
    // stays open: Tend() gives it up when the socket is picked again or the screen closes. Given up, the cassette is still carried
    // and the old one still fitted. Done, the carried one is taken in one transaction and makes from full. The old one is gone with
    // what it had left. What is stored stays.
    if (Pod.Fitting>=0)
    {
        const int32 Item=Pack->FittingItem;
        const float Before=Pod.Fitting, Cued=FitTime-SeatLead;
        if (Ended>=0 || Place!=EReturnPlace::Cabin)
        {
            UE_LOG(LogTemp,Display,TEXT("P02 pod  cassette fitting broken off after %.1f s at %s, nothing spent"),Pod.Fitting,*Pod.Clock());
            Pod.Fitting=-1;
            Slips++;
            Sound->Cease(TEXT("Filter_Seat"));
        }
        else if ((Pod.Fitting+=Dt)>=FitTime)
        {
            Pod.Fitting=-1;
            if (Before<Cued) Sound->Machine(TEXT("Filter_Seat"),P02::FilterAt,false);   // one long frame went past the start of the cue
            if (Stores.Items.IsValidIndex(Item) && Stores.Items[Item].In==EStore::Suit &&
                !Stores.Items[Item].bPending && Stores.Items[Item].Made==int32(EMade::Cassette))
            {
                // Consume the selected cassette, even when several are carried.
                Stores.Items.RemoveAt(Item);
                Stores.Changes++;
                Pack->Menu=Pack->Carry=Pack->Inspected=-1;
                Pack->bStationDrag=false;
                const float Old=Pod.Filter;
                Pod.Filter=Pod.FilterWhole;
                Pod.Fits++;
                Pod.bSpent=Pod.bFilled=false;
                UE_LOG(LogTemp,Display,TEXT("P02 pod  cassette fitted at %s: 1 cassette spent, the old one had %.0f L left, %d carried"),*Pod.Clock(),Old,Stores.Has(EMade::Cassette));
            }
            else Sound->Cease(TEXT("Filter_Seat"));
        }
        // The cue starts ahead of the commit by as long as its snap takes to come, so the snap is heard as the cassette seats.
        else if (Before<Cued && Pod.Fitting>=Cued) Sound->Machine(TEXT("Filter_Seat"),P02::FilterAt,false);
    }
    const bool bPowered=!Pod.Failing() || Pod.Left>0;
    const bool bRuns=TestFeed && Ended<0;
    const bool bHome=bRuns && Place==EReturnPlace::Cabin;
    const float Whole=Vitals->TankLitres;
    // The cassette makes oxygen on the pod's own time, wherever the diver is, while there is power: into the store, litre for litre,
    // until it is spent. A full store stops it and costs the cassette nothing. Fitting holds it for those two seconds.
    if (bRuns && Pod.bCassette && bPowered && Pod.Fitting<0 && Pod.Filter>0)
    {
        const float Make=FMath::Min3(MakeRate*Dt,Pod.Filter,Pod.StoredWhole-Pod.Stored);
        if (Make>0)
        {
            Pod.Stored=FMath::Min(Pod.StoredWhole,Pod.Stored+Make);
            Pod.Filter-=Make;
            Pod.Made+=Make;
            if (Pod.Filter<.001f)
            {
                Pod.Filter=0;
                UE_LOG(LogTemp,Display,TEXT("P02 filter  cassette spent at %s: %.0f L stored, %.0f L made in all"),*Pod.Clock(),Pod.Stored,Pod.Made);
            }
        }
    }
    if (bHome && Pod.bCassette && Pod.Filter<=0) Pod.bSpent=true;
    // The emergency supply, apart from the filter and whatever its cassette: in the cabin it lifts the connected tank to its floor and
    // no further. A tank above the floor keeps what it has. The floor is in whole tenths of a litre: 15% of 200 would else be a hair
    // over 30, and the wrist rounds up to 31.
    const float Floor=FMath::RoundToFloat(Whole*FMath::Clamp(ReserveFloor,0.f,1.f)*10)/10;
    Pod.bRescue=bHome && Stores.WornTank()>=0 && Vitals->Oxygen<Floor-.001f;
    if (Pod.bRescue)
    {
        const float Give=FMath::Min(ReserveRate*Dt,Floor-Vitals->Oxygen);
        Vitals->Oxygen=FMath::Min(Floor,Vitals->Oxygen+Give);
        Pod.Spared+=Give;
    }
    // The filter owns its tank. Transfer runs on pod time even with the screen closed or the diver away.
    bool bMoved=false, bFull=false;
    const int32 Dock=Stores.FilterTank();
    float* const Into=Dock>=0 ? &Stores.Items[Dock].Litres : nullptr;
    if (Pod.bAsked)
    {
        const TCHAR* Why=nullptr;
        if (!bRuns) Why=TEXT("the trial ended");
        else if (!Into) Why=TEXT("the tank left its slot");
        else if (!bPowered) Why=TEXT("the power is gone");
        else
        {
            const float Give=FMath::Min3(RefillRate*Dt,Whole-*Into,Pod.Stored);
            if (Give>0)
            {
                *Into=FMath::Min(Whole,*Into+Give);
                Pod.Stored=FMath::Max(0.f,Pod.Stored-Give);
                Pod.Given+=Give;
                if (Pod.Fits>0) Pod.bFilled=true;
                bMoved=true;
            }
            if (Whole-*Into<=.001f) { *Into=Whole; bFull=bMoved; Why=TEXT("the tank is full"); }
            else if (Pod.Stored<.001f) { Pod.Stored=0; Why=TEXT("the store is empty"); }
        }
        if (Why)
        {
            Pod.bAsked=false;
            UE_LOG(LogTemp,Display,TEXT("P02 filter  refill ended at %s, %s: %.1f L in the %s tank, %.0f L stored, %.0f L moved in all"),*Pod.Clock(),Why,Into?*Into:0.f,Pod.Slot==2?TEXT("spare"):TEXT("connected"),Pod.Stored,Pod.Given);
        }
    }
    Sound->Refill(Dt,FilterFace->Bounds.Origin,Pod.bAsked,bFull);
    const int32 Feed=Pod.bAsked || bMoved ? 1 : !bHome ? 0 : Pod.bRescue ? 3 : 2;
    if (Feed!=Pod.Feed)
    {
        static const TCHAR* Feeds[]={TEXT("no tank in the cabin"),TEXT("refilling"),TEXT("standing by"),TEXT("emergency supply giving")};
        UE_LOG(LogTemp,Display,TEXT("P02 filter  %s at %s: tank %.1f L, cassette %d%% (%.0f L), %.0f L stored, moved %.0f L, emergency %.0f L"),Feeds[Feed],*Pod.Clock(),Vitals->Oxygen,Pod.Share(),Pod.Filter,Pod.Stored,Pod.Given,Pod.Spared);
        Pod.Feed=Feed;
    }
    Dials->bRescue=Pod.bRescue;
    // One reading for the panel, the wrist and the tank itself.
    Pod.DockLitres=Into ? FMath::FloorToInt32(*Into+.001f) : 0;
    Pod.Tank=Vitals->Oxygen;
    Pod.TankWhole=Whole;
}

void AReturnDiver::Serve(int32 Ask)
{
    // What was picked in the filter's screen. Each is granted whole or refused in the game's notice, and the screen stays for the next.
    const bool bPowered=!Pod.Failing() || Pod.Left>0;
    const int32 Dock=Stores.FilterTank();
    const auto Stop=[this](const TCHAR* Why)
    {
        if (!Pod.bAsked) return;
        Pod.bAsked=false;
        UE_LOG(LogTemp,Display,TEXT("P02 filter  refill ended at %s, %s: %.0f L stored, %.0f L moved in all"),*Pod.Clock(),Why,Pod.Stored,Pod.Given);
    };
    switch (Ask)
    {
    case UReturnPack::AskFit:
        if (Pod.Fitting>=0) break;
        if (Stores.Has(EMade::Cassette)<1)
        {
            Sound->Cue(TEXT("Item_Denied"));
            Pack->Tell(TEXT("NO CASSETTE IN CARGO"));
            UE_LOG(LogTemp,Display,TEXT("P02 pod  cassette fitting refused at %s: none carried, %d%% left in the fitted one"),*Pod.Clock(),Pod.Share());
        }
        else if (Pod.Filter>Pod.FilterLow*Pod.FilterWhole)
        {
            // A cassette with most of its life left is not thrown away for another: the fitted one goes with what it had. Only one
            // that is low or spent is replaced.
            Sound->Cue(TEXT("Item_Blocked"));
            Pack->Tell(TEXT("FITTED CASSETTE NOT LOW"));
            UE_LOG(LogTemp,Display,TEXT("P02 pod  cassette fitting refused at %s: the fitted one has %d%% left"),*Pod.Clock(),Pod.Share());
        }
        else
        {
            Pack->FittingItem=Pack->StationItem;
            Pod.Fitting=0;
            Seats++;
            Sound->Cue(TEXT("Item_Place"));
            UE_LOG(LogTemp,Display,TEXT("P02 pod  cassette fitting begun at %s, %d%% left in the old one"),*Pod.Clock(),Pod.Share());
        }
        break;
    case UReturnPack::AskLoose:
        if (Pod.Fitting>=0)
        {
            UE_LOG(LogTemp,Display,TEXT("P02 pod  cassette fitting given up at the socket after %.1f s at %s, nothing spent"),Pod.Fitting,*Pod.Clock());
            Pod.Fitting=-1;
            Slips++;
            Sound->Cease(TEXT("Filter_Seat"));
            Sound->Cue(TEXT("Item_Place"));
        }
        break;
    case UReturnPack::AskWorn:
    case UReturnPack::AskSpare:
    {
        const bool bWorn=Ask==UReturnPack::AskWorn;
        const int32 Item=bWorn ? Stores.WornTank() : Pack->StationItem;
        if (Dock>=0 || !Stores.Items.IsValidIndex(Item) || (!bWorn && Stores.Items[Item].In!=EStore::Suit) || Stores.DockTank(Item)!=EDeny::None)
        {
            Sound->Cue(TEXT("Item_Blocked"));
            Pack->Tell(Dock>=0 ? TEXT("TANK SLOT OCCUPIED") : TEXT("NO TANK EQUIPPED"));
            break;
        }
        if (bWorn) Vitals->Oxygen=0;
        Pod.Slot=bWorn ? 1 : 2;
        Sound->Cue(TEXT("Item_Place"));
        UE_LOG(LogTemp,Display,TEXT("P02 filter  tank inserted at %s: %.1f L"),*Pod.Clock(),Stores.Items[Item].Litres);
        break;
    }
    case UReturnPack::AskOut:
    case UReturnPack::AskEquip:
    {
        const bool bEquip=Ask==UReturnPack::AskEquip;
        if (Dock<0) break;
        const EDeny Deny=Stores.UndockTank(bEquip,Pack->DropCell);
        if (Deny!=EDeny::None)
        {
            Sound->Cue(TEXT("Item_Blocked"));
            Pack->Tell(FReturnStores::Say(Deny));
            break;
        }
        Stop(TEXT("the tank was taken out"));
        if (bEquip) Vitals->Oxygen=Stores.Items[Dock].Litres;
        Pod.Slot=Stores.FilterTank()>=0 ? 1 : 0;
        Sound->Cue(TEXT("Item_Place"));
        UE_LOG(LogTemp,Display,TEXT("P02 filter  tank removed at %s: %.1f L"),*Pod.Clock(),Stores.Items[Dock].Litres);
        break;
    }
    case UReturnPack::AskRefill:
    {
        if (Pod.bAsked) { Stop(TEXT("stopped at the button")); Sound->Cue(TEXT("Fab_Select")); break; }
        const float Holds=Dock>=0 ? Stores.Items[Dock].Litres : 0;
        if (Dock<0)
        {
            Sound->Cue(TEXT("Item_Denied"));
            Pack->Tell(TEXT("INSERT A TANK"));
        }
        else if (Holds>=Vitals->TankLitres-.05f)
        {
            Sound->Cue(TEXT("Item_Blocked"));
            Pack->Tell(TEXT("TANK ALREADY FULL"));
        }
        else if (!bPowered || Pod.Stored<.05f)
        {
            Sound->Cue(TEXT("Item_Denied"));
            Pack->Tell(bPowered ? TEXT("NO STORED OXYGEN") : TEXT("FILTER HAS NO POWER"));
        }
        else
        {
            Pod.bAsked=true;
            Asks++;
            // Transfer audio starts with the filter's next simulation tick.
            UE_LOG(LogTemp,Display,TEXT("P02 filter  refill asked for at %s: %.1f L in the slot, %.0f L stored"),*Pod.Clock(),Holds,Pod.Stored);
            break;
        }
        UE_LOG(LogTemp,Display,TEXT("P02 filter  refill refused at %s: %s"),*Pod.Clock(),*Pack->Said(Stores));
        break;
    }
    default: break;
    }
}

EDeny AReturnDiver::Make(EMade What)
{
    // One request, granted whole or refused with its reason in the game's notice. A job under way and a part still in the tray both
    // hold the one tray. Nothing is taken from the pack unless the job starts.
    const FReturnRecipe& R=FReturnStores::Recipe(What);
    const EDeny Why=!Pod.bFabricating ? EDeny::Outside : Stores.Order(What);
    if (Why!=EDeny::None)
    {
        Sound->Cue(Why==EDeny::Short ? TEXT("Item_Denied") : TEXT("Item_Blocked"));   // missing materials have the error sound, any other refusal the general one
        Pack->Tell(Why==EDeny::TrayFull ? (Pod.Job>=0 ? TEXT("FABRICATOR BUSY") : TEXT("OUTPUT TRAY OCCUPIED")) : Why==EDeny::Short ? TEXT("MISSING MATERIALS") : TEXT("FABRICATOR OFFLINE"));
        UE_LOG(LogTemp,Display,TEXT("P02 pod  %s refused at %s: %s"),R.Name,*Pod.Clock(),FReturnStores::Say(Why));
        return Why;
    }
    Pod.Job=int32(What);
    Pod.JobLeft=Pod.JobTime=R.Seconds;
    Pod.Jobs++;
    Sound->Cue(TEXT("Fab_Press"));
    UE_LOG(LogTemp,Display,TEXT("P02 pod  fabricator began %s at %s, %.0f s"),R.Name,*Pod.Clock(),R.Seconds);
    if (R.Seconds<=0) Fabricate(0);   // refining is immediate
    return EDeny::None;
}

bool AReturnDiver::Consume(int32 Item)
{
    // One transaction: the ration is gone and its good is done, or neither. A full diver keeps it (FIRST_HOUR.md, one ration at a time).
    if (!Stores.Edible(Item,Scene.bLocker) || Ended>=0) return false;
    const bool bMeal=Stores.Items[Item].Feeds==1;
    if (bMeal ? !Vitals->CanEat() : !Vitals->CanDrink())
    {
        Sound->Cue(TEXT("Item_Blocked"));
        Pack->Tell(bMeal ? TEXT("NOT HUNGRY") : TEXT("NOT THIRSTY"));
        return false;
    }
    if (!Stores.Feed(Item,Scene.bLocker)) return false;
    // The list has closed up behind it, so the screen lets go of whatever place it remembered.
    Pack->Carry=Pack->Menu=Pack->Inspected=-1;
    if (bMeal) Vitals->Eat(); else Vitals->Quench();
    UE_LOG(LogTemp,Display,TEXT("P02 vitals  %s at %.0f s: food %.0f, hydration %.0f, health %.0f, %d meals and %d drinks so far"),
        bMeal?TEXT("ate"):TEXT("drank"),Elapsed,Vitals->Food,Vitals->Drink,Vitals->Health,Stores.Fed[1],Stores.Fed[2]);
    const TCHAR* Clip=bMeal ? TEXT("Eat") : TEXT("Drink");
    if (Body->Length(Clip)>0)
    {
        FeedClip=Clip;
        FeedAt=0;
        bFeedDue=true;                      // Tend sounds it as the glove comes up
        if (!Scene.bLocker) Pack->Hide();   // so the hand is seen. At the locker the screen and its door stay as they are
    }
    else Sound->Ration(bMeal);
    return true;
}

EDeny AReturnDiver::Take()
{
    const EDeny Why=Stores.Collect();
    if (Why==EDeny::None)
    {
        UE_LOG(LogTemp,Display,TEXT("P02 pod  collected %s from the tray at %s, %.1f kg carried"),FReturnStores::Recipe(EMade(Pod.Tray)).Name,*Pod.Clock(),Stores.Load());
        Pod.Tray=-1;
        Pod.Collected++;
        Sound->Cue(TEXT("Fab_Press"));
        Sound->Soft(TEXT("Part_Pickup"),Sound->PartGain);   // the pickup of the ice is breaking rock (sound audit)
    }
    else if (Why!=EDeny::TrayEmpty)
    {
        // A full or heavy pack: the part stays in the tray, and can be collected once there is room.
        Sound->Cue(TEXT("Item_Blocked"));
        Pack->Tell(Why==EDeny::Mass ? TEXT("TOO HEAVY TO CARRY") : TEXT("NO ROOM IN SUIT CARGO"));
        UE_LOG(LogTemp,Display,TEXT("P02 pod  collection refused at %s: %s"),*Pod.Clock(),FReturnStores::Say(Why));
    }
    return Why;
}

double AReturnDiver::Risen() const
{
    return bWristEase ? FMath::SmoothStep(0.f,1.f,Raise) : Raise;
}

bool AReturnDiver::Touching() const
{
    // The aim must meet the mineral itself before any ice, within arm's reach.
    if (Place!=EReturnPlace::Water) return false;
    FHitResult Seen;
    FCollisionQueryParams Query;
    Query.AddIgnoredActor(this);
    Query.bTraceComplex=true;
    return GetWorld()->LineTraceSingleByChannel(Seen,EyeAt(),EyeAt()+Aim.Vector()*Reach,ECC_Visibility,Query) && Seen.GetComponent()==Stone;
}

FBox2D AReturnDiver::Glass(const FVector2D& Screen) const
{
    // Pixel bounds of the wrist screen, projected with the body field of view.
    FBox2D Box(ForceInit);
    const double Tan=FMath::Tan(FMath::DegreesToRadians(P02::HandFov/2));
    FVector Corners[4];
    if (Body->Glass(Corners))
        for (const FVector& C:Corners)
        {
            const FVector V=Eye->GetComponentTransform().InverseTransformPosition(C);
            if (V.X>1) Box+=FVector2D((.5+.5*V.Y/(V.X*Tan))*Screen.X,.5*Screen.Y-.5*V.Z/(V.X*Tan)*Screen.X);
        }
    return Box;
}

void AReturnDiver::Embody(float Dt)
{
    // P01-C. Chooses and blends the approved clips. They move the body only: the eye, the path and the aim stay with the game.
    const bool bSwim=Place==EReturnPlace::Water, bHatch=Place==EReturnPlace::Hatch;
    const double Up=Risen();
    const auto Ease=[Dt](float& Value,double Want,float Rate){ Value=FMath::FInterpConstantTo(Value,float(Want),Dt,Rate); };

    // Walking. Each clip covers its own stride, so the feet keep up with the floor.
    const FVector Flat=FRotator(0,Aim.Yaw,0).UnrotateVector(GetVelocity());
    const double Speed=bSwim||bHatch ? 0. : Flat.Size2D();
    const double Low=FMath::Clamp((P02::StandEye-EyeLift)/(P02::StandEye-P02::CrouchEye),0.,1.);
    const double Run=FMath::Clamp((Speed-Swimmer->Walk)/(Swimmer->WalkFast-Swimmer->Walk),0.,1.);
    Going=FMath::FInterpTo(Going,float(FMath::Min(Speed/60,1.)),Dt,9.f);
    const auto Dry=[this](const TCHAR* Name){ return FString(bAway?TEXT("Empty_"):TEXT(""))+Name; };
    const FString Walk=Dry(TEXT("Cabin_Walk")), Sprint=Dry(TEXT("Cabin_Sprint")), Creep=Dry(TEXT("Cabin_CrouchWalk")), Squat=Dry(TEXT("Cabin_Crouch"));
    const double Pace=FMath::Lerp(FMath::Lerp(Swimmer->Walk*Body->Length(*Walk),Swimmer->WalkFast*Body->Length(*Sprint),Run),Swimmer->MaxWalkSpeedCrouched*Body->Length(*Creep),Low);
    Stride=float(FMath::Frac(Stride+(Flat.X<-5?-1:1)*Speed*Dt/Pace));
    // The crouch clip eases in and out. Undo that, so the knees match the eye at every height.
    FReturnPose Pose=Body->Sample(*Squat,float(FMath::Acos(1-2*Low)/UE_DOUBLE_PI*Body->Length(*Squat)));
    if (Going>.001f)
    {
        FReturnPose Step=Body->Sample(*Walk,Stride*Body->Length(*Walk),true);
        UReturnBody::Blend(Step,Body->Sample(*Sprint,Stride*Body->Length(*Sprint),true),float(Run));
        UReturnBody::Blend(Step,Body->Sample(*Creep,Stride*Body->Length(*Creep),true),float(Low));
        UReturnBody::Blend(Pose,Step,Going);
    }

    // Swimming. Fins only beat while the diver strokes. Coasting lets them settle.
    const double Effort=bSwim ? FMath::Min(Swimmer->Wish.Size(),1.) : 0.;
    Power=FMath::FInterpTo(Power,float(Effort),Dt,Effort>Power?6.f:2.5f);
    Quick=FMath::FInterpTo(Quick,Swimmer->bFast&&bSwim?1.f:0.f,Dt,4.f);
    const double Before=Kick;
    if (Effort>.01) Kick+=float(Dt*FMath::Lerp(1/Body->Length(TEXT("Fin_Cruise")),1/Body->Length(TEXT("Fin_Sprint")),Quick)*FMath::Max(Effort,.5));
    // One audible swell for each full beat at cruise, and for every second one when the fins beat faster.
    const double Beats=Quick>.5 ? 2 : 1;
    if (FMath::FloorToInt(Kick/Beats)!=FMath::FloorToInt(Before/Beats)) Strokes++;
    Ease(Afar,bSwim || (bHatch && Passage>.5) ? 1 : 0,6);
    // Step 03: with nothing in the right hand the fins and the hatch have clips of their own (Art/Equipment/Handling, Free hand). They are
    // as long as the others and differ in the right arm alone, so the beat carries on. The change is made while a tool clip covers the arm
    // entirely: after Tool_Take has eased in, and as Tool_Stow begins to ease out.
    const bool bCovered=HandClip && Body->Length(HandClip)>0;
    const bool bOpenHand=!bCovered ? bAway : !FCString::Strcmp(HandClip,TEXT("Tool_Take")) ? HandAt<.05f : !FCString::Strcmp(HandClip,TEXT("Tool_Stow")) ? HandAt>=Body->Length(HandClip)-.07f : false;
    bFreeHand=!bEarlier && bOpenHand && Body->Length(TEXT("Free_Fin_Cruise"))>0;
    const TCHAR* ClipCruise=bFreeHand?TEXT("Free_Fin_Cruise"):TEXT("Fin_Cruise"), *ClipFast=bFreeHand?TEXT("Free_Fin_Sprint"):TEXT("Fin_Sprint");
    const TCHAR* ClipDive=bFreeHand?TEXT("Free_Hatch_Dive"):TEXT("Hatch_Dive"), *ClipRise=bFreeHand?TEXT("Free_Hatch_Return"):TEXT("Hatch_Return");
    if (Afar>0)
    {
        FReturnPose Swim=Body->Sample(ClipCruise,0);
        FReturnPose Beat=Body->Sample(ClipCruise,float(FMath::Frac(Kick))*Body->Length(ClipCruise),true);
        UReturnBody::Blend(Beat,Body->Sample(ClipFast,float(FMath::Frac(Kick))*Body->Length(ClipFast),true),Quick);
        UReturnBody::Blend(Swim,Beat,Power);
        UReturnBody::Blend(Pose,Swim,Afar);
    }

    // The hatch. Both clips go on for a moment after the path has ended: one unwinds into the cruise, the other straightens the
    // knees and steadies the lamp while the visor lifts. A diver who sets off earlier takes the body along at once.
    if (Place!=EReturnPlace::Cabin) Beat(Dt);
    if (Through<=0) Way=Heading>0?1:0;
    const bool bOff=bSwim ? Effort>.01 : Speed>20 || Low>.02;
    const bool bRest=bSwim ? DiveBeat>=Body->Length(TEXT("Hatch_Dive")) : RiseBeat>=Body->Length(TEXT("Hatch_Return"));
    Ease(Through,bHatch || (Through>0 && !bOff && !bRest) ? 1 : 0,8);
    Ease(Way,Heading>0?1:0,6);
    if (Through>0)
    {
        FReturnPose Crossing=Body->Sample(ClipRise,RiseBeat);
        // With less motion asked for the eye gives less on landing, so the knees do too and the boots stay on the deck.
        if (Place==EReturnPlace::Cabin) UReturnBody::Blend(Crossing,Body->Sample(TEXT("Hatch_Return"),ReturnUpright),float(1-Give()),~(Body->Left|Body->Right));
        UReturnBody::Blend(Crossing,Body->Sample(ClipDive,DiveBeat),Way);
        // Both clips stand on soles a little lower than the deck clips do.
        UReturnBody::Move(Crossing,~(Body->Left|Body->Right),FQuat::Identity,FVector(0,0,Body->Ankle(Body->Sample(TEXT("Cabin_Crouch"),0))-Body->Ankle(Body->Sample(TEXT("Hatch_Return"),ReturnUpright))));
        UReturnBody::Blend(Pose,Crossing,Through);
    }

    // Arms. A reading or a reach lifts the left arm from wherever it was, while the legs carry on.
    double Lifted=Up;
    // A clip with its own ease (bWristEase off) is played as it is. The join to the hanging arm it starts from is over before the hand comes into view.
    if (Raise>0) UReturnBody::Blend(Pose,Body->Sample(TEXT("Wrist_Check"),Raise*Body->Length(TEXT("Wrist_Check"))),bWristEase?float(Up):FMath::SmoothStep(0.f,.45f,Raise),Body->Left|(bAway?0u:Body->Right));
    if (Inspect>=0)
    {
        const float Whole=Body->Length(TEXT("Inspect")), W=FMath::Min3(Inspect/.08f,(Whole-Inspect)/.14f,1.f);
        UReturnBody::Blend(Pose,Body->Sample(TEXT("Inspect"),Inspect),W,Body->Left|Body->Right);
        Lifted=FMath::Max(Lifted,double(W));
    }
    if (Grasp>=0)
    {
        // Step 04: the same reach with the left hand alone, so the scanner and its light stay on the fragment (Art/Expedition/README.md).
        // The raised sweep across the middle of the view is its clip (director, 18 December, 23:35). A package without it reaches as before.
        const TCHAR* Clip=Body->Length(TEXT("Gather"))>0 ? TEXT("Gather") : TEXT("Inspect");
        const float Whole=Body->Length(Clip), W=FMath::Clamp(FMath::Min(Grasp/.08f,(Whole-Grasp)/.14f),0.f,1.f);
        UReturnBody::Blend(Pose,Body->Sample(Clip,Grasp),W,Body->Left);
        Lifted=FMath::Max(Lifted,double(W));
    }
    if (FeedClip)
    {
        // Step 07: a meal or a drink, with the left hand, so a tool stays where it is.
        const float Whole=Body->Length(FeedClip), W=FMath::Clamp(FMath::Min(FeedAt/.08f,(Whole-FeedAt)/.14f),0.f,1.f);
        UReturnBody::Blend(Pose,Body->Sample(FeedClip,FeedAt),W,Body->Left);
        Lifted=FMath::Max(Lifted,double(W));
    }
    // Step 03: taking, swapping and stowing a tool, on the right arm alone (Art/Equipment/Handling). The clip shows the change and never decides it.
    const bool bHandling=HandClip && Body->Length(HandClip)>0;
    if (bHandling)
    {
        const float Whole=Body->Length(HandClip);
        UReturnBody::Blend(Pose,Body->Sample(HandClip,HandAt),FMath::Clamp(FMath::Min(HandAt/.05f,(Whole-HandAt)/.07f),0.f,1.f),Body->Right);
    }
    // Others see the suit as the clips pose it. From here on the arms in Pose move for the wearer's view alone.
    // The stow drops the view arm out of the picture. The suit's own swings down from the shoulder in the same time,
    // close to where a free arm hangs, so it stays joined while the hand changes.
    FReturnPose Suit=Pose;
    const double Drop=FMath::Sin(UE_DOUBLE_PI*FMath::Clamp(Draw/.5,0.,1.));
    Body->Join(Suit,bAway?0.:80*Drop);
    // On deck the body stands upright under the eye while raised arms follow the view. In the water all of it follows.
    // Through the opening it hangs upright, feet first, wherever the diver looks. It lies down only once the head is under.
    Follow=FMath::FInterpTo(Follow,bSwim?1.f:bHatch?float(FMath::SmoothStep(.72,1.,Passage)):0.f,Dt,10.f);
    const FQuat Look=FRotator(Aim.Pitch*(1-Follow),0,0).Quaternion();
    const double Held=bAway && !bHandling ? 0. : 1.;
    // Step 03: a diver can swim with an empty right hand. The free-hand clips pose that arm. Only a package without them keeps the free
    // arm of the view below the picture, as the 15:08 package did.
    const double Lower=!bEarlier && bAway && !bHandling && !bFreeHand ? double(FMath::Max(Afar,Through)) : 0.;
    UReturnBody::Move(Pose,Body->Right,FQuat::Slerp(FQuat::Identity,Look*Hands->GetRelativeRotation().Quaternion(),Held),FVector(0,0,-FMath::Max(34*Drop,60*Lower)));
    UReturnBody::Move(Pose,Body->Left,FQuat::Slerp(FQuat::Identity,Look*Arm->GetRelativeRotation().Quaternion(),Lifted));
    // The body always stands a fixed distance behind the eye, so looking down meets the front of the suit and never its neck.
    // A raised arm and the lamp hand keep their approved place in view. A hanging arm belongs to the body.
    UReturnBody::Move(Suit,~0u,FQuat::Identity,FVector(-BodyBack,0,0));
    UReturnBody::Move(Pose,Body->Left,FQuat::Identity,FVector(-BodyBack*(1-Lifted)*(1-Follow),0,0));
    UReturnBody::Move(Pose,Body->Right,FQuat::Identity,FVector(-BodyBack*(1-Held)*(1-Follow),0,0));
    const FQuat Turned=FRotator(Aim.Pitch*Follow,Aim.Yaw,Bank*Follow).Quaternion();
    Body->SetWorldRotation(Turned);
    // GPT's rule for the hatch: whatever the right hand holds keeps still in view while the helmet panes move.
    const FQuat ToView=FRotator(Aim.Pitch,Aim.Yaw,Bank).Quaternion().Inverse()*Turned;
    if (Steady>0 && Gripped.Num()==Pose.Num())
    {
        FReturnPose Fixed=Gripped;
        UReturnBody::Move(Fixed,Body->Right,ToView.Inverse());
        UReturnBody::Blend(Pose,Fixed,FMath::SmoothStep(0.f,1.f,Steady),Body->Right);
    }
    const bool bMoving=Seal>0 && Seal<1;
    if (bMoving && !bPanes)
    {
        Gripped=Pose;
        UReturnBody::Move(Gripped,Body->Right,ToView);
    }
    bPanes=bMoving;
    if (bMoving) Steady=1; else Ease(Steady,0,6);
    Body->Crown(Suit,Seal);
    Body->Show(Suit,Pose);

    // Device lights follow states that already exist.
    const bool bWarn=Vitals->AirStage()>0 || Vitals->Frost()>0 || Vitals->HeatWarned() || Vitals->FoodStage()>0 || Vitals->DrinkStage()>0 || Vitals->HealthStage()>0;
    if (Body->Status)
    {
        // Its paint is as bright as its light, so an unlit strip is darkened or it would look lit beside the screen.
        Body->Status->SetVectorParameterValue(TEXT("Glow"),FLinearColor(1,.359f,.049f)*(bWarn?4.f:.004f));
        Body->Status->SetVectorParameterValue(TEXT("Tint"),FLinearColor(1,.359f,.049f)*(bWarn?1.f:.05f));
    }
    if (Body->Lens) Body->Lens->SetVectorParameterValue(TEXT("Glow"),FLinearColor(.28f,1,.76f)*(Beam->IsVisible()?2.5f:0.f));
    FVector C[4];
    if (Body->Glass(C)) Spill->SetWorldLocation((C[0]+C[1]+C[2]+C[3])/4-Eye->GetForwardVector()*7);
    Spill->SetIntensity(float(Up)*SpillPower);
}

// ---------------------------------------------------------------------------------------------- equipment

int32 AReturnDiver::Tool() const
{
    const int32 Held=Stores.Held();
    return Held<0 ? 0 : FCString::Strcmp(Stores.Items[Held].Name,TEXT("Lamp")) ? 2 : 1;
}

bool AReturnDiver::LockerNear() const
{
    return Place==EReturnPlace::Cabin && bOpen && Slid>=1 && Parts[int32(EPodPart::Locker)].ComputeSquaredDistanceToPoint(EyeAt())<FMath::Square(FilterReach+40.);
}

void AReturnDiver::Tend(AReturnController* PC,float Dt)
{
    if (bEarlier)
    {
        Pod.bScannerStored=!Pod.bOpenedLocker;   // as Step 02 told it
        Swimmer->Load=0;
        return;
    }
    // The connected tank is the one the vitals breathe from. Its litres are its own, here and wherever it goes next.
    if (const int32 Worn=Stores.WornTank(); Worn>=0) Stores.Items[Worn].Litres=Vitals->Oxygen;

    FPackKeys K;
    const FVector2D Flick(PC->Value(PC->Look));
    K.Point=FVector2D(Flick.X,-Flick.Y)/FMath::Max(PC->MouseDegrees,1e-4f);
    K.Tilt=float(FMath::Clamp(PC->Value(PC->LookStick).X/FMath::Max(PC->StickDegrees*Dt,1e-4f),-1.,1.));
    K.bPad=PC->bGamepad;
    K.bPick=PC->Down(EKeys::LeftMouseButton) || PC->Down(EKeys::Gamepad_FaceButton_Bottom);
    K.bMenu=PC->Down(EKeys::RightMouseButton) || PC->Down(EKeys::Gamepad_FaceButton_Top);
    K.bQuick=PC->Down(EKeys::Gamepad_FaceButton_Left);
    K.bEscape=PC->Down(EKeys::Escape);
    K.bCancel=K.bEscape || PC->Down(EKeys::Gamepad_FaceButton_Right);
    K.bCtrl=PC->Down(EKeys::LeftControl) || PC->Down(EKeys::RightControl);
    K.bAlt=PC->Down(EKeys::LeftAlt) || PC->Down(EKeys::RightAlt);
    K.bUp=PC->Down(EKeys::Gamepad_DPad_Up);
    K.bDown=PC->Down(EKeys::Gamepad_DPad_Down);
    K.bLeft=PC->Down(EKeys::Gamepad_DPad_Left);
    K.bRight=PC->Down(EKeys::Gamepad_DPad_Right);
    K.bPrev=PC->Down(EKeys::Gamepad_LeftShoulder);
    K.bNext=PC->Down(EKeys::Gamepad_RightShoulder);
    K.bPack=PC->Down(FKey(PC->PackKey)) || PC->Down(EKeys::Gamepad_Special_Left);
    K.bBelt=PC->Down(FKey(PC->BeltKey)) || PC->Down(EKeys::Gamepad_RightThumbstick);
    K.bUse=(Buttons&BUse)!=0;
    // During the manual repair the pack, the belt and their pointer rest. A key held through it is no new press afterwards.
    const bool bPackDown=K.bPack;
    if (Pod.Mending>=0) { K=FPackKeys(); K.bPad=PC->bGamepad; }

    Scene.bDry=Place==EReturnPlace::Cabin;          // breathable air. The air cave joins it in Step 08
    Scene.bLocker=LockerNear();
    // A walking or cruising swap is allowed. One at a run or a sprint is not.
    Scene.bSprint=(Buttons&BFast) && (Place==EReturnPlace::Water ? Swimmer->bFast : GetVelocity().Size2D()>Swimmer->Walk+20);
    Scene.bAwake=Ended<0;

    const int32 Granted=Pack->Placed, Refused=Pack->Blocked, WornWas=Stores.WornTank(), HandWas=Stores.Held();
    const bool bWasOpen=Pack->bOpen;
    const bool bWasBusy=Pack->Busy();
    // Step 05: the fabricator's screen shows what the machine is doing, and stays only while the diver stands in the cabin at a machine that runs.
    Pack->Works={Pod.Job,Pod.Tray,Pod.JobLeft,Pod.JobTime};
    if (Pack->bBench && (Place!=EReturnPlace::Cabin || Seal>0 || !Pod.bFabricating)) Pack->bBench=false;
    const bool bWasBench=bBenchWas;
    // Step 06: the filter's screen shows the store, the cassette and the tank in its slot, and stays only in the cabin.
    {
        const bool bPowered=!Pod.Failing() || Pod.Left>0;
        const int32 Dock=Stores.FilterTank();
        FPackStation& F=Pack->Feed;
        F.Stored=Pod.Stored; F.StoredWhole=Pod.StoredWhole;
        F.Rate=Pod.bCassette && bPowered && Pod.Fitting<0 && Pod.Filter>0 && Pod.Stored<Pod.StoredWhole ? MakeRate : 0;
        F.Share=Pod.Share();
        F.Fit=Pod.Fitting<0 ? -1 : FMath::Clamp(Pod.Fitting/FMath::Max(FitTime,.1f),0.f,1.f);
        F.Slot=Pod.Slot; F.bRuns=Pod.bAsked;
        F.Holds=Dock>=0 ? Stores.Items[Dock].Litres : 0; F.TankWhole=Vitals->TankLitres;
    }
    if (Pack->bStation && (Place!=EReturnPlace::Cabin || Seal>0 || bEarlier)) Pack->bStation=false;
    // Step 07: what ails the diver, the gravest first, for the equipment screen.
    {
        TArray<FString>& Ails=Pack->Conditions;
        Ails.Reset();
        const int32 Air=OnTank() ? Vitals->AirStage() : 0;
        if (Vitals->HealthStage()==2) Ails.Add(TEXT("HEALTH CRITICAL"));
        if (Air) Ails.Add(TEXT("LOW AIR"));
        if (Vitals->Frost()>0) Ails.Add(TEXT("COLD"));
        if (Vitals->HeatWarned()) Ails.Add(TEXT("HOT"));
        if (Vitals->DrinkStage()==2) Ails.Add(TEXT("DEHYDRATED"));
        if (Vitals->FoodStage()==2) Ails.Add(TEXT("STARVING"));
        if (Vitals->FoodStage()==1) Ails.Add(TEXT("HUNGRY"));
        if (Vitals->DrinkStage()==1) Ails.Add(TEXT("THIRSTY"));
        if (Vitals->HealthStage()==1) Ails.Add(TEXT("WEAK"));
        Pack->bRecovering=Vitals->Mending() && Vitals->Health<100;
        const TCHAR* Warmth=Vitals->Frost()>0 ? TEXT("COLD") : Vitals->HeatWarned() ? TEXT("HOT") : Vitals->Body<36 ? TEXT("COOL") : Vitals->Body>38 ? TEXT("WARM") : TEXT("STABLE");
        const auto Whole=[](float Value){ return FMath::Clamp(FMath::CeilToInt32(Value),0,999); };
        Pack->Readings=FString::Printf(TEXT("O2 %dL %s HP%d F%d W%d"),Whole(Vitals->Oxygen),Warmth,Whole(Vitals->Health),Whole(Vitals->Food),Whole(Vitals->Drink));
    }
    const int32 ChosenWas=Pack->bBench ? Pack->BenchSel : -1;
    Pack->Advance(Dt,K,Stores,Scene);
    // Interactive review 03 (approved 19 December, 13:09): a tick on a change of recipe only, and a press on an accepted Craft or Collect.
    if (Pack->bBench && ChosenWas>=0 && Pack->BenchSel!=ChosenWas) Sound->Cue(TEXT("Fab_Select"));
    if (const int32 Ask=Pack->BenchAsk; Ask>=0)
    {
        // What was picked there: a recipe, or the tray. Granted whole or refused in the notice, and the screen stays for the next.
        Pack->BenchAsk=-1;
        if (Pack->bBench) { if (Ask<int32(EMade::Kinds)) Make(EMade(Ask)); else Take(); }
    }
    if (Pack->bBench!=bWasBench) UE_LOG(LogTemp,Display,TEXT("P02 pod  fabricator screen %s at %s"),Pack->bBench?TEXT("opened"):TEXT("closed"),*Pod.Clock());
    bBenchWas=Pack->bBench;
    if (const int32 Ask=Pack->StationAsk; Ask>0)
    {
        Pack->StationAsk=0;
        if (Pack->bStation) Serve(Ask);
    }
    if (Pack->bStation!=bStationWas)
    {
        bStationWas=Pack->bStation;
        UE_LOG(LogTemp,Display,TEXT("P02 filter  screen %s at %s"),bStationWas?TEXT("opened"):TEXT("closed"),*Pod.Clock());
        if (!bStationWas && Pod.Fitting>=0)
        {
            // Only cassette fitting needs the diver present.
            UE_LOG(LogTemp,Display,TEXT("P02 pod  cassette fitting given up with the screen after %.1f s at %s, nothing spent"),Pod.Fitting,*Pod.Clock());
            Pod.Fitting=-1;
            Slips++;
            Sound->Cease(TEXT("Filter_Seat"));
        }
    }
    if (K.bPack && !bPackKey && !bWasBusy && !Pack->Busy() && Ended<0 && Place!=EReturnPlace::Hatch) Pack->Show(Scene.bLocker);
    bPackKey=bPackDown;
    if (Pack->bOpen!=bWasOpen) UE_LOG(LogTemp,Display,TEXT("P02 pack  equipment %s at %s, %s"),Pack->bOpen?TEXT("opened"):TEXT("closed"),*Pod.Clock(),Scene.bLocker?TEXT("locker in reach"):TEXT("no container"));
    // Put away at the open locker, the screen takes the door with it, so the next press at the locker opens both again (director, 18 December).
    // Only there: a screen closed anywhere else, or by the trial's end, leaves the door as it is.
    if (bWasOpen && !Pack->bOpen && Scene.bLocker && Ended<0)
    {
        bOpen=false;
        Sound->Machine(TEXT("Locker_Close"),Door->Bounds.Origin,false);
        UE_LOG(LogTemp,Display,TEXT("P02 pod  locker closed with the equipment screen at %s"),*Pod.Clock());
    }
    if (Stores.WornTank()!=WornWas)
    {
        const int32 Worn=Stores.WornTank();
        Vitals->Oxygen=Worn>=0 ? Stores.Items[Worn].Litres : 0;
        UE_LOG(LogTemp,Display,TEXT("P02 pack  worn tank %d: %.1f L"),Worn,Vitals->Oxygen);
    }
    // One cue for each granted transfer and one for each refusal. A change of the hand has its own cue and takes no other.
    if (Pack->Placed!=Granted && Stores.Held()==HandWas) Sound->Cue(TEXT("Item_Place"));
    if (Pack->Blocked!=Refused)
    {
        Sound->Cue(TEXT("Item_Blocked"));
        UE_LOG(LogTemp,Display,TEXT("P02 pack  refused: %s"),*Pack->Said(Stores));
    }

    // Step 07: a ration asked for in the screen. After the cues above, which compare places of the list from before.
    if (const int32 Ask=Pack->FeedAsk; Ask>=0)
    {
        Pack->FeedAsk=-1;
        if (!FeedClip) Consume(Ask);
    }
    if (FeedClip)
    {
        FeedAt+=Dt;
        const bool bMeal=!FCString::Strcmp(FeedClip,TEXT("Eat"));
        if (bFeedDue && Ended<0 && FeedAt>=(bMeal?EatSoundAt:DrinkSoundAt)) { Sound->Ration(bMeal); bFeedDue=false; }
        if (FeedAt>=Body->Length(FeedClip) || Ended>=0) { FeedClip=nullptr; bFeedDue=false; }
    }

    // The right hand. What it owns changed with the transfer. What it shows follows under cover of the clip: a tool is attached below the
    // view as Tool_Take begins, replaced at frame 17 of Tool_Swap and let go at frame 17 of Tool_Stow.
    const int32 Want=Tool();
    const auto Show=[this](int32 What)
    {
        Shown=What;
        bAway=What==0;
        Body->Hold(What);
        Beam->SetVisibility(What==1 && bLampOn);
    };
    if (!HandClip && Want!=Shown)
    {
        HandNext=Want;
        HandAt=0;
        HandClip=Shown==0 ? TEXT("Tool_Take") : Want==0 ? TEXT("Tool_Stow") : TEXT("Tool_Swap");
        Sound->Cue(Shown==0 ? TEXT("Tool_Draw") : Want==0 ? TEXT("Tool_Stow") : TEXT("Tool_Swap"));
        if (Shown==0) Show(Want);
    }
    else if (HandClip)
    {
        HandAt+=Dt;
        if (Shown!=HandNext && HandAt>=17/60.f) Show(HandNext);
        if (HandAt>=FMath::Max(Body->Length(HandClip),.3f)) HandClip=nullptr;
    }

    for (const auto& Part:Stock)
    {
        if (!Part.Value) continue;
        bool bThere=false;
        for (const FReturnItem& I:Stores.Items) bThere|=I.In==EStore::Locker && Part.Key==FName(I.Name);
        if (Part.Value->IsVisible()!=bThere) { Part.Value->SetVisibility(bThere); Part.Value->SetCastShadow(bThere); }
    }
    Pod.bScannerStored=Stores.Items[Stores.Find(TEXT("Scanner"))].In==EStore::Locker;
    Swimmer->Load=float(FMath::Clamp((Stores.Load()-Swimmer->LoadFree)/FMath::Max(FReturnStores::SuitKg-Swimmer->LoadFree,.1f),0.f,1.f));
}

// ---------------------------------------------------------------------------------------------- the haul

void AReturnDiver::Gather(AReturnController* PC,uint32 Hit,float Dt)
{
    if (!Haul) return;
    // The aim itself selects, as at the hatch: hands and sway play no part. The scanner's line leaves from where its light does.
    FHaulSight See;
    See.Eye=EyeAt();
    See.Aim=Aim.Vector();
    See.Up=FRotator(Aim.Pitch,Aim.Yaw,0).RotateVector(FVector::UpVector);
    See.Emitter=Body->Handle();   // the centre of the handle (director, 18 December). The tool is drawn over the world, so the fan leaves from behind it
    See.bFree=Ended<0 && Place==EReturnPlace::Water && !Pack->Busy() && !bWristUp && Raise<=0 && Inspect<0;
    See.bScanner=Shown==2 && !HandClip;
    See.bHold=PC->Down(EKeys::LeftMouseButton) || PC->Down(EKeys::Gamepad_RightTrigger);
    See.bUse=(Hit&BUse) && !bTarget && !bMineral;
    See.Reach=Reach;
    Haul->Advance(Dt,See,Stores);

    // One cue for each thing that happened, and the loop for as long as the sweep fills. Nothing sounds for a kind already known.
    Sound->Hum(Haul->bActive || Pack->Probe==2,Dt);   // Step 05: the same loop while a scan runs in the equipment screen
    if (Haul->bDone) Sound->Cue(TEXT("Scan_Complete"));
    if (Haul->bTook) Sound->Soft(TEXT("Item_Pickup"),Sound->PickupGain,Sound->PickupPitch);
    if (Haul->bDenied)
    {
        Sound->Cue(TEXT("Item_Blocked"));
        Pack->Tell(Haul->Say==EHaulSay::TooHeavy ? TEXT("TOO HEAVY TO CARRY") : TEXT("NO ROOM IN SUIT CARGO"));   // the game's one notice for a refusal
    }
    // Cargo is already settled. A second pickup waits only for the left arm.
    if (Haul->bTook)
    {
        if (Grasp<0) Grasp=0;
        else ++QueuedGrasps;
    }
    if (Grasp>=0)
    {
        const float GatherLength=Body->Length(TEXT("Gather"));
        const float Duration=GatherLength>0 ? GatherLength : Body->Length(TEXT("Inspect"));
        Grasp+=Dt;
        if (Grasp>=Duration)
        {
            if (QueuedGrasps>0) { --QueuedGrasps; Grasp=0; }
            else Grasp=-1;
        }
    }
    if (const int32 Told=Pack->Scanned; Told!=Identified)
    {
        Identified=Told;
        Sound->Cue(TEXT("Scan_Complete"));
        UE_LOG(LogTemp,Display,TEXT("P02 haul  a carried sample was scanned in the equipment screen, %d so far"),Told);
    }

    // What the pod and the log go by: only what the diver really carries, and whether a seam has been seen at all.
    Pod.Copper=Stores.Count(EOre::Copper);
    Pod.Iron=Stores.Count(EOre::Iron);
    Pod.bSeam=Haul->bSeen || Haul->Taken>0;
    if (Scar && Scar->IsVisible()==Pod.bFabricating) Scar->SetVisibility(!Pod.bFabricating);

    Cues->Readout=Ended<0 && !Pack->Busy() && !bWristUp && Haul->Say<EHaulSay::NoRoom ? int32(Haul->Say) : 0;   // a refusal is the notice's to tell
    Cues->Filled=Haul->Progress;
    if (Haul->Say==EHaulSay::Complete || Haul->Say==EHaulSay::Known)
    {
        const FString Name=UReturnHaul::Named(Stores,Haul->SaidOf);
        if (Name!=Cues->Sample || !Cues->SampleIcon)
        {
            Cues->Sample=Name;
            const TCHAR* Icon=FReturnStores::OreIcon(Haul->SaidOf);
            Cues->SampleIcon=LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/P02/Art/%s.%s"),Icon,Icon));
        }
    }
}

// ---------------------------------------------------------------------------------------------- frame

void AReturnDiver::Tick(float Dt)
{
    Super::Tick(Dt);
    auto* PC=Cast<AReturnController>(GetController());
    if (!PC || Dt<=0) return;
    const float Real=Dt;
    Dt=FMath::Min(Dt,.1f);   // keeps the hatch path, helmet and easing steady through a slow frame
    Time+=Dt;
    Elapsed+=Real;
    Frame=FMath::Lerp(Frame,Dt,.08f);
    Slowest=FMath::Max(float(FApp::GetDeltaTime()),Slowest*FMath::Exp(-float(FApp::GetDeltaTime())/4));

    // A blackout that has run its time starts the next trial here, before the eye is placed. Done later in the frame, the first picture of the
    // cabin still had the swimmer's heading and bank (Step 07 check: the top of the torso in view on one frame).
    if (Ended>=BlackoutSeconds) ResetTrial();
    uint32 Now=0, Bit=1;
    for (const auto& Action:{PC->Use,PC->Lamp,PC->Wrist,PC->Detail,PC->Restart,PC->Sway,PC->Quit,PC->Fast,PC->Roll,PC->Trial,PC->Stow,PC->Back,PC->Skip,PC->Forth})
    {
        if (PC->Held(Action)) Now|=Bit;
        Bit<<=1;
    }
    // Blacked out: the diver stops answering. Only the test controls still work.
    const bool bOut=Ended>=0;
    if (bOut) Now&=BDetail|BRestart|BTrial|BQuit;
    uint32 Hit=Now&~Buttons;
    Buttons=Now;
    // Step 03. While the equipment screen is open the diver's own controls rest: no stroke, no turn, no use. Drift, the clock and the vitals go on.
    // The belt's wheel takes the pointer alone, so a swap can be made while moving. A key held through either is no new press afterwards.
    const bool bScreen=Pack->bOpen || Pack->bBench || Pack->bStation, bWheel=Pack->Wheel==1;
    // Step 05 (director, 19 December, 13:26 and 14:01): one press begins the manual repair, and it runs for as long as the diver stands
    // still. The view stays free. A step or a crouch breaks it off, further down. The hands are busy: no use, no screen, no wrist, no lamp.
    const bool bMend=Pod.Mending>=0;
    if (bScreen) { Now&=BDetail; Hit&=BDetail; }
    else if (bMend) { Now&=BDetail|BRestart|BTrial|BQuit; Hit&=BDetail|BRestart|BTrial|BQuit; }
    else if (bWheel) { Now&=~uint32(BQuit|BBack|BForth|BLamp); Hit&=~uint32(BQuit|BBack|BForth|BLamp); }
    if (Hit&BTrial) Trial=EReturnTrial((int32(Trial)+1)%4);
    if (Hit&(BRestart|BTrial)) ResetTrial();
    if (Hit&BDetail) bDetail=!bDetail;
    // The raised wrist has the buttons for its pages, so the lamp keeps its state there (director, 18 December).
    if ((Hit&BLamp) && !bAway && (bEarlier || (Shown==1 && !HandClip && !bWristUp)))
    {
        Beam->ToggleVisibility();
        bLampOn=Beam->IsVisible();
    }
    // Test control for the empty-handed cabin study. The hand drops out of view, and the change happens at the bottom.
    if (bEarlier && (Hit&BStow) && Place==EReturnPlace::Cabin && Draw<=0) Draw=.5f;
    if (Draw>0)
    {
        const bool bHigh=Draw>.25f;
        Draw=FMath::Max(0.f,Draw-Dt);
        if (bHigh && Draw<=.25f && Place==EReturnPlace::Cabin)
        {
            bAway=!bAway;
            Beam->SetVisibility(!bAway);
            Body->Empty(bAway);
        }
    }
    if (Hit&BSway) Comfort=(Comfort+1)%3;
    if (Hit&BRoll) Roll=(Roll+1)%3;
    if (Hit&BQuit) UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);

    const bool bHeld=bOut || bScreen || bWheel;   // the view stays where it is
    const FVector2D Flick=bHeld?FVector2D::ZeroVector:FVector2D(PC->Value(PC->Look));
    const FVector2D Push=bHeld?FVector2D::ZeroVector:FVector2D(PC->Value(PC->LookStick));
    const double Pitch=FMath::Clamp(Aim.Pitch+Flick.Y+Push.Y,-87.,87.);
    // Mouse movement was gathered over the previous frame and stick deflection covers this one. Timing each
    // against its own span gives both devices the same sway, and a slow frame cannot kick the hands.
    FVector2D Rate=Flick/LastReal+Push/Real;
    if (Pitch==Aim.Pitch) Rate.Y=0;
    Aim.Yaw=FRotator::NormalizeAxis(Aim.Yaw+Flick.X+Push.X);
    Aim.Pitch=Pitch;
    LookRate=FMath::Lerp(LookRate,Rate,1-FMath::Exp(-Real/.05));
    LastReal=Real;

    FVector2D Stick=bOut||bScreen?FVector2D::ZeroVector:FVector2D(PC->Value(PC->Move));
    if (Stick.SizeSquared()>1) Stick.Normalize();
    const double Lift=bOut||bScreen?0.:FMath::Clamp(PC->Value(PC->Rise).X,-1.,1.);
    // Moving is how a repair is given up (director, 19 December, 14:01): any step asked for, or a change between standing and crouching, breaks it off with nothing spent.
    if (bMend && (Stick.SizeSquared()>.04 || (Lift<-.5)!=bIsCrouched))
    {
        if (Pod.Mending>=0)
        {
            UE_LOG(LogTemp,Display,TEXT("P02 pod  manual repair broken off by moving after %.1f s at %s, nothing spent"),Pod.Mending,*Pod.Clock());
            Pod.Mending=-1;
            Breaks++;
        }
    }
    const int32 LandedBefore=Landings;
    const FRotator Flat(0,Aim.Yaw,0);
    const FVector At=GetActorLocation();
    const FVector2D Off(FMath::Abs(At.X-P02::HatchMid.X),FMath::Abs(At.Y-P02::HatchMid.Y));
    Swimmer->Wish=FVector::ZeroVector;
    if (Place==EReturnPlace::Cabin)
    {
        Swimmer->MaxWalkSpeed=(Now&BFast)?Swimmer->WalkFast:Swimmer->Walk;
        AddMovementInput(Flat.RotateVector(FVector(Stick.Y,Stick.X,0)));
        if (Lift<-.5) Crouch(); else UnCrouch();
        EyeLift=FMath::FInterpTo(EyeLift,bIsCrouched?P02::CrouchEye:P02::StandEye,Dt,10.f);
        // The eye sinks by exactly what the knees give, so the boots stay where they landed.
        Beat(Dt);
        Sag=Through<=0 ? 0. : Give()*Through*(1-Way)*FMath::Max(0.,Body->Ankle(Body->Sample(TEXT("Hatch_Return"),RiseBeat))-Body->Ankle(Body->Sample(TEXT("Hatch_Return"),ReturnUpright)));
        Eye->SetRelativeLocation(FVector(0,0,EyeLift-Sag-GetCapsuleComponent()->GetScaledCapsuleHalfHeight()));
        // Leaving takes the hatch control. Walking over the opening does nothing, so a cramped cabin causes no accidental dives.
        if ((Hit&BUse) && bTarget) Cross(1);
    }
    else if (Place==EReturnPlace::Water)
    {
        const FVector Stroke=Aim.RotateVector(FVector(Stick.Y>0?Stick.Y:Stick.Y*Swimmer->BackScale,0,0))
            +Flat.RotateVector(FVector(0,Stick.X*Swimmer->StrafeScale,0))+FVector(0,0,Lift);
        Swimmer->Wish=Stroke.GetClampedToMaxSize(1);
        Swimmer->bFast=(Now&BFast) && Stick.Y>.5;
        // P02 asks for one brief inspection. It identifies the mineral and leaves it where it is.
        if ((Hit&BUse) && bMineral && Inspect<0) { Inspect=0; Inspected++; }
        // Coming home stays quick: the prompt, or simply swimming up into the opening.
        const bool bInTrunk=Off.X<P02::HatchHalf.X-5 && Off.Y<P02::HatchHalf.Y-5 && At.Z>P02::Keel-30;
        if (!bOut && (bInTrunk || ((Hit&BUse) && bTarget))) Cross(-1);
    }
    else if (!bOut)
    {
        Pass(Dt);
    }

    const double Pace=Place==EReturnPlace::Water ? FMath::Min(GetVelocity().Size()/Swimmer->Cruise,1.) : 0.;
    const double Tilt=BankMax*(Roll==0?1.:Roll==1?.5:0.);
    Bank=FMath::FInterpTo(Bank,float(FMath::Clamp(LookRate.X*BankGain,-Tilt,Tilt)*Pace),Dt,4.f);
    SetActorRotation(Flat);
    Ring(Dt);
    Eye->SetWorldRotation(FRotator(FMath::Clamp(Aim.Pitch+Knock.X,-89.,89.),Aim.Yaw,Bank+Knock.Y));
    // Both cameras open with the faceplate, for the lens (Visor.h). Everything else reckons with their usual widths.
    Eye->SetFieldOfView(Visor->Widened(float(P02::Fov+Knock.Z)));
    Visor->FOVAngle=Visor->Widened(float(P02::HandFov));

    const double EyeZ=EyeAt().Z;
    const bool bUnder=Place==EReturnPlace::Water || (Place==EReturnPlace::Hatch && EyeZ<P02::Water);
    // The surface strikes the glass at the moment the eye meets it, whichever way the diver is going.
    if (Place==EReturnPlace::Hatch && bUnder!=bWasUnder)
    {
        Visor->Splash(bUnder);
        Strike(bUnder?PlungeBlow:BurstBlow);
        PC->Buzz(bUnder?.9f:.7f,.22f);
        Blows[1]++;
    }
    bWasUnder=bUnder;
    Visor->Advance(Dt,Seal);
    Dials->Leaf=WristPage;
    Dials->Heading=Headline;
    Dials->Lines=Words;
    Dials->Read(*Vitals,Dt,Comfort>0);
    // Helmet. Down before the drop. Up again only when the water has run off and the diver has found their feet.
    const bool bInside=Place==EReturnPlace::Cabin;
    if (Landings!=LandedBefore)
    {
        Strike(LandBlow);
        PC->Buzz(.8f,.16f);
        Blows[2]++;
    }
    Settled=bInside ? Settled+Dt : 0;
    const bool bClose=!bInside || (Seal>0 && (Visor->Running() || Settled<SettleTime));
    Seal=FMath::Clamp(Seal+(bClose?Dt/SealTime:-Dt/UnsealTime),0.f,1.f);
    if (bEarlier && bAway && Place!=EReturnPlace::Cabin && Sealed() && Heading>0)
    {
        // Nobody leaves without the lamp, but a free hand stays free until the helmet is shut. Then the lamp comes up from the belt.
        bAway=false;
        Draw=.25f;
        Beam->SetVisibility(true);
        Body->Empty(false);
    }
    // The hatch takes no orders until its plates have closed behind the last crossing.
    bTarget=!bOut && Open<=0 && (Targeting() || Facing(ExitFace->Bounds.GetBox(),ExitReach)>=0);
    bMineral=!bOut && !bTarget && Touching();
    Tend(PC,Real);
    Gather(PC,Hit,Real);
    Attend(Hit,Real);
    if (Inspect>=0 && (Inspect+=Dt)>=Body->Length(TEXT("Inspect"))) Inspect=-1;
    Open=FMath::Clamp(Open+(Place==EReturnPlace::Hatch?Dt:-Dt),0.f,(Track.Num()-1)/60.f);
    if (TestOpen>=0) Open=TestOpen;
    // The painted plates lie level with the deck and slide under covers 1 cm thick. The delivered track settles them below those
    // first. Closing reads it backwards, so they meet before they rise.
    const int32 Low=FMath::Min(int32(Open*60),Track.Num()-2);
    const FVector2f Leaves=FMath::Lerp(Track[Low],Track[Low+1],Open*60-Low);
    for (int32 i:{0,1}) Leaf[i]->SetRelativeLocation(FVector(0,i?Leaves.X:-Leaves.X,-Leaves.Y));

    // SUR-09. Breathing follows the helmet, effort follows the stroke, and the body's state weakens the next stroke.
    Vitals->Advance(Real,OnTank(),!bUnder,Place==EReturnPlace::Water?Swimmer->Demand:0.f,EyeAt());
    Swimmer->Strength=Vitals->Stroke();
    if (TripFrom>=0)
    {
        TripLow=FMath::Min(TripLow,Vitals->Body);
        TripHigh=FMath::Max(TripHigh,Vitals->Body);
    }
    const int32 Seen=Vitals->AirStage()|(Vitals->Frost()>0?4:0)|(Vitals->Chill()>0?8:0)|(Vitals->HeatWarned()?16:0)|(Vitals->Swelter()>0?32:0)
        |(Vitals->DrinkStage()<<6)|(Vitals->FoodStage()<<8)|(Vitals->HealthStage()<<10);
    if (Seen!=Signs)
    {
        // One line whenever a warning stage begins or ends, so a playtest log shows what the player was shown and when.
        static const TCHAR* Air[]={TEXT("fine"),TEXT("low"),TEXT("critical"),TEXT("empty")};
        UE_LOG(LogTemp,Display,TEXT("P02 vitals  %.0f s: air %s at %.1f L, body %.2f in %.0f degree water%s%s%s%s"),Elapsed,Air[Seen&3],Vitals->Oxygen,Vitals->Body,Vitals->Water,
            Seen&4?TEXT(", frost showing"):TEXT(""),Seen&8?TEXT(", stroke weakened by cold"):TEXT(""),Seen&16?TEXT(", heat warning"):TEXT(""),Seen&32?TEXT(", stroke weakened by heat"):TEXT(""));
        if ((Seen^Signs)>>6)
        {
            static const TCHAR* Want[]={TEXT("fine"),TEXT("low"),TEXT("empty"),TEXT("empty")};
            UE_LOG(LogTemp,Display,TEXT("P02 vitals  %.0f s: hydration %s at %.0f, food %s at %.0f, health %.0f, effort costs %.0f%%, stroke %.0f%%"),Elapsed,Want[(Seen>>6)&3],Vitals->Drink,Want[(Seen>>8)&3],Vitals->Food,
                Vitals->Health,Vitals->Toil()*100,Vitals->Stroke()*100);
        }
        Signs=Seen;
    }
    if (bOut)
    {
        Ended+=Real;
    }
    else if (Vitals->Collapse!=EReturnCollapse::None) End();

    // D49. The hands trail the view in proportion to how fast it turns, then ease back without a rebound.
    // Director, 18 December: the wrist is raised by one press and lowered by the next. The earlier steps' checks hold it, as they were written.
    if (!bWristToggle || bEarlier) bWristUp=(Now&BWrist)!=0;
    else if (Hit&BWrist) bWristUp=!bWristUp;
    Raise=FMath::FInterpConstantTo(Raise,bWristUp?1.f:0.f,Dt,1/FMath::Max(bWristUp?WristUp:WristDown,.02f));
    const double Calm=(Comfort==0?1.:Comfort==1?SwayReduced:0.)*((Raise>.5f||bTarget||bMineral||Aimed!=EPodPart::None||Inspect>=0||(Haul && Haul->Aimed>=0))?SwayClose:1.);
    const FVector2D Want(-SwayYaw*FMath::Tanh(LookRate.X*SwayGain/SwayYaw),-SwayPitch*FMath::Tanh(LookRate.Y*SwayGain*.5/SwayPitch));
    Sway=FMath::Lerp(Sway,Want*Calm,1-FMath::Exp(-Dt/.09));
    const double Up=Risen();
    Hands->SetRelativeRotation(FRotator(Sway.Y,Sway.X,-Sway.X*.4));
    // Q3: the beam follows half of the hand's lag and never strays far from the aim, so what is targeted stays lit.
    BeamArm->SetRelativeLocationAndRotation(FVector(0,6,-9)*Up,FRotator(FMath::Clamp(Sway.Y*BeamShare,-BeamLimit,BeamLimit),FMath::Clamp(Sway.X*BeamShare,-BeamLimit,BeamLimit),0));
    Arm->SetRelativeRotation(FRotator(Sway.Y*.35,Sway.X*.35,0));
    Embody(Dt);
    // The lamp is held low on the right. Let its beam meet the aim at whatever is being looked at, so close work is lit too.
    {
        FHitResult Met;
        FCollisionQueryParams Query;
        Query.AddIgnoredActor(this);
        const double Far=GetWorld()->LineTraceSingleByChannel(Met,EyeAt(),EyeAt()+Aim.Vector()*800,ECC_Visibility,Query) ? FMath::Max(double(Met.Distance),35.) : 800;
        Throw=1/FMath::FInterpTo(1/Throw,1/Far,double(Dt),8.);
        // Within arm's reach it also leaves from nearer the eye, or the lamp would light a spot beside the one in view.
        const FVector From=LampFrom*FMath::Clamp(Throw/180,.2,1.);
        Beam->SetRelativeLocationAndRotation(From,(FVector(Throw,0,0)-From).Rotation());
        // The scanner's light leaves from the same hand and meets the same aim. It is on whenever the scanner is what the hand shows.
        ScanBeam->SetRelativeLocationAndRotation(From,(FVector(Throw,0,0)-From).Rotation());
        ScanBeam->SetVisibility(Shown==2 && !bEarlier);
    }
    if (!TestBeam.IsZero()) BeamArm->SetWorldRotation((TestBeam-Beam->GetComponentLocation()).Rotation());

    // The soles as drawn. A hand's breadth of slack around the surface keeps a hovering diver from stamping on it.
    const FVector Boots=(Body->Where(TEXT("Boot_L"))+Body->Where(TEXT("Boot_R")))/2-FVector(0,0,Sole);
    if (Place==EReturnPlace::Hatch && Boots.Z<P02::Deck-20) bFell=true;
    const bool bTread=bBoots;
    bBoots=Place==EReturnPlace::Water || (Place==EReturnPlace::Hatch && Boots.Z<P02::Water+(bBoots?3:0));
    SinceBoots+=Dt;
    if (bBoots && !bTread && Place==EReturnPlace::Hatch && Heading>0 && SinceBoots>=BootAgain)
    {
        // The first and smaller blow of a dive. Leaving, the boots only slip out.
        Strike(BootBlow);
        PC->Buzz(.45f,.1f);
        Blows[0]++;
        SinceBoots=0;
    }

    Wet=FMath::FInterpTo(Wet,bUnder?1.f:0.f,Dt,8.f);
    FReturnHeard Heard;
    Heard.bCrossing=Place==EReturnPlace::Hatch;
    Heard.bRising=Heard.bCrossing && Heading<0;
    Heard.bBoots=bBoots;
    Heard.Boots=Boots;
    Heard.Breach=Emerge();
    Heard.Landings=Landings;
    Heard.Shut=Seal;
    Heard.bCalm=Comfort>0;
    Heard.Ear=EyeAt();
    Heard.Pod=FVector(P02::HatchMid.X,P02::HatchMid.Y,P02::Keel);
    Heard.Aim=Aim;
    Heard.bUnder=bUnder;
    Heard.bClosing=bClose;
    Heard.bSealed=Sealed();
    Heard.bLamp=Beam->IsVisible();
    Heard.bWrist=bWristUp;
    Heard.bOut=Ended>=0;
    Heard.Effort=Place==EReturnPlace::Water?Swimmer->Demand*Vitals->Toil():0.f;   // a hungry diver is heard to work harder
    Heard.Fatigue=Swimmer->Fatigue;
    Heard.Breathless=Vitals->Breathless;
    Heard.Strokes=Strokes;
    Heard.Air=Stores.WornTank()<0 && Place==EReturnPlace::Cabin ? 0 : Vitals->AirStage();
    Heard.Need=Ended>=0 ? 0 : (Vitals->FoodStage()>0?1:0)|(Vitals->FoodStage()>1?2:0)|(Vitals->DrinkStage()>0?4:0)|(Vitals->DrinkStage()>1?8:0)
        |(Vitals->HealthStage()>0?16:0)|(Vitals->HealthStage()>1?32:0);
    Heard.Strain=FMath::Max3(Vitals->Hunger(),Vitals->Thirst(),Vitals->Frail());
    Heard.bRelief=Stores.Fed[1]+Stores.Fed[2]>FedWas;
    FedWas=Stores.Fed[1]+Stores.Fed[2];
    Heard.bExposed=Vitals->Chill()>0 || Vitals->Swelter()>0;
    Heard.Call=P02::Call;
    Heard.bCall=Trial==EReturnTrial::Standard && (Inspected>0 || At.X>P02::Mineral.X+1200);
    Sound->Advance(Real,Heard);
    Water->Advance(Real,Heard);
    // A held lamp would whiten anything at arm's length. Ease it down with the distance it lights, quickly but never in one frame.
    {
        FHitResult Lit;
        FCollisionQueryParams Query;
        Query.AddIgnoredActor(this);
        const FVector From=Beam->GetComponentLocation();
        const double Far=GetWorld()->LineTraceSingleByChannel(Lit,From,From+Beam->GetForwardVector()*BeamEase,ECC_Visibility,Query) ? Lit.Distance : BeamEase;
        Near=FMath::FInterpTo(Near,float(FMath::Max(FMath::Square(Far/BeamEase)*FMath::Lerp(double(BeamClose),1.,FMath::SmoothStep(.6*BeamEase,double(BeamEase),Far)),.001)),Dt,7.f);
    }
    Beam->SetIntensity(bUnder?BeamWet*Near:BeamDry);
    ScanBeam->SetIntensity(bUnder?ScanWet:ScanDry);
    ScanBeam->SetAttenuationRadius(ScanFar);
    ScanBeam->SetOuterConeAngle(ScanCone);
    ScanBeam->SetInnerConeAngle(ScanCone*.3f);
    // The scanner's light gives the arm a small share of that as well, or the hand that holds it would be a black shape before its own light.
    Fill->SetIntensity(!Beam->IsVisible() ? (bUnder?(ScanBeam->IsVisible()?FillWet*ScanFill:0.f):FillDry*.5f) : bUnder?FillWet:FillDry);
    Fill->SetLightColor(bUnder?FLinearColor(.6f,.85f,1):FLinearColor(1,.78f,.55f));
    // The recovery lamps flash with the pod's call. Its clock runs whether or not anything can be heard, so light, trace and sound
    // stay together. A frame longer than the flash still shows it.
    const float Since=Sound->SinceBeacon;
    const bool bLit=Since>=0 && Since<FMath::Max(FlashTime,Real);
    if (bLit!=bFlash)
    {
        bFlash=bLit;
        FlashFrame=GFrameCounter;
    }
    // A steady amber pilot and a brief flash. Both sink into the dark together, with everything they light (WORLD-04, Step 4).
    HomeFar=float(FVector::Dist(EyeAt(),FVector(86,0,-82)));
    HomeSeen=1-FMath::SmoothStep(HomeFull,FMath::Max(HomeGone,HomeFull+1),HomeFar);
    for (auto& L:Recovery) L->SetIntensity((bLit?FlashPower:PilotPower)*HomeSeen);
    // Nothing else on the pod may give it away either: the hatch from below, or a lit window.
    const float Left=1-FMath::SmoothStep(PodFull,FMath::Max(HomeGone,PodFull+1),HomeFar);
    if (Left!=PodSeen)
    {
        PodSeen=Left;
        for (int32 i=0;i<Shining.Num();i++) Shining[i]->SetVectorParameterValue(TEXT("Glow"),Shine[i]*Left);
        for (int32 i=0;i<Rooms.Num();i++) if (RoomPower[i]>0) Rooms[i]->SetIntensity(RoomPower[i]*Left);
        ClockLit=-1;
    }
    // From five minutes to the last second the whole lit readout breathes between full and ClockLow, smoothly, once every ClockBeat. It follows
    // the clock itself, so it starts full at 05:00 and stands still whenever the clock does. At zero it is steady, as it is with reduced
    // motion, after a reset and once the cells are in. Only the light changes: the digits are never redrawn for it and never go out.
    ClockSeen=Pod.Stage()==2 && Pod.Failing() && Comfort==0
        ? 1-(1-ClockLow)*.5f*(1-float(FMath::Cos(2*PI*(FReturnPod::Warning-Pod.Left)/FMath::Max(ClockBeat,.1f)))) : 1;
    ClockLight=TestClock>=0 ? TestClock : ClockShare(ClockSeen);
    if (ClockLight!=ClockLit && Shining.IsValidIndex(ClockShine))
    {
        ClockLit=ClockLight;
        Shining[ClockShine]->SetVectorParameterValue(TEXT("Glow"),Shine[ClockShine]*PodSeen*ClockLight);
    }
    {
        const FVector Home=Heard.Pod-Heard.Ear;
        // In the pod the prompt waits until the visor is out of the way. It goes once a station has answered.
        const bool bFree=Ended<0 && Inspect<0 && !Pack->Busy(), bWet=bFree && Place==EReturnPlace::Water, bDry=bFree && Place==EReturnPlace::Cabin && Seal<=0;
        // Step 04 (director, 18 December): the damaged fabricator and the cell bank are used like everything else, with the key at the
        // aim and INTERACT beside it. Nothing of what is carried or missing is said there: a refusal comes after the press. The filter
        // is asked as before, and a working fabricator offers nothing until it has something to make (Step 05).
        // Step 05: the fabricator keeps the offer once it runs, for its recipes and its tray. While the hand mends it there is nothing to press.
        // Step 06: the filter is used the same way, for its cassette. While the hand fits one there is nothing to press.
        const bool bRepair=!bEarlier && bDry && (Aimed==EPodPart::Cells || (Aimed==EPodPart::Fabricator && Pod.Mending<0) || Aimed==EPodPart::Filter);
        // Aimed at, the damaged machine shows what its repair takes against what is carried, before any press (director, 19 December,
        // 13:26). It stays through the repair itself, with its bar.
        bService=!bEarlier && Ended<0 && (Pod.Mending>=0 || (bDry && !bWristUp && Aimed==EPodPart::Fabricator && !Pod.bFabricating));
        const bool bGather=Haul && bWet && !bTarget && Haul->bNear;
        Cues->bStrip=!bEarlier && Ended<0;
        Cues->bFlip=bWristUp;
        Cues->KeyScan=PC->bGamepad?TEXT("RT"):TEXT("LMB");
        Pack->bFoot=Cues->bStrip;
        Pack->bFootWrist=bWristUp;
        Pack->FootTool=HandClip ? 0 : Shown;
        Pack->FootBelt=PC->BeltKey.ToString();
        Pack->FootPack=PC->PackKey.ToString();
        Cues->bLit=bDry && (Aimed==EPodPart::Filter || Aimed==EPodPart::Fabricator || Aimed==EPodPart::Cells);
        Cues->Read(float(FMath::RadiansToDegrees(FMath::Atan2(Home.Y,Home.X))-Aim.Yaw),Since,
            bWet && bTarget ? EReturnOffer::Enter : bDry && bTarget ? EReturnOffer::Exit
            : bDry && Aimed==EPodPart::Locker ? (Slid!=(bOpen?1.f:0.f) ? EReturnOffer::None : bOpen ? EReturnOffer::Close : EReturnOffer::Open)
            : bGather ? EReturnOffer::Gather
            : bRepair ? EReturnOffer::Interact
            : (bWet && bMineral) || (bDry && Aimed!=EPodPart::None && Answered==EPodPart::None && bEarlier) ? EReturnOffer::Inspect : EReturnOffer::None,PC->bGamepad);
    }
    Cloud(Dt);
    if (bRoute) Route(Real);
}

void AReturnDiver::Cloud(float Dt)
{
    Murk=FMath::FInterpConstantTo(Murk,bWasUnder?1.f:0.f,Dt,1/FMath::Max(bWasUnder?MurkIn:MurkOut,.01f));
    if (TestMurk>=0) Murk=TestMurk;
    const float Dense=FMath::Lerp(FogDry,FogWet,Murk);
    Fog->SetFogDensity(Dense);
    // The same lights stand in the air of the cabin and shine into the sea. Only one of the two is looked at through water.
    for (auto& L:Rooms) L->SetVolumetricScatteringIntensity(FMath::Lerp(.35f,RoomVeil,Murk));

    const FTransform View=Eye->GetComponentTransform();
    // Near the pod the recovery lamps are made brighter by what the water between takes away, in each color. HomeSeen then puts them out.
    if (Pulse)
    {
        const double Metres=HomeFar/100;
        const double Carry=FMath::Min(FMath::Exp(Dense*.05*Metres),double(CarryMost));   // the fog's own measure: density/1000 a cm, halved
        const FVector Kept=FMath::Lerp(FVector::OneVector,Visor->Left(Metres),double(Murk));
        // The glass itself is far brighter than a screen can show. It must fall faster than its halo to be seen to dim at all.
        const float Strong=float(Carry)*(bFlash?FlashGlow:PilotGlow)*HomeSeen*HomeSeen*HomeSeen;
        Pulse->SetVectorParameterValue(TEXT("Glow"),FLinearColor(float(1/Kept.X),.4205f/float(Kept.Y),.0619f)*Strong);
        Visor->Beckon(View.InverseTransformPosition(FVector(90,-66,-82)),View.InverseTransformPosition(FVector(90,66,-82)),
            (bFlash?HomeFlash:1)*HomePower*FMath::SmoothStep(8.,22.,FMath::Min(Metres,HomeFull/100.))*float(FMath::Exp(-Metres/150))*HomeSeen);   // grows no further once the lamps begin to fade
    }

    const bool bLamp=Beam->IsVisible();
    {
        // The soft part of the beam knows no shadows, so it must end where the lamp's aim meets something.
        FHitResult Met;
        FCollisionQueryParams Query;
        Query.AddIgnoredActor(this);
        const FVector From=Beam->GetComponentLocation();
        const double Far=GetWorld()->LineTraceSingleByChannel(Met,From,From+Beam->GetForwardVector()*ShaftLong,ECC_Visibility,Query) ? FMath::Max(double(Met.Distance),60.) : ShaftLong;
        Reached=FMath::FInterpTo(Reached,Far,double(Dt),10.);
    }
    Visor->Shine(View.InverseTransformPosition(Beam->GetComponentLocation()),View.InverseTransformVector(Beam->GetForwardVector()),Reached,bLamp?.4f+.6f*Near:0.f);
    for (int32 i:{0,1})
    {
        Silt[i]->SetVisibility(Murk>0 && bLamp);
        Grain[i]->SetVectorParameterValue(TEXT("Flow"),FLinearColor(SiltDrift*Time));
        Grain[i]->SetVectorParameterValue(TEXT("Lamp"),FLinearColor(Beam->GetComponentLocation()));
        Grain[i]->SetVectorParameterValue(TEXT("Aim"),FLinearColor(Beam->GetForwardVector()));
        Grain[i]->SetVectorParameterValue(TEXT("Cone"),FLinearColor(FMath::Cos(FMath::DegreesToRadians(Beam->OuterConeAngle)),FMath::Cos(FMath::DegreesToRadians(Beam->InnerConeAngle)),SiltGlow*Murk));
    }

    // Where the head of the lamp is on the arms' own picture, for the veil of light around it.
    const FVector Head=View.InverseTransformPosition(Body->Where(TEXT("Lamp")))+FVector(23,0,-3);
    const double Wide=FMath::Tan(FMath::DegreesToRadians(P02::HandFov/2)), Deep=FMath::Max(Head.X,10.);
    FVector2D Size(1280,720);
    if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(Size);
    Visor->Soak(Murk,FVector2D(.5+.5*Head.Y/(Deep*Wide),.5-.5*Head.Z/(Deep*Wide)*Size.X/FMath::Max(Size.Y,1.)),bLamp?1.f:0.f);
}

// ---------------------------------------------------------------------------------------------- display

void AReturnHUD::BeginPlay()
{
    Super::BeginPlay();
    Seal=LoadObject<UTexture2D>(nullptr,TEXT("/Game/P02/Art/Glass_Seal.Glass_Seal"));
    Scuffs=LoadObject<UTexture2D>(nullptr,TEXT("/Game/P02/Art/Glass_Scuffs.Glass_Scuffs"));
bool bWhole=Seal && Scuffs;
    for (const TCHAR* Name:{TEXT("Frost_Rime"),TEXT("Frost_Spread"),TEXT("Heat_Edge"),TEXT("Heat_Rise"),TEXT("Breath_Peripheral"),TEXT("Breath_Narrow")})
    {
        Exposure.Add(LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/P02/Art/Glass_%s.Glass_%s"),Name,Name)));
        bWhole&=Exposure.Last()!=nullptr;
    }
    // What is on the glass goes through the band of the faceplate, each picture in its own instance of M_Pane.
    if (auto* Band=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/P02/Art/M_Pane.M_Pane")); Band && bWhole)
        for (UTexture2D* Still:{Scuffs.Get(),Exposure[0].Get(),Exposure[1].Get(),Exposure[2].Get(),Exposure[3].Get()})
        {
            Panes.Add(UMaterialInstanceDynamic::Create(Band,this));
            Panes.Last()->SetTextureParameterValue(TEXT("Still"),Still);
        }
    else bWhole=false;
    if (!bWhole) UE_LOG(LogTemp,Error,TEXT("P02 art  visor glass is missing"));
}

void AReturnHUD::DrawHUD()
{
    Super::DrawHUD();
    const auto* D=Cast<AReturnDiver>(GetOwningPawn());
    const auto* PC=Cast<AReturnController>(GetOwningPlayerController());
    if (!D || !PC || !Canvas) return;
    const UReturnVitals* V=D->Vitals;
    const FVector2D Size(Canvas->SizeX,Canvas->SizeY);
    const float Unit=Size.Y/720.f;
    const FLinearColor Phosphor(FColor(0x65,0xF4,0x77));
    const bool bPad=PC->bGamepad;
    float W,H;
    // Text with two soft rings of bleed behind a sharp core, the pair at 70% as approved.
    const auto Mark=[this,Unit](const FString& Text,const FLinearColor& Color,float X,float Y,float Scale)
    {
        for (int32 i=0;i<16;i++)
        {
            const float Out=(i<8?1.15f:3.f)*Unit, Turn=i*PI/4;
            DrawText(Text,Color.CopyWithNewOpacity(.7f*(i<8?.1f:.035f)),X+Out*FMath::Cos(Turn),Y+Out*FMath::Sin(Turn),nullptr,Scale);
        }
        DrawText(Text,Color,X,Y,nullptr,Scale);
    };

    // The mask itself. It comes down with the faceplate and leaves with it, beneath every mark.
    const float Drop=-(1-FMath::SmoothStep(0.f,1.f,D->Seal))*Size.Y;
    if (D->Seal>0 && Panes.Num()==5 && Seal)
    {
        // Scratches are in the glass. The band along its edge bends them as it bends the view behind them. The rim is the helmet's own
        // edge, which the band lies within, and stays as it is drawn.
        D->Visor->Pane(Canvas,Panes[0],Drop,FLinearColor(1,1,1,D->Beam->IsVisible()?1.f:.35f));
        DrawTexture(Seal,0,Drop,Size.X,Size.Y,0,0,1,1);
    }

    // What exposure does to the view, beneath every mark. Each second layer joins the first as the condition worsens.
    const auto Layer=[this,&Size,D](int32 Which,float Strength,float Down,bool bGlass)
    {
        if (Strength<=0 || !Exposure[Which]) return;
        const FLinearColor Ink(1,1,1,FMath::Min(Strength,1.f));
        if (bGlass && Panes.IsValidIndex(Which+1)) D->Visor->Pane(Canvas,Panes[Which+1],Down,Ink);
        else DrawTexture(Exposure[Which],0,Down,Size.X,Size.Y,0,0,1,1,Ink);
    };
    const float Hot=V->HeatWarned() ? FMath::Clamp((V->Body-V->HeatWarn)/(V->HeatCollapse-V->HeatWarn),0.f,1.f) : 0;
    if (D->Seal>0)
    {
        Layer(0,V->Frost()*4,Drop,true);     // frost and the amber edge are on the glass, bend with it and leave with it
        Layer(1,V->Frost()*1.5f-.5f,Drop,true);
        Layer(2,Hot*4,Drop,true);
        Layer(3,Hot*1.5f-.5f,Drop,true);
    }
    Layer(4,V->Breathless*2,0,false);        // failing breath is in the diver's own eyes
    Layer(5,V->Breathless*2-1,0,false);

    if (D->Seal>0)
    {
        // The visor carries its instruments, so they arrive and leave with the glass (D44).
        // Step 04: they stand above the control strip, which keeps the bottom of the screen.
        D->Dials->Glass(Canvas,Drop-(D->Cues->bStrip ? FMath::RoundToFloat(UReturnCues::StripHigh*Unit) : 0.f),*D->Visor);
    }
    D->PromptRow();
    D->Cues->Glass(Canvas,D->Seal>0?Drop:0,D->Seal>0?D->Visor.Get():nullptr);
    // Step 03: the equipment screen and the belt's wheel lie over the visor's instruments and the pod's trace (director, 18 December). The
    // screen's own header carries the place, the tank and what the instruments warn of.
    if (!D->bEarlier)
    {
        // Step 04: the controls along the bottom are the screen's own row, in play as when it is open, and what the scanner reports is
        // told in the same style (director, 18 December).
        D->Pack->Foot=0;
        D->Pack->Draw(Canvas,D->Stores,D->Scene);
        if (const int32 Say=D->Cues->Readout; Say && !D->Pack->bOpen)
        {
            // A piece already known is named with its picture and no heading (director, 18 December, 23:33).
            static const TCHAR* Heads[]={TEXT(""),TEXT(""),TEXT("SCANNING"),TEXT("SCAN COMPLETE"),TEXT("")};
            const FString Head=Say==1 ? FString::Printf(TEXT("HOLD %s TO SCAN"),*D->Cues->KeyScan) : FString(Heads[FMath::Clamp(Say,0,4)]);
            D->Pack->Scan(Canvas,Head,Say<=2?D->Cues->Filled:-1.f,D->Cues->SampleIcon,D->Cues->Sample);
        }
        // Step 05: what the manual repair takes, in the screen's own style, while the damaged machine is aimed at and while it is mended.
        else if (D->bService && !D->Pack->bOpen)
        {
            D->Pack->Service(Canvas,D->Stores,D->Pod.Mending<0 ? -1.f : D->Pod.Mending/FMath::Max(FReturnStores::Repair().Seconds,.1f));
        }
    }
    if (D->Ended>=0)
    {
        DrawRect(FLinearColor(0,0,0,FMath::Clamp(D->Ended/1.2f,0.f,1.f)),0,0,Size.X,Size.Y);
        if (D->Ended>1.5f)
        {
            // The reason stays in the readout and the log, so a tester can be asked what they think happened first.
            static const TCHAR* Causes[]={TEXT(""),TEXT("empty tank"),TEXT("cold"),TEXT("heat"),TEXT("starvation"),TEXT("dehydration")};
            const FString Card=D->bDetail ? FString::Printf(TEXT("TRIAL ENDED   /   blackout from %s   /   restarting"),Causes[int32(D->Cause)]) : FString(TEXT("TRIAL ENDED   /   restarting"));
            GetTextSize(Card,W,H,nullptr,1.3f*Unit);
            Mark(Card,Phosphor,Size.X/2-W/2,Size.Y/2,1.3f*Unit);
        }
    }

    static const TCHAR* Trials[]={TEXT("standard"),TEXT("low tank"),TEXT("cold exposure"),TEXT("heat exposure")};
    TArray<FString> Lines;
    if (D->bDetail)
    {
        const FVector At=D->GetActorLocation();
        const double Speed=D->GetVelocity().Size();
        static const TCHAR* Places[]={TEXT("cabin"),TEXT("hatch"),TEXT("water")};
        static const TCHAR* Comforts[]={TEXT("normal"),TEXT("reduced"),TEXT("off")};
        static const TCHAR* Rolls[]={TEXT("normal"),TEXT("half"),TEXT("off")};
        Lines.Add(FString::Printf(TEXT("P02  %s   %.0f FPS, slowest %.0f ms   %02d:%02d   %s   %.2f m/s   effort %.2f   fatigue %.2f   stroke %.0f%%   helmet %.0f%%   air %s"),
            Trials[int32(D->Trial)],1.f/FMath::Max(D->Frame,.0001f),D->Slowest*1000,int32(D->Elapsed)/60,int32(D->Elapsed)%60,Places[int32(D->Place)],Speed/100.,
            D->Swimmer->Demand,D->Swimmer->Fatigue,V->Stroke()*100,D->Seal*100.f,D->OnTank()?TEXT("tank"):TEXT("cabin")));
        Lines.Add(FString::Printf(TEXT("tank %.1f L   use %.1f L/min   %.3f L/m   breath lost %.0f%%   body %.2f toward %.2f   water %.0f   frost %.0f%%   cold %.0f%%   heat %.0f%%   health %.0f   food %.0f   hydration %.0f"),
            V->Oxygen,V->Use,Speed>20?V->Use/60/(Speed/100):0.,V->Breathless*100,V->Body,V->Target,V->Water,V->Frost()*100,V->Chill()*100,V->Swelter()*100,V->Health,V->Food,V->Drink));
        Lines.Add(FString::Printf(TEXT("power %s   clock seen at %.0f%%   locker %s   known: filter %d  fabricator %d"),*D->Pod.Clock(),D->ClockSeen*100,D->bOpen?TEXT("open"):TEXT("shut"),D->Pod.bKnowsFilter,D->Pod.bKnowsFabricator));
        if (D->Pod.bCassette)
        {
            static const TCHAR* Feeds[]={TEXT("no tank in the cabin"),TEXT("refilling"),TEXT("standing by"),TEXT("emergency supply giving")};
            Lines.Add(FString::Printf(TEXT("filter  cassette %d%%, %.0f of %.0f L   stored %.0f of %.0f L   %s   made %.0f L   moved %.0f L   emergency %.0f L   fitted %d"),D->Pod.Share(),D->Pod.Filter,D->Pod.FilterWhole,D->Pod.Stored,D->Pod.StoredWhole,Feeds[FMath::Clamp(D->Pod.Feed,0,3)],D->Pod.Made,D->Pod.Given,D->Pod.Spared,D->Pod.Fits));
        }
        {
            const FReturnStores& S=D->Stores;
            const auto Named=[&S](int32 i){ return i<0 ? TEXT("none") : S.Items[i].Label; };
            Lines.Add(FString::Printf(TEXT("load %.1f of %.0f kg, counted %.0f%%   hands %s   belt %s, %s   tank A %.0f L, B %.0f L in %s   locker %.1f kg   moves %d, refused %d"),
                S.Load(),FReturnStores::SuitKg,D->Swimmer->Load*100,Named(S.Held()),Named(S.At(EStore::Belt,0,0)),Named(S.At(EStore::Belt,1,0)),
                S.WornTank()>=0?S.Items[S.WornTank()].Litres:0.f,S.Spare()>=0?S.Items[S.Spare()].Litres:0.f,S.Spare()>=0?FReturnStores::Named(S.Items[S.Spare()].In):TEXT("none"),S.Mass(EStore::Locker),D->Pack->Placed,D->Pack->Blocked));
        }
        if (const UReturnHaul* Hauled=D->Haul)
            Lines.Add(FString::Printf(TEXT("haul  aim %d%s   sweep %.0f%%   scans %d  notices %d  taken %d  refused %d  queued reaches %d   known Cu %d Fe %d C %d ice %d   carried Cu %d Fe %d C %d ice %d   in the ice Cu %d Fe %d C %d ice %d"),
                Hauled->Aimed,Hauled->bNear?TEXT(" in reach"):TEXT(""),Hauled->Progress*100,Hauled->Scans,Hauled->Notices,Hauled->Taken,Hauled->Refused,D->QueuedGrasps,
                D->Stores.Known[0],D->Stores.Known[1],D->Stores.Known[2],D->Stores.Known[3],
                D->Stores.Count(EOre::Copper),D->Stores.Count(EOre::Iron),D->Stores.Count(EOre::Carbon),D->Stores.Count(EOre::Ice),
                Hauled->Left(EOre::Copper),Hauled->Left(EOre::Iron),Hauled->Left(EOre::Carbon),Hauled->Left(EOre::Ice)));
        Lines.Add(FString::Printf(TEXT("hatch %.1f m   level %+.1f m   sway %s %+.1f   roll %s   wrist %s   breath %.1f s   %s"),
            FVector::Dist(At,FVector(P02::HatchMid.X,P02::HatchMid.Y,P02::Keel))/100.,At.Z/100.,Comforts[D->Comfort],D->Sway.X,Rolls[D->Roll],
            D->bWristToggle?TEXT("toggle"):TEXT("hold"),D->Sound->Cycle,bPad?TEXT("controller"):TEXT("keyboard")));
    }
    else if (D->Time<12 && D->Ended<0)
    {
        Lines.Add(FString::Printf(TEXT("E U R O P A   /   P02    THE FIRST HOUR   /   %s"),Trials[int32(D->Trial)]));
        if (!D->bEarlier) Lines.Add(bPad
            ? FString(TEXT("X   use     View   equipment     hold right stick   belt     LB   wrist     LT  RT   wrist page     Y   light     RB   faster     A  B   rise  sink     D-pad left   next test run"))
            : FString::Printf(TEXT("E   use     %s   equipment     hold %s   belt     Q   wrist     LMB  RMB   wrist page     F   light     Shift   faster     Space  Ctrl   rise  sink     F1   readout     T   next test run     K   clock ahead"),*PC->PackKey.ToString(),*PC->BeltKey.ToString()));
        else Lines.Add(bPad
            ? TEXT("X   use     LB   wrist     LT  RT   wrist page     Y   light     RB   faster     A  B   rise  sink     View   readout     right stick   put lamp away     D-pad left   next test run")
            : TEXT("E   use     Q   wrist     LMB  RMB   wrist page     F   light     Shift   faster     Space  Ctrl   rise  sink     H   put lamp away     Tab   readout     T   next test run     K   clock ahead"));
    }
    float Y=60*Unit;   // clear of the pod trace
    for (const FString& Line:Lines)
    {
        GetTextSize(Line,W,H,nullptr,1.15f);
        const float Fit=FMath::Min(1.f,(float(Size.X)-60.f)/FMath::Max(W,1.f));
        DrawRect(FLinearColor(.002f,.01f,.02f,.76f),18,Y,W*Fit+24,H*Fit+12);
        DrawText(Line,FLinearColor(.68f,.96f,1),30,Y+6,nullptr,1.15f*Fit);
        Y+=H*Fit+14;
    }
}
