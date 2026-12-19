#include "Cues.h"
#include "Visor.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "GlobalRenderResources.h"
#include "TextureResource.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
    const FVector2D CueSize[2]={{UReturnCues::TraceWide,UReturnCues::TraceHigh},{UReturnCues::OfferWide,UReturnCues::OfferHigh}};
    FLinearColor CueGrey(float V) { return FLinearColor(V,V,V,1); }
}

void UReturnCues::Begin()
{
    Ready();
    for (int32 i:{0,1})
    {
        Marks[i]=Sheet(this,16,16);
        Shade[i]=Sheet(this,16,16);
        Over[i]=UMaterialInstanceDynamic::Create(Bleed(),this);
        Over[i]->SetTextureParameterValue(TEXT("Marks"),Marks[i]);
        Over[i]->SetVectorParameterValue(TEXT("Units"),FLinearColor(CueSize[i].X,CueSize[i].Y,0,0));
    }
}

void UReturnCues::Read(float Bearing,float SincePulse,EReturnOffer Offered,bool bPad)
{
    FVector2D Size(1280,720);
    if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(Size);
    const float Want=FMath::Clamp(float(Size.Y)/720.f,.5f,3.f)*2;   // two samples for every pixel, as for the dials
    const bool bFit=Want!=Fine;
    if (bFit)
    {
        Fine=Want;
        for (int32 i:{0,1}) for (UTextureRenderTarget2D* T:{Marks[i].Get(),Shade[i].Get()})
        {
            T->ResizeTarget(FMath::RoundToInt(CueSize[i].X*Fine),FMath::RoundToInt(CueSize[i].Y*Fine));
            T->UpdateResourceImmediate(true);
        }
        // A picture drawn in the frame its sheet changes size comes out at the old scale. Both wait for the next frame.
        DrawnPeak=-1; bLitShown=!bLit;
    }
    // The whole circle lies on the scale from x 4 to 316. Its two ends are the same bearing, straight behind.
    Middle=160+FRotator::NormalizeAxis(Bearing)/180*156;
    const float Left=SincePulse<0 ? 0 : FMath::Clamp(1-SincePulse/FMath::Max(TraceFade,.1f),0.f,1.f);
    Peak=Left*FMath::Sqrt(Left);
    const float P=FMath::RoundToFloat(Peak*64)/64, M=P>0 ? FMath::RoundToFloat(Middle*4)/4 : 0;   // steps too small to see
    if (!bFit && (P!=DrawnPeak || M!=DrawnMiddle))
    {
        DrawnPeak=P; DrawnMiddle=M;
        Trace();
    }
    if (!bFit && (Offered!=Offer || bPad!=bPadShown || bLit!=bLitShown))
    {
        Offer=Offered; bPadShown=bPad; bLitShown=bLit;
        if (Offer!=EReturnOffer::None) Prompt();
    }
}

void UReturnCues::Into(UTextureRenderTarget2D* Sheet,const FLinearColor& Ground,TFunctionRef<void(UCanvas*)> Draw)
{
    UCanvas* To;
    FVector2D Room;
    FDrawToRenderTargetContext Context;
    UKismetRenderingLibrary::ClearRenderTarget2D(this,Sheet,Ground);
    UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(this,Sheet,To,Room,Context);
    Scale=Fine; Zoom=1; Origin=FVector2D::ZeroVector;
    Draw(To);
    Flush(To);
    UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this,Context);
}

