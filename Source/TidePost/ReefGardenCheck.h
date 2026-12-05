#pragma once
#include "CoreMinimal.h"
class ATideObserver;
class APlayerController;
struct FReefGardenCheck{
    int Step=0,Frames=0,FishIndex=-1,SlugIndex=-1,ColonyIndex=-1;
    float RestGill=0,MinGill=10,Interest=0,Alarm=0,MaxGap=0,MinTail=999,MaxTail=-999,ElapsedStart=0;
    double Last=0,Begin=0;
    bool Clicked=false,Recovered=false,SoftTouch=false;
    FVector PortraitEye=FVector::ZeroVector;
    FVector StartFish=FVector::ZeroVector,StartFoot=FVector::ZeroVector;
    void Tick(APlayerController* PC,ATideObserver* Diver,const FString& Folder,bool Light);
};