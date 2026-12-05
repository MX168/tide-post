#include "Engine/Engine.h"
#include "IXRTrackingSystem.h"
#include "Camera/PlayerCameraManager.h"
#include "Observatory.h"
#include "TidePanel.h"
#include "TideFilm.h"
#include "PostHandbook.h"
#include "WreckInvestigation.h"
#include "Misc/CommandLine.h"
#include "Camera/CameraComponent.h"
#include "Components/InputComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "HeadMountedDisplayTypes.h"

void ATideObserver::SetupPlayerInputComponent(UInputComponent* I){
    Super::SetupPlayerInputComponent(I);
    auto bind=[this,I](FKey key,auto method){I->BindKey(key,IE_Pressed,this,method);};
    bind(EKeys::LeftMouseButton,&ATideObserver::PressLight);I->BindKey(EKeys::LeftMouseButton,IE_Released,this,&ATideObserver::ReleaseLight);
    bind(EKeys::RightMouseButton,&ATideObserver::Grip);I->BindKey(EKeys::RightMouseButton,IE_Released,this,&ATideObserver::GripUp);
    bind(EKeys::One,&ATideObserver::PanelOne);bind(EKeys::Two,&ATideObserver::PanelTwo);bind(EKeys::Three,&ATideObserver::PanelThree);bind(EKeys::I,&ATideObserver::ToggleWrist);bind(EKeys::H,&ATideObserver::ToggleHints);
    bind(EKeys::J,&ATideObserver::OpenHandbook);
    bind(EKeys::Q,&ATideObserver::CaseHint);bind(EKeys::M,&ATideObserver::ListenForCase);bind(EKeys::Escape,&ATideObserver::CaseClose);
    bind(EKeys::L,&ATideObserver::Dial);bind(EKeys::V,&ATideObserver::CycleComfort);bind(EKeys::E,&ATideObserver::Act);bind(EKeys::Tab,&ATideObserver::Station);
    bind(EKeys::F,&ATideObserver::Donate);bind(EKeys::G,&ATideObserver::ToggleSoft);
    bind(EKeys::C,&ATideObserver::PageSize);bind(EKeys::R,&ATideObserver::PageIndex);bind(EKeys::P,&ATideObserver::ReturnLetter);
    I->BindAxisKey(EKeys::MouseX,this,&ATideObserver::MouseX);I->BindAxisKey(EKeys::MouseY,this,&ATideObserver::MouseY);
    Mapping=LoadObject<UInputMappingContext>(nullptr,TEXT("/Game/TidePost/Input/IMC_Observer.IMC_Observer"));
    auto* EI=Cast<UEnhancedInputComponent>(I);auto* PC=Cast<APlayerController>(GetController());
    if(!Mapping||!EI||!PC||!PC->GetLocalPlayer())return;
    auto* sub=ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer());if(sub)sub->AddMappingContext(Mapping,0);
    auto act=[](const TCHAR* n){return LoadObject<UInputAction>(nullptr,*FString::Printf(TEXT("/Game/TidePost/Input/IA_%s.IA_%s"),n,n));};
    auto one=[this,EI,&act](const TCHAR* name,ETriggerEvent e,auto method){if(auto* a=act(name))EI->BindAction(a,e,this,method);};
    one(TEXT("Light"),ETriggerEvent::Started,&ATideObserver::PressLight);one(TEXT("Light"),ETriggerEvent::Completed,&ATideObserver::ReleaseLight);
    one(TEXT("Grip"),ETriggerEvent::Started,&ATideObserver::Grip);one(TEXT("Grip"),ETriggerEvent::Completed,&ATideObserver::GripUp);one(TEXT("Grip"),ETriggerEvent::Canceled,&ATideObserver::GripUp);
    one(TEXT("Stamp"),ETriggerEvent::Started,&ATideObserver::Act);one(TEXT("Station"),ETriggerEvent::Started,&ATideObserver::Station);
    one(TEXT("Page"),ETriggerEvent::Started,&ATideObserver::PressWrist);one(TEXT("Page"),ETriggerEvent::Completed,&ATideObserver::ReleaseWrist);one(TEXT("Offer"),ETriggerEvent::Started,&ATideObserver::Donate);
    one(TEXT("Size"),ETriggerEvent::Started,&ATideObserver::PageSize);
    one(TEXT("Poem"),ETriggerEvent::Started,&ATideObserver::ReturnLetter);
    one(TEXT("Comfort"),ETriggerEvent::Started,&ATideObserver::CycleComfort);
    if(auto* action=act(TEXT("Sprint"))){
        EI->BindActionValueLambda(action,ETriggerEvent::Started,[this](const FInputActionValue&){FastSwim=true;});
        EI->BindActionValueLambda(action,ETriggerEvent::Completed,[this](const FInputActionValue&){FastSwim=false;});
    }
    for(bool forward:{true,false}){
        if(auto* action=act(forward?TEXT("SwimForward"):TEXT("SwimRight"))){
            EI->BindActionValueLambda(action,ETriggerEvent::Triggered,[this,forward](const FInputActionValue& v){(forward?StickForward:StickRight)=v.Get<float>();});
            EI->BindActionValueLambda(action,ETriggerEvent::Completed,[this,forward](const FInputActionValue&){(forward?StickForward:StickRight)=0;});
        }
    }
    if(auto* a=act(TEXT("Turn")))EI->BindActionValueLambda(a,ETriggerEvent::Triggered,[this](const FInputActionValue& v){Snap(v.Get<float>());});
    if(auto* a=act(TEXT("Turn")))EI->BindActionValueLambda(a,ETriggerEvent::Completed,[this](const FInputActionValue&){TurnHeld=false;});
}
void ATideObserver::MouseX(float x){if(Film->Active()||Investigation->TurnRelic(x,0))return;
    if(FParse::Param(FCommandLine::Get(),TEXT("TideVirtualHMD")))Seat->AddLocalRotation(FRotator(0,x*.19f,0));
    else if(!UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled())Eye->AddLocalRotation(FRotator(0,x*.19f,0));
}
void ATideObserver::MouseY(float y){if(Film->Active()||Investigation->TurnRelic(0,y))return;
    const bool simulated=FParse::Param(FCommandLine::Get(),TEXT("TideVirtualHMD"));
    if(!simulated && UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled())return;
    USceneComponent* aim=simulated?Seat.Get():static_cast<USceneComponent*>(Eye.Get());
    FRotator r=aim->GetRelativeRotation();r.Pitch=FMath::Clamp(r.Pitch+y*.19f,-70.f,75.f);r.Roll=0;aim->SetRelativeRotation(r);
}
void ATideObserver::Snap(float x){if(Film->Active())return;
    if(FMath::Abs(x)<.35){TurnHeld=false;return;}
    if(!TurnHeld&&FMath::Abs(x)>.7){
        const FVector pivot=Eye->GetComponentLocation();
        Seat->AddLocalRotation(FRotator(0,FMath::Sign(x)*30,0));
        const FVector here=GetActorLocation();SetActorLocation(SwimTarget(here,here+pivot-Eye->GetComponentLocation()));
        TurnHeld=true;
    }
}
void ATideObserver::PressLight(){if(Film->Active())return;if(Sounding.Inspect(*this)){CaseClick=true;return;}if(Training>0&&!PracticeReady()){CaseClick=true;return;}
    if(Training<=0&&!Investigation->CardVisible()&&(PrinterAction()||InspectGray()||TideBell())){CaseClick=true;return;}
    if(Log->Phase==1&&Aimed(Local(95,0,126),15)){CaseClick=false;TriggerDown=true;AcceptFired=false;LightPressAge=0;return;}
    if(Investigation->HoldingRelic()){CaseClick=Investigation->Inspect();return;}ReceiveId=ReceiveTarget();ReadyAtPress=ReceiveId>=0&&WillLand(ReceiveId);ReceiveGrace=ReceiveAge=0;CaseClick=Training<=0&&ReceiveId<0&&Investigation&&Investigation->Inspect();if(CaseClick)return;if(ReceiveId<0&&TryGardenTouch()){CaseClick=true;return;}TriggerDown=true;AcceptFired=false;LightPressAge=0;}
