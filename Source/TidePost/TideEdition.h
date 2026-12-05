#pragma once
#include "TideStory.h"
#include "TideEdition.generated.h"
USTRUCT(BlueprintType)
struct FTideDialogue : public FTableRowBase { GENERATED_BODY()
    UPROPERTY(EditAnywhere,BlueprintReadOnly) FName CaptionKey;
};
USTRUCT(BlueprintType)
struct FTideNight : public FTableRowBase { GENERATED_BODY()
    UPROPERTY(EditAnywhere,BlueprintReadOnly) FText Title;
    UPROPERTY(EditAnywhere,BlueprintReadOnly) int32 FirstRecord=0;
    UPROPERTY(EditAnywhere,BlueprintReadOnly) int32 RecordCount=0;
    UPROPERTY(EditAnywhere,BlueprintReadOnly) float ObservationSeconds=210;
    UPROPERTY(EditAnywhere,BlueprintReadOnly) float PrintSeconds=210;
    UPROPERTY(EditAnywhere,BlueprintReadOnly) bool Storm=false;
};
USTRUCT(BlueprintType)
struct FTideInk : public FTableRowBase { GENERATED_BODY()
    UPROPERTY(EditAnywhere,BlueprintReadOnly) float ClearWaterLoss=1.f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly) float StormLoss=2.f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly) float LeadingPageFactor=1.5f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly) float ShortGripLoss=5.f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly) float HeldGripLoss=30.f;
};
USTRUCT(BlueprintType)
struct FTideWord : public FTableRowBase { GENERATED_BODY()
    UPROPERTY(EditAnywhere,BlueprintReadOnly) FText Word;
};