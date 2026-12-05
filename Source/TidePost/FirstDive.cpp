#include "Observatory.h"
#include "TideEdition.h"
#include "TideFilm.h"
#include "PostHandbook.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "UnrealClient.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Internationalization/StringTableRegistry.h"
FString ATideObserver::Cue(FName key)const{
    const auto* row=DialogueData?DialogueData->FindRow<FTideDialogue>(key,TEXT("Caption"),false):nullptr;
    return FText::FromStringTable(TEXT("/Game/TidePost/Data/ST_Captions.ST_Captions"),row?row->CaptionKey.ToString():key.ToString()).ToString();
}
void ATideObserver::LoadNightSettings(){
    if(auto* row=NightData?NightData->FindRow<FTideNight>(*FString::FromInt(Log->Night),TEXT("Night"),false):nullptr){
        ObserveLength=FMath::Max(1.f,row->ObservationSeconds);PrintLength=FMath::Max(1.f,row->PrintSeconds);
    }
}
int32 ATideObserver::ReceiveTarget(float angle)const{
    if(!Log||Log->Phase!=0||!Eye)return INDEX_NONE;
    int best=INDEX_NONE;double dot=FMath::Cos(FMath::DegreesToRadians(angle));
    auto test=[&](int i,UStaticMeshComponent* page){
        if(!page||!page->IsVisible())return;
        const FVector v=page->GetComponentLocation()-Eye->GetComponentLocation();
        const double align=FVector::DotProduct(v.GetSafeNormal(),Eye->GetForwardVector());
        if(align>=dot&&v.Size()<(Level()>=4?185.:135.)){best=i;dot=align;}
    };
    if(Training>0){if(PracticeReady())test(16,PracticePage);}else for(int id:Log->Active)if(Log->Health[id]>0&&!Log->Frozen.Contains(id))test(id,Pages[id]);
    return best;
}
void ATideObserver::PracticeAccept(){if(!PracticeReady()||(PracticeBits&1))return;PracticeBits|=1;Save();++AcceptCount;SoundAt(TEXT("Receive"),PracticePage->GetComponentLocation());Tell(Cue("Accepted"),3);}
void ATideObserver::HoldReceive(float dt){
    LightPressAge+=dt;if(AcceptFired||Log->Phase!=0)return;
    const int candidate=ReceiveTarget(ReceiveId>=0?14.f:10.f);
    if(ReceiveId<0){ReceiveAge=0;ReceiveId=candidate;ReadyAtPress=candidate>=0&&WillLand(candidate);}
    if(ReceiveId<0)return;
    if(candidate!=ReceiveId){
        ReceiveGrace+=dt;if(ReceiveGrace>.14f){ReceiveId=-1;ReadyAtPress=false;LightPressAge=0;ReceiveGrace=0;}return;
    }
    ReceiveGrace=0;ReceiveAge+=dt;ReadyAtPress|=WillLand(ReceiveId);
    if(!ReadyAtPress||ReceiveAge<.32f)return;
    AcceptFired=true;
    if(Training>0){PracticeAccept();return;}
    Focus=ReceiveId;Touch(true);
}
void ATideObserver::SkipFilm(){
    if(!Film->Active()||!Film->CanSkip)return;const int kind=Film->Kind;Film->Finish();
    if(kind==0){Log->OpeningSeen=true;if(Training>0)Tell(Cue("Rules"),9);Sounding.Invite(*this);}else Log->EndingSeen=true;Save();
}
void ATideObserver::JourneyTick(float dt){
    if(Sounding.Awaiting){Act();return;}
    JourneyAge+=dt;auto aim=[this](FVector target){Eye->SetWorldRotation((target-Eye->GetComponentLocation()).Rotation());};
    auto* fs=&IFileManager::Get();
    const FString dir=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Journey"));fs->MakeDirectory(*dir,true);
    if(Training>0){
        if(Training>57){if(Training<59&&!fs->FileExists(*(dir/TEXT("FirstInstructions.png")))&&!FScreenshotRequest::IsScreenshotRequested())FScreenshotRequest::RequestScreenshot(dir/TEXT("FirstInstructions.png"),true,false);return;}
        aim(PracticePage->GetComponentLocation());
        if(JourneyStage==0){PressLight();JourneyStage=1;}
        else if(JourneyStage==1&&(PracticeBits&1)){ReleaseLight();Grip();JourneyStage=2;}
        else if(JourneyStage==2&&GripAge>.35f){Release();JourneyStage=3;}
        else if(JourneyStage==3&&Training<54){Dial();OpenHandbook();JourneyStage=4;}
        else if(JourneyStage==4&&Training<53){Dial();FScreenshotRequest::RequestScreenshot(dir/TEXT("Handbook.png"),true,false);JourneyStage=5;}
        else if(JourneyStage==5&&Training<52){for(int i=0;i<4;++i)PageIndex();JourneyStage=6;}
        return;
    }
    if(Log->Phase==0&&Log->Night==1&&!JourneyAccepted){
        int id=Log->Active[0];const FVector target=Pages[id]->GetComponentLocation();aim(target);
        if(FVector::Dist(Eye->GetComponentLocation(),target)>112)MoveSwimmer(dt,(target-Eye->GetComponentLocation()).GetSafeNormal(),false);
        if(!TriggerDown)PressLight();
        if(Log->Full.Contains(id)){JourneyAccepted=true;ReleaseLight();}
    }
    if(Log->Phase==0&&FParse::Param(FCommandLine::Get(),TEXT("TideWaitAtPrinter"))&&Log->Age>NextTideAge()+1.f&&(Log->Night>1||JourneyAccepted)){
        aim(Shell->GetComponentLocation());Act();
    }
    if(Log->Phase==1){aim(Local(95,0,126));if(!TriggerDown)PressLight();}
    if(Log->Phase==2&&TriggerDown)ReleaseLight();
    if(Log->Phase==2&&FParse::Param(FCommandLine::Get(),TEXT("TideWaitAtPrinter"))&&Log->Age>=24){aim(Letter->GetComponentLocation());Act();}
    if(Log->Phase==3){aim(Letter->GetComponentLocation());Act();}
    else if(Log->Phase==4&&Log->Age>=3){
        if(Log->Night<5){Act();return;}
        if(!Log->EndingSeen)return;
        auto* saved=Cast<UTideLedger>(UGameplayStatics::LoadGameFromSlot(Slot,0));
        const FString cards=FPaths::ProjectSavedDir()/(Slot.EndsWith(TEXT("Preview"))?TEXT("PreviewLetters"):TEXT("Letters"));
        TArray<FString> files;fs->FindFiles(files,*(cards/TEXT("TidePost_*.png")),true,false);
        const bool ok=saved&&saved->EndingSeen&&saved->Rates.Num()==5&&saved->Lost.Contains(10)&&JourneyAccepted&&(PracticeBits&31)==31&&Handbook->Painted>0&&JourneyStage==6&&files.Num()==5&&(Film->FinishedMask&1);
        FString summary=FString::Printf(TEXT("{\"passed\":%s,\"five_nights\":%d,\"cards\":%d,\"tutorial_bits\":%d,\"received_live_page\":%s,\"accept_events\":%d,\"opening_and_end_mask\":%d,\"elapsed_gameplay_seconds\":%.2f,\"clock_multiplier\":%.0f}"),ok?TEXT("true"):TEXT("false"),Log->Rates.Num(),files.Num(),PracticeBits,JourneyAccepted?TEXT("true"):TEXT("false"),AcceptCount,Film->FinishedMask,JourneyAge,ClockRate);
        FFileHelper::SaveStringToFile(summary,*(dir/TEXT("Journey.json")));FPlatformMisc::RequestExitWithStatus(false,ok?0:9);
    }
}