void ATideObserver::ReleaseLight(){ReceiveId=-1;ReadyAtPress=false;if(CaseClick){CaseClick=false;return;}if(TriggerDown&&!AcceptFired&&Log&&Log->Phase==0&&LightPressAge<.27f)Dial();TriggerDown=false;}
void ATideObserver::Dial(){if(Film->Active())return;
    if(!Log)return;
    if(Training>0){if(!PracticeReady()||!(PracticeBits&4))return;Log->Lamp=Log->Lamp==1?2:1;PracticeBits|=Log->Lamp==2?8:16;Save();UpdateLamp(0);Sound(TEXT("Dial"));PanelTime=0;return;}
    int old=Log->Lamp;Log->Lamp=Log->Lamp%(Log->Night==1?2:5)+1;
    if(Log->Lamp<old&&!Log->bDimmed){Log->XP+=20;Log->bDimmed=true;}
    UpdateLamp(0);Sound(TEXT("Dial"));
    Tell(FString::Printf(TEXT("观测灯  %d 档  ·  %s"),Log->Lamp,Log->Lamp==1?TEXT("近读 · 护墨"):SafeReadingLight()?TEXT("搜寻 · 柔光保护中"):TEXT("远照 · 久照会褪墨")),2.4f);Save();
}
void ATideObserver::Station(){if(Film->Active()){SkipFilm();return;}
    if(!Log)return;
    SwimVelocity=FVector::ZeroVector;BlinkTime=0;Log->Station=(Log->Station+1)%3;Release();SetActorLocation(FVector(0,Log->Station==1?-158:Log->Station==2?158:0,0));Seat->SetRelativeRotation(FRotator::ZeroRotator);Eye->SetRelativeRotation(FRotator::ZeroRotator);
    Focus=-1;Look=0;Sound(TEXT("Dial"));Tell(Log->Station==0?TEXT("中央 · 观潮台"):Log->Station==1?TEXT("左舷 · 断桅望台"):TEXT("右舷 · 汽水神龛"));Save();
}
void ATideObserver::Grip(){if(Film->Active()||Investigation->HoldingRelic())return;
    if(!Log)return;
    if(Training>0){if(PracticeReady()&&(PracticeBits&1)&&!(PracticeBits&4)&&ReceiveTarget(16)==16){PendingGrip=16;GripWarning=0;Sound(TEXT("Warning"));PracticeBits|=2;Save();}return;}
    for(int i=0;i<Frames.Num();i++)if(Frames[i]->IsVisible()&&Aimed(Frames[i]->GetComponentLocation(),OpenPanels.Contains(i)?11:7)){if(!OpenPanels.Contains(i)){TogglePanel(i);return;}HeldPanel=i;return;}
    if(Investigation->GripRelic())return;
    if(Focus>=0 && FVector::Dist(Eye->GetComponentLocation(),Pages[Focus]->GetComponentLocation())<=130)Touch(false);
}
void ATideObserver::GripUp(){if(!Film->Active())Release();}
void ATideObserver::Release(){
    if(Investigation)Investigation->ReleaseRelic();
    if(Gripping&&!FullCharge)SettleGrip(InkShortGrip);
    if(Training>0&&(PendingGrip==16||Held==16)){
        if(!FullCharge){PracticeBits|=4;Sound(TEXT("Receive"));Tell(Cue("Safe"),3);}
        else {SafetyFlash=.7f;Tell(TEXT("握久了。测试页已还原，再握一下，看见红环便松手。"),4);}
        Save();
    }
    PendingGrip=-1;GripWarning=0;FullCharge=false;
    if(auto* pc=Cast<APlayerController>(GetController()))pc->SetHapticsByValue(0,0,EControllerHand::Right);
    Gripping=false;Held=-1;GripAge=0;PinchSpan=0;
    if(HeldPanel>=0){auto f=Frames[HeldPanel];if(FVector::Dist(f->GetRelativeLocation(),PanelHomes[HeldPanel])<35)f->SetRelativeLocation(PanelHomes[HeldPanel]);HeldPanel=-1;}
}
void ATideObserver::Touch(bool palm){
    if(!Log||Training>0||Log->Phase!=0||!Log->Health.IsValidIndex(Focus)||Log->Health[Focus]<=0||Log->Frozen.Contains(Focus))return;
    int id=Focus;
    if(palm){
        if(!Log->Full.Contains(id)){Log->Health[id]=FMath::Min(100.f,Log->Health[id]+5);Log->Full.Add(id);}
        ++AcceptCount;SoundAt(TEXT("Receive"),Pages[id]->GetComponentLocation());ReadStory(id);
    }else{
        if(PendingGrip>=0||Gripping)return;
        PendingGrip=id;SoundAt(TEXT("Warning"),Pages[id]->GetComponentLocation());GripWarning=0;GripAge=0;FullCharge=false;
        if(auto* pc=Cast<APlayerController>(GetController()))pc->SetHapticsByValue(.37f,.38f,EControllerHand::Right);
        Tell(TEXT("它在挣扎。现在松开，纸页会漂走。"),2);
        return;
    }
    Save();
}
void ATideObserver::Donate(){if(Film->Active())return;
    if(!Log||Training>0||Log->Phase!=0||(Log->Comfort==2?Log->Station!=2:FVector::Dist2D(GetActorLocation(),FVector(60,205,0))>122)||Focus<0){Tell(TEXT("在右舷神龛对准残片，可供奉并永久封存。"));return;}
    if(Log->Night==3&&Focus==10){Tell(TEXT("这页已经开始褪色，无法封存。"));return;}
    Log->Frozen.AddUnique(Focus);Focus=-1;Look=0;Tell(TEXT("盐壳合拢了。字迹停在此刻。"));Save();
}
void ATideObserver::Act(){
    if(!Log||Film->Active()||Sounding.Inspect(*this))return;
    if(Training>0){SkipPractice();return;}
    if(!Investigation->CardVisible()&&(PrinterAction()||InspectGray()||TideBell()))return;
    if(Investigation->Inspect()||PrinterAction()||TryGardenTouch())return;
    if(Log->Phase==4&&Log->Age>=3){if(Log->Night<5){Log->Night++;StartNight();}else Tell(TEXT("第五封信已寄出。你可以继续在这片海里巡游。"),5);return;}
    if(Log->Phase==1)Tell(TEXT("对准中间的墨水齿轮，持续压住扳机或鼠标左键三秒。"));
    else if(Log->Phase==0&&Aimed(Animals[1]->GetComponentLocation(),8))ToggleSoft();
    else if(Log->Phase==0&&Log->Station==2&&Focus>=0)Donate();
    else PageIndex();
}
void ATideObserver::Access(){if(Film->Active())return;
    if(!Log)return;
    if(Level()>=4&&Log->Words>=3&&!Log->Poem){Log->Words-=3;Log->Poem=true;Tell(TEXT("回赠诗已夹进腹舱。MS-03 朝你摆了摆尾鳍。"));Sound(TEXT("Bell"));Save();}
}
void ATideObserver::ToggleSoft(){if(Film->Active())return;if(Log&&Log->Glow>0){Log->Glow--;Log->Soft=60;Tell(TEXT("水母借你六十秒柔光。"));Save();}}
void ATideObserver::OpenHandbook(){if(!Film->Active()){Handbook->Toggle();Sound(TEXT("Panel"));}}
void ATideObserver::PageIndex(){if(Handbook->Next())return;if(Film->Active())return;if(!WristOpen&&OpenPanels.IsEmpty())ToggleWrist();else TextPage++;Sound(TEXT("Dial"));PanelTime=0;}
void ATideObserver::PageSize(){if(Film->Active())return;
    if(!Log)return;
    if(HeldPanel>=0){auto f=Frames[HeldPanel];float s=f->GetRelativeScale3D().X;f->SetRelativeScale3D(FVector(s>=1.24f?.85f:s+.2f));}
    else Log->TextSize=(Log->TextSize+1)%3;
    PanelTime=0;Save();
}
void ATideObserver::ScanHand(float Dt){
    FeedingPalm=HandValid=ControllerTracked=false;
    if(!UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled())return;
    FXRMotionControllerState controller;
    UHeadMountedDisplayFunctionLibrary::GetMotionControllerState(this,EXRSpaceType::UnrealWorldSpace,EControllerHand::Right,EXRControllerPoseType::Grip,controller);
    ControllerTracked=controller.bValid&&controller.TrackingStatus==ETrackingStatus::Tracked;
    ControllerPos=controller.ControllerLocation;
    FXRHandTrackingState s;UHeadMountedDisplayFunctionLibrary::GetHandTrackingState(this,EXRSpaceType::UnrealWorldSpace,EControllerHand::Right,s);
    if(!s.bValid||s.TrackingStatus!=ETrackingStatus::Tracked||s.HandKeyLocations.Num()<=int(EHandKeypoint::LittleTip)){
        if(ControllerTracked)TryGardenTouch(&ControllerPos);else GardenFingerDown=false;
        if(HandPinch)Release();GestureLatch=HandPinch=false;Investigation->HandLost();return;
    }
    auto pos=[&](EHandKeypoint k){return s.HandKeyLocations[int(k)];};
    const FVector palm=pos(EHandKeypoint::Palm),idx=pos(EHandKeypoint::IndexTip);
    const bool pinch=FVector::Dist(idx,pos(EHandKeypoint::ThumbTip))<2.6;
    const bool fist=FVector::Dist(pos(EHandKeypoint::MiddleTip),palm)<6.2;
    FVector normal=FVector::CrossProduct(pos(EHandKeypoint::IndexProximal)-pos(EHandKeypoint::Wrist),pos(EHandKeypoint::LittleProximal)-pos(EHandKeypoint::Wrist)).GetSafeNormal();
    HandValid=true;HandPos=palm;
    FeedingPalm=!fist&&!pinch&&normal.Z>.35f&&FVector::Dist(palm,Local(95,0,126))<58;
    if(!GestureLatch&&pinch&&Training<=0&&Log->Phase==2&&FVector::Dist(idx,Letter->GetComponentLocation())<18){
        PrinterAction(true);GestureLatch=HandPinch=true;return;
    }
    if(Training>0&&!PracticeReady()){
        if(pinch&&!HandPinch&&Sounding.Awaiting)Sounding.Inspect(*this);
        HandPinch=pinch;return;
    }
    TryGardenTouch(&idx);
    const FVector pointing=(idx-pos(EHandKeypoint::IndexProximal)).GetSafeNormal();
    Investigation->AimHand(FRotationMatrix::MakeFromXZ(pointing,normal).ToQuat());
    if(Training<=0&&Investigation->HandGesture(palm,idx,pos(EHandKeypoint::ThumbTip),pointing,normal.Z>.65f&&!fist,Dt)){
        GestureLatch=true;HandPinch=pinch||fist;return;
    }
    bool nearPage=Pages.IsValidIndex(Focus)&&FVector::Dist(palm,Pages[Focus]->GetComponentLocation())<=22;
    if(!GestureLatch){
        if(Training>0 && PracticePage && FVector::Dist(palm,PracticePage->GetComponentLocation())<24){if(fist)Grip();else if(normal.Z>.45)PracticeAccept();GestureLatch=true;}
        else if(pinch&&FVector::Dist(idx,Lever->GetComponentLocation())<14){Dial();GestureLatch=true;}
        else if(Log->Phase==3&&FVector::Dist(palm,Letter->GetComponentLocation())<17&&LastPalmZ-palm.Z>Dt*8){FinishNight();GestureLatch=true;}
        else if(Log->Phase==4&&Log->Age>=3&&pinch){Act();GestureLatch=true;}
        else if(nearPage&&(fist||(normal.Z>.45&&WillLand(Focus)))){if(fist)Touch(false);else Touch(true);GestureLatch=true;}
        else if(pinch){for(int i=0;i<Frames.Num();i++)if(Frames[i]->IsVisible()&&FVector::Dist(idx,Frames[i]->GetComponentLocation())<22){if(!OpenPanels.Contains(i))TogglePanel(i);else HeldPanel=i;GestureLatch=true;break;}}
        if(!GestureLatch&&pinch&&FVector::Dist(idx,Shell->GetComponentLocation())<14){if(!TideBell(true))Station();GestureLatch=true;}
    }
    if(HeldPanel>=0&&pinch){
        FXRHandTrackingState other;
        UHeadMountedDisplayFunctionLibrary::GetHandTrackingState(this,EXRSpaceType::UnrealWorldSpace,EControllerHand::Left,other);
        if(other.bValid&&other.TrackingStatus==ETrackingStatus::Tracked&&other.HandKeyLocations.Num()>int(EHandKeypoint::IndexTip)){
            auto left=other.HandKeyLocations[int(EHandKeypoint::IndexTip)];
            if(FVector::Dist(left,other.HandKeyLocations[int(EHandKeypoint::ThumbTip)])<2.6){
                float span=FVector::Dist(left,idx);
                if(PinchSpan<=0){PinchSpan=FMath::Max(5.f,span);InitialPanelScale=Frames[HeldPanel]->GetRelativeScale3D().X;}
                Frames[HeldPanel]->SetRelativeScale3D(FVector(FMath::Clamp(InitialPanelScale*span/PinchSpan,.72f,1.5f)));
            }else PinchSpan=0;
        }else PinchSpan=0;
    }else PinchSpan=0;
    if(!pinch&&!fist&&HandPinch)Release();
    if(!pinch&&!fist&&!nearPage)GestureLatch=false;
    HandPinch=pinch||fist;LastPalmZ=palm.Z;
}



