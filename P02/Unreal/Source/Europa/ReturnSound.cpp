#include "ReturnSound.h"
#include "Components/AudioComponent.h"
#include "GameFramework/Actor.h"
#include "Sound/AudioSettings.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"

namespace
{
    // The hatch impact: every take in Art/Carryover/P01-Impact/Import.csv. The retired boot, knock, thump and landing files are not imported.
    const TCHAR* Letters[]={TEXT("A"),TEXT("B"),TEXT("C"),TEXT("D"),TEXT("E")};
    const struct { const TCHAR* Family; int32 Takes; } Hatchway[]={{TEXT("Water_Rush"),3},{TEXT("Surface_Suck"),3},{TEXT("Pour_Off"),3},
        {TEXT("Boot_Blend"),3},{TEXT("Controlled_Out"),2},{TEXT("Drip_Metal"),5},{TEXT("Drip_Pool"),5}};

    // The engine lowers a centred mono sound when it spreads it over two speakers. Undo that, so a gain of one
    // means the delivered level in each ear, as it does in the previews.
    float ReturnCentre()
    {
        switch (GetDefault<UAudioSettings>()->MonoChannelUpmixMethod)
        {
        case EMonoChannelUpmixMethod::Linear: return 2;
        case EMonoChannelUpmixMethod::EqualPower: return UE_SQRT_2;
        default: return 1;
        }
    }
}

UReturnSound::UReturnSound()
{
    Chance.GenerateNewSeed();
}

USoundWave* UReturnSound::Wave(const TCHAR* Name)
{
    if (const TObjectPtr<USoundWave>* Found=Waves.Find(Name)) return *Found;
    auto* W=LoadObject<USoundWave>(nullptr,*FString::Printf(TEXT("/Game/P02/Sound/%s.%s"),Name,Name));
    if (!W) UE_LOG(LogTemp,Error,TEXT("P02 sound  missing %s. Run the Sound build step"),Name);
    Waves.Add(Name,W);
    return W;
}

UAudioComponent* UReturnSound::Bed(const TCHAR* Name)
{
    auto* A=NewObject<UAudioComponent>(GetOwner());
    A->bAutoDestroy=false;
    A->bAllowSpatialization=false;   // beds stay put while the listener turns
    A->RegisterComponent();
    A->SetSound(Wave(Name));
    A->SetVolumeMultiplier(0);
    A->bIsUISound=false;
    A->Play();
    return A;
}

void UReturnSound::Begin()
{
    if (!Beds.IsEmpty()) return;
    for (const TCHAR* Name:{TEXT("Cabin_Air_v01"),TEXT("Depth"),TEXT("Current"),TEXT("Drift"),TEXT("Hull")}) Beds.Add(Bed(Name));
    for (const TCHAR* Name:{TEXT("IceShift"),TEXT("FarStrain"),TEXT("Pod_Beacon_v01"),TEXT("Inhale_v02"),TEXT("Exhale_v02"),TEXT("Inhale_B_v02"),TEXT("Exhale_B_v02"),
        TEXT("Helmet_Seal_v01"),TEXT("Helmet_Release_v01"),TEXT("Lamp_Switch_v01"),TEXT("Wrist_Raise_v01"),
        TEXT("Wrist_Alert"),TEXT("Low_Air"),TEXT("Effort_In_A"),TEXT("Effort_Out_A"),TEXT("Effort_In_B"),TEXT("Effort_Out_B"),TEXT("Stroke_A"),TEXT("Stroke_B"),TEXT("Stroke_C"),TEXT("Distant_Call"),
        TEXT("Refill_Start"),TEXT("Refill_Loop"),TEXT("Refill_End"),TEXT("Filter_Seat"),TEXT("Fabricator_Stall"),TEXT("Log_Open"),TEXT("Log_Close"),TEXT("Shutdown_Warning"),TEXT("Locker_Open"),TEXT("Locker_Close"),TEXT("Exert"),TEXT("Recover"),TEXT("Eat"),TEXT("Drink")}) Wave(Name);
    if (bSpeak) for (const TCHAR* Name:{TEXT("Helmet_Low"),TEXT("Helmet_Critical"),TEXT("Helmet_Depleted")}) Wave(Name);
    for (const auto& H:Hatchway)
        for (int32 i=0;i<H.Takes;i++) Wave(*FString::Printf(TEXT("%s_%s"),H.Family,Letters[i]));
}

