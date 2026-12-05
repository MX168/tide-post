#include "OceanWildlife.h"
#include "Observatory.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Animation/AnimSequence.h"
#include "Engine/SkeletalMesh.h"
#include "TideSeaLevel.h"

namespace {
using Kind=EOceanAnimal;
const TCHAR* const Species[]={TEXT("HumpbackWhale"),TEXT("GiantSquid"),TEXT("OceanGreenTurtle"),TEXT("MoonJelly"),TEXT("GiantReefOctopus"),TEXT("ReefRockCrab"),TEXT("JuvenileReefCrab"),TEXT("GlassShrimp"),TEXT("BigeyeTrevally"),TEXT("BottlenoseDolphin")};
const int Population[]={1,2,2,18,1,6,10,28,48,1};
constexpr double Tau=2*PI;
const FVector SchoolCentre(1155,1290,650),JellyCentre(835,1140,346);
float Proximity(const FVector& a,const FVector& b,float outer,float inner){
    return FMath::SmoothStep(0.f,1.f,float(FMath::Clamp((outer-FVector::Distance(a,b))/(outer-inner),0.,1.)));
}
bool SampleBottom(UWorld* world,const FVector& p,FOceanMark& mark,const AActor* residents){
    FHitResult hit;
    if(!world->LineTraceSingleByChannel(hit,FVector(p.X,p.Y,1900),FVector(p.X,p.Y,-1500),ECC_GameTraceChannel1,FCollisionQueryParams(SCENE_QUERY_STAT(TideWildlifeFloor),true,residents))||hit.ImpactNormal.Z<.61)return false;
    mark={hit.ImpactPoint,hit.ImpactNormal.GetSafeNormal()};return true;
}
FOceanMark DenSite(UWorld* world,const AActor* residents){
    // The rock arch is west of this flat sand apron. Check an arm-span of real support.
    FOceanMark best{FVector(1005,1280,-117),FVector::UpVector};double loss=1.e8;
    for(int y=-2;y<=2;++y)for(int x=-2;x<=2;++x){
        FOceanMark middle;const FVector xy(1045+x*28,1290+y*32,0);if(!SampleBottom(world,xy,middle,residents))continue;
        double score=(1.-middle.Normal.Z)*50+.035*FVector::Dist2D(xy,FVector(1045,1290,0));bool valid=true;
        for(int i=0;i<8;++i){
            const double a=Tau*i/8;FOceanMark foot;
            if(!SampleBottom(world,xy+FVector(155*FMath::Cos(a),155*FMath::Sin(a),0),foot,residents)){valid=false;break;}
            score+=FMath::Abs((foot.Floor-middle.Floor)|middle.Normal);
        }
        if(valid&&score<loss){loss=score;best=middle;}
    }
    return best;
}
FVector WhaleLine(const FOceanResident& whale,const FVector& point){
    const double along=FMath::Clamp((point-whale.Position)|whale.Forward,-550.,455.);
    return whale.Position+whale.Forward*along;
}
void Move(FOceanResident& a,const FVector& p,const FVector& tangent,const FVector& up,float dt){
    FVector forward=tangent.GetSafeNormal();
    if(forward.IsNearlyZero())forward=a.Forward;
    const FQuat rot=FRotationMatrix::MakeFromXZ(forward,up).ToQuat();
    const FQuat pose=!a.Placed?rot:FQuat::Slerp(a.Mesh->GetComponentQuat(),rot,1.-FMath::Exp(-5.5*dt)).GetNormalized();
    a.Previous=a.Placed?a.Position:p;a.Position=p;a.Forward=pose.GetForwardVector();a.Normal=up;a.Placed=true;
    a.Mesh->SetWorldLocationAndRotation(p,pose);
}
void Respond(FOceanResident& a,float target,float dt,float rise,float fall){
    a.Response=FMath::Lerp(a.Response,target,1.f-FMath::Exp(-dt*(target>a.Response?rise:fall)));
}
void Rate(FOceanResident& a,float target){
    if(FMath::Abs(target-a.Playback)>.035){a.Mesh->SetPlayRate(target);a.Playback=target;}
}
void KeepInWaterColumn(FOceanResident& a,FVector& p,FVector& tangent,float dt,UWorld* world){
    if(a.Kind==Kind::Crab||a.Kind==Kind::YoungCrab||a.Kind==Kind::Octopus||a.Kind==Kind::Shrimp)return;
    a.FloorPoll-=dt;
    if(a.FloorPoll<=0){
        a.FloorPoll=.16f+.035f*(a.Index%4);
        FOceanMark floor;
        if(SampleBottom(world,p,floor,a.Mesh->GetOwner())){
            a.FloorLimit=floor.Floor.Z+a.FloorClearance;a.HasFloor=true;
        }else a.HasFloor=false;
    }
    if(a.HasFloor&&p.Z<a.FloorLimit){p.Z=a.FloorLimit;if(tangent.Z<0)tangent.Z=FMath::Max(0.f,tangent.Z);}
    if(a.Kind!=Kind::Dolphin){
        const double ceiling=TideSea::Height(p.X,p.Y,world->GetTimeSeconds())-a.SurfaceClearance;
        if(p.Z>ceiling){p.Z=ceiling;if(tangent.Z>0)tangent.Z=FMath::Min(0.f,tangent.Z);}
    }
}
FOceanMark Track(const FOceanResident& a,float u){
    const int n=a.Footpath.Num();if(!n)return {a.Home,FVector::UpVector};
    const float x=FMath::Frac(u)*n;const int i=FMath::FloorToInt(x)%n;
    const auto& lo=a.Footpath[i];const auto& hi=a.Footpath[(i+1)%n];const float b=FMath::Frac(x);
    return {FMath::Lerp(lo.Floor,hi.Floor,b),FMath::Lerp(lo.Normal,hi.Normal,b).GetSafeNormal()};
}
}
const FOceanResident* FTideOceanWildlife::Find(Kind kind,int index)const{
    return Residents.FindByPredicate([=](const auto& a){return a.Kind==kind&&a.Index==index;});
}
void FTideOceanWildlife::Build(ATideObserver& observer){
    HabitatWorld=observer.GetWorld();Residents.Reset();Counts.Init(0,UE_ARRAY_COUNT(Population));Time=0;
    const auto site=DenSite(observer.GetWorld(),&observer);Den=site.Floor;DenUp=site.Normal;
    for(int k=0;k<UE_ARRAY_COUNT(Population);++k)for(int i=0;i<Population[k];++i){
        auto& a=Residents.AddDefaulted_GetRef();a.Kind=Kind(k);a.Index=i;a.Mesh=observer.Creature(Species[k]);
        a.Mesh->bEnableUpdateRateOptimizations=true;
        a.Mesh->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
        a.Mesh->SetCastShadow(k<3||a.Kind==Kind::Octopus);a.Mesh->SetRenderCustomDepth(false);
        const double size=Population[k]==1?1.:.86+.046*((i*5+k)%7);
        a.Mesh->SetWorldScale3D(FVector(size));a.Mesh->SetPosition(FMath::Fmod(i*.317+k*.381,1.39),false);
        const FVector bounds=a.Mesh->GetSkeletalMeshAsset()->GetBounds().BoxExtent*size;
        a.FloorClearance=FMath::Max(28.f,bounds.Z*1.8f+30.f);
        a.SurfaceClearance=FMath::Max(48.f,bounds.Z*1.8f+38.f);
        a.Phase=FMath::Fmod(i*2.3999632+k*.412,Tau);a.Home=Den;
        if(a.Kind==Kind::Dolphin)a.Phase=40.35f;
        if(a.Kind==Kind::Crab||a.Kind==Kind::YoungCrab){
            const bool adult=a.Kind==Kind::Crab;
            const double count=adult?Population[5]:Population[6];
            const double angle=(adult?1.5:1.7)+Tau*i/count;
            const FVector radial(FMath::Cos(angle),FMath::Sin(angle),0),side(-radial.Y,radial.X,0);
            const double reach=adult?151.+(i%3)*16.:129.+(i%3)*18.;
            a.Home=Den+radial*reach;
            // Each loop consists of an exposed arc and a sheltered half amongst the smaller rock heads.
            for(int j=0;j<96;++j){
                const double t=Tau*j/96;FOceanMark foot{Den,DenUp};
                const FVector query=a.Home+radial*((1.-FMath::Cos(t))*(adult?46.:32.))+side*(FMath::Sin(t)*(adult?30.:20.));
                if(!SampleBottom(observer.GetWorld(),query,foot,&observer)){
                    for(int inset=1;inset<=16;++inset)
                        if(SampleBottom(observer.GetWorld(),FMath::Lerp(query,Den,inset/16.),foot,&observer))break;
                }
                a.Footpath.Add(foot);
            }
        }else if(a.Kind==Kind::Shrimp){
            const auto* crab=Find(Kind::Crab,i<14?0:2);
            a.Home=crab->Footpath[5].Floor+FVector(0,0,4.+i%4);
        }
        Counts[k]++;
    }
    ReachClip=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/TidePost/Life/GiantReefOctopus/AN_GiantReefOctopus_Touch"));
    DenIdle=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/TidePost/Life/GiantReefOctopus/AN_GiantReefOctopus"));
    observer.GardenClips.AddUnique(ReachClip);observer.GardenClips.AddUnique(DenIdle);
    Tick(FVector::ZeroVector,0);
}
void FTideOceanWildlife::Tick(const FVector& eye,float dt){
    if(Residents.IsEmpty())return;
    dt=FMath::Clamp(dt,0.f,.12f);Time+=dt;const double t=Time;
    const FOceanResident* whale=nullptr;const FOceanResident* turtles[2]={};FOceanResident* octopus=nullptr;
    // Causal order for each frame: large swimmers, jelly pulses, ground encounter, then schooling fish.
    for(auto& a:Residents){
        const int i=a.Index;const double ph=a.Phase;FVector p,dir,up=FVector::UpVector;
        switch(a.Kind){
        case Kind::Whale:{
            const double h=2.84+.061*t;
            p=FVector(1850+482*FMath::Cos(h),1310+1175*FMath::Sin(h),832+70*FMath::Sin(h+.7));
            dir=FVector(-482*FMath::Sin(h),1175*FMath::Cos(h),70*FMath::Cos(h+.7));whale=&a;break;}
        case Kind::Squid:{
            const double h=t*(i?.097:.074)+i*2.6;
            const FVector cruise(1435+215*FMath::Cos(h),1210+620*FMath::Sin(h),398+70*i+43*FMath::Sin(1.4*h));
            const FVector closest=WhaleLine(*whale,cruise);
            Respond(a,FMath::Max(Proximity(cruise,closest,512,287),Proximity(cruise,eye,136,55)),dt,2.6,.47);
            const FVector escape=(cruise-closest).GetSafeNormal();
            p=cruise+FVector(escape.X*180,escape.Y*180,-50)*a.Response;
            dir=a.Placed&&dt>0?a.Position-p:FVector(215*FMath::Sin(h),-620*FMath::Cos(h),0);
            Rate(a,.79f+.87f*a.Response);break;}
        case Kind::Turtle:{
            const double h=.123*t+i*2.8;
            const FVector c=JellyCentre+FVector(i*120-60,i*77-37,-24+i*28);
            p=c+FVector(144*FMath::Cos(h),245*FMath::Sin(h),42*FMath::Sin(h+.6));
            dir=FVector(-144*FMath::Sin(h),245*FMath::Cos(h),42*FMath::Cos(h+.6));turtles[i]=&a;break;}
        case Kind::Jelly:{
            const double g=i&1;const FVector c=JellyCentre+FVector(-53+g*119,-28+g*61,4+g*32);
            const FVector rest=c+FVector((28+4*(i%5))*FMath::Cos(ph+t*.048),(48+6*(i%6))*FMath::Sin(ph+t*.042),36*FMath::Sin(t*.062+ph)+6*FMath::Sin(t*1.92+ph));
            const auto* turtle=FVector::DistSquared(rest,turtles[0]->Position)<FVector::DistSquared(rest,turtles[1]->Position)?turtles[0]:turtles[1];
            const FVector source=FVector::DistSquared(rest,eye)<FVector::DistSquared(rest,turtle->Position)?eye:turtle->Position;
            Respond(a,Proximity(rest,source,113,37),dt,2.2,.63);
            p=rest+(rest-source).GetSafeNormal()*29.*a.Response+FVector(0,0,12*a.Response);
            dir=FVector(FMath::Cos(ph),FMath::Sin(ph),.11*FMath::Sin(t*.53+ph));Rate(a,.84f+i%4*.07f+.48f*a.Response);break;}
        case Kind::Octopus:{
            const FOceanResident* quarry=nullptr;double shortest=1.e8;
            for(const auto& crab:Residents)if(crab.Kind==Kind::Crab){
                const FVector point=crab.Placed?crab.Position:crab.Home;
                const double dist=FVector::DistSquared(point,Den);
                if(dist<shortest){shortest=dist;quarry=&crab;}
            }
            const FVector target=quarry->Placed?quarry->Position:quarry->Home;
            const float patrol=.5+.5*FMath::Sin(.31*t+.4);
            const float reach=Proximity(target,Den,212,137)*FMath::SmoothStep(.24f,.87f,patrol);
            Respond(a,reach,dt,1.6,.7);ArmReach=a.Response;
            p=Den+DenUp*.8;up=DenUp;dir=FVector::VectorPlaneProject(target-Den,up).GetSafeNormal();
            // The body stays on its support; ease the mantle around the den as the arm crown searches.
            if(a.Placed)dir=FMath::Lerp(a.Forward,dir,1.-FMath::Exp(-.43*dt)).GetSafeNormal();
            if(PlayingReach&&Time>=ReachEnd){
                a.Mesh->PlayAnimation(DenIdle,true);a.Playback=1;PlayingReach=false;
            }
            if(!PlayingReach&&ReachClip&&DenIdle&&ArmReach>.31f&&Time>ReachEnd+5.4f){
                a.Mesh->PlayAnimation(ReachClip,false);a.Mesh->SetPlayRate(1);a.Playback=1;
                ReachEnd=Time+ReachClip->GetPlayLength();PlayingReach=true;++Reaches;
            }
            if(!PlayingReach)Rate(a,.59f+1.05f*ArmReach);
            octopus=&a;break;}
        case Kind::Crab:case Kind::YoungCrab:{
            const bool adult=a.Kind==Kind::Crab;
            const FVector exposed=a.Footpath[0].Floor;
            const float nearArm=FMath::Clamp(float((octopus->Forward|(exposed-Den).GetSafeNormal())*.72+.49),0.f,1.f);
            const float approach=Proximity(a.Placed?a.Position:exposed,eye,adult?65:33,adult?23:11);
            Respond(a,FMath::Max(ArmReach*nearArm,approach),dt,2.8,.54);
            const float u=.055f+.035f*(1.+FMath::Sin(t*.22+ph))+.393f*a.Response;
            auto hit=Track(a,u);
            FOceanMark exact;
            const FVector lift(0,0,adult?.15:.07);
            if(SampleBottom(HabitatWorld,hit.Floor,exact,a.Mesh->GetOwner())) hit=exact;
            else if(a.Placed) hit={a.Position-lift,a.Normal};
            else {
                // A sampled polyline can straddle an edge between two valid floor marks.
                // Go back to a supported mark before placing the crab for its first frame.
                for(const FOceanMark& mark:a.Footpath)
                    if(SampleBottom(HabitatWorld,mark.Floor,exact,a.Mesh->GetOwner())) {hit=exact;break;}
            }
            up=hit.Normal;p=hit.Floor+lift;
            dir=FVector::VectorPlaneProject(Den-p,up);Rate(a,.62f+1.36f*a.Response);break;}
        case Kind::Shrimp:{
            const auto* crab=Find(Kind::Crab,i<14?0:2);
            const FVector hover=a.Home+FVector(19*FMath::Cos(ph+t*.29),15*FMath::Sin(ph+t*.26),5+3*FMath::Sin(t*.83+ph));
            const float threat=FMath::Max(Proximity(hover,crab->Position,39,12)*(.30f+.70f*crab->Response),Proximity(hover,eye,40,13));
            Respond(a,threat,dt,6.2,.91);
            const FVector recoil=(hover-crab->Position).GetSafeNormal2D();
            p=hover+recoil*(18*a.Response)+FVector(0,0,25*a.Response);
            dir=(crab->Position-hover).GetSafeNormal2D();Rate(a,.93f+1.1f*a.Response);break;}
        case Kind::Trevally:{
            const int group=i/12,member=i%12,row=(member+1)/2;
            const double h=.105*t+group*(Tau/4)+.12*FMath::Sin(.08*t+group);
            const FVector offsets[]={{-430,-260,28},{425,45,138},{0,510,-110},{1080,-1080,-105}};
            const FVector centre=SchoolCentre+offsets[FMath::Clamp(group,0,3)];
            const FVector orbit=centre+FVector(215*FMath::Cos(h),292*FMath::Sin(h),22*FMath::Sin(h*.7+group));
            const FVector forward=FVector(-215*FMath::Sin(h),292*FMath::Cos(h),15*FMath::Cos(h*.7+group)).GetSafeNormal();
            const FVector side=FVector::CrossProduct(FVector::UpVector,forward).GetSafeNormal();
            const double flank=member==0?0:(member%2?1:-1);
            const double drift=8*FMath::Sin(t*.37+i*2.1);
            FVector schoolGoal=orbit-forward*(row*94+drift)+side*(flank*row*70)+FVector(0,0,5*FMath::Sin(t*.53+i*1.7));
            const FVector nearWhale=WhaleLine(*whale,schoolGoal);
            const float big=Proximity(schoolGoal,nearWhale,373,134),swimmer=Proximity(schoolGoal,eye,126,44);
            const FVector danger=big>swimmer?nearWhale:eye;
            Respond(a,FMath::Max(big,swimmer),dt,2.6,.8);
            const FVector away=(schoolGoal-danger).GetSafeNormal();
            p=schoolGoal+away*(62*a.Response);
            dir=a.Placed&&dt>0?p-a.Position:forward;
            Rate(a,.91f+.12f*(member%4)+.45f*a.Response);break;}
        case Kind::Dolphin:{
            constexpr double Cycle=42.,Flight=1.10,Recovery=.90,Approach=2.50,BreachAngle=.86;
            constexpr double LaunchSpeed=540.,Gravity=980.,DragTime=.28,SurfaceOffset=-45.,RiseTime=.60;
            const double flightRate=BreachAngle/Flight,cruiseTime=Cycle-Flight-Recovery-Approach;
            const double cruiseRate=(Tau-BreachAngle-.5*flightRate*(Recovery+Approach))/(cruiseTime+.5*(Recovery+Approach));
            const double approachStart=Cycle-Approach,approachAngle=.5*(flightRate+cruiseRate)*Approach;
            const double afterRecovery=BreachAngle+.5*(flightRate+cruiseRate)*Recovery;
            const double cycle=FMath::Fmod(t+ph,Cycle);double angle=0,angularRate=0,angularAccel=0,verticalSpeed=0,depth=-210.;
            if(cycle<Flight){
                angle=flightRate*cycle;angularRate=flightRate;
                depth=SurfaceOffset+LaunchSpeed*cycle-.5*Gravity*cycle*cycle;
                verticalSpeed=LaunchSpeed-Gravity*cycle;
            }else if(cycle<Flight+Recovery){
                const double u=cycle-Flight,drag=FMath::Exp(-u/DragTime);
                angularAccel=(cruiseRate-flightRate)/Recovery;angularRate=flightRate+angularAccel*u;
                angle=BreachAngle+flightRate*u+.5*angularAccel*u*u;
                depth=SurfaceOffset+(LaunchSpeed-Gravity*Flight)*DragTime*(1.-drag);
                verticalSpeed=(LaunchSpeed-Gravity*Flight)*drag;
            }else if(cycle<approachStart){
                const double u=cycle-(Flight+Recovery);
                angle=afterRecovery+cruiseRate*u;angularRate=cruiseRate;
                depth=SurfaceOffset+(LaunchSpeed-Gravity*Flight)*DragTime*(1.-FMath::Exp(-Recovery/DragTime));
            }else{
                const double u=cycle-approachStart;angularAccel=(flightRate-cruiseRate)/Approach;
                angularRate=cruiseRate+angularAccel*u;
                angle=Tau-approachAngle+cruiseRate*u+.5*angularAccel*u*u;
                if(u<Approach-RiseTime)depth=-210.;
                else{
                    const double q=(u-(Approach-RiseTime))/RiseTime,q2=q*q,q3=q2*q;
                    const double h00=2*q3-3*q2+1,h01=-2*q3+3*q2,h11=q3-q2;
                    const double dh00=6*q2-6*q,dh01=-6*q2+6*q,dh11=3*q2-2*q;
                    depth=h00*(-210.)+h01*SurfaceOffset+h11*(RiseTime*LaunchSpeed);
                    verticalSpeed=(dh00*(-210.)+dh01*SurfaceOffset+dh11*(RiseTime*LaunchSpeed))/RiseTime;
                }
            }
            constexpr double RadiusX=850.,RadiusY=1000.;
            const FVector centre(1450,1040,0);
            const double x=centre.X+RadiusX*FMath::Cos(angle),y=centre.Y+RadiusY*FMath::Sin(angle);
            const double surface=TideSea::Height(x,y,HabitatWorld->GetTimeSeconds());
            p=FVector(x,y,surface+depth);
            dir=FVector(-RadiusX*FMath::Sin(angle)*angularRate,RadiusY*FMath::Cos(angle)*angularRate,verticalSpeed);
            const FVector velocity2(dir.X,dir.Y,0);
            const FVector acceleration2(-RadiusX*FMath::Cos(angle)*angularRate*angularRate-RadiusX*FMath::Sin(angle)*angularAccel,
                                         -RadiusY*FMath::Sin(angle)*angularRate*angularRate+RadiusY*FMath::Cos(angle)*angularAccel,0);
            const double turn=FVector::CrossProduct(velocity2,acceleration2).Z;
            const double bank=FMath::Clamp(FMath::Atan2(turn,FMath::Max(1.,velocity2.Size()*Gravity)),-.52,.52);
            up=FQuat(dir.GetSafeNormal(),bank).RotateVector(FVector::UpVector);
            Rate(a,FMath::Clamp(.85f+float(velocity2.Size()/850.)*.78f,.9f,1.65f));break;}
        }
        KeepInWaterColumn(a,p,dir,dt,HabitatWorld);
        Move(a,p,dir,up,dt);
    }
}
