#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/SaveGame.h"
#include "HAL/PlatformProcess.h"
#include "Styling/SlateBrush.h"
#include "WreckInvestigation.generated.h"

class ATideObserver;
class AStaticMeshActor;
class UWidgetComponent;
class USkeletalMeshComponent;
class STextBlock;
class SImage;
class SBox;
class SBorder;

UCLASS()
class UWreckJournal : public USaveGame {
    GENERATED_BODY()
public:
    // 0 follows the shift, 1 family letter, 2 reef insert, 3 old mail, 4 offshore recording.
    UPROPERTY() int32 GuidedRoute=0;
    UPROPERTY() int32 Notes=0;
    UPROPERTY() bool LampClasp=false;
    UPROPERTY() bool LampMargin=false;
    UPROPERTY() TArray<int32> Sequence;
    UPROPERTY() bool Unlocked=false;
    UPROPERTY() bool LetterRead=false;
    UPROPERTY() int32 RelicBacks=0;
    UPROPERTY() bool ShellAnswered=false;
    UPROPERTY() bool VeilPassed=false;
};

enum class EWreckObject : uint8 { Manifest, Ledger, Chart, Anchor, Bell, Beacon, Letter, Tank, Compass, Bottle, Count };
enum class EWreckIntent : uint8 { Inspect, Hint, Close };

