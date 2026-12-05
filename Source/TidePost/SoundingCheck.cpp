#include "SoundingCheck.h"
#include "Observatory.h"
#include "TideFilm.h"
#include "WreckInvestigation.h"
#include "PostHandbook.h"
#include "TideSeaLevel.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Widgets/Text/STextBlock.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"
void FTideSoundingCheck::Tick(APlayerController* pc,ATideObserver* d,const FString& out){
 if(!d||!d->Log||!d->Sounding.Glass||FScreenshotRequest::IsScreenshotRequested())return;
 auto& s=d->Sounding;auto* eye=d->Eye.Get();const double now=FPlatformTime::Seconds();
 auto pose=[&](FVector p,FVector at,float fov){d->SetActorLocation(d->GetActorLocation()+p-eye->GetComponentLocation());const auto q=(at-p).Rotation();pc->SetControlRotation(q);eye->SetWorldRotation(q);eye->SetFieldOfView(fov);};
 auto snap=[&](const FString& n){FScreenshotRequest::RequestScreenshot(out/(n+TEXT(".png")),false,false);};
 auto next=[&](){++Step;Last=now;Frame=0;};auto fail=[&](const TCHAR* why){FFileHelper::SaveStringToFile(FString::Printf(TEXT("%d %s"),Step,why),*(out/TEXT("SoundingFailure.txt")));FPlatformMisc::RequestExitWithStatus(false,32);};
 if(!Start)Start=now;
 if(Step==0){
  if(d->Film->Active()||!s.Awaiting){if(now-Start>69)fail(TEXT("No invitation after the opening film"));return;}
  if(s.Clock<.75f)return;
  using G=ESoundingRoll;auto matches=[&](int n,G grade){return s.Grade(n,45)==grade;};
  Rules=matches(1,G::Critical)&&matches(2,G::Extreme)&&matches(9,G::Extreme)&&matches(10,G::Hard)&&matches(22,G::Hard)&&matches(23,G::Regular)&&matches(45,G::Regular)&&matches(46,G::Failure)&&matches(95,G::Failure)&&matches(96,G::Fumble)&&matches(100,G::Fumble)&&s.Grade(96,55)==G::Failure;
  for(TActorIterator<AStaticMeshActor> it(d->GetWorld());it;++it){if(it->ActorHasTag(TEXT("CaseChart")))ChartPoint=it->GetStaticMeshComponent()->Bounds.Origin;if(it->ActorHasTag(TEXT("TideAbbeyLandmark")))RealIsland=it->GetStaticMeshComponent()->GetStaticMesh()!=nullptr&&s.Dice[0]&&s.Dice[0]->GetStaticMesh()&&s.Dice[1]&&s.Dice[1]->GetStaticMesh();}
  eye->bLockToHmd=false;snap(TEXT("OpeningDice"));next();return;
 }
 if(Step==1){if(now-Last<.55)return;d->Act();Die=d->Log->ListenDie;next();return;}
 if(Step==2){if(s.RollAge>=0||now-Last<1.5)return;
  const auto* disk=Cast<UTideLedger>(UGameplayStatics::LoadGameFromSlot(d->Slot,0));Stored=disk&&disk->ListenDie==Die&&Die>=1&&Die<=100;
  snap(TEXT("ListenOutcome"));next();return;}
 if(Step==3){
  if(d->Training>0){if(!d->PracticeReady())return;d->SkipPractice();d->SkipPractice();}
  // Exercise the failure recovery irrespective of this playthrough's randomly rolled value.
  d->Log->SoundingClues&=~1;const FVector p=s.Receiver+FVector(-58,-25,18);pose(p,s.Receiver,65);
  d->Act();Receiver=(d->Log->SoundingClues&1)!=0;next();return;
 }
 if(Step==4){
  if(d->Handbook->Page!=3){d->Handbook->Page=3;d->CaseHint();d->CaseClose();}
  pose(ChartPoint+FVector(-37,-27,40),ChartPoint,59);if(now-Last<.45)return;
  d->Act();Chart=(d->Log->SoundingClues&2)!=0;
  if(!Chart&&now-Last<1.4)return;
  if(!Chart){fail(TEXT("Unable to inspect ship chart"));return;}
  d->CaseClose();next();return;
 }
 const FVector lookout(918,1470,0);
 if(Step==5){const FVector pos(lookout.X,lookout.Y,1420);pose(pos,s.Island,68);d->SwimVelocity=FVector::ZeroVector;next();return;}
 if(Step==6){
  d->MoveSwimmer(.027f,FVector::UpVector,true);
  const FVector p=eye->GetComponentLocation();WaterClear=p.Z-TideSea::Height(p.X,p.Y,d->GetWorld()->GetTimeSeconds());
  if(WaterClear>65){pose(p,s.Island,61);d->Act();Island=(d->Log->SoundingClues&4)!=0;d->SwimVelocity=FVector::ZeroVector;next();}
  else if(now-Last>23)fail(TEXT("Could not surface in normal movement"));return;
 }
 if(Step==7){const FVector p(lookout.X,lookout.Y,1604);pose(p,s.Island,60);if(now-Last<.65)return;snap(TEXT("ClueComplete"));s.MessageUntil=0;next();return;}
 if(Step>=8&&Step<=11){
  FVector p,at;float fov;
  if(Step==8){p=FVector(905,1480,1598);at=FVector(3350,1780,1790);fov=72;}
  else if(Step==9){p=FVector(879,1445,1194);at=p+FVector(395,55,427);fov=69;}
  else if(Step==10){p=FVector(912,1454,1141);at=FVector(2220,1708,1279);fov=64;}
  else{p=FVector(940,1340,730);at=s.Hollow;fov=61;}
  pose(p,at,fov);s.MessageUntil=0;
  if(now-Last<.12)return;
  if(Frame>0){const TCHAR* names[]={TEXT("Abbey"),TEXT("Window"),TEXT("TidePass"),TEXT("Hollow")};snap(FString::Printf(TEXT("%s_%03d"),names[Step-8],Frame-1));}
  Last=now;if(++Frame>20){next();if(Step==10){
    const float until=FMath::Fmod(5.f+52.f-s.Cycle,52.f);
    for(float k=0;k<until;k+=.1f)s.Tick(*d,FMath::Min(.1f,until-k));
  }}return;
 }
 if(Step==12){
  pose(FVector(982,1356,505),s.Hollow,65);for(int j=0;j<15;++j)s.Tick(*d,.10f);
  if(d->Log->TideFear<62)return;Beat=s.InExposure&&s.Clock-s.PulseAt<20;d->WristOpen=true;s.MessageUntil=0;
  next();return;
 }
 if(Step==13){d->WristOpen=true;s.MessageUntil=0;s.Tick(*d,.01f);if(now-Last<.68)return;
  if(!s.Glass->IsVisible()||!s.Reading->GetText().ToString().Contains(TEXT("潮惧"))){fail(TEXT("Wrist HUD missing fear and clues"));return;}
  snap(TEXT("FearReadout"));Time0=d->Log->TideFear;
  Pass0=s.Passes;FirstFish=s.Migrants[0]->GetComponentLocation();next();return;}
 if(Step==14){
  d->WristOpen=false;pose(FVector(500,650,170),FVector(50,255,135),65);for(int j=0;j<10;++j)s.Tick(*d,.1f);
  if(++Frame==5)PassMoved=FVector::Dist(FirstFish,s.Migrants[0]->GetComponentLocation())>175;
  if(s.Passes-Pass0<2)return;Rested=d->Log->TideFear<Time0-12;next();return;
 }
 const bool ok=Rules&&Stored&&Receiver&&Chart&&Island&&RealIsland&&Beat&&Rested&&PassMoved&&s.Migrants.Num()==24;
 const FString result=FString::Printf(TEXT("{\"passed\":%s,\"opening_cg_then_manual_d100\":%d,\"persisted_die\":%d,\"six_outcomes_and_boundaries\":%d,\"hydrophone_failure_recovery\":%d,\"chart_read\":%d,\"island_investigated\":%d,\"fear_exposure_recovered\":%d,\"crest_clearance_cm\":%.1f,\"periodic_schools_observed\":%d,\"skinned_passage_members\":%d,\"school_spatial_travel\":%d}"),ok?TEXT("true"):TEXT("false"),Die,Stored,Rules,Receiver,Chart,Island,Rested&&Beat,WaterClear,s.Passes-Pass0,s.Migrants.Num(),PassMoved);
 FFileHelper::SaveStringToFile(result,*(out/TEXT("Sounding.json")));FPlatformMisc::RequestExitWithStatus(false,ok?0:32);
}