void UReturnCues::Trace()
{
    // Wider adds to every stroke, for the dark edge beneath.
    const auto Scale0=[this](float Wider,TFunctionRef<FLinearColor(const FLinearColor&)> Ink)
    {
        const FLinearColor Low=Ink(Pen::Cold*.55f), Dim=Ink(Pen::Cold*.78f), Full=Ink(Pen::Cold);
        for (float X:{4.f,316.f}) Line(FVector2D(X,16-Wider/2),FVector2D(X,32+Wider/2),1+Wider,Low);
        Line(FVector2D(4,25),FVector2D(316,25),1+Wider,Low);
        if (Wider<=0) for (float X=17;X<304;X+=13) Line(FVector2D(X,30),FVector2D(X+1,30),2,Dim);
        for (float X:{82.f,238.f}) Line(FVector2D(X,30),FVector2D(X,35+Wider/2),1+Wider,Full);
        Path({{156,6},{160,10},{164,6}},1+Wider,Full);
        Path({{156,42},{160,38},{164,42}},1+Wider,Full);
    };
    const auto Call=[this](float Wider,const FLinearColor& Ink)
    {
        // Bars of the approved pulse, 25 being the middle of their height. They sink into the scale as they fade.
        static const float Bars[][2]={{0,14},{7,10},{12,6},{17,4},{22,2},{27,1}};
        for (float Turn:{-312.f,0.f,312.f})
            for (const auto& B:Bars) for (float S:{-1.f,1.f})
            {
                if (B[0]==0 && S<0) continue;
                const float X=DrawnMiddle+Turn+S*B[0], Half=B[1]*(.35f+.65f*DrawnPeak);
                if (X<3 || X>317) continue;
                Path({{X,25-Half},{X,25+Half}},2+Wider,Ink);
            }
    };
    Into(Marks[0],FLinearColor::Black,[&](UCanvas*)
    {
        Scale0(0,[](const FLinearColor& C){ return C.CopyWithNewOpacity(1); });
        if (DrawnPeak>0) Call(0,FMath::Lerp(Pen::Cold*.55f,Pen::Phosphor,DrawnPeak).CopyWithNewOpacity(1));
    });
    Into(Shade[0],FLinearColor::White,[&](UCanvas*)
    {
        for (const auto& Ring:{FVector2f(5,.8f),FVector2f(3,.55f),FVector2f(1.5f,.35f)})
        {
            Scale0(Ring.X,[&Ring](const FLinearColor&){ return CueGrey(Ring.Y); });
            if (DrawnPeak>0) Call(Ring.X,CueGrey(FMath::Lerp(1.f,Ring.Y,DrawnPeak)));
        }
    });
}

void UReturnCues::Prompt()
{
    const FVector2D Aim(OfferWide/2,OfferAim);
    static const TCHAR* Verbs[]={TEXT(""),TEXT("INSPECT"),TEXT("ENTER POD"),TEXT("EXIT POD"),TEXT("OPEN"),TEXT("CLOSE"),TEXT("GATHER"),TEXT("INTERACT")};
    const TCHAR* Verb=Verbs[int32(Offer)];
    const float Key=26, Gap=9, Em=16, Long=FCString::Strlen(Verb)*Em*.6f;   // Plex Mono is .6 em wide
    const FVector2D Cap(Aim.X-(Key+Gap+Long)/2+Key/2,Aim.Y+OfferRow+Key/2), Word(Cap.X+Key/2+Gap,Cap.Y+5.6);
    const auto Focus=[this,Aim](float Width,const FLinearColor& Ink)
    {
        for (int32 X:{-1,1}) for (int32 Y:{-1,1})
        {
            const FVector2D S(X,Y);
            Path({Aim+S*FVector2D(11,4),Aim+S*FVector2D(11,8),Aim+S*FVector2D(8,11),Aim+S*FVector2D(4,11)},Width,Ink);
        }
    };
    Into(Marks[1],FLinearColor::Black,[&](UCanvas* To)
    {
        Focus(1.6f,Pen::Phosphor);
        Arc(Aim,FVector2D(.8,.8),0,360,1.6f,Pen::Pointer);
        Glyph(Cap,Key,bPadShown);
        Flush(To);
        Type(To,Verb,Word,Em,Pen::Phosphor);
    });
    // A dark edge, as in the study, instead of a bar. The key alone has a dark face.
    Into(Shade[1],FLinearColor::White,[&](UCanvas* To)
    {
        // Over a lit screen the dark edge is not enough: the screen's own words are of the same green and the same weight,
        // and run between the letters. There alone the word gets a soft dark bed, drawn first so the edges below lie over it.
        if (bLitShown)
        {
            const FVector2D Mid(Word.X+Long/2,Cap.Y);
            for (const auto& Ring:{FVector2f(9,.82f),FVector2f(7.5f,.6f),FVector2f(6,.4f),FVector2f(4.5f,.25f),FVector2f(3,.16f)})
            {
                const double W=Long/2+Ring.X, H=5.6+Ring.X, Cut=Ring.X*.6+2;
                const FVector2D Edge[]={{-W+Cut,-H},{W-Cut,-H},{W,-H+Cut},{W,H-Cut},{W-Cut,H},{-W+Cut,H},{-W,H-Cut},{-W,-H+Cut}};
                for (int32 i=0;i<8;i++) Solid(Mid,Mid+Edge[i],Mid+Edge[(i+1)%8],CueGrey(Ring.Y));
            }
        }
        for (const auto& Ring:{FVector2f(9,.8f),FVector2f(7.5f,.5f),FVector2f(6,.22f),FVector2f(4.5f,.05f)}) Focus(Ring.X,CueGrey(Ring.Y));
        Arc(Aim,FVector2D(1.2,1.2),0,360,3.5f,CueGrey(.1f));
        for (const auto& Ring:{FVector2f(17,.8f),FVector2f(16,.5f),FVector2f(15,.22f),FVector2f(14,.04f)})
            for (int32 i=0;i<36;i++)
            {
                // A circle for the pad, a rounded square for the key.
                const auto Rim=[&](int32 k){ const FVector2D D=Pen::Turn(k*10.f); const double Far=bPadShown ? 1 : 1/FMath::Pow(FMath::Pow(FMath::Abs(D.X),6)+FMath::Pow(FMath::Abs(D.Y*1.07),6),1/6.); return Cap+D*Far*Ring.X; };
                Solid(Cap,Rim(i),Rim(i+1),CueGrey(Ring.Y));
            }
        Flush(To);
        for (const auto& Ring:{FVector2f(4.5f,.07f),FVector2f(3.5f,.14f),FVector2f(2.5f,.3f),FVector2f(1.2f,.7f)})
            for (int32 i=0;i<12;i++) Type(To,Verb,Word+Pen::Turn(i*30.f)*Ring.X,Em,FLinearColor(0,0,0,Ring.Y));
    });
}

