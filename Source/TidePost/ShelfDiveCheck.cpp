#include "ShelfDiveCheck.h"
#include "Observatory.h"
#include "Components/SkeletalMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

void FShelfDiveCheck::Tick(APlayerController* pc,ATideObserver* diver,UCameraComponent* camera,const FString& out){
    if(!diver || diver->ShoreCrabs.Num()!=6 || diver->ReefFry.Num()!=15){
        FPlatformMisc::RequestExitWithStatus(false,7);return;
    }
    auto* world=diver->GetWorld();
    const float now=world->GetTimeSeconds();
    if(now<2.f)return;
    auto trace=[&](FVector a,FVector b,FVector& result){
        FHitResult hit;
        FCollisionQueryParams q(SCENE_QUERY_STAT(TideDiveCheck),true,diver);
        if(!world->LineTraceSingleByChannel(hit,a,b,ECC_GameTraceChannel1,q))return false;
        result=hit.ImpactPoint;return true;
    };
    auto* crab=diver->ShoreCrabs[0].Get();
    auto* fry=diver->ReefFry[0].Get();
    if(Began<0){
        Began=now;LastShot=now;camera->bLockToHmd=false;camera->SetFieldOfView(78);
        diver->SetActorLocation(FVector(520,475,-77));camera->SetWorldRotation(FRotator(1.6f,90,0));
        PreviousCrab=crab->GetComponentLocation();PreviousFry=fry->GetComponentLocation();
        for(int x=130;x<=930;x+=100)for(int y=580;y<=1530;y+=100){
            if(y>840&&y<1180)continue;
            FVector p;if(trace(FVector(x,y,400),FVector(x,y,-230),p)){
                HighestBed=FMath::Max(HighestBed,float(p.Z));LowestBed=FMath::Min(LowestBed,float(p.Z));
            }
        }
        const FVector center(520,995,43);
        FVector left,right,base,top;
        if(trace(center,center-FVector(380,0,0),left)&&trace(center,center+FVector(380,0,0),right))Opening=right.X-left.X;
        if(trace(center,center-FVector(0,0,290),base)&&trace(center,center+FVector(0,0,380),top))Headroom=top.Z-base.Z;
        return;
    }
    if(Stage==0){
        CrabTravel+=FVector::Distance(PreviousCrab,crab->GetComponentLocation());
        FryTravel+=FVector::Distance(PreviousFry,fry->GetComponentLocation());
        PreviousCrab=crab->GetComponentLocation();PreviousFry=fry->GetComponentLocation();
        if(now-Began>.4f){
            auto* sub=ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(pc->GetLocalPlayer());
            if(sub){
                auto* forward=LoadObject<UInputAction>(nullptr,TEXT("/Game/TidePost/Input/IA_SwimForward.IA_SwimForward"));
                auto* sprint=LoadObject<UInputAction>(nullptr,TEXT("/Game/TidePost/Input/IA_Sprint.IA_Sprint"));
                sub->InjectInputForAction(forward,FInputActionValue(1.f),{},{});
                sub->InjectInputForAction(sprint,FInputActionValue(true),{},{});
            }
        }
        const FVector here=diver->GetActorLocation();
        if(FMath::Abs(here.Y-995)<14){
            const FVector wall=diver->SwimTarget(here,here+FVector(290,0,0));
            const FVector ground=diver->SwimTarget(here,here-FVector(0,0,230));
            WallStopped|=(wall.X-here.X)<235;
            FVector bed;
            if(trace(camera->GetComponentLocation(),camera->GetComponentLocation()-FVector(0,0,300),bed))
                FloorStopped|=(ground.Z+camera->GetComponentLocation().Z-here.Z)>bed.Z+15;
        }
        if(FScreenshotRequest::IsScreenshotRequested()||now-LastShot+.0001f<1.f/24)return;
        if(Frames<192){
            FScreenshotRequest::RequestScreenshot(out/FString::Printf(TEXT("Dive_%03d.png"),Frames++),false,false);
            LastShot=now;return;
        }
        EndY=here.Y;
        ++Stage;LastShot=now;return;
    }
    if(Stage<=2){
        FVector target=crab->GetComponentLocation()+FVector(0,0,2.2);
        const FVector clawCenter=(crab->GetSocketLocation(TEXT("Claw1"))+crab->GetSocketLocation(TEXT("Claw-1")))*.5f;
        const FVector front=(clawCenter-crab->GetSocketLocation(TEXT("Shell"))).GetSafeNormal2D();
        FVector eye=target+front*21+FVector::CrossProduct(FVector::UpVector,front)*12+FVector(0,0,11);
        if(Stage==2){eye=FVector(315,338,114);target=FVector(551,1050,81);}
        camera->SetWorldLocation(eye);camera->SetWorldRotation((target-eye).Rotation());camera->SetFieldOfView(Stage==1?46:78);
        if(now-LastShot<.7f||FScreenshotRequest::IsScreenshotRequested())return;
        FScreenshotRequest::RequestScreenshot(out/(Stage==1?TEXT("ShoreCrab.png"):TEXT("ArchGarden.png")),false,false);
        LastShot=now;++Stage;return;
    }
    if(FScreenshotRequest::IsScreenshotRequested()||now-LastShot<.3f)return;
    bool playing=true;
    for(const auto& c:diver->ShoreCrabs)playing&=c->IsPlaying()&&c->GetNumBones()>=21;
    for(const auto& c:diver->ReefFry)playing&=c->IsPlaying()&&c->GetNumBones()>=5;
    const bool passed=EndY>1280 && WallStopped && FloorStopped && Opening>210 && Headroom>200 &&
        HighestBed-LowestBed>120 && playing && CrabTravel>6 && FryTravel>15;
    const FString report=FString::Printf(TEXT("{\"passed\":%s,\"arch_inside_width_cm_at_z43\":%.1f,\"seabed_to_soffit_cm\":%.1f,\"sampled_bed_relief_cm\":%.1f,\"swim_start_y_cm\":475,\"swim_end_y_cm\":%.1f,\"wall_stopped_swimmer\":%s,\"floor_stopped_swimmer\":%s,\"crabs\":6,\"juvenile_fish\":15,\"all_skeletons_playing\":%s,\"crab_travel_cm\":%.1f,\"fry_travel_cm\":%.1f,\"frames\":%d}"),
        passed?TEXT("true"):TEXT("false"),Opening,Headroom,HighestBed-LowestBed,EndY,WallStopped?TEXT("true"):TEXT("false"),FloorStopped?TEXT("true"):TEXT("false"),playing?TEXT("true"):TEXT("false"),CrabTravel,FryTravel,Frames);
    FFileHelper::SaveStringToFile(report,*(out/TEXT("ShelfDive.json")));
    FPlatformMisc::RequestExitWithStatus(false,passed?0:7);
}
