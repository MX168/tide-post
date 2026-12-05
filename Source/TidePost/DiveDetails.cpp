#include "WreckInvestigation.h"
#include "Observatory.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

namespace {
bool CanSwim(UWorld* world,const AActor* diver,const FVector& a,const FVector& b){
    FCollisionQueryParams params(SCENE_QUERY_STAT(NanqiPassage),true,diver);
    FHitResult hit;
    return !world->SweepSingleByChannel(hit,a,b,FQuat::Identity,ECC_GameTraceChannel1,FCollisionShape::MakeSphere(20),params);
}
}
void UWreckInvestigation::BuildRoutes(){
    const FTransform ship(FRotator(0,-76,0),FVector(1550,-920,0));
    RouteNodes={FVector(45,-38,123),FVector(578,-362,132)};
    // Surveyed eye positions along the break, mail desk, upper hatch and hold.
    const FVector local[]={{165,-243,127},{120,-155,122},{75,-105,108},{-136,-117,112},
        {165,-50,138},{320,85,88},{369,-63,231},{567,-72,246},{622,87,82},{640,88,75},
        {245,45,155},{331,-58,176},{462,-78,242},{409,85,89},{504,84,84},
        {-34,-99,116},{173,-321,167},{314,16,218},{318,4,108},{567,62,115},{708,88,92}};
    for(const FVector& p:local)RouteNodes.Add(ship.TransformPosition(p));
    // These eye-height waypoints follow the open approach and the measured limestone arch throat.
    RouteNodes.Append({ShellPoint+FVector(12,-58,45),FVector(520,814,53),FVector(520,995,45),
                       FVector(520,1220,78),FVector(355,360,129)});
    RouteLinks.SetNum(RouteNodes.Num());
    for(int i=0;i<RouteNodes.Num();++i)for(int j=i+1;j<RouteNodes.Num();++j){
        if(CanSwim(GetWorld(),Diver,RouteNodes[i],RouteNodes[j])){RouteLinks[i].Add(j);RouteLinks[j].Add(i);}
    }
}
FVector UWreckInvestigation::RouteStep(const FVector& eye,int goal)const{
    if(!RouteNodes.IsValidIndex(goal))return eye;
    if(goal>0&&goal<ShellNode){
        const FVector local=FRotator(0,-76,0).UnrotateVector(eye-FVector(1550,-920,0));
        if(local.Y< -310 && FVector::DistSquared(eye,RouteNodes[2])>110.*110.)goal=2;
    }
    if(CanSwim(GetWorld(),Diver,eye,RouteNodes[goal]))return RouteNodes[goal];
    TArray<double> dist;dist.Init(1.e12,RouteNodes.Num());dist[goal]=0;
    for(int pass=0;pass<RouteNodes.Num();++pass){
        bool changed=false;
        for(int i=0;i<RouteNodes.Num();++i)for(int j:RouteLinks[i]){
            const double d=dist[j]+FVector::Distance(RouteNodes[i],RouteNodes[j]);
            if(d+.01<dist[i]){dist[i]=d;changed=true;}
        }
        if(!changed)break;
    }
    double best=1.e12;int pick=INDEX_NONE;
    for(int i=0;i<RouteNodes.Num();++i){
        const double delta=FVector::Dist(eye,RouteNodes[i]);
        if(delta<28||delta+dist[i]>=best)continue;
        if(CanSwim(GetWorld(),Diver,eye,RouteNodes[i])){best=delta+dist[i];pick=i;}
    }
    return pick==INDEX_NONE?eye:RouteNodes[pick];
}

