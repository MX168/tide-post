#include "Observatory.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

void ATideObserver::MakeDrift(){
    auto batch=[this](FName tag,const TCHAR* path){
        auto* c=NewObject<UInstancedStaticMeshComponent>(this,tag);
        c->SetupAttachment(RootComponent);c->SetAbsolute(true,true,true);
        c->SetMobility(EComponentMobility::Movable);c->SetCanEverAffectNavigation(false);
        c->SetCastShadow(false);c->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        c->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,path));c->ComponentTags.Add(tag);
        c->RegisterComponent();AddInstanceComponent(c);c->SetWorldTransform(FTransform::Identity);
        return c;
    };
    Air=batch(TEXT("TideAir"),TEXT("/Game/TidePost/Drift/SM_AirLens.SM_AirLens"));
    Flakes=batch(TEXT("TideFlakes"),TEXT("/Game/TidePost/Drift/SM_CurrentFlake.SM_CurrentFlake"));
    const FVector vents[]={{242,-62,-137},{294,-43,-139},{418,138,-135},{555,-216,-136},
        {736,309,-132},{1065,-480,-134},{842,-308,-127},{364,745,-100},{665,1105,-100},{460,1370,-100}};
    FRandomStream rng(24019);
    for(int source=0;source<UE_ARRAY_COUNT(vents);++source){
        FVector vent=vents[source];
        if(source>=7){
            FHitResult bed;
            FCollisionQueryParams params(SCENE_QUERY_STAT(TideReefVent),true,this);
            if(GetWorld()->LineTraceSingleByChannel(bed,vent+FVector(0,0,510),vent-FVector(0,0,160),ECC_GameTraceChannel1,params))
                vent.Z=bed.ImpactPoint.Z+1.5f;
        }
        for(int i=0;i<10;++i){
            // Pairs leave one fissure, separate as the bubbles expand, then fade before looping.
            FTideDrifter s;s.Origin=vent+FVector(rng.FRandRange(-8,8),rng.FRandRange(-8,8),rng.FRandRange(0,8));
            s.Phase=FMath::Fmod((i/2)*.2f+(i%2)*.035f+rng.FRandRange(0,.026f)+source*.13f,1.f);
            s.Travel=rng.FRandRange(337.f,504.f);s.Duration=s.Travel/rng.FRandRange(24.f,42.f);
            s.Width=i%9==0?rng.FRandRange(4.6f,6.3f):rng.FRandRange(1.0f,3.7f);
            s.Bearing=rng.FRandRange(-PI,PI);AirSeeds.Add(s);
        }
    }
    const FVector currentStarts[]={{-180,-1450,-10},{210,1550,-60},{2400,-1050,100},{-80,750,0}};
    const FVector currentEnds[]={{1750,-450,320},{2050,900,300},{800,1350,400},{1850,1800,270}};
    for(int i=0;i<360;++i){
        FTideDrifter s;
        if(i<112){
            const int stream=i/28;const FVector delta=currentEnds[stream]-currentStarts[stream];
            const FVector side=FVector(-delta.Y,delta.X,0).GetSafeNormal();
            const float u=rng.FRand();s.Origin=FMath::Lerp(currentStarts[stream],currentEnds[stream],u)+side*rng.FRandRange(-48.f,48.f)+FVector(0,0,rng.FRandRange(-32.f,48.f));
            s.Bearing=FMath::Atan2(delta.Y,delta.X)+rng.FRandRange(-.38f,.38f);
            s.Travel=rng.FRandRange(38.f,128.f);s.Duration=rng.FRandRange(19.f,41.f);
        }else if(i<270){
            s.Origin=FVector(rng.FRandRange(-160.f,1560.f),rng.FRandRange(-740.f,1090.f),rng.FRandRange(-102.f,410.f));
            if(i>=204)s.Origin=FVector(rng.FRandRange(140.f,2290.f),rng.FRandRange(-1920.f,1780.f),rng.FRandRange(-145.f,430.f));
            s.Bearing=rng.FRandRange(-PI,PI);s.Travel=rng.FRandRange(31.f,104.f);s.Duration=rng.FRandRange(17.f,37.f);
        }else{
            s.Origin=FVector(rng.FRandRange(-780.f,2870.f),rng.FRandRange(-2230.f,1950.f),rng.FRandRange(-185.f,460.f));
            s.Bearing=rng.FRandRange(-PI,PI);s.Travel=rng.FRandRange(38.f,142.f);s.Duration=rng.FRandRange(22.f,44.f);
        }
        s.Phase=rng.GetFraction();
        s.Width=i%7==0?rng.FRandRange(2.15f,3.55f):rng.FRandRange(.55f,1.72f);
        FlakeSeeds.Add(s);
    }
    AirTransforms.SetNum(AirSeeds.Num());FlakeTransforms.SetNum(FlakeSeeds.Num());
    Drift(0);
    Air->AddInstances(AirTransforms,false,false,false);
    Flakes->AddInstances(FlakeTransforms,false,false,false);
}
void ATideObserver::Drift(float t){
    if(!Air||!Flakes)return;
    const FVector eye=Eye->GetComponentLocation();
    for(int i=0;i<AirSeeds.Num();++i){
        const auto& s=AirSeeds[i];
        const float u=FMath::Fmod(s.Phase+t/s.Duration,1.f);
        const float wav=t*(1.15f+s.Width*.075f)+s.Bearing;
        const float rise=s.Travel*(.83f*u+.17f*u*u);
        const float spread=1.4f+6.4f*u;
        const FVector p=s.Origin+FVector(u*16+spread*FMath::Sin(wav)+3*u*FMath::Cos(s.Bearing),
            u*12+spread*FMath::Cos(wav*.89f+s.Bearing),rise);
        float fade=FMath::SmoothStep(0.f,.042f,u)*(1-FMath::SmoothStep(.90f,1.f,u));
        fade*=FMath::SmoothStep(12.f,32.f,float(FVector::Dist(eye,p)));
        const float diameter=s.Width*(.78f+.38f*u)*FMath::Max(.001f,fade);
        const float wobble=.055f*FMath::Sin(wav*2);
        AirTransforms[i]=FTransform(FRotator(3*FMath::Sin(wav),0,5*FMath::Cos(wav)),
            p,FVector(1.03f+wobble,1.04f-wobble,.93f)*(.01f*diameter));
    }
    for(int i=0;i<FlakeSeeds.Num();++i){
        const auto& s=FlakeSeeds[i];const float a=2*PI*(s.Phase+t/s.Duration);
        const FVector p=s.Origin+FVector(.76f*s.Travel*FMath::Sin(a),
            .36f*s.Travel*FMath::Sin(a+s.Bearing),12*FMath::Cos(a)+4*FMath::Sin(a*2+s.Bearing));
        const float scatter=1.f+BeamAt(p)*(Log->Lamp==1?.15f:.72f);
        const float width=scatter*.01f*s.Width*FMath::Max(.001f,FMath::SmoothStep(15.f,39.f,float(FVector::Dist(eye,p))));
        FlakeTransforms[i]=FTransform(FRotator(38*FMath::Sin(a*2+s.Bearing),a*57.29578f,53*FMath::Cos(a+s.Bearing)),
            p,FVector(width,width*(i%5==0?.36f:.76f),width));
    }
    if(Air->GetInstanceCount()==AirTransforms.Num())Air->BatchUpdateInstancesTransforms(0,AirTransforms,false,true,true);
    if(Flakes->GetInstanceCount()==FlakeTransforms.Num())Flakes->BatchUpdateInstancesTransforms(0,FlakeTransforms,false,true,true);
}
