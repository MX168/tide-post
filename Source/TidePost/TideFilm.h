#pragma once
#include "Components/ActorComponent.h"
#include "GameFramework/SaveGame.h"
#include "TideFilm.generated.h"
class UWidgetComponent;
class UTexture2D;
class STideFilm;
UCLASS()
class UTideFilmVisits : public USaveGame { GENERATED_BODY()
public: UPROPERTY() int32 Seen=0;
};
UCLASS()
class UTideFilm : public UActorComponent {
    GENERATED_BODY()
public:
    void Start(int32 Sequence,const FTransform& Eye);
    bool Advance(float Delta);
    void Finish();
    bool Active()const {return Screen.IsValid();}
    int32 Kind=-1;
    float Playhead=0;
    int32 FinishedMask=0;
    bool CanSkip=false;bool InHeadset=false;FSlateBrush FilmBrush;UPROPERTY() TObjectPtr<UTexture2D> FilmSheet;int SheetIndex=-1;TWeakObjectPtr<AActor> PreviousView;
    bool Exporting=false;int32 ExportFrame=0;
    UPROPERTY() TObjectPtr<class UTextureRenderTarget2D> Image;
    UPROPERTY() TObjectPtr<class ULevelSequencePlayer> Player;
    UPROPERTY() TObjectPtr<class ALevelSequenceActor> Director;
    UPROPERTY() TObjectPtr<class ACineCameraActor> Lens;
    UPROPERTY() TObjectPtr<class USceneCaptureComponent2D> Capture;
    UPROPERTY() TObjectPtr<class UPointLightComponent> PrinterLight;
    UPROPERTY() TObjectPtr<UTideFilmVisits> Visits;
    UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> Flight;
    FString PersonalLine;
    FString VisitsSlot;FTransform OldFish,OldLetter;bool LetterWasVisible=false;
    float LastShotTime=-10;
    void Evaluate();
    UPROPERTY() TObjectPtr<UWidgetComponent> Theater;
    UPROPERTY() TObjectPtr<class UAudioComponent> Score;
private:
    TSharedPtr<STideFilm> Screen;
};
