#include "Observatory.h"
#include "WreckInvestigation.h"
#include "Camera/CameraComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace {
struct FLampBeam { float Lumens,Range,Inner,Outer; FLinearColor Colour; };
const FLampBeam Beams[]={
    {20,220,7,18,FLinearColor(1,.76f,.48f)},
    {180,650,10,28,FLinearColor(.72f,.89f,1)},
    {350,820,13,31,FLinearColor(.70f,.88f,1)},
    {640,990,15,33,FLinearColor(.69f,.87f,1)},
    {1000,1200,17,36,FLinearColor(.67f,.86f,1)}
};
const FLampBeam& Setting(int level){return Beams[FMath::Clamp(level,1,5)-1];}
}
void ATideObserver::UpdateLamp(float dt,bool snap){
    if(!Log||!Beam)return;
    const int level=FMath::Clamp(Log->Lamp,1,Log->Night==1?2:5);
    Log->Lamp=level;
    if(LampSetting!=level){LampSetting=level;LampTransition=.36f;}
    LampRangePoll-=dt;
    if(snap||LampRangePoll<=0){
        LampRangePoll=.09f;
        const FVector from=Beam->GetComponentLocation(),dir=Beam->GetForwardVector();
        FHitResult hit;FCollisionQueryParams query(SCENE_QUERY_STAT(TideLampRange),true,this);
        float distance=280.f;
        if(GetWorld()->LineTraceSingleByChannel(hit,from,from+dir*280,ECC_Visibility,query))distance=hit.Distance;
        if(Investigation&&Investigation->HoldingRelic())distance=FMath::Min(distance,70.f);
        if(Training>0&&PracticePage){
            const FVector offset=PracticePage->GetComponentLocation()-from;
            if(FVector::DotProduct(offset.GetSafeNormal(),dir)>.965)distance=FMath::Min(distance,float(offset.Size()));
        }
        // Swimming animals have no blocking body. Meter their distance as well as opaque rocks.
        // This keeps their scales and eyes legible when they approach the diver's face.
        float wildlifeRange=280.f;
        auto meter=[&](const FVector& p){
            const FVector off=p-from;const double s=off.SizeSquared();
            if(s>180*180||s<1)return;
            const float dist=FMath::Sqrt(s);
            if((off|dir)>.94*dist)wildlifeRange=FMath::Min(wildlifeRange,dist);
        };
        for(const auto& fish:GardenFish)meter(fish.Mesh->GetComponentLocation());
        for(const auto& g:GardenResidents)meter(g.bCrawls?g.Mesh->GetComponentLocation():g.Mesh->Bounds.Origin);
        // The diver's lamp meters backscatter at the centre of the beam when close to a surface.
        NearBeamGain=.012f+.988f*FMath::SmoothStep(98.f,275.f,distance);
        if(wildlifeRange<180)NearBeamGain=FMath::Min(NearBeamGain,.0018f+.9982f*FMath::SmoothStep(100.f,275.f,wildlifeRange));
    }
    LampTransition=FMath::Max(0.f,LampTransition-dt);
    const auto& b=Setting(level);
    const float alpha=snap?1.f:1.f-FMath::Exp(-dt*14.f);
    Beam->SetIntensity(FMath::Lerp(Beam->Intensity,b.Lumens*NearBeamGain,alpha));
    if(!snap&&LampTransition<=0&&FMath::IsNearlyEqual(Beam->AttenuationRadius,b.Range,.05f))return;
    const float shapeAlpha=LampTransition==0?1.f:alpha;
    Beam->SetAttenuationRadius(FMath::Lerp(Beam->AttenuationRadius,b.Range,shapeAlpha));
    Beam->SetOuterConeAngle(FMath::Lerp(Beam->OuterConeAngle,b.Outer,shapeAlpha));
    Beam->SetInnerConeAngle(FMath::Lerp(Beam->InnerConeAngle,b.Inner,shapeAlpha));
    Beam->SetLightColor(FMath::Lerp(Beam->GetLightColor(),b.Colour,shapeAlpha));
    if(snap)LampTransition=0;
}
bool ATideObserver::SafeReadingLight()const{return Log&&(Log->Soft>0||Log->Lamp<(Level()>=3?3:2));}
float ATideObserver::BeamAt(FVector point)const{
    const FVector ray=point-Beam->GetComponentLocation();const float distance=ray.Size();
    if(distance<=1||distance>=Beam->AttenuationRadius)return 0;
    const float dot=FVector::DotProduct(Beam->GetForwardVector(),ray/distance);
    const float cone=FMath::SmoothStep(FMath::Cos(FMath::DegreesToRadians(Beam->OuterConeAngle)),FMath::Cos(FMath::DegreesToRadians(Beam->InnerConeAngle)),dot);
    return cone*(1-FMath::SmoothStep(Beam->AttenuationRadius*.55f,Beam->AttenuationRadius,distance));
}
bool ATideObserver::InkInLight(FVector point)const{
    if(BeamAt(point)<.20f)return false;
    const FVector from=Beam->GetComponentLocation();FHitResult hit;
    FCollisionQueryParams params(SCENE_QUERY_STAT(TideInkLight),true,this);
    return !GetWorld()->LineTraceSingleByChannel(hit,from,point,ECC_GameTraceChannel1,params)||hit.Distance+3.f>=(point-from).Size();
}
void UWreckInvestigation::MakeLedgerClasp(){
    const int id=static_cast<int>(EWreckObject::Ledger);
    if(!Objects.IsValidIndex(id)||!Objects[id])return;
    auto* book=Objects[id]->GetStaticMeshComponent();const auto bounds=book->Bounds;
    auto* slab=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* brass=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/TidePost/Surfaces/M_WeatheredBrass.M_WeatheredBrass"));
    if(!slab||!brass)return;
    const FVector edge=Objects[id]->GetActorRightVector().GetSafeNormal2D()*FMath::Min(8.,bounds.BoxExtent.GetAbsMin()*.65);
    FVector centre=bounds.Origin+edge+FVector(0,0,bounds.BoxExtent.Z+.15);
    FVector normal=FVector::UpVector;FHitResult touch;
    FCollisionQueryParams query(SCENE_QUERY_STAT(TideClasp),true);
    if(book->LineTraceComponent(touch,centre+FVector(0,0,15),centre-FVector(0,0,32),query)&&touch.ImpactNormal.Z>.5){normal=touch.ImpactNormal;centre=touch.ImpactPoint+normal*.15;}
    const FQuat surface=FRotationMatrix::MakeFromXZ(Objects[id]->GetActorForwardVector(),normal).ToQuat();
    auto piece=[&](FVector offset,FVector size,float degrees){
        auto* m=NewObject<UStaticMeshComponent>(Diver);m->SetMobility(EComponentMobility::Movable);m->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        m->SetCanEverAffectNavigation(false);m->SetStaticMesh(slab);m->SetMaterial(0,brass);m->RegisterComponent();Diver->AddInstanceComponent(m);
        m->SetWorldTransform(FTransform(surface*FQuat(FVector::UpVector,FMath::DegreesToRadians(degrees)),centre+surface.RotateVector(offset),size*.01));
    };
    piece({0,0,0},{7,3.8,.28},0); // A single brass tab, with the seven stamped in relief.
    piece({-1.85,0,.22},{.23,2.12,.19},19);piece({-1.18,0,.22},{.23,2.12,.19},-19);
    piece({.25,0,.22},{.25,2.0,.19},0);piece({1.56,0,.22},{.25,2.0,.19},0);
}
void UWreckInvestigation::LightOnLedger(float dt){
    if(LedgerPaper)LedgerPaper->SetScalarParameterValue("PaperLight",Diver->BeamAt(Point(static_cast<int>(EWreckObject::Ledger))));
    if(!Journal||Journal->LampMargin||!Diver||Diver->Training>0)return;
    const bool searching=Diver->Log->Lamp==2&&!Journal->LampClasp;
    const bool reading=Diver->Log->Lamp==1&&Journal->LampClasp;
    if(!searching&&!reading){LampDwell=0;LampDwellMode=0;return;}
    const int mode=searching?2:1;
    if(mode!=LampDwellMode){LampDwell=0;LampDwellMode=mode;}
    const int ledger=static_cast<int>(EWreckObject::Ledger);
    if(!Objects.IsValidIndex(ledger)||!Objects[ledger]){LampDwell=0;return;}
    const FVector origin=Diver->Eye->GetComponentLocation(),forward=Diver->Eye->GetForwardVector();
    const FVector local=FRotator(0,-76,0).UnrotateVector(origin-FVector(1550,-920,0));
    const FBox mailAndThreshold(FVector(-330,-236,38),FVector(118,16,157));
    const FVector end=Point(ledger);
    if(!mailAndThreshold.IsInsideOrOn(local)||FindTarget(origin,forward,searching?520.f:145.f,.035f)!=ledger||Diver->BeamAt(end)<.20f){LampDwell=0;return;}
    FHitResult occluder;FCollisionQueryParams ray(SCENE_QUERY_STAT(TideBrassLight),true,Diver);ray.AddIgnoredActor(Objects[ledger]);
    if(GetWorld()->LineTraceSingleByChannel(occluder,origin,end,ECC_Visibility,ray)&&occluder.Distance+3.f<(end-origin).Size()){LampDwell=0;return;}
    LampDwell+=dt;if(LampDwell<(searching?.75f:1.5f))return;
    LampDwell=0;
    if(searching){Journal->LampClasp=true;Diver->Tell(TEXT("铜书扣映出 VII，是七号邮袋的旧编号。靠近，换一档读页边的小字。"),6);}
    else{Journal->LampMargin=true;const FString margin=TEXT("阿澄，夜里数到第三扇亮窗，就是家。");
        if(CardVisible()&&CardObject==ledger)Show(ledger,TEXT("值夜日志 · 页边的铅笔字"),margin,TEXT("已记入日志   ·   再次检查可重读"),7);
        else Diver->Tell(TEXT("父亲的页边字：")+margin,7);}
    Persist();
}
