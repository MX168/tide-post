#pragma once
#include "CoreMinimal.h"
class ATideObserver;
class AStaticMeshActor;
struct FMailroomContactCheck {
    void Tick(ATideObserver* Diver,const FString& Output);
    int Stage=0,OpenCells=0,Backs=0,ShelfHits=0,ReefBodies=0,ReefSamples=0,Packets=0;
    double Since=0,DeskGap=0,Slide=0,Rotation=0,FreeRotation=0,BodyTravel=0,BallRest=0,BallSpeed=0;
    bool HeadStops=false,HeadReturns=false;
    TWeakObjectPtr<AStaticMeshActor> Ball;
};