int32 UReturnSound::Family(const TCHAR* Name) const
{
    int32 All=0;
    for (const auto& C:Count) if (C.Key.StartsWith(Name)) All+=C.Value;
    return All;
}

bool UReturnSound::Live(const TCHAR* Name) const
{
    for (const auto& L:Last)
        if (L.Key.ToString().StartsWith(Name) && L.Value.IsValid() && L.Value->GetPlayState()==EAudioComponentPlayState::Playing) return true;
    return false;
}

FString UReturnSound::Pick(const TCHAR* Family,int32 Takes)
{
    int32& Old=Latest.FindOrAdd(Family,-1);
    Old=Old<0 ? Chance.RandHelper(Takes) : (Old+1+Chance.RandHelper(Takes-1))%Takes;
    return FString::Printf(TEXT("%s_%s"),Family,Letters[Old]);
}

void UReturnSound::Drop(const TCHAR* Family)
{
    // The fade ends with the sound if less than that is left of it.
    for (auto& L:Last)
        if (L.Key.ToString().StartsWith(Family) && L.Value.IsValid() && L.Value->IsPlaying()) L.Value->FadeOut(Cut,0);
}

void UReturnSound::Restart()
{
    for (auto& Playing:Last)
        if (Playing.Value.IsValid()) Playing.Value->FadeOut(.1f,0);
    Last.Reset();
    RefillTime=-1;
    Turning.Reset();
    Speech.Reset();
    SweepLevel=0;
    bSweeping=false;
    if (Sweep) Sweep->SetVolumeMultiplier(0);
    Drips.Reset();
    bSucked=bSoaked=false;
    Under=1e6f;
    Linger=0;
    bFresh=true;
    Rate=0;
    Phase=3;
    Turn=Clock=0;
    SinceBeacon=BeaconEvery-1;
    NextEvent=EventFirst;
    CallIn=-1;
    Quiet=CallClear;
    Kicks=Told=0;
    SinceStrain=1e6f;
    Relief=-1;
    bCalled=false;
}

UAudioComponent* UReturnSound::Side(const TCHAR* Name,float LeftEar,float RightEar,const FReturnHeard& Now)
{
    // A mono cue at a chosen level in each ear. The engine pans in a straight line between the speakers.
    const double Right=RightEar/(LeftEar+RightEar);
    const FRotator Way(0,Now.Aim.Yaw+(Right-.5)*180,0);
    return Place(Name,(LeftEar+RightEar)/UE_SQRT_2,Now.Ear+Way.Vector()*200,false);
}

