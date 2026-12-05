#include "Observatory.h"
#include "TideSeaLevel.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialParameterCollection.h"

namespace {
FTransform InvisiblePacket(){return FTransform(FQuat::Identity,FVector(0,0,-215),FVector::ZeroVector);}
FTideFlowPacket& Spawn(TArray<FTideFlowPacket>& pool,int32& cursor,const FVector& p,const FQuat& facing,float t,float life,float size,float strength){
    auto& packet=pool[cursor%pool.Num()];++cursor;
    packet.Origin=p;packet.Facing=facing;packet.Born=t;packet.Life=life;packet.Size=size;
    packet.Energy=FMath::Clamp(strength,0.f,1.f);packet.Phase=cursor*2.399963f;packet.Velocity=FVector::ZeroVector;
    return packet;
}
}

void ATideObserver::MakeFlow(){
    FlowLight=LoadObject<UMaterialParameterCollection>(nullptr,TEXT("/Game/TidePost/SeaFlow/MPC_SeaFlow"));
    auto make=[this](const TCHAR* tag,const TCHAR* asset,int count,TArray<FTideFlowPacket>& pool,TArray<FTransform>& transforms){
        auto* c=NewObject<UInstancedStaticMeshComponent>(this,FName(tag));c->SetupAttachment(RootComponent);
        c->SetAbsolute(true,true,true);c->SetMobility(EComponentMobility::Movable);
        c->SetCanEverAffectNavigation(false);c->SetCastShadow(false);c->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        c->NumCustomDataFloats=1;c->ComponentTags.Add(FName(tag));c->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,asset));
        c->RegisterComponent();AddInstanceComponent(c);c->SetWorldTransform(FTransform::Identity);
        pool.SetNum(count);transforms.Init(InvisiblePacket(),count);c->AddInstances(transforms,false,false,false);
        return c;
    };
    TailEddies=make(TEXT("TailEddyPool"),TEXT("/Game/TidePost/SeaFlow/SM_TailEddy"),64,EddyPool,EddyTransforms);
    TrailAir=make(TEXT("FishTrailAir"),TEXT("/Game/TidePost/Drift/SM_AirLens"),64,TrailAirPool,TrailAirTransforms);
    SurfaceRings=make(TEXT("ShallowFishRings"),TEXT("/Game/TidePost/SeaFlow/SM_SurfaceWake"),30,RipplePool,RippleTransforms);
    SurfaceRings->SetTranslucentSortPriority(-2);

    auto registerFish=[this](USkeletalMeshComponent* mesh,ETideWakeSource source,int group,int member,float speed,bool surface,int gardenIndex=INDEX_NONE){
        if(!mesh||!mesh->GetSkeletalMeshAsset())return;
        auto& wake=WakeEmitters.AddDefaulted_GetRef();
        wake.Mesh=mesh;wake.Source=source;wake.Group=group;wake.Member=member;wake.GardenIndex=gardenIndex;
        wake.CruiseSpeed=speed;wake.bNearSurface=surface;wake.Previous=mesh->GetComponentLocation();
        const FVector extent=mesh->GetSkeletalMeshAsset()->GetBounds().BoxExtent*mesh->GetComponentScale().GetAbs();
        wake.BodyLength=2.f*(source==ETideWakeSource::Courier?extent.GetMax():extent.X);
    };
    for(int i=0;i<GardenFish.Num();++i){
        const auto& fish=GardenFish[i];const auto& lane=FishLanes[fish.Lane];
        registerFish(fish.Mesh,ETideWakeSource::Garden,fish.Lane,fish.Index,lane.Speed,lane.bNearSurface,i);
    }
    for(int i=0;i<Shoal.Num();++i)registerFish(Shoal[i],ETideWakeSource::School,15,i,29.f,false);
    for(int i=0;i<ReefFry.Num();++i)registerFish(ReefFry[i],ETideWakeSource::Nursery,16+i/5,i%5,16.f,false);
    for(int i=0;i<BackgroundLife.Num();++i){
        auto* mesh=BackgroundLife[i].Get();
        if(mesh->DoesSocketExist(TEXT("Caudal")))registerFish(mesh,ETideWakeSource::Wreck,19,i,12.f,false);
    }
    for(const auto& a:Wildlife.Residents)if(a.Kind==EOceanAnimal::Trevally)
        registerFish(a.Mesh,ETideWakeSource::Offshore,21,a.Index,47.f,false);
    for(const auto& a:Wildlife.Residents)if(a.Kind==EOceanAnimal::Dolphin)
        registerFish(a.Mesh,ETideWakeSource::Dolphin,22,a.Index,780.f,true);
    registerFish(Postman,ETideWakeSource::Courier,20,0,14.f,false);
}

