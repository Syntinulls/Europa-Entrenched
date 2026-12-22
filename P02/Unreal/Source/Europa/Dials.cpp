#include "Dials.h"
#include "Vitals.h"
#include "Visor.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace Dial
{
    const FVector2D CornerAt(24,530), CornerSize(312,190);          // of the 1280 x 720 reference frame
    // The right-hand group, as far from its edge as the other is from the left one. Its plate is the approved one from x 520 on, 488 x 380.
    const FVector2D TrioSize(244,190);
    const float TrioFrom=520, TrioEdge=24;
    const FVector2D FaceSize(320,192);
    const float CornerFine=2, FaceFine=3;                          // samples per pixel of the result, and per unit of the wrist: the plates as delivered, 624 x 380 and 960 x 576
    const float ArcFrom=243, ArcSpan=234;                          // the oxygen arc, clockwise from straight up: 153 degrees from screen right, as the delivery counts
    const float Lit=248, Plain=201, Dim=134;                       // strengths of the selected terminals
    const float LogWide=852, LogCap=30;                            // the log on the wrist: room for a line, and the height of its letters
    const int32 WellFine=4;                                        // samples per unit of the tube's dark inside. One size for every window
    const FVector2D GaugeAt(193,584);                              // the visor's thermometer, 100 x 100. As high as the tank dial beside it, top and bottom
    // The arrow follows change that lasts. Seconds it is evened out over, and degrees a second that bring the arrow and let it go:
    // the cabin's own small drift to its resting warmth stays below them, as does a body within a quarter degree of where it settles.
    const float TrendOver=2.5f, TrendOn=.004f, TrendOff=.002f;
    // Degrees a second that add the second and the third arrow: one and two degrees a minute. An arrow goes again a little below its mark.
    const float Faster[]={1/60.f,2/60.f}, Slack=.85f;
    // Seconds. The light reaches the next arrow after Pass, grows for Rise and dies away for Fall. Then all rest, dim, until the next round. A round takes Every from start to start, less with each arrow.
    const float Pass=.2f, Rise=.16f, Fall=.45f, Every[]={3,2.2f,1.5f}, Rest=.3f;
}

void UReturnDials::Begin()
{
    Ready();
    auto* Base=Bleed();
    Plain=Sheet(this,int32(Dial::FaceSize.X*Dial::FaceFine),int32(Dial::FaceSize.Y*Dial::FaceFine));
    Lit=Sheet(this,Plain->SizeX,Plain->SizeY);
    Corner=Sheet(this,int32(Dial::CornerSize.X*Dial::CornerFine),int32(Dial::CornerSize.Y*Dial::CornerFine));
    Well=Sheet(this,100*Dial::WellFine,100*Dial::WellFine);
    Over=UMaterialInstanceDynamic::Create(Base,this);
    Over->SetTextureParameterValue(TEXT("Marks"),Corner);
    Over->SetVectorParameterValue(TEXT("Units"),FLinearColor(Dial::CornerSize.X,Dial::CornerSize.Y,0,Pen::Crisp));
    Screen=UMaterialInstanceDynamic::Create(Base,this);
    Screen->SetTextureParameterValue(TEXT("Marks"),Plain);
    Screen->SetVectorParameterValue(TEXT("Units"),FLinearColor(Dial::FaceSize.X,Dial::FaceSize.Y,1,Pen::Crisp));
    Tube=Picture(TEXT("Layer_Tube"));
    Up=Picture(TEXT("Layer_TrendUp"));
    Down=Picture(TEXT("Layer_TrendDown"));
    if (bPaged)
    {
        Trio=Sheet(this,int32(Dial::TrioSize.X*Dial::CornerFine),int32(Dial::TrioSize.Y*Dial::CornerFine));
        OverTrio=UMaterialInstanceDynamic::Create(Base,this);
        OverTrio->SetTextureParameterValue(TEXT("Marks"),Trio);
        OverTrio->SetVectorParameterValue(TEXT("Units"),FLinearColor(Dial::TrioSize.X,Dial::TrioSize.Y,0,Pen::Crisp));
        static const TCHAR* Plates[]={TEXT("Vital_Health_Normal"),TEXT("Vital_Health_Low"),TEXT("Vital_Health_Critical"),TEXT("Vital_Food_Normal"),TEXT("Vital_Food_Low"),TEXT("Vital_Food_Critical"),
            TEXT("Vital_Water_Normal"),TEXT("Vital_Water_Low"),TEXT("Vital_Water_Critical")};
        for (int32 i=0;i<9;i++) Symbols[i]=Picture(Plates[i]);
    }
    if (bPaged) { Head[0]=Picture(TEXT("Plate_Vitals")); Head[1]=Picture(TEXT("Plate_Log")); }
}

