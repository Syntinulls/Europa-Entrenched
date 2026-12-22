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

void UReturnPanels::Begin(UStaticMeshComponent* const (&Glass)[Faces],bool bStep04)
{
    Nib.Ready();
    bPlates=bStep04;
    if (bPlates)
    {
        static const TCHAR* Names[]={TEXT("Plate_Clock"),TEXT("Plate_Reserve"),TEXT("Plate_Trip"),TEXT("Plate_Zero"),TEXT("Plate_Stable"),TEXT("Plate_Filter"),TEXT("Plate_Filter_Inspect"),TEXT("Plate_Filter_Online"),
            TEXT("Plate_Fabricator"),TEXT("Plate_Fabricator_Online"),TEXT("Plate_Cells"),TEXT("Plate_Cells_A"),TEXT("Plate_Cells_B"),TEXT("Plate_Cells_Stable")};
        TObjectPtr<UTexture2D>* Into[]={&Hours[0],&Hours[1],&Hours[2],&Hours[3],&Hours[4],&Seats[0],&Seats[1],&Seats[2],&Works[0],&Works[1],&Sockets[0],&Sockets[1],&Sockets[2],&Sockets[3]};
        for (int32 i=0;i<UE_ARRAY_COUNT(Names);i++) *Into[i]=FReturnPen::Picture(Names[i]);
    }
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
    if (bPlates)
    {
        // Step 04. Each face is one plate chosen by the state of its machine. The countdown keeps its digits where they were, from y 130 down,
        // and gives the whole face to POWER STABLE once both cells are in. Nothing here is asked or offered: that stands at the aim.
        if (Pod.bCassette)
        {
            // While gas is moving, reserve stays visible and the bar follows the docked tank.
            const int32 Share=Pod.Share(), Holds=Pod.Hold(), Room=FMath::RoundToInt32(Pod.StoredWhole);
            const bool bGone=Pod.Filter<=0, bLow=Pod.Low();
            Draw(Filter,Key(Pod),[&](UCanvas* To)
            {
                const int32 Capacity=FMath::Max(1,FMath::RoundToInt32(Pod.TankWhole));
                if (Pod.bAsked)
                {
                    Nib.Meter(To,TEXT("RESERVE"),{34,32},40,37.6f,0,248);
                    Nib.Meter(To,FString::Printf(TEXT("%d / %d L"),Holds,Room),{862,32},40,37.6f,1,248);
                    Nib.Meter(To,TEXT("REFILLING"),{30,150},92,86,0,248);
                    Nib.Meter(To,FString::Printf(TEXT("TANK %d / %d L"),Pod.DockLitres,Capacity),{34,286},54,50.76f,0,248);
                }
                else
                {
                    Nib.Meter(To,TEXT("O2 FILTER"),{34,32},48,45,0,248,true);
                    Nib.Meter(To,bGone?FString(TEXT("EMPTY")):bLow?FString::Printf(TEXT("LOW %d%%"),Share):FString::Printf(TEXT("%d%%"),Share),{862,34},46,43,1,248);
                    Nib.Meter(To,TEXT("RESERVE"),{30,150},98,92,0,248);
                    Nib.Meter(To,FString::Printf(TEXT("%d / %d L"),Holds,Room),{34,286},54,50.76f,0,248);
                }
                const int32 Lit=Pod.bAsked ? FMath::Clamp(20*Pod.DockLitres/Capacity,0,20) :
                    FMath::Clamp(FMath::RoundToInt32(20*Pod.Stored/FMath::Max(Pod.StoredWhole,1.f)),0,20);
                for (int32 i=0;i<20;i++)
                {
                    const FVector2D A(34+42*i,378), B(68+42*i,409);
                    const FLinearColor Ink=Pen::Level(i<Lit?248:44);
                    Nib.Solid(A,FVector2D(B.X,A.Y),B,Ink);
                    Nib.Solid(A,B,FVector2D(A.X,B.Y),Ink);
                }
                Nib.Flush(To);
            });
        }
        else
        {
            const int32 Asked=Pod.bFiltering ? 2 : Answered==EPodPart::Filter ? 1 : 0;
            Draw(Filter,Asked,[&](UCanvas* To){ Nib.Plate(To,Seats[Asked]); });
        }
        const int32 Hour=Pod.Failing() ? Pod.Stage() : 4;
        Draw(Clock,Hour==4 ? -2 : Pod.Shown(),[&](UCanvas* To)
        {
            Nib.Plate(To,Hours[Hour]);
            if (Hour<4) Nib.Digits(To,Pod.Clock(),{40,136});
        });
        // Step 05: running, the machine says what it is doing. Idle it shows its delivered ONLINE plate. At work and with a part in its
        // tray it sets its own lines in the plate's lettering and places, until GPT's operating and output plates are delivered.
        const int32 Busy=!Pod.bFabricating ? FMath::Min(Pod.Copper,9)*10+FMath::Min(Pod.Iron,9) : Pod.Job>=0 ? -1000-Pod.Job*100-Pod.Working() : Pod.Tray>=0 ? -10-Pod.Tray : -2;
        Draw(Fabricator,Busy,[&](UCanvas* To)
        {
            if (Pod.bFabricating && (Pod.Job>=0 || Pod.Tray>=0))
            {
                static const TCHAR* Parts[]={TEXT("FILTER MEDIUM"),TEXT("FILTER CASSETTE"),TEXT("WATER RATION")};
                const bool bWorks=Pod.Job>=0;
                Nib.Meter(To,TEXT("FABRICATOR"),{448,62},72,67.68f,.5f);
                Nib.Meter(To,bWorks?TEXT("WORKING"):TEXT("OUTPUT READY"),{448,bWorks?206.:218.},bWorks?88:64,bWorks?82.72f:60.16f,.5f,248,true);
                Nib.Meter(To,bWorks ? FString::Printf(TEXT("%s  %02d S"),Parts[FMath::Clamp(Pod.Job,0,2)],Pod.Working()) : FString(Parts[FMath::Clamp(Pod.Tray,0,2)]),{448,379},42,39.48f,.5f,201);
                return;
            }
            Nib.Plate(To,Works[Pod.bFabricating?1:0]);
            if (Pod.bFabricating) return;
            Nib.Meter(To,FString::Printf(TEXT("%d/2"),FMath::Min(Pod.Copper,9)),{221,384},79,74.26f,.5f);
            Nib.Meter(To,FString::Printf(TEXT("%d/1"),FMath::Min(Pod.Iron,9)),{674,384},79,74.26f,.5f);
        });
        const int32 Fitted=(Pod.Cell[0]?1:0)|(Pod.Cell[1]?2:0);
        Draw(Cells,Fitted,[&](UCanvas* To){ Nib.Plate(To,Sockets[Fitted]); });
        return;
    }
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
