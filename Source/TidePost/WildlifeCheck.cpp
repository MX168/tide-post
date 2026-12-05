#include "WildlifeCheck.h"
#include "Observatory.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSequence.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

void FTideWildlifeCheck::Tick(APlayerController* pc,ATideObserver* d,const FString& out){
    using K=EOceanAnimal;
    if(!d||!d->Log||d->Elapsed<.6f||FScreenshotRequest::IsScreenshotRequested())return;
    auto& reef=d->Wildlife;auto* eye=d->Eye.Get();const double now=FPlatformTime::Seconds();
    auto fail=[&](const TCHAR* msg){FFileHelper::SaveStringToFile(msg,*(out/TEXT("WildlifeFailure.txt")));FPlatformMisc::RequestExitWithStatus(false,29);};
    if(!Stage){
        const TArray<int> expected{1,2,2,14,1,4,8,22,36};
        if(reef.Counts!=expected){fail(TEXT("Incomplete habitat census"));return;}
        Bound=reef.ReachClip&&reef.DenIdle;
        for(const auto& a:reef.Residents)Bound=Bound&&a.Mesh&&a.Mesh->GetSkeletalMeshAsset()&&a.Mesh->GetNumBones()>=(a.Kind==K::Trevally?6:8)&&(a.Mesh->IsPlaying()||(a.Kind==K::Octopus&&reef.PlayingReach));
        if(!Bound){fail(TEXT("Mesh, deformation skeleton or native animation missing"));return;}
        eye->bLockToHmd=false;d->ReducedHints=true;d->WristOpen=false;d->OpenPanels.Reset();d->Log->Lamp=1;
        Stage=1;
    }
    if(Stage==1){
        // Advance the production habitat clock, with the diver held away from both food webs.
        const FVector away(-4000,-4000,300);
        for(int j=0;j<9&&Sampled<1450;++j,++Sampled){
            reef.Tick(away,.075f);float peak[9]={};
            for(const auto& a:reef.Residents){
                const int k=int(a.Kind);peak[k]=FMath::Max(peak[k],a.Response);
                if((a.Kind==K::Crab||a.Kind==K::YoungCrab)&&Sampled%53==0){
                    FHitResult hit;
                    if(!d->GetWorld()->LineTraceSingleByChannel(hit,a.Position+FVector(0,0,8),a.Position-FVector(0,0,8),ECC_GameTraceChannel1,FCollisionQueryParams(SCENE_QUERY_STAT(TideOceanTestFloor),true))){if(FootError<98){
                        FHitResult near;const bool ground=d->GetWorld()->LineTraceSingleByChannel(near,a.Position+FVector(0,0,1200),a.Position-FVector(0,0,1200),ECC_GameTraceChannel1,FCollisionQueryParams(SCENE_QUERY_STAT(TideOceanProbe), true,d));
                        const FString info=FString::Printf(TEXT("Kind %d animal %d sample %d route %s mesh %s support %s actor %s"),k,a.Index,Sampled,*a.Position.ToString(),*a.Mesh->GetComponentLocation().ToString(),ground?*near.ImpactPoint.ToString():TEXT("none"),*GetNameSafe(near.GetActor()));
                        FFileHelper::SaveStringToFile(info,*(out/TEXT("GroundContactDetail.txt")));
                    }
                    FootError=99;continue;}
                    FootError=FMath::Max(FootError,float(FMath::Abs((a.Position-hit.ImpactPoint)|hit.ImpactNormal)));
                }
            }
            for(int k=0;k<9;++k){MaxSignal[k]=FMath::Max(MaxSignal[k],peak[k]);if(MaxSignal[k]>.39f)AfterPeak[k]=FMath::Min(AfterPeak[k],peak[k]);}
        }
        if(Sampled==1450){Stage=2;Frame=0;}
        return;
    }
    auto pose=[&](FVector pos,FVector at,float fov){
        d->SetActorLocation(d->GetActorLocation()+pos-eye->GetComponentLocation());const FRotator facing=(at-pos).Rotation();
        pc->SetControlRotation(facing);eye->SetWorldRotation(facing);eye->SetFieldOfView(fov);
    };
    if(Stage<=9){
        const auto& whale=*reef.Find(K::Whale);const auto& squid=*reef.Find(K::Squid);const auto& turtle=*reef.Find(K::Turtle);
        const auto& crab=*reef.Find(K::Crab);const auto& shrimp=*reef.Find(K::Shrimp,1);
        const FVector den=reef.Den;FVector pos,focus;float fov=64;const TCHAR* prefix=TEXT("");
        switch(Stage){
        case 2:pos=whale.Position+FVector(-1060,345,-90);focus=whale.Position+whale.Forward*75;fov=72;prefix=TEXT("Whale");break;
        case 3:pos=FVector(544,1114,597);focus=FVector(1230,1270,676);fov=69;prefix=TEXT("School");break;
        case 4:pos=squid.Position+FVector(-377,-235,-43);focus=squid.Position;fov=74;prefix=TEXT("Squid");break;
        case 5:pos=turtle.Position+FVector(-148,-84,17);focus=turtle.Position+FVector(9,10,0);fov=62;prefix=TEXT("Turtle");break;
        case 6:pos=FVector(667,1035,325);focus=FVector(837,1148,353);fov=65;prefix=TEXT("Jellies");break;
        case 7:pos=den+FVector(108,186,295);focus=den+FVector(10,0,31);fov=83;prefix=TEXT("Octopus");break;
        case 8:pos=crab.Position+FVector(-39,-29,23);focus=crab.Position+FVector(0,0,5);fov=53;prefix=TEXT("Crabs");break;
        default:pos=shrimp.Position+FVector(-21,-9,8);focus=shrimp.Position;fov=47;prefix=TEXT("Shrimp");break;
        }
        pose(pos,focus,fov);
        if(now-Last<.105)return;
        if(Frame)FScreenshotRequest::RequestScreenshot(out/FString::Printf(TEXT("%s_%03d.png"),prefix,Frame-1),false,false);
        Last=now;if(++Frame>17){Frame=0;++Stage;}return;
    }
    const bool ok=Bound&&FootError<1.8f&&reef.Reaches>1&&MaxSignal[int(K::Squid)]>.32f&&MaxSignal[int(K::Jelly)]>.57f&&MaxSignal[int(K::Crab)]>.33f&&MaxSignal[int(K::YoungCrab)]>.26f&&MaxSignal[int(K::Shrimp)]>.39f&&MaxSignal[int(K::Trevally)]>.56f&&AfterPeak[int(K::Trevally)]<.13f;
    auto signal=[&](K k){return MaxSignal[int(k)];};
    const FString json=FString::Printf(TEXT("{\"passed\":%s,\"species\":9,\"animals\":%d,\"census_whale_squid_turtle_jelly_octopus_crab_juvenile_shrimp_trevally\":[1,2,2,14,1,4,8,22,36],\"skinned_playing\":%s,\"octopus_reaches\":%d,\"max_crab_sole_gap_cm\":%.3f,\"squid_jet\":%.3f,\"jelly_separation\":%.3f,\"adult_crab_retreat\":%.3f,\"juvenile_retreat\":%.3f,\"shrimp_burst\":%.3f,\"shoal_split\":%.3f,\"shoal_reformed\":%.3f,\"accelerated_observation_seconds\":108.75}"),
        ok?TEXT("true"):TEXT("false"),reef.Residents.Num(),Bound?TEXT("true"):TEXT("false"),reef.Reaches,FootError,signal(K::Squid),signal(K::Jelly),signal(K::Crab),signal(K::YoungCrab),signal(K::Shrimp),signal(K::Trevally),AfterPeak[int(K::Trevally)]);
    FFileHelper::SaveStringToFile(json,*(out/TEXT("Wildlife.json")));FPlatformMisc::RequestExitWithStatus(false,ok?0:29);
}