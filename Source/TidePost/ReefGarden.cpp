#include "Observatory.h"
#include "TideSeaLevel.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialParameterCollection.h"

namespace {
constexpr int CrawlSamples=56;
struct FLaneDesign {
    const TCHAR* Species;
    int Site,Count;
    float Radius,Depth,Height,Speed,Heading;
};
// A near-bottom forager, shelter schools and a higher pair route share each vista at different depths.
const FLaneDesign Designs[]={
    {TEXT("ReefLionfish"),0,1,49,29,43,6,-22}, {TEXT("ReefLionfish"),4,1,57,35,48,6.5f,85},
    {TEXT("LyretailAnthias"),1,11,79,52,78,18,-17}, {TEXT("LyretailAnthias"),5,11,92,59,72,19,50},
    {TEXT("SilverGlassfish"),0,16,104,65,117,24,-42}, {TEXT("SilverGlassfish"),4,15,121,75,137,22,108},
    {TEXT("BlueGreenChromis"),2,9,74,53,66,19,40}, {TEXT("BlueGreenChromis"),3,9,85,61,67,20,-63},
    {TEXT("LongfinBannerfish"),3,2,150,111,166,15,-75}, {TEXT("LongfinBannerfish"),6,2,161,94,152,15,75},
    {TEXT("YellowtailScad"),3,12,255,153,1400,49,-29},{TEXT("YellowtailScad"),0,8,202,128,645,44,26},
    {TEXT("SpottedReefGoby"),1,1,17,8,0,14,30},{TEXT("SpottedReefGoby"),4,1,19,9,0,13,-45},
    {TEXT("SpottedReefGoby"),6,1,16,10,0,14,74},
    {TEXT("ReefLionfish"),2,1,45,32,38,5.4f,12},{TEXT("ReefLionfish"),6,1,54,41,52,6,-63},
    {TEXT("LongfinBannerfish"),0,2,121,99,178,16,39},{TEXT("LongfinBannerfish"),4,2,130,92,185,15,-31},
    {TEXT("SpottedReefGoby"),0,1,16,8,0,13,46},{TEXT("SpottedReefGoby"),5,1,16,9,0,12,-25}
};
UAnimSequence* GardenClip(const FString& name,bool contact){
    return LoadObject<UAnimSequence>(nullptr,*(TEXT("/Game/TidePost/Life/")+name+TEXT("/AN_")+name+(contact?TEXT("_Touch"):TEXT(""))));
}
FVector SampleLane(const FTideFishLane& lane,float travel,FVector& heading){
    float s=FMath::Fmod(travel,lane.Length);if(s<0)s+=lane.Length;
    int lo=0,hi=lane.Distance.Num()-1;
    while(lo+1<hi){int mid=(lo+hi)/2;if(lane.Distance[mid]<=s)lo=mid;else hi=mid;}
    const FVector d=lane.Points[hi]-lane.Points[lo];heading=d.GetSafeNormal();
    return lane.Points[lo]+d*((s-lane.Distance[lo])/FMath::Max(.001f,lane.Distance[hi]-lane.Distance[lo]));
}
FTideFishLane MakeLane(const FLaneDesign& d,const FVector& roof){
    FTideFishLane lane;lane.Speed=d.Speed;lane.Members=d.Count;
    const FRotator turn(0,d.Heading,0);
    FVector outline[]={{-1,.25,.08},{-.40,-.93,-.14},{.62,-.70,.17},{1,.35,.28},{.26,1.10,.11},{-.65,.77,-.09}};
    const FStringView species(d.Species);
    if(species==TEXTVIEW("SilverGlassfish")){
        // An open-water arc across the face of the fan, then a wide return behind it.
        outline[1]=FVector(-.47,-1.26,-.16);outline[2]=FVector(.96,-.94,.25);outline[3]=FVector(1.31,.26,.47);
    }else if(species==TEXTVIEW("BlueGreenChromis")){
        // Huddling by the crown alternates with short foraging passes into blue water.
        outline[0]=FVector(-.58,.22,-.33);outline[1]=FVector(-.33,-.53,-.23);outline[4]=FVector(.11,1.21,.57);
    }else if(species==TEXTVIEW("LongfinBannerfish")){
        // The pairs follow the outside shoulder of the arch on a long, rising transit.
        outline[0]=FVector(-1.08,-.25,.12);outline[1]=FVector(-.52,-1.68,-.31);
        outline[3]=FVector(.94,.89,.43);outline[4]=FVector(.28,1.74,.72);
    }else if(species==TEXTVIEW("ReefLionfish")){
        outline[1]=FVector(-.41,-.71,-.32);outline[4]=FVector(.55,.87,-.18);
    }
    TArray<FVector> keys;
    for(const FVector& k:outline)keys.Add(roof+turn.RotateVector(FVector(k.X*d.Radius,k.Y*d.Depth,d.Height+k.Z*d.Depth)));
    // A closed Catmull-Rom path is re-sampled by distance. The last segment meets the first at the same velocity.
    for(int j=0;j<keys.Num();++j)for(int i=0;i<16;++i){
        const int n=keys.Num();const FVector a=keys[(j+n-1)%n],b=keys[j],c=keys[(j+1)%n],e=keys[(j+2)%n];
        const float t=i/16.f;lane.Points.Add(FMath::CubicInterp(b,(c-a)*.5,c,(e-b)*.5,t));
    }
    const FVector FirstPoint = lane.Points[0];
    lane.Points.Add(FirstPoint);lane.Distance.Add(0);
    for(int i=1;i<lane.Points.Num();++i){lane.Length+=FVector::Dist(lane.Points[i-1],lane.Points[i]);lane.Distance.Add(lane.Length);}
    lane.Shelter=roof+turn.RotateVector(FVector(-.68*d.Radius,-.48*d.Depth,FMath::Min(46.f,d.Height*.62f)));
    return lane;
}
bool SurfacePoint(UStaticMeshComponent* rock,const FVector& xy,FHitResult& hit){
    FVector a=xy,b=xy;a.Z=rock->Bounds.Origin.Z+rock->Bounds.BoxExtent.Z+65;b.Z=a.Z-2*rock->Bounds.BoxExtent.Z-95;
    const FCollisionQueryParams trace(SCENE_QUERY_STAT(TideGardenFoot),true);
    return rock->LineTraceComponent(hit,a,b,trace)&&hit.ImpactNormal.Z>.50;
}
}

