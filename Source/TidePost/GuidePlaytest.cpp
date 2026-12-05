#include "GuidePlaytest.h"
#include "Observatory.h"
#include "WreckInvestigation.h"
#include "TideFilm.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

namespace {
void Snapshot(const FString& path){FScreenshotRequest::RequestScreenshot(path,false,false);}
void PaperCorners(APlayerController* pc,const FString& path,UStaticMeshComponent* mesh,const TArray<FVector>& local){
    FString csv=TEXT("x,y\n");
    for(const FVector& v:local){
        FVector2D xy;pc->ProjectWorldLocationToScreen(mesh->GetComponentTransform().TransformPosition(v),xy);
        csv+=FString::Printf(TEXT("%.2f,%.2f\n"),xy.X,xy.Y);
    }
    FFileHelper::SaveStringToFile(csv,*(path+TEXT(".csv")));
}
}
void FGuidePlaytest::Paper(APlayerController* pc,ATideObserver* d,const FString& out,double now){
    auto* cs=d->Investigation.Get();auto* eye=d->Eye.Get();
    auto pose=[&](FVector where,FVector to){d->SetActorLocation(d->GetActorLocation()+where-eye->GetComponentLocation());eye->SetWorldRotation((to-where).Rotation());};
    const bool training=Stage<5;
    if(training){
        d->Log->ListenDie=45;d->PracticeBits=7;d->Training=44;const FVector p=d->PracticePage->GetComponentLocation();
        pose(p+FVector(-38,0,2),p);
    }else{
        const auto& book=cs->Objects[1]->GetActorTransform();const FVector p=book.TransformPosition(FVector(0,3,8.3));
        pose(p+book.TransformVectorNoScale(FVector(17,14,48)),p);
    }
    if(now-Since<1.8||FScreenshotRequest::IsScreenshotRequested())return;
    Since=now;
    if(Stage==0||Stage==5){d->Log->Lamp=1;d->UpdateLamp(0,true);Stage++;return;}
    if(Stage==2||Stage==4||Stage==7){d->Dial();if(Stage==4){d->Training=0;d->PracticePage->SetVisibility(false);}Stage++;return;}
    if(Stage==1||Stage==3||Stage==6||Stage==8){
        const FString name=FString::Printf(TEXT("%s_%d"),training?TEXT("Practice"):TEXT("Logbook"),d->Log->Lamp);
        const FString base=out/name;
        if(training){
            UStaticMesh* m=d->PracticePage->GetStaticMesh();FBox box=m->GetBoundingBox();const FVector mid=box.GetCenter(),extent=box.GetExtent();
            int thin=extent.X<extent.Y?(extent.X<extent.Z?0:2):(extent.Y<extent.Z?1:2);int ax=(thin+1)%3,ay=(thin+2)%3;
            TArray<FVector> points;
            for(FIntPoint k:{FIntPoint(-1,-1),FIntPoint(1,-1),FIntPoint(1,1),FIntPoint(-1,1)}){
                FVector v=mid;v[ax]+=k.X*extent[ax]*.64;v[ay]+=k.Y*extent[ay]*.67;points.Add(v);
            }
            PaperCorners(pc,base,d->PracticePage,points);
        }else{
            auto* m=cs->Objects[1]->GetStaticMeshComponent();
            // Top surface samples from the scanned mesh in model centimetres, away from binding.
            PaperCorners(pc,base,m,{{-6.3,5.5,9.880},{6.3,5.5,10.152},{6.3,14,9.812},{-6.3,14,9.650}});
        }
        Snapshot(base+TEXT(".png"));Stage++;return;
    }
    if(Stage==9){
        d->Film->Start(0,eye->GetComponentTransform());const bool first=!d->Film->CanSkip&&d->Film->Player!=nullptr;
        d->CaseClose();if(!first||!d->Film->Active()){FPlatformMisc::RequestExitWithStatus(false,18);return;}Stage++;return;
    }
    if(Stage==10){
        if(d->Film->Active())return;d->Film->Start(0,eye->GetComponentTransform());const bool repeat=d->Film->CanSkip;
        d->CaseClose();bool ok=repeat&&!d->Film->Active();
        FFileHelper::SaveStringToFile(ok?TEXT("PASS first watch completed, repeat dismissed using the normal skip action"):TEXT("FAIL"),*(out/TEXT("Replay.txt")));
        FPlatformMisc::RequestExitWithStatus(false,ok?0:18);return;
    }
}
void FGuidePlaytest::Tick(APlayerController* pc,ATideObserver* d,const FString& out,bool papers){
    if(!d||!d->Log||!d->Investigation||!d->Investigation->Journal)return;
    auto* cs=d->Investigation.Get();auto* eye=d->Eye.Get();const double now=d->GetWorld()->GetTimeSeconds();
    if(now<1.8)return;
    if(Started<0){Since=Started=now;LastEye=eye->GetComponentLocation();}
    if(papers){Paper(pc,d,out,now);return;}
    if(FScreenshotRequest::IsScreenshotRequested())return;
    auto next=[&](){++Stage;Since=now;Turns=0;d->SwimVelocity=FVector::ZeroVector;};
    auto fail=[&](const TCHAR* reason){
        auto msg=FString::Printf(TEXT("stage %d: %s, eye %s, next %s, goal %d, projected drops %d, hover %d, notes %d, backs %d"),Stage,reason,*eye->GetComponentLocation().ToString(),*cs->NextWake.ToString(),cs->WakeTarget,cs->VisibleDrops,cs->Hovered,cs->Journal->Notes,cs->Journal->RelicBacks);
        FFileHelper::SaveStringToFile(msg,*(out/TEXT("GuideFailure.txt")));FPlatformMisc::RequestExitWithStatus(false,17);
    };
    if(now-Since>42.){fail(TEXT("stage timeout"));return;}
    auto aim=[&](int i){eye->SetWorldRotation((cs->Point(i)-eye->GetComponentLocation()).Rotation());};
    auto use=[&](int i){aim(i);d->Act();cs->CloseCard();};
    auto go=[&](int i,float reach){
        const FVector at=eye->GetComponentLocation(),target=cs->Point(i),dir=(target-at).GetSafeNormal();
        if(cs->FindTarget(at,dir,reach,.060f)==i){aim(i);d->SwimVelocity=FVector::ZeroVector;return true;}
        cs->PlanWake();if(!cs->HaveNext){fail(TEXT("no visible way forward"));return false;}
        const FVector move=cs->NextWake-at;eye->SetWorldRotation(move.Rotation());d->Log->Bubbles=120;
        for(int k=0;k<3;++k)d->MoveSwimmer(1.f/60.f,move.GetSafeNormal(),move.Size()>65);
        Distance+=FVector::Dist(at,eye->GetComponentLocation());return false;
    };
    auto photoSpot=[&](int i){
        const FVector target=cs->Point(i);
        for(float rise:{23.f,40.f,59.f}){
            for(int j=0;j<12;++j){
                const float a=j*PI/6;const FVector pos=target+FVector(50*FMath::Cos(a),50*FMath::Sin(a),rise);
                if(cs->FindTarget(pos,(target-pos).GetSafeNormal(),125,.06f)!=i)continue;
                d->SetActorLocation(d->GetActorLocation()+pos-eye->GetComponentLocation());aim(i);return true;
            }
        }
        return false;
    };
    auto legible=[&](){
        if(!cs->GripLabel->IsVisible())return false;
        int32 width=0,height=0;pc->GetViewportSize(width,height);
        for(int y:{-310,310})for(int z:{-27,27}){
            FVector2D pt;
            if(!pc->ProjectWorldLocationToScreen(cs->GripLabel->GetComponentTransform().TransformPosition(FVector(0,y,z)),pt)||
               pt.X<2||pt.X>width-2||pt.Y<2||pt.Y>height-2)return false;
        }
        return true;
    };
    // Turn the mouse until the marked face looks at the reader, then hold it steady.
    auto turnFace=[&](int i){
        const FVector view=(eye->GetComponentLocation()-cs->Point(i)).GetSafeNormal();
        const FVector normal=cs->Objects[i]->GetActorQuat().RotateVector(i==9?FVector::ForwardVector:-FVector::UpVector);
        const double angle=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(normal,view),-1.,1.)));
        if(angle<7)return;
        FVector axis=FVector::CrossProduct(normal,view).GetSafeNormal();
        if(axis.IsNearlyZero())axis=eye->GetRightVector();
        const float move=FMath::Min(12.,angle)/.8f;
        d->MouseX(move*FVector::DotProduct(axis,eye->GetUpVector()));
        d->MouseY(-move*FVector::DotProduct(axis,eye->GetRightVector()));
    };
    if(Stage==0){
        cs->PlanWake();eye->SetWorldRotation((eye->GetComponentLocation()-cs->NextWake).Rotation());
        if(now-Since<.6)return;TurnCue=cs->WakeTarget==0&&cs->VisibleDrops>0;
        d->ToggleHints();next();return;
    }
    if(Stage==1){
        if(now-Since<.35)return;Hidden=cs->VisibleDrops==0;d->ToggleHints();aim(0);next();return;
    }
    if(Stage==2){
        if(now-Since<.55)return;Snapshot(out/TEXT("DockWake.png"));next();return;
    }
    if(Stage==3){if(go(0,149)){use(0);if(!(cs->Journal->Notes&1)){fail(TEXT("manifest"));return;}Visited|=1;next();}return;}
    if(Stage==4||Stage==5){
        const int i=Stage==4?1:2;
        if(!EntryShot&&Distance>500){EntryShot=true;Snapshot(out/TEXT("WreckWake.png"));return;}
        if(!go(i,136))return;Snapshot(out/(i==1?TEXT("MailWake.png"):TEXT("ChartWake.png")));use(i);
        if(!(cs->Journal->Notes&(1<<i))){fail(TEXT("missing clue"));return;}Visited|=1<<i;next();return;
    }
    if(Stage>=6&&Stage<=8){
        const int order[]={4,5,3};int i=order[Stage-6];
        if(go(i,144)){use(i);if(Stage==8&&!cs->Journal->Unlocked){fail(TEXT("seals"));return;}next();}return;
    }
    if(Stage==9){
        if(!cs->HoldingRelic()){
            if(cs->LidOpen<.91f||!go(6,120))return;
            d->Grip();if(cs->HeldRelic!=6){fail(TEXT("letter grip"));return;}Handled|=4;return;
        }
        if(cs->HoldAge<.4f)return;turnFace(6);
        if(!cs->BackSeen)return;
        if(!legible()){fail(TEXT("letter label outside viewport"));return;}
        Backs|=4;if(Turns++==0){Snapshot(out/TEXT("LetterBack.png"));return;}d->Act();d->GripUp();cs->CloseCard();
        if(!cs->Journal->LetterRead){fail(TEXT("held letter inspection"));return;}next();return;
    }
    if(Stage==10){
        if(!go(0,147))return;use(0);if(!(cs->Journal->Notes&32)){fail(TEXT("signature"));return;}Visited|=8;next();return;
    }
    if(Stage==11||Stage==15){
        const int i=Stage==11?8:9;if(!photoSpot(i)){fail(TEXT("no prop view"));return;}next();return;
    }
    if(Stage==12||Stage==16){
        const int i=Stage==12?8:9;
        if(now-Since<.65)return;
        if(cs->ContactObject!=i){fail(TEXT("no grip affordance"));return;}
        Snapshot(out/(i==8?TEXT("CompassPickup.png"):TEXT("BottlePickup.png")));
        d->Grip();if(cs->HeldRelic!=i){fail(TEXT("pickup"));return;}Handled|=i==8?1:2;next();return;
    }
    if(Stage==13||Stage==17){
        const int i=Stage==13?8:9;
        if(now-Since<.45)return;
        if(cs->BackSeen){if(!legible()){fail(TEXT("relic label outside viewport"));return;}Backs|=i==8?1:2;Snapshot(out/(i==8?TEXT("CompassBack.png"):TEXT("BottleBack.png")));next();return;}
        turnFace(i);return;
    }
    if(Stage==14||Stage==18){
        if(cs->HoldingRelic()){d->GripUp();Since=now;return;}
        if(now-Since<.38)return;
        const int i=Stage==14?8:9;
        if(!cs->Objects[i]->GetActorTransform().Equals(cs->RelicHomes[i],.02f)){fail(TEXT("return transform"));return;}next();return;
    }
    if(Stage==19){
        const FVector origin=cs->ContactPoint(9);const FVector forward=(cs->Point(9)-eye->GetComponentLocation()).GetSafeNormal();
        const FVector tip=origin-forward*2;
        cs->HandLost();cs->HandGesture(tip-forward*7,tip,tip+FVector(0,5,0),forward,false,.016f);
        HandPick=cs->HandGesture(tip-forward*7,tip,tip+FVector(0,1,0),forward,false,.016f)&&cs->HeldRelic==9;
        if(!HandPick){fail(TEXT("near pinch"));return;}next();return;
    }
    if(Stage==20){
        if(now-Since<.4)return;cs->HandLost();next();return;
    }
    if(Stage==21){
        if(now-Since<.4)return;auto* saved=Cast<UWreckJournal>(UGameplayStatics::LoadGameFromSlot(cs->Slot,0));
        bool ok=TurnCue&&Hidden&&Visited==15&&Handled==7&&Backs==7&&HandPick&&saved&&(saved->Notes&63)==63&&(saved->RelicBacks&7)==7&&!cs->HoldingRelic()&&cs->ReturningRelic==INDEX_NONE;
        FString report=FString::Printf(TEXT("{\"passed\":%s,\"guide_route_metres\":%.2f,\"route_stage_mask\":%d,\"grasped_mask\":%d,\"backs_read_mask\":%d,\"held_label_corners_in_view\":true,\"pinch_and_tracking_loss\":%d,\"hidden_on_request\":%d,\"signed_and_reloaded\":%d}"),ok?TEXT("true"):TEXT("false"),Distance*.01,Visited,Handled,Backs,HandPick,Hidden,saved&&bool(saved->Notes&32));
        FFileHelper::SaveStringToFile(report,*(out/TEXT("Guide.json")));FPlatformMisc::RequestExitWithStatus(false,ok?0:17);
    }
}
