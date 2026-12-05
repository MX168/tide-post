#pragma once
#include "CoreMinimal.h"
class APlayerController;
class ATideObserver;
class UCameraComponent;

struct FShelfDiveCheck {
    void Tick(APlayerController* PC,ATideObserver* Diver,UCameraComponent* Camera,const FString& Output);
    int32 Frames=0,Stage=0;
    float Began=-1,LastShot=-1;
    float HighestBed=-1000,LowestBed=1000,Opening=0,Headroom=0;
    float EndY=0,CrabTravel=0,FryTravel=0;
    bool WallStopped=false,FloorStopped=false;
    FVector PreviousCrab=FVector::ZeroVector,PreviousFry=FVector::ZeroVector;
};
