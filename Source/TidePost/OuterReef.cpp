#include "Observatory.h"
#include "TideSeaLevel.h"
#include "Camera/CameraComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"
#include "Materials/MaterialInterface.h"

namespace {
constexpr ECollisionChannel ReefChannel=ECC_GameTraceChannel1;
constexpr int TrackSamples=64;
constexpr float BodyRadius=19.f;
const FVector2D Beds[]={{378,620},{654,681},{194,818},{826,1160},{313,1299},{679,1490}};
const FVector2D Nurseries[]={{312,697},{716,1116},{445,1450}};

FVector2D Orbit(FVector2D home,float a,float rx,float ry){
    return home+FVector2D(rx*FMath::Cos(a),ry*FMath::Sin(a)+.12f*ry*FMath::Sin(2*a));
}
float SegmentDistance(const FVector2D& p,const FVector2D& a,const FVector2D& b){
    const FVector2D ab=b-a;const double u=FMath::Clamp(FVector2D::DotProduct(p-a,ab)/FMath::Max(.01,ab.SizeSquared()),0.,1.);
    return (p-(a+ab*u)).Size();
}
}

void ATideObserver::BuildSeabed(){
    UWorld* world=GetWorld();if(!world)return;
    auto makeField=[this](FName name,const TCHAR* asset,bool blocksSwim)->UHierarchicalInstancedStaticMeshComponent*{
        auto* mesh=LoadObject<UStaticMesh>(nullptr,asset);if(!mesh){UE_LOG(LogTemp,Warning,TEXT("Missing seabed mesh %s"),asset);return nullptr;}
        auto* field=NewObject<UHierarchicalInstancedStaticMeshComponent>(this,name);field->SetupAttachment(RootComponent);
        field->SetAbsolute(true,true,true);field->SetMobility(EComponentMobility::Movable);field->SetCanEverAffectNavigation(false);
        field->SetCastShadow(false);field->SetGenerateOverlapEvents(false);field->SetStaticMesh(mesh);
        if(blocksSwim){field->SetCollisionProfileName(TEXT("TideReefSolid"));field->SetCollisionEnabled(ECollisionEnabled::QueryOnly);}
        else field->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        field->RegisterComponent();AddInstanceComponent(field);field->SetWorldTransform(FTransform::Identity);SeabedDressing.Add(field);return field;
    };
    const TCHAR* coralNames[]={TEXT("Elkhorn"),TEXT("Finger"),TEXT("Pocillopora"),TEXT("Tube")};
    const TCHAR* coralMats[]={TEXT("MI_Elkhorn"),TEXT("MI_Finger"),TEXT("MI_Pocillopora"),TEXT("MI_Tube")};
    UStaticMesh* coralMeshes[4]{};UMaterialInterface* coralMaterials[4][2]{};
    UHierarchicalInstancedStaticMeshComponent* coralFields[4][2]{};TArray<FTransform> coralAdds[4][2];
    for(int shape=0;shape<4;++shape){
        const FString meshPath=FString::Printf(TEXT("/Game/TidePost/Contact/SM_Coral_%s.SM_Coral_%s"),coralNames[shape],coralNames[shape]);
        coralMeshes[shape]=LoadObject<UStaticMesh>(nullptr,*meshPath);
        for(int variant=0;variant<2;++variant){
            const FString materialPath=FString::Printf(TEXT("/Game/TidePost/OuterReef/%s%d.%s%d"),coralMats[shape],variant+1,coralMats[shape],variant+1);
            coralMaterials[shape][variant]=LoadObject<UMaterialInterface>(nullptr,*materialPath);
            const FName fieldName(*FString::Printf(TEXT("Seabed_%s_%d"),coralNames[shape],variant+1));
            coralFields[shape][variant]=makeField(fieldName,*meshPath,false);
            if(coralFields[shape][variant]&&coralMaterials[shape][variant])coralFields[shape][variant]->SetMaterial(0,coralMaterials[shape][variant]);
        }
    }
    UStaticMesh* rockMeshes[4]{};UHierarchicalInstancedStaticMeshComponent* rockFields[4]{};TArray<FTransform> rockAdds[4];
    for(int i=0;i<4;++i){
        const FString path=FString::Printf(TEXT("/Game/TidePost/Contact/SM_Rock%02d.SM_Rock%02d"),i+1,i+1);
        rockMeshes[i]=LoadObject<UStaticMesh>(nullptr,*path);rockFields[i]=makeField(FName(*FString::Printf(TEXT("Seabed_Rock_%d"),i+1)),*path,true);
    }
    UStaticMesh* shelfMeshes[3]{};UStaticMesh* pillarMeshes[3]{};
    UHierarchicalInstancedStaticMeshComponent* shelfFields[3]{};UHierarchicalInstancedStaticMeshComponent* pillarFields[3]{};
    TArray<FTransform> shelfAdds[3],pillarAdds[3];
    for(int i=0;i<3;++i){
        const FString shelf=FString::Printf(TEXT("/Game/TidePost/ReefGarden/SM_ReefShelf%d.SM_ReefShelf%d"),i+1,i+1);
        const FString pillar=FString::Printf(TEXT("/Game/TidePost/ReefGarden/SM_KarstPillar%d.SM_KarstPillar%d"),i+1,i+1);
        shelfMeshes[i]=LoadObject<UStaticMesh>(nullptr,*shelf);pillarMeshes[i]=LoadObject<UStaticMesh>(nullptr,*pillar);
        shelfFields[i]=makeField(FName(*FString::Printf(TEXT("HorizonShelf_%d"),i+1)),*shelf,true);
        pillarFields[i]=makeField(FName(*FString::Printf(TEXT("HorizonKarst_%d"),i+1)),*pillar,true);
    }
    FCollisionQueryParams bedQuery(SCENE_QUERY_STAT(TideSeabedScatter),true,this);
    for(const auto& field:SeabedDressing)if(field)bedQuery.AddIgnoredComponent(field.Get());
    auto sampleFloor=[&](const FVector2D& xy,FHitResult& hit){
        return world->LineTraceSingleByChannel(hit,FVector(xy,1900),FVector(xy,-1500),ReefChannel,bedQuery)&&hit.ImpactNormal.Z>.52f;
    };
    auto grounded=[&](UStaticMesh* mesh,const FHitResult& hit,const FVector& scale,float yaw){
        const FVector normal=hit.ImpactNormal.GetSafeNormal();
        const FQuat slope=FQuat::FindBetweenNormals(FVector::UpVector,normal),spin(normal,FMath::DegreesToRadians(yaw));
        FTransform pose(spin*slope,FVector::ZeroVector,scale);
        const FBoxSphereBounds bounds=mesh->GetBounds();
        const FVector bottom=bounds.Origin-FVector::UpVector*bounds.BoxExtent.Z;
        pose.SetLocation(hit.ImpactPoint-pose.TransformPosition(bottom));return pose;
    };
    auto nearMainLine=[](const FVector2D& p){
        const FVector2D origin(0,0),mail(1550,-920),archIn(520,752),archOut(520,1220),outer(603,1885);
        return (p.Size()<245)||SegmentDistance(p,origin,mail)<155||SegmentDistance(p,archIn,archOut)<120||SegmentDistance(p,archOut,outer)<125;
    };
    FRandomStream rng(7319401);int32 patches=0;
    bool hasFloor[14][12]={},reserved[14][12]={};FVector2D grid[14][12];
    for(int row=0;row<14;++row)for(int col=0;col<12;++col){
        const FVector2D centre(-400+col*270+(row%2)*105+rng.FRandRange(-58.f,58.f),-1990+row*270+rng.FRandRange(-62.f,62.f));
        grid[row][col]=centre;
        if(nearMainLine(centre)){reserved[row][col]=true;continue;}
        FHitResult centerHit;if(!sampleFloor(centre,centerHit))continue;
        hasFloor[row][col]=true;++patches;
        const int flowers=8+rng.RandRange(0,4);
        for(int n=0;n<flowers;++n){
            const int shape=rng.RandRange(0,3),variant=rng.RandRange(0,1);if(!coralMeshes[shape]||!coralFields[shape][variant])continue;
            const float a=rng.FRandRange(-PI,PI),r=n==0?rng.FRandRange(0.f,22.f):rng.FRandRange(24.f,146.f);
            FHitResult hit;if(!sampleFloor(centre+FVector2D(FMath::Cos(a)*r,FMath::Sin(a)*r),hit))continue;
            const float s=n==0?rng.FRandRange(.82f,1.38f):rng.FRandRange(.32f,.78f);
            coralAdds[shape][variant].Add(grounded(coralMeshes[shape],hit,FVector(s),rng.FRandRange(0.f,360.f)));
        }
        const int boulders=rng.FRand()<.20f?2:rng.FRand()<.78f?1:0;
        for(int b=0;b<boulders;++b){
            const int shape=rng.RandRange(0,3);if(!rockMeshes[shape]||!rockFields[shape])continue;
            const FVector2D offset=b?FVector2D(rng.FRandRange(-78.f,78.f),rng.FRandRange(-78.f,78.f)):FVector2D::ZeroVector;
            FHitResult hit=b?FHitResult():centerHit;if(b&&!sampleFloor(centre+offset,hit))continue;
            const float s=rng.FRandRange(.48f,1.23f);rockAdds[shape].Add(grounded(rockMeshes[shape],hit,FVector(s,s*rng.FRandRange(.82f,1.2f),s*rng.FRandRange(.72f,1.34f)),rng.FRandRange(0.f,360.f)));
        }
    }
    // Follow the actual bed edge instead of a guessed rectangular extent.
    for(int row=0;row<14;++row)for(int col=0;col<12;++col){
        if(!hasFloor[row][col]||((row+col)&1))continue;
        bool rim=false;
        for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx){
            if(!dx&&!dy)continue;const int y=row+dy,x=col+dx;
            if(y<0||y>=14||x<0||x>=12){rim=true;continue;}
            if(!hasFloor[y][x]&&!reserved[y][x])rim=true;
        }
        if(!rim)continue;
        FHitResult hit;if(!sampleFloor(grid[row][col],hit))continue;
        const int shape=(row+col)%3;const float s=rng.FRandRange(1.08f,1.72f);
        if(shelfMeshes[shape]&&shelfFields[shape])shelfAdds[shape].Add(grounded(shelfMeshes[shape],hit,FVector(s*1.28f,s*1.05f,s*.78f),rng.FRandRange(0.f,360.f)));
        if((row%3)==0&&pillarMeshes[shape]&&pillarFields[shape])pillarAdds[shape].Add(grounded(pillarMeshes[shape],hit,FVector(s*.72f,s*.72f,s*1.15f),rng.FRandRange(0.f,360.f)));
    }
    // A broken karst-and-shelf skyline hides the rectangular set edge while leaving the swim route open.
    for(int i=0;i<64;++i){
        const float a=2*PI*i/64.f,rx=1770+rng.FRandRange(-135.f,135.f),ry=2050+rng.FRandRange(-155.f,155.f);
        const FVector2D xy(1010+rx*FMath::Cos(a),-150+ry*FMath::Sin(a));FHitResult hit;if(!sampleFloor(xy,hit))continue;
        const int shape=i%3;const float s=rng.FRandRange(.78f,1.42f);
        if(pillarMeshes[shape]&&pillarFields[shape])pillarAdds[shape].Add(grounded(pillarMeshes[shape],hit,FVector(s*.88f,s*.88f,s*1.24f),FMath::RadiansToDegrees(a)+rng.FRandRange(-18.f,18.f)));
        if(i%2==0&&shelfMeshes[shape]&&shelfFields[shape])shelfAdds[shape].Add(grounded(shelfMeshes[shape],hit,FVector(s*1.18f,s*1.06f,s*.72f),FMath::RadiansToDegrees(a)+rng.FRandRange(-26.f,26.f)));
    }
    int32 corals=0,rocks=0,ledges=0,cliffs=0;
    for(int shape=0;shape<4;++shape)for(int variant=0;variant<2;++variant)if(coralFields[shape][variant]&&!coralAdds[shape][variant].IsEmpty()){
        corals+=coralAdds[shape][variant].Num();coralFields[shape][variant]->AddInstances(coralAdds[shape][variant],false,true,false);
    }
    for(int i=0;i<4;++i)if(rockFields[i]&&!rockAdds[i].IsEmpty()){rocks+=rockAdds[i].Num();rockFields[i]->AddInstances(rockAdds[i],false,true,false);}
    for(int i=0;i<3;++i){
        if(shelfFields[i]&&!shelfAdds[i].IsEmpty()){ledges+=shelfAdds[i].Num();shelfFields[i]->AddInstances(shelfAdds[i],false,true,false);}
        if(pillarFields[i]&&!pillarAdds[i].IsEmpty()){cliffs+=pillarAdds[i].Num();pillarFields[i]->AddInstances(pillarAdds[i],false,true,false);}
    }
    UE_LOG(LogTemp,Display,TEXT("TIDE_SEABED patches=%d corals=%d rocks=%d shelves=%d karst=%d"),patches,corals,rocks,ledges,cliffs);
}

