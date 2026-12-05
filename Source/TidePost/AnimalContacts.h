#pragma once
#include "CoreMinimal.h"

class AActor;
class UBoxComponent;
class UPrimitiveComponent;
class USkeletalMeshComponent;

struct FTideAnimalBody
{
    USkeletalMeshComponent* Mesh = nullptr;
    UBoxComponent* Shape = nullptr;
    UPrimitiveComponent* Support = nullptr;
    FName Species;
    FVector Raw = FVector::ZeroVector;
    FVector Offset = FVector::ZeroVector;
    FBox LastBox{ForceInit};
    FBox Box{ForceInit};
    int32 Order = 0;
    bool Grounded = false;
    bool Active = false;
    bool WasActive = false;
};

struct FTideAnimalContacts
{
    TArray<FTideAnimalBody> Bodies;
    TArray<int32> Placed;
    int32 LastCorrections = 0;
    void Build(AActor& Owner);
    void BeginRoutes();
    void Resolve(float Delta);
};