// The tank's own state, in water and in cabin air alike. The filter's belongs to the pod (hatch impact delivery).
FString UReturnDials::Air() const { static const TCHAR* const Said_[]={TEXT(""),TEXT("O2 LOW"),TEXT("CRITICAL"),TEXT("O2 EMPTY")}; return Said_[FMath::Clamp(Stage,0,3)]; }
// One wording on both displays, but for the pod's emergency supply: while it lifts the tank to its floor the wrist alone says so
// (director, 21 December), in place of the tank's own warning, and stops at the floor.
FString UReturnDials::Fault() const { return bRescue ? FString(TEXT("EMERGENCY SUPPLY")) : Air(); }
FString UReturnDials::Heat() const { return bHot ? TEXT("HEAT") : bCold ? TEXT("COLD") : TEXT(""); }

const TCHAR* UReturnDials::Trouble(int32 Which,int32 Grade) { return Grade<=0 ? TEXT("") : Grade==1 ? TEXT("LOW") : Which==0 ? TEXT("DANGER") : TEXT("EMPTY"); }

void UReturnDials::Squeeze(UCanvas* To,const FString& Text,FVector2D At,float Tall,float Wide,float Strength,bool bReversed)
{
    Meter(To,Text,At,Tall,FMath::Min(Tall*.94f,Wide/FMath::Max(Text.Len(),1)),.5f,Strength,bReversed);
}

void UReturnDials::Needs(UCanvas* To,int32 Which,FVector2D Middle,float Radius,float Tall,FVector2D Symbol,float Lift)
{
    const auto Sweep=[&](float Part,float Strength)
    {
        const float End=Dial::ArcFrom+Dial::ArcSpan*Part;
        const FVector2D Round(Radius,Radius);
        const FLinearColor Ink=Pen::Level(Strength);
        Arc(Middle,Round,Dial::ArcFrom,End,10,Ink);
        Path({Middle+Pen::Turn(Dial::ArcFrom)*Radius},10,Ink);   // round ends
        Path({Middle+Pen::Turn(End)*Radius},10,Ink);
    };
    Sweep(1,76);
    if (Reserve[Which]>0) Sweep(Reserve[Which]/100.f,Dial::Lit);
    Flush(To);
    Stamp(To,Symbols[Which*3+Alarm[Which]],Middle-FVector2D(0,Lift)-Symbol/2,Symbol,Pen::Level(255));   // its strength is in its alpha
    Squeeze(To,FString::FromInt(Reserve[Which]),Middle-FVector2D(0,10),Tall,Radius*1.65f,Dial::Lit);
}

