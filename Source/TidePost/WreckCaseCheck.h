#pragma once
#include "CoreMinimal.h"
class ATideObserver;
class UCameraComponent;
class APlayerController;

// Exercises the archived Windows game in an isolated profile using its own input routes.
struct FWreckCaseCheck {
    void Tick(APlayerController* PC,ATideObserver* Diver,UCameraComponent* Eye,const FString& Out);
    int Stage=0,Route=0,Frame=0;
    float Started=-1,StageAt=0,LastShot=0,VoiceBudget=0,DragSpeed=0,CoastSpeed=0;
    double LastNotice=0;
    bool BackAtBreak=false,PointerButtons=false,PalmHint=false;
    bool Planned=false,VisitedMail=false,VisitedChart=false,VisitedHold=false,RefusedEarly=false;
    bool WrongReset=false,Reopen=false,Pinch=false,VoiceHint=false,VoiceInspect=false,VoiceClose=false,Wall=false;
    float CopperDrop=0,CorkRise=0;
    TArray<FVector> Waypoints;
};
