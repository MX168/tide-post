#include "Observatory.h"
#include "TidePanel.h"
#include "TideFilm.h"
#include "WreckInvestigation.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "HeadMountedDisplayTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundAttenuation.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/CommandLine.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Layout/SBorder.h"
#include "Styling/CoreStyle.h"

namespace {
constexpr int PracticeId=16;
const TCHAR* Modes[]={TEXT("轻推"),TEXT("瞬移"),TEXT("坐姿")};
const int Memories[]={0,4,14};
}
void ATideObserver::MakeReview(){
    auto* plane=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
    auto sheet=[this,plane](const TCHAR* path){
        auto* c=NewObject<UStaticMeshComponent>(this);c->SetupAttachment(RootComponent);
        c->SetAbsolute(true,true,true);c->SetStaticMesh(plane);c->SetCastShadow(false);
        c->SetCollisionEnabled(ECollisionEnabled::NoCollision);c->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,path));
        c->RegisterComponent();AddInstanceComponent(c);c->SetVisibility(false);return c;
    };
    for(int i=0;i<=PracticeId;++i){
        auto* c=sheet(TEXT("/Game/TidePost/Impressions/M_StateRing.M_StateRing"));
        Rings.Add(c);RingInk.Add(c->CreateDynamicMaterialInstance(0));
    }
    Impression=sheet(TEXT("/Game/TidePost/Impressions/M_Memory.M_Memory"));
    ImpressionInk=Impression->CreateDynamicMaterialInstance(0);
    PracticePage=Model(TEXT("Record"),FVector(83,0,115));
    auto* m=PracticePage->CreateDynamicMaterialInstance(0);
    if(m)m->SetTextureParameterValue(TEXT("Print"),LoadObject<UTexture2D>(nullptr,TEXT("/Game/TidePost/Impressions/T_Practice.T_Practice")));
    PracticePage->SetVisibility(false);
    NearSound=NewObject<USoundAttenuation>(this);FarSound=NewObject<USoundAttenuation>(this);
    for(auto* a:{NearSound.Get(),FarSound.Get()}){
        auto& atten=a->Attenuation;atten.bSpatialize=true;atten.bAttenuate=true;
        atten.DistanceAlgorithm=EAttenuationDistanceModel::NaturalSound;
        atten.AttenuationShapeExtents=FVector(a==FarSound?210:35,0,0);
        atten.FalloffDistance=a==FarSound?3300:640;
    }
    MakeCaption();ReviewPanels(0);
}
void ATideObserver::MakeCaption(){
    Caption=NewObject<UWidgetComponent>(this);Caption->SetupAttachment(RootComponent);
    Caption->SetWidgetSpace(EWidgetSpace::World);Caption->SetDrawSize({840,166});Caption->SetTwoSided(true);
    Caption->SetBlendMode(EWidgetBlendMode::Transparent);Caption->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Caption->RegisterComponent();AddInstanceComponent(Caption);
    Caption->SetSlateWidget(SNew(SOverlay)+SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
        [SNew(SBorder).Padding(FMargin(11,4)).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .BorderBackgroundColor(FLinearColor(.013f,.027f,.043f,.69f))[SAssignNew(CaptionText,STextBlock)
        .Font(FSlateFontInfo(FPaths::EngineContentDir()/TEXT("Slate/Fonts/DroidSansFallback.ttf"),32))
        .Justification(ETextJustify::Center).WrapTextAt(810).ColorAndOpacity(FLinearColor(.87,.93,.91))
        .ShadowOffset(FVector2D(2,2)).ShadowColorAndOpacity(FLinearColor(.008,.018,.03,1))]]);
    Caption->SetTintColorAndOpacity(FLinearColor(2.8f,2.8f,2.8f,1));Caption->SetVisibility(false);
}
void ATideObserver::SoundAt(const TCHAR* name,const FVector& place,bool far,float volume){
    if(auto s=Sounds.Find(name);s&&*s)UGameplayStatics::PlaySoundAtLocation(this,*s,place,FRotator::ZeroRotator,volume,1,0,far?FarSound:NearSound);
}
void ATideObserver::TutorialEnd(){
    Log->TutorialPending=false;Log->TutorialSteps=PracticeBits;Training=0;SkipConfirmUntil=-1;PracticePage->SetVisibility(false);Rings[PracticeId]->SetVisibility(false);
    PendingGrip=Held=Focus=-1;Gripping=FullCharge=TriggerDown=false;
    const FVector swimmer=GetActorLocation();StartNight();
    if(Log->Comfort!=2){SetActorLocation(swimmer);Save();}
    Tell(Cue("WakeStart"),7);
}
void ATideObserver::ToggleHints(){if(Film->Active())return;ReducedHints=!ReducedHints;Log->RayHints=!ReducedHints;Tell(Cue(ReducedHints?"WakeOff":"WakeOn"),4);Save();}
void ATideObserver::ToggleWrist(){if(Film->Active())return;
    if(!OpenPanels.IsEmpty()){OpenPanels.Reset();WristOpen=false;}
    else WristOpen=!WristOpen;
    ReviewPanels(0);
}
void ATideObserver::TogglePanel(int32 i){if(Film->Active())return;
    if(!Frames.IsValidIndex(i))return;
    if(OpenPanels.Contains(i)){OpenPanels.Remove(i);Sound(TEXT("Panel"));return;}

    const float side=OpenPanels.Num()?-1.f:1.f;
    const FVector point=Eye->GetComponentLocation()+Eye->GetForwardVector()*90+Eye->GetRightVector()*side*27-Eye->GetUpVector()*16;
    auto* f=Frames[i].Get();f->SetWorldLocation(point);f->SetWorldRotation((point-Eye->GetComponentLocation()).Rotation());
    f->SetRelativeScale3D(FVector(1));Windows->Open(OpenPanels,i);Sound(TEXT("Panel"));WristOpen=false;PanelTime=0;
}
void ATideObserver::ReviewPanels(float dt){
    const FVector eye=Eye->GetComponentLocation();
    const FRotator yaw(0,Eye->GetComponentRotation().Yaw,0);
    FVector wrist=eye+yaw.RotateVector(FVector(38,-22,-27));
    bool lifted=false;
    if(UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled()){
        FXRMotionControllerState hand;
        UHeadMountedDisplayFunctionLibrary::GetMotionControllerState(this,EXRSpaceType::UnrealWorldSpace,EControllerHand::Left,EXRControllerPoseType::Grip,hand);
        if(hand.bValid&&hand.TrackingStatus==ETrackingStatus::Tracked){
            wrist=hand.ControllerLocation+FVector(0,0,6);lifted=Aimed(wrist,23)&&FVector::Dist(eye,wrist)<67;
        }else{
            FXRHandTrackingState left;UHeadMountedDisplayFunctionLibrary::GetHandTrackingState(this,EXRSpaceType::UnrealWorldSpace,EControllerHand::Left,left);
            if(left.bValid&&left.HandKeyLocations.IsValidIndex(int(EHandKeypoint::Wrist))){wrist=left.HandKeyLocations[int(EHandKeypoint::Wrist)];lifted=Aimed(wrist,23)&&FVector::Dist(eye,wrist)<67;}
        }
    }
    const bool show=WristOpen||lifted||(FVector::DistSquared2D(GetActorLocation(),FVector::ZeroVector)<210.f*210.f && Eye->GetComponentRotation().Pitch < -27.f);
    for(int i=0;i<Frames.Num();++i){
        auto* f=Frames[i].Get();const bool open=OpenPanels.Contains(i),visible=open||show;
        const bool fading=open&&SwimVelocity.Size()>75&&!Aimed(f->GetComponentLocation(),16);
        f->SetVisibility(visible&&!fading);Screens[i]->SetVisibility(visible);
        Screens[i]->SetTintColorAndOpacity(FLinearColor(1,1,1,fading?Windows->MovingOpacity:1.f));
        if(!open){
            f->SetRelativeScale3D(FVector(.30f));FVector p=wrist+yaw.RotateVector(FVector(0,(i-1)*14.f,0));
            f->SetWorldLocation(p);f->SetWorldRotation((p-eye).Rotation());
        }
        if(i==2&&Labels.IsValidIndex(2)&&open)Labels[2]->SetText(FText::FromString(FString::Printf(TEXT("近礁巡游 · %s\n气泡 %.0f / 120\n印章 %d / 4  ·  最长陪伴 %d 夜\n%s"),Modes[FMath::Clamp(Log->Comfort,0,2)],Log->Bubbles,FMath::CountBits(uint32(Log->Stamps&15)),Log->Best,*Investigation->ArchiveLine())));
    }
}
float ATideObserver::Retention(bool includeCurrent)const{
    float total=0;for(float r:Log->Rates)total+=r;
    int nights=Log->Rates.Num();
    if(includeCurrent&&nights<Log->Night){total+=Rate();++nights;}
    // A reply preserves one line, worth five percentage points on the five-night average.
    return nights?FMath::Clamp((total+(Log->ReplyId>=0?25.f:0.f))/nights,0.f,100.f):100.f;
}
void ATideObserver::ReturnLetter(){if(Film->Active())return;
    if(Training>0||!Log||Log->ReplyId>=0||Level()<3||Log->Lost.IsEmpty()||(Log->Night==5&&Log->Phase==4))return;
    Log->ReplyId=Log->Lost.Last();PrintMemory(Log->ReplyId,TEXT("回信 · ")+Stories[Log->ReplyId]);
    Save();RefreshPanels();
}
void ATideObserver::MarkShallows(){
    for(int id:Log->Active)if(Log->Health[id]>0&&!Log->Heard.Contains(id)&&!Log->Frozen.Contains(id))Log->Shallows.AddUnique(id);
}
void ATideObserver::RestoreShallows(){
    if(Log->Night==5){Log->Shallows.Reset();return;}
    float chance=.5f;GConfig->GetFloat(TEXT("TidePost.Exploration"),TEXT("ShallowReturnChance"),chance,GGameIni);
    FRandomStream rng(++Log->Seed);
    for(int i=Log->Shallows.Num()-1;i>=0;--i){
        const int id=Log->Shallows[i];
        if(rng.FRand()<FMath::Clamp(chance,0.f,1.f)){Log->Active.AddUnique(id);Log->Shallows.RemoveAt(i);}
    }
}
void ATideObserver::PrintMemory(int id,const FString& words){
    if(!Stories.IsValidIndex(id))return;
    Printing=words;PrintAge=0;PrintCount=0;LastPrint=id;MemoryId=-1;
    MemoryPosition=Pages[id]->GetComponentLocation()+FVector(2,0,22);
    for(int n:Memories)if(id==n){MemoryId=id;break;}
    if(MemoryId>=0&&ImpressionInk){
        const FString name=FString::Printf(TEXT("/Game/TidePost/Impressions/T_Memory_%02d"),id+1);
        ImpressionInk->SetTextureParameterValue(TEXT("Memory"),LoadObject<UTexture2D>(nullptr,*name));
    }
    MemoryAge=0;Tell(Titles[id],FMath::Max(7.f,words.Len()*.105f+3.f));
}
void ATideObserver::SettleGrip(float amount){
    if(Training>0||Held==PracticeId){SafetyFlash=.7f;return;}
    if(!Log->Health.IsValidIndex(Held)||Held<0||Log->Health[Held]<=0)return;
    Log->Health[Held]=FMath::Max(0.f,Log->Health[Held]-amount);
    DustOrigin=Pages[Held]->GetComponentLocation();DustAge=0;SoundAt(TEXT("Paper"),DustOrigin);
    if(Log->Health[Held]<=0)StormLoss(Held);
    Save();
}
void ATideObserver::TickGrip(float dt){
    if(PendingGrip>=0){
        GripWarning+=dt;
        if(GripWarning<.20f)return;
        Held=PendingGrip;PendingGrip=-1;Gripping=true;GripAge=0;FullCharge=false;
        if(auto* pc=Cast<APlayerController>(GetController()))pc->SetHapticsByValue(0,0,EControllerHand::Right);
        return;
    }
    if(!Gripping)return;
    GripAge+=dt;
    if(GripAge>=1.5f&&!FullCharge){FullCharge=true;SettleGrip(InkHeldGrip);}
}
void ATideObserver::ReviewTick(float dt){
    if(!PracticePage||!Caption)return;
    TickGrip(dt);
    const FVector eye=Eye->GetComponentLocation();
    if(Training>0){
        if(!PracticeReady()){
            PracticePage->SetVisibility(false);Rings[PracticeId]->SetVisibility(false);Caption->SetVisibility(false);return;
        }
        const float was=Training;Training=FMath::Max(1.f,Training-dt);
        if(was>51&&Training<=51&&PracticeBits==0)Tell(Cue("Receive"),7);
        if(was>40&&Training<=40&&!(PracticeBits&2))Tell(Cue("Regret"),7);
        if(was>24&&Training<=24)Tell(Cue("Light"),7);
        if(Training<49&&(PracticeBits&31)==31){TutorialEnd();return;}
        FVector p=Local(82+4*FMath::Sin(Elapsed*.7f),5*FMath::Sin(Elapsed*.4f),120);
        if(FVector::DistSquared(p,eye)>135.f*135.f)p=eye+Eye->GetForwardVector()*82-Eye->GetUpVector()*8;
        PracticePage->SetWorldLocation(Gripping?(HandValid?HandPos:eye+Eye->GetForwardVector()*58):p);
        PracticePage->SetVisibility(true);Focus=PracticeId;
        if(auto* m=Cast<UMaterialInstanceDynamic>(PracticePage->GetMaterial(0))){m->SetScalarParameterValue(TEXT("PaperLight"),BeamAt(p));m->SetScalarParameterValue(TEXT("Integrity"),1-.65f*FMath::Clamp(SafetyFlash,0.f,1.f));}
        SafetyFlash=FMath::FInterpTo(SafetyFlash,Log->Lamp==2&&InkInLight(p)?1.f:0.f,dt,2.1f);
    }
    if(TriggerDown)HoldReceive(dt);
    for(int i=0;i<Rings.Num();++i){
        auto* paper=i==PracticeId?PracticePage.Get():Pages[i].Get();auto* ring=Rings[i].Get();
        bool nearby=FVector::DistSquared(eye,paper->GetComponentLocation())<230.f*230.f;
        const bool visible=paper->IsVisible()&&nearby&&(i==PracticeId||Log->Active.Contains(i))&&(i==ReceiveId||i==Focus||i==Held||i==PendingGrip||Aimed(paper->GetComponentLocation(),13));
        ring->SetVisibility(visible);if(!visible)continue;
        auto at=paper->GetComponentLocation();const bool warning=i==Held||i==PendingGrip;
        ring->SetWorldLocation(at+(eye-at).GetSafeNormal()*.9f-FVector(0,0,warning?0:7.5f));
        ring->SetWorldRotation(FRotationMatrix::MakeFromZ((eye-at).GetSafeNormal()).Rotator());ring->SetWorldScale3D(FVector(warning?.23f:.076f));
        if(RingInk[i])RingInk[i]->SetScalarParameterValue(TEXT("Alert"),(i==Held||i==PendingGrip)?2.f:((ReadyAtPress&&i==ReceiveId)||WillLand(i))?0.f:1.f);
    }
    if(Training<=0&&Log->Phase==0){
        for(int id:Log->Shallows)if(Pages.IsValidIndex(id)&&!Log->Active.Contains(id)&&Log->Health[id]>0){
            auto* p=Pages[id].Get();p->SetVisibility(true);p->SetWorldLocation(FVector(290+(id%4)*30,-68+(id/4)*24,20+2*FMath::Sin(Elapsed*.5f)));
            if(Aimed(p->GetComponentLocation(),5)&&FVector::Dist(eye,p->GetComponentLocation())<150&&Elapsed>ToastUntil)ReadStory(id);
        }
        if(Log->Night>=2&&Log->Night<=4&&Log->CrabNight!=Log->Night){
            if(CrabLead<=0&&Animals[0]->IsVisible()&&Aimed(Animals[0]->GetComponentLocation(),10)){
                CrabLead=.01f;if(!ReducedHints)Tell(TEXT("红钳指向礁边。跟它走一段。"),3);
            }
            if(CrabLead>0){
                CrabLead+=dt;
                const FVector start=Local(75,-44,68),end=Local(116,31,102);
                Animals[0]->SetWorldLocation(FMath::Lerp(start,end,FMath::SmoothStep(0.f,1.f,FMath::Clamp(CrabLead/4.f,0.f,1.f))));
                if(CrabLead>=4){Log->CrabNight=Log->Night;CrabLead=0;Save();}
            }
        }
        SnailLook=Aimed(Animals[2]->GetComponentLocation(),8)?SnailLook+dt:0;
        if(!SnailRead&&SnailLook>1.2f){SnailRead=true;Tell(TEXT("钟螺的批注 · 慢一点，潮水也会等你。"),4);}
        if(!RayShown&&Animals[3]->IsVisible()){RayShown=true;SoundAt(TEXT("Paper"),Animals[3]->GetComponentLocation());if(Log->RayHints)Tell(TEXT("鳐群惊起，放慢脚步让它们过去。"),4);}
        if(!TriedCurrent&&Log->Night==3&&Log->Age>=190){TriedCurrent=true;Tell(TEXT("逆流练习 · 顺着微光轻推二十秒。"),4);}
    }
    if(!Printing.IsEmpty()){
        PrintAge+=dt;const int n=FMath::Min(Printing.Len(),FMath::FloorToInt(PrintAge*13));
        if(n!=PrintCount){PrintCount=n;Message=Titles[LastPrint]+TEXT("  ")+Printing.Left(n);if(n%3==1)SoundAt(TEXT("Dial"),MemoryPosition,false,.16f);}
        if(n>=Printing.Len())Printing.Empty();
    }
    MemoryAge+=dt;const bool project=MemoryId>=0&&MemoryAge<3;
    Impression->SetVisibility(project);
    if(project){
        const FVector point=MemoryPosition+FVector(0,0,1.5f*MemoryAge);
        Impression->SetWorldLocation(point);Impression->SetWorldScale3D(FVector(.34));
        Impression->SetWorldRotation(FRotationMatrix::MakeFromXZ(Eye->GetRightVector(),(eye-point).GetSafeNormal()).Rotator());
        ImpressionInk->SetScalarParameterValue(TEXT("Progress"),MemoryAge/3);
    }
    ReviewPanels(dt);
    const bool atDock=FVector::Dist2D(GetActorLocation(),FVector::ZeroVector)<110||Log->Comfort==2;
    Lever->SetVisibility(atDock&&(WristOpen||Aimed(Lever->GetComponentLocation(),16)));
    LampGlass->SetVisibility(Lever->IsVisible());Seal->SetVisibility(atDock&&Log->Phase>=3);Shell->SetVisibility(atDock&&(WristOpen||(Training<=0&&Log->Phase==0)));
    if(!WristOpen)Shell->SetWorldLocation(Local(53,0,85));
    const bool leverNote=Lever->IsVisible()&&Log->Lamp>=2&&Aimed(Lever->GetComponentLocation(),12);
    const bool caption=leverNote||(Elapsed<ToastUntil&&!Message.IsEmpty())||!Printing.IsEmpty();
    const bool studyView=FParse::Param(FCommandLine::Get(),TEXT("TideWildlifeCheck"))||FParse::Param(FCommandLine::Get(),TEXT("TideFlowCheck"))||FParse::Param(FCommandLine::Get(),TEXT("TideGardenCheck"))||FParse::Param(FCommandLine::Get(),TEXT("TideLightCheck"))||FParse::Param(FCommandLine::Get(),TEXT("TideWaterPortrait"))||FParse::Param(FCommandLine::Get(),TEXT("TideReefReview"))||FParse::Param(FCommandLine::Get(),TEXT("TideSeaDrift"))||FParse::Param(FCommandLine::Get(),TEXT("TideShelfDive"));
    Caption->SetVisibility(caption&&!studyView&&Training<=0&&!Investigation->CardVisible());
    if(caption){
        Caption->SetWorldLocation(eye+Eye->GetForwardVector()*115-Eye->GetUpVector()*33);
        Caption->SetWorldRotation(Eye->GetComponentRotation()+FRotator(0,180,0));Caption->SetWorldScale3D(FVector(.10));
        CaptionText->SetText(FText::FromString(leverNote&&Elapsed>=ToastUntil?TEXT("它正在变淡"):Message));
    }
    if(Training<=0&&Log->Phase==0&&FMath::FloorToInt(Elapsed/8)!=FMath::FloorToInt((Elapsed-dt)/8))SoundAt(TEXT("Bell"),PlanktonCenter(),false,.23f);
    if(Training<=0&&Log->Phase>0&&FMath::FloorToInt(Elapsed/29)!=FMath::FloorToInt((Elapsed-dt)/29))SoundAt(TEXT("Horn"),FVector(2000,810,520),true,.70f);
    if(Log->Stamps==15&&TowerDye)TowerDye->SetVectorParameterValue(TEXT("Wash"),FLinearColor(1.4f,1.06f,.64f));
    if(Training<=0&&Log->Night==5&&Log->Phase==2&&Log->Age>=180 && Elapsed>ToastUntil)
        Tell(FString::Printf(TEXT("已送达 %d 封 · 当前留存 %.0f%% / 70%%"),Log->Rates.Num(),Retention(true)),6);
}

