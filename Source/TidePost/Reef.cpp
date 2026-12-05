#include "Observatory.h"
#include "TideFilm.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "HeadMountedDisplayTypes.h"
#include "InputCoreTypes.h"

USkeletalMeshComponent* ATideObserver::Creature(const FString& name){
    const FString folder=TEXT("/Game/TidePost/Life/")+name+TEXT("/");
    auto* body=NewObject<USkeletalMeshComponent>(this);
    body->SetupAttachment(RootComponent);
    body->SetAbsolute(true,true,false);
    body->SetRenderCustomDepth(name!=TEXT("EchoBell") && name!=TEXT("MoonJelly"));body->SetCustomDepthStencilValue(27);
    body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    body->SetCastShadow(!name.StartsWith(TEXT("Shoal")));
    auto* mesh=LoadObject<USkeletalMesh>(nullptr,*(folder+TEXT("SK_")+name));
    auto* clip=LoadObject<UAnimSequence>(nullptr,*(folder+TEXT("AN_")+name));
    body->SetSkeletalMesh(mesh);body->RegisterComponent();AddInstanceComponent(body);
    if(clip)body->PlayAnimation(clip,true);
    ensureMsgf(mesh&&clip,TEXT("Missing reef animal %s"),*name);
    return body;
}
FVector ATideObserver::PlanktonCenter()const{
    return FVector(354,119,166);
}
void ATideObserver::School(float dt){
    const FVector eye=Eye->GetComponentLocation();
    const FVector refuge=PlanktonCenter();
    const float t=Elapsed;
    // A loose shoal crosses the reef. Small fish break formation in the light cone
    // and gradually gather around the same feeding ground when the light drops.
    bool lit=false;
    for(const auto& fish:Shoal){
        const FVector p=fish->GetComponentLocation();
        if(Log->Lamp>=2 && FVector::DistSquared(p,eye)<650.f*650.f && Aimed(p,18)){lit=true;break;}
    }
    Dart=FMath::FInterpTo(Dart,lit?1.f:0.f,dt,lit?3.2f:.60f);
    const FVector podCentres[]={
        refuge+FVector(-18,-24,18),refuge+FVector(268,-232,72),refuge+FVector(-246,276,108),
        refuge+FVector(522,520,160),refuge+FVector(-520,760,48),refuge+FVector(1040,-720,280)
    };
    for(int i=0;i<Shoal.Num();++i){
        const int pod=i/4,member=i%4,row=(member+1)/2;
        const float phase=t*(.16f+.018f*pod)+pod*(2*PI/6.f);
        const float seed=i*2.39996f;
        const float radiusX=58.f+9.f*(pod%3),radiusY=76.f+11.f*(pod%2);
        const FVector center=podCentres[pod]+FVector(radiusX*FMath::Cos(phase),radiusY*FMath::Sin(phase),12*FMath::Sin(phase*1.7f+pod));
        const FVector forward=FVector(-radiusX*FMath::Sin(phase),radiusY*FMath::Cos(phase),8*FMath::Cos(phase*1.7f+pod)).GetSafeNormal();
        const FVector side=FVector::CrossProduct(FVector::UpVector,forward).GetSafeNormal();
        const double flank=member==0?0:(member%2?1:-1);
        FVector goal=center-forward*(row*57)+side*(flank*42)+FVector(0,0,5*FMath::Sin(seed+t*.67f));
        const FVector away=(goal-eye).GetSafeNormal();
        goal+=Dart*(away*(90+member*8)+FVector(0,38*FMath::Cos(seed),16*FMath::Sin(seed)));
        auto* fish=Shoal[i].Get();
        const FVector start=fish->GetComponentLocation();
        if(dt<=0 || start.IsNearlyZero()){
            fish->SetWorldLocation(goal);
            fish->SetWorldRotation(forward.Rotation());
        }else{
            const FVector next=FMath::VInterpTo(start,goal,dt,lit?3.8f:1.8f);
            if(!next.Equals(start,.015f))fish->SetWorldRotation(FMath::RInterpTo(fish->GetComponentRotation(),(next-start).Rotation(),dt,4.f));
            fish->SetWorldLocation(next);
        }
        fish->SetPlayRate(.83f+(i%4)*.095f+Dart*.85f);
    }
}

