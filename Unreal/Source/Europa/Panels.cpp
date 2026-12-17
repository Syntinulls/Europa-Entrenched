#include "Panels.h"
#include "Body.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace Panel
{
    const FVector2D Size[2]={{768,256},{896,504}};                 // the approved pictures. All positions below are their pixels
    const float Fine=1.5f;                                         // samples per pixel of those
    const FLinearColor Muted=Pen::Ink(0x40,0xAD,0x50);
    double Base(double Middle,double High) { return Middle+.375*High; }   // the pictures place type by its middle, the pen by its baseline
}

void UReturnPanels::Fit(int32 Face,UStaticMeshComponent* To,const TCHAR* Slot)
{
    const FVector2D Size=Panel::Size[Face];
    Plain[Face]=FReturnPen::Sheet(this,int32(Size.X*Panel::Fine),int32(Size.Y*Panel::Fine));
    Lit[Face]=FReturnPen::Sheet(this,Plain[Face]->SizeX,Plain[Face]->SizeY);
    Lit[Face]->bAutoGenerateMips=true;                             // smaller copies, so type and raster settle instead of shimmering across the cabin
    Lit[Face]->UpdateResourceImmediate(true);
    Screen[Face]=UMaterialInstanceDynamic::Create(FReturnPen::Bleed(),this);
    Screen[Face]->SetTextureParameterValue(TEXT("Marks"),Plain[Face]);
    Screen[Face]->SetVectorParameterValue(TEXT("Units"),FLinearColor(Size.X/2,Size.Y/2,2,0));   // the pictures darken two rows in six. 2: the panels' own glass
    if (UMaterialInstanceDynamic* M=Art::Paint(To,Slot))
    {
        M->SetTextureParameterValue(TEXT("Color"),LoadObject<UTexture2D>(nullptr,TEXT("/Game/P01/Art/T_White.T_White")));
        M->SetVectorParameterValue(TEXT("Tint"),FLinearColor(.001f,.011f,.002f));               // unlit phosphor, as on the wrist
        M->SetTextureParameterValue(TEXT("Shine"),Lit[Face]);
    }
}

void UReturnPanels::Begin(UStaticMeshComponent* ExitFace,UStaticMeshComponent* FilterFace)
{
    Nib.Ready();
    Nib.Scale=Panel::Fine;
    Fit(0,ExitFace,TEXT("Panel_Exit"));
    Fit(1,FilterFace,TEXT("Panel_Filter"));
    Show(false);
}

void UReturnPanels::Show(bool bInspected)
{
    if (Told==int32(bInspected)) return;
    if (Told<0) Draw(0,[this](UCanvas* To){ Exit(To); });
    Draw(1,[&](UCanvas* To){ Filter(To,bInspected); });
    Told=bInspected;
}

void UReturnPanels::Draw(int32 Face,TFunctionRef<void(UCanvas*)> Marks)
{
    UCanvas* To;
    FVector2D Room;
    FDrawToRenderTargetContext Context;
    UKismetRenderingLibrary::ClearRenderTarget2D(this,Plain[Face],FLinearColor::Black);
    UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(this,Plain[Face],To,Room,Context);
    Marks(To);
    UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this,Context);
    UKismetRenderingLibrary::DrawMaterialToRenderTarget(this,Lit[Face],Screen[Face]);
    Lit[Face]->UpdateResourceImmediate(false);                     // makes the smaller copies
}

void UReturnPanels::Exit(UCanvas* To)
{
    using namespace Panel;
    Nib.Line({30,115},{731,115},3,Muted);
    Nib.Path({{589,38},{589,91}},6,Pen::Phosphor);
    Nib.Path({{565,65},{589,91},{614,65}},6,Pen::Phosphor);
    TArray<FVector2D> Box;
    const FVector2D Corners[4]={{713,153},{713,208},{540,208},{540,153}};
    for (int32 c=0;c<4;c++) for (int32 i=0;i<=4;i++) Box.Add(Corners[c]+Pen::Turn(c*90.f+i*22.5f)*8);
    Box.Add(FVector2D(Box[0]));
    Nib.Path(Box,3,Muted);
    Nib.Flush(To);
    Nib.Type(To,TEXT("LOWER HATCH"),{29,Base(61,55)},55,Pen::Phosphor);
    Nib.Type(To,TEXT("DECK"),{555,Base(179,40)},40,Pen::Phosphor);
}

void UReturnPanels::Filter(UCanvas* To,bool bInspected)
{
    using namespace Panel;
    Nib.Line({54,126},{842,126},3,Muted);
    Nib.Path({{59,295},{129,172},{199,295},{59,295}},8,Pen::Urgent);
    Nib.Line({129,215},{129,255},9,Pen::Urgent);
    Nib.Path({{129,273}},12,Pen::Urgent);
    for (int32 X=57;X<847;X+=20) Nib.Line({double(X),445},{X+10.,445},12,Muted);
    Nib.Flush(To);
    Nib.Type(To,TEXT("TANK FILTER"),{53,Base(70,62)},62,Pen::Phosphor);
    Nib.Type(To,TEXT("ER / 07"),{671,Base(72,32)},32,Muted);
    Nib.Type(To,TEXT("OFFLINE"),{240,Base(231,108)},108,Pen::Urgent);
    if (bInspected) Nib.Type(To,TEXT("REFILL UNAVAILABLE"),{56,Base(362,41)},41,Pen::Phosphor);   // the fault, confirmed. Nothing is repaired
}
