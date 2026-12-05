#include "OuterSeaCheck.h"
#include "Observatory.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

void FTideOuterSeaCheck::Tick(APlayerController* PC, ATideObserver* D, const FString& Out)
{
    if (!D || !D->Log || FScreenshotRequest::IsScreenshotRequested()) return;
    const double Now=FPlatformTime::Seconds();
    auto& Contacts=D->AnimalContacts;
    auto& Sound=D->Sounding;
    auto* Cam=D->Eye.Get();
    auto Fail=[&](const FString& Why){
        FFileHelper::SaveStringToFile(Why,*(Out/TEXT("OuterSeaFailure.txt")));
        FPlatformMisc::RequestExitWithStatus(false,43);
    };
    auto Shot=[&](const TCHAR* Name){ FScreenshotRequest::RequestScreenshot(Out/(FString(Name)+TEXT(".png")),false,false); };
    auto Pose=[&](FVector P,FVector Target,float FOV){
        D->SetActorLocation(D->GetActorLocation()+P-Cam->GetComponentLocation());
        const FRotator Rot=(Target-P).Rotation();
        PC->SetControlRotation(Rot);Cam->SetWorldRotation(Rot);Cam->SetFieldOfView(FOV);
    };
    if (Stage==0)
    {
        if (Contacts.Bodies.IsEmpty()||!Sound.FarEyeSkin||!Sound.FarEye) { Fail(TEXT("Missing live eye or collision bodies"));return; }
        D->Training=0;D->Log->Night=3;D->Log->Phase=0;
        Cam->bLockToHmd=false;
        for (auto& B : Contacts.Bodies)
        {
            if (B.Species==TEXT("EchoBell") && B.Mesh->GetMaterial(0)->GetName()==TEXT("M_EchoBell_Membrane")) JellyMask|=1;
            if (B.Species==TEXT("MoonJelly") && B.Mesh->GetMaterial(0)->GetName()==TEXT("M_MoonJelly_Membrane")) JellyMask|=2;
            if (B.Species==TEXT("MS03"))
                Channel=B.Shape->GetCollisionObjectType()==ECC_GameTraceChannel3 &&
                    B.Shape->GetCollisionResponseToChannel(ECC_GameTraceChannel3)==ECR_Block &&
                    B.Shape->GetCollisionResponseToChannel(ECC_Pawn)==ECR_Ignore &&
                    B.Shape->GetCollisionResponseToChannel(ECC_GameTraceChannel1)==ECR_Ignore;
        }
        Last=Now; ++Stage;return;
    }
    if (Stage==1)
    {
        // Replay three frame rates through the same routes and collider solver used by player movement.
        constexpr int Rates[]={30,60,90};
        constexpr int Seconds=24;
        const int32 Pass=FMath::Min(2,Sample/(Seconds*30));
        const int32 Substeps=Rates[Pass]/30;
        for (int32 Step=0; Step<8 && Sample<Seconds*30*3; ++Step)
        {
            D->Log->Night=1+FMath::Min(4,Sample/(Seconds*30*3/5));
            D->Log->Storm=D->Log->Night==4;
            D->Log->Lamp=D->Log->Storm?4:1;
            D->WarningTime=D->Log->Storm?4.f:0.f;
            D->Log->Phase=(Sample/120)%5;
            for(int32 Sub=0;Sub<Substeps;++Sub){
                const float Dt=1.f/Rates[Pass];
                D->AnimalContacts.BeginRoutes(); D->Elapsed+=Dt;
                Sound.Tick(*D,Dt);D->PositionObjects(Dt);
                ++Frames;Responses+=Contacts.LastCorrections;
                int32 Intersections=0;
                for (int32 I=0;I<Contacts.Placed.Num();++I){
                    const auto& A=Contacts.Bodies[Contacts.Placed[I]];
                    const FBox Live=A.Shape->Bounds.GetBox().ExpandBy(-.04);
                    if(A.Species==TEXT("EchoBell")&&!A.Offset.IsNearlyZero())++MS03Contacts;
                    for (int32 J=0;J<I;++J){
                        const auto& B=Contacts.Bodies[Contacts.Placed[J]];
                        if(Live.Intersect(B.Shape->Bounds.GetBox().ExpandBy(-.04))){
                            ++Intersections;
                            const FString Pair=A.Species.ToString()+TEXT("/")+B.Species.ToString();
                            if(!FirstOverlap.Contains(Pair)) {
                                FirstOverlap+=Pair+TEXT(" ");
                                const FString Info=FString::Printf(TEXT("%s raw %s / %s live %s / %s extents %s / %s anchored %d/%d\n"),*Pair,
                                    *A.Raw.ToCompactString(),*B.Raw.ToCompactString(),*Live.GetCenter().ToCompactString(),*B.Box.GetCenter().ToCompactString(),
                                    *Live.GetExtent().ToCompactString(),*B.Box.GetExtent().ToCompactString(),A.Support!=nullptr,B.Support!=nullptr);
                                FFileHelper::SaveStringToFile(Info,*(Out/TEXT("ContactDetail.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
                            }
                        }
                    }
                }
                WorstOverlap=FMath::Max(WorstOverlap,Intersections);
                Active=FMath::Max(Active,Contacts.Placed.Num());
            }
            ++Sample;
        }
        if(Sample<Seconds*30*3)return;
        ++Stage;Last=Now;return;
    }
    if(Stage==2)
    {
        D->Log->Night=3;D->Log->Phase=0;D->Log->Lamp=1;D->Log->Storm=false;
        FTideAnimalBody* Left=Contacts.Bodies.FindByPredicate([](const auto& B){return B.Species==TEXT("MS03");});
        FTideAnimalBody* Right=Contacts.Bodies.FindByPredicate([](const auto& B){return B.Species==TEXT("EchoBell");});
        if(!Left||!Right){Fail(TEXT("Missing encounter pair"));return;}
        const FVector Place(8200,9000,660);
        auto ResetPair=[&](){
            Contacts.BeginRoutes();
            Left->Active=false;Right->Active=false;
            Left->Offset=Right->Offset=FVector::ZeroVector;
        };
        ResetPair();
        Left->Mesh->SetWorldLocation(Place);Right->Mesh->SetWorldLocation(Place-FVector(220,0,0));
        Contacts.Resolve(0);
        Contacts.BeginRoutes();
        Right->Mesh->SetWorldLocation(Place+FVector(220,0,0));Contacts.Resolve(.08f);
        TunnelBlocked=Right->Shape->Bounds.Origin.X < Left->Shape->Bounds.Origin.X &&
            !Right->Shape->Bounds.GetBox().Intersect(Left->Shape->Bounds.GetBox());
        // The lower-priority animal is still. A faster animal can sweep into it even if
        // neither the first nor the last pair of boxes overlaps.
        ResetPair();
        Left->Mesh->SetWorldLocation(Place-FVector(250,0,0));Right->Mesh->SetWorldLocation(Place);
        Contacts.Resolve(0);
        Contacts.BeginRoutes();
        Left->Mesh->SetWorldLocation(Place+FVector(250,0,0));Right->Mesh->SetWorldLocation(Place);
        Contacts.Resolve(.08f);
        StationaryBlocked=Right->Shape->Bounds.Origin.X>Left->Shape->Bounds.Origin.X &&
            !Right->Shape->Bounds.GetBox().Intersect(Left->Shape->Bounds.GetBox());
        TArray<FOverlapResult> Hits;FCollisionObjectQueryParams Types;Types.AddObjectTypesToQuery(ECC_GameTraceChannel3);
        D->GetWorld()->OverlapMultiByObjectType(Hits,Left->Shape->Bounds.Origin,FQuat::Identity,Types,FCollisionShape::MakeSphere(.5f));
        Channel&=Hits.ContainsByPredicate([&](const FOverlapResult& H){return H.GetComponent()==Left->Shape;});
        ResetPair();D->SetActorLocation(FVector::ZeroVector);D->PositionObjects(0);
        ++Stage;Last=Now;return;
    }
    const FVector Flank=Sound.FarEye->Bounds.Origin;
    const FVector Dock(0,0,120);
    auto FreshView=[&](){
        Sound.EyeGlimpse={};D->Log->OuterEyeSpent=false;
        Sound.Awaiting=false;Sound.RollAge=-1;Sound.Clock=FMath::Max(Sound.Clock,12.f);
        Sound.MessageUntil=0;D->WristOpen=false;
        Sound.UpdateFarEye(*D,0.f);
    };
    auto Observe=[&](int32 Steps,float& Peak,float& Duration){
        for(int32 I=0;I<Steps;++I){
            Sound.UpdateFarEye(*D,.02f);
            Peak=FMath::Max(Peak,Sound.EyeVisibility);
            if(Sound.EyeVisibility>.01f) Duration+=.02f;
        }
    };
    if(Stage==3){
        const FVector Dir=(Flank-Dock).GetSafeNormal();
        Pose(Dock,Dock-Dir*100,82);FreshView();float Peak=0,Time=0;Observe(240,Peak,Time);
        AwayStayedHidden=Peak==0&&!D->Log->OuterEyeSpent;
        Pose(Dock,Dock+Dir.RotateAngleAxis(28,FVector::UpVector)*100,82);
        Observe(240,PeripheralPeak,PeripheralSeconds);
        PeripheralOnly=PeripheralPeak>.42f&&PeripheralSeconds>.35f&&PeripheralSeconds<1.f&&D->Log->OuterEyeSpent;
        Pose(Dock,Flank,82);Peak=0;Time=0;Observe(600,Peak,Time);
        NoRepeat=Peak==0&&Sound.EyeGlimpse.Phase==ETideEyePhase::Spent;
        const auto* stored=Cast<UTideLedger>(UGameplayStatics::LoadGameFromSlot(D->Slot,0));
        EyeSaved=stored&&stored->OuterEyeSpent;
        ++Stage;Last=Now;return;
    }
    if(Stage>=4&&Stage<=11)
    {
        Sound.MessageUntil=0;Sound.Awaiting=false;D->WristOpen=false;
        if(Stage==4||Stage==5)Pose(Dock,Flank,82);
        if(Stage==6||Stage==7)Pose(FVector(1020,-800,194),Flank,75);
        if(Stage==8)Pose(FVector(50,52,143),D->Animals[1]->Bounds.Origin,55);
        if(Stage==9){const auto* A=D->Wildlife.Find(EOceanAnimal::Jelly,2);Pose(A->Position+FVector(-122,-39,11),A->Position,55);}
        if(Stage==10)Pose(FVector(15,-22,111),FVector(125,81,143),73);
        if(Stage==11)Pose(FVector(1540,1260,665),Flank,51);
        if(Now-Last<.65)return;
        if(Stage==4||Stage==6) Hidden|=!Sound.FarEye->IsVisible()&&Sound.EyeVisibility<.002;
        if(Stage==5||Stage==7||Stage==11){
            FreshView(); float Peak=0,Duration=0;Observe(99,Peak,Duration);
            if(Stage==5||Stage==7){
                for(ECollisionChannel Trace:{ECC_Visibility,ECC_GameTraceChannel1}){
                    FHitResult Hit;FCollisionQueryParams Q(SCENE_QUERY_STAT(TideSightProof),true,D);Q.AddIgnoredActor(Sound.FarEye->GetOwner());
                    D->GetWorld()->LineTraceSingleByChannel(Hit,Cam->GetComponentLocation(),Flank,Trace,Q);
                    const FString Line=FString::Printf(TEXT("stage %d channel %d from %s towards %s hit %s %s\n"),Stage,int(Trace),*Cam->GetComponentLocation().ToString(),*(Flank-Cam->GetComponentLocation()).GetSafeNormal().ToString(),*GetNameSafe(Hit.GetActor()),*GetNameSafe(Hit.GetComponent()));
                    FFileHelper::SaveStringToFile(Line,*(Out/TEXT("EyeSightlines.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
                }
            }
            if(Stage==5){ObservedPeak=Peak;Visible=Sound.FarEye->IsVisible()&&Peak>.60f;}
            if(Stage==7)SolidOccluded=Peak<.01f&&!D->Log->OuterEyeSpent;
        }
        const TCHAR* Names[]={TEXT("DockVeiled"),TEXT("DockEye"),TEXT("BreachVeiled"),TEXT("BreachEye"),TEXT("EchoBell"),TEXT("MoonJellies"),TEXT("CourierAndBell"),TEXT("OuterReefEye")};
        Shot(Names[Stage-4]);++Stage;Last=Now;return;
    }
    if(Stage==12||Stage==13){
        const FVector lookout(1540,1260,665);
        const FVector aside=(Flank-lookout).GetSafeNormal().RotateAngleAxis(17.,FVector::UpVector);
        Pose(lookout,lookout+aside*100,64);
        if(Stage==12){
            FreshView();Sample=0;Last=Now;
            FFileHelper::SaveStringToFile(TEXT("frame seconds alpha\n"),*(Out/TEXT("GlimpseFrames.txt")));
            ++Stage;return;
        }
        if(Now-Last < .065)return;
        const FString Frame=FString::Printf(TEXT("Glimpse_%03d"),Sample++);
        const FString Line=FString::Printf(TEXT("%s %.6f %.5f\n"),*Frame,Now,Sound.EyeVisibility);
        FFileHelper::SaveStringToFile(Line,*(Out/TEXT("GlimpseFrames.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
        Shot(*Frame);Last=Now;
        if(Sample>=34)++Stage;
        return;
    }
    const bool OK=JellyMask==3 && Channel && Active>200 && WorstOverlap==0 && TunnelBlocked && StationaryBlocked &&
        Hidden && Visible && Responses>0 && PeripheralOnly && AwayStayedHidden && SolidOccluded && NoRepeat && EyeSaved;
    const FString Result=FString::Printf(TEXT("{\"passed\":%s,\"registered\":%d,\"max_visible\":%d,\"sampled_frames\":%d,\"hz\":[30,60,90],\"largest_simultaneous_proxy_overlap\":%d,\"first_overlap\":\"%s\",\"corrections\":%d,\"echo_deflections\":%d,\"chaos_animal_channel\":%d,\"fast_crossing_blocked\":%d,\"stationary_animal_protected\":%d,\"both_textured_jellies\":%d,\"eye_faded\":%d,\"eye_revealed\":%d,\"eye_scale\":1.18,\"peripheral_visible_seconds\":%.2f,\"peripheral_peak\":%.3f,\"observed_peak\":%.3f,\"turned_away_hidden\":%d,\"hull_occludes\":%d,\"no_repeat\":%d,\"saved_once\":%d}"),
        OK?TEXT("true"):TEXT("false"),Contacts.Bodies.Num(),Active,Frames,WorstOverlap,*FirstOverlap,Responses,MS03Contacts,Channel,TunnelBlocked,StationaryBlocked,JellyMask==3,Hidden,Visible,PeripheralSeconds,PeripheralPeak,ObservedPeak,AwayStayedHidden,SolidOccluded,NoRepeat,EyeSaved);
    FFileHelper::SaveStringToFile(Result,*(Out/TEXT("OuterSea.json")));
    FPlatformMisc::RequestExitWithStatus(false,OK?0:43);
}
