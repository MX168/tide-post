#include "WreckInvestigation.h"
#include "Observatory.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"

void UWreckInvestigation::BuildSamples(){
    auto* rack=Objects[int(EWreckObject::Tank)].Get();if(!rack)return;
    // The original scene also contains broad decorative collision hulls. The fixture exposes
    // only its real tray and overhead stop to these two specimens.
    for(int top=0;top<2;++top){
        auto* stop=NewObject<UBoxComponent>(Diver);stop->SetupAttachment(rack->GetRootComponent());
        stop->SetMobility(EComponentMobility::Movable);stop->SetBoxExtent(FVector(20,28.5,top?1.5:2.));
        stop->SetRelativeLocation(FVector(0,0,top?50:0));stop->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        stop->SetCollisionObjectType(ECC_GameTraceChannel2);stop->SetCollisionResponseToAllChannels(ECR_Ignore);
        stop->SetCollisionResponseToChannel(ECC_PhysicsBody,ECR_Block);stop->SetGenerateOverlapEvents(false);
        stop->RegisterComponent();Diver->AddInstanceComponent(stop);
    }
    auto* sphere=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    const TCHAR* materials[]={TEXT("/Game/TidePost/WreckCase/M_SoundingBrass"),TEXT("/Game/TidePost/WreckCase/M_WaterloggedOak")};
    for(int i=0;i<2;++i){
        const FVector position=rack->GetActorTransform().TransformPosition(FVector(0,i?13:-13,25));
        FActorSpawnParameters spawn;spawn.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        auto* a=GetWorld()->SpawnActor<AStaticMeshActor>(position,FRotator::ZeroRotator,spawn);
        a->SetMobility(EComponentMobility::Movable);auto* body=a->GetStaticMeshComponent();
        body->SetStaticMesh(sphere);body->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,materials[i]));
        body->SetWorldScale3D(FVector(i?.095:.075));body->SetCollisionProfileName(TEXT("PhysicsActor"));
        body->SetCollisionResponseToAllChannels(ECR_Ignore);body->SetCollisionResponseToChannel(ECC_GameTraceChannel2,ECR_Block);body->SetGenerateOverlapEvents(false);
        body->SetLinearDamping(i?2.5f:1.75f);body->SetAngularDamping(2.2f);
        body->SetMassOverrideInKg(NAME_None,i?.21f:1.30f,true);body->SetUseCCD(true);
        Samples.Add(a);SampleHomes.Add(position);
    }
}
void UWreckInvestigation::ReleaseSamples(){
    for(int i=0;i<Samples.Num();++i){
        auto* c=Samples[i]->GetStaticMeshComponent();
        c->SetSimulatePhysics(false);c->SetWorldLocation(SampleHomes[i],false,nullptr,ETeleportType::ResetPhysics);
        c->SetEnableGravity(true);c->SetSimulatePhysics(true);
        c->SetPhysicsLinearVelocity(FVector::ZeroVector);c->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);c->WakeAllRigidBodies();
    }
    SampleAge=0;
}
void UWreckInvestigation::StepSamples(float dt){
    if(SampleAge<0)return;
    SampleAge+=dt;
    for(int i=0;i<Samples.Num();++i){
        auto* c=Samples[i]->GetStaticMeshComponent();
        if(SampleAge>18 || FVector::DistSquared(c->GetComponentLocation(),SampleHomes[i])>110.f*110.f){
            c->SetSimulatePhysics(false);c->SetWorldLocation(SampleHomes[i],false,nullptr,ETeleportType::ResetPhysics);continue;
        }
        // Each body displaces its own submerged volume under world gravity. Chaos handles contact and linear damping.
        const double r=i?4.75:3.75;
        const double displacedKg=(4.*PI/3.)*r*r*r*.001025;
        const FVector vel=c->GetPhysicsLinearVelocity();
        const FVector buoyancy(0,0,-GetWorld()->GetGravityZ()*displacedKg);
        const FVector drag=-vel.GetClampedToMaxSize(160)*FMath::Min(vel.Size(),160.)*.015;
        if(c->IsSimulatingPhysics())c->AddForce(buoyancy+drag);
    }
    if(SampleAge>18)SampleAge=-1;
}
void UWreckInvestigation::StepPilots(float dt){
    const FRotator yaw(0,-76,0);
    const FVector refuge=FVector(1550,-920,0)+yaw.RotateVector(FVector(157,-125,127));
    const FVector eye=Diver->Eye->GetComponentLocation();
    SchoolReady=FMath::Max(0.f,SchoolReady-dt);
    if(SchoolTimer<=0&&SchoolReady<=0&&Diver->Log->Lamp==1&&FVector::DistSquared(eye,refuge)<180.f*180.f&&Diver->Aimed(refuge,32.f)){
        SchoolTimer=6.4f;SchoolReady=29.f;++SchoolReplies;NextBreath=FMath::Min(NextBreath,Time+.14f);
        Diver->SoundAt(TEXT("Tide"),refuge,false,.22f);
    }
    const float travel=SchoolTimer>0?FMath::Sin((1.f-SchoolTimer/6.4f)*PI):0;
    SchoolTimer=FMath::Max(0.f,SchoolTimer-dt);
    for(int i=0;i<Pilots.Num();++i){
        auto* fish=Pilots[i].Get();const float a=Time*.44f+i*1.8f;
        const FVector goal=refuge+yaw.RotateVector(FVector(27*FMath::Cos(a)-travel*127,19*FMath::Sin(a)+i*12,5*FMath::Cos(2*a)+i*4-travel*16));
        const FVector prev=fish->GetComponentLocation();
        const FVector next=dt>0?Diver->AnimalTarget(prev,FMath::VInterpTo(prev,goal,dt,3.f),4.f):goal;
        fish->SetWorldLocation(next);
        if(dt>0&&!next.Equals(prev,.008f))fish->SetWorldRotation(FMath::RInterpTo(fish->GetComponentRotation(),(next-prev).Rotation(),dt,5));
        fish->SetPlayRate(.9f+i*.18f+travel*.48f);
    }
}

