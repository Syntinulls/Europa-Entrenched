#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Components/AudioComponent.h"
#include "ReturnSound.generated.h"

class USoundWave;

// What the diver is doing this frame, as far as the ear is concerned.
struct FReturnHeard
{
    FVector Ear=FVector::ZeroVector, Pod=FVector::ZeroVector;
    FRotator Aim=FRotator::ZeroRotator;
    bool bUnder=false;      // the eye is below the surface
    bool bClosing=false;    // the helmet is closing or closed
    bool bSealed=false;
    bool bLamp=true, bWrist=false, bOut=false;
    float Effort=0, Fatigue=0, Breathless=0;
    int32 Strokes=0;        // propulsive fin strokes so far
    int32 Air=0;            // 0 fine, 1 low, 2 critical, 3 empty
    float Strain=0;         // Step 07: how far hunger, thirst or lost health weigh on the diver, 0 to 1
    bool bRelief=false;     // a ration was taken this frame
    int32 Need=0;           // Step 07: food, hydration and health warnings that stand, one bit each
    bool bExposed=false;    // cold or heat has begun to weaken the diver
    FVector Call=FVector::ZeroVector;
    bool bCall=false;       // far enough out for the distant call
    // The hatch, as milestones of the actual movement. The sound and the water both follow these, never a clock.
    bool bCrossing=false;   // on the path between cabin and water
    bool bRising=false;     // and heading for the cabin
    bool bBoots=false;      // the boots are below the surface
    FVector Boots=FVector::ZeroVector;
    float Breach=-1;        // seconds until the glass leaves the water at the present pace, negative when it is not on its way
    int32 Landings=0;       // times the boots have come down on the deck out of the hatch
    float Shut=0;           // the visor: 0 open, 1 closed
    bool bCalm=false;       // reduced motion is asked for
};

// P01-E. Plays GPT's sounds. Levels begin at the gains measured in the approved previews, so the first
// in-game mix can be compared with them directly. Override under [/Script/Europa.ReturnSound] in DefaultGame.ini.
struct FReturnRoute;

UCLASS(Config=Game)
class UReturnSound : public UActorComponent
{
    GENERATED_BODY()
public:
    UReturnSound();
    void Begin();
    void Refill(float Dt,const FVector& At,bool bRunning,bool bFull);
    void Restart();                                   // a new trial: forget the last one without playing its transitions
    void Advance(float Dt,const FReturnHeard& Now);
    void Page(bool bOpen);                            // the log, dry and close, as it was delivered
    void Cue(const TCHAR* Name) { Strike(Name,1); }   // Step 03: a hand or equipment cue, close and at its delivered level. A repeat replaces itself
    void Soft(const TCHAR* Name,float Gain,float Pitch=1) { Strike(Name,Gain,Pitch); }   // Step 04: the same, at another level or pitch
    void Ration(bool bMeal);                          // Step 07: one meal or drink taken (Provisions 01)
    void Hum(bool bOn,float Dt);                      // Step 04: the scanner's loop, up and down over ScanFade while the sweep fills
    void Machine(const TCHAR* Name,const FVector& At,bool bFades);   // something in the cabin answers, from where it stands
    void Run(const TCHAR* Name,const FVector& At,bool bOn,bool bFades);   // a machine's loop, for as long as it is asked for every frame
    void Cease(const TCHAR* Name) { Drop(Name); }     // what the cue belongs to was given up
    bool Warning() const { return (Speech.IsValid() && Speech->IsPlaying()) || Live(TEXT("Wrist_Alert")); }
    int32 Heard(const TCHAR* Name) const { return Count.FindRef(Name); }
    int32 Family(const TCHAR* Name) const;            // plays so far of every take whose name begins so
    bool Live(const TCHAR* Name) const;               // one of those takes is sounding and not fading out
    const TMap<FString,int32>& Played() const { return Count; }

    UPROPERTY(Config) float Level=1.4125f;            // undoes the engine's 3 dB of Windows headroom, so gains match the previews
    UPROPERTY(Config) float CabinGain=1.6f;
    UPROPERTY(Config) float OceanGain=1;              // Depth, Current and Drift together
    UPROPERTY(Config) float HullGain=1;               // the approved cabin vibration
    UPROPERTY(Config) float BreathGain=.59f;
    UPROPERTY(Config) float SealGain=.7f;             // these two as in the hatch studies Entry-v2 and Exit-v6
    UPROPERTY(Config) float ReleaseGain=.85f;
    UPROPERTY(Config) float LampGain=.6f;             // no preview level exists for this one
    UPROPERTY(Config) float WristGain=1;              // the audited cue carries its own level, 6 dB under the others