void ATideObserver::BuildGarden(){
    Daylight=LoadObject<UMaterialParameterCollection>(nullptr,TEXT("/Game/TidePost/Optics/MPC_TideDaylight"));
    TArray<UStaticMeshComponent*> rocks;rocks.Init(nullptr,7);
    for(TActorIterator<AStaticMeshActor> it(GetWorld());it;++it){
        AStaticMeshActor* actor=*it;auto* anchor=actor->GetStaticMeshComponent();
        if(actor->ActorHasTag(TEXT("GardenSubstrate"))){
            for(int i=0;i<rocks.Num();++i)if(actor->ActorHasTag(FName(*FString::Printf(TEXT("GardenSite%d"),i))))rocks[i]=anchor;
        }
        if(!actor->ActorHasTag(TEXT("GardenColony")))continue;
        const FString name=actor->ActorHasTag(TEXT("ScarletFan"))?TEXT("ScarletFan"):actor->ActorHasTag(TEXT("CarnationCoral"))?TEXT("CarnationCoral"):TEXT("TableCoral");
        auto* body=Creature(name);
        if(!body->GetSkeletalMeshAsset()||!body->IsPlaying())continue;
        body->SetWorldTransform(anchor->GetComponentTransform());body->SetCastShadow(true);body->SetRenderCustomDepth(true);
        body->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
        body->bEnableUpdateRateOptimizations=true;
        auto& resident=GardenResidents.AddDefaulted_GetRef();resident.Mesh=body;resident.Anchor=anchor;
        resident.Phase=FMath::Fmod(FMath::Abs(anchor->GetComponentLocation().Y)*.03f,4.f);
        resident.Idle=GardenClip(name,false);GardenClips.AddUnique(resident.Idle);
        if(name!=TEXT("TableCoral")){resident.Contact=GardenClip(name,true);GardenClips.AddUnique(resident.Contact);}
        body->SetPosition(resident.Phase,false);anchor->SetVisibility(false);
    }
    TArray<FVector> roofs;roofs.Init(FVector::ZeroVector,rocks.Num());
    for(int i=0;i<rocks.Num();++i){
        auto* rock=rocks[i];if(!rock)continue;
        const FTransform pose=rock->GetComponentTransform();FHitResult hit;
        const FVector xy=pose.TransformPosition(FVector(-16,-16,0));
        if(!SurfacePoint(rock,xy,hit))continue;
        roofs[i]=hit.ImpactPoint;
        if(i==1||i==4)continue;
        FTideReefTrack path;
        for(int j=0;j<CrawlSamples;++j){
            const double t=j*2*PI/CrawlSamples;
            const FVector sample=pose.TransformPosition(FVector(-42+7.2*FMath::Cos(t),-21+4.8*FMath::Sin(t),0));
            if(!SurfacePoint(rock,sample,hit))break;
            path.Points.Add(hit.ImpactPoint);path.Normals.Add(hit.ImpactNormal);
        }
        if(path.Points.Num()!=CrawlSamples)continue;
        auto& slug=GardenResidents.AddDefaulted_GetRef();slug.Mesh=Creature(TEXT("BlueNudibranch"));slug.Anchor=rock;
        slug.Mesh->SetRenderCustomDepth(true);slug.Track=MoveTemp(path);slug.bCrawls=true;slug.Phase=i*1.371;
        slug.Idle=GardenClip(TEXT("BlueNudibranch"),false);slug.Contact=GardenClip(TEXT("BlueNudibranch"),true);
        GardenClips.AddUnique(slug.Idle);GardenClips.AddUnique(slug.Contact);
        slug.Mesh->SetWorldLocation(slug.Track.Points[0]);slug.Mesh->SetPosition(i*.17,false);
    }
    for(const auto& d:Designs){
        if(roofs[d.Site].IsNearlyZero())continue;
        auto layout=MakeLane(d,roofs[d.Site]);
        layout.bNearSurface=d.Height>1000;layout.bPerches=FStringView(d.Species)==TEXTVIEW("SpottedReefGoby");
        if(layout.bNearSurface){
            for(FVector& p:layout.Points)p.Z=TideSea::MeanHeight-43;
            layout.Shelter.Z=TideSea::MeanHeight-96;
        }
        if(layout.bPerches){
            layout.Support=rocks[d.Site];layout.Points.Reset();layout.Distance.Reset();layout.Length=0;
            for(int attempt=0;attempt<2;++attempt){
              layout.Points.Reset();layout.Distance.Reset();layout.Length=0;
              for(int i=0;i<=64;++i){
                const double a=i*2*PI/64;FHitResult hit;
                const FVector xy=layout.Support->GetComponentTransform().TransformPosition(FVector((attempt?-42.:-31.)+(attempt?7.:d.Radius)*FMath::Cos(a),(attempt?-21.:-29.)+(attempt?4.:d.Depth)*FMath::Sin(a),0));
                if(!SurfacePoint(layout.Support,xy,hit))break;
                if(i)layout.Length+=FVector::Distance(hit.ImpactPoint,layout.Points.Last());
                layout.Points.Add(hit.ImpactPoint);layout.Distance.Add(layout.Length);
            }
              if(layout.Points.Num()==65)break;
            }
            if(layout.Points.Num()!=65)continue;
        }
        const int laneIndex=FishLanes.Add(MoveTemp(layout));const auto& lane=FishLanes[laneIndex];
        for(int i=0;i<d.Count;++i){
            auto& f=GardenFish.AddDefaulted_GetRef();f.Mesh=Creature(d.Species);f.Lane=laneIndex;f.Index=i;
            f.Mesh->SetCastShadow(d.Count<=2);f.Mesh->SetRenderCustomDepth(true);f.Mesh->bEnableUpdateRateOptimizations=true;
            f.Mesh->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
            f.Mesh->SetWorldScale3D(FVector(.84f+.06f*((i*11+laneIndex)%6)));f.Mesh->SetPosition(i*.131+laneIndex*.21,false);
            const float laneGap=d.Count==2?43.f:lane.Length*.92f/d.Count;
            f.Phase=lane.Length*FMath::Frac(.36f+laneIndex*.287f)-i*laneGap;
            FVector dir;f.Goal=SampleLane(lane,f.Phase,dir);
            const FVector right=FVector::CrossProduct(FVector::UpVector,dir).GetSafeNormal();
            f.Goal+=right*(i%2?1.:-1.)*(4.+(i%3)*5.)+FVector(0,0,6*FMath::Sin(i*2.40f));
            if(lane.bPerches)f.Goal=SampleLane(lane,f.Phase,dir);
            f.Mesh->SetWorldLocationAndRotation(f.Goal,dir.Rotation());
        }
    }
    UpdateGarden(0);
}

