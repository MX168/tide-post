#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/SaveGame.h"
#include "OceanWildlife.h"
#include "AnimalContacts.h"
#include "SoundingMystery.h"
#include "Observatory.generated.h"

class UWreckInvestigation;
class UTideFilm;
class UPostHandbook;
class USpatialWindowManager;
class UCameraComponent;
class UInstancedStaticMeshComponent;
class UHierarchicalInstancedStaticMeshComponent;
struct FTideDrifter {
    FVector Origin;
    float Phase, Duration, Travel, Width, Bearing;
};
struct FTideReefTrack {
    TArray<FVector> Points,Normals;
};
class USkeletalMeshComponent;
class UStaticMeshComponent;
class UAnimSequence;
class UMaterialParameterCollection;
struct FTideFishLane {
    TArray<FVector> Points;
    TArray<float> Distance;
    UStaticMeshComponent* Support=nullptr;
    bool bNearSurface=false,bPerches=false;
    int32 Members=0;
    float Length=0,Speed=0;
    FVector Shelter=FVector::ZeroVector;
};
struct FTideGardenFish {
    USkeletalMeshComponent* Mesh=nullptr;
    int32 Lane=0,Index=0;
    float Phase=0,NextSample=0,Alarm=0,Interest=0;
    FVector Goal=FVector::ZeroVector;
};
enum class ETideWakeSource : uint8 { Garden, School, Nursery, Wreck, Courier, Offshore, Dolphin };
struct FTideFishWake {
    USkeletalMeshComponent* Mesh=nullptr;
    ETideWakeSource Source=ETideWakeSource::Garden;
    int32 Group=0,Member=0,GardenIndex=INDEX_NONE,Packets=0;
    bool bNearSurface=false;
    float BodyLength=12,CruiseSpeed=18,TrailDistance=0,LastWake=-10,LastBubble=-10,LastRing=-10;
    FVector Previous=FVector::ZeroVector;
};
struct FTideFlowPacket {
    FQuat Facing=FQuat::Identity;
    FVector Origin=FVector::ZeroVector,Velocity=FVector::ZeroVector;
    float Born=-1000,Life=1,Size=1,Energy=0,Phase=0;
};
struct FTideBenthicResident {
    USkeletalMeshComponent* Mesh=nullptr;
    UStaticMeshComponent* Anchor=nullptr;
    UAnimSequence* Idle=nullptr;
    UAnimSequence* Contact=nullptr;
    FTideReefTrack Track;
    float Phase=0,Recovery=0;
    bool bCrawls=false;
};
class UWidgetComponent;
class USpotLightComponent;
class UInputMappingContext;
class UMaterialInstanceDynamic;
class STextBlock;
UCLASS()
class UTideLedger : public USaveGame {
    GENERATED_BODY()
public:
    UPROPERTY() bool OpeningSeen=false;
    UPROPERTY() bool TutorialPending=false;
    UPROPERTY() int32 TutorialSteps=0;
    UPROPERTY() bool OffshoreSealed=false;
    UPROPERTY() TArray<int32> EchoedRecords;
    UPROPERTY() int32 FifthRevisited=-1;
    UPROPERTY() int32 ReceiptVersion=0;
    UPROPERTY() int32 ListenDie=0;
    UPROPERTY() int32 SoundingClues=0;
    UPROPERTY() bool OuterEyeSpent=false;
    UPROPERTY() float TideFear=8.f;
    UPROPERTY() bool EndingSeen=false;
    UPROPERTY() int32 Night=1;
    UPROPERTY() int32 Phase=0;
    UPROPERTY() int32 Lamp=1;
    UPROPERTY() int32 XP=0;
    UPROPERTY() int32 Station=0;
    UPROPERTY() int32 Comfort=0;
    UPROPERTY() float Bubbles=120;
    UPROPERTY() int32 ReviewVersion=0;
    UPROPERTY() int32 ReplyId=-1;
    UPROPERTY() int32 Stamps=0;
    UPROPERTY() TArray<int32> Shallows;
    UPROPERTY() int32 CrabNight=0;
    UPROPERTY() bool SawNudibranch=false;
    UPROPERTY() bool RayHints=true;
    UPROPERTY() bool HasSwimPosition=false;
    UPROPERTY() FVector SwimPosition=FVector::ZeroVector;
    UPROPERTY() int32 Glow=0;
    UPROPERTY() int32 Streak=0;
    UPROPERTY() int32 Best=0;
    UPROPERTY() int32 Words=0;
    UPROPERTY() int32 TextSize=1;
    UPROPERTY() int32 FadedNight=0;
    UPROPERTY() int32 EchoId=-1;
    UPROPERTY() int32 Seed=107;
    UPROPERTY() bool bDimmed=false;
    UPROPERTY() bool Storm=false;
    UPROPERTY() bool EchoUsed=false;
    UPROPERTY() bool Poem=false;
    UPROPERTY() bool EndingA=false;
    UPROPERTY() float Age=0;
    UPROPERTY() float Soft=0;
    UPROPERTY() TArray<int32> Active;
    UPROPERTY() TArray<float> Health;
    UPROPERTY() TArray<float> Rates;
    UPROPERTY() TArray<int32> Heard;
    UPROPERTY() TArray<int32> Full;
    UPROPERTY() TArray<int32> Frozen;
    UPROPERTY() TArray<int32> OnceHeard;
    UPROPERTY() TArray<int32> OnceFull;
    UPROPERTY() TArray<int32> Lost;
    UPROPERTY() TArray<int32> WordIds;
};
UCLASS()
class ATideMode : public AGameModeBase {
    GENERATED_BODY()
public: ATideMode();
};
UCLASS()
class ATideObserver : public APawn {
    GENERATED_BODY()
public:
    ATideObserver();
    friend class UPostHandbook;
    friend class UTideFilm;friend class FTidePostModule;
    UPROPERTY() TObjectPtr<UPostHandbook> Handbook;
    void OpenHandbook();float LastWristTap=-10,CruiseSpeed=104,BoostSpeed=195;
    UPROPERTY() TObjectPtr<UTideFilm> Film;
    UPROPERTY() TObjectPtr<USpatialWindowManager> Windows;
    UPROPERTY() TObjectPtr<class UDataTable> DialogueData;
    UPROPERTY() TObjectPtr<class UDataTable> NightData;
    UPROPERTY() TObjectPtr<class UDataTable> WordData;
    float ObserveLength=210,PrintLength=210,ReceiveGrace=0,ReceiveAge=0;
    int32 ReceiveId=-1,PracticeBits=0,AcceptCount=0;
    bool ReadyAtPress=false,LowAirNoted=false,Journey=false;
    FString Cue(FName Key) const;
    void LoadNightSettings();
    int32 ReceiveTarget(float Angle=10.f)const;
    void HoldReceive(float Dt);void PracticeAccept();
    bool PracticeReady() const;
    void SkipPractice();
    bool InspectGray();
    bool TideBell(bool ByHand=false);
    float NextTideAge() const;
    bool PrinterAction(bool ByHand=false);
    void UpdateFeed(float Delta,bool Delivering);
    void UpdateEcho(float Delta);
    int EchoTarget() const;
    int HomecomingPage() const;
    FString HalfLine(int Id) const;
    FString RecordLine(int Id) const;
    FString ReceiptRows() const;
    FString ReceiptGrade() const;
    FString KeepsakeLine() const;
    float FeedGrace=0,PrinterConfirmUntil=-1,SkipConfirmUntil=-1,EchoLook=0,EchoBellAt=-1;
    float CourierSide=0;
    bool FeedingPalm=false;
    friend struct FTideKeeperCheck;
    void UpdateLamp(float Dt,bool Snap=false);bool SafeReadingLight()const;float BeamAt(FVector Point)const;bool InkInLight(FVector Point)const;
    float InkClear=1,InkStorm=2,InkLeading=1.5f,InkShortGrip=5,InkHeldGrip=30;
    int LampSetting=0;float LampTransition=0,LampRangePoll=0,NearBeamGain=1;
    void SkipFilm();void JourneyTick(float Dt);
    int JourneyStage=0;float JourneyAge=0;bool JourneyAccepted=false;
    void BeginPlay() override;
    void Tick(float Delta) override;
    void SetupPlayerInputComponent(UInputComponent* Input) override;
    void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    UPROPERTY() TObjectPtr<UCameraComponent> Eye;
    UPROPERTY() TObjectPtr<USceneComponent> Seat;
    UPROPERTY() TObjectPtr<USpotLightComponent> Beam;
    UPROPERTY() TObjectPtr<UTideLedger> Log;
    UPROPERTY() TObjectPtr<UInputMappingContext> Mapping;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Pages;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Motes;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Dust;
    UPROPERTY() TArray<TObjectPtr<USkeletalMeshComponent>> Animals;
    UPROPERTY() TArray<TObjectPtr<USkeletalMeshComponent>> Shoal;
    FVector SwimVelocity=FVector::ZeroVector, BlinkGoal=FVector::ZeroVector;
    FVector PreviousHands[2]={FVector::ZeroVector,FVector::ZeroVector};
    float StickForward=0,StickRight=0,Stroke=0,BlinkTime=0;
    float Dart=0;
    bool FastSwim=false,BlinkArmed=true,HandsReady=false,Refilling=false,WasRefilling=false;
    UPROPERTY() TArray<TObjectPtr<USkeletalMeshComponent>> BackgroundLife;
    UPROPERTY() TObjectPtr<USkeletalMeshComponent> Cuttlefish;
    UPROPERTY() TObjectPtr<USkeletalMeshComponent> Turtle;
    TArray<FTransform> BackgroundHomes;
    float CrabLead=0,GuideTime=0,CephalopodYaw=-90,TurtleYaw=-90;
    bool GuideIntroduced=false;
    UPROPERTY() TArray<TObjectPtr<USkeletalMeshComponent>> ShoreCrabs;
    UPROPERTY() TArray<TObjectPtr<USkeletalMeshComponent>> ReefFry;
    TArray<FTideReefTrack> BenthicTracks;
    friend struct FShelfDiveCheck;
    friend struct FPostRouteCheck;
    friend struct FWreckCaseCheck;
    friend struct FGuidePlaytest;
    friend struct FMailroomContactCheck;
    friend class UWreckInvestigation;
    UPROPERTY() TObjectPtr<UWreckInvestigation> Investigation;
    bool CaseClick=false,VoiceWristHeld=false,VoiceWristFired=false,HadTrackedHead=false,TrackingPaused=false;
    float VoicePressAge=0,GeometryFade=0;
    FVector LastClearHeadLocal=FVector::ZeroVector;
    bool HaveClearHead=false,HeadObstructed=false;
    bool HeadTouchesScenery(const FVector& From,const FVector& To) const;
    void CaseHint();void CaseClose();void ListenForCase();
    void PressWrist();void ReleaseWrist();void TrackingComfort(float Delta);
    friend struct FReefGardenCheck;
    friend struct FTideFlowCheck;
    friend struct FTideOceanWildlife;
    friend struct FTideWildlifeCheck;
    FTideOceanWildlife Wildlife;
    FTideAnimalContacts AnimalContacts;
    friend struct FTideOuterSeaCheck;
    friend struct FTideSoundingMystery;
    friend struct FTideSoundingCheck;
    FTideSoundingMystery Sounding;
    void ReadSoundingChart(){Sounding.Chart(*this);}
    UPROPERTY() TObjectPtr<UMaterialParameterCollection> FlowLight;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> TailEddies;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> TrailAir;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> SurfaceRings;
    TArray<FTideFishWake> WakeEmitters;
    TArray<FTideFlowPacket> EddyPool,TrailAirPool,RipplePool;
    TArray<FTransform> EddyTransforms,TrailAirTransforms,RippleTransforms;
    int32 EddyCursor=0,TrailAirCursor=0,RippleCursor=0;
    float FlowLightPoll=0;
    void MakeFlow();
    void UpdateFlow(float Dt);
    void EmitFishFlow(FTideFishWake& Fish,const FVector& From,const FVector& To,float Dt);
    UPROPERTY() TObjectPtr<UMaterialParameterCollection> Daylight;
    UPROPERTY() TArray<TObjectPtr<UAnimSequence>> GardenClips;
    TArray<FTideFishLane> FishLanes;
    TArray<FTideGardenFish> GardenFish;
    TArray<FTideBenthicResident> GardenResidents;
    float LastGardenTouch=-20,LastGardenHaptic=-20;
    bool GardenFingerDown=false;
    int32 GardenContacts=0;
    void BuildGarden();void UpdateGarden(float Dt);bool TryGardenTouch(const FVector* Finger=nullptr);
    void BuildBenthicLife(); void BenthicLife(float Time);
    FVector SwimTarget(const FVector& Here,FVector Target) const;
    FVector AnimalTarget(const FVector& From,const FVector& Wanted,float Radius) const;
    void PopulateReef(); void ReefVisitors(float Dt);
    FVector PlanktonCenter() const;
    void Swim(float Dt); void MoveSwimmer(float Dt,FVector Direction,bool Sprint);
    void CycleComfort(); void School(float Dt);
    USkeletalMeshComponent* Creature(const FString& Species);
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Frames;
    UPROPERTY() TArray<TObjectPtr<UWidgetComponent>> Screens;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> PageDyes;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> WorldDyes;
    UPROPERTY() TObjectPtr<USkeletalMeshComponent> Postman;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Letter;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Lever;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Seal;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Shell;
    UPROPERTY() TMap<FString,TObjectPtr<USoundBase>> Sounds;
    TArray<TSharedPtr<STextBlock>> Labels;
    TArray<FString> Stories,Titles,Tokens;
    TArray<FVector> PanelHomes;
    FString Message,Slot,TestPath;
    int32 Focus=INDEX_NONE,Held=INDEX_NONE,PanelTarget=INDEX_NONE,HeldPanel=INDEX_NONE,TextPage=0;
    float Look=0,Feed=0,Elapsed=0,ToastUntil=0,PanelTime=0,SaveTime=0,ClockRate=1;
    float LastPalmZ=0,GripAge=0,TurnGate=0,WarningTime=0,DustAge=3;
    bool ControllerTracked=false,bReefChecked=false;
    float PinchSpan=0,InitialPanelScale=1;
    FVector ControllerPos;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> TowerDye;
    FVector GripOrigin,LastPalm,DustOrigin,HandPos;
    bool Gripping=false,TriggerDown=false,GestureLatch=false,TurnHeld=false,WasTested=false,TestBad=false,TestDone=false,HandValid=false,HandPinch=false;
    bool TestMode() const {return !TestPath.IsEmpty();}
    UStaticMeshComponent* Model(FString Name,FVector Point,bool Attached=false);
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Imprints;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Ribbon;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> LampGlass;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> GlassDye;
    UPROPERTY() TObjectPtr<UStaticMesh> PrintedPage;
    UPROPERTY() TObjectPtr<UStaticMesh> BlankPage;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Rings;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> RingInk;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> PracticePage;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Impression;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> ImpressionInk;
    UPROPERTY() TObjectPtr<UWidgetComponent> Caption;
    UPROPERTY() TObjectPtr<class USoundAttenuation> NearSound;
    UPROPERTY() TObjectPtr<class USoundAttenuation> FarSound;
    TSharedPtr<STextBlock> CaptionText;
    TArray<int32> OpenPanels;
    FVector MemoryPosition, GlideStart;
    float Training=0, GripWarning=0, LightPressAge=0, MemoryAge=5, PrintAge=0, GlideAge=4, SnailLook=0;
    float PanelAngles[3]={0,0,0}; float CaptionRefresh=0, SafetyFlash=0;
    int32 PrintCount=0,MemoryId=-1,LastPrint=-1,PendingGrip=-1;
    bool WristOpen=false,ReducedHints=false,AcceptFired=false,FullCharge=false,RayShown=false,TriedCurrent=false,SnailRead=false,LastMoving=false;
    FString Printing;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Air;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Flakes;
    UPROPERTY() TArray<TObjectPtr<UHierarchicalInstancedStaticMeshComponent>> SeabedDressing;
    TArray<FTideDrifter> AirSeeds,FlakeSeeds;
    TArray<FTransform> AirTransforms,FlakeTransforms;
    void MakeDrift(); void Drift(float Time); void BuildSeabed();
    void MakeReview(); void ReviewTick(float Dt); void TutorialEnd();
    void MakeCaption(); void ReviewPanels(float Dt); void ToggleWrist(); void TogglePanel(int32 Index); void ToggleHints();
    void PanelOne(){TogglePanel(0);} void PanelTwo(){TogglePanel(1);} void PanelThree(){TogglePanel(2);}
    void PrintMemory(int32 Id,const FString& Text); void ReturnLetter(); float Retention(bool IncludeCurrent=false) const;
    void TickGrip(float Dt); void SettleGrip(float Amount); void MarkShallows(); void RestoreShallows();
    void SoundAt(const TCHAR* Name,const FVector& Where,bool Far=false,float Volume=1);
    void MakeScene(); void MakePanels(); void RefreshPanels(); void PaintWorld();
    void StartNight(); void SetPhase(int32 Phase); void FinishNight(); void Save();
    void RestoreScene(); void PositionObjects(float Dt); void Study(float Dt); void ScanHand(float Dt);
    void Touch(bool Palm); void Release(); void Act(); void Station(); void StormLoss(int32 Id);
    void Dial(); void PressLight(); void ReleaseLight(); void Grip(); void GripUp(); void Donate(); void Access(); void PageSize(); void PageIndex(); void ToggleSoft();
    void Snap(float X); void MouseX(float X); void MouseY(float Y);
    void ReadStory(int32 Id); void Tell(FString Line,float Seconds=5); void Sound(const TCHAR* Name);
    bool Aimed(const FVector& P,float Degrees) const;
    bool WillLand(int32 Index) const;
    float Rate() const; int32 Level() const;
    bool WriteCard(); void RunCheck();
    FVector Local(float X,float Y,float Z) const;
};