void ATideObserver::CycleComfort(){if(Film->Active())return;
    if(!Log)return;
    Log->Comfort=(Log->Comfort+1)%3;
    SwimVelocity=FVector::ZeroVector;BlinkTime=Stroke=0;
    if(Log->Comfort==2)SetActorLocation(FVector(0,Log->Station==1?-158:Log->Station==2?158:0,0));
    Tell(Log->Comfort==2?TEXT("坐姿观测 · Tab 或右 B 换席"):
         Log->Comfort==1?TEXT("瞬移 · 朝目标推一次方向，松开后可再次移动"):TEXT("轻推游动 · 靠近闪动的浮游群补充气泡"));
    Save();
}
void ATideObserver::Swim(float dt){
    auto* pc=Cast<APlayerController>(GetController());if(!pc)return;
    const float forward=pc->IsInputKeyDown(EKeys::W)-pc->IsInputKeyDown(EKeys::S)+StickForward;
    const float right=pc->IsInputKeyDown(EKeys::D)-pc->IsInputKeyDown(EKeys::A)+StickRight;
    const float rise=pc->IsInputKeyDown(EKeys::SpaceBar)-pc->IsInputKeyDown(EKeys::LeftControl);
    FVector heading=Eye->GetForwardVector()*forward+
        FRotator(0,Eye->GetComponentRotation().Yaw,0).RotateVector(FVector::RightVector)*right+FVector::UpVector*rise;
    Stroke=FMath::Max(0.f,Stroke-dt*1.7f);
    bool hands=false;
    if(HandValid&&!Gripping&&HeldPanel<0&&!HandPinch){
        FXRHandTrackingState left;
        UHeadMountedDisplayFunctionLibrary::GetHandTrackingState(this,EXRSpaceType::UnrealWorldSpace,EControllerHand::Left,left);
        if(left.bValid&&left.TrackingStatus==ETrackingStatus::Tracked&&left.HandKeyLocations.IsValidIndex(int(EHandKeypoint::Palm))){
            hands=true;
            const FVector palm[2]={left.HandKeyLocations[int(EHandKeypoint::Palm)]-Eye->GetComponentLocation(),HandPos-Eye->GetComponentLocation()};
            if(HandsReady&&dt>.001f&&dt<.12f){
                const FVector dir=Eye->GetForwardVector();
                const float push=FMath::Min(FVector::DotProduct(PreviousHands[0]-palm[0],dir),
                                            FVector::DotProduct(PreviousHands[1]-palm[1],dir))/dt;
                if(push>26 && push<420)Stroke=FMath::Max(Stroke,FMath::Min(1.f,push/95.f));
            }
            PreviousHands[0]=palm[0];PreviousHands[1]=palm[1];
        }
    }
    HandsReady=hands;
    if(Stroke>.12f)heading+=Eye->GetForwardVector()*Stroke;
    if(pc->IsInputKeyDown(EKeys::LeftAlt))heading=heading.GetClampedToMaxSize(.40f);
    MoveSwimmer(dt,heading,FastSwim||pc->IsInputKeyDown(EKeys::LeftShift));
}
void ATideObserver::MoveSwimmer(float dt,FVector direction,bool sprint){
    if(dt<=0)return;
    const FVector here=GetActorLocation();
    const bool moving=direction.SizeSquared()>.035 && Log->Comfort!=2;
    Refilling=FVector::DistSquared(Eye->GetComponentLocation(),PlanktonCenter())<80.f*80.f ||
        (Animals[1]->IsVisible() && FVector::DistSquared(Eye->GetComponentLocation(),Animals[1]->GetComponentLocation())<44.f*44.f);
    if(Refilling&&!WasRefilling && Log->Bubbles<118){Tell(TEXT("微光浮游围了过来，气泡正在恢复。"),3);Sound(TEXT("Bell"));}
    WasRefilling=Refilling;
    const bool exhausted=Log->Bubbles<=.01f;
    const bool fast=moving&&sprint&&!exhausted;
    float rate=Refilling?8.f:moving&&Log->Comfort==0?(fast?-8.f:-1.f):4.f;
    Log->Bubbles=FMath::Clamp(Log->Bubbles+rate*dt,0.f,120.f);
    if(Log->Comfort==2)return;
    const FVector unit=direction.GetClampedToMaxSize(1.f);
    if(Log->Comfort==1){
        if(BlinkTime>0){
            BlinkTime-=dt;
            if(BlinkTime<=0){
                SetActorLocation(SwimTarget(here,BlinkGoal));
                if(auto* pc=Cast<APlayerController>(GetController());pc&&pc->PlayerCameraManager)
                    pc->PlayerCameraManager->StartCameraFade(1,0,.18f,FLinearColor::Black);
            }
        }else if(moving&&BlinkArmed){
            BlinkArmed=false;BlinkGoal=SwimTarget(here,here+unit*(exhausted?43:fast?210:145));BlinkTime=.12f;
            if(auto* pc=Cast<APlayerController>(GetController());pc&&pc->PlayerCameraManager)
                pc->PlayerCameraManager->StartCameraFade(0,1,BlinkTime,FLinearColor::Black,false,true);
            Log->Bubbles=FMath::Max(0.f,Log->Bubbles-(fast?9.f:1.f));
        }
        if(!moving)BlinkArmed=true;
        return;
    }
    const FVector current=Log->Night==3&&Log->Phase==0&&Log->Age>=190?FVector(3,9*FMath::Sin(Elapsed*.22f),1.5f*FMath::Cos(Elapsed*.4f)):FVector::ZeroVector;
    const FVector desired=(moving?unit*(exhausted?24.f:fast?BoostSpeed:CruiseSpeed):FVector::ZeroVector)+current;
    GlideAge=moving?0.f:GlideAge+dt;
    // Exact linear drag within each short step keeps acceleration, coast and contacts stable at different frame rates.
    // The diver's neutral buoyancy cancels gravity. Released ballast has its own displaced mass in Chaos.
    float remaining=FMath::Min(dt,.25f);
    while(remaining>SMALL_NUMBER){
        const float step=FMath::Min(remaining,1.f/60.f);remaining-=step;
        const float drag=moving?3.4f:3.1f;
        const FVector before=SwimVelocity;
        SwimVelocity=desired+(before-desired)*FMath::Exp(-drag*step);
        if(!moving&&GlideAge>=1.8f&&current.IsNearlyZero())SwimVelocity=FVector::ZeroVector;
        const FVector at=GetActorLocation();
        const FVector delta=(before+SwimVelocity)*(.5f*step);
        const FVector next=SwimTarget(at,at+delta);
        const FVector blocked=at+delta-next;
        if(blocked.SizeSquared()>.015 && FVector::DotProduct(SwimVelocity,blocked)>0)
            SwimVelocity=FVector::VectorPlaneProject(SwimVelocity,blocked.GetSafeNormal());
        SetActorLocation(next);
    }
}

