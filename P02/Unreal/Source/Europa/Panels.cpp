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
    const FVector2D Size[]={{768,256},{896,504},{1080,336},{896,504},{1024,256}};   // the delivered plates. All positions below are their pixels
    const float Fine=1.5f;                                         // samples per pixel of those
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
    Screen[Face]->SetVectorParameterValue(TEXT("Units"),FLinearColor(Size.X/2,Size.Y/2,2,Pen::Crisp));   // the pictures darken two rows in six. 2: the panels' own glass
    if (UMaterialInstanceDynamic* M=Art::Paint(To,Slot))
    {
        M->SetTextureParameterValue(TEXT("Color"),LoadObject<UTexture2D>(nullptr,TEXT("/Game/P02/Art/T_White.T_White")));
        M->SetVectorParameterValue(TEXT("Tint"),FLinearColor(.001f,.011f,.002f));               // unlit phosphor, as on the wrist
        M->SetTextureParameterValue(TEXT("Shine"),Lit[Face]);
        // A dark metal returns no lamp light. As glass, the clock lost its right side to the cabin lamp beside it. The hatch keeps its approved face.
        if (Face!=Hatch) M->SetScalarParameterValue(TEXT("Metal"),1);
    }
}

void UReturnPanels::Begin(UStaticMeshComponent* const (&Glass)[Faces])
{
    Nib.Ready();
    Nib.Scale=Panel::Fine;
    Deck=FReturnPen::Picture(TEXT("Face_Hatch"));
    Filtering[0]=FReturnPen::Picture(TEXT("Face_Filter"));
    Filtering[1]=FReturnPen::Picture(TEXT("Face_Filter_Inspect"));
    Header[0]=FReturnPen::Picture(TEXT("Layer_Clock_Header"));
    Header[1]=FReturnPen::Picture(TEXT("Layer_Reserve_Header"));
    Header[2]=FReturnPen::Picture(TEXT("Layer_Trip_Header"));
    Service=FReturnPen::Picture(TEXT("Layer_Fabricator"));
    Bank=FReturnPen::Picture(TEXT("Face_Cells"));
    static const TCHAR* Slots[Faces]={TEXT("Panel_Exit"),TEXT("Panel_Filter"),TEXT("Panel_Clock"),TEXT("Panel_Fabricator"),TEXT("Panel_Cells")};
    for (int32 i=0;i<Faces;i++) Fit(i,Glass[i],Slots[i]);
    Show(FReturnPod(),EPodPart::None);
}

void UReturnPanels::Show(const FReturnPod& Pod,EPodPart Answered)
{
    Draw(Hatch,0,[&](UCanvas* To){ Nib.Plate(To,Deck); });
    // The fault is the tank's refill. The cabin's own air is fine, and the panel says so by not mentioning it.
    // Asked, the valve tries its seat and the panel names what is missing for as long as that takes.
    const int32 Valve=Answered==EPodPart::Filter && !Pod.bFiltering ? 1 : 0;
    Draw(Filter,Valve,[&](UCanvas* To){ Nib.Plate(To,Filtering[Valve]); });
    // The heading changes at fifteen and at five minutes, and stays at PWR CUT through zero. The picture itself never flickers:
    // the flash of the last five minutes is the light of the whole face (AReturnDiver::ClockLight).
    Draw(Clock,Pod.Shown(),[&](UCanvas* To)
    {
        Nib.Plate(To,Header[FMath::Min(Pod.Stage(),2)]);
        Nib.Digits(To,Pod.Clock(),{40,136});
    });
    // Held and required under the two unnamed silhouettes.
    Draw(Fabricator,Pod.Copper*10+Pod.Iron,[&](UCanvas* To)
    {
        Nib.Plate(To,Service);
        Nib.Meter(To,FString::Printf(TEXT("%d/2"),Pod.Copper),{221,352},88,82.72f,.5f);
        Nib.Meter(To,FString::Printf(TEXT("%d/1"),Pod.Iron),{674,352},88,82.72f,.5f);
    });
    // The bank states its two faults and the climate's, which is a separate one. It answers nothing until cells can be installed (Step 09).
    Draw(Cells,0,[&](UCanvas* To){ Nib.Plate(To,Bank); });
}

void UReturnPanels::Draw(int32 Face,int32 State,TFunctionRef<void(UCanvas*)> Marks)
{
    if (Told[Face]==State) return;
    Told[Face]=State;
    Drawn[Face]++;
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
