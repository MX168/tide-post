#pragma once
#include "CoreMinimal.h"

class ATideObserver;
class USkeletalMeshComponent;
class UWidgetComponent;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class STextBlock;
enum class ESoundingRoll : uint8 { Critical,Extreme,Hard,Regular,Failure,Fumble };
enum class ETideEyePhase : uint8 { Waiting, Peripheral, Observed, Spent };
struct FTideEyeGlimpse {
    ETideEyePhase Phase=ETideEyePhase::Waiting;
    float Age=0,PeripheralTime=0,FocusTime=0;
    float Advance(float Delta,bool InView,bool InFocus,bool AlreadySpent);
};
struct FTideSoundingMystery {
    UWidgetComponent* Glass=nullptr;
    TSharedPtr<STextBlock> Heading,Reading;
    TArray<USkeletalMeshComponent*> Migrants;
    USkeletalMeshComponent* AbyssalShape=nullptr;
    UStaticMeshComponent* RecordSeal=nullptr;
    UStaticMeshComponent* FarEye=nullptr;
    UMaterialInstanceDynamic* FarEyeSkin=nullptr;
    float EyeVisibility=0;
    FTideEyeGlimpse EyeGlimpse;
    void UpdateFarEye(ATideObserver& D,float Delta);
    UStaticMeshComponent* Dice[2]={};
    float DiceUntil=0;
    FVector Receiver=FVector(154,106,106),Hollow=FVector(1855,1830,176),Island=FVector(3350,1780,1910);
    bool Awaiting=false,AtLookout=false,InExposure=false;
    float Clock=0,RollAge=-1,MessageUntil=0,PulseAt=-22,PanelPoll=0,LookTime=0,Cycle=0;
    int Passes=0,LastPeriod=-1;
    FString Header,Body;
    void Build(ATideObserver& D);
    void Invite(ATideObserver& D);
    void Tick(ATideObserver& D,float Delta);
    bool Inspect(ATideObserver& D);
    void Chart(ATideObserver& D);
    FString Journal(ATideObserver& D)const;
    static ESoundingRoll Grade(int Value,int Skill);
    static const TCHAR* GradeName(ESoundingRoll Result);
    void Show(const FString& Title,const FString& Text,float Seconds);
private:
    void Stamp(ATideObserver& D,int Bit,int Fear,const TCHAR* Text);
    void Store(ATideObserver& D)const;
};