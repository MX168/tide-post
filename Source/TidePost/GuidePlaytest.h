#pragma once
#include "CoreMinimal.h"
class ATideObserver;class APlayerController;class UStaticMeshComponent;
struct FGuidePlaytest {
    int Stage=0,Turns=0,Visited=0,Handled=0,Backs=0,InkShot=0;
    double Since=-1,Started=-1;float Distance=0;FVector LastEye=FVector::ZeroVector;
    bool TurnCue=false,Hidden=false,EntryShot=false,GripMoved=false,HandPick=false;
    void Tick(APlayerController* Pc,ATideObserver* Diver,const FString& Folder,bool Papers);
    void Paper(APlayerController* Pc,ATideObserver* Diver,const FString& Folder,double Now);
};
