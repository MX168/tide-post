#include "SoundingMystery.h"
#include "Observatory.h"
#include "TideFilm.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Materials/MaterialInterface.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TideSeaLevel.h"
#include "Kismet/GameplayStatics.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SOverlay.h"

ESoundingRoll FTideSoundingMystery::Grade(int v,int skill){
    if(v==1)return ESoundingRoll::Critical;
    if(v==100||(skill<50&&v>=96))return ESoundingRoll::Fumble;
    if(v<=skill/5)return ESoundingRoll::Extreme;
    if(v<=skill/2)return ESoundingRoll::Hard;
    return v<=skill?ESoundingRoll::Regular:ESoundingRoll::Failure;
}
const TCHAR* FTideSoundingMystery::GradeName(ESoundingRoll x){
    const TCHAR* names[]={TEXT("大成功"),TEXT("极难成功"),TEXT("困难成功"),TEXT("成功"),TEXT("失败"),TEXT("大失败")};return names[int(x)];
}
void FTideSoundingMystery::Build(ATideObserver& d){
    for(TActorIterator<AStaticMeshActor> it(d.GetWorld());it;++it){
        if(it->ActorHasTag(TEXT("TideHydrophone"))) Receiver=it->GetActorLocation()+FVector(0,0,5);
        if(it->ActorHasTag(TEXT("DistantAbyssEye"))){
            FarEye=it->GetStaticMeshComponent();
            FarEyeSkin=FarEye->CreateDynamicMaterialInstance(0);
            if(FarEyeSkin)FarEyeSkin->SetScalarParameterValue(TEXT("TideVisibility"),0.f);
            FarEye->SetVisibility(false);
        }
    }
    RecordSeal=d.Model(TEXT("SaltShell"),Receiver+FVector(4,2,0));
    RecordSeal->SetAbsolute(true,true,true);RecordSeal->SetWorldLocation(Receiver+FVector(4,2,0));
    RecordSeal->SetWorldScale3D(FVector(.24f,.24f,.14f));
    RecordSeal->SetCollisionEnabled(ECollisionEnabled::NoCollision);RecordSeal->SetVisibility(d.Log->OffshoreSealed);
    for(int i=0;i<24;++i){
        auto* f=d.Creature(TEXT("YellowtailScad"));f->SetRenderCustomDepth(false);f->SetCastShadow(false);f->bEnableUpdateRateOptimizations=true;
        f->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
        f->SetWorldScale3D(FVector(.94+.06*(i%5)));f->SetPosition(i*.104,false);Migrants.Add(f);
    }
    AbyssalShape=d.Creature(TEXT("GiantReefOctopus"));
    AbyssalShape->SetWorldLocationAndRotation(FVector(2650,2150,-398),FRotator(-18,143,0));
    AbyssalShape->SetWorldScale3D(FVector(3.85,4.05,3.45));AbyssalShape->SetCastShadow(false);AbyssalShape->SetRenderCustomDepth(false);
    AbyssalShape->bEnableUpdateRateOptimizations=true;AbyssalShape->SetPlayRate(.18f);
    if(auto* skin=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/TidePost/OffshoreAbbey/M_AbyssTrace")))AbyssalShape->SetMaterial(0,skin);
    auto* poly=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/TidePost/OffshoreAbbey/SM_PercentileDie"));
    for(int i=0;i<2;++i){
        auto* die=NewObject<UStaticMeshComponent>(&d);die->SetupAttachment(d.Eye);die->SetStaticMesh(poly);
        die->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,i?TEXT("/Game/TidePost/OffshoreAbbey/M_DieUnits"):TEXT("/Game/TidePost/OffshoreAbbey/M_DieTens")));
        die->SetWorldScale3D(FVector(2.1));die->SetCollisionEnabled(ECollisionEnabled::NoCollision);die->SetCastShadow(false);
        die->SetCanEverAffectNavigation(false);die->RegisterComponent();d.AddInstanceComponent(die);die->SetVisibility(false);Dice[i]=die;
    }
    Glass=NewObject<UWidgetComponent>(&d);Glass->SetupAttachment(d.GetRootComponent());Glass->SetWidgetSpace(EWidgetSpace::World);
    Glass->SetDrawSize({740,177});Glass->SetRenderCustomDepth(true);Glass->SetCustomDepthStencilValue(49);Glass->SetTranslucentSortPriority(10);Glass->SetTwoSided(true);Glass->SetBlendMode(EWidgetBlendMode::Transparent);Glass->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Glass->RegisterComponent();d.AddInstanceComponent(Glass);const auto font=FPaths::EngineContentDir()/TEXT("Slate/Fonts/DroidSansFallback.ttf");
    Glass->SetSlateWidget(SNew(SOverlay)+SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Center)
        [SNew(SBorder).Padding(FMargin(16,7)).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(.014,.045,.060,.78))
        [SNew(SVerticalBox)+SVerticalBox::Slot().AutoHeight()[SAssignNew(Heading,STextBlock).Font(FSlateFontInfo(font,28)).ColorAndOpacity(FLinearColor(.65,.90,.85))]
        +SVerticalBox::Slot().AutoHeight().Padding(0,3,0,0)[SAssignNew(Reading,STextBlock).WrapTextAt(702).Font(FSlateFontInfo(font,25)).ColorAndOpacity(FLinearColor(.92,.92,.85))]]]);
    if(auto* glass=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/TidePost/OffshoreAbbey/M_ObservationGlass")))Glass->SetMaterial(0,glass);
    Glass->SetTintColorAndOpacity(FLinearColor(3.4,3.4,3.4,1));Glass->SetVisibility(false);
}
void FTideSoundingMystery::Show(const FString& title,const FString& text,float seconds){Header=title;Body=text;MessageUntil=Clock+seconds;PanelPoll=0;}
void FTideSoundingMystery::Store(ATideObserver& d)const{
    d.Save();
}
void FTideSoundingMystery::Invite(ATideObserver& d){
    if(!d.Log||d.Log->ListenDie>0||Awaiting)return;
    Awaiting=true;Show(TEXT("水听器校准    /    聆听 45"),TEXT("耳机里有人敲了两下。按 E、单击或扣右扳机，掷一对百分骰。"),120);
    d.SoundAt(TEXT("Hydrophone"),Receiver,false,.43f);
}
void FTideSoundingMystery::Stamp(ATideObserver& d,int bit,int fear,const TCHAR* clue){
    if(d.Log->SoundingClues&bit)return;
    d.Log->SoundingClues|=bit;d.Log->TideFear=FMath::Clamp(d.Log->TideFear+fear,0.f,100.f);
    Show(bit==4?TEXT("第十三次回声   /   归档"):TEXT("外海调查   /   新记录"),clue,8);Store(d);
}
void FTideSoundingMystery::Chart(ATideObserver& d){
    if(!d.Log||d.Log->ListenDie<=0)return;
    if(d.Log->SoundingClues&2){Show(TEXT("外海调查 · 测深线拓记"),Journal(d),5);return;}
    Stamp(d,2,5,TEXT("海图上的测深线到了第三道便折返。边角用小字记着：在礁拱外侧浮上海面，看那座岛。"));
}
bool FTideSoundingMystery::Inspect(ATideObserver& d){
    if(!d.Log||d.Film->Active())return false;
    if(Awaiting&&d.Log->ListenDie==0){
        Awaiting=false;d.Log->ListenDie=FMath::RandRange(1,100);const auto result=Grade(d.Log->ListenDie,45);
        if(int(result)<=int(ESoundingRoll::Regular))d.Log->SoundingClues|=1;
        const float fear[]={2,4,7,10,17,29};d.Log->TideFear=FMath::Clamp(d.Log->TideFear+fear[int(result)],0.f,100.f);
        DiceUntil=Clock+4.7f;RollAge=0;Show(TEXT("水听器校准    /    D100"),TEXT("骰子落进黄铜托盘。"),1.1f);d.SoundAt(TEXT("PercentDice"),d.Eye->GetComponentLocation()+d.Eye->GetForwardVector()*38,false,.48f);Store(d);return true;
    }
    if(RollAge>=0||(d.Training>0&&Clock<DiceUntil))return true;
    if(d.Training>0)return false;
    const FVector eye=d.Eye->GetComponentLocation();const bool dial=FVector::Dist(eye,Receiver)<88&&d.Aimed(Receiver,11);
    if(dial&&d.Log->ListenDie==0){Invite(d);return true;}
    if(dial){
        if((d.Log->SoundingClues&7)==7){
            if(d.Log->OffshoreSealed){
                Show(TEXT("外海调查 · 封蜡录带"),TEXT("封蜡还在。原带只剩十二下船铃。第十三下被你单独封存，再也传不到岸上。"),5);return true;
            }
            if(d.Log->Lamp!=1){Show(TEXT("水听器 · 唱针尚未归槽"),TEXT("调回一档，再碰铜盘。刻着十二道线的原带旁，还有一段模仿岸灯的回声。"),5);return true;}
            d.Log->OffshoreSealed=true;d.Log->TideFear=FMath::Max(0.f,d.Log->TideFear-12.f);
            RecordSeal->SetVisibility(true);d.SoundAt(TEXT("Dial"),Receiver,false,.35f);
            Show(TEXT("外海调查 · 封蜡证词"),TEXT("你取下第十三圈，封住它。水下又学了一声船铃；岸上的灯这次没有回答。"),8);
            Store(d);return true;
        }
        d.SoundAt(TEXT("Hydrophone"),Receiver,false,.58f);
        if(!(d.Log->SoundingClues&1))Stamp(d,1,4,TEXT("调慢唱针，杂音散开：两短一长。第三下传自船舱之外。去航海室找旧海图。"));
        else Show(TEXT("黄铜水听器   /   回放"),TEXT("两短一长。舱里的旧海图上，也许留着这个方位。"),4);return true;
    }
    const bool looking=d.Aimed(Island,24)&&eye.Z>1150&&eye.Y>790;
    const bool atRim=d.Aimed(Hollow,25)&&FVector::Dist(eye,Hollow)<1260&&eye.Y>655;
    if((looking||atRim)&&(d.Log->SoundingClues&3)==3){
        if(!(d.Log->SoundingClues&4)){
            Stamp(d,4,12,TEXT("你看见钟还没摆，礁下已响完第十三下。录带上，那个声音正在学邮局的唤灯号。回码头，把这圈录音单独封起来。"));
            d.SoundAt(TEXT("AbyssBreath"),Hollow,true,.36f);
        }else Show(TEXT("外海调查   /   已归档"),TEXT("测深线停在这里。原始录带在码头右前方的铜盘旁。"),4);
        return true;
    }
    return false;
}
FString FTideSoundingMystery::Journal(ATideObserver& d)const{
    const int mask=d.Log->SoundingClues;const TCHAR* clue=!(mask&1)?TEXT("复听码头铜盘"):!(mask&2)?TEXT("跟随本页，查船尾上层海图背面的测深线"):!(mask&4)?TEXT("在拱外望岛或观察深洞"):(d.Log->OffshoreSealed?TEXT("第十三圈已封蜡 · 铜盘可重听证词"):TEXT("回码头右前方铜盘，用一档灯封存第十三圈"));
    return FString::Printf(TEXT("聆听 %02d  ·  潮惧 %02d / 100  ·  线索 %d/3\n%s"),d.Log->ListenDie,FMath::RoundToInt(d.Log->TideFear),FMath::CountBits(uint32(mask&7)),clue);
}
float FTideEyeGlimpse::Advance(float dt,bool inView,bool inFocus,bool alreadySpent){
    if(Phase==ETideEyePhase::Waiting){
        if(alreadySpent){Phase=ETideEyePhase::Spent;return 0;}
        FocusTime=inView&&inFocus ? FocusTime+dt : 0;
        PeripheralTime=inView&&!inFocus ? PeripheralTime+dt : 0;
        if(FocusTime>=.62f)Phase=ETideEyePhase::Observed;
        else if(PeripheralTime>=.45f)Phase=ETideEyePhase::Peripheral;
        else return 0;
        Age=0;
    }
    if(Phase==ETideEyePhase::Spent)return 0;
    Age+=dt;
    const bool brief=Phase==ETideEyePhase::Peripheral;
    const float end=brief?.84f:3.05f;
    if(Age>=end){Phase=ETideEyePhase::Spent;return 0;}
    return (brief?.65f:.77f)*FMath::SmoothStep(0.f,brief?.14f:.84f,Age)*
           (1.f-FMath::SmoothStep(brief?.29f:1.59f,end,Age));
}