void ATideObserver::PopulateReef(){
    for(TActorIterator<AStaticMeshActor> it(GetWorld());it;++it){
        auto* old=it->GetStaticMeshComponent();
        if(!old||!old->GetStaticMesh())continue;
        const FName mesh=old->GetStaticMesh()->GetFName();
        const bool star=mesh==TEXT("SM_Starfish");
        if(!star && mesh!=TEXT("SM_Fish01") && mesh!=TEXT("SM_Fish02"))continue;
        auto* living=Creature(star?TEXT("Starfish"):mesh==TEXT("SM_Fish01")?TEXT("Shoal01"):TEXT("Shoal02"));
        if(!living->GetSkeletalMeshAsset())continue;
        const FTransform home=old->GetComponentTransform();
        living->SetWorldTransform(home);
        living->SetPosition(.19f*(BackgroundLife.Num()%6),false);
        old->SetVisibility(false);
        BackgroundHomes.Add(home);BackgroundLife.Add(living);
    }
    Cuttlefish=Creature(TEXT("Cuttlefish"));Turtle=Creature(TEXT("SeaTurtle"));
    auto noseYaw=[](USkeletalMeshComponent* body,FName head,FName trunk){
        const FVector direction=body->GetSocketTransform(head,RTS_Component).GetLocation()-
            body->GetSocketTransform(trunk,RTS_Component).GetLocation();
        return direction.SizeSquared2D()>1?float(direction.Rotation().Yaw):-90.f;
    };
    CephalopodYaw=noseYaw(Cuttlefish,TEXT("Head"),TEXT("Body"));
    TurtleYaw=noseYaw(Turtle,TEXT("Head"),TEXT("Body"));
}
FVector ATideObserver::AnimalTarget(const FVector& from,const FVector& wanted,float radius)const{
    FCollisionQueryParams q(SCENE_QUERY_STAT(TideFaunaContact),true,this);
    const auto body=FCollisionShape::MakeSphere(radius);FHitResult hit;
    if(from.IsNearlyZero()||!GetWorld()->SweepSingleByChannel(hit,from,wanted,FQuat::Identity,ECC_GameTraceChannel1,body,q))return wanted;
    const FVector safe=hit.bStartPenetrating?from+hit.Normal*(hit.PenetrationDepth+.3f):hit.Location+hit.Normal*.3f;
    if(GetWorld()->OverlapBlockingTestByChannel(safe,FQuat::Identity,ECC_GameTraceChannel1,body,q))return from;
    const FVector tangent=FVector::VectorPlaneProject(wanted-safe,hit.Normal);
    FHitResult corner;
    return GetWorld()->SweepSingleByChannel(corner,safe,safe+tangent,FQuat::Identity,ECC_GameTraceChannel1,body,q)?safe:safe+tangent;
}
void ATideObserver::ReefVisitors(float dt){
    const float t=Elapsed;
    for(int i=0;i<BackgroundLife.Num();++i){
        auto* body=BackgroundLife[i].Get();
        const FTransform& home=BackgroundHomes[i];
        if(body->GetBoneIndex(TEXT("RayTip0"))!=INDEX_NONE)continue;
        const float a=t*(.19f+.008f*(i%5))+i*1.71f;
        const FVector offset(52*FMath::Sin(a),31*FMath::Cos(a),9*FMath::Sin(2*a));
        const FVector tangent(52*FMath::Cos(a),-31*FMath::Sin(a),18*FMath::Cos(2*a));
        body->SetWorldLocation(home.GetLocation()+home.GetRotation().RotateVector(offset));
        body->SetWorldRotation(home.GetRotation()*tangent.Rotation().Quaternion());
    }
    const FVector eye=Eye->GetComponentLocation();
    FVector cove(265,-108,155);
    const bool startled=Log->Lamp>=2 && FVector::DistSquared(eye,Cuttlefish->GetComponentLocation())<350.f*350.f && Aimed(Cuttlefish->GetComponentLocation(),20);
    if(!startled && Log->Lamp==1 && FVector::DistSquared(eye,Cuttlefish->GetComponentLocation())<156.f*156.f && Aimed(Cuttlefish->GetComponentLocation(),20)){
        GuideTime=9;
        if(!GuideIntroduced){Tell(TEXT("乌贼舒展开腕足。跟着它，前方有能补气泡的浮游群。"),5);GuideIntroduced=true;}
    }else GuideTime=FMath::Max(0.f,GuideTime-dt);
    if(startled)cove+=FVector(100,-75,34);
    else if(GuideTime>0)cove=PlanktonCenter()+FVector(12,-9,-5);
    const FVector cuttleGoal=cove+FVector(25*FMath::Sin(t*.35f),31*FMath::Cos(t*.29f),7*FMath::Sin(t*.58f));
    // Keep foreflipper strokes unhurried as the turtle crosses the upper water lane.
    const float a=t*.108f+.64f;
    const FVector turtleGoal(570+125*FMath::Cos(a),88+209*FMath::Sin(a),275+24*FMath::Cos(a*2));
    auto glide=[this,dt](USkeletalMeshComponent* actor,FVector goal,float speed,float noseYaw){
        const FVector old=actor->GetComponentLocation();
        const FVector next=dt<=0?goal:AnimalTarget(old,FMath::VInterpTo(old,goal,dt,speed),actor==Turtle?18.f:10.f);
        actor->SetWorldLocation(next);
        if(dt>0 && !next.Equals(old,.008f)){
            FRotator rot=(next-old).Rotation();
            rot.Yaw-=noseYaw;rot.Pitch=FMath::Clamp(rot.Pitch,-18.f,18.f);
            actor->SetWorldRotation(FMath::RInterpTo(actor->GetComponentRotation(),rot,dt,3.f));
        }
    };
    glide(Cuttlefish,cuttleGoal,startled?2.8f:1.08f,CephalopodYaw);
    glide(Turtle,turtleGoal,1.5f,TurtleYaw);
    Cuttlefish->SetPlayRate(startled?1.75f:GuideTime>0?1.15f:.8f);
}