void UReturnSound::Warn(const FReturnHeard& Now)
{
    // One warning for each new trouble, never a repeat for an old one. With the helmet on the visor speaks, with it off the wrist does.
    const int32 Urgent=(Now.Air>=2?1:0)|(Now.Air>=3?2:0)|(Now.bExposed?4:0);
    if (!bSpeak) { if (Now.bSealed && Now.Air>Was.Air) Strike(TEXT("Low_Air"),LowAirGain); }
    else
    {
        // Once for each step down, and only on tank air. The worse news cuts the lesser short, and a step that was skipped is not made up for.
        Said=FMath::Min(Said,Now.Air);
        const bool bWorse=Now.bSealed && Now.Air>Said;
        if ((bWorse || !Now.bSealed) && Speech.IsValid()) { Speech->FadeOut(Cut,0); Speech.Reset(); }
        if (bWorse)
        {
            for (const TCHAR* Mouth:{TEXT("Exert"),TEXT("Recover"),TEXT("Eat"),TEXT("Drink")}) Drop(Mouth);   // nothing is breathed or chewed over the oxygen voice (Vitals 01, priority study)
            static const TCHAR* Words[]={TEXT("Helmet_Low"),TEXT("Helmet_Critical"),TEXT("Helmet_Depleted")};
            Speech=Strike(Words[Now.Air-1],SpeakGain);
            Said=Now.Air;
        }
    }
    Told&=Urgent|(Now.Need<<3);
    if (!Now.bClosing && !Now.bSealed && (Urgent&~Told))
    {
        Strike(TEXT("Wrist_Alert"),AlertGain);
        Told|=Urgent;
    }
    // Step 07: food, hydration and health are the wrist's to tell, with the helmet on as well. It waits for the spoken air warning, so
    // the two are never heard at once, and tells each stage once.
    if (const int32 Need=Now.Need<<3; !Now.bClosing && (Need&~Told) && !(Speech.IsValid() && Speech->IsPlaying()))
    {
        Strike(TEXT("Wrist_Alert"),AlertGain);
        Told|=Need;
    }
}

void UReturnSound::Page(bool bOpen)
{
    Drop(bOpen?TEXT("Log_Close"):TEXT("Log_Open"));
    Strike(bOpen?TEXT("Log_Open"):TEXT("Log_Close"),1);
}

void UReturnSound::Ration(bool bMeal)
{
    const TCHAR* Name=bMeal ? TEXT("Eat") : TEXT("Drink");
    const USoundWave* W=Wave(Name);
    if (!W) return;
    // Strike makes up for a mono cue being spread over two speakers. The meal was recorded in stereo and loses nothing there.
    Strike(Name,RationGain*(Warning()?ScanDuck:1.f)/(W->NumChannels>1?ReturnCentre():1.f));
}

void UReturnSound::Hum(bool bOn,float Dt)
{
    if (!Sweep)
    {
        if (!bOn || !Wave(TEXT("Scan_Loop"))) return;
        Sweep=Bed(TEXT("Scan_Loop"));
    }
    if (bOn && !bSweeping) Count.FindOrAdd(TEXT("Scan_Loop"))++;
    bSweeping=bOn;
    SweepLevel=FMath::FInterpConstantTo(SweepLevel,bOn?1.f:0.f,Dt,1/FMath::Max(ScanFade,.005f));
    if (bOn && !Sweep->IsPlaying()) Sweep->Play();
    Sweep->SetVolumeMultiplier(SweepLevel*ScanGain*Level*(Warning()?ScanDuck:1.f));
}

void UReturnSound::Machine(const TCHAR* Name,const FVector& At,bool bFades)
{
    // Leans to its side as the drips do, so a machine behind the diver is never in one ear alone.
    const FVector Way=At-Was.Ear;
    const double Lean=.45*FMath::Sin(FMath::Atan2(Way.Y,Way.X)-FMath::DegreesToRadians(Was.Aim.Yaw));
    const double Loud=bFades ? FMath::Sqrt(FMath::Min(1.,MachineNear/FMath::Max(Way.Size(),1.))) : 1;
    Side(Name,float(Loud*(1-FMath::Max(Lean,0.))),float(Loud*(1+FMath::Min(Lean,0.))),Was);
}

void UReturnSound::Run(const TCHAR* Name,const FVector& At,bool bOn,bool bFades)
{
    if (bOn==Turning.Contains(Name)) return;
    if (bOn)
    {
        Turning.Add(Name);
        Machine(Name,At,bFades);
    }
    else Turning.Remove(Name);
    if (auto* Loop=Last.Find(Name); Loop && Loop->IsValid())
    {
        if (bOn) (*Loop)->FadeIn(MotorIn);
        else (*Loop)->FadeOut(MotorOut,0);
    }
}

