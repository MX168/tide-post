#include "WreckInvestigation.h"
#include "Observatory.h"
#include "TidePanel.h"
#include "TideFilm.h"
#include "Camera/CameraComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInterface.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace {
FSlateFontInfo DeckFont(int size){return FSlateFontInfo(FPaths::EngineContentDir()/TEXT("Slate/Fonts/DroidSansFallback.ttf"),size);}
}
void UWreckInvestigation::BuildCard(){
    const TCHAR* sketches[]={TEXT("Hull"),TEXT("Ledger"),TEXT("Desk"),TEXT("Bag"),TEXT("Ledger"),TEXT("Compass"),TEXT("Letter"),TEXT("Arch"),TEXT("Desk"),TEXT("Letter")};
    Art.Reserve(UE_ARRAY_COUNT(sketches));
    for(const TCHAR* name:sketches){
        auto* texture=LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/TidePost/UI/T_Photo_%s"),name));
        Illustrations.Add(texture);FSlateBrush brush;brush.SetResourceObject(texture);brush.ImageSize=FVector2D(100,100);Art.Add(brush);
    }
    Card=NewObject<UWidgetComponent>(Diver,TEXT("WreckFieldNotes"));Card->SetupAttachment(Diver->GetRootComponent());
    Card->SetAbsolute(true,true,true);Card->SetWidgetSpace(EWidgetSpace::World);Card->SetBlendMode(EWidgetBlendMode::Transparent);
    Card->SetTwoSided(true);Card->SetDrawSize(FVector2D(612,336));Card->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Card->RegisterComponent();Diver->AddInstanceComponent(Card);
    if(auto* glass=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/TidePost/WreckCase/M_FieldNotesGlass")))Card->SetMaterial(0,glass);
    Card->SetTranslucentSortPriority(40);
    auto body=SNew(SHorizontalBox)
        +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top).Padding(0,7,14,0)
        [SNew(SBox).WidthOverride(82).HeightOverride(82)[SAssignNew(Picture,SImage).Image(&Art[0])]]
        +SHorizontalBox::Slot().FillWidth(1)[SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight()[SAssignNew(TitleText,STextBlock).Font(DeckFont(24)).ShadowOffset(FVector2D(1.4,1.4)).ShadowColorAndOpacity(FLinearColor(0,0,0,.94f)).ColorAndOpacity(FLinearColor(.96f,.81f,.55f))]
            +SVerticalBox::Slot().AutoHeight().Padding(0,7,0,0)[SAssignNew(BodyText,STextBlock).Font(DeckFont(22)).ShadowOffset(FVector2D(1.5,1.5)).ShadowColorAndOpacity(FLinearColor(0,0,0,.97f)).WrapTextAt(478).ColorAndOpacity(FLinearColor(.93f,.96f,.93f))]];
    auto button=[this](int index,const TCHAR* label){
        return SAssignNew(Buttons[index],SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(.025f,.105f,.12f,.94f))
            .HAlign(HAlign_Center).VAlign(VAlign_Center)[([&](){auto text=SNew(STextBlock).Font(DeckFont(22)).ColorAndOpacity(FLinearColor(.84f,.94f,.92f)).Text(FText::FromString(label));if(index==0)HintButtonText=text;return text;})()];
    };
    Diver->Windows->Mount(Card,TEXT("W_CheckCard"),SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .BorderBackgroundColor(FLinearColor(.068f,.052f,.031f,.94f)).Padding(FMargin(14,10))
        [SNew(SVerticalBox)+SVerticalBox::Slot().FillHeight(1)[body]
        +SVerticalBox::Slot().AutoHeight().Padding(96,0,0,3)[SNew(SBox).HeightOverride(29)[SAssignNew(FooterText,STextBlock).Font(DeckFont(16)).ColorAndOpacity(FLinearColor(.65f,.86f,.84f))]]
        +SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(42)[SNew(SHorizontalBox)
            +SHorizontalBox::Slot().FillWidth(1).Padding(0,0,3,0)[button(0,TEXT("线索提示  Q"))]
            +SHorizontalBox::Slot().FillWidth(1).Padding(3,0,0,0)[button(1,TEXT("关闭说明  Esc"))]]]]);
    Card->SetTintColorAndOpacity(FLinearColor(1.1f,1.1f,1.1f,1));Card->SetWorldScale3D(FVector(.088f));Card->SetVisibility(false);
}
bool UWreckInvestigation::CardVisible()const{return Card&&Card->IsVisible();}
void UWreckInvestigation::CloseCard(){
    CardUntil=0;ShowingHint=false;CardObject=INDEX_NONE;
    if(Card&&Card->IsVisible())Diver->Sound(TEXT("Panel"));
    if(Card)Card->SetVisibility(false);
}
void UWreckInvestigation::Show(int i,const FString& title,const FString& body,const FString& footer,float seconds,bool guidance){
    if(!Card||!Art.IsValidIndex(i))return;
    if(!CardVisible()&&seconds!=5.f)Diver->Sound(TEXT("Panel"));
    if(HintButtonText)HintButtonText->SetText(FText::FromString(guidance?(Diver->ReducedHints?TEXT("常显路点"):TEXT("隐藏路点")):TEXT("线索提示  Q")));
    CardObject=i;ShowingHint=guidance;CardUntil=Time+seconds;
    Picture->SetImage(&Art[i]);TitleText->SetText(FText::FromString(title));BodyText->SetText(FText::FromString(body));FooterText->SetText(FText::FromString(footer));
    AnchorCard();Card->SetVisibility(true);
}
void UWreckInvestigation::AnchorCard(){
    const auto* eye=Diver->Eye.Get();ReaderLocation=eye->GetComponentLocation();
    Card->SetWorldLocation(ReaderLocation+eye->GetForwardVector()*94+eye->GetRightVector()*28-eye->GetUpVector()*13);
    Card->SetWorldRotation(FRotationMatrix::MakeFromXZ(-eye->GetForwardVector(),eye->GetUpVector()).Rotator());
}
int UWreckInvestigation::ButtonAt(FVector origin,FVector direction,float range)const{
    if(!CardVisible())return INDEX_NONE;
    const FVector normal=Card->GetForwardVector();
    const double facing=FVector::DotProduct(normal,direction);
    if(facing>-.08)return INDEX_NONE;
    const double t=FVector::DotProduct(Card->GetComponentLocation()-origin,normal)/facing;
    if(t<0||t>range)return INDEX_NONE;
    const FVector local=Card->GetComponentTransform().InverseTransformPosition(origin+direction*t);
    const float x=306.f-local.Y,y=168.f-local.Z;
    if(y<284||y>326||x<14||x>598||FMath::Abs(x-306)<3)return INDEX_NONE;
    return x<306?0:1;
}
bool UWreckInvestigation::PanelAction(FVector origin,FVector direction,float range){
    const int index=ButtonAt(origin,direction,range);if(index==INDEX_NONE)return false;
    if(index==0&&ShowingHint){RecallLeft=0;Diver->ToggleHints();CloseCard();PlanAt=0;return true;}
    if(index==0){
        const FTransform placement=Card->GetComponentTransform();const FVector reader=ReaderLocation;
        Hint();Card->SetWorldTransform(placement);ReaderLocation=reader;
    }else CloseCard();
    return true;
}
void UWreckInvestigation::CardTick(float dt){
    if(!CardVisible())return;
    const FVector eye=Diver->Eye->GetComponentLocation();
    if(Time>CardUntil){CloseCard();return;}
    if(FVector::DistSquared(eye,ReaderLocation)>95.f*95.f){
        CloseCard();return;
    }
    if(PollAt-Time>.085f){
        if(ShowingHint&&Diver->Training<=0&&Diver->Log->Phase!=1&&Diver->Log->Phase!=3&&!(Journal->Notes&32))FooterText->SetText(FText::FromString(Bearing(CardObject)));
        FVector origin,direction;AimRay(origin,direction);const int focus=ButtonAt(origin,direction,162.f);
        for(int i=0;i<2;i++)Buttons[i]->SetBorderBackgroundColor(i==focus?FLinearColor(.09f,.27f,.29f,.97f):FLinearColor(.025f,.105f,.12f,.94f));
    }
}