    // The hatch studies. Cabin and ocean beds are shares of their full level. The new cues play at unity, as delivered.
    UPROPERTY(Config) float GlassAir=.55f;            // cabin behind the visor as it closes
    UPROPERTY(Config) float GlassAirLate=.42f;        // and by the time the boots are in the water
    UPROPERTY(Config) float GlassBack=.15f;           // cabin behind a wet visor, until it opens
    UPROPERTY(Config) float Hush=.14f;                // ocean just after the plunge
    UPROPERTY(Config) float HushUntil=.52f;           // seconds after the glass goes under. It is down within .08
    UPROPERTY(Config) float HushRise=.97f;            // seconds back to full
    UPROPERTY(Config) float FirstBreath=.55f;         // seconds after the glass goes under, alone in the hush
    UPROPERTY(Config) float RushSwell=.29f;           // seconds into Water_Rush at which the glass is meant to go under
    UPROPERTY(Config) float Cut=.08f;                 // a reversal fades what is sounding over this

    // Supplemental cues, at the gains of the approved study.
    UPROPERTY(Config) float AlertGain=.78f;           // wrist chime, helmet off
    UPROPERTY(Config) float LowAirGain=.82f;          // falling pair, helmet on
    // The helmet says how the tank stands. The delivered voice is a Microsoft one for prototype review and its rights are not settled.
    // Off, the falling pair above sounds as it did. This silences the voice files, it does not take them out of a package.
    UPROPERTY(Config) bool bSpeak=true;
    UPROPERTY(Config) float SpeakGain=.8f;
    UPROPERTY(Config) float EffortFrom=.45f;          // breathing rate at which the airy takes replace the calm ones
    UPROPERTY(Config) float StrokeNear=.9f;
    UPROPERTY(Config) float StrokeFar=.67f;
    UPROPERTY(Config) float StrokeCruise=.6f;         // share of that for an easy kick
    UPROPERTY(Config) float CallLeft=.59f;            // ears when the call is a little to the right, as in the study
    UPROPERTY(Config) float CallRight=.9f;
    UPROPERTY(Config) float CallAfter=4;              // seconds after the mineral
    UPROPERTY(Config) float CallClear=15;             // seconds kept free of ice events on either side of it

    UPROPERTY(Config) float BeaconGain=.55f;          // per ear, straight ahead and close
    UPROPERTY(Config) float BeaconEvery=4.4f;
    UPROPERTY(Config) float BeaconNear=800;           // cm of full level around the pod
    UPROPERTY(Config) float BeaconFar=14500;          // cm at which BeaconDrop is reached
    UPROPERTY(Config) float BeaconDrop=-10;           // dB
    UPROPERTY(Config) float BeaconWidth=.6f;          // 1 sends a pulse at the side to one ear only. At .6 the far ear is 12 dB down
    UPROPERTY(Config) float BeaconBehind=1600;        // Hz kept directly behind, so front and back differ

    UPROPERTY(Config) float ScanGain=.8f;             // Step 04 (Art/Expedition/README.md, Audio). The loop ducks under a safety alert
    UPROPERTY(Config) float ScanFade=.035f;
    UPROPERTY(Config) float ScanDuck=.35f;
    UPROPERTY(Config) float PickupGain=1;             // a mineral, at the level of the sound audit
    UPROPERTY(Config) float PickupPitch=.8f;          // about four semitones down (director, 23 December)
    UPROPERTY(Config) float RefillEndGain=2;          // 6 dB up (director, 23 December)
    UPROPERTY(Config) float PartGain=.6f;             // a part from the fabricator's tray, quiet, with the earlier cue
    UPROPERTY(Config) float MotorIn=.12f;             // seconds. A machine's loop begins and ends at full level, so it is faded at both ends
    UPROPERTY(Config) float MotorOut=.25f;

    // Step 07, Provisions 01. Below unity: the drink peaks at -0.3 dB as delivered and is heard over the beds.
    UPROPERTY(Config) float RationGain=.8f;

