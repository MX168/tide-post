#include "WreckInvestigation.h"
#include "Observatory.h"
#include "PostHandbook.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Engine/LevelStreaming.h"
#include "Engine/LevelStreamingDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "HeadMountedDisplayTypes.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"

namespace {
int Id(EWreckObject Key){return static_cast<int>(Key);}
const FName Tags[]={TEXT("CaseManifest"),TEXT("CaseLedger"),TEXT("CaseChart"),TEXT("CaseAnchor"),TEXT("CaseBell"),TEXT("CaseBeacon"),TEXT("CaseLetter"),TEXT("CaseTank"),TEXT("CaseCompass"),TEXT("CaseBottle")};
const TCHAR* Titles[]={TEXT("码头 · 失物转运单"),TEXT("邮务舱 · 值夜日志"),TEXT("海图室 · 暖灯湾航图"),TEXT("货舱 · 锚印"),TEXT("货舱 · 船钟印"),TEXT("货舱 · 塔灯印"),TEXT("七号邮袋 · 未投递的家书"),TEXT("货舱 · 压载架"),TEXT("海图室 · 走慢的罗盘"),TEXT("邮务舱 · 瓶中的第三扇窗")};
const TCHAR* Names[]={TEXT("转运单"),TEXT("值夜日志"),TEXT("海图"),TEXT("锚"),TEXT("钟"),TEXT("灯"),TEXT("家书"),TEXT("压载架"),TEXT("罗盘"),TEXT("瓶中纸条")};
constexpr int ReadLedger=2,ReadChart=4,BothClues=6;
FVector Ship(float x,float y,float z){return FVector(1550,-920,0)+FRotator(0,-76,0).RotateVector(FVector(x,y,z));}
}

