#pragma once
#include "Blueprint/UserWidget.h"
#include "Components/ActorComponent.h"
#include "TidePanel.generated.h"

class UWidgetComponent;
UCLASS(Blueprintable)
class UTidePanel : public UUserWidget {
    GENERATED_BODY()
public:
    UPROPERTY(EditDefaultsOnly,Category="Panel") FLinearColor Tint=FLinearColor::White;
    UPROPERTY(EditDefaultsOnly,Category="Panel",meta=(ClampMin=".1",ClampMax="1")) float Opacity=1.f;
    void Install(TSharedRef<SWidget> In);
protected:
    TSharedRef<SWidget> RebuildWidget() override;
private:
    TSharedPtr<SWidget> Body;
};
UCLASS(Blueprintable)
class USpatialWindowManager : public UActorComponent {
    GENERATED_BODY()
public:
    UPROPERTY(EditDefaultsOnly,Category="Windows",meta=(ClampMin="1",ClampMax="2")) int32 MaximumOpen=2;
    UPROPERTY(EditDefaultsOnly,Category="Windows") float MovingOpacity=.2f;
    void Mount(UWidgetComponent* Surface,const TCHAR* Name,TSharedRef<SWidget> Body);
    void Open(TArray<int32>& Windows,int32 Index) const;
};