void UReturnDials::Read(const UReturnVitals& V,float Dt,bool bCalm)
{
    const float Held[]={V.Health,V.Food,V.Drink};
    for (int32 i=0;i<3;i++) Reserve[i]=FMath::Clamp(FMath::CeilToInt32(Held[i]),0,100);
    Alarm[0]=V.HealthStage(); Alarm[1]=V.FoodStage(); Alarm[2]=V.DrinkStage();
    Share=FMath::Clamp(V.Oxygen/FMath::Max(V.TankLitres,1.f),0.f,1.f);
    Litres=FMath::Clamp(FMath::CeilToInt(V.Oxygen),0,999);
    Stage=V.AirStage();
    // Only a critical tank pulses: from full to 62% and back in 1.6 s, in steps too fine to see.
    Beat=Stage==2 && !bCalm ? FMath::Fmod(Beat+Dt,1.6f) : 0;
    Pulse=1-.38f*FMath::RoundToFloat(24*(.5f-.5f*FMath::Cos(Beat/1.6f*UE_TWO_PI)))/24;
    bCold=V.Frost()>0;
    bHot=V.HeatWarned();
    // Half way round is where each warning starts, and the end of the scale is collapse.
    const float Off=V.Body-V.Neutral;
    const auto Side=[](float Warn,float End,float At){ return At<Warn ? .5f*At/Warn : FMath::Min(1.f,.5f+.5f*(At-Warn)/(End-Warn)); };
    Lean=Off<0 ? -Side(V.Neutral-V.FrostFrom,V.Neutral-V.ColdCollapse,-Off) : Side(V.HeatWarn-V.Neutral,V.HeatCollapse-V.Neutral,Off);
    // A body set anew, by a restart or a test, is not a change to report.
    const float Step=V.Body-BodyWas;
    if (BodyWas<0 || FMath::Abs(Step)>.15f) { Drift=0; Trend=Speed=0; }
    else if (Dt>0)
    {
        Drift=FMath::Lerp(Drift,FMath::Clamp(Step/Dt,-.1f,.1f),1-FMath::Exp(-Dt/Dial::TrendOver));
        const int32 Way=Drift>0 ? 1 : -1;
        if (Trend && (Way!=Trend || FMath::Abs(Drift)<Dial::TrendOff)) Trend=0;
        if (!Trend && FMath::Abs(Drift)>Dial::TrendOn) { Trend=Way; Speed=1; Run=0; }
        if (!Trend) Speed=0;
        else
        {
            while (Speed<3 && FMath::Abs(Drift)>=Dial::Faster[Speed-1]) Speed++;
            while (Speed>1 && FMath::Abs(Drift)<Dial::Faster[Speed-2]*Dial::Slack) Speed--;
        }
    }
    bStill=bCalm;
    Run+=Dt;
    if (Run>=Dial::Every[FMath::Max(Speed,1)-1]) Run=0;
    BodyWas=V.Body;
    // The true rate, read four times a second so its last digit can be followed. Starting and stopping show at once.
    Since+=Dt;
    const float Loss=V.Oxygen>0 ? V.Use : 0;
    if (Since>=.25f || (Loss>0)!=(Draw>0)) { Draw=Loss; Since=0; }

    FVector2D Size(1280,720);
    if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(Size);
    const float Want=FMath::Clamp(float(Size.Y)/720.f,.5f,3.f)*Dial::CornerFine;
    const FIntPoint Fit(FMath::RoundToInt(Dial::CornerSize.X*Want),FMath::RoundToInt(Dial::CornerSize.Y*Want));
    const FString Now=FString::Printf(TEXT("%d%d %d%d %d%d "),Reserve[0],Alarm[0],Reserve[1],Alarm[1],Reserve[2],Alarm[2])+FString::Printf(TEXT("%s %s %s %s %s %.3f %.3f %.3f %d %.2f %.2f %.2f %d %d %s %s"),*Volume(),*Rate(),*Air(),*Fault(),*Heat(),Share,Lean,Pulse,Trend*Speed,Shine(0),Shine(1),Shine(2),Fit.X,Leaf+(bPaged?10:0),*Heading,*Lines);
    if (Now==Said) return;
    // A picture drawn in the frame its sheet changes size comes out at the old scale (the window was made larger: the tube's dark inside
    // stood twice too large beside the thermometer). So the marks are drawn again in the next frame, and the tube's inside never changes size.
    const bool bResized=Corner->SizeX!=Fit.X || Corner->SizeY!=Fit.Y;
    Said=bResized ? FString() : Now;
    if (bResized) { Corner->ResizeTarget(Fit.X,Fit.Y); Corner->UpdateResourceImmediate(true); }
    if (bResized && Trio) { Trio->ResizeTarget(FMath::RoundToInt(Dial::TrioSize.X*Want),FMath::RoundToInt(Dial::TrioSize.Y*Want)); Trio->UpdateResourceImmediate(true); }

    UCanvas* To;
    FVector2D Room;
    FDrawToRenderTargetContext Context;
    if (!bWell)
    {
        // Lets the column stand out over frost and lit ice. The artwork's tube is filled at 82%.
        bWell=true;
        UKismetRenderingLibrary::ClearRenderTarget2D(this,Well,FLinearColor::White);
        UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(this,Well,To,Room,Context);
        Scale=Dial::WellFine; Zoom=1; Origin=FVector2D::ZeroVector;
        const FLinearColor Dark(.18f,.18f,.18f,1);
        Path({{50,10},{50,82}},14,Dark);
        Arc(FVector2D(50,89.14),FVector2D(5,5),0,360,10,Dark);
        Flush(To);
        UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this,Context);
    }
    UKismetRenderingLibrary::ClearRenderTarget2D(this,Corner,FLinearColor::Black);
    UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(this,Corner,To,Room,Context);
    // The visor's plate, two of its pixels to one of the frame. Only a critical tank's warning pulses.
    Scale=Want; Zoom=.5f; Origin=FVector2D::ZeroVector;
    Tank(FVector2D(208,237),FVector2D(113,114),9,62);
    Gauge(To,FVector2D(338,108),200);
    Meter(To,TEXT("O2"),FVector2D(208,172),27,25.38f,.5f,Dial::Plain);
    Meter(To,Volume(),FVector2D(191,219),44,41.36f,.5f,Dial::Lit);
    Meter(To,TEXT("L"),FVector2D(264,237),26,24.44f,0,Dial::Plain);
    if (Stage) Meter(To,Air(),FVector2D(208,41),28,26.32f,.5f,Dial::Lit*Pulse,Stage>=2);
    if (bCold||bHot) Meter(To,Heat(),FVector2D(436,41),28,26.32f,.5f,Dial::Lit);
    UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this,Context);
    if (Trio)
    {
        UKismetRenderingLibrary::ClearRenderTarget2D(this,Trio,FLinearColor::Black);
        UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(this,Trio,To,Room,Context);
        Scale=Want; Zoom=.5f; Origin=FVector2D::ZeroVector;
        static const TCHAR* Titles[]={TEXT("HEALTH"),TEXT("FOOD"),TEXT("WATER")};
        for (int32 i=0;i<3;i++)
        {
            const double X=603+161*i-Dial::TrioFrom;
            Needs(To,i,FVector2D(X,229),65,34,FVector2D(44,33),35);
            Squeeze(To,Titles[i],FVector2D(X,289),24,137,Alarm[i]?Dial::Lit:Dial::Plain,Alarm[i]==2);
            if (Alarm[i]) Squeeze(To,Trouble(i,Alarm[i]),FVector2D(X,47),23,135,Dial::Lit);
        }
        UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this,Context);
    }
    Wrist();
}