void FTideSoundingMystery::UpdateFarEye(ATideObserver& d,float dt){
    if(!FarEye||!FarEyeSkin||!d.Log||EyeGlimpse.Phase==ETideEyePhase::Spent)return;
    const FVector eye=d.Eye->GetComponentLocation();
    const FVector center=FarEye->Bounds.Origin;
    const FVector toward=(center-eye).GetSafeNormal();
    const double forward=toward|d.Eye->GetForwardVector();
    const double halfAngle=FMath::DegreesToRadians(FMath::Clamp(double(d.Eye->FieldOfView)*.5-2.,18.,58.));
    const double width=forward*FMath::Tan(halfAngle);
    const bool framed=forward>0 && FMath::Abs(toward|d.Eye->GetRightVector())<width &&
        FMath::Abs(toward|d.Eye->GetUpVector())<width/FMath::Max(1.,double(d.Eye->AspectRatio));
    const float submerged=1.f-FMath::SmoothStep(-80.f,-5.f,float(eye.Z-TideSea::Height(eye.X,eye.Y,d.GetWorld()->GetTimeSeconds())));
    bool exposed=false;
    if(framed && submerged>.35f && Clock>=8.f && !Awaiting && RollAge<0 && !(d.Film&&d.Film->Active())){
        FCollisionQueryParams params(SCENE_QUERY_STAT(TideEyeSightline),true,&d);
        params.AddIgnoredActor(FarEye->GetOwner());
        // Sea life can briefly pass in front. Hull planking and opaque reef cover the actual iris.
        exposed=!d.GetWorld()->LineTraceTestByChannel(eye,center,ECC_Visibility,params) &&
                !d.GetWorld()->LineTraceTestByChannel(eye,center,ECC_GameTraceChannel1,params);
    }
    const bool waiting=EyeGlimpse.Phase==ETideEyePhase::Waiting;
    const bool focused=forward>FMath::Cos(FMath::DegreesToRadians(12.));
    const float strength=EyeGlimpse.Advance(dt,exposed,focused,d.Log->OuterEyeSpent)*(exposed?submerged:0.f);
    if(waiting&&EyeGlimpse.Phase!=ETideEyePhase::Waiting&&EyeGlimpse.Phase!=ETideEyePhase::Spent){
        d.Log->OuterEyeSpent=true;
        Store(d);
    }
    if(!FMath::IsNearlyEqual(EyeVisibility,strength,.0001f)||(strength==0&&EyeVisibility!=0)){
        EyeVisibility=strength;FarEyeSkin->SetScalarParameterValue(TEXT("TideVisibility"),strength);
        FarEye->SetVisibility(strength>.002f);
    }
}

