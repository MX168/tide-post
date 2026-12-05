#pragma once
#include "CoreMinimal.h"

class APlayerController;
class ATideObserver;

struct FTideOuterSeaCheck
{
    int32 Stage=0, Sample=0, Frames=0, Active=0, WorstOverlap=0, Responses=0;
    int32 MS03Contacts=0, JellyMask=0;
    bool Channel=false, TunnelBlocked=false, StationaryBlocked=false, Hidden=false, Visible=false;
    bool PeripheralOnly=false,AwayStayedHidden=false,SolidOccluded=false,NoRepeat=false,EyeSaved=false;
    float PeripheralSeconds=0,PeripheralPeak=0,ObservedPeak=0;
    FString FirstOverlap;
    double Last=0;
    void Tick(APlayerController* PC, ATideObserver* Diver, const FString& Output);
};