void UWreckInvestigation::BuildSeascape(){
    BreathMesh=NewObject<UInstancedStaticMeshComponent>(Diver,TEXT("FishBreath"));
    BreathMesh->SetupAttachment(Diver->GetRootComponent());BreathMesh->SetAbsolute(true,true,true);
    BreathMesh->SetMobility(EComponentMobility::Movable);BreathMesh->SetCanEverAffectNavigation(false);
    BreathMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);BreathMesh->SetCastShadow(false);
    BreathMesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/TidePost/Drift/SM_AirLens")));
    BreathMesh->RegisterComponent();Diver->AddInstanceComponent(BreathMesh);
    BreathPool.SetNum(18);
    for(int i=0;i<BreathPool.Num();++i)BreathMesh->AddInstance(FTransform(FQuat::Identity,FVector::ZeroVector,FVector::ZeroVector));
    auto* score=LoadObject<USoundBase>(nullptr,TEXT("/Game/TidePost/Audio/S_TP_OpenWater"));
    if(score)DiveScore=UGameplayStatics::SpawnSound2D(this,score,MusicGain,1.f,0.f,nullptr,false,false);
}
void UWreckInvestigation::StepSeascape(float dt){
    const FVector eye=Diver->Eye->GetComponentLocation();
    if(DiveScore){
        const float target=Speech.IsValid()?.038f:CardVisible()?.10f:.19f;
        MusicGain=FMath::FInterpTo(MusicGain,target,dt,2.f);DiveScore->SetVolumeMultiplier(MusicGain);
    }
    if(!BreathMesh||Pilots.Num()!=2)return;
    if(Time>=NextBreath){
        auto* fish=Pilots[BreathCount%2].Get();
        if(FVector::DistSquared(eye,fish->GetComponentLocation())>290.f*290.f){
            double closest=FVector::DistSquared(eye,fish->GetComponentLocation());
            auto consider=[&](const auto& school){
                for(const auto& candidate:school){
                    const double distance=FVector::DistSquared(eye,candidate->GetComponentLocation());
                    if(candidate->IsVisible()&&distance<closest){closest=distance;fish=candidate.Get();}
                }
            };
            consider(Diver->Shoal);consider(Diver->ReefFry);
            for(const auto& swimmer:Diver->GardenFish){
                const double distance=FVector::DistSquared(eye,swimmer.Mesh->GetComponentLocation());
                if(swimmer.Mesh->IsVisible()&&distance<closest){closest=distance;fish=swimmer.Mesh;}
            }
        }
        NextBreath=Time+2.8f+.53f*(BreathCount%5);
        if(fish&&FVector::DistSquared(eye,fish->GetComponentLocation())<720.f*720.f){
            // On both shoal rigs the Body joint starts at the snout; Spine starts further aft.
            const FVector nose=fish->GetSocketLocation(TEXT("Body"));
            const FVector axis=(nose-fish->GetSocketLocation(TEXT("Spine"))).GetSafeNormal();
            const FVector mouth=nose+axis*.65f;
            for(int j=0;j<4;++j){
                auto& p=BreathPool[BubbleCursor++%BreathPool.Num()];
                p.Origin=mouth+axis*(j*.45f);p.Born=Time;p.Phase=BreathCount*1.3f+j*1.85f;
                p.Diameter=.65f+.33f*j;
            }
            const TCHAR* sounds[]={TEXT("Gurgle1"),TEXT("Gurgle2"),TEXT("Gurgle3")};
            Diver->SoundAt(sounds[BreathCount%3],mouth,false,.58f);++BreathCount;
        }else NextBreath=Time+1.f;
    }
    bool dirty=false;
    for(int i=0;i<BreathPool.Num();++i){
        auto& p=BreathPool[i];if(p.Born<0)continue;
        const float age=Time-p.Born,life=2.2f+.26f*p.Diameter;
        const float fade=FMath::SmoothStep(0.f,.11f,age)*(1-FMath::SmoothStep(life-.46f,life,age));
        FVector offset(3.f*(FMath::Sin(age*3+p.Phase)-FMath::Sin(p.Phase))+age*2.f,
            2.6f*(FMath::Cos(age*2.2f+p.Phase)-FMath::Cos(p.Phase)),age*(17.f+p.Diameter*7.f)+2.4f*age*age);
        const float s=.01f*p.Diameter*(1+.17f*age)*fade;
        BreathMesh->UpdateInstanceTransform(i,FTransform(FQuat::Identity,p.Origin+offset,FVector(s,s,s*.93)),false,false,true);
        dirty=true;if(age>=life)p.Born=-100;
    }
    if(dirty)BreathMesh->MarkRenderStateDirty();
}