void ATideObserver::UpdateGarden(float dt){
    const FVector eye=Eye->GetComponentLocation();
    if(LastGardenHaptic>0&&Elapsed-LastGardenHaptic>.065f){
        if(auto* pc=Cast<APlayerController>(GetController()))pc->SetHapticsByValue(0,0,EControllerHand::Right);
        LastGardenHaptic=-20;
    }
    for(auto& g:GardenResidents){
        if(g.Recovery>0){
            g.Recovery-=dt;
            if(g.Recovery<=0){g.Mesh->PlayAnimation(g.Idle,true);g.Mesh->SetPosition(FMath::Fmod(g.Phase, g.Idle->GetPlayLength()),false);}
            else continue;
        }
        if(!g.bCrawls)continue;
        g.Phase+=dt*.078f;
        const float u=FMath::Fmod(g.Phase,CrawlSamples*2*PI)*CrawlSamples/(2*PI);
        const int a=FMath::FloorToInt(u)%CrawlSamples,b=(a+1)%CrawlSamples;
        const float alpha=FMath::Frac(u);const FVector normal=FMath::Lerp(g.Track.Normals[a],g.Track.Normals[b],alpha).GetSafeNormal();
        const FVector direction=FVector::VectorPlaneProject(g.Track.Points[b]-g.Track.Points[a],normal).GetSafeNormal();
        const FVector floor=FMath::Lerp(g.Track.Points[a],g.Track.Points[b],alpha);
        g.Mesh->SetWorldLocationAndRotation(floor+normal*.035,FRotationMatrix::MakeFromXZ(direction,normal).Rotator());
    }
    for(auto& f:GardenFish){
        const FVector current=f.Mesh->GetComponentLocation();const float range=FVector::Distance(eye,current);
        const auto& lane=FishLanes[f.Lane];
        const bool glare=range<185&&Log->Lamp>=2&&Aimed(current,18);
        const bool startled=glare||range<32||(range<108&&SwimVelocity.SizeSquared()>155*155);
        f.Alarm=FMath::FInterpTo(f.Alarm,startled?1.f:0.f,dt,startled?4.f:.72f);
        if(lane.bPerches){
            const float clock=FMath::Fmod(Elapsed+f.Lane*1.57f,6.4f);
            const float dart=FMath::Sin(PI*FMath::Clamp((clock-4.68f)/1.44f,0.f,1.f));
            const float drive=FMath::Max(dart,.76f*f.Alarm);
            f.Phase=FMath::Fmod(f.Phase+dt*lane.Speed*drive,lane.Length);
            FVector dir;const FVector sample=SampleLane(lane,f.Phase,dir);FHitResult floor;
            if(SurfacePoint(lane.Support,sample,floor)){
                const FVector dest=floor.ImpactPoint+floor.ImpactNormal*(.045+4.3*drive);
                f.Mesh->SetWorldLocationAndRotation(dest,FRotationMatrix::MakeFromXZ(dir,floor.ImpactNormal).Rotator());
                f.Mesh->SetPlayRate(.19f+1.19f*drive);
            }
            continue;
        }
        const bool curious=f.Index==0&&lane.Members>2&&!startled&&range>38&&range<152&&SwimVelocity.SizeSquared()<38*38&&Aimed(current,35);
        f.Interest=FMath::FInterpTo(f.Interest,curious?1.f:0.f,dt,curious?.82f:2.f);
        f.Phase=FMath::Fmod(f.Phase+dt*lane.Speed*(1.f+.07f*FMath::Sin(.29f*Elapsed+f.Index*1.7f)+.75f*f.Alarm),lane.Length);
        if(Elapsed>=f.NextSample||dt==0){
            const float interval=range<430?.07f:range<860?.17f:.31f;f.NextSample=Elapsed+interval;
            FVector dir;FVector goal=SampleLane(lane,f.Phase,dir);
            const FVector right=FVector::CrossProduct(FVector::UpVector,dir).GetSafeNormal();
            const float seed=2.4f*f.Index+.8f*f.Lane;
            goal+=right*((f.Index%2?1:-1)*(4+(f.Index%3)*5)+3.8*FMath::Sin(Elapsed*.75+seed))+FVector(0,0,6*FMath::Sin(seed)+2.4*FMath::Sin(Elapsed*.88+seed));
            // Each animal takes cover along its own portion of the reef face.
            FVector coverHeading;
            const FVector cover=SampleLane(lane,f.Phase+.18f*lane.Length,coverHeading);
            const FVector pocket=FMath::Lerp(cover,lane.Shelter,.32)+right*(13*FMath::Sin(seed))+FVector(0,0,-5+9*FMath::Cos(seed));
            goal=FMath::Lerp(goal,pocket,.78*f.Alarm);
            FVector destination=eye+Eye->GetForwardVector()*53+Eye->GetRightVector()*(f.Lane%2?16:-16)-FVector(0,0,6);
            goal=FMath::Lerp(goal,destination,.84*f.Interest);
            if(lane.bNearSurface){
                const float dive=43+20*FMath::Sin(Elapsed*.39f+seed*.28f)+10*FMath::Sin(Elapsed*.67f+f.Index*.32f)+42*f.Alarm;
                goal.Z=TideSea::Height(goal.X,goal.Y,GetWorld()->GetTimeSeconds())-dive;
            }
            const FVector away=goal-eye;if(away.SizeSquared()<34*34)goal=eye+away.GetSafeNormal(UE_SMALL_NUMBER,-Eye->GetForwardVector())*34;
            f.Goal=AnimalTarget(current,goal,lane.Members<=2?4.f:2.6f);
            // Find the nearest real branch along this short route segment. Soft colonies yield to
            // the diver but a fish feeding beside them should turn before crossing the branch.
            FCollisionQueryParams branchRay(SCENE_QUERY_STAT(TideGardenBranch),true,this);
            for(const auto& colony:GardenResidents){
                if(colony.bCrawls||!colony.Contact)continue;
                const auto& b=colony.Anchor->Bounds;
                if(FMath::PointDistToSegment(b.Origin,current,f.Goal)>b.SphereRadius+3)continue;
                FHitResult h;
                if(colony.Anchor->LineTraceComponent(h,current,f.Goal,branchRay)){
                    const FVector delta=f.Goal-current;f.Goal=current+delta.GetSafeNormal()*FMath::Max(0.f,h.Distance-3.f);
                }
            }
            f.Mesh->SetPlayRate((.85f+.045f*(f.Index%5))*(1+.89*f.Alarm+.17*f.Interest));
        }
        const FVector next=FMath::VInterpTo(current,f.Goal,dt,2.f+2.4f*f.Alarm);
        if(!next.Equals(current,.006)){
            const FRotator currentRotation=f.Mesh->GetComponentRotation();
            FRotator desired=(next-current).Rotation();
            desired.Pitch=FMath::Clamp(desired.Pitch,-22.-10.*f.Alarm,22.+10.*f.Alarm);
            desired.Roll=FMath::Clamp(FMath::FindDeltaAngleDegrees(currentRotation.Yaw,desired.Yaw)*-.19,-8.,8.);
            const FRotator rot=FMath::RInterpTo(currentRotation,desired,dt,3.8f+1.8f*f.Alarm);
            f.Mesh->SetWorldLocationAndRotation(next,rot);
        }
    }
}