UAudioComponent* UReturnSound::Strike(const TCHAR* Name,float Gain,float Pitch,float From)
{
    USoundWave* W=Wave(Name);
    if (!W) return nullptr;
    // A repeated cue replaces itself, so quick reversals cannot stack full tails.
    if (auto* Old=Last.Find(Name); Old && Old->IsValid()) (*Old)->FadeOut(Cut,0);
    auto* A=NewObject<UAudioComponent>(GetOwner());
    A->bAutoDestroy=true;
    A->bAllowSpatialization=false;
    A->RegisterComponent();
    A->SetSound(W);
    A->SetVolumeMultiplier(Gain*Level*ReturnCentre());
    A->SetPitchMultiplier(Pitch);
    A->Play(From);
    Last.Add(Name,A);
    Count.FindOrAdd(Name)++;
    return A;
}

// A refill belongs to the filter even when the diver closes its screen or leaves the cabin.
void UReturnSound::Refill(float Dt,const FVector& At,bool bRunning,bool bFull)
{
    if (bRunning)
    {
        if (RefillTime<0)
        {
            Drop(TEXT("Refill_End"));
            Place(TEXT("Refill_Start"),1,At,false,true);
            RefillTime=0;
        }
        const float Before=RefillTime;
        RefillTime+=Dt;
        if (Before<.36f && RefillTime>=.36f) Place(TEXT("Refill_Loop"),1,At,false,true);
        if (auto* Loop=Last.Find(TEXT("Refill_Loop")); Loop && Loop->IsValid())
            (*Loop)->SetVolumeMultiplier(Level*UE_SQRT_2*(Warning()?.2f:1.f));
    }
    else if (RefillTime>=0)
    {
        for (const TCHAR* Name:{TEXT("Refill_Start"),TEXT("Refill_Loop")})
            if (auto* Voice=Last.Find(Name); Voice && Voice->IsValid()) (*Voice)->FadeOut(.009f,0);
        RefillTime=-1;
    }
    if (bFull) Place(TEXT("Refill_End"),RefillEndGain,At,false,true);
}

UAudioComponent* UReturnSound::Place(const TCHAR* Name,float Gain,const FVector& At,bool bBeacon,bool bFilter)
{
    USoundWave* W=Wave(Name);
    if (!W) return nullptr;
    auto* A=NewObject<UAudioComponent>(GetOwner());
    A->bAutoDestroy=true;
    A->bOverrideAttenuation=true;
    FSoundAttenuationSettings& S=A->AttenuationOverrides;
    S.bSpatialize=true;
    S.bAttenuate=bBeacon;            // distant events carry their distance in the recording
    S.bAttenuateWithLPF=false;
    S.AttenuationShape=EAttenuationShape::Sphere;
    S.AttenuationShapeExtents=FVector(BeaconNear);
    S.FalloffDistance=BeaconFar-BeaconNear;
    S.DistanceAlgorithm=EAttenuationDistanceModel::NaturalSound;
    S.dBAttenuationAtMax=BeaconDrop;
    S.FalloffMode=ENaturalSoundFalloffMode::Hold;
    if (bFilter)
    {
        S.bAttenuate=true;
        S.AttenuationShapeExtents=FVector(MachineNear);
        S.FalloffDistance=650.f;
        S.DistanceAlgorithm=EAttenuationDistanceModel::Linear;
    }
    A->RegisterComponent();          // fixed in world space
    A->SetWorldLocation(At);
    A->SetSound(W);
    A->SetVolumeMultiplier(Gain*Level*UE_SQRT_2);
    A->Play();
    Last.Add(Name,A);
    Count.FindOrAdd(Name)++;
    return A;
}

