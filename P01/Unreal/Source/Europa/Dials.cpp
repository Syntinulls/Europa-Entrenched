#include "Dials.h"
#include "Vitals.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace Dial
{
    const FVector2D CornerAt(24,530), CornerSize(312,190);          // of the 1280 x 720 reference frame
    const FVector2D FaceSize(320,192);
    const float CornerFine=2, FaceFine=3;                          // samples per pixel of the result, and per unit of the wrist
    const FVector2D GaugeAt(193,584);                              // the visor's thermometer, 100 x 100. As high as the tank dial beside it, top and bottom
    // The arrow follows change that lasts. Seconds it is evened out over, and degrees a second that bring the arrow and let it go:
    // the cabin's own small drift to its resting warmth stays below them, as does a body within a quarter degree of where it settles.
    const float TrendOver=2.5f, TrendOn=.004f, TrendOff=.002f;
    // Degrees a second that add the second and the third arrow: one and two degrees a minute. An arrow goes again a little below its mark.
    const float Faster[]={1/60.f,2/60.f}, Slack=.85f;
    // Seconds. The light reaches the next arrow after Pass, grows for Rise and dies away for Fall. Then all rest, dim, until the next round. A round takes Every from start to start, less with each arrow.
    const float Pass=.2f, Rise=.16f, Fall=.45f, Every[]={3,2.2f,1.5f}, Dim=.3f;
}

void UReturnDials::Begin()
{
    Ready();
    auto* Base=Bleed();
    Plain=Sheet(this,int32(Dial::FaceSize.X*Dial::FaceFine),int32(Dial::FaceSize.Y*Dial::FaceFine));
    Lit=Sheet(this,Plain->SizeX,Plain->SizeY);
    Corner=Sheet(this,int32(Dial::CornerSize.X*Dial::CornerFine),int32(Dial::CornerSize.Y*Dial::CornerFine));
    Well=Sheet(this,16,16);
    Over=UMaterialInstanceDynamic::Create(Base,this);
    Over->SetTextureParameterValue(TEXT("Marks"),Corner);
    Over->SetVectorParameterValue(TEXT("Units"),FLinearColor(Dial::CornerSize.X,Dial::CornerSize.Y,0,0));
    Screen=UMaterialInstanceDynamic::Create(Base,this);
    Screen->SetTextureParameterValue(TEXT("Marks"),Plain);
    Screen->SetVectorParameterValue(TEXT("Units"),FLinearColor(Dial::FaceSize.X,Dial::FaceSize.Y,1,0));
}

// The tank's own state, in water and in cabin air alike. The filter's belongs to the pod (hatch impact delivery).
FString UReturnDials::Fault() const { return Stage>=3 ? TEXT("O₂ EMPTY") : Stage==2 ? TEXT("CRITICAL") : Stage==1 ? TEXT("LOW RESERVE") : TEXT(""); }
FString UReturnDials::Air() const { return Stage>=3 ? TEXT("O₂ EMPTY") : Stage==2 ? TEXT("CRITICAL") : Stage==1 ? TEXT("LOW O₂") : TEXT(""); }
FString UReturnDials::Heat() const { return bHot ? TEXT("HEAT") : bCold ? TEXT("COLD") : TEXT(""); }

