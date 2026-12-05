#include "Modules/ModuleManager.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/SkeletalMesh.h"
#include "SkeletalRenderPublic.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraComponent.h"
#include "Components/SpotLightComponent.h"
#include "IXRTrackingSystem.h"
#include "IHeadMountedDisplay.h"
#include "StereoRendering.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "Observatory.h"
#include "ShelfDiveCheck.h"
#include "WreckCaseCheck.h"
#include "GuidePlaytest.h"
#include "MailroomContactCheck.h"
#include "ReefGardenCheck.h"
#include "SeaFlowCheck.h"
#include "WildlifeCheck.h"
#include "OuterSeaCheck.h"
#include "PostRouteCheck.h"
#include "KeeperCheck.h"
#include "SoundingCheck.h"
#include "WreckInvestigation.h"
#include "GameFramework/WorldSettings.h"
#include "Kismet/GameplayStatics.h"
#include "UnrealClient.h"
#include "Misc/CommandLine.h"
#include "Misc/CoreDelegates.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

class FTidePostModule final : public FDefaultGameModuleImpl {
    enum class ECheck { None, Keeper, PostRoute, OuterSea, Sounding, Wildlife, Flow, Garden, Light, Contact, Guide, Paper, Lamp, Headset, Probe, Water, Reef, Portrait, Drift, Shelf, Wreck };
    FPostRouteCheck PostRoute;
    FTideOuterSeaCheck OuterSea;
    FTideFlowCheck Flow;
    FTideWildlifeCheck Wildlife;
    FTideSoundingCheck Sounding;
    FReefGardenCheck Garden;
    FGuidePlaytest Guide;
    FMailroomContactCheck Contacts;
    FWreckCaseCheck WreckCheck;
    FShelfDiveCheck ShelfDive;
    ECheck Check = ECheck::None;
    FDelegateHandle TickHandle;
    double Start = 0;
    double LastCapture = 0;
    int32 Step = 0;
    int32 StereoFrames = 0;
    int32 InitialLamp = -1;float FarRange=0,LampFirst=0;bool LowUnmarked=false,HighUnread=false;
    FVector InitialSeat = FVector::ZeroVector;
    double SwimStartX=0; bool SawSwim=false, SawStation=false, ShelfStarted=false, ShelfCrossed=false, ShelfMirror=false;
    int CaseFrame=0;
    double CaseStart=0,SnapDegrees=0,SnapShift=0;
    FRotator ReadingOrigin=FRotator::ZeroRotator;
    FString CaseSight,CaseRay;int SightIndex=-2;
    float BeforeYaw=0;
    FVector BeforeEye=FVector::ZeroVector;
    bool WreckManifest=false,SnapStable=false;
    FString Output;
    TArray<float> LastAirZ;
    TArray<FVector> FirstFlakes;
    int RisingSamples=0,VerticalSamples=0;
    float DriftStart=0;
    void CheckLamp(ATideObserver* d,double now){
        if(!d||!d->Log||!d->Investigation||FScreenshotRequest::IsScreenshotRequested())return;
        auto* cs=d->Investigation.Get();const int key=static_cast<int>(EWreckObject::Ledger);const FVector target=cs->Point(key);
        auto place=[&](bool near){
            const TArray<FVector> positions=near?TArray<FVector>{{-134,-110,120},{-131,-117,112},{-109,-161,121}}:TArray<FVector>{{-28,-75,116},{-50,-68,113},{-44,-112,122},{-66,-70,107},{-31,-160,112}};
            for(const FVector& local:positions){
                const FVector pos=FVector(1550,-920,0)+FRotator(0,-76,0).RotateVector(local);
                if(cs->FindTarget(pos,(target-pos).GetSafeNormal(),520,.035f)!=key)continue;
                FHitResult hit;FCollisionQueryParams ray(SCENE_QUERY_STAT(TideLampProof),true,d);ray.AddIgnoredActor(cs->Objects[key]);
                if(d->GetWorld()->LineTraceSingleByChannel(hit,pos,target,ECC_Visibility,ray)&&hit.Distance+3.f<(target-pos).Size())continue;
                d->SetActorLocation(d->GetActorLocation()+pos-d->Eye->GetComponentLocation());d->Eye->SetWorldRotation((target-pos).Rotation());return float(FVector::Dist(pos,target));
            }return 0.f;
        };
        if(Step==0){if(now-Start<1.5)return;FarRange=place(false);LastCapture=now;++Step;return;}
        if(now-LastCapture<2.f)return;
        LastCapture=now;
        auto shot=[&](const TCHAR* name){FScreenshotRequest::RequestScreenshot(Output/name,false,false);};
        switch(Step++){
        case 1: LowUnmarked=!cs->Journal->LampClasp;LampFirst=d->Beam->Intensity;shot(TEXT("Ledger_far_1.png"));break;
        case 2:d->Dial();break;
        case 3:shot(TEXT("Ledger_far_2.png"));break;
        case 4:place(true);break;
        case 5:HighUnread=!cs->Journal->LampMargin;shot(TEXT("Ledger_near_2.png"));break;
        case 6:d->Dial();break;
        case 7:shot(TEXT("Ledger_near_1.png"));break;
        case 8:{
            const auto* saved=Cast<UWreckJournal>(UGameplayStatics::LoadGameFromSlot(cs->Slot,0));
            bool ok=FarRange>160&&LowUnmarked&&HighUnread&&cs->Journal->LampClasp&&cs->Journal->LampMargin&&saved&&saved->LampMargin&&d->Log->Lamp==1&&d->SafeReadingLight();
            FString json=FString::Printf(TEXT("{\"passed\":%s,\"distance_cm\":%.1f,\"first_lumens\":%.1f,\"far_soft_did_not_reveal\":%d,\"found_clasp\":%d,\"strong_did_not_read_margin\":%d,\"margin_saved\":%d}"),ok?TEXT("true"):TEXT("false"),FarRange,LampFirst,LowUnmarked,cs->Journal->LampClasp,HighUnread,saved&&saved->LampMargin);
            FFileHelper::SaveStringToFile(json,*(Output/TEXT("Lamp.json")));FPlatformMisc::RequestExitWithStatus(false,ok?0:12);break;}
        }
    }
    void VerifyFrame() {
        if (!GEngine || !GEngine->GameViewport) return;
        auto* World = GEngine->GameViewport->GetWorld();
        auto* PC = World ? World->GetFirstPlayerController() : nullptr;
        APawn* Pawn = PC ? PC->GetPawn() : nullptr;
        auto* Camera = Pawn ? Pawn->FindComponentByClass<UCameraComponent>() : nullptr;
        if (!Camera) return;
        const double Now = FPlatformTime::Seconds();
        if (Start == 0) {
            Start = Now;
            Output = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("OpticsChecks"));
            IFileManager::Get().MakeDirectory(*Output,true);
        }
        if(Check==ECheck::Keeper){FTideKeeperCheck::Run(Cast<ATideObserver>(Pawn),Output);return;}
        if(Check==ECheck::PostRoute){PostRoute.Tick(PC,Cast<ATideObserver>(Pawn),Output);return;}
        if(Check==ECheck::OuterSea){OuterSea.Tick(PC,Cast<ATideObserver>(Pawn),Output);return;}
        if(Check==ECheck::Sounding){Sounding.Tick(PC,Cast<ATideObserver>(Pawn),Output);return;}
        if(Check==ECheck::Wildlife){Wildlife.Tick(PC,Cast<ATideObserver>(Pawn),Output);return;}
        if(Check==ECheck::Flow){Flow.Tick(PC,Cast<ATideObserver>(Pawn),Output);return;}
        if(Check==ECheck::Garden||Check==ECheck::Light){Garden.Tick(PC,Cast<ATideObserver>(Pawn),Output,Check==ECheck::Light);return;}
        if(Check==ECheck::Guide||Check==ECheck::Paper){Guide.Tick(PC,Cast<ATideObserver>(Pawn),Output,Check==ECheck::Paper);return;}
        if(Check==ECheck::Lamp){CheckLamp(Cast<ATideObserver>(Pawn),Now);return;}
        if (Check == ECheck::Headset) {
            auto XR=GEngine->XRSystem;
            FVector Head=FVector::ZeroVector, Left=FVector::ZeroVector, Right=FVector::ZeroVector;
            FQuat Rot=FQuat::Identity;
            const bool Stereo=GEngine->StereoRenderingDevice.IsValid() && GEngine->StereoRenderingDevice->IsStereoEnabled();
            const bool Pose=XR.IsValid() && XR->GetCurrentPose(IXRTrackingSystem::HMDDeviceId,Rot,Head);
            const bool Eyes=XR.IsValid() && XR->GetRelativeEyePose(IXRTrackingSystem::HMDDeviceId,0,Rot,Left) && XR->GetRelativeEyePose(IXRTrackingSystem::HMDDeviceId,1,Rot,Right);
            const float Separation=FVector::Distance(Left,Right);
            const bool Ok=Stereo && Pose && Eyes && Separation>3 && Separation<10;
            if (Ok) {
                ++StereoFrames;
                if(StereoFrames==20){
                    const auto* ledger=Cast<UTideLedger>(UGameplayStatics::LoadGameFromSlot(TEXT("TidePost_Ledger"),0));
                    InitialLamp=ledger?ledger->Lamp:1;InitialSeat=Pawn->GetActorLocation();
                }
                if(StereoFrames==42){
                    SawStation=FVector::Dist(Pawn->GetActorLocation(),InitialSeat)>100;
                    SwimStartX=Pawn->GetActorLocation().X;
                }
                if(StereoFrames>=42&&StereoFrames<100){
                    auto* sub=ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer());
                    if(sub)sub->InjectInputForAction(LoadObject<UInputAction>(nullptr,TEXT("/Game/TidePost/Input/IA_SwimForward.IA_SwimForward")),FInputActionValue(1.f),{},{});
                    SawSwim|=FMath::Abs(Pawn->GetActorLocation().X-SwimStartX)>3.;
                }
                if(Now-Start>4 && SawSwim && !ShelfStarted){
                    Pawn->SetActorLocation(FVector(520,752,-77));
                    Pawn->AddActorWorldRotation(FRotator(0,90-Camera->GetComponentRotation().Yaw,0));
                    ShelfStarted=true;
                }
                if(ShelfStarted && !ShelfCrossed){
                    auto* input=ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer());
                    if(input){
                        input->InjectInputForAction(LoadObject<UInputAction>(nullptr,TEXT("/Game/TidePost/Input/IA_SwimForward")),FInputActionValue(1.f),{},{});
                        input->InjectInputForAction(LoadObject<UInputAction>(nullptr,TEXT("/Game/TidePost/Input/IA_Sprint")),FInputActionValue(true),{},{});
                    }
                    const FVector point=Camera->GetComponentLocation();
                    if(!ShelfMirror && point.Y>830 && !FScreenshotRequest::IsScreenshotRequested()){
                        ShelfMirror=true;FScreenshotRequest::RequestScreenshot(Output/TEXT("HeadsetReef.png"),false,false);
                    }
                    ShelfCrossed=point.Y>1190 && FMath::Abs(point.X-520)<115 && point.Z>-105 && point.Z<175;
                }
                if(ShelfCrossed){
                    if(!CaseStart)CaseStart=Now;
                    if(Now-CaseStart>1.8){
                        auto* sub=ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer());
                        if(CaseFrame==0){
                            auto* origin=Camera->GetAttachParent();ReadingOrigin=origin->GetComponentRotation();
                            const FVector desired=FRotator(-32,Camera->GetComponentRotation().Yaw,0).Vector();
                            origin->SetWorldRotation(FQuat::FindBetweenNormals(Camera->GetForwardVector(),desired)*origin->GetComponentQuat());
                            const FVector mark(109,-94,77);
                            Pawn->SetActorLocation(Pawn->GetActorLocation()+mark-Camera->GetComponentLocation()-Camera->GetForwardVector()*78);
                        }else if(CaseFrame==3){
                            const FVector mark(109,-94,77);
                            Pawn->SetActorLocation(Pawn->GetActorLocation()+mark-Camera->GetComponentLocation()-Camera->GetForwardVector()*80);
                        }else if(CaseFrame==6&&sub){
                            if(auto* casework=Pawn->FindComponentByClass<UWreckInvestigation>()){
                                FVector origin,ray;casework->AimRay(origin,ray);SightIndex=casework->AimTarget();CaseSight=origin.ToString();CaseRay=ray.ToString();
                            }
                            sub->InjectInputForAction(LoadObject<UInputAction>(nullptr,TEXT("/Game/TidePost/Input/IA_Stamp")),FInputActionValue(true),{},{});
                        }else if(CaseFrame==11){
                            if(auto* saved=Cast<UWreckJournal>(UGameplayStatics::LoadGameFromSlot(TEXT("TidePost_Ledger_Nanqi"),0)))WreckManifest=(saved->Notes&1)!=0;
                            if(WreckManifest&&!FScreenshotRequest::IsScreenshotRequested())FScreenshotRequest::RequestScreenshot(Output/TEXT("HeadsetCase.png"),false,false);
                        }else if(CaseFrame==14){
                            Camera->GetAttachParent()->SetWorldRotation(ReadingOrigin);
                        }else if(CaseFrame==18&&sub){
                            BeforeYaw=Camera->GetComponentRotation().Yaw;BeforeEye=Camera->GetComponentLocation();
                            sub->InjectInputForAction(LoadObject<UInputAction>(nullptr,TEXT("/Game/TidePost/Input/IA_Turn")),FInputActionValue(1.f),{},{});
                        }else if(CaseFrame==23){
                            SnapDegrees=FMath::Abs(FMath::FindDeltaAngleDegrees(BeforeYaw,Camera->GetComponentRotation().Yaw));
                            SnapShift=FVector::Dist(BeforeEye,Camera->GetComponentLocation());SnapStable=FMath::IsNearlyEqual(SnapDegrees,30.,1.)&&SnapShift<4.;
                        }
                        ++CaseFrame;
                    }
                }
                if(StereoFrames==25 || StereoFrames==35){
                    auto* Sub=ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer());
                    const TCHAR* Path=StereoFrames==25?TEXT("/Game/TidePost/Input/IA_Light.IA_Light"):TEXT("/Game/TidePost/Input/IA_Station.IA_Station");
                    if(Sub)Sub->InjectInputForAction(LoadObject<UInputAction>(nullptr,Path),FInputActionValue(true),{},{});
                }
            }
            // Leave a short window for live input and compositor statistics.
            if (Step==0 && StereoFrames>=20) {
                FScreenshotRequest::RequestScreenshot(Output/TEXT("HeadsetMirror.png"),false,false);
                Step=1;
            }
            if ((Now-Start>16 && StereoFrames>=60 && CaseFrame>23) || Now-Start>45) {
                const auto* ledger=Cast<UTideLedger>(UGameplayStatics::LoadGameFromSlot(TEXT("TidePost_Ledger"),0));
                const bool lamp=ledger && InitialLamp>0 && ledger->Lamp!=InitialLamp;
                const bool station=InitialLamp>0 && SawStation;
                const bool Pass=Ok && StereoFrames>=60 && lamp && station && SawSwim && ShelfCrossed && WreckManifest && SnapStable;
                FString Report=FString::Printf(TEXT("{\"runtime\":\"%s\",\"stereo\":%s,\"pose_valid\":%s,\"two_eye_poses\":%s,\"eye_separation_cm\":%.4f,\"tracked_stereo_frames\":%d,\"elapsed_s\":%.2f,\"passed\":%s}"),
                    XR.IsValid()?*XR->GetSystemName().ToString():TEXT("none"),Stereo?TEXT("true"):TEXT("false"),Pose?TEXT("true"):TEXT("false"),Eyes?TEXT("true"):TEXT("false"),Separation,StereoFrames,Now-Start,Pass?TEXT("true"):TEXT("false"));
                Report.RemoveFromEnd(TEXT("}"));
                Report+=FString::Printf(TEXT(",\"in_game_light_changed\":%s,\"in_game_seat_changed\":%s}"),lamp?TEXT("true"):TEXT("false"),station?TEXT("true"):TEXT("false"));
                Report.RemoveFromEnd(TEXT("}"));
                Report+=FString::Printf(TEXT(",\"in_game_swim\":%s}"),SawSwim?TEXT("true"):TEXT("false"));
                Report.RemoveFromEnd(TEXT("}"));
                Report+=FString::Printf(TEXT(",\"in_game_reef_arch_crossed\":%s}"),ShelfCrossed?TEXT("true"):TEXT("false"));
                Report.RemoveFromEnd(TEXT("}"));
                Report+=FString::Printf(TEXT(",\"wreck_manifest_via_xr_action\":%s,\"snap_degrees\":%.2f,\"turn_eye_shift_cm\":%.3f,\"world_units_per_metre\":%.1f}"),WreckManifest?TEXT("true"):TEXT("false"),SnapDegrees,SnapShift,World->GetWorldSettings()->WorldToMeters);
                Report.RemoveFromEnd(TEXT("}"));Report+=FString::Printf(TEXT(",\"investigation_focus\":%d,\"ray_origin_cm\":\"%s\",\"ray_direction\":\"%s\"}"),SightIndex,*CaseSight,*CaseRay);
                FFileHelper::SaveStringToFile(Report,*(Output/TEXT("Headset.json")));
                FPlatformMisc::RequestExitWithStatus(false,Pass?0:2);
            }
            return;
        }
        if(Check==ECheck::Contact){Contacts.Tick(Cast<ATideObserver>(Pawn),Output);return;}
        if(Check==ECheck::Wreck){WreckCheck.Tick(PC,Cast<ATideObserver>(Pawn),Camera,Output);return;}
        if(Check==ECheck::Shelf){ShelfDive.Tick(PC,Cast<ATideObserver>(Pawn),Camera,Output);return;}
        if(Check==ECheck::Drift){
            const double time=World->GetTimeSeconds();
            if(time<2)return;
            const FVector eye(103,62,109),look(582,-208,165);
            Camera->bLockToHmd=false;Camera->SetWorldLocation(eye);Camera->SetWorldRotation((look-eye).Rotation());Camera->SetFieldOfView(73);
            if(LastCapture==0){LastCapture=time;DriftStart=time;return;}
            if(time-LastCapture+.0001<1./12.||FScreenshotRequest::IsScreenshotRequested())return;
            LastCapture=time;
            TArray<UInstancedStaticMeshComponent*> batches;Pawn->GetComponents(batches);
            int flakes=0,bubbles=0;double flakeTravel=0;
            for(auto* c:batches){
                const bool air=c->ComponentHasTag(TEXT("TideAir"));
                if(!air&&!c->ComponentHasTag(TEXT("TideFlakes")))continue;
                const int count=c->GetInstanceCount();
                if(air){bubbles=count;if(!Step)LastAirZ.SetNum(count);}
                else{flakes=count;if(!Step)FirstFlakes.SetNum(count);}
                for(int i=0;i<count;i++){
                    FTransform pose;c->GetInstanceTransform(i,pose,true);const FVector pos=pose.GetLocation();
                    if(air){
                        if(Step){++VerticalSamples;if(pos.Z>LastAirZ[i])++RisingSamples;}
                        LastAirZ[i]=pos.Z;
                    }else{
                        if(!Step)FirstFlakes[i]=pos;
                        flakeTravel+=FVector::Dist(FirstFlakes[i],pos);
                    }
                }
            }
            if(Step>=48){
                const bool pass=bubbles==100&&flakes==204&&VerticalSamples>0&&RisingSamples>.95*VerticalSamples&&flakeTravel>flakes*3.;
                const FString data=FString::Printf(TEXT("{\"bubbles\":%d,\"flakes\":%d,\"frames\":%d,\"game_seconds\":%.2f,\"rising_intervals\":%d,\"sampled_intervals\":%d,\"mean_flake_travel_cm\":%.2f,\"passed\":%s}"),bubbles,flakes,Step,time-DriftStart,RisingSamples,VerticalSamples,flakeTravel/FMath::Max(1,flakes),pass?TEXT("true"):TEXT("false"));
                FFileHelper::SaveStringToFile(data,*(Output/TEXT("SeaDrift.json")));
                FPlatformMisc::RequestExitWithStatus(false,pass?0:5);return;
            }
            FScreenshotRequest::RequestScreenshot(Output/FString::Printf(TEXT("Drift_%03d.png"),Step++),false,false);return;
        }
        if(Check==ECheck::Portrait){
            if(Now-Start<6||Now-LastCapture<1.2)return;
            LastCapture=Now;
            if(Step==0){
                const FVector eye(635,-205,129);Camera->bLockToHmd=false;Camera->SetWorldLocation(eye);
                Camera->SetWorldRotation((FVector(1460,-900,310)-eye).Rotation());Camera->SetFieldOfView(75);
            }else if(Step==1)FScreenshotRequest::RequestScreenshot(Output/TEXT("BlueWreck.png"),false,false);
            else FPlatformMisc::RequestExitWithStatus(false,0);
            ++Step;return;
        }
        if(Check==ECheck::Reef){
            if(Now-Start<6)return;
            if(Step>=2){if(Now-LastCapture>.8)FPlatformMisc::RequestExitWithStatus(false,0);return;}
            const bool turtle=Step==1;
            const FName species=turtle?TEXT("SK_SeaTurtle"):TEXT("SK_Cuttlefish");
            TArray<USkeletalMeshComponent*> living;Pawn->GetComponents<USkeletalMeshComponent>(living);
            for(auto* animal:living)if(animal->GetSkeletalMeshAsset() && animal->GetSkeletalMeshAsset()->GetFName()==species){
                const FVector target=animal->GetComponentLocation();
                const FVector point=target+(turtle?FVector(-102,-85,37):FVector(-57,-41,25));
                Camera->bLockToHmd=false;Camera->SetWorldLocation(point);Camera->SetWorldRotation((target-point).Rotation());Camera->SetFieldOfView(42);
                if(LastCapture==0){LastCapture=Now;return;}
                if(Now-LastCapture<1.2)return;
                TArray<FFinalSkinVertex> skin;animal->GetCPUSkinnedVertices(skin,0);
                FBox actual(ForceInit);
                for(const auto& v:skin)actual+=FVector(v.Position);
                const FString report=FString::Printf(TEXT("component %s\nrender bounds %s\nskinned local cm %s\nvertices %d"),*target.ToString(),*animal->Bounds.GetBox().ToString(),*actual.ToString(),skin.Num());
                FFileHelper::SaveStringToFile(report,*(Output/(turtle?TEXT("TurtlePose.txt"):TEXT("CuttlePose.txt"))));
                FScreenshotRequest::RequestScreenshot(Output/(turtle?TEXT("SeaTurtle.png"):TEXT("Cuttlefish.png")),false,false);
                LastCapture=Now;++Step;return;
            }
            FPlatformMisc::RequestExitWithStatus(false,4);return;
        }
        if (Now-Start<3 || Now-LastCapture<.65) return;
        LastCapture=Now;
        const bool Probe=Check==ECheck::Probe;
        const int32 Count=Probe?6:2;
        if (Step>=Count*2) {FPlatformMisc::RequestExitWithStatus(false,0);return;}
        const int32 Face=Step/2;
        if ((Step%2)==0) {
            static const FRotator Rotations[]={{0,0,0},{0,90,0},{0,180,0},{0,-90,0},{90,0,0},{-90,0,0}};
            Camera->bLockToHmd=false;
            if (Probe) Camera->SetWorldLocation(FVector(50,0,1450));
            Camera->SetWorldRotation(Probe?Rotations[Face]:FRotator(49.1f,-16.0f,0));
            Camera->SetFieldOfView(Probe?90.f:Face==0?84.f:15.f);
        } else {
            FString Name=Probe?FString::Printf(TEXT("Face%d.png"),Face):Face==0?TEXT("WaterSurface.png"):TEXT("MoonDetail.png");
            FScreenshotRequest::RequestScreenshot(Output/Name,false,false);
        }
        ++Step;
    }