void ATideObserver::CaseHint(){if(Film->Active())return;if(Investigation)Investigation->Hint();}
void ATideObserver::CaseClose(){if(Film->Active()){SkipFilm();return;}if(Investigation&&Investigation->CardVisible()){Investigation->CloseCard();return;}if(Handbook->Page>=0){Handbook->Toggle();return;}SkipPractice();}
void ATideObserver::ListenForCase(){if(Film->Active())return;if(Investigation)Investigation->Listen();}
void ATideObserver::PressWrist(){if(Film->Active())return;VoiceWristHeld=true;VoiceWristFired=false;VoicePressAge=0;}
void ATideObserver::ReleaseWrist(){if(Film->Active())return;if(VoiceWristHeld&&!VoiceWristFired){if(Handbook->Page>=0)Handbook->Next();else if(Elapsed-LastWristTap<.4f)OpenHandbook();else ToggleWrist();LastWristTap=Elapsed;}VoiceWristHeld=false;}

bool ATideObserver::HeadTouchesScenery(const FVector& from,const FVector& to)const{
    FCollisionQueryParams q(SCENE_QUERY_STAT(TideRoomScale),true,this);
    const auto shape=FCollisionShape::MakeSphere(5.f);FHitResult hit;
    if(GetWorld()->OverlapBlockingTestByChannel(to,FQuat::Identity,ECC_GameTraceChannel1,shape,q))return true;
    return !from.Equals(to,.02)&&GetWorld()->SweepSingleByChannel(hit,from,to,FQuat::Identity,ECC_GameTraceChannel1,shape,q);
}
void ATideObserver::TrackingComfort(float dt){
    if(!GEngine||!GEngine->XRSystem.IsValid()||!UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled()){
        TrackingPaused=HadTrackedHead=HaveClearHead=HeadObstructed=false;return;
    }
    const auto& xr=GEngine->XRSystem;
    const bool tracked=xr->IsTracking(IXRTrackingSystem::HMDDeviceId)&&xr->HasValidTrackingPosition();
    if(tracked)HadTrackedHead=true;
    const bool lost=HadTrackedHead&&!tracked;
    if(lost&&!TrackingPaused){SwimVelocity=FVector::ZeroVector;BlinkTime=0;Investigation->HandLost();}
    TrackingPaused=lost;
    if(BlinkTime>0)return;
    const FTransform seat=Seat->GetComponentTransform();
    const FVector eye=Eye->GetComponentLocation();
    if(tracked){
        HeadObstructed=HeadTouchesScenery(HaveClearHead?seat.TransformPosition(LastClearHeadLocal):eye,eye);
        if(!HeadObstructed){LastClearHeadLocal=seat.InverseTransformPosition(eye);HaveClearHead=true;}
        else{SwimVelocity=FVector::ZeroVector;BlinkTime=0;}
    }
    const float goal=HeadObstructed?1.f:lost?.8f:0.f;
    const float opacity=HeadObstructed?1.f:FMath::FInterpConstantTo(GeometryFade,goal,dt,6.f);
    if(!FMath::IsNearlyEqual(GeometryFade,opacity)){
        GeometryFade=opacity;
        if(auto* pc=Cast<APlayerController>(GetController());pc&&pc->PlayerCameraManager)
            pc->PlayerCameraManager->SetManualCameraFade(GeometryFade,FLinearColor::Black,false);
    }
}