void UWreckInvestigation::OpenWorld(ATideObserver* Observer){
    Diver=Observer;
    for(const TCHAR* room:{TEXT("MailDressing"),TEXT("ChartDressing"),TEXT("HoldDressing")}){
        if(!UGameplayStatics::GetStreamingLevel(Diver,room)){
            auto* world=Diver->GetWorld();auto* level=NewObject<ULevelStreamingDynamic>(world);
            level->SetWorldAssetByPackageName(*FString::Printf(TEXT("/Game/TidePost/Cabins/%s"),room));
            level->SetShouldBeLoaded(false);level->SetShouldBeVisible(false);world->AddStreamingLevel(level);
        }
    }
    Slot=Diver->Slot+TEXT("_Nanqi");
    Journal=Cast<UWreckJournal>(UGameplayStatics::LoadGameFromSlot(Slot,0));
    if(!Journal)Journal=NewObject<UWreckJournal>(this);
    if(Journal->Sequence.Num()>2 || Journal->Sequence.ContainsByPredicate([](int v){return v<3||v>5;}))Journal->Sequence.Reset();
    Objects.SetNum(Id(EWreckObject::Count));
    for(TActorIterator<AStaticMeshActor> it(GetWorld());it;++it){
        for(int i=0;i<Objects.Num();++i)if(it->ActorHasTag(Tags[i]))Objects[i]=*it;
        if(it->ActorHasTag(TEXT("CaseLid")))Lid=*it;
    }
    LidOpen=Journal->Unlocked?1.f:0.f;
    MakeLedgerClasp();BuildCard();BuildSamples();BuildPostRoute();BuildRoutes();BuildSeascape();BuildRelicDetails();BuildWayfinding();
    for(int i=0;i<2;++i){
        auto* fish=Diver->Creature(i?TEXT("Shoal01"):TEXT("Shoal02"));
        fish->SetWorldScale3D(FVector(.39f+i*.06f));fish->SetPosition(i*.46f,false);Pilots.Add(fish);
    }
    StepPilots(0);
    if(Lid){Lid->SetMobility(EComponentMobility::Movable);Lid->SetActorRotation(FRotator(-83.f*LidOpen,-76,0));}
    if(Objects[Id(EWreckObject::Letter)])Objects[Id(EWreckObject::Letter)]->SetActorHiddenInGame(!Journal->Unlocked);
}
void UWreckInvestigation::Persist(){if(Journal)UGameplayStatics::SaveGameToSlot(Journal,Slot,0);}
FVector UWreckInvestigation::Point(int i)const{
    if(!Objects.IsValidIndex(i)||!Objects[i])return FVector::ZeroVector;
    return Objects[i]->GetStaticMeshComponent()->Bounds.Origin+FVector(0,0,i<3?1.5f:0.f);
}
int UWreckInvestigation::FindTarget(FVector origin,FVector direction,float range,float cone)const{
    if(!Journal)return INDEX_NONE;
    int best=INDEX_NONE;double score=-1;
    for(int i=0;i<Objects.Num();++i){
        if(i==HeldRelic||i==ReturningRelic||!Objects[i]||(i==Id(EWreckObject::Letter)&&(!Journal->Unlocked||LidOpen<.85f)))continue;
        const FVector to=Point(i)-origin;const double depth=FVector::DotProduct(direction,to);
        if(depth<0||to.Size()>range)continue;
        // A small physical radius keeps the three adjacent seals individually selectable.
        const double miss=(to-direction*depth).Size();
        const double radius=(i>=3&&i<=5)?7.8:(i==Id(EWreckObject::Bottle)?6.5:i==Id(EWreckObject::Compass)?9.:15.);
        if(miss>radius+depth*cone)continue;
        FCollisionQueryParams q(SCENE_QUERY_STAT(TideWreckInspect),true,Diver);
        q.AddIgnoredActor(Objects[i]);
        FHitResult barrier;
        if(GetWorld()->LineTraceSingleByChannel(barrier,origin,Point(i),ECC_GameTraceChannel1,q)&&barrier.Distance+2.f<to.Size())continue;
        const double merit=1./(1.+miss/(7.+depth*.04)+depth*.0009);
        if(merit>score){score=merit;best=i;}
    }
    return best;
}
void UWreckInvestigation::AimRay(FVector& origin,FVector& direction)const{
    origin=Diver->Eye->GetComponentLocation();direction=Diver->Eye->GetForwardVector();
    if(Diver->ControllerTracked){
        FXRMotionControllerState pose;
        UHeadMountedDisplayFunctionLibrary::GetMotionControllerState(Diver,EXRSpaceType::UnrealWorldSpace,EControllerHand::Right,EXRControllerPoseType::Aim,pose);
        if(pose.bValid&&pose.TrackingStatus==ETrackingStatus::Tracked){
            origin=pose.ControllerLocation;direction=pose.ControllerRotation.GetForwardVector();
        }
    }
}
int UWreckInvestigation::AimTarget()const{
    if(!Diver)return INDEX_NONE;
    FVector origin,direction;AimRay(origin,direction);
    return FindTarget(origin,direction,158.f,.06f);
}
int UWreckInvestigation::NextObject()const{
    if(Journal->LetterRead)return Id(EWreckObject::Manifest);
    if(!(Journal->Notes&1)&&!(Journal->Notes&BothClues))return Id(EWreckObject::Manifest);
    if(!(Journal->Notes&ReadLedger))return Id(EWreckObject::Ledger);
    if(!(Journal->Notes&ReadChart))return Id(EWreckObject::Chart);
    return Journal->Unlocked?Id(EWreckObject::Letter):Id(EWreckObject::Bell);
}
FString UWreckInvestigation::Bearing(int i)const{
    if(!Objects.IsValidIndex(i)||!Objects[i])return {};
    const FVector eye=Diver->Eye->GetComponentLocation();
    const bool dock=i==Id(EWreckObject::Manifest),mail=i==Id(EWreckObject::Ledger),chart=i==Id(EWreckObject::Chart);
    const FVector waypoint=RouteStep(eye,dock?0:mail?5:chart?9:i==Id(EWreckObject::Letter)?22:11);
    const TCHAR* leg=dock?TEXT("转运桌"):mail?TEXT("船首邮务舱"):chart?TEXT("上层海图室"):TEXT("下层邮袋箱");
    const bool atItem=FindTarget(eye,(Point(i)-eye).GetSafeNormal(),147.f,.045f)==i;
    if(!atItem){
        const int n=RouteNodes.IndexOfByPredicate([&](const FVector& p){return p.Equals(waypoint,1.f);});
        if(n==INDEX_NONE)return TEXT("沿原路退到最近的舱口，再看方向");
        if(n==1)leg=TEXT("码头外侧");else if(n==2||n==3||n==18)leg=TEXT("船身断口");
        else if(n==4||n==17)leg=TEXT("邮务舱入口");else if(n==6||n==7||n==12||n==20)leg=TEXT("断舱过道");
        else if(n==8||n==13||n==14||n==19)leg=TEXT("上层舱口");else if(n==10||n==15||n==16||n==21||n==22)leg=TEXT("下层过道");
    }
    const FVector delta=(atItem?Point(i):waypoint)-eye;
    const float turn=FMath::FindDeltaAngleDegrees(Diver->Eye->GetComponentRotation().Yaw,delta.Rotation().Yaw);
    const TCHAR* dir=FMath::Abs(turn)>134?TEXT("身后"):turn>32?TEXT("右侧"):turn< -32?TEXT("左侧"):TEXT("前方");
    return FString::Printf(TEXT("%s · %s %.1f 米 · %s"),atItem?TEXT("遗物"):leg,dir,delta.Size()*.01,delta.Z>90?TEXT("向上游"):delta.Z< -90?TEXT("向下游"):TEXT("当前水层"));
}
FString UWreckInvestigation::StoryLead()const{
    if(!Journal||(!(Journal->Notes&1)&&!(Journal->Notes&BothClues)))return TEXT("码头小桌上压着一张转运单。阿澄的名字还在，签收栏却空了。游近桌面，看看是谁寄的。");
    if(!(Journal->Notes&BothClues))return TEXT("七号邮袋没能靠岸。从断桅下的缺口进船，朝斜甲板下游。找一划铜牌旁的分信桌，用二档扫书扣。");
    if((Journal->Notes&BothClues)!=BothClues)return (Journal->Notes&ReadLedger)?TEXT("有人听见离港钟后点了灯。回到断口向上游。两划铜牌旁是海图室，去找点灯以后的航程。"):TEXT("海图记录了落锚的时刻。值夜人还在船首的邮务舱留了一本日志。");
    if(!Journal->Unlocked)return TEXT("两段回忆拼起来了。从海图室折返舱口，沿船尾向下游。三划铜牌旁的七号箱等着这段航程。");
    if(!Journal->LetterRead)return TEXT("锁簧松开了。油布袋上那封还没拆过的信，是写给阿澄的。");
    if(!(Journal->Notes&32))return TEXT("原来她一直在等。带着家书回到码头小桌，把空着的签收栏补上。");
    return TEXT("家书已经签收。沿观测台外缘找漂动的旧页，柔光读取，潮钟响后交给 MS-03。手册第二页收着沿途的私人物件。");
}
FString UWreckInvestigation::ArchiveLine()const{
    if(!Journal)return {};
    if(Signed())return FString::Printf(TEXT("七号家书已签收 · 私人物件 %d/2"),int(bool(Journal->Notes&8))+int(bool(Journal->Notes&16)));
    if(Journal->LetterRead)return TEXT("已取回家书 · 需返回码头签收");
    return FString::Printf(TEXT("南栖号 · 舱内线索 %d / 2"),int(bool(Journal->Notes&ReadLedger))+int(bool(Journal->Notes&ReadChart)));
}
bool UWreckInvestigation::Inspect(){
    FVector origin,direction;AimRay(origin,direction);
    return PanelAction(origin,direction,162.f)||Apply(HoldingRelic()?HeldRelic:FindTarget(origin,direction,158.f,.06f))||(!HoldingRelic()&&InspectShell(origin,direction,130.f));
}
bool UWreckInvestigation::Apply(int i){
    if(!Objects.IsValidIndex(i)||!Objects[i]||!Journal)return false;
    const auto key=static_cast<EWreckObject>(i);
    FString words,footer=TEXT("右下角收起   ·   可在原处重读");
    switch(key){
    case EWreckObject::Manifest:
        if(Journal->LetterRead){
            Journal->Notes|=32;words=TEXT("签收印落下。阿澄家的第三扇窗终于有了回信。桌底却传来第三声轻敲。值夜簿里可以翻看沿途留下的私人物件。");break;
        }
        Journal->Notes|=1;
        words=TEXT("南栖号，七号邮袋。收件人阿澄。最后一栏的签收印一直空着。从船身断口进船，二档能照见船首分信桌上的铜书扣。");break;
    case EWreckObject::Ledger:
        Journal->Notes|=ReadLedger;
        words=TEXT("「离港钟响过，她才点亮塔灯。我把给阿澄的信缝进七号袋。」页角先画钟，后画光。「我把剩下的航程记在上层海图。」旁边的小瓶里还压着孩子的画。");if(Journal->LampMargin)words+=TEXT("\n页边：阿澄，夜里数到第三扇亮窗，就是家。");break;
    case EWreckObject::Chart:
        if(Journal->GuidedRoute==4){
            CloseCard();Diver->ReadSoundingChart();return true;
        }
        Journal->Notes|=ReadChart;
        words=TEXT("海图上有两笔旧标记。「看见岸上的灯，我们才敢落锚。」图背写着「七号袋入下层」。桌上的旧罗盘正指着海图外缘的一道弯。若要查背面的测深线，翻到手册第四页跟随外海调查。");break;
    case EWreckObject::Compass:
        if(!(Journal->Notes&8))Diver->SoundAt(TEXT("Bell"),Point(i),false,.30f);
        Journal->Notes|=8;words=TEXT("盖里刻着一艘小船。罗盘的北刻度被磨去，换成了一个歪斜的「家」字。盖沿另刻着石拱，针尖敲了内侧两下。");break;
    case EWreckObject::Bottle:
        Journal->Notes|=16;words=TEXT("瓶底卷着一张小画。岸上第三扇窗被孩子涂成金色，背面写着「这样爸爸从水上也能看见」。瓶肩还画着石拱左边贴在礁背上的小贝，旁边只有一道敲痕。");break;
    case EWreckObject::Tank:
        ReleaseSamples();words=TEXT("木浮和铜坠同时松脱。轻的一枚贴上顶架，重的一枚沉到托盘。船匠靠这对试样给邮袋配重。");break;
    case EWreckObject::Letter:
        if(!Journal->Unlocked||LidOpen<.85f)return false;
        Journal->LetterRead=true;
        words=TEXT("「阿澄，灯下的第三扇窗，我一直认得。要是我晚了，你就替我把窗打开。爸爸。」信与一枚贝壳纽扣回到了邮局档案。");break;
    default:{
        if(Journal->Unlocked){words=TEXT("锁舌已经退开。看向打开的箱子，检查里面的家书。");break;}
        if((Journal->Notes&BothClues)!=BothClues){words=TEXT("三枚铜印在等一段航程。邮务舱和海图室分别留下了它的前半程与后半程。");break;}
        Journal->Sequence.Add(i);
        if(Journal->Sequence.Num()<3){
            words=TEXT("铜印依次落下  ·  ");
            for(int seal:Journal->Sequence)words+=FString(Names[seal])+TEXT("  ");
            words+=TEXT("选择下一枚。");
        }else{
            const bool fits=Journal->Sequence[0]==Id(EWreckObject::Bell)&&Journal->Sequence[1]==Id(EWreckObject::Beacon)&&Journal->Sequence[2]==Id(EWreckObject::Anchor);
            Journal->Sequence.Reset();Journal->Unlocked=fits;
            if(fits){if(Diver->TowerDye)Diver->TowerDye->SetVectorParameterValue("Wash",FLinearColor(2.1f,1.3f,.42f));words=TEXT("钟声、塔光、落锚。三道锁簧一起退开。七号邮袋里还有一封信，轻轻拿起来。");Diver->SoundAt(TEXT("Bell"),Point(i));}
            else{words=TEXT("第三声过后，铜印一齐弹回。再想想日志里的离港钟，以及海图上的抛锚时刻。");Diver->SoundAt(TEXT("Dial"),Point(i),false,.48f);}
        }break;
    }}
    Diver->SoundAt(TEXT("Paper"),Point(i),false,.44f);
    Show(i,Titles[i],words,footer,15.f);PlanAt=0;
    Persist();return true;
}
void UWreckInvestigation::Hint(){
    if(!Journal)return;
    if(Diver->Training>0&&!Diver->PracticeReady())return;
    RecallLeft=15;PlanAt=0;
    const int page=Diver->Handbook?Diver->Handbook->Page:-1;
    if(page>=0){
        Journal->GuidedRoute=page+1;
        Diver->Handbook->Toggle();Persist();
    }
    Diver->WristOpen=false;Diver->OpenPanels.Reset();
    const int i=NextObject();FString body;
    const int phase=Diver->Log->Phase;
    if(Diver->Training<=0&&phase!=1&&phase!=3){
        if(Journal->GuidedRoute==2){
            if(!Signed()||OptionalStop()==INDEX_NONE){
                Show(0,TEXT("回音湾夹页"),ReefEntry(),Signed()?TEXT("夹页已归档 · 光点引回礁肩，可重听空响"):TEXT("先签收家书，再循着夹页上的敲痕出发"),7,true);
                return;
            }
            const int stop=OptionalStop();
            Show(stop<10?stop:0,TEXT("回音湾夹页"),ReefEntry(),TEXT("光点持续指向夹页；可在手册其他页改选路线"),7,true);return;
        }
        if(Journal->GuidedRoute==4){
            Show(2,TEXT("外海调查 · 第十三次回声"),Diver->Sounding.Journal(*Diver),TEXT("铜盘记下的是水下的声音"),6,true);return;
        }
        if(Journal->GuidedRoute==1&&Signed()){
            Show(0,TEXT("七号家书 · 签收桌"),TEXT("阿澄的签收印还在。循光回到码头原桌，就能重读回执。"),Bearing(0),6,true);return;
        }
        if(Journal->GuidedRoute==3||(phase==0&&Diver->Log->Night==5&&Journal->GuidedRoute==0)){
            Show(0,TEXT("值夜旧信"),ShiftLead(),TEXT("一档读信，等绿环再承接"),6,true);return;
        }
    }
    if(Diver->Training>0||Diver->Log->Phase==1||Diver->Log->Phase==3||(Journal->Notes&32)){
        const char* key=Diver->Training>0?"WakePractice":Diver->Log->Phase==1?"Feed":Diver->Log->Phase==3?"Stamp":"SignedWake";
        Show(0,TEXT("值夜人的航线"),Diver->Cue(FName(UTF8_TO_TCHAR(key))),Diver->Cue("NearWake"),8,true);return;
    }
    if(Journal->LetterRead)body=TEXT("从货舱游回断口，沿原航道回码头。在最初的转运单上补盖签收印。");
    else if(i==Id(EWreckObject::Manifest))body=TEXT("看向观测台左前侧的小木桌。转运单上压着南栖号的最后一项委托。");
    else if(i==Id(EWreckObject::Ledger))body=TEXT("由船身中间的断口进船。往有斜甲板的船首游，分信格旁的书摊在桌上。");
    else if(i==Id(EWreckObject::Chart))body=TEXT("从断口向船尾上浮，进入有顶板的海图室。沿左手舱壁找展开的海图。");
    else if(i==Id(EWreckObject::Letter))body=TEXT("七号箱已经打开，靠近箱口，低头检查留下的信。");
    else body=TEXT("由断口下潜到船尾下层。看着箱前的三枚印依次操作。先回想何时开灯，再想想何时落锚。");
    Show(i,Titles[i],body,Bearing(i),18.f,true);
}
void UWreckInvestigation::Dispatch(EWreckIntent cmd){
    if(cmd==EWreckIntent::Close){CloseCard();return;}
    if(cmd==EWreckIntent::Hint){Hint();return;}
    if(!Inspect()){const int i=NextObject();Show(i,TEXT("检查物品"),TEXT("靠近遗物，将视线或手柄指向它，再说「检查物品」。"),Bearing(i),5);}
}
bool UWreckInvestigation::HandGesture(const FVector& palm,const FVector& index,const FVector& thumb,const FVector& dir,bool palmUp,float dt){
    if(!Journal)return false;
    const float gap=FVector::Dist(index,thumb);
    PinchPoint=(index+thumb)*.5;
    if(HoldingRelic()&&HoldSource==EHoldSource::Hand){
        if(gap>3.3f){ReleaseRelic();HandReady=true;Pinched=false;}
        return true;
    }
    if(gap>3.3f){HandReady=true;Pinched=false;}
    const FVector origin=index-dir*3.f;
    const int object=FindTarget(origin,dir,88.f,.11f);
    if(HandReady&&!Pinched&&gap<2.4f){
        Pinched=true;PalmTime=0;
        const int touch=ClosestGrip(PinchPoint);
        if(touch!=INDEX_NONE)return BeginHold(touch,EHoldSource::Hand);
        if(PanelAction(origin,dir,124.f))return true;
        if(Apply(object)||InspectShell(origin,dir,92.f))return true;
    }
    if(!palmUp||gap<3.3f){PalmTime=0;PalmUsed=false;}
    else if(!(Diver->Training>0&&FVector::Dist(palm,Diver->PracticePage->GetComponentLocation())<24)){
        PalmTime+=dt;
        if(!PalmUsed&&PalmTime>.72f){PalmUsed=true;Hint();return true;}
    }
    return false;
}
void UWreckInvestigation::HandLost(){if(HoldingRelic()&&HoldSource==EHoldSource::Hand)ReleaseRelic();HandReady=Pinched=PalmUsed=false;PalmTime=0;}
void UWreckInvestigation::Listen(const FString& wave){
    if(!Journal)return;
#if PLATFORM_WINDOWS
    if(Speech.IsValid()){
        FPlatformProcess::TerminateProc(Speech);FPlatformProcess::CloseProc(Speech);Probing=false;CloseCard();return;
    }
    FString exe=FPaths::Combine(FPlatformProcess::BaseDir(),TEXT("WreckVoice.exe"));
    if(!IFileManager::Get().FileExists(*exe))exe=FPaths::Combine(FPaths::ProjectDir(),TEXT("Tools/WreckVoice.exe"));
    exe=FPaths::ConvertRelativePathToFull(exe);
    Probing=!VoiceChecked&&wave.IsEmpty();
    const FString args=Probing?TEXT("--probe"):wave.IsEmpty()?FString():FString::Printf(TEXT("--wave \"%s\""),*wave);
    Speech=FPlatformProcess::CreateProc(*exe,*args,false,true,true,nullptr,0,nullptr,nullptr);
    if(Speech.IsValid()){
        Show(NextObject(),Probing?TEXT("正在检查语音组件和麦克风"):TEXT("正在听"),TEXT("说「检查物品」「给我提示」或「收起面板」。"),TEXT("再按 M 可结束聆听"),8.f);return;
    }
#endif
    Show(NextObject(),TEXT("语音设备"),TEXT("本机未提供可用的离线识别器。可点击调查，或按 Q 查看下一条线索。"),TEXT("右扳机调查，掌心向上提示；桌面按 E 或 Q"),6.f);
}
void UWreckInvestigation::PollVoice(){
    if(!Speech.IsValid())return;
    int32 result=0;if(!FPlatformProcess::GetProcReturnCode(Speech,&result))return;
    FPlatformProcess::CloseProc(Speech);LastVoice=result;
    if(Probing){Probing=false;if(!result){VoiceChecked=true;Listen();return;}}
    if(result==10)Dispatch(EWreckIntent::Inspect);
    else if(result==11)Dispatch(EWreckIntent::Hint);
    else if(result==12)Dispatch(EWreckIntent::Close);
    else Show(NextObject(),TEXT("语音调查"),result==20?TEXT("请在 Windows 安装中文或英语的语音识别语言包。"):result==21?TEXT("麦克风未就绪。请检查 Windows 默认输入设备和麦克风权限。"):TEXT("没有听清。按 M，再说「检查物品」或「给我提示」。"),TEXT("也可点击检查或按 Q 求助"),6.f);
}
void UWreckInvestigation::Update(float dt){
    if(!Journal)return;
    LightOnLedger(dt);StreamPoll-=dt;
    if(StreamPoll<=0){
        StreamPoll=.25f;const FVector p=Diver->Eye->GetComponentLocation();
        const TCHAR* names[]={TEXT("MailDressing"),TEXT("ChartDressing"),TEXT("HoldDressing")};
        const FVector anchors[]={Ship(-195,-153,97),Ship(626,-123,222),Ship(706,88,76)};
        for(int i=0;i<3;++i)if(auto* l=UGameplayStatics::GetStreamingLevel(this,names[i])){
            if(l->IsLevelVisible())StreamVisited|=1<<i;
            if((StreamVisited&(1<<i))&&!l->IsLevelLoaded())StreamReleased|=1<<i;
            const float distance=FVector::DistSquared(p,anchors[i]);
            const float radius=l->ShouldBeLoaded()?950.f:780.f;
            const bool inside=distance<radius*radius;l->SetShouldBeLoaded(inside);l->SetShouldBeVisible(inside);
        }
    }
    Time+=dt;StepHold(dt);StepSamples(dt);StepSeascape(dt);
    if(Lid&&Journal->Unlocked&&LidOpen<1.f){
        LidOpen=FMath::Min(1.f,LidOpen+dt*.95f);
        Lid->SetActorRotation(FRotator(-83.f*FMath::SmoothStep(0.f,1.f,LidOpen),-76,0));
        if(Objects[Id(EWreckObject::Letter)]&&LidOpen>.80f)Objects[Id(EWreckObject::Letter)]->SetActorHiddenInGame(false);
    }
    if(Time>=PollAt){PollAt=Time+.10f;PollVoice();Hovered=AimTarget();
    }
    StepWayfinding();
    CardTick(dt);
}
void UWreckInvestigation::Shutdown(){
    ReleaseRelic();SettleRelic();if(GripLabel)GripLabel->SetSlateWidget(nullptr);
    if(DiveScore){DiveScore->Stop();DiveScore->DestroyComponent();DiveScore=nullptr;}
    if(Speech.IsValid()){FPlatformProcess::TerminateProc(Speech);FPlatformProcess::CloseProc(Speech);}
    if(Card){Card->SetSlateWidget(nullptr);Card->DestroyComponent();Card=nullptr;}
    for(auto& sample:Samples)if(IsValid(sample))sample->Destroy();
}