void UReturnCues::Glass(UCanvas* Screen,float Drop,const UReturnVisor* Lens)
{
    const float Unit=Screen->SizeY/720.f;
    const FVector2D At[2]={{Screen->SizeX/2-TraceWide*Unit/2,TraceTop*Unit+Drop},{Screen->SizeX/2-OfferWide*Unit/2,Screen->SizeY/2-OfferAim*Unit+Drop}};
    for (int32 i:{0,1})
    {
        if (i ? Offer==EReturnOffer::None : !Lens) continue;
        if (!i)
        {
            // The trace is on the glass, so it is seen through the lens with everything else there. Its middle hardly moves.
            Lens->Lay(Screen,Shade[0]->GetResource(),nullptr,At[0]-FVector2D(0,Drop),CueSize[0]*Unit,Drop,FLinearColor::White,SE_BLEND_Modulate);
            Lens->Lay(Screen,nullptr,Over[0]->GetRenderProxy(),At[0]-FVector2D(0,Drop),CueSize[0]*Unit,Drop);
            continue;
        }
        // The prompt is one picture in two parts: the mark stays at the aim, and the key with its word can be set clear of a lit screen.
        const double Cut=i ? OfferSplit/CueSize[i].Y : 1;
        const FVector2D Moved=i ? ((Row-FVector2D(0,OfferRow+13))*Unit).RoundToVector() : FVector2D::ZeroVector;
        for (int32 Part=0;Part<=i;Part++)
        {
            const FVector2D From(0,Part?Cut:0), To(1,Part?1:Cut), Put=At[i]+(Part ? FVector2D(0,OfferSplit*Unit)+Moved : FVector2D::ZeroVector), Size=CueSize[i]*FVector2D(1,To.Y-From.Y)*Unit;
            FCanvasTileItem Under(Put,Shade[i]->GetResource(),Size,From,To,FLinearColor::White);
            Under.BlendMode=SE_BLEND_Modulate;
            Screen->DrawItem(Under);
            FCanvasTileItem Tile(Put,Over[i]->GetRenderProxy(),Size,From,To);
            Screen->DrawItem(Tile);
        }
    }
}
