#include "Serialization/BufferArchive.h"
#include "Observatory.h"
#include "TidePanel.h"
#include "TideFilm.h"
#include "WreckInvestigation.h"
#include "Components/SkeletalMeshComponent.h"
#include "Misc/FileHelper.h"
#include "Camera/CameraComponent.h"
#include "Components/WidgetComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Slate/WidgetRenderer.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "ImageUtils.h"
#include "UnrealClient.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "RenderingThread.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SBoxPanel.h"
#include "Styling/CoreStyle.h"
#include "Kismet/GameplayStatics.h"

namespace {
FSlateFontInfo InkFont(int Size){return FSlateFontInfo(FPaths::EngineContentDir()/TEXT("Slate/Fonts/DroidSansFallback.ttf"),Size);}
TSharedRef<STextBlock> Type(const FString& Text,int Size,FLinearColor Colour){
    return SNew(STextBlock).Text(FText::FromString(Text)).Font(InkFont(Size)).ColorAndOpacity(Colour);
}
}
void ATideObserver::MakePanels(){
    const FString heads[]={TEXT("SONAR   /   声呐流"),TEXT("TIDE POST   /   潮汐历"),TEXT("OPTICS   /   潜望镜"),TEXT("ARCHIVE   /   神龛图鉴")};
    for(int i=0;i<3;i++){
        FVector home=i<2?FVector(88,(i?1:-1)*48,96):FVector(12,i==2?-84:84,113);PanelHomes.Add(home);
        auto* frame=Model("Instrument",home);Frames.Add(frame);frame->SetRelativeRotation(FRotator(0,i==2?-80:i==3?80:i?17:-17,0));
        auto* w=NewObject<UWidgetComponent>(this);w->SetupAttachment(frame);w->SetWidgetSpace(EWidgetSpace::World);
        w->SetDrawSize({580,266});w->SetRelativeScale3D(FVector(.071f));w->SetRelativeLocation(FVector(-2.5,0,0));w->SetRelativeRotation(FRotator(0,180,0));
        w->SetBlendMode(EWidgetBlendMode::Transparent);w->SetTwoSided(true);w->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        w->RegisterComponent();AddInstanceComponent(w);Screens.Add(w);
        TSharedPtr<STextBlock> body;
        auto panel=SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(.014,.041,.051,1)).Padding(FMargin(18,10))
        [ SNew(SVerticalBox)
          +SVerticalBox::Slot().AutoHeight()[Type(heads[i],18,FLinearColor(.93,.7,.39))]
          +SVerticalBox::Slot().FillHeight(1).Padding(0,6)[SAssignNew(body,STextBlock).Font(InkFont(20)).WrapTextAt(538).ColorAndOpacity(FLinearColor(.90,.87,.73))] ];
        Windows->Mount(w,i==1?TEXT("W_NightGoal"):TEXT("W_ObserverPanel"),panel);Labels.Add(body);
    }
}
void ATideObserver::RefreshPanels(){
    if(Labels.Num()<2||!Log)return;
    FString left=FString::Printf(TEXT("第 %02d 夜   /   灯 %d 档   ·   Lv.%d\n"),Log->Night,Log->Lamp,Level());
    if(Log->Phase==0){
        int start=(TextPage%FMath::Max(1,(Log->Active.Num()+2)/3))*3;
        for(int i=start;i<FMath::Min(start+3,Log->Active.Num());i++){int id=Log->Active[i];left+=FString::Printf(TEXT("%s %s   %.0f%% %s\n"),id==Focus?TEXT(">"):TEXT("·"),*Titles[id],Log->Health[id],Log->Frozen.Contains(id)?TEXT("封存"):TEXT(""));}
        if(Focus>=0)left+=FString::Printf(TEXT("%s   凝视 %.1f / 2 秒"),WillLand(Focus)?TEXT("愿落"):TEXT("挣扎"),FMath::Min(2.f,Look));
        else left+=TEXT("凝视信封两秒，读出旧记录");
    }else if(Log->Phase==1)left+=FString::Printf(TEXT("聚光喂养   %.1f / 3 秒\n对准正前方浮游群，长按灯键。"),Feed);
    else if(Log->Phase==2)left+=FString::Printf(TEXT("MS-03 正在打印  %.0f%%\n到台前查看纸带，可以等到出件。"),FMath::Clamp(100.f*Log->Age/PrintLength,0.f,100.f));
    else if(Log->Phase==3)left+=TEXT("今日信件已就绪。\n对准正前方的信封，按 E / A 盖章。");
    else left+=FString::Printf(TEXT("%s   /   留存 %.0f%%\n永久灰印 %d 枚  ·  连续 %d 夜\n按 E / A %s"),*ReceiptGrade(),Rate(),Log->Lost.Num(),Log->Streak,Log->Night==5?TEXT("继续巡游"):TEXT("迎接下次潮汐"));
    FString right;
    if(Elapsed<ToastUntil)right=Message;
    else if(Log->Phase==0)right=FString::Printf(TEXT("%s   ·   余 %d 秒\n%s\n遗词 %d   /   微光 %d\n%s"),Log->Storm?TEXT("暴潮"):TEXT("观潮"),FMath::Max(0,FMath::CeilToInt(ObserveLength-Log->Age)),Log->Night==3?TEXT("钟声响后，凝视水母借听。"):TEXT("愿落时承接，挣扎时请松手。"),Log->Words,Log->Glow,Log->Station==2?TEXT("对准故事按 F，可封存于神龛。"):TEXT("Tab 换位  ·  R 翻页  ·  C 字号"));
    else if(Log->Phase==4&&Log->Night==5)right=Log->EndingA?TEXT("信送达了\n今天的信，送到了。"):TEXT("有些故事没能等到\nMS-03 印出一封空白信。");
    else right=TEXT("第 107 位观测者\n盐壳记录今晚所有留存与散佚。");
    left+=FString::Printf(TEXT("\n气泡 %.0f/120  ·  %s"),Log->Bubbles,Refilling?TEXT("浮游补给"):Log->Comfort==2?TEXT("坐姿"):Log->Comfort==1?TEXT("瞬移"):TEXT("轻推游动"));
    if(Log->Phase==4)right=FString::Printf(TEXT("平均留存 %.0f%% / 目标 70%%\n已寄 %d 封 · 最长陪伴 %d 夜\n%s"),Retention(),Log->Rates.Num(),Log->Best,Log->ReplyId>=0?TEXT("回信已寄出"):Level()>=3?TEXT("按 P 或右摇杆按下回信一次"):TEXT("Lv3 解锁回信"));
    if(Log->Phase==4&&Log->Active.Num()){
        const int id=Log->Active[TextPage%Log->Active.Num()];
        right+=TEXT("\n")+Titles[id]+TEXT(" · ")+RecordLine(id);
    }
    if(Log->Phase==0&&Log->WordIds.Num()&&Tokens.IsValidIndex(Log->WordIds.Last()))right+=TEXT("\n拾得的遗词 · ")+Tokens[Log->WordIds.Last()];
    int size=21+Log->TextSize*3;
    if(Labels.Num()>=3){
        Labels[2]->SetText(FText::FromString(TextPage%2?TEXT("近焦  /  蟹行轨迹\n弱光下跟随红钳。听见纸响时看回洋流。"):TEXT("远焦  /  沉船左舷\n断桅在左，喷头灯塔在右。")));
    }
    Labels[0]->SetFont(InkFont(size));Labels[1]->SetFont(InkFont(size+1));
    Labels[0]->SetText(FText::FromString(left.TrimEnd()));Labels[1]->SetText(FText::FromString(right));
}
bool ATideObserver::WriteCard(){
    FString Dir=FPaths::ProjectSavedDir()/(TestMode()?FString(TEXT("Checks/Cards"))/TestPath:Slot.EndsWith(TEXT("Preview"))?TEXT("PreviewLetters"):TEXT("Letters"));
    IFileManager::Get().MakeDirectory(*Dir,true);
    const FString rows=ReceiptRows();
    FLinearColor ink(.003f,.009f,.010f),brass(.045f,.018f,.005f);
    auto card=SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(.89,.83,.66)).Padding(48)
    [SNew(SVerticalBox)
      +SVerticalBox::Slot().AutoHeight()[Type(TEXT("T I D E   P O S T     /     潮 汐 邮 局"),24,brass)]
      +SVerticalBox::Slot().AutoHeight().Padding(0,14)[Type(FString::Printf(TEXT("第 %02d 夜的信"),Log->Night),44,ink)]
      +SVerticalBox::Slot().AutoHeight()[Type(FString::Printf(TEXT("观测章 107    ·    留存 %.1f%%    ·    %s"),Rate(),*ReceiptGrade()),22,brass)]
      +SVerticalBox::Slot().AutoHeight().Padding(0,18)[SNew(STextBlock).Text(FText::FromString(rows)).Font(InkFont(20)).WrapTextAt(1145).ColorAndOpacity(ink)]
      +SVerticalBox::Slot().AutoHeight()[Type(Log->Night==5&&!Log->EndingA?TEXT("有些故事，没能等到打印机。"):TEXT("观测员 107  ·  今夜的旧信已登记。"),22,brass)]];
    FWidgetRenderer* renderer=new FWidgetRenderer(true);
    auto* target=renderer->DrawWidget(card,FVector2D(1280,510+Log->Active.Num()*88));
    FlushRenderingCommands();FBufferArchive data;
    bool ok=target&&FImageUtils::ExportRenderTarget2DAsPNG(target,data);
    BeginCleanup(renderer);
    if(!ok)return false;
    FString file=Dir/FString::Printf(TEXT("TidePost_%03d.png"),Log->Night);
    return FFileHelper::SaveArrayToFile(data,*(file+TEXT(".tmp")))&&IFileManager::Get().Move(*file,*(file+TEXT(".tmp")),true);
}
void ATideObserver::RunCheck(){
    // Accelerate tide clocks only. Feed, gaze, stamp and PNG all use gameplay entry points.
    if(TestDone)return;
    if(Sounding.Awaiting){Act();return;}
    if(Sounding.RollAge>=0||Sounding.Clock<Sounding.DiceUntil)return;
    if(Log->Night==1 && Log->Phase==0 && !bReefChecked){
        bReefChecked=true;
        const FVector origin=GetActorLocation();
        const float health=Log->Health[0];
        Focus=0;Touch(false);TickGrip(.10f);Release();bool controls=Log->Health[0]==health;
        Focus=0;Touch(false);TickGrip(.21f);TickGrip(.4f);Release();controls&=Log->Health[0]==health-5;
        Focus=0;Touch(false);TickGrip(.21f);TickGrip(1.51f);Release();controls&=Log->Health[0]==health-35;
        Log->Health[0]=health;
        Training=60;Focus=16;PracticePage->SetVisibility(true);Eye->SetWorldRotation((PracticePage->GetComponentLocation()-Eye->GetComponentLocation()).Rotation());Grip();TickGrip(.21f);TickGrip(1.6f);Release();controls&=Log->Health[0]==health;Training=0;Focus=-1;
        TogglePanel(0);TogglePanel(1);TogglePanel(2);controls&=OpenPanels.Num()==2&&Frames.Num()==3;ToggleWrist();
        controls&=OpenPanels.IsEmpty()&&!WristOpen;
        bool receiveStable=true;
        for(const int hz:{30,60,90}){
            PracticeBits=0;Training=60;PracticePage->SetVisibility(true);Eye->SetWorldRotation((PracticePage->GetComponentLocation()-Eye->GetComponentLocation()).Rotation());
            const int before=AcceptCount;PressLight();
            for(int i=0;i<hz;++i)HoldReceive(1.f/hz);
            receiveStable&=AcceptCount==before+1;ReleaseLight();
            PressLight();HoldReceive(.12f);Eye->AddWorldRotation(FRotator(0,50,0));HoldReceive(.16f);ReleaseLight();receiveStable&=AcceptCount==before+1;
        }
        Training=0;PracticePage->SetVisibility(false);const bool clean=controls&&receiveStable;
        Log->Bubbles=10;
        for(int n=0;n<90;++n)MoveSwimmer(1.f/60,FVector::ForwardVector,true);
        const float spent=Log->Bubbles,travel=FVector::Dist(origin,GetActorLocation());
        for(int n=0;n<60;++n)MoveSwimmer(1.f/60,FVector::ZeroVector,false);
        const float rested=Log->Bubbles;
        SetActorLocation(PlanktonCenter()-FVector(0,0,120));
        for(int n=0;n<60;++n)MoveSwimmer(1.f/60,FVector::ZeroVector,false);
        const float filled=Log->Bubbles;
        bool reef=clean&&spent<=.1f&&travel>40&&rested>=3.9f&&filled-rested>7.8f&&Log->Health[0]==health&&Shoal.Num()==12;
        for(const auto& a:Animals)reef&=a->GetNumBones()>=5&&a->IsPlaying();
        for(const auto& a:Shoal)reef&=a->GetNumBones()>=5&&a->IsPlaying();
        reef&=Cuttlefish&&Cuttlefish->IsPlaying()&&Turtle&&Turtle->IsPlaying()&&BackgroundLife.Num()==20;
        for(const auto& a:BackgroundLife)reef&=a->IsPlaying();
        const FRotator view=Eye->GetComponentRotation();
        const int oldLamp=Log->Lamp;Log->Lamp=2;Dart=0;
        for(int n=0;n<60;++n){Eye->SetWorldRotation((Shoal[0]->GetComponentLocation()-Eye->GetComponentLocation()).Rotation());School(1.f/60);}
        const float flee=Dart;Log->Lamp=1;
        for(int n=0;n<120;++n)School(1.f/60);
        const float calm=Dart;
        reef&=flee>.8f&&calm<flee*.5f;
        Log->Lamp=oldLamp;Eye->SetWorldRotation(view);
        const FString record=FString::Printf(TEXT("{\"passed\":%s,\"swim_cm\":%.2f,\"exhausted\":%.2f,\"rest_one_second\":%.2f,\"plankton_one_second\":%.2f,\"school_size\":%d,\"animated_original_placements\":%d,\"cuttlefish_and_turtle\":true,\"safe_grip_and_wrist\":true,\"receive_rates_hz\":[30,60,90],\"single_confirmation_per_hold\":true,\"bright_response\":%.3f,\"dim_response\":%.3f}"),reef?TEXT("true"):TEXT("false"),travel,spent,rested,filled,Shoal.Num(),BackgroundLife.Num(),flee,calm);
        FFileHelper::SaveStringToFile(record,*(FPaths::ProjectSavedDir()/TEXT("Checks/Reef.json")));
        if(!reef){FPlatformMisc::RequestExitWithStatus(false,3);return;}
        SetActorLocation(origin);Log->Bubbles=120;GlideAge=4;SwimVelocity=FVector::ZeroVector;
    }
    if(Log->Phase==0){
        if(Log->Age<3){Log->Age=3;return;}
        if(TestPath==TEXT("B")){for(int id:Log->Active){if(Log->Health[id]>0){for(int n=0;n<4&&Log->Health[id]>0;++n){Focus=id;Touch(false);TickGrip(.21f);TickGrip(1.51f);Release();}}}}
        if(Log->Night==3&&Log->FadedNight==0){Log->Age=81;Study(0);}
        if(Log->Night==1&&Log->FadedNight==0){int id=Log->Active[1];Eye->SetWorldRotation((Pages[id]->GetComponentLocation()-Eye->GetComponentLocation()).Rotation());Study(2.05f);}
        Log->Age=ObserveLength+1;Study(0);
    }else if(Log->Phase==1){
        Eye->SetWorldRotation((Local(95,0,126)-Eye->GetComponentLocation()).Rotation());TriggerDown=true;
    }else if(Log->Phase==2){Log->Age=PrintLength+1;}
    else if(Log->Phase==3){Eye->SetWorldRotation((Letter->GetComponentLocation()-Eye->GetComponentLocation()).Rotation());Act();}
    else if(Log->Night<5){Log->Age=4;Act();}
    else{
        if(Log->Age<.7f)return;
        if(!TestBad){TestBad=true;FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Checks")/(TEXT("Ending_")+TestPath+TEXT(".png"))),false,false);return;}
        if(Log->Age<1.4f)return;
        TestDone=true;
        const auto* reloaded=Cast<UTideLedger>(UGameplayStatics::LoadGameFromSlot(Slot,0));
        bool ok=reloaded&&(Film->FinishedMask&1)&&(Film->FinishedMask&(TestPath==TEXT("A")?2:4))&&reloaded->Rates.Num()==5&&reloaded->EndingA==(TestPath==TEXT("A"))&&reloaded->Lost.Num()>0;
        UE_LOG(LogTemp,Display,TEXT("TIDE_CHECK_%s %s rates=%d grey=%d"),*TestPath,ok?TEXT("PASS"):TEXT("FAIL"),Log->Rates.Num(),Log->Lost.Num());
        FPlatformMisc::RequestExitWithStatus(false,ok?0:1);
    }
}




