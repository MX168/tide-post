#pragma once
#include "CoreMinimal.h"

class ATideObserver;
class USkeletalMeshComponent;
class UWorld;
class UAnimSequence;

enum class EOceanAnimal : uint8 { Whale,Squid,Turtle,Jelly,Octopus,Crab,YoungCrab,Shrimp,Trevally,Dolphin };
struct FOceanMark { FVector Floor,Normal; };
struct FOceanResident {
    USkeletalMeshComponent* Mesh=nullptr;
    EOceanAnimal Kind=EOceanAnimal::Whale;
    int Index=0;
    FVector Previous=FVector::ZeroVector,Position=FVector::ZeroVector,Home=FVector::ZeroVector;
    FVector Forward=FVector::ForwardVector,Normal=FVector::UpVector;
    float Response=0,Phase=0,Playback=1,FloorPoll=0,FloorLimit=0,FloorClearance=30,SurfaceClearance=45;
    bool Placed=false;
    bool HasFloor=false;
    TArray<FOceanMark> Footpath;
};
struct FTideOceanWildlife {
    TArray<FOceanResident> Residents;
    FVector Den=FVector::ZeroVector,DenUp=FVector::UpVector;
    UWorld* HabitatWorld=nullptr;
    float Time=0,ArmReach=0;
    TArray<int> Counts;
    UAnimSequence* ReachClip=nullptr;
    UAnimSequence* DenIdle=nullptr;
    bool PlayingReach=false;
    float ReachEnd=-8;
    int Reaches=0;
    void Build(ATideObserver& Observer);
    void Tick(const FVector& Eye,float Delta);
    const FOceanResident* Find(EOceanAnimal Kind,int Index=0) const;
};
