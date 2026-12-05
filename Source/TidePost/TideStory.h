#pragma once
#include "Engine/DataTable.h"
#include "TideStory.generated.h"
USTRUCT(BlueprintType)
struct FTideStory : public FTableRowBase {
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,BlueprintReadOnly) FString Title;
    UPROPERTY(EditAnywhere,BlueprintReadOnly) FString Record;
    UPROPERTY(EditAnywhere,BlueprintReadOnly) FString Word;
};