bool ATideObserver::TryGardenTouch(const FVector* finger){
    if(!Log||GardenResidents.IsEmpty()||Gripping||HeldPanel>=0)return false;
    const FVector eye=Eye->GetComponentLocation(),dir=Eye->GetForwardVector();
    FCollisionQueryParams ray(SCENE_QUERY_STAT(TideGardenReach),true,this);
    FTideBenthicResident* target=nullptr;double nearest=10000;
    for(auto& g:GardenResidents){
        if(!g.Contact)continue;
        FVector pt;
        if(g.bCrawls){
            pt=g.Mesh->GetComponentLocation()+g.Mesh->GetUpVector()*1.65;
            if(finger){if(FVector::DistSquared(*finger,pt)>4.8*4.8)continue;}
            else{
                const FVector offset=pt-eye;const double along=offset|dir;
                if(along<3||along>76||(offset-dir*along).SizeSquared()>3.8*3.8)continue;
            }
        }else{
            if(FVector::Distance(finger?*finger:eye,g.Anchor->Bounds.Origin)>g.Anchor->Bounds.SphereRadius+(finger?6:76))continue;
            FHitResult hit;
            if(finger){
                const FVector towards=(g.Anchor->Bounds.Origin-*finger).GetSafeNormal();
                if(!g.Anchor->LineTraceComponent(hit,*finger-towards*3,*finger+towards*4,ray))continue;
            }else if(!g.Anchor->LineTraceComponent(hit,eye,eye+dir*76,ray))continue;
            pt=hit.ImpactPoint;
        }
        FHitResult wall;const FVector from=finger?*finger:eye;
        if(GetWorld()->LineTraceSingleByChannel(wall,from,pt,ECC_GameTraceChannel1,ray)&&wall.Distance+.8f<FVector::Dist(from,pt))continue;
        const double d=FVector::DistSquared(from,pt);if(d<nearest){nearest=d;target=&g;}
    }
    if(!target){if(finger)GardenFingerDown=false;return false;}
    if(finger&&GardenFingerDown)return true;
    if(finger)GardenFingerDown=true;
    if(Elapsed-LastGardenTouch<2.4f||target->Recovery>0)return true;
    LastGardenTouch=Elapsed;++GardenContacts;target->Mesh->PlayAnimation(target->Contact,false);
    target->Mesh->SetPlayRate(1.f);target->Recovery=target->Contact->GetPlayLength();
    if(target->bCrawls&&!Log->SawNudibranch){
        Log->SawNudibranch=true;Tell(TEXT("礁面上的蓝纹海蛞蝓收起了嗅角。停一会儿，鳃冠还会慢慢舒展。"),4);Save();
    }
    if(ControllerTracked)if(auto* pc=Cast<APlayerController>(GetController())){
        pc->SetHapticsByValue(.24f,.15f,EControllerHand::Right);LastGardenHaptic=Elapsed;
    }
    return true;
}
