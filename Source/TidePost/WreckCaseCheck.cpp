#include "WreckCaseCheck.h"
#include "WreckInvestigation.h"
#include "Observatory.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Engine/LevelStreaming.h"
#include "GameFramework/WorldSettings.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "UnrealClient.h"
#include "Containers/Queue.h"

namespace {
FVector Cabin(float x,float y,float z){return FVector(1550,-920,0)+FRotator(0,-76,0).RotateVector({x,y,z});}
bool Clear(UWorld* w,AActor* pawn,const FVector& a,const FVector& b){
    FHitResult hit;FCollisionQueryParams q(SCENE_QUERY_STAT(TideCheckShip),true,pawn);
    return !w->SweepSingleByChannel(hit,a,b,FQuat::Identity,ECC_GameTraceChannel1,FCollisionShape::MakeSphere(21),q);
}
struct FHop {
    FIntVector Cell;float Cost=0;
    bool operator<(const FHop& other)const{return Cost<other.Cost;}
};
// When two rooms are separated by a solid deck, find a swimmable path through the actual openings.
TArray<FVector> Path(UWorld* w,AActor* pawn,const FVector& a,const FVector& goal){
    if(Clear(w,pawn,a,goal))return {goal};
    constexpr float cell=43.f;
    const FVector lo=FVector::Min(a,goal)-FVector(480,480,195),hi=FVector::Max(a,goal)+FVector(480,480,195);
    TArray<FHop> open;TMap<FIntVector,float> cost;TMap<FIntVector,FIntVector> parent;
    const FIntVector zero(0,0,0);open.HeapPush(FHop{zero,0});cost.Add(zero,0);
    for(int steps=0;steps<20000&&!open.IsEmpty();++steps){
        FHop item;open.HeapPop(item);FIntVector c=item.Cell;
        const FVector from=a+FVector(c)*cell;
        if(FVector::DistSquared(from,goal)<370.f*370.f&&Clear(w,pawn,from,goal)){
            TArray<FVector> reverse={goal,from};
            while(c!=zero){c=parent[c];if(c!=zero)reverse.Add(a+FVector(c)*cell);}
            TArray<FVector> result;FVector last=a;
            for(int j=reverse.Num()-1;j>=0;){
                int k=j;while(k>0&&Clear(w,pawn,last,reverse[k-1]))--k;
                result.Add(reverse[k]);last=reverse[k];j=k-1;
            }
            return result;
        }
        for(int axis=0;axis<3;++axis)for(int sign:{-1,1}){
            FIntVector n=c;n[axis]+=sign;const FVector p=a+FVector(n)*cell;
            if(p.X>2054||p.X< -109||p.Y< -2069||p.Y>1704||p.X<lo.X||p.Y<lo.Y||p.Z<FMath::Max(lo.Z,-112.)||p.X>hi.X||p.Y>hi.Y||p.Z>FMath::Min(hi.Z,477.))continue;
            const float g=cost[item.Cell]+cell;const float* old=cost.Find(n);
            if(old&&*old<=g)continue;
            if(!Clear(w,pawn,from,p))continue;
            cost.Add(n,g);parent.Add(n,item.Cell);
            open.HeapPush(FHop{n,g+float(FVector::Dist(p,goal))});
        }
    }
    return {};
}
}
void FWreckCaseCheck::Tick(APlayerController* pc,ATideObserver* d,UCameraComponent* cam,const FString& out){
    if(!d||!d->Investigation||!d->Investigation->Journal)return;
    auto* cs=d->Investigation.Get();auto* j=cs->Journal.Get();auto* w=d->GetWorld();
    const float now=w->GetTimeSeconds();
    if(now<1.f)return;
    if(Started<0){Started=now;StageAt=now;cam->bLockToHmd=false;cam->SetFieldOfView(76);}
    auto advance=[&]{d->SwimVelocity=FVector::ZeroVector;Stage++;StageAt=now;VoiceBudget=0;Planned=false;Waypoints.Reset();};
    auto fail=[&](const TCHAR* what){
        const FString details=FString::Printf(TEXT("stage %d, %s. eye %s. hover %d. notes %d. sequence %d. voice %d. age %.2f"),Stage,what,*cam->GetComponentLocation().ToString(),cs->AimTarget(),j->Notes,j->Sequence.Num(),cs->LastVoice,now-StageAt);
        FFileHelper::SaveStringToFile(details,*(out/TEXT("WreckFailure.txt")));FPlatformMisc::RequestExitWithStatus(false,8);
    };
    auto aim=[&](int i){cam->SetWorldRotation((cs->Point(i)-cam->GetComponentLocation()).Rotation());return cs->AimTarget()==i;};
    auto take=[&](const TCHAR* filename){FScreenshotRequest::RequestScreenshot(out/filename,false,false);};
    auto click=[&](int i){
        if(!aim(i))return false;
        d->PressLight();d->ReleaseLight();return true;
    };
    auto navigate=[&](FVector dest){
        const FVector at=cam->GetComponentLocation();
        if(!Planned){Waypoints=Path(w,d,at,dest);Planned=true;Route=0;}
        if(Waypoints.IsEmpty()){fail(TEXT("no swimmable route"));return false;}
        if(Route>=Waypoints.Num())return true;
        const FVector to=Waypoints[Route]-at;
        if(to.Size()<8.5f){++Route;d->SwimVelocity=FVector::ZeroVector;return Route==Waypoints.Num();}
        cam->SetWorldRotation(to.Rotation());
        // Use the game swimmer and its collision/drag solver. Keep the automated swimmer supplied on long test routes.
        d->Log->Bubbles=120;
        for(int k=0;k<4;++k)d->MoveSwimmer(1.f/60.f,to.GetSafeNormal(),to.Size()>65);
        return false;
    };
    auto approach=[&](int index,FVector suggested){
        if(!Planned){
            const FVector start=cam->GetComponentLocation(),target=cs->Point(index);
            TArray<FVector> candidates={suggested,Cabin(622,87,82),Cabin(642,88,83),Cabin(708,88,92)};
            for(float rise:{44.f,70.f,23.f}){
                for(int k=0;k<12;++k){
                    const float angle=k*PI/6.f;
                    candidates.Add(target+FVector(72.f*FMath::Cos(angle),72.f*FMath::Sin(angle),rise));
                }
            }
            for(const FVector& view:candidates){
                if(cs->FindTarget(view,(target-view).GetSafeNormal(),150,.06f)!=index)continue;
                Waypoints=Path(w,d,start,view);if(!Waypoints.IsEmpty())break;
            }
            Planned=true;Route=0;
        }
        return navigate(suggested);
    };
    auto speech=[&](const TCHAR* name,int expected){
        if(VoiceBudget==0){
            FString dir;FParse::Value(FCommandLine::Get(),TEXT("TideVoiceDir="),dir);
            cs->LastVoice=0;cs->Listen(dir/(FString(TEXT("Voice"))+name+TEXT(".wav")));VoiceBudget=1;
        }
        if(cs->LastVoice==0)return false;
        if(cs->LastVoice!=expected){fail(TEXT("speech audio not recognized"));return false;}return true;
    };
    if(now-LastNotice>2.0||LastNotice==0){
        LastNotice=now;
        const FString trace=FString::Printf(TEXT("stage %d, time %.1f, position %s, route %d/%d, waypoint %s"),Stage,now-StageAt,*cam->GetComponentLocation().ToString(),Route,Waypoints.Num(),Waypoints.IsValidIndex(Route)?*Waypoints[Route].ToString():TEXT("-"));
        FFileHelper::SaveStringToFile(trace,*(out/TEXT("WreckProgress.txt")));
    }
    if(now-StageAt>48){fail(TEXT("stage timeout"));return;}
    if(FScreenshotRequest::IsScreenshotRequested())return;
    switch(Stage){
    case 0:
        if(!click(0)){fail(TEXT("dock manifest not reachable"));return;}
        if(!(j->Notes&1)){fail(TEXT("manifest did not persist"));return;}
        for(int x:{152,452}){
            FVector target=cs->Card->GetComponentTransform().TransformPosition(FVector(0,306-x,168-303));
            cam->SetWorldRotation((target-cam->GetComponentLocation()).Rotation());
            d->PressLight();d->ReleaseLight();
            if((x==152&&!cs->ShowingHint)||(x==452&&cs->CardVisible())){fail(TEXT("slate pointer action"));return;}
        }
        PointerButtons=true;advance();break;
    case 1:
        cs->CloseCard();
        if(navigate(Cabin(165,-243,127)))advance();break;
    case 2:
        if(cs->SchoolReplies==0){
            d->Log->Lamp=1;cam->SetWorldRotation((Cabin(157,-125,127)-cam->GetComponentLocation()).Rotation());break;
        }
        if(!Frame){
            bool rising=false;for(const auto& bubble:cs->BreathPool){
                const float age=cs->Time-bubble.Born;
                if(age>.30f&&age<1.5f&&FVector::Dist(bubble.Origin,Cabin(157,-125,127))<160.f)rising=true;
            }
            if(!rising)break;
            take(TEXT("BrokenEntrance.png"));Frame=1;break;
        }
        if(navigate(Cabin(75,-105,108)))advance();break;
    case 3:
        if(navigate(Cabin(-136,-117,112))){VisitedMail=true;advance();}break;
    case 4:
        if(!aim(1)){fail(TEXT("mail desk sight line"));return;}
        if(speech(TEXT("Inspect"),10)){VoiceInspect=(j->Notes&2)!=0;advance();}break;
    case 5:
        if(now-StageAt>.55){take(TEXT("Mailroom.png"));advance();}break;
    case 6:
        if(!(j->Notes&16)){
            if(!approach(9,Cabin(-142,-111,123)))break;
            if(!click(9)){fail(TEXT("hidden bottle sight line"));return;}
        }
        if(speech(TEXT("Hint"),11)){VoiceHint=cs->ShowingHint;advance();}break;
    case 7:
        if(speech(TEXT("Close"),12)){VoiceClose=!cs->CardVisible();advance();}break;
    case 8:
        if(navigate(Cabin(320,85,88)))advance();break;
    case 9:
        if(navigate(Cabin(622,87,82))){VisitedHold=true;advance();}break;
    case 10:
        if(!click(4)){fail(TEXT("first locked seal out of sight"));return;}
        RefusedEarly=!j->Unlocked&&j->Sequence.IsEmpty();advance();break;
    case 11:
        if(!BackAtBreak){
            if(navigate(Cabin(320,85,88))){Planned=false;Waypoints.Reset();BackAtBreak=true;}
        }else if(navigate(Cabin(369,-63,231)))advance();break;
    case 12:
        if(navigate(Cabin(567,-72,246))){VisitedChart=true;advance();}break;
    case 13:{
        if(!aim(2)){fail(TEXT("chart sight line"));return;}
        const FVector to=cs->Point(2),dir=(to-cam->GetComponentLocation()).GetSafeNormal(),tip=to-dir*15;
        cs->HandLost();
        const bool falsePinch=cs->HandGesture(tip-dir*8,tip,tip+FVector(0,1,0),dir,false,.016f);
        cs->HandGesture(tip-dir*8,tip,tip+FVector(0,5,0),dir,false,.016f);
        Pinch=!falsePinch&&cs->HandGesture(tip-dir*8,tip,tip+FVector(0,1,0),dir,false,.016f);
        const bool held=cs->HandGesture(tip-dir*8,tip,tip+FVector(0,1,0),dir,false,.016f);
        Pinch=Pinch&&!held&&(j->Notes&4);cs->HandLost();advance();break;
    }
    case 14:if(now-StageAt>.6){take(TEXT("Chartroom.png"));advance();}break;
    case 15:
        if(Frame==1){
            if(!approach(8,Cabin(619,-87,260)))break;
            if(!click(8)){fail(TEXT("pocket compass sight line"));return;}
            Frame=2;Planned=false;Waypoints.Reset();StageAt=now;break;
        }
        if(Frame==2){
            if(now-StageAt>.5f){take(TEXT("PocketCompass.png"));Frame=3;}
            break;
        }
        if(!PalmHint){
            const FVector palm=cam->GetComponentLocation()+cam->GetForwardVector()*20,tip=palm+FVector(3,0,10);
            for(int k=0;k<57;++k)cs->HandGesture(palm,tip,tip+FVector(5,0,0),cam->GetForwardVector(),true,1.f/60.f);
            PalmHint=cs->ShowingHint;cs->HandLost();cs->CloseCard();
            if(!PalmHint){fail(TEXT("open palm hint"));return;}
        }
        if(navigate(Cabin(365,87,86)))advance();break;
    case 16:if(approach(7,Cabin(622,87,82)))advance();break;
    case 17:if(!click(7)){fail(TEXT("ballast rack sight line"));return;}advance();break;
    case 18:{
        if(cs->Samples.Num()!=2){fail(TEXT("missing ballast"));return;}
        CopperDrop=FMath::Max(CopperDrop,float(cs->SampleHomes[0].Z-cs->Samples[0]->GetActorLocation().Z));
        CorkRise=FMath::Max(CorkRise,float(cs->Samples[1]->GetActorLocation().Z-cs->SampleHomes[1].Z));
        if(now-StageAt>1.5f){take(TEXT("Ballast.png"));advance();}break;
    }
    case 19:if(navigate(Cabin(640,88,75)))advance();break;
    case 20:if(!click(3)||!click(4)||!click(5)){fail(TEXT("cipher sight line"));return;}
        WrongReset=!j->Unlocked&&j->Sequence.IsEmpty();advance();break;
    case 21:if(!click(4)){fail(TEXT("bell seal"));return;}
        if(auto* saved=Cast<UWreckJournal>(UGameplayStatics::LoadGameFromSlot(cs->Slot,0)))
            Reopen=saved->Sequence.Num()==1&&saved->Sequence[0]==4&&(saved->Notes&6)==6;
        if(!click(5)||!click(3)||!j->Unlocked){fail(TEXT("cipher answer"));return;}advance();break;
    case 22:if(now-StageAt>1.3f){cs->CloseCard();advance();}break;
    case 23:if(approach(6,Cabin(708,88,92)))advance();break;
    case 24:if(!click(6)||!j->LetterRead){fail(TEXT("letter in open locker"));return;}advance();break;
    case 25:if(now-StageAt>.6f){take(TEXT("LastLetter.png"));advance();}break;
    case 26:{
        const FVector at=cam->GetComponentLocation(),next=cs->RouteStep(at,0);
        if(FVector::Dist(at,cs->RouteNodes[0])<12.f){advance();break;}
        if(next.Equals(at,1.f)){fail(TEXT("no clear return landmark"));return;}
        if(navigate(next)){Waypoints.Reset();Planned=false;}
        break;
    }
    case 27:
        if(!click(0)||!(j->Notes&32)){fail(TEXT("dock receipt"));return;}
        advance();break;
    default:{
        const FVector inside=Cabin(658,96,72);
        Wall=!Clear(w,d,inside,inside-FVector(0,0,115));
        auto* saved=Cast<UWreckJournal>(UGameplayStatics::LoadGameFromSlot(cs->Slot,0));
        const bool complete=saved&&saved->Unlocked&&saved->LetterRead&&saved->Sequence.IsEmpty();
        const float lidAngle=cs->Lid?FMath::Abs(cs->Lid->GetActorRotation().Pitch):0.f;
        const FVector restore=d->GetActorLocation(),eyeOffset=cam->GetComponentLocation()-restore;
        const FVector start(345,-165,19);const float bubbles=d->Log->Bubbles;
        float minTravel=MAX_flt,maxTravel=0,maxStopped=0,minCruise=MAX_flt;
        for(int hz:{30,60,90}){
            d->SetActorLocation(start);d->SwimVelocity=FVector::ZeroVector;d->GlideAge=0;d->Log->Bubbles=110;
            for(int frame=0;frame<2*hz;++frame)d->MoveSwimmer(1.f/hz,FVector::ForwardVector,false);
            minCruise=FMath::Min(minCruise,float(d->SwimVelocity.Size()));
            for(int frame=0;frame<4*hz;++frame)d->MoveSwimmer(1.f/hz,FVector::ZeroVector,false);
            const float run=float(FVector::Dist(d->GetActorLocation(),start));
            minTravel=FMath::Min(run,minTravel);maxTravel=FMath::Max(run,maxTravel);
            maxStopped=FMath::Max(maxStopped,float(d->SwimVelocity.Size()));
        }
        d->SetActorLocation(inside-eyeOffset);d->SwimVelocity=FVector::ZeroVector;
        FHitResult deckHit;FCollisionQueryParams query(SCENE_QUERY_STAT(TideCheckDeckStop),true,d);
        const bool floorHit=w->SweepSingleByChannel(deckHit,inside,inside-FVector(0,0,115),FQuat::Identity,ECC_GameTraceChannel1,FCollisionShape::MakeSphere(3.f),query);
        for(int frame=0;frame<180;++frame)d->MoveSwimmer(1.f/60.f,FVector::DownVector,true);
        const float finalHeight=cam->GetComponentLocation().Z;
        const float heightAboveDeck=floorHit?finalHeight-deckHit.ImpactPoint.Z:0.f;
        d->SetActorLocation(restore);d->SwimVelocity=FVector::ZeroVector;d->Log->Bubbles=bubbles;
        const FVector oldPos=d->GetActorLocation();const float oldCruise=d->CruiseSpeed;
        auto crossing=[&](float top){
            const FVector start(200,-375,0),axis=FVector::ForwardVector;
            d->SetActorLocation(start);d->SwimVelocity=FVector::ZeroVector;d->CruiseSpeed=top;d->Log->Bubbles=120;
            int frame=0;while(frame<1200&&FVector::DotProduct(d->GetActorLocation()-start,axis)<500.f){d->MoveSwimmer(1.f/60,axis,false);++frame;}
            return frame/60.f;
        };
        const float before=crossing(48.f),after=crossing(oldCruise);
        d->SetActorLocation(oldPos);d->CruiseSpeed=oldCruise;d->SwimVelocity=FVector::ZeroVector;d->Log->Bubbles=bubbles;
        const bool stable=before<20&&after<before*.70f&&minTravel>85.f&&maxTravel-minTravel<1.2f&&minCruise>40.f&&maxStopped<.1f;
        const bool deckStop=heightAboveDeck>16.f&&heightAboveDeck<26.f;
        const bool discoveries=saved&&(saved->Notes&24)==24;
        const bool music=cs->DiveScore&&cs->DiveScore->IsPlaying();
        const bool streamOk=UGameplayStatics::GetStreamingLevel(d,TEXT("MailDressing"))&&UGameplayStatics::GetStreamingLevel(d,TEXT("ChartDressing"))&&UGameplayStatics::GetStreamingLevel(d,TEXT("HoldDressing"));
        const bool pass=streamOk&&cs->StreamVisited==7&&(j->Notes&32)&&discoveries&&cs->BreathCount>0&&complete&&stable&&deckStop&&lidAngle>78.f&&PointerButtons&&PalmHint&&cs->SchoolReplies>0&&VisitedMail&&VisitedChart&&VisitedHold&&VoiceInspect&&VoiceHint&&VoiceClose&&RefusedEarly&&WrongReset&&Reopen&&Pinch&&Wall&&CopperDrop>12&&CorkRise>12&&CopperDrop<27&&CorkRise<27;
        FString report=FString::Printf(TEXT("{\"passed\":%s,\"mailroom\":%d,\"chartroom\":%d,\"hold\":%d,\"audio_inspect_hint_close\":[%d,%d,%d],\"pinch_with_release_latch\":%d,\"unread_clues_locked\":%d,\"incorrect_sequence_reset\":%d,\"saved_partial_sequence\":%d,\"letter_archived_on_disk\":%d,\"solid_floor\":%d,\"brass_fall_cm\":%.2f,\"cork_rise_cm\":%.2f,\"gravity_cm_s2\":%.1f,\"linked_animals\":%d,\"world_units_per_metre\":%.1f}"),pass?TEXT("true"):TEXT("false"),VisitedMail,VisitedChart,VisitedHold,VoiceInspect,VoiceHint,VoiceClose,Pinch,RefusedEarly,WrongReset,Reopen,complete,Wall,CopperDrop,CorkRise,w->GetGravityZ(),cs->Pilots.Num(),w->GetWorldSettings()->WorldToMeters);
        report.RemoveFromEnd(TEXT("}"));report+=FString::Printf(TEXT(",\"pointer_hint_and_close\":%d,\"open_palm_hint\":%d,\"animal_replies\":%d}"),PointerButtons,PalmHint,cs->SchoolReplies);
        report.RemoveFromEnd(TEXT("}"));report+=FString::Printf(TEXT(",\"lid_open_degrees\":%.1f,\"brass_mass_kg\":%.3f,\"float_mass_kg\":%.3f}"),lidAngle,cs->Samples[0]->GetStaticMeshComponent()->GetMass(),cs->Samples[1]->GetStaticMeshComponent()->GetMass());
        report.RemoveFromEnd(TEXT("}"));report+=FString::Printf(TEXT(",\"swim_test_hz\":[30,60,90],\"swim_total_cm\":%.3f,\"max_travel_difference_cm\":%.4f,\"stopped_speed_cm_s\":%.3f,\"swimmer_clearance_above_solid_deck_cm\":%.2f}"),minTravel,maxTravel-minTravel,maxStopped,heightAboveDeck);
        report.RemoveFromEnd(TEXT("}"));report+=FString::Printf(TEXT(",\"floor_query_hit\":%d,\"deck_height_cm\":%.2f,\"stopped_eye_height_cm\":%.2f}"),floorHit,deckHit.ImpactPoint.Z,finalHeight);
        report.RemoveFromEnd(TEXT("}"));report+=FString::Printf(TEXT(",\"hidden_relics_saved\":%d,\"fish_bubble_bursts\":%d,\"music_playing\":%d,\"surveyed_route_points\":%d}"),discoveries,cs->BreathCount,music,cs->RouteNodes.Num());
        report.RemoveFromEnd(TEXT("}"));report+=FString::Printf(TEXT(",\"returned_via_guidance_and_signed\":%d}"),int(bool(j->Notes&32)));
        report.RemoveFromEnd(TEXT("}"));report+=FString::Printf(TEXT(",\"streamed_rooms_seen_mask\":%d,\"rooms_unloaded_after_visit_mask\":%d}"),cs->StreamVisited,cs->StreamReleased);
        report.RemoveFromEnd(TEXT("}"));report+=FString::Printf(TEXT(",\"five_metre_before_s\":%.2f,\"five_metre_after_s\":%.2f}"),before,after);
        FFileHelper::SaveStringToFile(report,*(out/TEXT("WreckCase.json")));FPlatformMisc::RequestExitWithStatus(false,pass?0:8);break;
    }}
}

