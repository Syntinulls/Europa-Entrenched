#include "Pod.h"

void FReturnPod::Learn(EPodPart Part)
{
    switch (Part)
    {
    case EPodPart::Filter: bKnowsFilter=true; break;
    case EPodPart::Fabricator: bKnowsFabricator=true; break;
    case EPodPart::Locker: bOpenedLocker=true; break;
    default: break;
    }
}

void FReturnPod::Thought(FString& Title,FString& Words) const
{
    // The lines are GPT's, as set on the log page of the third revision (Art/Cabin/Revision3/Displays/Fields.csv: Log, Log-Filter,
    // Log-Repair, Log-Water), after FIRST_HAUL.md (What the player knows). Worked out afresh from what is known, never from the order it was found in.
    // The next useful step wins: the machine explains where to look, so it comes before the filter. Advice about the locker goes once the
    // diver has opened it. Nothing points the way through the cabin (director, revision 3). The ice stays general until a seam can be seen (Step 04).
    // The title is the day of the entry, not the fault: month and day in digits, the year with its first two digits struck out (director, desk task
    // of 18 December). 14 March 2147 stands in until the story's date is set.
    Title=TEXT("03.14.XX47");
    // Step 04 (FIRST_HAUL.md, What the player knows): what is carried comes first once it is enough for the manual repair, then what the ice showed.
    // Step 05 (the same table): with the machine running the cassette is the next thing, and once it exists the housing it fits.
    // The dark band is only mentioned by a diver who has seen it and still needs it.
    // Step 06 (director, 21 December): the housing holds a cassette that is nearly spent. A tank seen to rise with a fresh one fitted is
    // the last thing said of the filter (FIRST_HAUL.md: only after an observed volume increase), and from then on nothing of it is
    // advised. The lines are those of PROTOTYPE_02.md, Step 06, Guidance. The emergency supply is named on the wrist alone.
    if (bCassette && Fits>0)
    {
        Words=bFilled ? TEXT("THE TANK IS FILLING.\nI CAN PLAN A LONGER DIVE.") : TEXT("THE CELLS ARE FAILING.\nI NEED NEW CELLS IN THE BANK\nBEFORE THE POD GOES DARK.");
    }
    else if (bFabricating && (Cassette>0 || Tray==1 || Job==1))
    {
        Words=bCassette ? TEXT("I CAN FIT THIS UNDER\nTHE FILTER DISPLAY.") : TEXT("THE CASSETTE FITS THE HOUSING\nBY THE TANK LINE.");
    }
    else if (bCassette && bSpent && !(bFabricating && (Carbon>=2 || Medium>=1 || Tray==0)))
    {
        Words=TEXT("THE CASSETTE IS SPENT.\nI NEED A REPLACEMENT.");
    }
    else if (bFabricating)
    {
        Words=TEXT("I CAN USE CARBON FOR\nTHE FILTER.");
        if (bBand && Carbon<2 && Medium<1 && Tray!=0) Words+=TEXT(" I SAW A DARK BAND\nIN THE ICE.");
    }
    else if (!bFabricating && Copper>=2 && Iron>=1)
    {
        Words=TEXT("THAT SHOULD BE ENOUGH TO GET\nTHE MACHINE RUNNING.");
    }
    else if (!bFabricating && bSeam)
    {
        Words=TEXT("THE BROKEN SEAM CARRIES MORE\nTHAN ONE KIND OF ROCK.");
    }
    else if (bKnowsFabricator && !bFabricating)
    {
        Words=TEXT("I NEED RAW STOCK. CHECK THE ICE\nOUTSIDE THE POD.");
        if (bScannerStored) Words+=TEXT(" THERE SHOULD BE\nA SCANNER IN THE LOCKER.");
    }
    else if (bKnowsFilter && bCassette)
    {
        Words=TEXT("THE FILTER IS TOPPING UP ITS\nRESERVOIR. I SHOULD MAKE\nA SPARE CASSETTE.");
    }
    else if (bKnowsFilter && !bFiltering)
    {
        Words=TEXT("THE FILTER HOUSING IS EMPTY.\nI COULD MAKE A CASSETTE IF I CAN\nGET THE FABRICATOR RUNNING.");
    }
    else
    {
        Words=TEXT("THE CELLS ARE FAILING.\nI NEED THE FABRICATOR RUNNING\nBEFORE THE POD GOES DARK.");
    }
}
