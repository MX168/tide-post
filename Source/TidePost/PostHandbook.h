#pragma once
#include "Components/ActorComponent.h"
#include "PostHandbook.generated.h"
class ATideObserver;class UWidgetComponent;class STextBlock;
UCLASS()
class UPostHandbook : public UActorComponent {
    GENERATED_BODY()
public:
    void Initialize(ATideObserver* Player);void Update(float Delta);void Toggle();bool Next();void Shutdown();
    int Page=-1;int Painted=0;
private:
    UPROPERTY() TObjectPtr<ATideObserver> Diver;
    UPROPERTY() TObjectPtr<UWidgetComponent> Surface;
    UPROPERTY() TObjectPtr<class UTexture2D> Paper;
    FSlateBrush PaperBrush;TSharedPtr<SWidget> Sheet,Overlay;
    TSharedPtr<STextBlock> Heading,Lines,Keys;
    float Refresh=0,Life=0,Age=0;FString Last;bool Anchored=false;
};