void ATideObserver::EmitFishFlow(FTideFishWake& fish,const FVector& from,const FVector& to,float dt){
    if(dt<=.001f)return;
    const FVector motion=to-from;const double travelled=motion.Size();if(travelled<.025||travelled>35)return;
    const FVector eye=Eye->GetComponentLocation();
    const float range=FVector::Distance(eye,to);if(range>550.f&&!fish.bNearSurface)return;
    const float speed=travelled/dt;if(speed<4.f)return;
    const bool dolphin=fish.Source==ETideWakeSource::Dolphin;
    fish.TrailDistance+=travelled;
    const float length=FMath::Clamp(fish.BodyLength,8.f,48.f);
    const FVector heading=motion/travelled;
    const double turn=1.-FMath::Clamp(heading|fish.Mesh->GetForwardVector(),-1.,1.);
    const float alarm=fish.GardenIndex!=INDEX_NONE?GardenFish[fish.GardenIndex].Alarm:
        fish.Source==ETideWakeSource::School?Dart:0.f;
    const float energy=FMath::Clamp(.21f+.49f*speed/FMath::Max(12.f,fish.CruiseSpeed)+.65f*turn+.25f*alarm,.20f,1.f);
    if(fish.TrailDistance<FMath::Max(length*.54f,8.f)||Elapsed-fish.LastWake<.37f-.09f*energy)return;
    fish.TrailDistance=0;fish.LastWake=Elapsed;
    const FQuat rot=FRotationMatrix::MakeFromXZ(heading,FVector::UpVector).ToQuat();
    FVector tail=to-heading*(length*.44f);
    if(range<275&&fish.Mesh->DoesSocketExist(TEXT("Caudal"))){
        const FVector joint=fish.Mesh->GetSocketLocation(TEXT("Caudal"));
        if(FVector::DistSquared(joint,to)<length*length)tail=joint-heading*length*.11f;
    }
    if(range<550.f){
        ++fish.Packets;
        auto& eddy=Spawn(EddyPool,EddyCursor,tail,rot,Elapsed,.76f+.51f*energy,length*(.86f+.36f*energy),energy);
        eddy.Velocity=heading*(-speed*.13f)+FVector(2.1,3.2,.8);
        const bool near=range<320.f;
        const float interval=(near?2.8f:4.4f)+.41f*((fish.Member+fish.Group)%5);
        if(Elapsed-fish.LastBubble>interval && (fish.Member%3==0||alarm>.5f)){
            fish.LastBubble=Elapsed;
            const int count=energy>.65f?3:2;
            for(int i=0;i<count;++i){
                const FVector side=rot.GetRightVector()*(i%2?1:-1);
                auto& air=Spawn(TrailAirPool,TrailAirCursor,tail+side*(1.3f+i*.34f)-heading*i*1.27f,rot,Elapsed,1.6f+.24f*i,.68f+.37f*i,1.f);
                air.Velocity=-heading*speed*.20+side*(1.7+i*.55)+FVector(2.6,2.3,13.8+3*i);
            }
        }
    }
    if(fish.bNearSurface && range<1800 && Elapsed-fish.LastRing>.95f+.12f*(fish.Member%4)){
        const double surface=TideSea::Height(to.X,to.Y,GetWorld()->GetTimeSeconds());const float depth=surface-to.Z;
        if(depth>5&&depth<53){
            const float coupling=FMath::Clamp(1.13f-depth/72.f,.22f,1.f);
            auto& wave=Spawn(RipplePool,RippleCursor,FVector(tail.X,tail.Y,TideSea::MeanHeight-1.6f),
                FRotator(0,rot.Rotator().Yaw,0).Quaternion(),Elapsed,1.64f+.35f*energy,43+25*coupling,coupling);
            wave.Velocity=heading*speed*.15;
            fish.LastRing=Elapsed;
        }
    }
    if(dolphin){
        const double before=TideSea::Height(from.X,from.Y,GetWorld()->GetTimeSeconds()-dt)-from.Z;
        const double after=TideSea::Height(to.X,to.Y,GetWorld()->GetTimeSeconds())-to.Z;
        const bool breaksSurface=(before>=0&&after<0)||(before<0&&after>=0);
        if(breaksSurface){
            const double surface=TideSea::Height(to.X,to.Y,GetWorld()->GetTimeSeconds());
            for(int i=0;i<3;++i){
                const float size=105.f+i*34.f;
                auto& splash=Spawn(RipplePool,RippleCursor,FVector(to.X,to.Y,surface-1.4),FRotator::ZeroRotator.Quaternion(),Elapsed,1.28f+i*.22f,size,1.f-.13f*i);
                splash.Velocity=heading*(i==1?-speed*.035f:speed*.035f);
            }
            const FQuat across=FRotationMatrix::MakeFromXZ(heading,FVector::UpVector).ToQuat();
            for(int i=0;i<6;++i){
                const float sideSign=i%2?1.f:-1.f;
                const FVector lateral=across.GetRightVector()*sideSign;
                auto& bubble=Spawn(TrailAirPool,TrailAirCursor,FVector(to.X,to.Y,surface-9.f)-heading*(8+i*5.f)+lateral*(5+i*2.f),across,Elapsed,1.05f+.12f*(i%3),.9f+.26f*(i%4),.9f);
                bubble.Velocity=-heading*(4.f+i*1.1f)+lateral*(3.f+i*.8f)+FVector(0,0,2.4f+i*.7f);
            }
            fish.LastRing=Elapsed;
        }
    }
}

