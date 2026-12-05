#pragma once
#include "CoreMinimal.h"
class ATideObserver;class APlayerController;
struct FTideSoundingCheck {
 int Step=0,Frame=0,Die=0,Pass0=0;
 double Start=0,Last=0;float WaterClear=0,Time0=0;
 bool Rules=false,Stored=false,Receiver=false,Chart=false,Island=false,Rested=false,RealIsland=false,Beat=false,PassMoved=false;
 FVector ChartPoint=FVector::ZeroVector,FirstFish=FVector::ZeroVector;
 void Tick(APlayerController* PC,ATideObserver* D,const FString& Output);
};