void UReturnSound::Point(const FReturnHeard& Now)
{
    // Keeps the sounding pulse on the pod while the diver turns. The engine's speaker panning drops a centred sound
    // by 6 dB and sends a sideways one to a single ear. Narrow the sweep and hold its loudness steady, so level
    // speaks only of distance.
    if (!Pulse.IsValid()) return;
    const FVector Way=Now.Pod-Now.Ear;
    const FRotator Flat(0,Now.Aim.Yaw,0);
    const FVector Local=Flat.UnrotateVector(Way.GetSafeNormal());
    const double Angle=FMath::Atan2(Local.Y,FMath::Abs(Local.X)), Shown=Angle*BeaconWidth;   // a rear bearing mirrors to the front
    const double Right=.5+Shown/UE_PI;
    Pulse->SetWorldLocation(Now.Ear+Flat.RotateVector(FVector(FMath::Cos(Shown),FMath::Sin(Shown),0))*Way.Size());
    Pulse->SetVolumeMultiplier(BeaconGain*Level/FMath::Sqrt(Right*Right+(1-Right)*(1-Right))*UE_SQRT_2);
    // Behind, the pulse dulls. The trace on the visor settles the question for anyone who cannot hear it.
    Pulse->SetLowPassFilterEnabled(Local.X<0);
    if (Local.X<0) Pulse->SetLowPassFilterFrequency(FMath::Lerp(9000.f,BeaconBehind,float(-Local.X)));
}

void UReturnSound::Breathe(float Dt,const FReturnHeard& Now)
{
    // Breath follows effort with a delay and takes longer to settle than to build (D37).
    const float Want=FMath::Max(FMath::Clamp(Now.Effort*.55f+Now.Fatigue*.25f,0.f,.85f),Now.Breathless>0?.75f+.25f*Now.Breathless:0.f);
    Rate=FMath::Lerp(Rate,Want,1-FMath::Exp(-Dt/(Want>Rate?3.f:7.f)));
    // Step 07: a sigh once the hand has left the helmet after a meal or a drink, on deck or under water. Never over the oxygen voice.
    const bool bVoice=Speech.IsValid() && Speech->IsPlaying(), bHeld=Now.bOut || (Solo && Solo!=3);
    SinceStrain+=Dt;
    if (Now.bRelief) Relief=1.6f;
    if (Relief>=0 && (Relief-=Dt)<0 && !bVoice && !bHeld)
    {
        if (Breath.IsValid()) Breath->FadeOut(Cut,0);
        Strike(TEXT("Recover"),1);
        Phase=2;
        Turn=1.23f;
        return;
    }
    if (!Now.bSealed) { Phase=3; Turn=.25f; return; }

    Clock+=Dt;
    Turn-=Dt;
    if (Turn>0) return;
    // Between the visor and the water no breath begins. Going down, the first is drawn under water. Coming up, the air is kept for the visor.
    if (!Now.bUnder) { Turn=0; return; }
    const float Close=FMath::Clamp(Rate/QuickenFrom,0.f,1.f), Quick=FMath::Clamp((Rate-QuickenFrom)/(1-QuickenFrom),0.f,1.f);
    // Hard swimming has its own short takes, played as recorded. Only the pause between them still shrinks.
    if (Phase==3) bHard=Rate>=EffortFrom;
    const float Pitch=bHard?1.f:FMath::Lerp(1.f,QuickPitch,Quick), Keep=bHard?1.f:FMath::Lerp(1.f,QuickTrim,Quick);
    const float Gain=Now.bOut||(Solo&&Solo!=3) ? 0.f : BreathGain*FMath::Lerp(1.f,LoudAtMost,FMath::Clamp((Rate-.7f)/.3f,0.f,1.f));
    // A weakened diver at work is heard now and then: one strained breath in place of a whole ordinary one.
    if (Phase==3 && Now.Strain>.3f && Now.Effort>.35f && SinceStrain>=FMath::Lerp(20.f,9.f,Now.Strain) && !bVoice && !bHeld)
    {
        SinceStrain=0;
        Strike(TEXT("Exert"),1);
        Phase=2;
        Turn=1.18f;
        return;
    }
    const auto Blow=[&](const TCHAR* Name)
    {
        const USoundWave* W=Wave(Name);
        const float Length=(W?W->Duration:1.5f)/Pitch*Keep;
        Breath=Strike(Name,Gain,Pitch);
        return Length;
    };
    Phase=(Phase+1)%4;
    if (Phase%2 && Keep<.99f && Breath.IsValid()) Breath->FadeOut(.12f,0);   // cut short by the next one
    switch (Phase)
    {
    case 0:
        if (Began>0) Cycle=Clock-Began;
        Began=Clock;
        Take=1-Take;
        Turn=Blow(bHard?(Take?TEXT("Effort_In_A"):TEXT("Effort_In_B")):Take?TEXT("Inhale_v02"):TEXT("Inhale_B_v02"));
        break;
    case 1: Turn=FMath::Lerp(HoldRest,HoldLeast,Close); break;
    case 2: Turn=Blow(bHard?(Take?TEXT("Effort_Out_A"):TEXT("Effort_Out_B")):Take?TEXT("Exhale_v02"):TEXT("Exhale_B_v02")); break;
    default:
        Turn=bHard ? FMath::Lerp(PauseHard,PauseLeast,Quick) : FMath::Lerp(PauseRest,PauseLeast,Close);
    }
}

