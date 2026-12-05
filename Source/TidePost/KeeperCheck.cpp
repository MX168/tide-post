#include "KeeperCheck.h"
#include "Observatory.h"
#include "TideFilm.h"
#include "PostHandbook.h"
#include "WreckInvestigation.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"

void FTideKeeperCheck::Run(ATideObserver* d,const FString& dir){
    if(!d||!d->Log||d->Elapsed<1.5)return;
    auto* log=d->Log.Get();auto* route=d->Investigation.Get();
    auto aim=[&](FVector p){d->Eye->SetWorldRotation((p-d->Eye->GetComponentLocation()).Rotation());};
    auto pose=[&](FVector eye,FVector p){d->SetActorLocation(d->GetActorLocation()+eye-d->Eye->GetComponentLocation());aim(p);};
    auto json=MakeShared<FJsonObject>();bool ok=true;
    auto record=[&](const TCHAR* label,bool result){json->SetBoolField(label,result);ok&=result;};
    auto proof=[&](const TCHAR* name){
        const FString file=FPaths::ProjectSavedDir()/TEXT("Letters")/FString::Printf(TEXT("TidePost_%03d.png"),log->Night);
        return d->WriteCard()&&IFileManager::Get().Copy(*(dir/(FString(name)+TEXT(".png"))),*file)==COPY_OK;
    };

    d->Training=60;log->TutorialPending=true;d->PracticeBits=0;d->Sounding.Invite(*d);
    d->ReviewTick(.1f);record(TEXT("die_hides_practice"),d->Sounding.Awaiting&&!d->PracticePage->IsVisible());
    d->Act();d->Sounding.Tick(*d,1.05);d->ReviewTick(.1f);
    record(TEXT("result_has_own_stage"),log->ListenDie>0&&!d->PracticeReady()&&!d->PracticePage->IsVisible());
    d->Sounding.Tick(*d,4.2);d->ReviewTick(.1f);aim(d->PracticePage->GetComponentLocation());
    for(int i=0;i<75;++i)d->ReviewTick(1.f);
    record(TEXT("idle_75_seconds_keeps_tutorial"),d->Training>0&&d->PracticePage->IsVisible()&&d->PracticeBits==0);
    d->Dial();record(TEXT("cannot_skip_steps_by_dialing"),!(d->PracticeBits&24));
    d->PressLight();d->HoldReceive(.42f);d->ReleaseLight();
    d->Grip();d->TickGrip(.21f);d->TickGrip(1.6f);d->Release();
    record(TEXT("overlong_grip_can_retry"),(d->PracticeBits&3)==3&&!(d->PracticeBits&4)&&d->SafetyFlash>0);
    d->Grip();d->TickGrip(.21f);d->TickGrip(.29f);d->Release();
    record(TEXT("half_second_release"),(d->PracticeBits&7)==7);
    auto* saved=Cast<UTideLedger>(UGameplayStatics::LoadGameFromSlot(d->Slot,0));
    record(TEXT("mid_tutorial_checkpoint"),saved&&saved->TutorialPending&&saved->TutorialSteps==7&&saved->ListenDie==log->ListenDie);
    d->Dial();d->Dial();d->ReviewTick(.01f);
    record(TEXT("all_practice_steps_required"),d->Training==0&&!log->TutorialPending);
    d->Training=60;d->PracticeBits=0;d->SkipPractice();const bool first=d->Training>0;d->SkipPractice();
    record(TEXT("skip_requires_confirmation"),first&&d->Training==0);

    log->Night=1;d->StartNight();log->Active={0,1,2};
    const bool protectedOnly=!d->RecordLine(0).Contains(d->Stories[0])&&d->RecordLine(0).Contains(TEXT("未拆读"));
    d->ReadStory(0);const FString half=d->RecordLine(0);d->Focus=1;d->Touch(true);
    record(TEXT("receipt_distinguishes_unread_gaze_and_receive"),protectedOnly&&half.Contains(TEXT("半句"))&&!half.Contains(d->Stories[0])&&d->RecordLine(1).Contains(d->Stories[1])&&proof(TEXT("01_ReadAndUnopened")));
    d->SetPhase(1);d->UpdateFeed(1.12f,true);d->UpdateFeed(.35f,false);
    const float steady=d->Feed;d->UpdateFeed(.90f,false);
    record(TEXT("feed_grace_then_gentle_decay"),steady>1.1f&&d->Feed>.5f&&d->Feed<steady);
    d->UpdateFeed(3.f,true);d->PositionObjects(0);aim(d->Letter->GetComponentLocation());
    d->Act();const bool wet=log->Phase==2&&!d->WristOpen;
    log->Age=32;d->Act();const bool confirm=log->Phase==2&&d->PrinterConfirmUntil>d->Elapsed;
    d->Act();record(TEXT("paper_exam_two_press_wait_then_separate_stamp"),wet&&confirm&&log->Phase==3&&log->Rates.IsEmpty());
    log->Night=3;d->StartNight();log->Age=80.2f;d->Study(.01f);const bool bell=log->Lost.Contains(10)&&d->EchoBellAt>=0;
    log->Night=4;d->StartNight();d->SetPhase(2);d->PositionObjects(0);log->Lamp=1;
    const FVector jelly=d->Animals[1]->GetComponentLocation();pose(jelly+FVector(-88,-20,8),jelly);d->UpdateEcho(2.1f);d->UpdateEcho(2.2f);
    record(TEXT("late_jelly_echo_once_gray_persists"),bell&&log->Health[10]==0&&log->Lost.Contains(10)&&log->EchoedRecords==TArray<int>{10}&&d->RecordLine(10).Contains(d->Stories[10]));
    log->Night=5;d->StartNight();
    record(TEXT("fifth_revisits_personal_page"),d->HomecomingPage()==1);
    d->ReadStory(1);record(TEXT("fifth_visit_resolves"),log->FifthRevisited==1&&d->HomecomingPage()<0);

    log->Active.Reset();log->Frozen.Reset();log->Lost.Reset();log->Health.Init(0,16);
    for(int id=0;id<16;++id)log->Lost.Add(id);
    record(TEXT("empty_all_lost_zero"),d->Rate()==0&&d->ReceiptGrade()==TEXT("全数散佚")&&proof(TEXT("02_AllLost")));
    for(int id=0;id<16;++id){log->Frozen.Add(id);log->Health[id]=100;}log->Lost.Reset();
    record(TEXT("empty_all_sealed_100"),d->Rate()==100&&d->ReceiptGrade()==TEXT("封存回执")&&proof(TEXT("03_AllSealed")));
    for(int id=8;id<16;++id){log->Frozen.Remove(id);log->Health[id]=0;log->Lost.Add(id);}
    record(TEXT("empty_half_sealed_50"),d->Rate()==50&&d->ReceiptGrade()==TEXT("封存与散佚")&&proof(TEXT("04_Mixed")));
    log->Rates={70,70,70,70,70};const bool threshold=d->Retention()>=70.f;log->Rates[4]=69;
    record(TEXT("ending_boundary_70"),threshold&&d->Retention()<70.f);

    const float avg=d->Retention();auto* j=route->Journal.Get();
    j->Notes=0;j->GuidedRoute=0;log->SoundingClues=1;route->Apply(int(EWreckObject::Chart));route->CloseCard();
    record(TEXT("chart_front_only_family"),(j->Notes&4)&&log->SoundingClues==1);
    j->Notes=0;d->Handbook->Page=3;d->CaseHint();d->CaseClose();route->Apply(int(EWreckObject::Chart));
    record(TEXT("chart_reverse_only_offshore"),j->Notes==0&&log->SoundingClues==3);
    auto& s=d->Sounding;const FVector rim=s.Hollow+FVector(-250,-160,0);pose(rim,s.Hollow);d->Act();
    const bool recording=log->SoundingClues==7&&!log->OffshoreSealed;
    pose(s.Receiver+FVector(-55,-18,10),s.Receiver);log->Lamp=2;d->Act();const bool unsealed=!log->OffshoreSealed;
    log->Lamp=1;d->Act();const float fear=log->TideFear;d->Act();
    saved=Cast<UTideLedger>(UGameplayStatics::LoadGameFromSlot(d->Slot,0));
    record(TEXT("offshore_wax_persistent_distinct_reward"),recording&&unsealed&&log->OffshoreSealed&&s.RecordSeal->IsVisible()&&saved&&saved->OffshoreSealed&&log->TideFear==fear&&!route->Signed()&&route->EchoMarks()==0&&d->Retention()==avg);
    json->SetBoolField(TEXT("passed"),ok);FString data;auto writer=TJsonWriterFactory<>::Create(&data);FJsonSerializer::Serialize(json,writer);
    FFileHelper::SaveStringToFile(data,*(dir/TEXT("Keeper.json")));
    FPlatformMisc::RequestExitWithStatus(false,ok?0:43);
}