void FTideSoundingMystery::Tick(ATideObserver& d,float dt){
    if(!Glass||!d.Log)return;
    Clock+=dt;const FVector eye=d.Eye->GetComponentLocation();
    UpdateFarEye(d,dt);
    constexpr double period=52.;
    for(int i=0;i<Migrants.Num();++i){
        // A complete tide circuit. The compact formation crosses the lookout, then goes behind the island.
        const double h=(Clock-8.)*2*PI/period-i*.030+.012*FMath::Sin(.22*Clock+i*1.61);
        const double cross=68.*FMath::Sin(i*2.40)+12.*FMath::Sin(Clock*.23+i*.82);
        const FVector p(2390-(832+cross)*FMath::Cos(h),1670+(1180+cross)*FMath::Sin(h),
             1292+25*FMath::Sin(h*2+.3)+28*FMath::Cos(i*1.81)+10*FMath::Sin(h+i*1.81));
        const FVector dir((832+cross)*FMath::Sin(h),(1180+cross)*FMath::Cos(h),50*FMath::Cos(h*2+.3));
        Migrants[i]->SetWorldLocationAndRotation(p,dir.Rotation());
    }
    Cycle=FMath::Fmod(Clock,period);const int n=FMath::FloorToInt((Clock-8.)/period);
    if(n>=0&&n!=LastPeriod){++Passes;LastPeriod=n;}
    const bool abyss=eye.Y>680&&FVector::Dist(eye,Hollow)<1590&&d.Aimed(Hollow,27);
    const bool island=eye.Z>1140&&eye.Y>900&&d.Aimed(Island,21);
    AtLookout=island;InExposure=abyss||island;
    LookTime=InExposure?LookTime+dt:FMath::Max(0.f,LookTime-dt*2);
    if(d.Log->ListenDie>0){
        const float target=abyss?82.f:island?57.f:8.f;
        d.Log->TideFear=FMath::FInterpConstantTo(d.Log->TideFear,target,dt,InExposure?2.3f:.58f);
        if(!d.Log->OffshoreSealed&&LookTime>2.4f&&Clock-PulseAt>(abyss?18:29)){
            d.SoundAt(TEXT("AbyssBreath"),abyss?Hollow:Island,true,.34f);
            if(Clock>MessageUntil)Show(abyss?TEXT("测深绳   /   失去回波"):TEXT("外海   /   远钟"),(d.Log->SoundingClues&3)==3?TEXT("两短一长。对准声源调查。"):TEXT("你听见两短一长。头灯照到的鱼在同时转向。"),3.8f);
            PulseAt=Clock;if(AbyssalShape)AbyssalShape->SetPlayRate(abyss?.42f:.18f);
        }
    }
    for(int i=0;i<2;++i){
        auto* die=Dice[i];const bool visible=Awaiting||Clock<DiceUntil;
        die->SetVisibility(visible);if(!visible)continue;
        const float u=RollAge>=0?FMath::Clamp(RollAge/.93f,0.f,1.f):1.f;
        const int value=d.Log->ListenDie%100,digit=i?value%10:value/10;
        const double a=PI*digit/5;const FVector normal=FVector(1.38*FMath::Cos(a),-1.38*FMath::Sin(a),digit%2?-1.:1.).GetSafeNormal();
        const FQuat face=FQuat::FindBetweenNormals(normal,FVector(-1,0,.1).GetSafeNormal());
        const double spin=Awaiting?.25*FMath::Sin(Clock*1.2+i):(1.-u)*(1.-u)*PI*(i?6:8);
        const FQuat twist(FVector(.33,i?.78:-.78,.52).GetSafeNormal(),spin);
        die->SetRelativeLocationAndRotation(FVector(66,(i?5.7:-5.7)+(1.-u)*(i?1.:-1.)*3.,-5.+3.9*FMath::Sin(u*PI)),twist*face);
    }
    if(RollAge>=0){
        RollAge+=dt;
        if(RollAge>=.93f){
            if(d.Training>0)DiceUntil=Clock+3.8f;
            const auto g=Grade(d.Log->ListenDie,45);
            const TCHAR* text[]={TEXT("在第三响前听出了回音。声源来自礁拱之外；去舱里找旧海图。"),TEXT("第三响低了四度。航海室的旧海图上记着这个方位。"),TEXT("两短一长。那不是船铃。查航海室的海图。"),TEXT("两短一长。旧海图或许记录了它。"),TEXT("信号混在潮声里。到码头右前方的铜盘旁，按调查键重听。"),TEXT("耳机里响起自己的敲击。摘下一侧耳机，到右前方的铜盘旁重听原带。")};
            Show(FString::Printf(TEXT("聆听 45    /    %02d    %s"),d.Log->ListenDie,GradeName(g)),text[int(g)],d.Training>0?FMath::Max(.2f,DiceUntil-Clock):8.f);d.SoundAt(TEXT("Hydrophone"),Receiver,false,.39f);RollAge=-1;
        }
    }
    const bool show=Awaiting||Clock<MessageUntil||(d.WristOpen&&d.Log->ListenDie>0);
    Glass->SetVisibility(show);if(!show)return;
    const bool wrist=d.WristOpen&&Clock>=MessageUntil&&!Awaiting;
    const FVector pos=eye+d.Eye->GetForwardVector()*(wrist?91:104)+d.Eye->GetRightVector()*(wrist?23:3)-d.Eye->GetUpVector()*(wrist?18:22);
    Glass->SetWorldLocationAndRotation(pos,d.Eye->GetComponentRotation()+FRotator(0,180,0));Glass->SetWorldScale3D(FVector(wrist?.085:.105));
    PanelPoll-=dt;
    if(PanelPoll<=0){
        PanelPoll=.09f;FString top=wrist?TEXT("潜水观察镜    /    外海记录"):Header;
        FString line=wrist?Journal(d):Body;
        if(RollAge>=0)line=FString::Printf(TEXT("十位  %d0      个位  %d"),FMath::FloorToInt(RollAge*39)%10,FMath::FloorToInt(RollAge*67)%10);
        Heading->SetText(FText::FromString(top));Reading->SetText(FText::FromString(line));
    }
}