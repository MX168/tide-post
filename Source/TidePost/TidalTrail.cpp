#include "WreckInvestigation.h"
#include "Observatory.h"
#include "PostHandbook.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/StaticMeshActor.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Styling/CoreStyle.h"

namespace {
constexpr int DropCount=16;
constexpr int Practice=100,Feed=101,Stamp=102,Page=120;
bool VisibleFrom(UWorld* world,const AActor* diver,const FVector& eye,const FVector& point,const AActor* object=nullptr){
    FHitResult hit;FCollisionQueryParams q(SCENE_QUERY_STAT(TideWakeSight),true,diver);
    if(object)q.AddIgnoredActor(object);
    return !world->LineTraceSingleByChannel(hit,eye,point,ECC_GameTraceChannel1,q)||hit.Distance+2.5f>=FVector::Distance(eye,point);
}
}
void UWreckInvestigation::BuildWayfinding(){
    auto* plane=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
    auto* glow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/TidePost/Wayfinding/M_WakeLight"));
    auto make=[&](FName name,int count,FLinearColor colour){
        auto* m=NewObject<UInstancedStaticMeshComponent>(Diver,name);m->SetMobility(EComponentMobility::Movable);
        m->SetCollisionEnabled(ECollisionEnabled::NoCollision);m->SetCanEverAffectNavigation(false);m->SetCastShadow(false);m->SetStaticMesh(plane);
        if(auto* dye=UMaterialInstanceDynamic::Create(glow,m)){dye->SetVectorParameterValue("Glow",colour);m->SetMaterial(0,dye);}
        m->RegisterComponent();Diver->AddInstanceComponent(m);
        for(int i=0;i<count;++i)m->AddInstance(FTransform(FQuat::Identity,FVector::ZeroVector,FVector::ZeroVector));
        m->SetVisibility(false);return m;
    };
    Wake=make(TEXT("TidalPassage"),DropCount*2+2,FLinearColor(.13f,1.72f,2.35f));
    Contacts=make(TEXT("RelicTouchPoints"),2,FLinearColor(2.1f,1.1f,.37f));
    GripLabel=NewObject<UWidgetComponent>(Diver,TEXT("RelicAction"));GripLabel->SetWidgetSpace(EWidgetSpace::World);
    GripLabel->SetCollisionEnabled(ECollisionEnabled::NoCollision);GripLabel->SetBlendMode(EWidgetBlendMode::Transparent);
    GripLabel->SetTwoSided(true);GripLabel->SetDrawSize({620,54});GripLabel->SetWorldScale3D(FVector(.067f));
    GripLabel->RegisterComponent();Diver->AddInstanceComponent(GripLabel);
    if(auto* glass=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/TidePost/WreckCase/M_FieldNotesGlass")))GripLabel->SetMaterial(0,glass);
    auto font=FSlateFontInfo(FPaths::EngineContentDir()/TEXT("Slate/Fonts/DroidSansFallback.ttf"),25);
    GripLabel->SetSlateWidget(SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
        [SNew(SBorder).Padding(FMargin(10,2)).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(.015f,.030f,.034f,.83f))[SAssignNew(ActionText,STextBlock).Font(font)
        .ColorAndOpacity(FLinearColor(1,.86f,.60f)).ShadowOffset(FVector2D(2,2)).ShadowColorAndOpacity(FLinearColor(0,0,0,1))]]);
    GripLabel->SetVisibility(false);
}
void UWreckInvestigation::HideCues(){
    if(Wake)Wake->SetVisibility(false);if(Contacts)Contacts->SetVisibility(false);if(GripLabel)GripLabel->SetVisibility(false);
    VisibleDrops=0;ContactObject=INDEX_NONE;PlanAt=0;
}
void UWreckInvestigation::PlanWake(){
    const FVector eye=Diver->Eye->GetComponentLocation();
    int target=INDEX_NONE,goal=0;FVector end=eye;const AActor* ignore=nullptr;
    const int phase=Diver->Log->Phase;
    if(Diver->Training>0){target=Practice;end=Diver->PracticePage->GetComponentLocation();}
    else if(phase==1||phase==3){target=phase==1?Feed:Stamp;end=phase==1?Diver->Local(95,0,126):Diver->Letter->GetComponentLocation();}
    else if(Journal->GuidedRoute==4){
        const int bits=Diver->Log->SoundingClues;
        if(!(bits&1)||(bits&4)){target=204;end=Diver->Sounding.Receiver;}
        else if(!(bits&2)){target=2;end=Point(2);ignore=Objects[2];goal=9;}
        else{target=205;goal=OuterNode;end=Diver->Sounding.Hollow;}
    }else if(phase==0&&Diver->Log->Night==5&&(Journal->GuidedRoute==0||Journal->GuidedRoute==3)&&Diver->HomecomingPage()!=INDEX_NONE){
        const int id=Diver->HomecomingPage();target=Page+id;end=Diver->Pages[id]->GetComponentLocation();
    }else if(!(Journal->Notes&32)&&Journal->GuidedRoute!=3&&Journal->GuidedRoute!=4){
        target=NextObject();
        if(!Objects.IsValidIndex(target)||!Objects[target])target=INDEX_NONE;
        else{
            end=Point(target);ignore=Objects[target];
            goal=target==0?0:target==1?5:target==2?9:target==static_cast<int>(EWreckObject::Letter)?22:11;
            // Finish at the lock body. Individual seals only respond to deliberate inspection.
            if(!Journal->Unlocked&&goal==11)end=(Point(3)+Point(5))*.5+FVector(0,0,10);
        }
    }else if(Journal->GuidedRoute==1&&Signed()){
        target=0;end=Point(0);ignore=Objects[0];
    }else if(Journal->GuidedRoute==2&&Signed()){
        target=OptionalStop()!=INDEX_NONE?OptionalStop():ShellStop;
        if(target==8||target==9){end=Point(target);ignore=Objects[target];goal=target==8?9:5;}
        else{goal=target==ShellStop?ShellNode:target==ArchStop?ArchNode:OuterNode;end=ReefPoint(target);}
    }else if(phase==2&&Journal->GuidedRoute==3){target=206;end=Diver->Letter->GetComponentLocation();}
    else if(phase==0){
        double best=DBL_MAX;
        for(int i:Diver->Log->Active){
            if(!Diver->Pages.IsValidIndex(i)||Diver->Log->Health[i]<=0||Diver->Log->Frozen.Contains(i)||Diver->Log->Full.Contains(i))continue;
            const FVector p=Diver->Pages[i]->GetComponentLocation();const double dist=FVector::DistSquared(eye,p);
            if(dist<best){best=dist;target=Page+i;end=p;}
        }
    }
    const FVector local=FRotator(0,-76,0).UnrotateVector(eye-FVector(1550,-920,0));
    WakeDepth=local.Y< -245?38.f:15.f;
    FHitResult floor;FCollisionQueryParams q(SCENE_QUERY_STAT(TideWakeFloor),true,Diver);
    if(GetWorld()->LineTraceSingleByChannel(floor,eye,eye-FVector(0,0,WakeDepth+6),ECC_GameTraceChannel1,q))
        WakeDepth=FMath::Clamp(float(floor.Distance)-6,0.f,WakeDepth);
    WakeTarget=target;HaveNext=HaveFollowing=false;if(target==INDEX_NONE)return;
    auto nearEnd=[&](const FVector& from){
        return FVector::DistSquared(from,end)<155.*155.&&VisibleFrom(GetWorld(),Diver,from,end,ignore);
    };
    if(nearEnd(eye)||((target>=Page&&target<Page+16||target==204||target==205||target==206)&&VisibleFrom(GetWorld(),Diver,eye,end,ignore))){NextWake=end;HaveNext=true;return;}
    NextWake=RouteStep(eye,goal);
    if(NextWake.Equals(eye,4)&&target<Practice&&!nearEnd(eye)){
        // A box rim or a desk may hide an item even after the cabin has been reached.
        // Look for a nearby, physically reachable reading position above the object.
        FCollisionQueryParams query(SCENE_QUERY_STAT(TideReadPosition),true,Diver);
        double best=DBL_MAX;
        for(float height:{42.f,66.f})for(int k=0;k<8;++k){
            const float angle=k*PI*.25f;const FVector view=end+FVector(56*FMath::Cos(angle),56*FMath::Sin(angle),height);
            const double distance=FVector::DistSquared(eye,view);
            if(distance<36||distance>=best||FindTarget(view,(end-view).GetSafeNormal(),145,.06f)!=target)continue;
            if(GetWorld()->SweepTestByChannel(eye,view,FQuat::Identity,ECC_GameTraceChannel1,FCollisionShape::MakeSphere(20),query))continue;
            best=distance;NextWake=view;
        }
    }
    if(NextWake.Equals(eye,4)){
        if(FVector::Dist(eye,RouteNodes[goal])<60&&VisibleFrom(GetWorld(),Diver,eye,end,ignore)){NextWake=end;HaveNext=true;}
        return;
    }
    HaveNext=true;
    if(nearEnd(NextWake))FollowingWake=end;
    else FollowingWake=RouteStep(NextWake,goal);
    HaveFollowing=!FollowingWake.Equals(NextWake,6);
}
void UWreckInvestigation::DrawWake(){
    VisibleDrops=0;GuideInView=false;
    if(!HaveNext||(Diver->ReducedHints&&RecallLeft<=0)){Wake->SetVisibility(false);return;}
    const FVector eye=Diver->Eye->GetComponentLocation(),first=NextWake-eye,second=FollowingWake-NextWake;
    const double a=first.Size(),b=HaveFollowing?second.Size():0,length=FMath::Min(620.,a+b);
    const FVector dir=first.GetSafeNormal(),other=second.GetSafeNormal(),right=Diver->Eye->GetRightVector();
    if(!HaveFollowing&&length<64&&FVector::DotProduct(dir,Diver->Eye->GetForwardVector())>.80){Wake->SetVisibility(false);return;}
    auto dot=[&](int index,const FVector& p,float span){
        const FQuat billboard=FRotationMatrix::MakeFromZ((eye-p).GetSafeNormal()).ToQuat();
        Wake->UpdateInstanceTransform(index,FTransform(billboard,p,FVector(span*.01f)),false,false,true);
    };
    const bool recall=RecallLeft>0;
    const double spacing=FMath::Clamp(length/8.0,11.,43.);
    const double drift=FMath::Fmod(Time*19.,spacing);
    FVector previous=eye;
    for(int i=0;i<DropCount;++i){
        const double s=30+drift+i*spacing;
        if(s>length-5){dot(i,eye,0);dot(DropCount+2+i,eye,0);continue;}
        const FVector tangent=s<=a?dir:other;
        FVector pos=s<=a?eye+dir*s:NextWake+other*(s-a);
        const double taper=FMath::Clamp((length-s)/28.,0.,1.);
        const FVector cross=FVector::CrossProduct(tangent,FVector::UpVector).GetSafeNormal();
        pos+=(cross*(WakeDepth*.34+6.*FMath::Sin(Time*.68+s*.021))+FVector(0,0,-WakeDepth+3.8*FMath::Cos(Time*.60+s*.030)))*taper;
        const float wave=.5f+.5f*FMath::Cos(s*.043f-Time*2.25f);
        const float fade=FMath::Clamp(float((s-20.)/14.),0.f,1.f)*FMath::Clamp(float((length-s)/14.),0.f,1.f);
        dot(i,pos,(2.4f+float(s)*.012f)*(1.f+.8f*wave)*(recall?1.32f:1.f)*fade);++VisibleDrops;
        if(!GuideInView&&Diver->Aimed(pos,37)&&VisibleFrom(GetWorld(),Diver,eye,pos))GuideInView=true;
        // A short streak leads into every other bloom. The negative space leaves the wreck visible.
        const FVector middle=FMath::Lerp(previous,pos,.60),normal=(eye-middle).GetSafeNormal();
        const FVector along=FVector::VectorPlaneProject(pos-previous,normal);
        if(i>0&&i%2==1&&along.Size()>1.6){
            const FQuat orientation=FRotationMatrix::MakeFromXZ(along,normal).ToQuat();
            const float span=FMath::Min(23.f,float(along.Size())*.95f);
            Wake->UpdateInstanceTransform(DropCount+2+i,FTransform(orientation,middle,FVector(.01f*span,.009f*(1.f+s*.004f),.01f)),false,false,true);
        }else dot(DropCount+2+i,eye,0);
        previous=pos;
    }
    // A pair at the side of the field of view tells a turned-around swimmer which way to look.
    const FVector facing=Diver->Eye->GetForwardVector(),up=Diver->Eye->GetUpVector();
    const bool side=FVector::DotProduct(dir,facing)<.49&&length>73;
    if(side){
        FVector2D bearing(FVector::DotProduct(dir,right),FVector::DotProduct(dir,up));
        if(bearing.SizeSquared()<.01)bearing={1,0};bearing.Normalize();
        const FVector sideAxis=right*bearing.X+up*bearing.Y;
        const FVector p=eye+facing*58+sideAxis*31;
        if(VisibleFrom(GetWorld(),Diver,eye,p)){dot(DropCount,p,4.3f);dot(DropCount+1,p+sideAxis*3.5,2.7f);VisibleDrops+=2;GuideInView=true;}
        else {dot(DropCount,eye,0);dot(DropCount+1,eye,0);}
    }else {dot(DropCount,eye,0);dot(DropCount+1,eye,0);}
    Wake->MarkRenderStateDirty();Wake->SetVisibility(VisibleDrops>0);
}
void UWreckInvestigation::DrawContact(){
    FVector origin,aim;AimRay(origin,aim);
    const FVector eye=Diver->Eye->GetComponentLocation();
    const int candidate=HoldingRelic()?HeldRelic:Hovered!=INDEX_NONE?Hovered:FindTarget(origin,aim,178,.17f);
    if(candidate==INDEX_NONE||CardVisible()||Diver->Training>0){
        Contacts->SetVisibility(false);GripLabel->SetVisibility(false);ContactObject=INDEX_NONE;return;
    }
    const bool portable=Portable(candidate),held=HoldingRelic();
    const FVector p=ContactPoint(candidate),toEye=(eye-p).GetSafeNormal(),right=Diver->Eye->GetRightVector(),up=Diver->Eye->GetUpVector();
    const float cm=FVector::Dist(eye,p);const float radius=FMath::Clamp(cm*.027f,1.7f,4.f);
    for(int i=0;i<2;++i){
        const float size=(i&&!portable)||held?0:(1.23f+.17f*FMath::Sin(Time*3))*radius;
        const FVector mark=p+toEye*(candidate==8?6.5f:candidate==9?2.8f:1.8f)+right*((i?1.f:-1.f)*(portable?radius*.62f:0.f));
        Contacts->UpdateInstanceTransform(i,FTransform(FRotationMatrix::MakeFromZ(toEye).ToQuat(),mark,FVector(size*.01f)),false,false,true);
    }
    Contacts->MarkRenderStateDirty();Contacts->SetVisibility(!held&&(portable||cm>65));
    const bool pointed=candidate==Hovered||held;
    GripLabel->SetVisibility(pointed);
    if(!pointed){ContactObject=INDEX_NONE;return;}
    const bool vr=UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled();
    const char* key=held?(HoldSource==EHoldSource::Mouse?"TurnPC":"TurnXR"):Diver->HandValid?(portable?"GripHand":"InspectHand"):vr?(portable?"GripXR":"InspectXR"):(portable?"GripPC":"InspectPC");
    const FString label=Diver->Cue(FName(UTF8_TO_TCHAR(key)));
    if(ActionText->GetText().ToString()!=label)ActionText->SetText(FText::FromString(label));
    ContactObject=candidate;
    const auto bounds=Objects[candidate]->GetStaticMeshComponent()->Bounds;
    const double bottom=FVector::DotProduct(p-bounds.Origin,up)+FVector::DotProduct(up.GetAbs(),bounds.BoxExtent);
    FVector labelPos=p+toEye*FMath::Clamp(cm*.12f,4.f,14.f)-up*FMath::Max(7.,bottom+3.8);
    const FVector forward=Diver->Eye->GetForwardVector();
    float scale=FMath::Clamp(cm*.00088f,.064f,.133f);
    if(held&&HoldSource==EHoldSource::Mouse){
        // The object rotates independently of its instructions. A screen-space anchor also works in ultrawide windows.
        FVector direction=(forward-up*.20).GetSafeNormal();
        if(auto* pc=Cast<APlayerController>(Diver->GetController())){
            int32 width=0,height=0;pc->GetViewportSize(width,height);FVector rayOrigin,ray;
            if(width>0&&height>0&&pc->DeprojectScreenPositionToWorld(width*.5f,height*.82f,rayOrigin,ray))direction=ray;
        }
        labelPos=eye+direction*54.f;scale=.047f;
    }else if(held){
        const FVector offset=labelPos-eye;const double depth=FVector::DotProduct(offset,forward);
        if(depth<12||FVector::DotProduct((p-eye).GetSafeNormal(),forward)<.50){GripLabel->SetVisibility(false);return;}
        labelPos=eye+forward*depth+right*FMath::Clamp(FVector::DotProduct(offset,right),-.44*depth,.44*depth)
            +up*FMath::Clamp(FVector::DotProduct(offset,up),-.25*depth,.25*depth);
        scale=FMath::Clamp(float(depth)*.0008f,.027f,.11f);
    }
    GripLabel->SetWorldLocation(labelPos);
    GripLabel->SetWorldRotation(FRotationMatrix::MakeFromXZ(held?-forward:eye-labelPos,up).Rotator());
    GripLabel->SetWorldScale3D(FVector(scale));
}
void UWreckInvestigation::StepWayfinding(){
    if(!Wake||!GripLabel)return;
    const float dt=FMath::Max(0.f,Time-LastGuideSample);LastGuideSample=Time;
    if((Diver->Training>0&&!Diver->PracticeReady())||Diver->HeadObstructed||Diver->Handbook->Page>=0||Diver->WristOpen||!Diver->OpenPanels.IsEmpty()||Diver->TrackingPaused){HideCues();return;}
    if(GuideInView&&VisibleDrops>0&&Wake->IsVisible()&&(ShowingHint||!CardVisible())&&!HoldingRelic()
        &&Diver->Log->Phase!=1&&Diver->Log->Phase!=3)RecallLeft=FMath::Max(0.f,RecallLeft-dt);
    if(Time<PaintAt)return;PaintAt=Time+1.f/30.f;
    if((!CardVisible()||ShowingHint)&&!HoldingRelic()){
        if(Time>=PlanAt){PlanAt=Time+.19f;PlanWake();}
        DrawWake();
    }else {Wake->SetVisibility(false);VisibleDrops=0;}
    DrawContact();
}
