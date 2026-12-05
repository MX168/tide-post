#include "PostHandbook.h"
#include "Observatory.h"
#include "WreckInvestigation.h"
#include "TideFilm.h"
#include "Camera/CameraComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/CoreStyle.h"
#include "Engine/Texture2D.h"
namespace {
FSlateFontInfo Ink(int n){return FSlateFontInfo(FPaths::EngineContentDir()/TEXT("Slate/Fonts/DroidSansFallback.ttf"),n);}
const TCHAR* const Chapter[]={TEXT("七号邮路  /  阿澄的家书"),TEXT("回音湾  /  随信夹页"),TEXT("值夜簿  /  守住旧信"),TEXT("外海调查  /  水听记录")};
}
void UPostHandbook::Initialize(ATideObserver* p){
    Diver=p;const bool vr=UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled();
    const auto* brush=FCoreStyle::Get().GetBrush("WhiteBrush");
    Paper=LoadObject<UTexture2D>(nullptr,TEXT("/Game/TidePost/UI/T_LogPaper.T_LogPaper"));PaperBrush.SetResourceObject(Paper);
    Sheet=SNew(SBox).WidthOverride(vr?440.f:442.f)[SNew(SBorder).BorderImage(brush).BorderBackgroundColor(FLinearColor(.48,.38,.24,.97)).Padding(FMargin(3,1,1,1))[
      SNew(SBorder).BorderImage(Paper?&PaperBrush:brush).BorderBackgroundColor(FLinearColor(1,1,1,.98)).Padding(FMargin(15,10))[
      SNew(SVerticalBox)+SVerticalBox::Slot().AutoHeight()[SAssignNew(Heading,STextBlock).Font(Ink(vr?23:22)).ColorAndOpacity(FLinearColor(.16,.09,.035))]
      +SVerticalBox::Slot().AutoHeight().Padding(0,5)[SAssignNew(Lines,STextBlock).Font(Ink(vr?23:22)).WrapTextAt(vr?400:400).ColorAndOpacity(FLinearColor(.048,.042,.034))]
      +SVerticalBox::Slot().AutoHeight()[SAssignNew(Keys,STextBlock).Font(Ink(vr?17:16)).WrapTextAt(vr?400:400).ColorAndOpacity(FLinearColor(.20,.15,.095))]]]];
    if(vr){
        Surface=NewObject<UWidgetComponent>(Diver);Surface->SetWidgetSpace(EWidgetSpace::World);Surface->SetDrawSize({444,282});Surface->SetTwoSided(true);Surface->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Surface->SetBlendMode(EWidgetBlendMode::Transparent);Surface->RegisterComponent();Diver->AddInstanceComponent(Surface);Surface->SetSlateWidget(Sheet);Surface->SetWorldScale3D(FVector(.086));Surface->SetVisibility(false);
    }else if(GEngine&&GEngine->GameViewport){
        Overlay=SNew(SOverlay)+SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(26,0,0,26)[Sheet.ToSharedRef()];GEngine->GameViewport->AddViewportWidgetContent(Overlay.ToSharedRef(),22);
    }
    Sheet->SetVisibility(EVisibility::Collapsed);
}
void UPostHandbook::Toggle(){Page=Page<0?0:-1;Refresh=0;Anchored=false;}
bool UPostHandbook::Next(){if(Page<0)return false;Page=Page<3?Page+1:-1;Refresh=0;Anchored=false;return true;}
void UPostHandbook::Update(float dt){
    if(!Diver||!Sheet)return;Age+=dt;Refresh-=dt;if(Refresh>0)return;Refresh=.12f;
    auto* p=Diver.Get();const auto* log=p->Log.Get();if(!log)return;
    const bool vr=Surface!=nullptr;FString title,body,keys;
    if(Page>=0){title=Chapter[Page];keys=vr?TEXT("摊掌跟随此页 · 左 X 翻页"):TEXT("Q 跟随此页   ·   R 翻页   ·   J 合上");}
    if(Page==0){body=p->Investigation->RouteChapter()+TEXT("\n")+p->Investigation->StoryLead();}
    else if(Page==1){body=p->Investigation->ReefEntry();keys=vr?TEXT("签收后摊掌寻夹页地标   ·   左 X 翻页"):TEXT("签收后按 Q 寻夹页地标   ·   R 翻页   ·   J 收起");}
    else if(Page==2)body=p->Investigation->ShiftLead();
    else if(Page==3)body=p->Sounding.Journal(*p);
    else if(Page<0&&p->Training>0){
        title=TEXT("观测员 107  /  第一班值夜");
        if(!(p->PracticeBits&1)){body=TEXT("今晚你替前任守灯。先接住这张测试页。看向绿环，按住直到听见纸响。");keys=vr?TEXT("长按右扳机承接   ·   强光会褪墨"):TEXT("长按鼠标左键承接   ·   强光会褪墨");}
        else if(!(p->PracticeBits&4)){body=TEXT("接住了。现在握住它，看见红环便松手。握得太久也可以松开重试，练习纸会还原。");keys=vr?TEXT("轻按并松开右握把"):TEXT("轻按并松开鼠标右键");}
        else if(log->Lamp==2){body=TEXT("二档照得更远。看看沉船，再照回测试页：纸上墨迹在变淡。换回一档，看字慢慢回来。");keys=vr?TEXT("轻扣右扳机换回一档"):TEXT("按 L 换回一档");}
        else if(!(p->PracticeBits&8)){body=TEXT("你手里的是值夜人的探照灯。现在是一档读信光。换到二档，扫过前方的船木，再看测试页。");keys=vr?TEXT("轻扣右扳机换档"):TEXT("按 L 切换二档");}
        else{body=TEXT("墨迹回来了。真的旧信经不起久照。带上灯，去左前方码头小桌找阿澄的转运单。");keys=vr?TEXT("左摇杆游动   ·   右扳机调查"):TEXT("WASD 游动   ·   E 调查");}
        if(p->Elapsed<p->SkipConfirmUntil){body=TEXT("要直接接班吗？再按一次跳过练习，或继续用测试页练手。");}
        if(!(p->PracticeBits&4)&&p->SafetyFlash>.01f&&(p->PracticeBits&2)&&!p->Gripping)body=TEXT("刚才握得太久了。测试页已经还原。再握一次，看见红环就松开。");
        keys+=vr?TEXT("  ·  右 A 两次跳过"):TEXT("  ·  E 两次跳过");
    }else if(Page<0){
        title=FString::Printf(TEXT("值夜簿  /  第 %d 夜"),log->Night);
        if(log->Phase==0){
            const int route=p->Investigation->SelectedRoute();
            if(route==4){title+=TEXT(" · 外海调查");body=p->Sounding.Journal(*p);}
            else if(route==2&&p->Investigation->Signed()){title+=TEXT(" · 回音湾夹页");body=p->Investigation->ReefEntry();}
            else if(route==3||(route!=1&&(log->Night==5||p->Investigation->Signed()))){title+=TEXT(" · 值夜旧信");body=p->Investigation->ShiftLead();}
            else {title+=TEXT(" · 七号家书");body=p->Investigation->StoryLead();}
            keys=vr?TEXT("沿青蓝光点游   ·   摊掌找路   ·   双击左 X 打开手册"):TEXT("沿青蓝光点游   ·   Q 找路   ·   H 收起光点");}
        else if(log->Phase==1){body=TEXT("潮钟响了。MS-03 在观测台等你，向它面前的齿轮浮游持续送光三秒。");keys=vr?TEXT("对准浮游长按右扳机"):TEXT("对准浮游长按左键三秒");}
        else if(log->Phase==2){const TCHAR* errands[]={TEXT("去左侧小桌看看阿澄的转运单。"),TEXT("分信桌的小瓶和船尾罗盘里，各藏着一声轻敲。"),TEXT("在观测台右侧停一会儿，水母可能记得那阵钟声。"),TEXT("码头右前的水听铜盘里，还留着上一次录音。"),TEXT("翻翻腕表，看看你为谁留下了一行字。")};
            body=FString(TEXT("纸带正在吃墨。"))+errands[FMath::Clamp(log->Night-1,0,4)]+TEXT("也可回台前等出件。");
            keys=vr?TEXT("对准纸带按右 A"):TEXT("对准纸带按 E 查看");}
        else if(log->Phase==3){body=TEXT("信写好了。回到观测台，对准眼前的信封，亲手盖下这一夜的邮戳。");keys=vr?TEXT("右 A 盖章"):TEXT("E 盖章");}
        else{body=FString::Printf(TEXT("值夜旧信 · 本夜留存 %.0f%%。\n"),p->Rate())+(p->Investigation->Signed()?TEXT("七号家书已有阿澄的签收印。夹页可在手册第二页重访。"):p->Investigation->StoryLead());keys=vr?TEXT("右 A 继续"):TEXT("E 继续   ·   J 重读手册");}
    }
    if(Page<0&&p->Training<=0&&log->Phase==0&&log->Age>=p->NextTideAge())keys+=TEXT(" · 观测台盐钟可提前收潮");
    const FString key=title+body;if(key!=Last){Last=key;Life=12;Anchored=false;}else Life-=.12f;
    bool visible=(p->Training<=0||p->PracticeReady())&&!p->Film->Active()&&!p->Investigation->CardVisible()&&(Page>=0||p->Training>0||Age<90||Life>0);
    Heading->SetText(FText::FromString(title));Lines->SetText(FText::FromString(body));Keys->SetText(FText::FromString(keys));Sheet->SetVisibility(visible?EVisibility::HitTestInvisible:EVisibility::Collapsed);
    if(visible)++Painted;
    if(Surface){
        Surface->SetVisibility(visible);const FVector eye=p->Eye->GetComponentLocation(),point=eye+p->Eye->GetForwardVector()*125-p->Eye->GetRightVector()*37-p->Eye->GetUpVector()*24;
        if(visible&&(!Anchored||FVector::Dist(Surface->GetComponentLocation(),point)>58)){Surface->SetWorldLocation(point);Surface->SetWorldRotation((eye-point).Rotation());Anchored=true;}
    }
}
void UPostHandbook::Shutdown(){if(Overlay&&GEngine&&GEngine->GameViewport)GEngine->GameViewport->RemoveViewportWidgetContent(Overlay.ToSharedRef());if(Surface)Surface->DestroyComponent();Overlay.Reset();Sheet.Reset();}