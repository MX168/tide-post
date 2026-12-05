#include "TidePanel.h"
#include "Components/WidgetComponent.h"
#include "Widgets/Layout/SBox.h"
void UTidePanel::Install(TSharedRef<SWidget> In){Body=In;SetColorAndOpacity(FLinearColor(Tint.R,Tint.G,Tint.B,Tint.A*Opacity));}
TSharedRef<SWidget> UTidePanel::RebuildWidget(){return Body.IsValid()?Body.ToSharedRef():SNullWidget::NullWidget;}
void USpatialWindowManager::Mount(UWidgetComponent* Surface,const TCHAR* Name,TSharedRef<SWidget> Body){
    const FString Path=FString::Printf(TEXT("/Game/TidePost/UI/%s.%s_C"),Name,Name);
    auto* Type=LoadClass<UTidePanel>(nullptr,*Path);
    auto* Panel=CreateWidget<UTidePanel>(GetWorld(),Type?Type:UTidePanel::StaticClass());
    if(Panel){Panel->Install(Body);Surface->SetWidget(Panel);}else Surface->SetSlateWidget(Body);
}
void USpatialWindowManager::Open(TArray<int32>& Windows,int32 Index) const{
    Windows.Remove(Index);while(Windows.Num()>=FMath::Clamp(MaximumOpen,1,2))Windows.RemoveAt(0);Windows.Add(Index);
}