void UReturnSound::Hatch(float Dt,const FReturnHeard& Now)
{
    // The studies Entry-v2 and Exit-v6, hung on the diver's actual progress. A reversal finds nothing scheduled and fades the rest.
    const bool bDown=Now.bCrossing && !Now.bRising, bUp=Now.bCrossing && Now.bRising;
    const bool bSubmerged=Now.bUnder && !Was.bUnder, bSurfaced=!Now.bUnder && Was.bUnder;
    const auto Play=[this](const TCHAR* Family,int32 Takes,float From=0){ Strike(*Pick(Family,Takes),1,1,From); };
    if (bDown && !(Was.bCrossing && !Was.bRising))
    {
        // Going down, whether from the deck or turned around on the way up.
        for (const TCHAR* Old:{TEXT("Surface_Suck"),TEXT("Pour_Off"),TEXT("Controlled_Out"),TEXT("Drip_")}) Drop(Old);
        Drips.Reset();
    }
    if (bUp && !Was.bRising) Drop(TEXT("Water_Rush"));
    if (!bUp) bSucked=false;
    bSoaked|=Now.bBoots || Now.bUnder;

    if (bDown)
    {
        // One body of water from the boots to the last bubbles. Turned around with wet boots, the diver still meets its swell at the glass.
        if (Now.bBoots && !Was.bBoots) Play(TEXT("Water_Rush"),3);
        else if (bSubmerged && !Live(TEXT("Water_Rush"))) Play(TEXT("Water_Rush"),3,RushSwell);
    }
    if (bSubmerged && Now.bCrossing)
    {
        Under=0;
        if (Breath.IsValid()) Breath->FadeOut(Cut,0);
        Phase=3;
        Turn=FirstBreath;
    }
    if (bUp && Now.bUnder && !bSucked && Now.Breach>.03f && Now.Breach<=.2f)
    {
        // It is .2 s long and its end is the surface, so it starts as far in as the diver already is.
        bSucked=true;
        Play(TEXT("Surface_Suck"),3,.2f-Now.Breach);
    }
    if (bSurfaced && Now.bCrossing)
    {
        Drop(TEXT("Water_Rush"));
        Play(TEXT("Pour_Off"),3);
        Behind=GlassBack;
        Linger=.18f;
    }
    if (Now.Landings!=Was.Landings && Now.Landings>0)
    {
        // Both boots, the plate and the cabin's answer are in the one file.
        Play(TEXT("Boot_Blend"),3);
        // Six drips as in the study, .66 s after the boots and thinning out until about 4.6 s. None if the diver never reached the water.
        Drips.Reset();
        if (bSoaked) for (float At:{.66f,.89f,1.56f,2.32f,3.03f,4.24f}) Drips.Add(At+(At>.7f?Chance.FRandRange(-.12f,.3f):Chance.FRandRange(0.f,.12f)));
        bSoaked=false;
    }
    for (int32 i=Drips.Num()-1;i>=0;i--)
    {
        if ((Drips[i]-=Dt)>0) continue;
        Drips.RemoveAt(i);
        // Metal and pool take turns. Each falls somewhere around the opening, softer towards the end, and leans to its side as the study's do.
        const int32 Left=Drips.Num();
        const bool bMetal=Left%2==1;
        const FVector2D Way(Now.Pod.X+Chance.FRandRange(-70.f,70.f)-Now.Ear.X,Now.Pod.Y+Chance.FRandRange(-70.f,70.f)-Now.Ear.Y);
        const double Lean=.3*FMath::Sin(FMath::Atan2(Way.Y,Way.X)-FMath::DegreesToRadians(Now.Aim.Yaw));
        const double Loud=FMath::Lerp(.6,1.,Left/5.);
        Side(*Pick(bMetal?TEXT("Drip_Metal"):TEXT("Drip_Pool"),5),float(Loud*(1-FMath::Max(Lean,0.))),float(Loud*(1+FMath::Min(Lean,0.))),Now);
    }

    if (Now.bClosing && !Was.bClosing)
    {
        Strike(TEXT("Helmet_Seal_v01"),SealGain);
        Behind=GlassAir;
    }
    if (!Now.bClosing && Was.bClosing)
    {
        Strike(TEXT("Helmet_Release_v01"),ReleaseGain);
        // One slow breath out as the glass lifts, instead of whatever the lungs were about to do.
        if (Was.bSealed)
        {
            if (Breath.IsValid()) Breath->FadeOut(Cut,0);
            Play(TEXT("Controlled_Out"),2);
        }
    }
}

