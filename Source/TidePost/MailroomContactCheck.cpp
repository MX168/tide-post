#include "MailroomContactCheck.h"
#include "Observatory.h"
#include "WreckInvestigation.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

void FMailroomContactCheck::Tick(ATideObserver* d,const FString& out){
    if(!d||!d->Log||!d->Investigation||!d->Investigation->Journal)return;
    auto* world=d->GetWorld();auto* eye=d->Eye.Get();const double time=world->GetTimeSeconds();
    if(time<2.0||FScreenshotRequest::IsScreenshotRequested())return;
    AStaticMeshActor* rack=nullptr;AStaticMeshActor* desk=nullptr;
    for(TActorIterator<AStaticMeshActor> it(world);it;++it){
        if(it->ActorHasTag(TEXT("NQMailCase")))rack=*it;
        if(it->ActorHasTag(TEXT("NQMailDeskContact")))desk=*it;
    }
    if(!rack||!desk){
        FFileHelper::SaveStringToFile(TEXT("Missing cooked mail sorter or desk"),*(out/TEXT("ContactFailure.txt")));FPlatformMisc::RequestExitWithStatus(false,20);return;
    }
    const FTransform t=rack->GetActorTransform();
    auto p=[&](double x,double y,double z){return t.TransformPosition(FVector(x,y,z));};
    auto camera=[&](FVector position,FVector target,float fov){
        eye->bLockToHmd=false;d->SetActorLocation(d->GetActorLocation()+position-eye->GetComponentLocation());
        eye->SetWorldRotation((target-position).Rotation());eye->SetFieldOfView(fov);
    };
    FCollisionQueryParams query(SCENE_QUERY_STAT(TideMailCheck),true,d);
    auto hitPart=[&](FVector from,FVector to,float radius,AActor* part){
        FHitResult hit;
        return world->SweepSingleByChannel(hit,from,to,FQuat::Identity,ECC_GameTraceChannel1,FCollisionShape::MakeSphere(radius),query)&&hit.GetActor()==part;
    };
    if(Stage==0){
        camera(p(-26,-83,91),p(-9,0,30),76);d->Log->Lamp=1;d->UpdateLamp(0,true);
        d->ReducedHints=true;Since=time;Stage++;return;
    }
    if(time-Since<1.6)return;
    Since=time;
    if(Stage==1){FScreenshotRequest::RequestScreenshot(out/TEXT("Mailroom.png"),false,false);Stage++;return;}
    if(Stage==2){camera(p(0,-42,61),p(-4,-1,46),57);Stage++;return;}
    if(Stage==3){FScreenshotRequest::RequestScreenshot(out/TEXT("MailDetail.png"),false,false);Stage++;return;}
    if(Stage==4){camera(p(-24,-33,62),p(-26.65,-2,44),55);Stage++;return;}
    if(Stage==5){FScreenshotRequest::RequestScreenshot(out/TEXT("TwineDetail.png"),false,false);Stage++;return;}
    if(Stage==6){
        FBox table(ForceInit);const FBox b=desk->GetStaticMeshComponent()->GetStaticMesh()->GetBoundingBox();
        for(int i=0;i<8;i++){const FVector q((i&1)?b.Max.X:b.Min.X,(i&2)?b.Max.Y:b.Min.Y,(i&4)?b.Max.Z:b.Min.Z);
            table+=t.InverseTransformPosition(desk->GetActorTransform().TransformPosition(q));}
        DeskGap=table.Min.Y-rack->GetStaticMeshComponent()->GetStaticMesh()->GetBoundingBox().Max.Y;
        for(double x:{-26.65,0.,26.65})for(double z:{12.,31.,50.}){
            if(!hitPart(p(x,-20,z),p(x,5,z),1.1f,rack)){
                FHitResult ob;
                if(!world->SweepSingleByChannel(ob,p(x,-20,z),p(x,5,z),FQuat::Identity,ECC_GameTraceChannel1,FCollisionShape::MakeSphere(1.1f),query))++OpenCells;
            }
            Backs+=hitPart(p(x,5,z),p(x,24,z),1.1f,rack);
        }
        for(double z:{3.15,22.1,41.15,60.8})ShelfHits+=hitPart(p(21,-9,z+3),p(21,-9,z-3),.5f,rack);
        HeadStops=d->HeadTouchesScenery(p(26.65,-7,31),p(26.65,24,31));HeadReturns=!d->HeadTouchesScenery(p(26.65,-8,31),p(26.65,-12,31));
        camera(p(0,-54,30),p(0,0,30),64);
        const FVector at=d->GetActorLocation();
        BodyTravel=FVector::Distance(at,d->SwimTarget(at,at+t.TransformVectorNoScale(FVector(0,116,0))));
        auto* inv=d->Investigation.Get();int letter=static_cast<int>(EWreckObject::Letter);
        FTransform from(t.GetRotation(),p(26.65,-43,31)),to(t.GetRotation(),p(26.65,32,31));
        const FTransform clamped=inv->ReachableRelicPose(letter,from,to);
        Slide=t.InverseTransformPosition(clamped.GetLocation()).Y;
        const FQuat turn=t.GetRotation()*FQuat(FVector::UpVector,PI/2);
        FTransform rotated(turn,clamped.GetLocation());Rotation=FMath::RadiansToDegrees(clamped.GetRotation().AngularDistance(inv->ReachableRelicPose(letter,clamped,rotated).GetRotation()));
        from.SetLocation(p(26,-54,36));rotated.SetLocation(from.GetLocation());
        FreeRotation=FMath::RadiansToDegrees(from.GetRotation().AngularDistance(inv->ReachableRelicPose(letter,from,rotated).GetRotation()));
        for(TActorIterator<AStaticMeshActor> it(world);it;++it){
            if(it->ActorHasTag(TEXT("NQMailPacket")))++Packets;
            if(!it->ActorHasTag(TEXT("NQReefContact")))continue;
            auto* c=it->GetStaticMeshComponent();
            if(c->GetCollisionEnabled()!=ECollisionEnabled::QueryAndPhysics||c->GetCollisionResponseToChannel(ECC_GameTraceChannel1)!=ECR_Block)continue;
            ++ReefBodies;const FBoxSphereBounds bounds=c->Bounds;
            for(double off:{0.,.26,-.26,.48,-.48}){
                const FVector center=bounds.Origin+FVector(bounds.BoxExtent.X*off,bounds.BoxExtent.Y*off*.7,0.);
                FHitResult h;const FVector dz(0,0,bounds.BoxExtent.Z+6);
                if(c->LineTraceComponent(h,center+dz,center-dz,query)){++ReefSamples;break;}
            }
        }
        auto* a=world->SpawnActor<AStaticMeshActor>(p(-26,-3,36),FRotator::ZeroRotator);a->SetMobility(EComponentMobility::Movable);
        auto* c=a->GetStaticMeshComponent();c->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere")));a->SetActorScale3D(FVector(.034));
        c->SetCollisionProfileName(TEXT("PhysicsActor"));c->BodyInstance.bUseCCD=true;c->SetSimulatePhysics(true);c->SetEnableGravity(true);
        Ball=a;Stage++;return;
    }
    if(Stage==7){
        if(Ball.IsValid()){
            BallRest=t.InverseTransformPosition(Ball->GetActorLocation()).Z;
            BallSpeed=Ball->GetStaticMeshComponent()->GetPhysicsLinearVelocity().Size();Ball->Destroy();
        }
        const bool pass=DeskGap>4&&Packets==7&&OpenCells==9&&Backs==9&&ShelfHits==4&&HeadStops&&HeadReturns&&BodyTravel>8&&BodyTravel<65&&Slide>-12&&Slide<1&&Rotation<80&&FreeRotation>88&&ReefBodies==135&&ReefSamples>=127&&FMath::Abs(BallRest-24.625)<.7&&BallSpeed<2.0;
        const FString report=FString::Printf(TEXT("{\"passed\":%s,\"desk_clearance_cm\":%.3f,\"packets\":%d,\"open_cells\":%d,\"closed_backs\":%d,\"shelves_swept\":%d,\"body_travel_of_116_cm\":%.2f,\"head_crossing_blocked\":%d,\"head_retreat_clear\":%d,\"held_letter_stopped_at_local_y_cm\":%.3f,\"wall_turn_degrees\":%.1f,\"free_turn_degrees\":%.1f,\"reef_physics_bodies\":%d,\"reef_surface_hits\":%d,\"dropped_ball_rest_z_cm\":%.3f,\"dropped_ball_speed_cm_s\":%.3f}"),pass?TEXT("true"):TEXT("false"),DeskGap,Packets,OpenCells,Backs,ShelfHits,BodyTravel,HeadStops,HeadReturns,Slide,Rotation,FreeRotation,ReefBodies,ReefSamples,BallRest,BallSpeed);
        FFileHelper::SaveStringToFile(report,*(out/TEXT("Contacts.json")));Stage++;FPlatformMisc::RequestExitWithStatus(false,pass?0:21);
    }
}