void ATideObserver::UpdateFlow(float dt){
    if(!TailEddies)return;
    // Read final world positions after each animal has applied its own animation, route and avoidance.
    for(auto& fish:WakeEmitters){
        const FVector position=fish.Mesh->GetComponentLocation();
        if(fish.Mesh->IsVisible()&&!fish.Previous.IsNearlyZero())EmitFishFlow(fish,fish.Previous,position,dt);
        fish.Previous=position;
    }
    FlowLightPoll-=dt;
    if(FlowLight&&Beam&&FlowLightPoll<=0){
        FlowLightPoll=.07f;
        const FVector p=Beam->GetComponentLocation(),v=Beam->GetForwardVector();
        UKismetMaterialLibrary::SetVectorParameterValue(this,FlowLight,TEXT("LampPosition"),FLinearColor(p.X,p.Y,p.Z,Beam->AttenuationRadius));
        UKismetMaterialLibrary::SetVectorParameterValue(this,FlowLight,TEXT("LampDirection"),FLinearColor(v.X,v.Y,v.Z,FMath::Sqrt(FMath::Max(0.f,Beam->Intensity)/24.f)));
    }
    const FVector eye=Eye->GetComponentLocation();
    auto update=[&](UInstancedStaticMeshComponent* mesh,TArray<FTideFlowPacket>& pool,TArray<FTransform>& x,int kind){
        bool dirty=false;
        for(int i=0;i<pool.Num();++i){
            const auto& p=pool[i];const float age=Elapsed-p.Born,u=age/p.Life;
            if(u<0||u>=1){
                if(x[i].GetScale3D().IsNearlyZero())continue;
                x[i]=InvisiblePacket();mesh->SetCustomDataValue(i,0,0,false);dirty=true;continue;
            }
            FVector pos=p.Origin+p.Velocity*age;
            float strength=p.Energy*FMath::SmoothStep(0.f,.10f,u)*(1.f-FMath::SmoothStep(.32f,1.f,u));
            FQuat rot=p.Facing;FVector scale;
            if(kind==0){
                pos+=FVector(1.6*u*u,3.1*u*u,1.7*u);
                scale=(p.Size/100.f)*FVector(.32f+.91f*u,.57f+.87f*u,.62f+.45f*u);
                rot=rot*FQuat(FVector::ForwardVector,.11f*FMath::Sin(p.Phase+2*u));
            }else if(kind==1){
                pos+=FVector(1.1*FMath::Sin(5*u+p.Phase)-1.1*FMath::Sin(p.Phase),2.6*u*u,3.6*age*age);
                const float d=(p.Size/100.f)*(.82f+.29f*u)*FMath::SmoothStep(0.f,.09f,u)*(1-FMath::SmoothStep(.79f,1.f,u));
                scale=FVector(1.02,1.,.92)*d;
                if(pos.Z>=TideSea::Height(pos.X,pos.Y,GetWorld()->GetTimeSeconds())-2)scale=FVector::ZeroVector;
            }else{
                pos.Z=p.Origin.Z;scale=FVector((.17f+1.18f*u)*p.Size/100.f,(.14f+1.05f*u)*p.Size/100.f,1);
            }
            const float eyeFade=FMath::SmoothStep(5.f,14.f,float(FVector::Distance(pos,eye)));
            if(kind==1)scale*=eyeFade;
            x[i]=FTransform(rot,pos,scale);mesh->SetCustomDataValue(i,0,strength*eyeFade,false);dirty=true;
        }
        if(dirty)mesh->BatchUpdateInstancesTransforms(0,x,false,true,true);
    };
    update(TailEddies,EddyPool,EddyTransforms,0);update(TrailAir,TrailAirPool,TrailAirTransforms,1);update(SurfaceRings,RipplePool,RippleTransforms,2);
}