void UReturnSound::Advance(float Dt,const FReturnHeard& Now)
{
    // The pod calls on a fixed beat whether or not anyone is out there to hear it. Its lamps and the visor trace keep the same time.
    SinceBeacon+=Dt;
    const bool bPod=SinceBeacon>=BeaconEvery;
    if (bPod) SinceBeacon-=BeaconEvery;
    if (Beds.Num()<5) return;
    Under+=Dt;
    if (bFresh)
    {
        bFresh=false;
        Was=Now;
        Air=Now.bUnder?0:1;
        Sea=Now.bUnder?1:0;
        Behind=GlassAir;
        Began=0;
        Kicks=Now.Strokes;
        Said=Now.Air;
    }
    Out=FMath::FInterpConstantTo(Out,Now.bOut?0.f:1.f,Dt,Now.bOut?.8f:2.f);

    // Crossings. Each cue belongs to the event itself, however quickly the diver reverses.
    if (!Now.bOut && !Solo)
    {
        Hatch(Dt,Now);
        if (Now.bLamp!=Was.bLamp) Strike(TEXT("Lamp_Switch_v01"),LampGain);
        if (Now.bWrist && !Was.bWrist) Strike(TEXT("Wrist_Raise_v01"),WristGain);
        Warn(Now);
        if (Now.Strokes!=Kicks && Now.bUnder)
        {
            // The study's order, changing sides with every stroke.
            static const TCHAR* Order[]={TEXT("Stroke_A"),TEXT("Stroke_B"),TEXT("Stroke_C"),TEXT("Stroke_B"),TEXT("Stroke_A"),TEXT("Stroke_C")};
            const float Share=FMath::Lerp(StrokeCruise,1.f,FMath::Clamp((Now.Effort-.4f)/.6f,0.f,1.f));
            const bool bLeft=Now.Strokes%2==0;
            Side(Order[Now.Strokes%6],Share*(bLeft?StrokeNear:StrokeFar),Share*(bLeft?StrokeFar:StrokeNear),Now);
        }
    }
    Kicks=Now.Strokes;

    // Beds. Only the air side is held back by the glass: the closed visor dulls the cabin, and after a return it stays faint until
    // the visor lifts and lets it in. The sea gives way for a moment after the plunge, so the first breath under water stands alone.
    const auto Reach=[Dt](float& Value,float Want,float Time){ Value=FMath::FInterpConstantTo(Value,Want,Dt,1/FMath::Max(Time,.01f)); };
    Reach(Air,Now.bUnder?0.f:1.f,Now.bUnder?.08f:.18f);
    if (Now.bSealed && Behind>GlassAirLate) Reach(Behind,GlassAirLate,.82f/(GlassAir-GlassAirLate));
    if (Now.bUnder) Sea=FMath::FInterpConstantTo(Sea,Under<HushUntil?Hush:1.f,Dt,Under<HushUntil?(1-Hush)/.08f:(1-Hush)/HushRise);
    else
    {
        Linger=Now.Shut>0 ? FMath::FInterpConstantTo(Linger,FMath::Min(Linger,.1f),Dt,.084f) : 0;
        Sea=FMath::FInterpConstantTo(Sea,Linger*Now.Shut,Dt,.82f/.15f);
    }
    const float Centre=ReturnCentre(), Ocean=Solo>1?0.f:OceanGain*Level*Out*Sea, Cabin=Solo?0.f:Level*Centre*Out*Air*FMath::Lerp(1.f,Behind,Now.Shut);
    Beds[0]->SetVolumeMultiplier(CabinGain*Cabin);
    Beds[1]->SetVolumeMultiplier(Centre*Ocean);
    Beds[2]->SetVolumeMultiplier(Ocean);
    Beds[3]->SetVolumeMultiplier(Ocean);
    Beds[4]->SetVolumeMultiplier(HullGain*Cabin);

    if (bPod && Now.bUnder && !Now.bOut && (!Solo || Solo==2)) Pulse=Place(TEXT("Pod_Beacon_v01"),BeaconGain,Now.Pod,true);
    Point(Now);

    // Something far off moves, rarely, and never to the same clock twice.
    Quiet+=Dt;
    if (Now.bUnder && !Now.bOut && !Solo && Now.bCall && !bCalled)
    {
        bCalled=true;
        CallIn=FMath::Max(CallAfter,CallClear-Quiet);
        NextEvent=FMath::Max(NextEvent,CallIn+Wave(TEXT("Distant_Call"))->Duration+CallClear);
    }
    if (CallIn>=0 && Now.bUnder && !Now.bOut && (CallIn-=Dt)<0)
    {
        // Once in a run, from one place in the dark, at the loudness of the study. Nothing is there to see.
        Place(TEXT("Distant_Call"),FMath::Sqrt(CallLeft*CallLeft+CallRight*CallRight)/UE_SQRT_2,Now.Call,false);
        Quiet=0;
        UE_LOG(LogTemp,Display,TEXT("P02 sound  distant call"));
    }
    if (Now.bUnder && !Now.bOut && !Solo)
    {
        NextEvent-=Dt;
        if (NextEvent<=0)
        {
            NextEvent=Chance.FRandRange(EventGapLeast,EventGapMost);
            Quiet=0;
            const bool bStrain=!bStrainLast && Chance.FRand()<StrainShare;
            bStrainLast=bStrain;
            const FRotator Way(bStrain?Chance.FRandRange(-25.f,5.f):Chance.FRandRange(0.f,30.f),Chance.FRandRange(-180.f,180.f),0);
            const FVector At=Now.Ear+Way.Vector()*Chance.FRandRange(4000.f,bStrain?20000.f:9000.f);
            const float Loud=EventGain*Chance.FRandRange(.6f,1.f);
            Place(bStrain?TEXT("FarStrain"):TEXT("IceShift"),Loud/UE_SQRT_2,At,false);
            UE_LOG(LogTemp,Display,TEXT("P02 sound  %s from yaw %.0f, next in %.0f s"),bStrain?TEXT("distant strain"):TEXT("ice shift"),Way.Yaw,NextEvent);
        }
    }
    Breathe(Dt,Now);
    Was=Now;
}
