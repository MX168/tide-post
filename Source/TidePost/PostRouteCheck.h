#pragma once
#include "CoreMinimal.h"
class APlayerController;
class ATideObserver;
struct FPostRouteCheck {
    int Stage=0,Marks=0,SeenFrames=0;
    float LastShot=-1;
    double Start=0;
    void Tick(APlayerController* PC,ATideObserver* Diver,const FString& Output);
};