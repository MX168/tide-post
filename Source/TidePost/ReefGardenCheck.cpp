#include "ReefGardenCheck.h"
#include "Observatory.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialParameterCollection.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

void FReefGardenCheck::Tick(APlayerController* pc,ATideObserver* d,const FString& out,bool light){
    if(!d||!d->Log||!d->Daylight||d->Elapsed<.3f)return;
    const double now=FPlatformTime::Seconds();auto* c=d->Eye.Get();
    auto aim=[&](const FVector& eye,const FVector& target,float fov){
        d->SetActorLocation(d->GetActorLocation()+eye-c->GetComponentLocation());
        const FRotator rot=(target-eye).Rotation();pc->SetControlRotation(rot);c->SetWorldRotation(rot);c->SetFieldOfView(fov);
    };
    auto opt=[&](const TCHAR* key,float val){UKismetMaterialLibrary::SetScalarParameterValue(d,d->Daylight,key,val);};
    auto shot=[&](const FString& file){FScreenshotRequest::RequestScreenshot(out/(file+TEXT(".png")),false,false);Last=now;};
    auto fail=[&](const FString& reason){FFileHelper::SaveStringToFile(reason,*(out/TEXT("GardenFailure.txt")));FPlatformMisc::RequestExitWithStatus(false,23);};
    if(!Begin){
        Begin=Last=now;d->ReducedHints=true;d->WristOpen=false;d->OpenPanels.Empty();d->RefreshPanels();c->bLockToHmd=false;d->Log->Lamp=1;d->UpdateLamp(0,true);
        for(int i=0;i<d->GardenResidents.Num();++i){auto& g=d->GardenResidents[i];
            if(g.bCrawls&&(SlugIndex<0||g.Anchor->GetOwner()->ActorHasTag(TEXT("GardenSite3"))))SlugIndex=i;
            if(!g.bCrawls&&g.Contact&&g.Anchor->GetOwner()->ActorHasTag(TEXT("GardenSite3")))ColonyIndex=i;
        }
        for(int i=0;i<d->GardenFish.Num();++i)if(d->GardenFish[i].Lane==6&&d->GardenFish[i].Index==0){FishIndex=i;break;}
        if(SlugIndex<0||FishIndex<0||ColonyIndex<0){fail(FString::Printf(TEXT("shelves/residents %d fish %d lanes %d slug index %d"),d->GardenResidents.Num(),d->GardenFish.Num(),d->FishLanes.Num(),SlugIndex));return;}
        auto& s=d->GardenResidents[SlugIndex];s.Mesh->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
        auto& f=d->GardenFish[FishIndex];f.Mesh->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
        StartFoot=s.Mesh->GetComponentLocation();StartFish=f.Mesh->GetComponentLocation();ElapsedStart=d->Elapsed;
    }
    auto& slug=d->GardenResidents[SlugIndex];auto& subject=d->GardenFish[FishIndex];
    auto* body=slug.Mesh;auto* fish=subject.Mesh;
    if(!slug.Contact||!slug.Idle){fail(TEXT("Nudibranch missing touch or crawl clip"));return;}
    if(FScreenshotRequest::IsScreenshotRequested())return;
    if(light){
        const FVector poses[][2]={{{635,-205,129},{1410,-887,304}},{{286,381,121},{512,1000,113}},{{660,-256,160},{802,-548,1070}},
            {{492,563,49},{409,707,-63}},{{1480,-784,118},{1501,-822,74}}};
        const TCHAR* names[]={TEXT("BlueWreck"),TEXT("ArchGarden"),TEXT("Surface"),TEXT("SandRipples"),TEXT("MailLight")};
        if(Step<20){
            const int scene=Step/4;aim(poses[scene][0],poses[scene][1],scene==2?88:scene==4?70:79);
            const bool on=(Step%4)>=2;opt(TEXT("OpticalClock"),3.8f);opt(TEXT("Enabled"),on?1:0);
            if(now-Last<.48)return;
            if(Step%2)shot(FString(names[scene])+(on?TEXT("_lit"):TEXT("_base")));else Last=now;
            ++Step;return;
        }
        if(Frames<36){
            aim(FVector(290,399,99),FVector(480,1001,119),72);opt(TEXT("Enabled"),1);opt(TEXT("OpticalClock"),3+Frames*.105f);
            if(now-Last<.075)return;
            shot(FString::Printf(TEXT("Water_%03d"),Frames++));return;
        }
        FFileHelper::SaveStringToFile(TEXT("{\"matched_views\":5,\"ripple_frames\":36}"),*(out/TEXT("WaterLight.json")));FPlatformMisc::RequestExitWithStatus(false,0);return;
    }
    const FVector foot=body->GetComponentLocation(),up=body->GetUpVector(),face=body->GetForwardVector(),right=body->GetRightVector();
    const FVector target=foot+up*1.6;
    FHitResult hit;FCollisionQueryParams q(SCENE_QUERY_STAT(GardenQAFoot),true,d);
    if(!slug.Anchor->LineTraceComponent(hit,foot+up*5,foot-up*5,q)){fail(TEXT("Foot lost reef support"));return;}
    MaxGap=FMath::Max(MaxGap,float(FVector::Dist(hit.ImpactPoint,foot)));
    const auto gill=[&](){return float(FVector::Distance(body->GetSocketLocation(TEXT("GillBase")),body->GetSocketLocation(TEXT("GillPlume0"))));};
    auto macro=[&](){aim(target+right*17+face*5+up*7,target,37);};
    if(Step==0){
        macro();if(now-Last<.8)return;RestGill=gill();shot(TEXT("BlueNudibranch"));++Step;return;
    }
    if(Step==1){
        macro();if(now-Last<.22)return;d->PressLight();d->ReleaseLight();
        Clicked=d->GardenContacts>0&&slug.Recovery>0&&d->Log->SawNudibranch;
        Last=now;++Step;return;
    }
    if(Step==2){
        macro();MinGill=FMath::Min(MinGill,gill());
        if(slug.Recovery>0&&now-Last<.38)return;shot(TEXT("NudibranchTouch"));++Step;return;
    }
    if(Step==3){
        macro();if(slug.Recovery>0||now-Last<.6)return;Recovered=body->IsPlaying()&&gill()>MinGill*1.15;
        auto& coral=d->GardenResidents[ColonyIndex];
        // Probe the actual skinned colony's matching triangle receiver via its surface rather than a bounding box.
        FVector center=coral.Anchor->Bounds.Origin;
        for(int i=0;i<26&&!SoftTouch;++i){
            FVector p=center+FVector(0,0,coral.Anchor->Bounds.BoxExtent.Z*(i/13.-.9));
            FVector a=p+FVector(0,110,0),b=p-FVector(0,110,0);FHitResult h;
            if(coral.Anchor->LineTraceComponent(h,a,b,q)){FVector finger=h.ImpactPoint;
                d->LastGardenTouch=-20;d->TryGardenTouch(&finger);SoftTouch=coral.Recovery>0;}
        }
        Last=now;++Step;return;
    }
    if(Step==4||Step==5){
        const FVector p=fish->GetComponentLocation();aim(p+FVector(-75,29,12),p,55);
        if(Step==4){Interest=FMath::Max(Interest,subject.Interest);const float rot=fish->GetSocketTransform(TEXT("Caudal"),RTS_Component).GetRotation().Rotator().Yaw;MinTail=FMath::Min(MinTail,rot);MaxTail=FMath::Max(MaxTail,rot);}
        else Alarm=FMath::Max(Alarm,subject.Alarm);
        if(now-Last<2.5)return;
        shot(Step==4?TEXT("ChromisApproach"):TEXT("SchoolRetreat"));d->Log->Lamp=Step==4?2:1;d->UpdateLamp(0,true);++Step;return;
    }
    if(Step==6){
        aim(FVector(612,-244,116),FVector(780,-342,64),64);
        if(now-Last<.7)return;shot(TEXT("FanAndShoal"));++Step;return;
    }
    if(Step>=7&&Step<12){
        const int which=Step-7;
        const int lanes[]={1,3,5,7,9};
        const TCHAR* names[]={TEXT("Lionfish"),TEXT("Anthias"),TEXT("Glassfish"),TEXT("Chromis"),TEXT("Bannerfish")};
        const int lane=lanes[which];FVector centre=FVector::ZeroVector;int count=0;USkeletalMeshComponent* lead=nullptr;
        for(auto& f:d->GardenFish)if(f.Lane==lane){
            if(!lead)lead=f.Mesh;
            if(f.Index<6){centre+=f.Mesh->GetComponentLocation();++count;}
        }
        if(!lead||!count){fail(TEXT("Missing portrait subject"));return;}
        centre/=count;const FVector forward=lead->GetForwardVector().GetSafeNormal2D(),side=FVector::CrossProduct(FVector::UpVector,forward);
        const float radius=which==0?65:which==4?81:103;
        if(Frames==0&&PortraitEye.IsNearlyZero()){
            FVector chosen=centre+FVector(0,0,radius);
            double best=-1.e9;
            for(int i=0;i<16;++i){
                const double a=2*PI*i/16;const FVector axis(FMath::Cos(a),FMath::Sin(a),0);
                const FVector at=centre+axis*radius+FVector(0,0,which==0?13:22);
                FHitResult h;FCollisionQueryParams sight(SCENE_QUERY_STAT(GardenPortrait),true,d);
                if(d->GetWorld()->LineTraceSingleByChannel(h,centre,at,ECC_GameTraceChannel1,sight))continue;
                bool clear=true;
                for(auto& g:d->GardenResidents){
                    if(!g.bCrawls&&FMath::PointDistToSegment(g.Anchor->Bounds.Origin,centre,at)<g.Anchor->Bounds.SphereRadius
                        &&g.Anchor->LineTraceComponent(h,centre,at,sight)){clear=false;break;}
                }
                if(!clear)continue;
                const double score=1.3*FMath::Abs(side|axis)+.35*axis.Y+.21*axis.X;
                if(score>best){best=score;chosen=at;}
            }
            PortraitEye=chosen;
        }
        aim(PortraitEye,centre,which==0?38:which==4?45:51);
        if(now-Last<(Frames==0?.55:.09))return;
        if(Frames==0){shot(names[which]);++Frames;return;}
        shot(FString::Printf(TEXT("Fish_%03d"),which*20+Frames-1));
        if(++Frames>20){Frames=0;PortraitEye=FVector::ZeroVector;++Step;}return;
    }
    bool bound=true;int crawlers=0;TSet<USkeletalMesh*> species;
    for(auto& f:d->GardenFish){species.Add(f.Mesh->GetSkeletalMeshAsset());bound&=f.Mesh->IsPlaying()&&f.Mesh->GetNumBones()>=8;}
    for(auto& g:d->GardenResidents){crawlers+=g.bCrawls;bound&=g.Mesh->GetSkeletalMeshAsset()!=nullptr&&g.Mesh->GetNumBones()>=8;}
    const float fishTravel=FVector::Dist(StartFish,fish->GetComponentLocation()),footTravel=FVector::Dist(StartFoot,foot);
    const bool ok=species.Num()==7&&bound&&d->GardenFish.Num()==108&&d->FishLanes.Num()==21&&crawlers==5&&
        MaxGap<.35&&footTravel>.4f&&fishTravel>8&&Clicked&&Recovered&&SoftTouch&&Interest>.35f&&Alarm>.45f&&MaxTail-MinTail>1;
    FString report=FString::Printf(TEXT("{\"passed\":%s,\"fish_species_added\":%d,\"fish_added\":%d,\"lanes\":%d,\"colonies\":%d,\"nudibranchs\":%d,\"skinned_and_playing\":%d,\"foot_gap_cm_max\":%.3f,\"foot_travel_cm\":%.2f,\"fish_travel_cm\":%.2f,\"gill_rest_cm\":%.3f,\"gill_withdrawn_cm\":%.3f,\"tail_yaw_range_deg\":%.2f,\"click\":%d,\"recovery\":%d,\"coral_contact\":%d,\"approach\":%.3f,\"retreat\":%.3f}"),
        ok?TEXT("true"):TEXT("false"),species.Num(),d->GardenFish.Num(),d->FishLanes.Num(),d->GardenResidents.Num()-crawlers,crawlers,bound,MaxGap,footTravel,fishTravel,RestGill,MinGill,MaxTail-MinTail,Clicked,Recovered,SoftTouch,Interest,Alarm);
    FFileHelper::SaveStringToFile(report,*(out/TEXT("Garden.json")));FPlatformMisc::RequestExitWithStatus(false,ok?0:23);
}
