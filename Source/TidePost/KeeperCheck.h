#pragma once
#include "CoreMinimal.h"
class ATideObserver;
struct FTideKeeperCheck {
    static void Run(ATideObserver* Diver,const FString& Directory);
};
