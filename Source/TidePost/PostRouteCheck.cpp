#include "PostRouteCheck.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Observatory.h"
#include "WreckInvestigation.h"
#include "PostHandbook.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "UnrealClient.h"

void FPostRouteCheck::Tick(APlayerController* pc,ATideObserver* d,const FString& out){
    if(!d||!d->Investigation||!d->Log||FScreenshotRequest::IsScreenshotRequested())return;
    auto* cs=d->Investigation.Get();auto* j=cs->Journal.Get();auto* cam=d->Eye.Get();
    if(!j)return;
    auto fail=[&](const TCHAR* msg){
        const FString why=FString::Printf(TEXT("Stage %d: %s (notes=%d echoed=%d crossed=%d seen=%d age=%.2f eye=%s)"),
            Stage,msg,j->Notes,j->ShellAnswered,cs->PassedArch,j->VeilPassed,cs->VeilAge,*cam->GetComponentLocation().ToString());
        FFileHelper::SaveStringToFile(why,*(out/TEXT("PostRouteFailure.txt")));FPlatformMisc::RequestExitWithStatus(false,49);
    };
    auto pose=[&](FVector p,FVector to){
        d->SetActorLocation(d->GetActorLocation()+p-cam->GetComponentLocation());
        pc->SetControlRotation((to-p).Rotation());cam->SetWorldRotation((to-p).Rotation());
    };
    auto shot=[&](const TCHAR* n){FScreenshotRequest::RequestScreenshot(out/(FString(n)+TEXT(".png")),false,false);};
    auto read=[&](int i){
        cs->CloseCard();const FVector target=cs->Point(i);
        for(float z:{40.f,18.f,66.f})for(int a=0;a<12;++a){
            const float theta=PI*a/6;const FVector eye=target+FVector(57*FMath::Cos(theta),57*FMath::Sin(theta),z);
            if(cs->FindTarget(eye,(target-eye).GetSafeNormal(),158.f,.06f)!=i)continue;
            pose(eye,target);d->Act();return true;
        }
        return false;
    };
    const FVector shell=cs->ShellPoint+FVector(0,0,4),arch(520,995,45),exit(520,1220,78),view(603,1885,270);
    auto faceShell=[&](){pose(shell+FVector(-12,-47,29),shell);};
    auto neg=[&](){cs->CloseCard();pose(arch,view);cs->StepPostRoute(.55f);pose(exit,view);cs->StepPostRoute(.55f);return !j->VeilPassed&&!cs->VeilSkate->IsVisible();};
    auto finish=[&](const TCHAR* filename,const FString& body){FFileHelper::SaveStringToFile(body,*(out/filename));FPlatformMisc::RequestExitWithStatus(false,0);};
    if(Stage==0){
        if(!cs->BellRock||!cs->BellLimpet||!cs->VeilSkate||!cs->BellIdle||!cs->BellFold){fail(TEXT("reef contact or animation missing"));return;}
        const bool reload=FParse::Param(FCommandLine::Get(),TEXT("TideRouteReload"));
        if(reload){
            if(!j->ShellAnswered||!j->VeilPassed||cs->EchoMarks()!=3){fail(TEXT("new process did not restore discoveries"));return;}
            pose(arch,view);cs->StepPostRoute(.8);pose(exit,view);cs->StepPostRoute(1);
            if(cs->VeilSkate->IsVisible()||cs->OptionalStop()!=INDEX_NONE){fail(TEXT("apparition repeated after relaunch"));return;}
            finish(TEXT("PostRouteReload.json"),TEXT("{\"passed\":true,\"fresh_process\":true,\"shell_saved\":true,\"no_second_pass\":true}"));return;
        }
        if(j->Notes||j->VeilPassed){fail(TEXT("use an empty test user directory"));return;}
        for(TActorIterator<AStaticMeshActor> it(d->GetWorld());it;++it)if(it->ActorHasTag(TEXT("PostRouteWaymark")))++Marks;
        int contacts=0;
        for(const auto& b:d->AnimalContacts.Bodies)if((b.Mesh==cs->BellLimpet&&b.Support==cs->BellRock&&b.Grounded)||(b.Mesh==cs->VeilSkate&&!b.Grounded))++contacts;
        if(Marks!=9||contacts!=2||cs->BellLimpet->GetNumBones()<9||cs->VeilSkate->GetNumBones()<9||!cs->VeilSkate->IsPlaying()||!cs->BellLimpet->GetMaterial(0)||!cs->VeilSkate->GetMaterial(0)){fail(TEXT("incomplete room tallies, animal assets or colliders"));return;}
        if(cs->BellLimpet->IsVisible()||!neg()||cs->NextObject()!=0){fail(TEXT("early encounter or misleading first goal"));return;}
        d->Log->Phase=0;
        if(!read(0)||cs->NextObject()!=1||!read(1)||cs->NextObject()!=2||!read(9)||!read(9)||cs->EchoMarks()!=1){fail(TEXT("first clue, route or duplicate protection"));return;}
        cs->StepPostRoute(.1);faceShell();cs->CloseCard();d->Act();
        if(j->ShellAnswered||!neg()){fail(TEXT("one clue armed the encounter"));return;}
        if(!read(2)||!read(8)||!read(8)||cs->EchoMarks()!=2||cs->NextObject()!=4){fail(TEXT("chart, compass or lock target"));return;}
        faceShell();cs->CloseCard();d->Act();
        if(j->ShellAnswered||!neg()||!read(4)||!read(5)||!read(3)||!j->Unlocked){fail(TEXT("second clue triggered or lock did not open"));return;}
        cs->CloseCard();++Stage;Start=FPlatformTime::Seconds();return;
    }
    if(Stage==1){
        if(cs->LidOpen<.90f)return;
        if(!read(6)||!j->LetterRead||cs->NextObject()!=0||!read(0)||cs->EchoMarks()!=3||!neg()){fail(TEXT("return signature or premature encounter"));return;}
        // Normal recall still serves the shift. Only requesting directions on the insert tracks the reef.
        d->Handbook->Page=-1;cs->Hint();cs->PlanWake();
        if(cs->WakeTarget==cs->ShellStop){fail(TEXT("optional took over primary guidance"));return;}
        d->Handbook->Toggle();d->Handbook->Next();
        const float before=cs->RecallLeft;cs->Time+=20.f;cs->StepWayfinding();
        if(cs->Wake->IsVisible()||cs->RecallLeft!=before){fail(TEXT("reading the insert spent the visible guide"));return;}
        cs->Hint();cs->PlanWake();
        cs->PaintAt=0;cs->StepWayfinding();
        if(d->Handbook->Page>=0||!cs->Wake->IsVisible()||cs->VisibleDrops<=0||cs->WakeTarget!=cs->ShellStop||!cs->HaveNext){fail(TEXT("no reachable insert guidance"));return;}
        d->Log->Phase=1;cs->PlanWake();if(cs->WakeTarget!=101){fail(TEXT("feed must have priority"));return;}
        d->Log->Phase=3;cs->PlanWake();if(cs->WakeTarget!=102){fail(TEXT("stamp must have priority"));return;}
        d->Log->Phase=0;cs->PlanWake();
        if(cs->WakeTarget!=cs->ShellStop){fail(TEXT("lost insert target after urgent return"));return;}
        cs->CloseCard();faceShell();
        d->Act();
        if(!j->ShellAnswered||cs->ShellFoldLeft<=0){fail(TEXT("touch missed the reef-mounted shell"));return;}
        shot(TEXT("SevenPost01_Shell"));Stage++;return;
    }
    if(Stage==2){
        cs->CloseCard();pose(exit,view);cs->StepPostRoute(.8f);
        if(j->VeilPassed){fail(TEXT("outer approach bypassed arch"));return;}
        auto clear=[&](FVector from,FVector to){FCollisionQueryParams q(SCENE_QUERY_STAT(TidePostRouteSwim),true,d);return !d->GetWorld()->SweepTestByChannel(from,to,FQuat::Identity,ECC_GameTraceChannel1,FCollisionShape::MakeSphere(20),q);};
        if(!clear(cs->RouteNodes[24],arch)||!clear(arch,exit)){fail(TEXT("arch lane obstructed"));return;}
        pose(arch,view);cs->StepPostRoute(.25f);if(!cs->PassedArch){fail(TEXT("throat not recorded"));return;}
        pose(exit,exit-FVector(0,450,0));cs->StepPostRoute(1.f);
        if(j->VeilPassed){fail(TEXT("encounter behind player"));return;}
        pose(exit,view);++Stage;Start=FPlatformTime::Seconds();return;
    }
    if(Stage==3){
        if(!j->VeilPassed){if(FPlatformTime::Seconds()-Start>8)fail(TEXT("no visible pass in open water"));return;}
        if(cs->VeilSkate->IsVisible()){
            ++SeenFrames;
            if(cs->VeilAge>1.9f&&LastShot<0){LastShot=cs->VeilAge;shot(TEXT("SevenPost02_Wings"));}return;
        }
        if(SeenFrames<2||LastShot<0){fail(TEXT("no visible animated crossing"));return;}
        pose(arch,view);cs->StepPostRoute(1.f);pose(exit,view);cs->StepPostRoute(1.f);
        auto* disk=Cast<UWreckJournal>(UGameplayStatics::LoadGameFromSlot(cs->Slot,0));
        if(cs->VeilSkate->IsVisible()||!disk||!disk->VeilPassed||!disk->ShellAnswered){fail(TEXT("once flag or save"));return;}
        const FString detail=FString::Printf(TEXT("{\"passed\":true,\"physical_waymark_parts\":%d,\"unique_evidence\":3,\"repeats_do_not_advance\":true,\"main_feed_stamp_priority\":true,\"arch_two_sweeps_cm\":20,\"behind_player_blocked\":true,\"animated_visible_frames\":%d,\"collision_bodies\":%d,\"shell_support_cm\":[%.1f,%.1f,%.1f],\"journal_saved\":true}"),Marks,SeenFrames,d->AnimalContacts.Bodies.Num(),cs->ShellPoint.X,cs->ShellPoint.Y,cs->ShellPoint.Z);
        finish(TEXT("PostRoute.json"),detail);
    }
}
