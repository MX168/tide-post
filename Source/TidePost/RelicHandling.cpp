#include "WreckInvestigation.h"
#include "Observatory.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "GameFramework/PlayerController.h"

namespace {
constexpr int LetterId=static_cast<int>(EWreckObject::Letter);
constexpr int CompassId=static_cast<int>(EWreckObject::Compass);
constexpr int BottleId=static_cast<int>(EWreckObject::Bottle);
}
bool UWreckInvestigation::Portable(int i){return i==LetterId||i==CompassId||i==BottleId;}
FVector UWreckInvestigation::ContactPoint(int i)const{
    if(!Portable(i))return Point(i);
    const FVector grip=i==BottleId?FVector(0,0,23):i==CompassId?FVector(0,0,4):FVector(5,9,2);
    return Objects[i]->GetActorTransform().TransformPosition(grip);
}
void UWreckInvestigation::BuildRelicDetails(){
    if(Objects[1]){
        auto* book=Objects[1]->GetStaticMeshComponent();
        auto* paper=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/TidePost/Wayfinding/M_LedgerRead"));
        if(paper)LedgerPaper=book->CreateDynamicMaterialInstance(0,paper);
    }
    auto* plane=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
    auto* tube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    auto* brass=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/TidePost/Surfaces/M_WeatheredBrass"));
    auto* thread=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/TidePost/WreckCase/M_OxideCanvas"));
    for(int i:{CompassId,BottleId,LetterId}){
        auto* a=Objects[i].Get();if(!a)continue;a->SetMobility(EComponentMobility::Movable);
        if(i==BottleId)a->SetActorScale3D(a->GetActorScale3D()*1.38);
        RelicHomes[i]=a->GetActorTransform();
        auto* collider=a->GetStaticMeshComponent();
        collider->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        collider->SetCollisionResponseToChannel(ECC_PhysicsBody,ECR_Block);
        collider->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Ignore);
        auto add=[&](UStaticMesh* mesh,UMaterialInterface* mat,FVector pos,FRotator rot,FVector size){
            if(!mat||!mesh)return;
            auto* c=NewObject<UStaticMeshComponent>(a);c->SetupAttachment(a->GetRootComponent());
            c->SetMobility(EComponentMobility::Movable);c->SetCanEverAffectNavigation(false);
            c->SetCollisionEnabled(ECollisionEnabled::NoCollision);c->SetStaticMesh(mesh);c->SetMaterial(0,mat);
            c->SetRelativeTransform(FTransform(rot,pos,size*.01));c->RegisterComponent();a->AddInstanceComponent(c);
        };
        const TCHAR* name=i==CompassId?TEXT("Compass"):i==BottleId?TEXT("Bottle"):TEXT("Letter");
        auto* inscription=LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/TidePost/Wayfinding/M_Inscribed%s"),name));
        if(i==CompassId){
            add(tube,brass,{0,0,.04},{0,0,0},{10.5,10.5,.32});
            add(plane,inscription,{0,0,-.15},{0,0,180},{10.2,10.2,1});
        }else if(i==BottleId){
            for(int wrap=0;wrap<3;++wrap)add(tube,thread,{0,0,26.9+wrap*.52},{1,0,1},{4.3,4.3,.61});
            add(tube,brass,{2.6,0,24},{0,0,-23},{.41,.41,6.7});
            add(plane,inscription,{4.37,0,17.3},{-78,0,-6},{11.6,8.8,1});
        }else add(plane,inscription,{0,0,-1.05},{0,0,180},{16.8,20.8,1});
    }
}
int UWreckInvestigation::ClosestGrip(const FVector& hand)const{
    int best=INDEX_NONE;double limit=14.*14.;
    for(int i:{CompassId,BottleId,LetterId}){
        if(!Objects[i]||i==ReturningRelic||Objects[i]->IsHidden()||(i==LetterId&&(!Journal->Unlocked||LidOpen<.85f)))continue;
        const FVector p=ContactPoint(i);const double dist=FVector::DistSquared(hand,p);
        if(dist>=limit)continue;
        FHitResult hit;FCollisionQueryParams q(SCENE_QUERY_STAT(TideFingerContact),true,Diver);q.AddIgnoredActor(Objects[i]);
        if(GetWorld()->LineTraceSingleByChannel(hit,hand,p,ECC_GameTraceChannel1,q)&&hit.Distance+1.f<FMath::Sqrt(dist))continue;
        best=i;limit=dist;
    }
    return best;
}
bool UWreckInvestigation::GripRelic(){
    if(!Journal||Diver->Gripping||Diver->PendingGrip!=INDEX_NONE||Diver->HeldPanel!=INDEX_NONE)return false;
    if(Diver->ControllerTracked){const int touch=ClosestGrip(Diver->ControllerPos);if(touch!=INDEX_NONE)return BeginHold(touch,EHoldSource::Controller);}
    FVector origin,aim;AimRay(origin,aim);
    if(ButtonAt(origin,aim,155)!=INDEX_NONE)return false;
    const int i=FindTarget(origin,aim,125,.078f);
    return Portable(i)&&BeginHold(i,Diver->ControllerTracked?EHoldSource::Controller:EHoldSource::Mouse);
}
bool UWreckInvestigation::BeginHold(int i,EHoldSource source){
    if(!Portable(i)||HoldingRelic()||!Objects[i]||Objects[i]->IsHidden())return false;
    SettleRelic();CloseCard();HeldRelic=i;HoldSource=source;Home=RelicHomes[i];BackSeen=false;HoldAge=0;
    NeutralGrip=Diver->Eye->GetComponentQuat();MouseTurn=FQuat::Identity;
    if(source==EHoldSource::Hand)NeutralGrip=HandRotation;
    if(source==EHoldSource::Controller){
        FXRMotionControllerState pose;
        UHeadMountedDisplayFunctionLibrary::GetMotionControllerState(Diver,EXRSpaceType::UnrealWorldSpace,EControllerHand::Right,EXRControllerPoseType::Grip,pose);
        if(!pose.bValid||pose.TrackingStatus!=ETrackingStatus::Tracked){HeldRelic=INDEX_NONE;return false;}
        NeutralGrip=pose.ControllerRotation;
        if(auto* pc=Cast<APlayerController>(Diver->GetController()))pc->SetHapticsByValue(.32f,.19f,EControllerHand::Right);
    }
    Diver->SoundAt(i==CompassId?TEXT("Dial"):TEXT("Paper"),ContactPoint(i),false,.46f);
    return true;
}
bool UWreckInvestigation::TurnRelic(float yaw,float pitch){
    if(!HoldingRelic()||HoldSource!=EHoldSource::Mouse)return false;
    const auto* eye=Diver->Eye.Get();
    const FQuat qYaw(eye->GetUpVector(),FMath::DegreesToRadians(yaw*.8f));
    const FQuat qPitch(eye->GetRightVector(),FMath::DegreesToRadians(-pitch*.8f));
    MouseTurn=(qYaw*qPitch*MouseTurn).GetNormalized();return true;
}
void UWreckInvestigation::MarkBack(){
    BackSeen=true;
    const bool compass=HeldRelic==CompassId,bottle=HeldRelic==BottleId;
    const int bit=compass?1:bottle?2:4;
    if(!(Journal->RelicBacks&bit)){
        Journal->RelicBacks|=bit;if(compass||bottle)Journal->Notes|=compass?8:16;
        Diver->SoundAt(compass?TEXT("Bell"):TEXT("Receive"),Point(HeldRelic),false,.32f);Persist();
    }
    Diver->Tell(Diver->Cue(compass?"CompassBack":bottle?"BottleBack":"LetterBack"),4);
}
FTransform UWreckInvestigation::ReachableRelicPose(int i,const FTransform& start,const FTransform& wanted)const{
    const auto* actor=Objects[i].Get();
    if(!actor)return start;
    FCollisionQueryParams q(SCENE_QUERY_STAT(TideCarriedRelic),true,Diver);q.AddIgnoredActor(actor);
    struct FPart{FVector Center;FVector Half;};
    TArray<FPart,TInlineAllocator<3>> parts;
    const FBox box=actor->GetStaticMeshComponent()->GetStaticMesh()->GetBoundingBox();
    if(i==BottleId){
        parts.Add({FVector(0,0,11.1),FVector(3.96,3.96,10.94)});
        parts.Add({FVector(0,0,26.9),FVector(2.08,2.08,6.03)});
    }else{
        parts.Add({box.GetCenter(),(box.GetExtent()-FVector(.14)).ComponentMax(FVector(.18))});
    }
    const double angle=start.GetRotation().AngularDistance(wanted.GetRotation());
    const int steps=FMath::Max(1,FMath::CeilToInt(angle/FMath::DegreesToRadians(5.)));
    FTransform safe=start;
    for(int k=1;k<=steps;++k){
        FTransform next;next.Blend(start,wanted,double(k)/steps);
        const FQuat heading=FQuat::Slerp(safe.GetRotation(),next.GetRotation(),.5).GetNormalized();
        bool blocked=false;
        for(const auto& part:parts){
            const FVector extent=part.Half*next.GetScale3D().GetAbs();
            const double arc=angle/steps;
            const double padding=extent.Size()*FMath::Sin(arc*.5)+
                (part.Center*next.GetScale3D()).Size()*(1.-FMath::Cos(arc*.5));
            const FCollisionShape shape=FCollisionShape::MakeBox(extent+FVector(padding));
            const FVector from=safe.TransformPosition(part.Center),to=next.TransformPosition(part.Center);
            FHitResult hit;
            if(GetWorld()->SweepSingleByChannel(hit,from,to,heading,ECC_GameTraceChannel1,shape,q)){
                // A resting object can begin within Chaos contact tolerance of its support.
                if(!(hit.bStartPenetrating&&FVector::DotProduct(to-from,hit.Normal)>.001&&
                     !GetWorld()->OverlapBlockingTestByChannel(to,next.GetRotation(),ECC_GameTraceChannel1,FCollisionShape::MakeBox(extent),q))){
                    if(!hit.bStartPenetrating&&arc<.0001){
                        const double t=FMath::Max(0.,double(hit.Time)-.07/FMath::Max(.07,FVector::Distance(from,to)));
                        next.SetTranslation(FMath::Lerp(safe.GetTranslation(),next.GetTranslation(),t));
                        if(parts.Num()==1)return next;
                    }
                    if(FParse::Param(FCommandLine::Get(),TEXT("TideContactDiagnostics"))){
                        static double last=-2;const double now=GetWorld()->GetTimeSeconds();
                        if(now-last>.65){
                            last=now;const FString row=FString::Printf(TEXT("id=%d obstacle=%s mesh=%s pen=%.3f n=%s from=%s to=%s old=%s want=%s angle=%.2f\n"),i,*GetNameSafe(hit.GetActor()),hit.GetComponent()&&Cast<UStaticMeshComponent>(hit.GetComponent())?*GetNameSafe(Cast<UStaticMeshComponent>(hit.GetComponent())->GetStaticMesh()):TEXT(""),hit.PenetrationDepth,*hit.Normal.ToString(),*from.ToString(),*to.ToString(),*start.GetLocation().ToString(),*wanted.GetLocation().ToString(),FMath::RadiansToDegrees(angle));
                            FFileHelper::SaveStringToFile(row,*(FPaths::ProjectSavedDir()/TEXT("OpticsChecks/BlockedGrip.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
                        }
                    }
                    blocked=true;break;
                }
            }
            if(GetWorld()->OverlapBlockingTestByChannel(to,next.GetRotation(),ECC_GameTraceChannel1,FCollisionShape::MakeBox(extent),q)){blocked=true;break;}
        }
        if(blocked)break;
        safe=next;
    }
    return safe;
}
void UWreckInvestigation::StepHold(float dt){
    if(ReturningRelic!=INDEX_NONE){
        ReturnAge+=dt;auto* a=Objects[ReturningRelic].Get();
        if(ReturnAge>=.24f)SettleRelic();
        else if(a){FTransform t;t.Blend(ReturnStart,RelicHomes[ReturningRelic],FMath::SmoothStep(0.f,.24f,ReturnAge));a->SetActorTransform(ReachableRelicPose(ReturningRelic,a->GetActorTransform(),t));}
    }
    if(!HoldingRelic())return;
    const int i=HeldRelic;auto* a=Objects[i].Get();if(!a){HeldRelic=INDEX_NONE;return;}
    const auto* eye=Diver->Eye.Get();const FVector viewer=eye->GetComponentLocation();
    const double viewingDistance=i==LetterId?34.:i==CompassId?27.:24.;
    FVector at=viewer+eye->GetForwardVector()*viewingDistance+eye->GetRightVector()*3.5+eye->GetUpVector()*.8;
    if(HoldSource==EHoldSource::Mouse&&i==LetterId)at.Z=FMath::Max(at.Z,viewer.Z-13.);
    FQuat delta=MouseTurn;FVector pivot=a->GetStaticMeshComponent()->GetStaticMesh()->GetBounds().Origin;
    if(HoldSource==EHoldSource::Controller){
        FXRMotionControllerState pose;
        UHeadMountedDisplayFunctionLibrary::GetMotionControllerState(Diver,EXRSpaceType::UnrealWorldSpace,EControllerHand::Right,EXRControllerPoseType::Grip,pose);
        if(!pose.bValid||pose.TrackingStatus!=ETrackingStatus::Tracked){ReleaseRelic();return;}
        at=pose.ControllerLocation+pose.ControllerRotation.GetForwardVector()*4;delta=pose.ControllerRotation*NeutralGrip.Inverse();
    }else if(HoldSource==EHoldSource::Hand){at=PinchPoint;delta=HandRotation*NeutralGrip.Inverse();}
    if(HoldSource!=EHoldSource::Mouse)pivot=i==BottleId?FVector(0,0,23):i==CompassId?FVector(0,0,4):FVector(5,9,2);
    const FQuat rot=(delta*Home.GetRotation()).GetNormalized();
    const FTransform target(rot,at-rot.RotateVector(pivot*Home.GetScale3D()),Home.GetScale3D());
    if(HoldSource==EHoldSource::Controller&&HoldAge<.075f&&HoldAge+dt>=.075f)if(auto* pc=Cast<APlayerController>(Diver->GetController()))pc->SetHapticsByValue(0,0,EControllerHand::Right);
    HoldAge+=dt;const float fraction=FMath::SmoothStep(0.f,.18f,HoldAge);
    FTransform t;
    if(i==LetterId&&HoldSource==EHoldSource::Mouse){
        // Lift the folded letter vertically clear of the sea chest before drawing it toward the reader.
        FTransform lifted=Home;lifted.AddToTranslation(FVector(0,0,23));
        if(HoldAge<.16f)t.Blend(Home,lifted,FMath::SmoothStep(0.f,.16f,HoldAge));
        else t.Blend(lifted,target,FMath::SmoothStep(.16f,.38f,HoldAge));
    }else t.Blend(Home,target,fraction);
    const FTransform contact=ReachableRelicPose(i,a->GetActorTransform(),t);a->SetActorTransform(contact);
    const FVector surface=i==BottleId?FVector::ForwardVector:-FVector::UpVector;
    if(!BackSeen&&HoldAge>.3f&&(delta.GetAngle()>FMath::DegreesToRadians(37.)||HoldAge>.75f)&&FVector::DotProduct(contact.GetRotation().RotateVector(surface),(viewer-contact.TransformPosition(pivot)).GetSafeNormal())>.76f)MarkBack();
}
bool UWreckInvestigation::ReleaseRelic(){
    if(!HoldingRelic())return false;
    if(HoldSource==EHoldSource::Controller)if(auto* pc=Cast<APlayerController>(Diver->GetController()))pc->SetHapticsByValue(0,0,EControllerHand::Right);
    const int i=HeldRelic;HeldRelic=INDEX_NONE;
    if(!Objects[i])return true;
    ReturningRelic=i;ReturnAge=0;ReturnStart=Objects[i]->GetActorTransform();
    Diver->SoundAt(i==CompassId?TEXT("Dial"):TEXT("Paper"),ReturnStart.GetLocation(),false,.25f);
    FHitResult hit;FCollisionQueryParams q(SCENE_QUERY_STAT(TideReturnRelic),true,Diver);q.AddIgnoredActor(Objects[i]);
    if(FVector::DistSquared(ReturnStart.GetLocation(),Home.GetLocation())>155.*155.||
        GetWorld()->LineTraceSingleByChannel(hit,ReturnStart.GetLocation(),Home.GetLocation(),ECC_GameTraceChannel1,q))SettleRelic();
    PlanAt=0;return true;
}
void UWreckInvestigation::SettleRelic(){
    if(ReturningRelic!=INDEX_NONE&&Objects[ReturningRelic])Objects[ReturningRelic]->SetActorTransform(RelicHomes[ReturningRelic]);
    ReturningRelic=INDEX_NONE;
}