public:
    void StartupModule() override {
        const TCHAR* Args=FCommandLine::Get();
        if(FParse::Param(Args,TEXT("TideKeeperCheck")))Check=ECheck::Keeper;
        else if(FParse::Param(Args,TEXT("TidePostRouteCheck")))Check=ECheck::PostRoute;
        else if(FParse::Param(Args,TEXT("TideOuterSeaCheck")))Check=ECheck::OuterSea;
        else if(FParse::Param(Args,TEXT("TideMythCheck")))Check=ECheck::Sounding;
        else if(FParse::Param(Args,TEXT("TideWildlifeCheck")))Check=ECheck::Wildlife;
        else if(FParse::Param(Args,TEXT("TideFlowCheck")))Check=ECheck::Flow;
        else if(FParse::Param(Args,TEXT("TideGardenCheck")))Check=ECheck::Garden;
        else if(FParse::Param(Args,TEXT("TideLightCheck")))Check=ECheck::Light;
        else if(FParse::Param(Args,TEXT("TideContactCheck")))Check=ECheck::Contact;
        else if(FParse::Param(Args,TEXT("TideGuideCheck")))Check=ECheck::Guide;
        else if(FParse::Param(Args,TEXT("TidePaperCheck")))Check=ECheck::Paper;
        else if(FParse::Param(Args,TEXT("TideLampCheck")))Check=ECheck::Lamp;
        else if(FParse::Param(Args,TEXT("TideXRVerify")))Check=ECheck::Headset;
        else if(FParse::Param(Args,TEXT("TideWaterCapture")))Check=ECheck::Probe;
        else if(FParse::Param(Args,TEXT("TideWreckCheck")))Check=ECheck::Wreck;
        else if(FParse::Param(Args,TEXT("TideShelfDive")))Check=ECheck::Shelf;
        else if(FParse::Param(Args,TEXT("TideSeaDrift")))Check=ECheck::Drift;
        else if(FParse::Param(Args,TEXT("TideWaterPortrait")))Check=ECheck::Portrait;
        else if(FParse::Param(Args,TEXT("TideReefReview")))Check=ECheck::Reef;
        else if(FParse::Param(Args,TEXT("TideOpticsReview")))Check=ECheck::Water;
        if(Check!=ECheck::None) TickHandle=FCoreDelegates::OnEndFrame.AddRaw(this,&FTidePostModule::VerifyFrame);
    }
    void ShutdownModule() override {if(TickHandle.IsValid())FCoreDelegates::OnEndFrame.Remove(TickHandle);}
};
IMPLEMENT_PRIMARY_GAME_MODULE(FTidePostModule,TidePost,"TidePost");