float UReturnDials::Cap() const
{
    const float Off=FMath::Abs(Lean);
    return 45-FMath::Sign(Lean)*(Off<=.5f ? Off*43 : 21.5f+(Off-.5f)*29);
}

float UReturnDials::Shine(int32 Arrow) const
{
    if (Arrow>=Speed) return 0;
    if (bStill) return 1;
    const float T=Run-Arrow*Dial::Pass;
    const float Bright=T<0 ? 0 : T<Dial::Rise ? FMath::SmoothStep(0.f,Dial::Rise,T) : 1-FMath::SmoothStep(0.f,Dial::Fall,T-Dial::Rise);
    return Dial::Rest+(1-Dial::Rest)*FMath::RoundToFloat(Bright*16)/16;   // in steps too fine to see, so a resting arrow is not drawn again
}

void UReturnDials::Tank(FVector2D Middle,FVector2D Radius,float Width,float Rest)
{
    const auto Sweep=[&](float Part,float Strength)
    {
        const float To=Dial::ArcFrom+Dial::ArcSpan*Part;
        const FLinearColor Ink=Pen::Level(Strength);
        Arc(Middle,Radius,Dial::ArcFrom,To,Width,Ink);
        Path({Middle+Pen::Turn(Dial::ArcFrom)*Radius},Width,Ink);   // round ends
        Path({Middle+Pen::Turn(To)*Radius},Width,Ink);
    };
    Sweep(1,Rest);
    if (Share>0) Sweep(Share,Dial::Lit);
}

// Delivery/Layers/Tube is the fixed body, 100 units across. Only the column and its cap move. The arrows stand around one place, halfway
// between the heat strokes and the snowflake, whatever they do, and none shows while the body holds its warmth.
void UReturnDials::Gauge(UCanvas* To,FVector2D At,float Size)
{
    const FVector2D Kept=Origin;
    const float Was=Zoom;
    Origin+=At*Zoom;
    Zoom*=Size/100;
    const double Top=Cap();
    Path({{50,89},{50,Top}},5.7f,Pen::Level(Dial::Plain));
    Path({{47,Top},{53,Top}},3.7f,Pen::Level(Dial::Lit));
    Flush(To);
    Stamp(To,Tube,FVector2D::ZeroVector,100,Pen::Level(255));      // its strength is in its alpha
    for (int32 i=0;i<(Trend?Speed:0);i++)
    {
        const double Y=50+Trend*((Speed-1)*.5-i)*10;
        Stamp(To,Trend>0?Up:Down,FVector2D(17,Y-6),FVector2D(20,12),Pen::Level(255*Shine(i)));
    }
    Origin=Kept;
    Zoom=Was;
}

