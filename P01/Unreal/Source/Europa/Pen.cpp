#include "Pen.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Texture.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Materials/MaterialInterface.h"
#include "Misc/Paths.h"

void FReturnPen::Ready()
{
    const FString File=FPaths::ProjectContentDir()/TEXT("P01Type/IBMPlexMono-Medium.ttf");
    if (!FPaths::FileExists(File)) UE_LOG(LogTemp,Fatal,TEXT("Missing instrument type. Run Build-Unreal.ps1 -Step Art"));
    Plex=MakeShared<FStandaloneCompositeFont>(NAME_None,File,EFontHinting::None,EFontLoadingPolicy::LazyLoad);
    Carrier.Reset(NewObject<UFont>());
    Carrier->FontCacheType=EFontCacheType::Runtime;
}

UMaterialInterface* FReturnPen::Bleed()
{
    auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/P01/Art/M_Phosphor.M_Phosphor"));
    if (!Base) UE_LOG(LogTemp,Fatal,TEXT("Missing M_Phosphor. Run Build-Unreal.ps1 -Step Art"));
    return Base;
}

UTextureRenderTarget2D* FReturnPen::Sheet(UObject* Outer,int32 Wide,int32 High)
{
    auto* T=NewObject<UTextureRenderTarget2D>(Outer);
    T->RenderTargetFormat=RTF_RGBA16f;
    T->ClearColor=FLinearColor::Black;
    T->AddressX=T->AddressY=TA_Clamp;
    T->InitAutoFormat(Wide,High);
    T->UpdateResourceImmediate(true);
    return T;
}

void FReturnPen::Glyph(FVector2D Middle,float Size,bool bPad)
{
    const double By=Size/32;
    const auto Put=[Middle,By](double X,double Y){ return Middle+(FVector2D(X,Y)-16)*By; };
    TArray<FVector2D> Edge;
    if (bPad) for (int32 i=0;i<=40;i++) Edge.Add(Middle+Pen::Turn(i*9.f)*14*By);
    else
    {
        static const FVector2D Corners[4]={{26,7},{26,25},{6,25},{6,7}};
        for (int32 c=0;c<4;c++) for (int32 i=0;i<=6;i++) { const FVector2D D=Pen::Turn(c*90.f+i*15); Edge.Add(Put(Corners[c].X+4*D.X,Corners[c].Y+4*D.Y)); }
        Edge.Add(FVector2D(Edge[0]));
    }
    for (int32 i=1;i<Edge.Num();i++) Solid(Middle,Edge[i-1],Edge[i],Pen::Back);
    Path(Edge,1.6f*By,Pen::Phosphor);
    if (bPad) { Line(Put(11,9),Put(21,23),2.3f*By,Pen::Pointer); Line(Put(11,23),Put(21,9),2.3f*By,Pen::Pointer); }
    else { Path({Put(21,9),Put(12,9),Put(12,23),Put(21,23)},2.2f*By,Pen::Pointer); Line(Put(12,16),Put(20,16),2.2f*By,Pen::Pointer); }
}

void FReturnPen::Solid(FVector2D A,FVector2D B,FVector2D C,const FLinearColor& Ink)
{
    FCanvasUVTri T;
    const auto Put=[this](FVector2D P){ return (Origin+P*Zoom)*Scale; };
    T.V0_Pos=Put(A); T.V1_Pos=Put(B); T.V2_Pos=Put(C);
    T.V0_UV=T.V1_UV=T.V2_UV=FVector2D::ZeroVector;
    T.V0_Color=T.V1_Color=T.V2_Color=Ink;
    Marks.Add(T);
}

void FReturnPen::Line(FVector2D A,FVector2D B,float Width,const FLinearColor& Ink)
{
    const FVector2D Along=(B-A).GetSafeNormal(), Side=FVector2D(-Along.Y,Along.X)*Width*.5;
    Solid(A-Side,B-Side,B+Side,Ink);
    Solid(A-Side,B+Side,A+Side,Ink);
}

void FReturnPen::Path(const TArray<FVector2D>& Points,float Width,const FLinearColor& Ink)
{
    for (int32 i=1;i<Points.Num();i++) Line(Points[i-1],Points[i],Width,Ink);
    // Round ends and corners.
    for (const FVector2D& P:Points)
        for (int32 i=0;i<10;i++) Solid(P,P+Pen::Turn(i*36.f)*Width*.5,P+Pen::Turn(i*36.f+36)*Width*.5,Ink);
}

void FReturnPen::Arc(FVector2D Middle,FVector2D Radius,float From,float To,float Width,const FLinearColor& Ink,float Dash,float Gap)
{
    // Short steps, measured along the curve so dashes keep their length on an ellipse.
    const int32 Steps=FMath::Max(8,FMath::CeilToInt((To-From)*2));
    double Run=0;
    FVector2D Last=Middle+Pen::Turn(From)*Radius;
    for (int32 i=1;i<=Steps;i++)
    {
        const float A=From+(To-From)*i/Steps;
        const FVector2D Next=Middle+Pen::Turn(A)*Radius, Out0=((Last-Middle)/(Radius*Radius)).GetSafeNormal(), Out1=((Next-Middle)/(Radius*Radius)).GetSafeNormal();
        const double Long=FVector2D::Distance(Last,Next);
        if (Dash<=0 || FMath::Fmod(Run+Long/2,double(Dash+Gap))<Dash)
        {
            const FVector2D A0=Last-Out0*Width*.5, A1=Last+Out0*Width*.5, B0=Next-Out1*Width*.5, B1=Next+Out1*Width*.5;
            Solid(A0,B0,B1,Ink);
            Solid(A0,B1,A1,Ink);
        }
        Run+=Long;
        Last=Next;
    }
}

void FReturnPen::Alert(FVector2D At,const FLinearColor& Ink)
{
    const auto Draw24=[this,At,&Ink](TArray<FVector2D> P){ for (FVector2D& V:P) V+=At; Path(P,1.7f,Ink); };
    Draw24({{12,2},{23,21},{1,21},{12,2}});
    Draw24({{12,9},{12,14}});
    Draw24({{12,17},{12,17.5}});
}

void FReturnPen::Flush(UCanvas* To)
{
    if (Marks.Num())
    {
        FCanvasTriangleItem Item(Marks,GWhiteTexture);
        Item.BlendMode=SE_BLEND_Opaque;
        To->DrawItem(Item);
    }
    Marks.Reset();
}

void FReturnPen::Type(UCanvas* To,const FString& Text,FVector2D At,float Size,const FLinearColor& Ink,float Align,float Spacing)
{
    // Sizes are pixels per em in the layout and points at 96 per inch here. The given point is on the baseline.
    FSlateFontInfo Font(Plex,Size*Zoom*Scale*.75f);
    const TSharedRef<FSlateFontMeasure> Ruler=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
    const float Between=Spacing*Zoom*Scale;
    const double Long=Ruler->Measure(Text,Font).X+Between*(Text.Len()-1);
    const double Baseline=Ruler->GetMaxCharacterHeight(Font)+Ruler->GetBaseline(Font);
    const FVector2D Put=(Origin+At*Zoom)*Scale-FVector2D(Long*Align,Baseline);
    FCanvasTextItem Item(Put,FText::FromString(Text),Font,Ink);
    Item.Font=Carrier.Get();
    Item.HorizSpacingAdjust=Between;
    // The approved screens set Plex Medium a little heavier than the file draws it.
    To->DrawItem(Item);
    Item.Position=Put+FVector2D(Size*Zoom*Scale*.02,0);
    To->DrawItem(Item);
}
