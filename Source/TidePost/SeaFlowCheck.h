#pragma once
#include "CoreMinimal.h"
class APlayerController;
class ATideObserver;
struct FTideFlowCheck{
    double Last=0,StageStart=0,Prev=0;
    int32 Stage=0,Frames=0,SurfaceTriangles=0,Top=-1,Bottom=-1,Reef=-1,TrackedAir=-1;
    float BaseEyeZ=0,Rise=0,Clearance=500,AirBirth=0,AirZ=0,AirRise=0;
    float LowestGoby=100,HighestGoby=0,MinHeight=9999,MaxHeight=0;
    FVector CameraPos=FVector::ZeroVector,LookAt=FVector::ZeroVector;
    void Tick(APlayerController* PC,ATideObserver* Diver,const FString& Directory);
};