void UReturnDials::Read(const UReturnVitals& V,float Dt,bool bCalm)
{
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
    const FString Now=FString::Printf(TEXT("%s %s %s %s %s %.3f %.3f %.3f %d %.2f %.2f %.2f %d"),*Volume(),*Rate(),*Fault(),*Air(),*Heat(),Share,Lean,Pulse,Trend*Speed,Shine(0),Shine(1),Shine(2),Fit.X);
    if (Now==Said) return;
    Said=Now;
    if (Corner->SizeX!=Fit.X || Corner->SizeY!=Fit.Y) { Corner->ResizeTarget(Fit.X,Fit.Y); Corner->UpdateResourceImmediate(true); }

    UCanvas* To;
    FVector2D Room;
    FDrawToRenderTargetContext Context;
    if (const int32 Side100=FMath::RoundToInt(100*Want); Well->SizeX!=Side100)
    {
        // Lets the column stand out over frost and lit ice. The artwork's tube is filled at 82%.
        Well->ResizeTarget(Side100,Side100);
        Well->UpdateResourceImmediate(true);
        UKismetRenderingLibrary::ClearRenderTarget2D(this,Well,FLinearColor::White);
        UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(this,Well,To,Room,Context);
        Scale=Want; Zoom=1; Origin=FVector2D::ZeroVector;
        const FLinearColor Dark(.18f,.18f,.18f,1);
        Path({{50,10},{50,82}},14,Dark);
        Arc(FVector2D(50,89.14),FVector2D(5,5),0,360,10,Dark);
        Flush(To);
        UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this,Context);
    }
    UKismetRenderingLibrary::ClearRenderTarget2D(this,Corner,FLinearColor::Black);
    UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(this,Corner,To,Room,Context);
    Scale=Want;
    const auto At=[this](double X,double Y,float By){ Origin=FVector2D(X,Y)-Dial::CornerAt; Zoom=By; };
    const FVector2D Hub(50,50);
    const auto Tick=[this,&Hub](float Angle,float Long,float Width,const FLinearColor& Ink){ const FVector2D D=Pen::Turn(Angle); Line(Hub+D*46,Hub+D*(46-Long),Width,Ink); };

    // Tank. The fill uncovers clockwise from the lower left in proportion to what is left.
    At(63,583,1.3f);
    for (int32 i=0;i<=48;i++) Tick(-120+5*i,i%4?5:9,1.4f,Pen::Faint);
    const int32 Filled=Share>0 ? FMath::Clamp(FMath::CeilToInt(Share*49),1,49) : 0;
    for (int32 i=0;i<Filled;i++) Tick(-120+5*i,7,2.8f,Stage?Pen::Urgent:Pen::Phosphor);
    const auto Icon=[this](FVector2D From,float By,TArray<FVector2D> Points){ for (FVector2D& P:Points) P=From+P*By; Path(Points,1.7f*By,Pen::Phosphor); };
    Icon(FVector2D(41,28),.75f,{{2,6},{5,3},{10,3},{13,6},{13,16},{10,19},{5,19},{2,16},{2,6},{5,3}});
    Icon(FVector2D(41,28),.75f,{{16,14},{16.2,12.7},{16.8,11.7},{17.7,11.15},{19,11},{20.3,11.15},{21.2,11.7},{21.8,12.7},{22,14},{21.6,15.2},{20.5,16.8},{18.6,18.7},{16,21},{22,21}});
    Flush(To);
    Type(To,Volume(),FVector2D(44,68),19,Stage?Pen::Urgent:Pen::Phosphor,.5f);
    Type(To,TEXT("L"),FVector2D(71,68),15,Pen::Phosphor,.5f);

    At(Dial::GaugeAt.X,Dial::GaugeAt.Y,1);
    Gauge();
    At(0,0,1);
    const FLinearColor Warning=(Pen::Urgent*Pulse).CopyWithNewOpacity(1);
    if (Stage) Alert(FVector2D(68,548),Warning);
    if (bCold||bHot) Alert(FVector2D(207,548),Pen::Urgent);
    Flush(To);
    if (Stage) Type(To,Air(),FVector2D(139,566),16,Warning,.5f);
    if (bCold||bHot) Type(To,Heat(),FVector2D(260,566),16,Pen::Urgent,.5f);
    UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this,Context);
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
    return Dial::Dim+(1-Dial::Dim)*FMath::RoundToFloat(Bright*16)/16;   // in steps too fine to see, so a resting arrow is not drawn again
}

