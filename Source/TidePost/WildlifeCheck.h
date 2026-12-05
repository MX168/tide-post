#pragma once
#include "CoreMinimal.h"
class APlayerController;
class ATideObserver;
struct FTideWildlifeCheck {
    int Stage=0,Frame=0,Sampled=0;
    double Last=0;
    float MaxSignal[9]={},AfterPeak[9]={1,1,1,1,1,1,1,1,1},FootError=0;
    bool Bound=false;
    void Tick(APlayerController* Player,ATideObserver* Observer,const FString& Output);
};