float UReturnDials::Step(const FString& Words)
{
    TArray<FString> Rows;
    Words.ParseIntoArray(Rows,TEXT("\n"));
    int32 Longest=1;
    for (const FString& R:Rows) Longest=FMath::Max(Longest,R.Len());
    return FMath::Min(Dial::LogCap*.94f,Dial::LogWide/Longest);
}

// The diver's own page, moved from the whole screen to the wrist (director, 18 December). Its placing is the lead's, in the lettering and
// strengths of the selected terminals, until an approved plate for it exists.
void UReturnDials::Notes(UCanvas* To)
{
    if (bPaged)
    {
        // GPT's Log page, in the pixels of its 1280 x 720 surface (Fields.csv, Log): the entry's title, its lines, and below them whatever
        // the instruments warn of, so no alert is lost by turning the page.
        Meter(To,Heading,FVector2D(78,182),64,FMath::Min(60.16f,1020.f/FMath::Max(Heading.Len(),1)),0,Dial::Lit);
        TArray<FString> Told;
        Lines.ParseIntoArray(Told,TEXT("\n"));
        int32 Longest=1;
        for (const FString& R:Told) Longest=FMath::Max(Longest,R.Len());
        const float Wide=FMath::Min(29.14f,1110.f/Longest);
        for (int32 i=0;i<Told.Num();i++) Meter(To,Told[i],FVector2D(80,319+60*i),31,Wide,0,Dial::Plain);
        float X=80;
        if (bRescue) { Meter(To,Fault(),FVector2D(X,600),40,37.6f,0,Dial::Lit); X+=Fault().Len()*37.6f+50; }
        else if (Stage) { Meter(To,Fault(),FVector2D(X,600),40,37.6f,0,Dial::Lit*Pulse,Stage>=2); X+=Fault().Len()*37.6f+50; }
        if (bCold||bHot) Meter(To,Heat(),FVector2D(X,600),40,37.6f,0,Dial::Lit);
        return;
    }
    Meter(To,TEXT("LOG"),FVector2D(54,50),40,37.6f,0,Dial::Plain,true);
    Meter(To,FString::Printf(TEXT("%d/%d"),Leaf+1,Leaves),FVector2D(906,50),40,37.6f,1,Dial::Dim);
    Meter(To,Heading,FVector2D(54,152),64,FMath::Min(60.16f,Dial::LogWide/FMath::Max(Heading.Len(),1)),0,Dial::Lit);
    TArray<FString> Rows;
    Lines.ParseIntoArray(Rows,TEXT("\n"));
    const float Each=Step(Lines);
    for (int32 i=0;i<Rows.Num();i++) Meter(To,Rows[i],FVector2D(54,284+68*i),Dial::LogCap,Each,0,Dial::Plain);
}