FVector ATideObserver::SwimTarget(const FVector& here,FVector target)const{
    // The starboard water lane gradually opens beside the original observatory.
    target.Y=FMath::Clamp(target.Y,-2075.,1710.);
    const double side=FMath::SmoothStep(315.,600.,target.Y);
    const double wreck=FMath::SmoothStep(225.,705.,-target.Y);
    target.X=FMath::Clamp(target.X,-115.,860.+250.*side+1200.*wreck);
    const double descent=FMath::Max(side,FMath::SmoothStep(270.,590.,target.X));
    const FVector offset=Eye->GetComponentLocation()-here;
    // Above the starboard garden the lane opens into the water column. A wave-relative
    // head clearance keeps both eyes below the actual moving interface.
    const double open=FMath::SmoothStep(320.,670.,target.Y)*FMath::SmoothStep(80.,280.,target.X);
    // A mildly sloped transition at the outer lookout lets the diver's head break the water.
    const double lookout=FMath::SmoothStep(690.,850.,target.X)*FMath::SmoothStep(1060.,1330.,target.Y);
    const double ceiling=TideSea::Height(target.X+offset.X,target.Y+offset.Y,GetWorld()->GetTimeSeconds())-25.+133.*lookout-offset.Z;
    target.Z=FMath::Clamp(target.Z,-16.-225.*descent,FMath::Lerp(365.,ceiling,open));
    const FVector start=here+offset;
    FVector end=target+offset;
    FCollisionQueryParams params(SCENE_QUERY_STAT(TideReefSwim),true,this);
    const auto sphere=FCollisionShape::MakeSphere(BodyRadius);
    FVector safe=start;
    FVector remaining=end-start;
    for(int pass=0;pass<4&&!remaining.IsNearlyZero(.01);++pass){
        FHitResult hit;
        if(!GetWorld()->SweepSingleByChannel(hit,safe,safe+remaining,FQuat::Identity,ReefChannel,sphere,params)){
            safe+=remaining;break;
        }
        if(hit.bStartPenetrating){
            // Back out by the measured minimum translation. Another wall can share this corner.
            const FVector released=safe+hit.Normal*(hit.PenetrationDepth+.18f);
            if(hit.Normal.IsNearlyZero()||GetWorld()->OverlapBlockingTestByChannel(released,FQuat::Identity,ReefChannel,sphere,params))break;
            safe=released;
        }else{
            const double allowance=FMath::Max(0.,double(hit.Time)-.16/FMath::Max(.16,remaining.Size()));
            safe+=remaining*allowance;
            remaining*=(1.-allowance);
        }
        remaining=FVector::VectorPlaneProject(remaining,hit.Normal);
    }
    return safe-offset;
}

