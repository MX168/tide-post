#include "SeaFlowCheck.h"
#include "Algo/Count.h"
#include "Observatory.h"
#include "TideSeaLevel.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "StaticMeshResources.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialParameterCollection.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

void FTideFlowCheck::Tick(APlayerController* pc,ATideObserver* d,const FString& out){
    if(!d||!d->Log||d->Elapsed<.45)return;
    const double now=FPlatformTime::Seconds();const float dt=FMath::Clamp(now-Prev,0.,.055);Prev=now;
    auto* eye=d->Eye.Get();
    auto pose=[&](FVector p,FVector target,float fov){
        d->SetActorLocation(d->GetActorLocation()+p-eye->GetComponentLocation());const FRotator rot=(target-p).Rotation();pc->SetControlRotation(rot);eye->SetWorldRotation(rot);eye->SetFieldOfView(fov);
    };
    auto shot=[&](const FString& n){FScreenshotRequest::RequestScreenshot(out/(n+TEXT(".png")),false,false);Last=now;};
    auto advance=[&](){++Stage;StageStart=now;Last=now;Frames=0;};
    auto fail=[&](const TCHAR* why){FFileHelper::SaveStringToFile(why,*(out/TEXT("FlowFailure.txt")));FPlatformMisc::RequestExitWithStatus(false,26);};
    if(!StageStart){
        StageStart=now;d->Log->Lamp=1;d->Log->Comfort=0;d->Log->Bubbles=120;d->SwimVelocity=FVector::ZeroVector;
        for(TActorIterator<AStaticMeshActor> it(d->GetWorld());it;++it)if(it->ActorHasTag(TEXT("TideLiveSurface"))){
            const UStaticMesh* surface=it->GetStaticMeshComponent()->GetStaticMesh();
            if(surface&&surface->GetRenderData())SurfaceTriangles=surface->GetRenderData()->LODResources[0].GetNumTriangles();
        }
        for(int i=0;i<d->GardenFish.Num();++i){
            const auto& f=d->GardenFish[i];const auto& lane=d->FishLanes[f.Lane];
            if(lane.bNearSurface&&f.Index==0)Top=i;
            if(lane.bPerches&&Bottom<0)Bottom=i;
            if(f.Lane==5&&f.Index==0)Reef=i;
        }
        if(Top<0||Bottom<0||Reef<0||SurfaceTriangles<10000||!d->FlowLight||!d->TailEddies){fail(TEXT("Missing physical surface or fish habitats"));return;}
        eye->bLockToHmd=false;d->ReducedHints=true;d->WristOpen=false;d->OpenPanels.Reset();
        const FVector start(515,1420,305);pose(start,start+FVector(70,-24,90),82);BaseEyeZ=eye->GetComponentLocation().Z;
    }
    auto& goby=d->GardenFish[Bottom];const FVector bottom=goby.Mesh->GetComponentLocation();
    FHitResult g;FCollisionQueryParams ground(SCENE_QUERY_STAT(TideFlowBase),true,d);
    if(d->FishLanes[goby.Lane].Support->LineTraceComponent(g,bottom+FVector(0,0,16),bottom-FVector(0,0,16),ground)){
        const float gap=(bottom-g.ImpactPoint)|g.ImpactNormal;LowestGoby=FMath::Min(gap,LowestGoby);HighestGoby=FMath::Max(gap,HighestGoby);
    }
    const float t=d->GetWorld()->GetTimeSeconds(),level=TideSea::Height(410,1370,t);
    MaxHeight=FMath::Max(level,MaxHeight);MinHeight=FMath::Min(level,MinHeight);
    if(TrackedAir>=0){
        const auto& b=d->TrailAirPool[TrackedAir];
        if(b.Born==AirBirth&&d->Elapsed-b.Born<b.Life){
            AirRise=FMath::Max(AirRise,float(d->TrailAirTransforms[TrackedAir].GetLocation().Z)-AirZ);
        }else TrackedAir=-1;
    }
    if(TrackedAir<0&&d->TrailAirCursor>0){
        const int idx=(d->TrailAirCursor-1)%d->TrailAirPool.Num();const auto& b=d->TrailAirPool[idx];
        if(d->Elapsed-b.Born<b.Life*.5){TrackedAir=idx;AirBirth=b.Born;AirZ=b.Origin.Z;}
    }
    if(FScreenshotRequest::IsScreenshotRequested())return;
    if(Stage==0){
        d->MoveSwimmer(dt,FVector::UpVector,true);
        const FVector p=eye->GetComponentLocation();Rise=FMath::Max(Rise,float(p.Z-BaseEyeZ));
        Clearance=TideSea::Height(p.X,p.Y,t)-p.Z;
        if(Clearance<45&&Rise>1000){d->SwimVelocity=FVector::ZeroVector;advance();}
        else if(now-StageStart>32){fail(TEXT("Ascent did not reach the moving interface via normal swimmer movement"));}return;
    }
    if(Stage>=1&&Stage<=4){
        CameraPos=FVector(518,1455,1390);LookAt=CameraPos+FVector(23,-140,159);
        pose(CameraPos,LookAt,82);
        UKismetMaterialLibrary::SetScalarParameterValue(d,d->Daylight,TEXT("OpticalClock"),Stage==3?4.7f:1.35f);
        UKismetMaterialLibrary::SetScalarParameterValue(d,d->FlowLight,TEXT("Reflection"),Stage==1?0:1);
        if(now-Last<.63)return;
        const TCHAR* names[]={TEXT("ReflectionOff"),TEXT("ReflectionOn"),TEXT("SurfaceLater"),TEXT("MovingCanopy")};
        shot(names[Stage-1]);advance();return;
    }
    if(Stage==5){
        const FVector p(523,1405,1325);
        pose(p,p+FVector(31,-159,169),84);UKismetMaterialLibrary::SetScalarParameterValue(d,d->Daylight,TEXT("OpticalClock"),-1);
        if(now-Last<.106)return;
        shot(FString::Printf(TEXT("Swell_%03d"),Frames++));if(Frames>=30)advance();return;
    }
    if(Stage==6||Stage==7){
        const auto& f=d->GardenFish[Stage==6?Top:Reef];const FVector fish=f.Mesh->GetComponentLocation(),forward=f.Mesh->GetForwardVector();
        const FVector right=FVector::CrossProduct(FVector::UpVector,forward).GetSafeNormal();
        if(Stage==7){
            // Stay beside this midwater animal and keep its trail in frame as the school turns.
            const FVector preferred=fish+right*59-forward*13+FVector(0,0,7);
            FHitResult hit;FCollisionQueryParams ray(SCENE_QUERY_STAT(TideFlowPortrait),true,d);
            const FVector clearView=d->GetWorld()->LineTraceSingleByChannel(hit,fish,preferred,ECC_GameTraceChannel1,ray)
                ? fish-right*60-forward*10+FVector(0,0,15) : preferred;
            CameraPos=!Frames?clearView:FMath::VInterpTo(CameraPos,clearView,dt,4.6f);
        }else if(!Frames){CameraPos=fish+right*121-forward*50+FVector(0,0,-25);}
        pose(CameraPos,fish-forward*(Stage==6?8:6),Stage==6?63:48);
        if(Stage==7&&Frames==12){d->Log->Lamp=2;d->UpdateLamp(0,true);}
        if(now-Last<.11)return;
        shot(FString::Printf(TEXT("%s_%03d"),Stage==6?TEXT("Scad"):TEXT("Eddy"),Frames++));
        if(Frames>=32){d->Log->Lamp=1;d->UpdateLamp(0,true);advance();}return;
    }
    if(Stage==8){
        if(!Frames)CameraPos=bottom+goby.Mesh->GetRightVector()*27+FVector(0,0,9);
        pose(CameraPos,bottom+FVector(0,0,1.55),46);
        if(now-Last<.14)return;
        if(Frames%9==0)shot(FString::Printf(TEXT("Goby_%02d"),Frames));else Last=now;
        if(++Frames>=36)advance();return;
    }
    const int surfFish=Algo::CountIf(d->GardenFish,[&](const auto& f){return d->FishLanes[f.Lane].bNearSurface;});
    const int perched=Algo::CountIf(d->GardenFish,[&](const auto& f){return d->FishLanes[f.Lane].bPerches;});
    const bool pools=d->TailEddies->GetInstanceCount()==64&&d->TrailAir->GetInstanceCount()==64&&d->SurfaceRings->GetInstanceCount()==30;
    int sourceCounts[6]={},sourcePackets[6]={};
    for(const auto& fish:d->WakeEmitters){
        const int kind=static_cast<int>(fish.Source);++sourceCounts[kind];sourcePackets[kind]+=fish.Packets;
    }
    const bool originalSchools=sourceCounts[1]==12&&sourceCounts[2]==15&&sourceCounts[3]>0&&sourceCounts[4]==1;
    const bool ok=originalSchools&&sourceCounts[5]==36&&sourceCounts[0]==108&&pools&&surfFish==12&&perched==5&&MaxHeight-MinHeight>14&&Clearance>10&&Clearance<50&&Rise>1000&&d->EddyCursor>10&&d->TrailAirCursor>5&&d->RippleCursor>4&&AirRise>4&&LowestGoby<.55&&HighestGoby>2;
    FString result=FString::Printf(TEXT("{\"passed\":%s,\"surface_triangles\":%d,\"fixed_xy_wave_range_cm\":%.2f,\"normal_swimmer_ascent_cm\":%.1f,\"head_clearance_cm\":%.1f,\"upper_scad\":%d,\"perching_gobies\":%d,\"goby_sole_min_cm\":%.2f,\"goby_dart_max_cm\":%.2f,\"tail_packets\":%d,\"entrained_microbubbles\":%d,\"surface_ripples\":%d,\"tracked_bubble_rise_cm\":%.2f,\"bounded_instance_pools\":%d}"),ok?TEXT("true"):TEXT("false"),SurfaceTriangles,MaxHeight-MinHeight,Rise,Clearance,surfFish,perched,LowestGoby,HighestGoby,d->EddyCursor,d->TrailAirCursor,d->RippleCursor,AirRise,pools);
    result.RemoveFromEnd(TEXT("}"));
    result+=FString::Printf(TEXT(",\"wake_sources_garden_school_nursery_wreck_courier\":[%d,%d,%d,%d,%d],\"tail_packets_by_source\":[%d,%d,%d,%d,%d]}"),
        sourceCounts[0],sourceCounts[1],sourceCounts[2],sourceCounts[3],sourceCounts[4],sourcePackets[0],sourcePackets[1],sourcePackets[2],sourcePackets[3],sourcePackets[4]);
    result.RemoveFromEnd(TEXT("}"));result+=FString::Printf(TEXT(",\"offshore_wake_sources\":%d}"),sourceCounts[5]);
    FFileHelper::SaveStringToFile(result,*(out/TEXT("Flow.json")));FPlatformMisc::RequestExitWithStatus(false,ok?0:26);
}