void UReturnDials::Wrist()
{
    UCanvas* To;
    FVector2D Room;
    FDrawToRenderTargetContext Context;
    UKismetRenderingLibrary::ClearRenderTarget2D(this,Plain,FLinearColor::Black);
    UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(this,Plain,To,Room,Context);
    // The wrist's plate, pixel for pixel.
    Scale=Dial::FaceFine/3;
    Origin=FVector2D::ZeroVector;
    Zoom=1;
    if (bPaged)
    {
        // Step 04. GPT's surface is 1280 x 720, the screen 960 x 576: it is shown whole at three quarters, 18 units clear above and below.
        // The header is the plate's own. The approved instrument stands below it where the study fits it, at 217,110 and 845 wide.
        Origin=FVector2D(0,18);
        Zoom=.75f;
        Plate(To,Head[Leaf==1?1:0]);
        if (Leaf==1) Notes(To);
        else
        {
            // Step 07: all five readings in the page's own 1280 x 720 (Art/Vitals/Dials/README.md, Wrist).
            Tank(FVector2D(267,351),FVector2D(202,181),16,62);
            Gauge(To,FVector2D(435,148),430);
            Squeeze(To,TEXT("O2"),FVector2D(267,226),41,90,Dial::Plain);
            Squeeze(To,Volume(),FVector2D(239,295),92,265,Dial::Lit);
            Squeeze(To,TEXT("L"),FVector2D(414,339),48,48,Dial::Plain);
            Squeeze(To,Rate()+TEXT(" L/MIN"),FVector2D(267,460),41,396,Dial::Plain);
            if (bRescue)
            {
                Squeeze(To,TEXT("EMERGENCY"),FVector2D(267,547),40,420,Dial::Lit);
                Squeeze(To,TEXT("SUPPLY"),FVector2D(267,598),40,420,Dial::Lit);
            }
            else if (Stage) Squeeze(To,Fault(),FVector2D(267,572),52,420,Dial::Lit*Pulse,Stage>=2);
            else Squeeze(To,TEXT("SUIT 07"),FVector2D(267,572),52,420,Dial::Dim);
            if (bCold||bHot) Squeeze(To,Heat(),FVector2D(617,605),40,160,Dial::Lit);
            static const TCHAR* Titles[]={TEXT("HEALTH"),TEXT("FOOD"),TEXT("WATER")};
            for (int32 i=0;i<3;i++)
            {
                const double Y=223+188*i;
                Needs(To,i,FVector2D(871,Y),82,44,FVector2D(56,42),41);
                Squeeze(To,Titles[i],FVector2D(1100,Y-47),42,250,Dial::Plain);
                if (Alarm[i]) Squeeze(To,Trouble(i,Alarm[i]),FVector2D(1100,Y+15),37,237,Dial::Lit,Alarm[i]==2);
            }
        }
    }
    else if (Leaf==1) Notes(To);
    else
    {
        Tank(FVector2D(292,257),FVector2D(236,202),17,55);
        Gauge(To,FVector2D(570,33),500);
        Meter(To,TEXT("O2"),FVector2D(291,119),40,37.6f,.5f,Dial::Plain);
        Meter(To,Volume(),FVector2D(264,186),106,99.64f,.5f,Dial::Lit);
        Meter(To,TEXT("L"),FVector2D(438,234),54,50.76f,0,Dial::Plain);
        const FString Flow=Rate()+TEXT(" L/MIN");
        Meter(To,Flow,FVector2D(292,373),46,FMath::Min(43.24f,453.f/Flow.Len()),.5f,Dial::Plain);
        if (bRescue)
        {
            // Sixteen letters do not fit the warning's row beside the thermometer at a size that reads: two rows of it.
            Meter(To,TEXT("EMERGENCY"),FVector2D(293,446),36,33.84f,.5f,Dial::Lit);
            Meter(To,TEXT("SUPPLY"),FVector2D(293,488),36,33.84f,.5f,Dial::Lit);
        }
        else if (Stage) Meter(To,Fault(),FVector2D(293,462),56,52.64f,.5f,Dial::Lit*Pulse,Stage>=2);
        else Meter(To,TEXT("SUIT 07"),FVector2D(293,475),38,35.72f,.5f,Dial::Dim);
    }
    UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this,Context);
    UKismetRenderingLibrary::DrawMaterialToRenderTarget(this,Lit,Screen);
}

void UReturnDials::Glass(UCanvas* On,float Drop,const UReturnVisor& Lens)
{
    const float Unit=On->SizeY/720.f;
    Lens.Lay(On,Well->GetResource(),nullptr,Dial::GaugeAt*Unit,FVector2D(100,100)*Unit,Drop,FLinearColor::White,SE_BLEND_Modulate);
    Lens.Lay(On,nullptr,Over->GetRenderProxy(),Dial::CornerAt*Unit,Dial::CornerSize*Unit,Drop);
    // Measured from the right edge, so the group keeps to it in a wider window.
    if (OverTrio) Lens.Lay(On,nullptr,OverTrio->GetRenderProxy(),FVector2D(On->SizeX-(Dial::TrioEdge+Dial::TrioSize.X)*Unit,Dial::CornerAt.Y*Unit),Dial::TrioSize*Unit,Drop);
}
