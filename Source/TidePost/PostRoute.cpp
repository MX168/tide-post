#include "WreckInvestigation.h"
#include "Observatory.h"
#include "TideFilm.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace {
bool ClearWater(UWorld* world,const AActor* diver,const FVector& from,const FVector& to){
    FHitResult hit;
    FCollisionQueryParams query(SCENE_QUERY_STAT(TidePostRouteView),true,diver);
    return !world->LineTraceSingleByChannel(hit,from,to,ECC_GameTraceChannel1,query)||hit.Distance+3>=FVector::Distance(from,to);
}
FVector SkateLane(float u){
    // A single crossing in open water, across the view through the arch.
    const double s=FMath::Clamp(double(u),0.,1.);
    return FVector(-470+2170*s,1700+185*FMath::Sin(PI*s),174+91*FMath::Sin(PI*s)+24*s);
}
}

int UWreckInvestigation::EchoMarks() const {
    if(!Journal)return 0;
    return int(bool(Journal->Notes&8))+int(bool(Journal->Notes&16))+int(bool(Journal->Notes&32));
}
FString UWreckInvestigation::RouteChapter() const {
    if(!Journal||(!(Journal->Notes&1)&&!(Journal->Notes&6)))return TEXT("接班 · 无人签收");
    if(!(Journal->Notes&2))return TEXT("船首 · 值夜人的证词");
    if(!(Journal->Notes&4))return TEXT("上层 · 补全离港航程");
    if(!Journal->Unlocked)return TEXT("底舱 · 七号邮袋");
    if(!Journal->LetterRead)return TEXT("箱口 · 收件人阿澄");
    if(!(Journal->Notes&32))return TEXT("返航 · 第三扇窗");
    return TEXT("回执 · 家书已送达");
}
FString UWreckInvestigation::ShiftLead() const {
    const auto* log=Diver->Log.Get();
    if(log->Phase==4)return FString::Printf(TEXT("这班值夜已盖章。旧信留存 %.0f%%，亲自读过的字在本夜回执里。"),Diver->Rate());
    if(log->Phase==2)return TEXT("回观测台查看 MS-03 吐出的纸带。墨迹定形后，可以陪它等到出件。");
    if(log->Night==5&&log->FifthRevisited>=0)return TEXT("你认出的《")+Diver->Titles[log->FifthRevisited]+TEXT("》已记入值夜簿。其余残页仍可读。");
    if(log->Night==5){
        const int id=Diver->HomecomingPage();
        if(id>=0)return (log->OnceHeard.Contains(id)?TEXT("你曾听过《"):FString(TEXT("潮水送回《")))+Diver->Titles[id]+TEXT("》。顺着光点再读它一次。");
        return TEXT("潮水里已经没有可投递的旧页。神龛和灰印会分别进入最后的回执。");
    }
    if(log->Night>=3&&Diver->EchoTarget()==10)return TEXT("右侧水母在回应灰印。用一档灯，安静看它两秒，可以借听失去的话。");
    return TEXT("在观测台用一档灯看旧页两秒。绿环亮时承接，听见的文字才会进当夜回执。");
}
FString UWreckInvestigation::ReefEntry() const {
    if(!Journal||EchoMarks()==0)return TEXT("分信桌旁的小瓶里压着一张孩子的画。值夜人说，画上有个地方连海图都没取名字。");
    if(!(Journal->Notes&16))return TEXT("还有一件私物。回船首的一划铜牌，翻看分信桌旁的小瓶，找找孩子画了什么。");
    if(!(Journal->Notes&8))return TEXT("瓶肩的小贝旁有一道敲痕。上层两划铜牌旁，那只旧罗盘的盖里也刻过东西。");
    if(!(Journal->Notes&32))return TEXT("画上的敲痕与罗盘的两声对上了。先帮阿澄收下家书，留意签收桌下的声音。");
    if(!Journal->ShellAnswered)return TEXT("一、二、三。三声都齐了。游向码头外的石拱，在拱前左侧较低的礁肩找三孔小贝。靠近它，听一听。");
    if(!Journal->VeilPassed)return PassedArch?TEXT("拱的外侧突然安静了。出拱后顺着水道，看一会儿远处游过的鱼。"):TEXT("小贝合上了。按图里的方向，从石拱的低洞穿过去。");
    return TEXT("夹页末尾，阿澄画的三道小圈原来长在一对翼上。邮差把这片水域记作「回音湾」。");
}
int UWreckInvestigation::OptionalStop() const {
    if(!Journal||!(Journal->Notes&32)||Journal->VeilPassed)return INDEX_NONE;
    if(!(Journal->Notes&16))return int(EWreckObject::Bottle);
    if(!(Journal->Notes&8))return int(EWreckObject::Compass);
    if(!Journal->ShellAnswered)return ShellStop;
    return PassedArch?OuterStop:ArchStop;
}
FVector UWreckInvestigation::ReefPoint(int stop) const {
    if(stop==ShellStop)return ShellPoint+FVector(0,0,3);
    return RouteNodes[stop==ArchStop?ArchNode:OuterNode];
}
void UWreckInvestigation::BuildPostRoute(){
    BellLimpet=Diver->Creature(TEXT("BellLimpet"));VeilSkate=Diver->Creature(TEXT("VeilSkate"));
    BellInk=BellLimpet->CreateDynamicMaterialInstance(0);
    BellIdle=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/TidePost/Life/BellLimpet/AN_BellLimpet"));
    BellFold=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/TidePost/Life/BellLimpet/AN_BellLimpet_Touch"));
    BellLimpet->SetVisibility(false);VeilSkate->SetVisibility(false);
    VeilSkate->SetWorldLocation(SkateLane(0));
    for(TActorIterator<AStaticMeshActor> it(GetWorld());it;++it){
        if(!it->ActorHasTag(TEXT("GardenSite3"))||!it->ActorHasTag(TEXT("GardenSubstrate")))continue;
        auto* rock=it->GetStaticMeshComponent();
        const auto b=rock->Bounds;const FCollisionQueryParams q(SCENE_QUERY_STAT(TideBellFoot),true,Diver);
        for(const FVector2D& offset:{FVector2D(-.28,-.40),FVector2D(.29,-.45),FVector2D(0,-.32),FVector2D(0,0)}){
            const FVector xy=b.Origin+FVector(b.BoxExtent.X*offset.X,b.BoxExtent.Y*offset.Y,0);
            const FVector lift(0,0,b.BoxExtent.Z+30);
            FHitResult hit;
            if(!rock->LineTraceComponent(hit,xy+lift,xy-lift,q)||hit.ImpactNormal.Z<.56)continue;
            BellRock=rock;ShellPoint=hit.ImpactPoint+hit.ImpactNormal*.16;
            const auto forward=FVector::VectorPlaneProject(FVector(.15,-1.,0),hit.ImpactNormal).GetSafeNormal();
            BellLimpet->SetWorldLocationAndRotation(ShellPoint,FRotationMatrix::MakeFromXZ(forward,hit.ImpactNormal).ToQuat());
            BellLimpet->SetVisibility(EchoMarks()>0);break;
        }
        break;
    }
    ensureMsgf(BellRock,TEXT("Seven post route has no stable reef shoulder"));
}
bool UWreckInvestigation::InspectShell(const FVector& origin,const FVector& direction,float range){
    if(!BellRock||!BellLimpet->IsVisible())return false;
    const FVector point=ShellPoint+BellLimpet->GetUpVector()*4,delta=point-origin;
    const double along=delta|direction;
    if(along<0||delta.Size()>range||(delta-direction*along).Size()>8.+along*.055||!ClearWater(GetWorld(),Diver,origin,point))return false;
    if(Journal->ShellAnswered){
        Show(0,TEXT("礁肩上的空响"),ReefEntry(),TEXT("随信夹页已更新"),7.f);return true;
    }
    if(EchoMarks()<3){
        Show(0,TEXT("缄铃螺"),TEXT("壳上的三个小孔，亮了几个又暗下去。它像在等人把一串声音补完。"),ReefEntry(),8.f);return true;
    }
    Journal->ShellAnswered=true;Persist();PlanAt=0;
    if(BellInk)BellInk->SetScalarParameterValue(TEXT("Reply"),1.4f);
    if(BellFold){BellLimpet->PlayAnimation(BellFold,false);ShellFoldLeft=BellFold->GetPlayLength();}
    Diver->SoundAt(TEXT("Bell"),point,false,.30f);
    Show(0,TEXT("缄铃螺  /  回声"),TEXT("指尖还没碰到，软边就缩回壳下。先前分散的三声从石拱另一侧一齐响起。"),TEXT("穿过矮石拱，再看看外侧的水。"),8.f);
    return true;
}
void UWreckInvestigation::MoveFauna(float dt){
    if(!Journal)return;
    StepPilots(dt);StepPostRoute(dt);
}
void UWreckInvestigation::StepPostRoute(float dt){
    if(!BellRock||!VeilSkate)return;
    const FVector eye=Diver->Eye->GetComponentLocation();
    const int marks=EchoMarks();
    if(LitMarks!=marks){
        LitMarks=marks;BellLimpet->SetVisibility(marks>0);
        if(BellInk)BellInk->SetScalarParameterValue(TEXT("Reply"),.22f+.19f*marks);
    }
    if(ShellFoldLeft>0){
        ShellFoldLeft-=dt;
        if(ShellFoldLeft<=0&&BellIdle){BellLimpet->PlayAnimation(BellIdle,true);if(BellInk)BellInk->SetScalarParameterValue(TEXT("Reply"),.78f);}
    }
    if(VeilAge>=0){
        VeilAge+=dt;
        if(VeilAge>=4.2f){VeilSkate->SetVisibility(false);VeilAge=-1;return;}
        const float u=VeilAge/4.2f;
        const FVector point=SkateLane(u),tangent=SkateLane(u+.001f)-SkateLane(u-.001f);
        const float bank=-67.f*FMath::Pow(FMath::Sin(u*PI),3.f)+9.f*FMath::Sin(u*2.f*PI);
        FRotator turn=tangent.Rotation();turn.Roll=bank;
        VeilSkate->SetWorldLocationAndRotation(point,turn);
        // Local fish use their existing shelter, sprint and recovery behaviours.
        for(auto& fish:Diver->GardenFish){
            const float proximity=1.f-float(FVector::Dist(fish.Mesh->GetComponentLocation(),point))/460.f;
            if(proximity>0)fish.Alarm=FMath::Max(fish.Alarm,FMath::SmoothStep(0.f,.78f,proximity));
        }
        return;
    }
    if(Diver->Film->Active()||Diver->Training>0)return;
    if(!Journal->ShellAnswered){
        if(EchoMarks()>=2&&FVector::DistSquared(eye,ShellPoint)<180.*180.&&!ShellHeard&&ClearWater(GetWorld(),Diver,eye,ShellPoint+FVector(0,0,5))){
            ShellHeard=true;Diver->SoundAt(TEXT("Dial"),ShellPoint,false,.24f);
        }
        return;
    }
    if(Journal->VeilPassed||CardVisible()||RouteNodes.Num()<=OuterNode)return;
    const FVector throat=RouteNodes[ArchNode],exit=RouteNodes[OuterNode];
    if(!PassedArch){
        if(FMath::Abs(eye.X-throat.X)<86&&FMath::Abs(eye.Y-throat.Y)<85&&FMath::Abs(eye.Z-throat.Z)<62){
            PassedArch=true;PlanAt=0;VeilSkate->PrestreamTextures(15.f,false);
        }
        return;
    }
    const FVector glimpse=SkateLane(.49f),to=(glimpse-eye).GetSafeNormal();
    const bool watching=FVector::DistSquared(eye,exit)<172.*172.&&eye.Y>throat.Y+106&&
        (Diver->Eye->GetForwardVector()|to)>.75&&ClearWater(GetWorld(),Diver,eye,glimpse);
    LookTime=watching?LookTime+dt:0;
    if(LookTime<.40f)return;
    Journal->VeilPassed=true;Persist();PlanAt=0;
    VeilAge=0;VeilSkate->SetWorldLocationAndRotation(SkateLane(0),(SkateLane(.01f)-SkateLane(0)).Rotation());
    VeilSkate->SetPosition(0,false);VeilSkate->SetPlayRate(1.18f);VeilSkate->SetVisibility(true);
    Diver->SoundAt(TEXT("AbyssBreath"),glimpse,true,.41f);
}