void ATideObserver::BuildBenthicLife(){
    // Sample the actual sculpted bed once. The animals can follow its slopes without per-tick raycasts.
    for(int route=0;route<UE_ARRAY_COUNT(Beds)+UE_ARRAY_COUNT(Nurseries);++route){
        const bool crab=route<UE_ARRAY_COUNT(Beds);
        const FVector2D home=crab?Beds[route]:Nurseries[route-UE_ARRAY_COUNT(Beds)];
        FTideReefTrack track;
        for(int i=0;i<TrackSamples;++i){
            const float a=2*PI*i/TrackSamples;
            const auto p=Orbit(home,a,crab?34.f:54.f,crab?17.f:36.f);
            FHitResult hit;
            FCollisionQueryParams query(SCENE_QUERY_STAT(TideReefBed),true,this);
            const bool found=GetWorld()->LineTraceSingleByChannel(hit,FVector(p,410),FVector(p,-220),ReefChannel,query);
            track.Points.Add(found?hit.ImpactPoint:FVector(p,-146));
            track.Normals.Add(found?hit.ImpactNormal.GetSafeNormal():FVector::UpVector);
        }
        BenthicTracks.Add(MoveTemp(track));
    }
    for(int i=0;i<UE_ARRAY_COUNT(Beds);++i){
        auto* animal=Creature(TEXT("ShoreCrab"));
        animal->ComponentTags.Add(TEXT("TideBenthicCrab"));
        animal->SetWorldScale3D(FVector(.87f+.065f*(i%4)));
        animal->SetPosition(.18f*i,false);ShoreCrabs.Add(animal);
    }
    for(int i=0;i<15;++i){
        auto* fish=Creature(i%3?TEXT("Shoal02"):TEXT("Shoal01"));
        fish->ComponentTags.Add(TEXT("TideJuvenile"));
        fish->SetWorldScale3D(FVector(.22f+.028f*(i%5)));
        fish->SetPosition(.10f*i,false);ReefFry.Add(fish);
    }
}
void ATideObserver::BenthicLife(float t){
    auto sample=[this](int route,float phase,FVector& p,FVector& normal,FVector& tangent){
        const auto& track=BenthicTracks[route];
        float u=FMath::Fmod(phase,2*PI)*(TrackSamples/(2*PI));
        if(u<0)u+=TrackSamples;
        const int i=FMath::FloorToInt(u)%TrackSamples,j=(i+1)%TrackSamples;
        p=FMath::Lerp(track.Points[i],track.Points[j],FMath::Frac(u));
        normal=FMath::Lerp(track.Normals[i],track.Normals[j],FMath::Frac(u)).GetSafeNormal();
        tangent=(track.Points[j]-track.Points[i]).GetSafeNormal();
    };
    for(int i=0;i<ShoreCrabs.Num();++i){
        // The alternating slow and fast sections read as a pause and a sideways scuttle.
        const float beat=t*.49f+i*1.8f;
        const float phase=i*.84f+.18f*t-.32f*FMath::Sin(beat);
        FVector p,up,dir;sample(i,phase,p,up,dir);
        auto* crab=ShoreCrabs[i].Get();
        crab->SetWorldLocation(p+up*.38f);
        crab->SetWorldRotation(FRotationMatrix::MakeFromXZ(FVector::CrossProduct(up,dir),up).Rotator());
        crab->SetPlayRate(.16f+(.50f-.5f*FMath::Cos(beat))*1.03f);
    }
    for(int i=0;i<ReefFry.Num();++i){
        const int group=i/5,j=i%5;
        const float phase=t*(.27f+group*.031f)+group*1.67f+j*.86f;
        FVector p,up,dir;sample(UE_ARRAY_COUNT(Beds)+group,phase,p,up,dir);
        auto* fish=ReefFry[i].Get();
        fish->SetWorldLocation(p+FVector(5*FMath::Cos(phase*2+j),5*FMath::Sin(phase+j),26.f+4.5f*FMath::Sin(phase+j*1.37f)));
        fish->SetWorldRotation(dir.Rotation());fish->SetPlayRate(1.10f+j*.071f);
    }
}