UCLASS()
class UWreckInvestigation : public UActorComponent {
    GENERATED_BODY()
public:
    void OpenWorld(ATideObserver* Observer);
    void Update(float Delta);
    void Shutdown();
    bool Inspect();
    bool GripRelic();bool ReleaseRelic();bool TurnRelic(float Yaw,float Pitch);
    void HideCues();
    void MoveFauna(float Delta);
    FString RouteChapter() const;
    FString ReefEntry() const;
    bool HoldingRelic() const { return HeldRelic!=INDEX_NONE; }
    void Hint();
    bool Signed() const {return Journal&&(Journal->Notes&32);}
    FString ShiftLead() const;
    FString SignatureLine() const {return Signed()?TEXT("阿澄 · 已签收"):Journal&&Journal->LetterRead?TEXT("家书已取回，待返航签收"):TEXT("尚无签收印");}
    int SelectedRoute() const {return Journal?Journal->GuidedRoute:0;}
    void CloseCard();
    bool HandGesture(const FVector& Palm,const FVector& Index,const FVector& Thumb,const FVector& FingerDirection,bool PalmUp,float Delta);
    void HandLost();
    void AimHand(const FQuat& Wrist) { HandRotation=Wrist; }
    void Listen(const FString& WaveFile=FString());
    bool CardVisible() const;
    FString ArchiveLine() const;FString StoryLead() const;
private:
    friend class ATideObserver;
    friend struct FTideKeeperCheck;
    friend struct FPostRouteCheck;
    friend struct FWreckCaseCheck;
    UPROPERTY() TObjectPtr<USkeletalMeshComponent> BellLimpet;
    UPROPERTY() TObjectPtr<USkeletalMeshComponent> VeilSkate;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> BellRock;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> BellInk;
    int LitMarks=-1;
    UPROPERTY() TObjectPtr<class UAnimSequence> BellIdle;
    UPROPERTY() TObjectPtr<class UAnimSequence> BellFold;
    FVector ShellPoint=FVector::ZeroVector;
    bool PassedArch=false,ShellHeard=false;
    float LastGuideSample=0;bool GuideInView=false;
    float ShellFoldLeft=0,VeilAge=-1,LookTime=0;
    static constexpr int ShellStop=200,ArchStop=201,OuterStop=202;
    static constexpr int ShellNode=23,ArchNode=25,OuterNode=26;
    int EchoMarks() const;
    int OptionalStop() const;
    FVector ReefPoint(int Stop) const;
    void BuildPostRoute();
    void StepPostRoute(float Delta);
    bool InspectShell(const FVector& Origin,const FVector& Direction,float Range);
    friend struct FGuidePlaytest;
    friend struct FMailroomContactCheck;
    friend class FTidePostModule;
    UPROPERTY() TObjectPtr<ATideObserver> Diver;
    UPROPERTY() TObjectPtr<UWreckJournal> Journal;
    UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Objects;
    UPROPERTY() TObjectPtr<AStaticMeshActor> Lid;
    UPROPERTY() TArray<TObjectPtr<USkeletalMeshComponent>> Pilots;
    UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Samples;
    UPROPERTY() TObjectPtr<UWidgetComponent> Card;
    UPROPERTY() TArray<TObjectPtr<class UTexture2D>> Illustrations;
    TArray<FSlateBrush> Art;
    TSharedPtr<STextBlock> TitleText,BodyText,FooterText;
    TSharedPtr<SImage> Picture;
    TSharedPtr<SBorder> Buttons[2];
    TArray<FVector> SampleHomes;
    FProcHandle Speech;
    bool VoiceChecked=false,Probing=false;
    FString Slot;
    void MakeLedgerClasp();void LightOnLedger(float Dt);float LampDwell=0;int LampDwellMode=0;
    float StreamPoll=0;
    uint8 StreamVisited=0,StreamReleased=0;
    float Time=0,CardUntil=0,PollAt=0,LidOpen=0,SampleAge=-1,PalmTime=0,SchoolTimer=0,SchoolReady=4;
    struct FBreathBubble {FVector Origin;float Born=-100,Diameter=1,Phase=0;};
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> BreathMesh;
    UPROPERTY() TObjectPtr<class UAudioComponent> DiveScore;
    TArray<FBreathBubble> BreathPool;
    float NextBreath=2,MusicGain=.16f;
    int BubbleCursor=0,BreathCount=0;
    void BuildSeascape();
    void StepSeascape(float Delta);
    TArray<FVector> RouteNodes;
    TArray<TArray<int32>> RouteLinks;
    void BuildRoutes();
    FVector RouteStep(const FVector& Eye,int Goal) const;
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Wake;
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Contacts;
    UPROPERTY() TObjectPtr<UWidgetComponent> GripLabel;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> LedgerPaper;
    TSharedPtr<STextBlock> ActionText;
    FVector NextWake=FVector::ZeroVector,FollowingWake=FVector::ZeroVector;
    float PlanAt=0,PaintAt=0,RecallLeft=0;
    int WakeTarget=INDEX_NONE,ContactObject=INDEX_NONE,VisibleDrops=0;
    bool HaveNext=false,HaveFollowing=false;float WakeDepth=15;
    void BuildWayfinding();void StepWayfinding();void PlanWake();void DrawWake();void DrawContact();
    static bool Portable(int Index);
    int ClosestGrip(const FVector& Hand) const;
    FVector ContactPoint(int Index) const;
    int HeldRelic=INDEX_NONE,ReturningRelic=INDEX_NONE;
    enum class EHoldSource { Mouse, Controller, Hand };
    EHoldSource HoldSource=EHoldSource::Mouse;
    FTransform Home,ReturnStart,RelicHomes[10];
    FQuat NeutralGrip=FQuat::Identity,MouseTurn=FQuat::Identity,HandRotation=FQuat::Identity;
    FVector PinchPoint=FVector::ZeroVector;
    float ReturnAge=0,HoldAge=0;
    bool BackSeen=false;
    void BuildRelicDetails();bool BeginHold(int Index,EHoldSource Source);void StepHold(float Dt);
    FTransform ReachableRelicPose(int Index,const FTransform& Start,const FTransform& Wanted) const;
    void SettleRelic();void MarkBack();
    TSharedPtr<STextBlock> HintButtonText;
    int CardObject=INDEX_NONE,Hovered=INDEX_NONE,LastVoice=0,SchoolReplies=0;
    bool HandReady=false,Pinched=false,PalmUsed=false,ShowingHint=false;
    FVector ReaderLocation=FVector::ZeroVector;
    int FindTarget(FVector Origin,FVector Direction,float Range,float Cone) const;
    void AimRay(FVector& Origin,FVector& Direction) const;
    int AimTarget() const;
    int ButtonAt(FVector Origin,FVector Direction,float Range) const;
    bool PanelAction(FVector Origin,FVector Direction,float Range);
    void AnchorCard();
    FVector Point(int Index) const;
    bool Apply(int Index);
    void Show(int Index,const FString& Title,const FString& Body,const FString& Footer,float Seconds,bool Guidance=false);
    void BuildCard();
    void CardTick(float Delta);
    void Persist();
    void Dispatch(EWreckIntent Intent);
    void PollVoice();
    int NextObject() const;
    FString Bearing(int Index) const;
    void BuildSamples();
    void ReleaseSamples();
    void StepSamples(float Delta);
    void StepPilots(float Delta);
};