    UPROPERTY(Config) float MachineNear=150;          // cm at which a station is at its delivered level. It loses a little across the cabin

    UPROPERTY(Config) float EventGain=.9f;
    UPROPERTY(Config) float EventFirst=30;            // seconds under water before the first distant event
    UPROPERTY(Config) float EventGapLeast=50;
    UPROPERTY(Config) float EventGapMost=130;
    UPROPERTY(Config) float StrainShare=.3f;          // how often an event is the distant strain

    // Relaxed breathing is a five second cycle. Effort closes the gaps first, then shortens the breaths.
    UPROPERTY(Config) float HoldRest=.24f;            // between in and out
    UPROPERTY(Config) float PauseRest=1;              // after breathing out
    UPROPERTY(Config) float PauseHard=.75f;           // after breathing out, when hard swimming begins
    UPROPERTY(Config) float HoldLeast=.04f;
    UPROPERTY(Config) float PauseLeast=.12f;
    UPROPERTY(Config) float QuickenFrom=.45f;         // breathing rate at which breaths begin to shorten
    UPROPERTY(Config) float QuickPitch=1.2f;
    UPROPERTY(Config) float QuickTrim=.6f;            // share of each breath kept at the highest rate
    UPROPERTY(Config) float LoudAtMost=1.35f;         // cadence rises long before this does

    float Rate=0;                                     // 0 relaxed, 1 desperate
    float SinceBeacon=0;                              // seconds since the last pulse began. The visor trace reads this.
    float Cycle=0;                                    // seconds the last full breath took
    int32 Solo=0;                                     // tests: 1 ocean beds only, 2 beacon only, 3 breathing only

private:
    friend struct FReturnRoute;                      // the trial checks which pulse was started when
    USoundWave* Wave(const TCHAR* Name);
    UAudioComponent* Bed(const TCHAR* Name);
    UAudioComponent* Strike(const TCHAR* Name,float Gain,float Pitch=1,float From=0);
    FString Pick(const TCHAR* Family,int32 Takes);    // another take than last time
    void Hatch(float Dt,const FReturnHeard& Now);
    void Drop(const TCHAR* Family);                   // fade whatever still sounds of it
    float RefillTime=-1;
    TSet<FName> Turning;                              // the machines' loops that sound
    UAudioComponent* Place(const TCHAR* Name,float Gain,const FVector& At,bool bBeacon,bool bFilter=false);
    void Breathe(float Dt,const FReturnHeard& Now);
    void Point(const FReturnHeard& Now);
    void Warn(const FReturnHeard& Now);
    UAudioComponent* Side(const TCHAR* Name,float LeftEar,float RightEar,const FReturnHeard& Now);

    UPROPERTY() TMap<FName,TObjectPtr<USoundWave>> Waves;
    UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Beds;   // cabin, depth, current, drift, hull
    TMap<FName,TWeakObjectPtr<UAudioComponent>> Last;
    TWeakObjectPtr<UAudioComponent> Breath, Pulse, Speech;
    float SinceStrain=1e6f, Relief=-1;   // seconds since the last strained breath, and until one of relief. Negative: none is due
    UPROPERTY() TObjectPtr<UAudioComponent> Sweep;    // the scanner's loop, silent until asked for
    float SweepLevel=0;
    bool bSweeping=false;
    int32 Said=0;                                     // the worst state of the tank announced, or already so when the trial began
    TMap<FString,int32> Count;
    FReturnHeard Was;
    FRandomStream Chance;
    TMap<FString,int32> Latest;                       // last take played of each family
    TArray<float> Drips;                              // seconds until each, after a landing
    float Air=1, Sea=0, Behind=1, Linger=0;           // cabin and ocean levels, cabin behind the glass, ocean behind it after surfacing
    float Under=1e6f;                                 // seconds since the glass went under in the hatch
    bool bSucked=false, bSoaked=false;                // the pull has begun on this ascent, and the suit has water to shed
    float Out=1, NextEvent=0, Turn=0, Began=0, Clock=0;
    float CallIn=-1, Quiet=0;                         // seconds until the call, and since the last distant event
    int32 Kicks=0, Told=0;                            // strokes sounded, and the urgent states already announced by the wrist
    bool bCalled=false, bHard=false;
    int32 Phase=0, Take=0;                            // 0 in, 1 hold, 2 out, 3 pause
    bool bFresh=true, bStrainLast=false;
};