// Art/Instruments/Dials/Thermometer.svg and ThermalTrend.svg. Only the column and its cap move. The arrows stand around one place, whatever they do.
void UReturnDials::Gauge()
{
    const FLinearColor& Ink=Pen::Phosphor;
    TArray<FVector2D> Glass={{43,82},{43,10}};
    for (int32 i=1;i<=12;i++) Glass.Add(FVector2D(50,10)+Pen::Turn(-90+i*15.f)*7);
    Glass.Add(FVector2D(57,82));
    for (int32 i=1;i<=24;i++) Glass.Add(FVector2D(50,89.14)+Pen::Turn(44.43f+i*271.14f/24)*10);
    Path(Glass,2.6f,Ink);
    for (const double X:{21.,28.,35.})
    {
        TArray<FVector2D> Wave;
        for (int32 i=0;i<=10;i++)
        {
            const double T=i/10., U=1-T;
            Wave.Add(FVector2D(X,19)+FVector2D(7,-6)*(3*U*U*T)+FVector2D(-5,-8)*(3*U*T*T)+FVector2D(2,-15)*(T*T*T));
        }
        Path(Wave,2.6f,Ink);
    }
    Line({25,78},{25,98},2.3f,Ink);
    Line({16,83},{34,93},2.3f,Ink);
    Line({16,93},{34,83},2.3f,Ink);
    Path({{21,80},{25,84},{29,80}},2.3f,Ink);
    Path({{21,96},{25,92},{29,96}},2.3f,Ink);
    const double Top=Cap();
    Arc(FVector2D(50,89),FVector2D(3,3),0,360,6,Ink);
    Line({50,89},{50,Top},6,Ink);
    Line({47,Top},{53,Top},4,Pen::Urgent);
    for (int32 i=0;i<(Trend?Speed:0);i++)
    {
        const double Y=50+Trend*((Speed-1)*.5-i)*10;
        Path({{19,Y+4.*Trend},{27,Y-4.*Trend},{35,Y+4.*Trend}},4,(Pen::Urgent*Shine(i)).CopyWithNewOpacity(1));
    }
}

void UReturnDials::Wrist()
{
    UCanvas* To;
    FVector2D Room;
    FDrawToRenderTargetContext Context;
    UKismetRenderingLibrary::ClearRenderTarget2D(this,Plain,FLinearColor::Black);
    UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(this,Plain,To,Room,Context);
    Scale=Dial::FaceFine;
    Origin=FVector2D::ZeroVector;
    Zoom=1;
    Line(FVector2D(12,117),FVector2D(308,117),1,Pen::Divider);
    Line(FVector2D(160,11),FVector2D(160,107),1,Pen::Divider);
    const FVector2D Wide(69,79), Tank(82,90);
    Arc(Tank,Wide,-90,90,5,Pen::Divider,2,5);
    if (Share>0) Arc(Tank,Wide,-90,-90+180*Share,5,Pen::Urgent);
    // The same thermometer in the dial's old place, its tube over the word below it and well clear of it.
    Origin=FVector2D(238-50*.8,5);
    Zoom=.8f;
    Gauge();
    Origin=FVector2D::ZeroVector;
    Zoom=1;
    const FString Row=Fault();
    const FLinearColor Warning=(Pen::Urgent*Pulse).CopyWithNewOpacity(1);
    if (!Row.IsEmpty())
    {
        Path({{11,163},{23,142},{35,163},{11,163},{23,142}},1.55f,Warning);
        Line(FVector2D(23,149),FVector2D(23,156),1.55f,Warning);
        Line(FVector2D(23,158),FVector2D(23,160),1.55f,Warning);
    }
    Flush(To);
    Type(To,TEXT("TANK"),FVector2D(82,34),15,Pen::Phosphor,.5f,1);
    Type(To,Volume(),FVector2D(33,78),44,Stage?Pen::Urgent:Pen::Phosphor);
    Type(To,TEXT("L"),FVector2D(116,78),22,Pen::Phosphor);
    Type(To,TEXT("DRAW"),FVector2D(18,106),15,Pen::Phosphor);
    Type(To,Rate(),FVector2D(97,106),15,Pen::Phosphor,1);
    Type(To,TEXT("L/min"),FVector2D(104,106),15,Pen::Phosphor);
    Type(To,TEXT("TEMP"),FVector2D(238,106),15,Pen::Phosphor,.5f,1);
    if (!Row.IsEmpty()) Type(To,Row,FVector2D(45,161),16,Warning,0,1);
    UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this,Context);
    UKismetRenderingLibrary::DrawMaterialToRenderTarget(this,Lit,Screen);
}

void UReturnDials::Glass(UCanvas* On,float Drop)
{
    const float Unit=On->SizeY/720.f;
    FCanvasTileItem Under(FVector2D(Dial::GaugeAt.X*Unit,Dial::GaugeAt.Y*Unit+Drop),Well->GetResource(),FVector2D(100,100)*Unit,FLinearColor::White);
    Under.BlendMode=SE_BLEND_Modulate;
    On->DrawItem(Under);
    FCanvasTileItem Tile(FVector2D(Dial::CornerAt.X*Unit,Dial::CornerAt.Y*Unit+Drop),Over->GetRenderProxy(),Dial::CornerSize*Unit);
    On->DrawItem(Tile);
}
