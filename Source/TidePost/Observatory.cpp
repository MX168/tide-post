#include "Observatory.h"
#include "TideSeaLevel.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialParameterCollection.h"
#include "TidePanel.h"
#include "TideFilm.h"
#include "PostHandbook.h"
#include "Misc/ConfigCacheIni.h"
#include "WreckInvestigation.h"
#include "TideEdition.h"
#include "Internationalization/StringTableRegistry.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSequence.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/WidgetComponent.h"
#include "Components/InputComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "UnrealClient.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundBase.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "InputActionValue.h"

namespace {
const TCHAR* PhaseNames[]={TEXT("观潮"),TEXT("聚光喂养"),TEXT("信夜印刷"),TEXT("等待盖章"),TEXT("今日信已寄出")};
const TCHAR* NightNames[]={TEXT("上岸"),TEXT("红笔"),TEXT("钟声"),TEXT("暴潮"),TEXT("信送达"),TEXT("长潮")};
const FVector Stations[]={{0,0,0},{0,-158,0},{0,158,0}};
}
ATideMode::ATideMode(){DefaultPawnClass=ATideObserver::StaticClass();}
ATideObserver::ATideObserver(){
    PrimaryActorTick.bCanEverTick=true;
    Handbook=CreateDefaultSubobject<UPostHandbook>(TEXT("Postal handbook"));
    Film=CreateDefaultSubobject<UTideFilm>(TEXT("Tide cinema"));
    Investigation=CreateDefaultSubobject<UWreckInvestigation>(TEXT("Wreck investigation"));
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Observatory"));
    Seat=CreateDefaultSubobject<USceneComponent>(TEXT("SeatedOrigin"));Seat->SetupAttachment(RootComponent);Seat->SetRelativeLocation({0,0,120});
    Eye=CreateDefaultSubobject<UCameraComponent>(TEXT("Gaze"));Eye->SetupAttachment(Seat);Eye->FieldOfView=90;Eye->bLockToHmd=true;
    Beam=CreateDefaultSubobject<USpotLightComponent>(TEXT("ObservationLamp"));Beam->SetupAttachment(Eye);Beam->SetRelativeLocation(FVector(8,8,-4));Beam->SetIntensityUnits(ELightUnits::Lumens);Beam->SetCastShadows(true);Beam->SetSourceRadius(2.5f);Beam->SetVolumetricScatteringIntensity(.55f);
    Beam->SetOuterConeAngle(14);Beam->SetInnerConeAngle(8);Beam->SetAttenuationRadius(450);
    Beam->SetLightColor(FLinearColor(1,.8,.48));
}
void ATideObserver::BeginPlay(){
    Super::BeginPlay();
    TestPath=FParse::Param(FCommandLine::Get(),TEXT("TideCheckA"))?TEXT("A"):FParse::Param(FCommandLine::Get(),TEXT("TideCheckB"))?TEXT("B"):TEXT("");
    bool preview=FParse::Param(FCommandLine::Get(),TEXT("TidePreview"));
    ClockRate=preview?24:1;
    Slot=TestMode()?TEXT("TidePost_Check")+TestPath:preview?TEXT("TidePost_Preview"):TEXT("TidePost_Ledger");
    UDataTable* Table=LoadObject<UDataTable>(nullptr,TEXT("/Game/TidePost/DT_Records.DT_Records"));
    auto asset=[](const TCHAR* n){return LoadObject<UDataTable>(nullptr,*FString::Printf(TEXT("/Game/TidePost/Data/DT_%s"),n));};
    DialogueData=asset(TEXT("Dialogue"));NightData=asset(TEXT("Nights"));WordData=asset(TEXT("Words"));
    if(const auto* table=asset(TEXT("Ink")))if(const auto* row=table->FindRow<FTideInk>("Saltwater",TEXT("Ink wear"),false)){
        InkClear=FMath::Max(0.f,row->ClearWaterLoss);InkStorm=FMath::Max(0.f,row->StormLoss);
        InkLeading=FMath::Max(0.f,row->LeadingPageFactor);InkShortGrip=FMath::Max(0.f,row->ShortGripLoss);InkHeldGrip=FMath::Max(0.f,row->HeldGripLoss);
    }
    Journey=FParse::Param(FCommandLine::Get(),TEXT("TideJourney"));
    auto* manager=LoadClass<USpatialWindowManager>(nullptr,TEXT("/Game/TidePost/UI/BP_SpatialWindowManager.BP_SpatialWindowManager_C"));
    Windows=NewObject<USpatialWindowManager>(this,manager?manager:USpatialWindowManager::StaticClass());Windows->RegisterComponent();
    if(Table){
        auto Names=Table->GetRowNames();Names.Sort(FNameLexicalLess());
        for(FName key:Names){if(const auto* row=Table->FindRow<FTideStory>(key,TEXT("Tide"))){Stories.Add(row->Record);Titles.Add(row->Title);const auto* word=WordData?WordData->FindRow<FTideWord>(key,TEXT("Words"),false):nullptr;Tokens.Add(word?word->Word.ToString():row->Word);}}
    }
    if(Stories.Num()!=16){UE_LOG(LogTemp,Error,TEXT("Tide Post needs all 16 story rows"));SetActorTickEnabled(false);return;}
    if(!TestMode())Log=Cast<UTideLedger>(UGameplayStatics::LoadGameFromSlot(Slot,0));
    if(!Log)Log=NewObject<UTideLedger>(this);
    UHeadMountedDisplayFunctionLibrary::SetTrackingOrigin(EHMDTrackingOrigin::Local);
    const bool fresh=Log->Health.Num()!=16;
    if(!Log->ReviewVersion){if(fresh)Log->Bubbles=120;Log->ReviewVersion=1;}
    const bool inspection=FParse::Param(FCommandLine::Get(),TEXT("TideKeeperCheck"))||TestMode()||FParse::Param(FCommandLine::Get(),TEXT("TidePostRouteCheck"))||FParse::Param(FCommandLine::Get(),TEXT("TideOuterSeaCheck"))||FParse::Param(FCommandLine::Get(),TEXT("TideWildlifeCheck"))||FParse::Param(FCommandLine::Get(),TEXT("TideFlowCheck"))||FParse::Param(FCommandLine::Get(),TEXT("TideGardenCheck"))||FParse::Param(FCommandLine::Get(),TEXT("TideLightCheck"))||FParse::Param(FCommandLine::Get(),TEXT("TideContactCheck"))||FParse::Param(FCommandLine::Get(),TEXT("TideGuideCheck"))||FParse::Param(FCommandLine::Get(),TEXT("TidePaperCheck"))||FParse::Param(FCommandLine::Get(),TEXT("TideLampCheck"))||FParse::Param(FCommandLine::Get(),TEXT("TideXRVerify"))||FParse::Param(FCommandLine::Get(),TEXT("TideReefReview"))||FParse::Param(FCommandLine::Get(),TEXT("TideOpticsReview"))||FParse::Param(FCommandLine::Get(),TEXT("TideWaterPortrait"))||FParse::Param(FCommandLine::Get(),TEXT("TideSeaDrift"))||FParse::Param(FCommandLine::Get(),TEXT("TideShelfDive"))||FParse::Param(FCommandLine::Get(),TEXT("TideWreckCheck"));
    const bool startOpening=fresh||(!Log->OpeningSeen&&Log->Night==1&&Log->Phase==0);
    if(startOpening&&!inspection)Log->TutorialPending=true;
    Training=Log->TutorialPending&&!inspection?60.f:0.f;
    PracticeBits=Training>0?Log->TutorialSteps:0;
    const bool migrateReceipt=Log->ReceiptVersion==0&&!fresh&&Log->Night==5&&Log->Phase==4&&Log->Active.IsEmpty()&&Log->Rates.Num()==5;
    if(Log->ReceiptVersion==0&&Log->EchoUsed&&Log->Lost.Contains(Log->EchoId))Log->EchoedRecords.AddUnique(Log->EchoId);
    Log->ReceiptVersion=1;
    if(migrateReceipt){
        Log->Rates[4]=Rate();const bool correctedEnding=Retention()>=70.f;
        if(correctedEnding!=Log->EndingA)Log->EndingSeen=false;
        Log->EndingA=correctedEnding;Log->Stamps=0;
        for(float r:Log->Rates)Log->Stamps|=1<<(r>=90?0:r>=70?1:r>=40?2:3);
    }
    if(Log->Night>5){Log->Night=5;Log->Phase=4;if(Log->Rates.Num()>5)Log->Rates.SetNum(5);}
    GConfig->GetFloat(TEXT("TidePost.Movement"),TEXT("CruiseCmPerSecond"),CruiseSpeed,GGameIni);GConfig->GetFloat(TEXT("TidePost.Movement"),TEXT("BoostCmPerSecond"),BoostSpeed,GGameIni);
    ReducedHints=!Log->RayHints;LoadNightSettings();MakeScene();MakePanels();MakeReview();Sounding.Build(*this);
    Sounding.Tick(*this,0.f);
    Investigation->OpenWorld(this);
    AnimalContacts.Build(*this);
    for (auto& contact : AnimalContacts.Bodies){
        if(contact.Mesh==Investigation->BellLimpet)contact.Support=Investigation->BellRock;
        for (const auto& resident : GardenResidents)
            if (resident.bCrawls && contact.Mesh==resident.Mesh) contact.Support=resident.Anchor;
        for (const auto& fish : GardenFish)
            if (contact.Mesh==fish.Mesh && FishLanes[fish.Lane].bPerches) contact.Support=FishLanes[fish.Lane].Support;
    }
    Handbook->Initialize(this);
    if(Log->Health.Num()!=16)StartNight();else RestoreScene();
    if(migrateReceipt){WriteCard();Save();}
    Tell(Training>0?TEXT("接住测试页，或往左前方调查七号邮袋。按 Q 查看方向。"):TEXT("低头打开邮差手册，第一页夹着上次留下的邮路。"),5);
    if(auto* PC=Cast<APlayerController>(GetController())){PC->SetInputMode(FInputModeGameOnly());PC->bShowMouseCursor=false;}
    int exportKind=0;
    if(FParse::Param(FCommandLine::Get(),TEXT("TideFilmRender"))){
        FParse::Value(FCommandLine::Get(),TEXT("TideFilmKind="),exportKind);Slot=TEXT("CinematicCapture");Training=0;
        if(exportKind){Log->Night=5;Log->Phase=4;Log->EndingA=exportKind==1;Log->Lost.AddUnique(10);PaintWorld();}
        Film->Start(exportKind,Eye->GetComponentTransform());
    }else if(startOpening&&(!inspection||TestMode()))Film->Start(0,Eye->GetComponentTransform());
    else if(Log->Night==5&&Log->Phase==4&&!Log->EndingSeen&&!inspection)Film->Start(Log->EndingA?1:2,Eye->GetComponentTransform());
    if(!inspection&&!startOpening&&Log->ListenDie==0&&Log->Night==1)Sounding.Invite(*this);
    UE_LOG(LogTemp,Display,TEXT("TIDE_PLAY_READY rows=%d night=%d phase=%d"),Stories.Num(),Log->Night,Log->Phase);
}
UStaticMeshComponent* ATideObserver::Model(FString Name,FVector P,bool Attached){
    auto* C=NewObject<UStaticMeshComponent>(this);
    C->SetupAttachment(RootComponent);C->SetMobility(EComponentMobility::Movable);C->SetCastShadow(false);
    static const TSet<FString> Generated={TEXT("ProofCrab"),TEXT("EchoBell"),TEXT("ClockSnail"),TEXT("PaperRay"),TEXT("Stamp")};
    const FString Folder=Name==TEXT("Record")?TEXT("/Game/TidePost/Records"):Generated.Contains(Name)?TEXT("/Game/TidePost/Tripo/")+Name:TEXT("/Game/TidePost/Meshes");
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("%s/SM_TP_%s.SM_TP_%s"),*Folder,*Name,*Name)));
    C->RegisterComponent();AddInstanceComponent(C);C->SetRelativeLocation(P);
    if(!C->GetStaticMesh())UE_LOG(LogTemp,Error,TEXT("Missing stage model %s"),*Name);
    return C;
}
void ATideObserver::MakeScene(){
    Postman=NewObject<USkeletalMeshComponent>(this,TEXT("MS03"));
    Postman->SetupAttachment(RootComponent);Postman->SetAbsolute(true,true,false);
    Postman->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Postman->SetCastShadow(true);
    Postman->SetRenderCustomDepth(true);Postman->SetCustomDepthStencilValue(27);
    Postman->SetSkeletalMesh(LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/TidePost/Fish/SK_MS03.SK_MS03")));
    Postman->RegisterComponent();
    AddInstanceComponent(Postman);
    auto* swim=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/TidePost/Fish/AN_MS03_Swim.AN_MS03_Swim"));
    if(swim) Postman->PlayAnimation(swim,true);
    UE_LOG(LogTemp,Display,TEXT("TIDE_COURIER mesh=%d bones=%d loop=%.2f"),Postman->GetSkeletalMeshAsset()!=nullptr,Postman->GetNumBones(),swim?swim->GetPlayLength():0);
    Letter=Model("Letter",{57,0,116});Lever=Model("LampLever",{31,27,98});Seal=Model("Stamp",{40,7,84});Shell=Model("SaltShell",{53,0,85});
    PrintedPage=Letter->GetStaticMesh();
    BlankPage=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/TidePost/Meshes/SM_TP_BlankLetter.SM_TP_BlankLetter"));
    Ribbon=Model("SunriseRibbon",{2000,810,585});Ribbon->SetAbsolute(true,true,true);
    LampGlass=Model("LampGlass",{34,26,104});GlassDye=LampGlass->CreateDynamicMaterialInstance(0);
    auto* sight=Model("InkGear",{0,0,0});sight->AttachToComponent(Eye,FAttachmentTransformRules::KeepRelativeTransform);sight->SetRelativeLocation(FVector(55,0,0));sight->SetRelativeScale3D(FVector(.021));sight->SetVisibility(false);
    for(int i=0;i<16;i++){
        auto* mark=Model("GreyImprint",{});mark->SetAbsolute(true,true,true);
        float y=(i%4-1.5f)*8.f;
        mark->SetWorldLocation(FVector(235,320,-12)+FRotator(0,-32,0).RotateVector(FVector(-31,y,49+8*(i/4))*.95));
        mark->SetWorldRotation(FRotator(0,-32,0));Imprints.Add(mark);
    }
    for(int i=0;i<16;i++){
        auto* page=Model("Record",{});
        auto* dye=page->CreateDynamicMaterialInstance(0);
        const FString path=FString::Printf(TEXT("/Game/TidePost/Records/T_Record_%02d.T_Record_%02d"),i+1,i+1);
        if(dye)dye->SetTextureParameterValue(TEXT("Print"),LoadObject<UTexture2D>(nullptr,*path));
        Pages.Add(page);PageDyes.Add(dye);
    }
    for(int i=0;i<11;i++)Motes.Add(Model("InkGear",{}));
    for(int i=0;i<12;i++)Dust.Add(Model("InkGear",{}));
    for(const TCHAR* n:{TEXT("ProofCrab"),TEXT("EchoBell"),TEXT("ClockSnail"),TEXT("PaperRay")})Animals.Add(Creature(n));
    for(int i=0;i<24;++i){
        auto* fish=Creature(i<7?TEXT("Shoal01"):TEXT("Shoal02"));
        fish->SetRelativeScale3D(FVector(.48f+.05f*(i%4)));
        fish->SetPosition(.11f*i,false);Shoal.Add(fish);
    }
    PopulateReef();BuildBenthicLife();BuildGarden();Wildlife.Build(*this);BuildSeabed();MakeDrift();MakeFlow();
    for(TActorIterator<AStaticMeshActor> it(GetWorld());it;++it){if(it->ActorHasTag("TideSet")){
        auto* dye=it->GetStaticMeshComponent()->CreateDynamicMaterialInstance(0);WorldDyes.Add(dye);
        if(it->ActorHasTag("NozzleTower"))TowerDye=dye;
    }}
    for(const TCHAR* n:{TEXT("Dial"),TEXT("Tide"),TEXT("Paper"),TEXT("Bell"),TEXT("Print"),TEXT("Horn"),TEXT("Night1"),TEXT("Night2"),TEXT("Night3"),TEXT("Night4"),TEXT("Night5"),TEXT("Gurgle1"),TEXT("Gurgle2"),TEXT("Gurgle3"),TEXT("Receive"),TEXT("Hydrophone"),TEXT("AbyssBreath"),TEXT("PercentDice"),TEXT("Warning"),TEXT("Farewell"),TEXT("Panel")}){
        Sounds.Add(n,LoadObject<USoundBase>(nullptr,*FString::Printf(TEXT("/Game/TidePost/Audio/S_TP_%s.S_TP_%s"),n,n)));
    }
}
void ATideObserver::Sound(const TCHAR* Name){
    const bool horn=FCString::Strcmp(Name,TEXT("Horn"))==0;
    SoundAt(Name,horn?FVector(2000,810,520):Local(90,0,130),horn);
}
void ATideObserver::EndPlay(const EEndPlayReason::Type Reason){if(Handbook)Handbook->Shutdown();if(Film)Film->Finish();if(Investigation)Investigation->Shutdown();if(Log&&Log->Health.Num()==16)Save();Super::EndPlay(Reason);}
void ATideObserver::Save(){if(!Log)return;if(Training>0)Log->TutorialSteps=PracticeBits;Log->SwimPosition=GetActorLocation();Log->HasSwimPosition=true;if(!UGameplayStatics::SaveGameToSlot(Log,Slot,0))UE_LOG(LogTemp,Warning,TEXT("TIDE_SAVE_FAILED %s"),*Slot);}
int32 ATideObserver::Level() const {return 1+(Log->XP>=60)+(Log->XP>=140)+(Log->XP>=240)+(Log->XP>=360);}
void ATideObserver::Tell(FString Line,float Seconds){Message=MoveTemp(Line);ToastUntil=Elapsed+Seconds;PanelTime=0;}
FVector ATideObserver::Local(float X,float Y,float Z)const{return (Log && Log->Comfort==2 ? Stations[FMath::Clamp(Log->Station,0,2)] : FVector::ZeroVector)+FVector(X,Y,Z);}
void ATideObserver::StartNight(){
    LoadNightSettings();Log->Phase=0;Log->Age=0;Log->Lamp=1;Log->Words=0;Log->Soft=0;Log->FadedNight=0;Log->EchoId=-1;Log->EchoUsed=false;Log->Poem=false;
    Log->HasSwimPosition=false; Log->Bubbles=120;CrabLead=0;RayShown=TriedCurrent=SnailRead=false; Log->Storm=Log->Night==4;Log->Active.Reset();
    if(Log->Night==1){Log->Health.Init(100,16);}
    const int Begin[]={0,3,7,11},Count[]={3,4,4,5};
    const auto* night=NightData?NightData->FindRow<FTideNight>(*FString::FromInt(Log->Night),TEXT("Night"),false):nullptr;
    if(night)Log->Storm=night->Storm;
    if(Log->Night<=4){int first=night?night->FirstRecord:Begin[Log->Night-1];int count=night?night->RecordCount:Count[Log->Night-1];for(int i=first;i<first+count&&i<Stories.Num();++i)if(i>=0)Log->Active.Add(i);}
    else if(Log->Night==5){for(int i=0;i<16;i++)if(Log->Health[i]>0&&!Log->Frozen.Contains(i))Log->Active.Add(i);}
    else{
        FRandomStream rng(++Log->Seed);Log->Storm=rng.FRand()<.28f;
        const int N=rng.RandRange(3,6);while(Log->Active.Num()<N)Log->Active.AddUnique(rng.RandRange(0,15));
        Log->Heard.Reset();Log->Full.Reset();Log->Frozen.Reset();
        for(int id:Log->Active)Log->Health[id]=100;
    }
    RestoreShallows();RestoreScene();Save();Tell(FString::Printf(TEXT("第 %d 夜  ·  %s"),Log->Night,night?*night->Title.ToString():NightNames[FMath::Min(5,Log->Night-1)]),4);
}
void ATideObserver::RestoreScene(){
    SetActorLocation(Log->HasSwimPosition && Log->Comfort!=2 ? Log->SwimPosition : Stations[FMath::Clamp(Log->Station,0,2)]);
    SwimVelocity=FVector::ZeroVector;
    Focus=Held=HeldPanel=-1;Look=Feed=FeedGrace=EchoLook=0;PrinterConfirmUntil=-1;Gripping=TriggerDown=false;TextPage=0;WarningTime=0;
    UpdateLamp(0,true);PaintWorld();PositionObjects(0);RefreshPanels();
}
void ATideObserver::PaintWorld(){
    FLinearColor wash=Log->Storm?FLinearColor(.54,.71,.92):FLinearColor(.85,1.04,1.1);
    if(Log->Phase>0)wash=FLinearColor(1.55,1.07,.66);
    if(Log->Phase==4&&Log->Night==5)wash=Log->EndingA?FLinearColor(2.65,1.4,.6):FLinearColor(.7,.75,.72);
    const bool night=Log->Phase>0;
    const bool sent=Log->Night==5 && Log->Phase==4;
    FLinearColor sun=night?FLinearColor(1,.73,.48):FLinearColor(.45,.70,1);
    FLinearColor water=night?FLinearColor(.038,.075,.094):FLinearColor(.018,.098,.138);
    if(Log->Storm && !night){sun=FLinearColor(.44,.61,.78);water=FLinearColor(.014,.055,.087);}
    if(sent){sun=Log->EndingA?FLinearColor(1,.62,.33):FLinearColor(.57,.65,.66);water=Log->EndingA?FLinearColor(.153,.173,.12):FLinearColor(.07,.095,.104);}
    if(Daylight){
        FLinearColor tint=night?FLinearColor(.26,.41,.54):FLinearColor(.42,.85,1.);
        if(Log->Storm&&!night)tint=FLinearColor(.21,.44,.64);
        if(sent)tint=Log->EndingA?FLinearColor(.86,.80,.57):FLinearColor(.25,.39,.50);
        UKismetMaterialLibrary::SetVectorParameterValue(this,Daylight,TEXT("Downwelling"),tint);
    }
    for(TActorIterator<ADirectionalLight> it(GetWorld());it;++it) it->GetLightComponent()->SetLightColor(sun);
    for(TActorIterator<AExponentialHeightFog> it(GetWorld());it;++it){
        it->GetComponent()->SetFogInscatteringColor(water);
        it->GetComponent()->SetFogDensity(Log->Storm && !night?.24f:.48f);
        it->GetComponent()->SetFogMaxOpacity(1.f);
        it->GetComponent()->SetStartDistance(0.f);
    }
    bool dawn=Log->Night>=5&&Log->EndingA&&(Log->Phase==4||Log->Night>5);
    if(Ribbon){Ribbon->SetVisibility(dawn);Ribbon->SetWorldScale3D(FVector(7));}
    if(Letter)Letter->SetStaticMesh(Log->Night==5&&Log->Phase==4&&!Log->EndingA?BlankPage:PrintedPage);
    for(int i=0;i<Imprints.Num();i++)Imprints[i]->SetVisibility(Log->Lost.Contains(i));
    if(Frames.Num()>3){Frames[3]->SetVisibility(Level()>=5,true);}
    for(auto d:WorldDyes)if(d)d->SetVectorParameterValue("Wash",wash);
    if(TowerDye&&!Log->Rates.IsEmpty()){
        const float retained=Log->Rates.Last()*.01f;
        TowerDye->SetVectorParameterValue("Wash",FMath::Lerp(FLinearColor(.52f,.59f,.62f),wash*1.5f,retained));
    }
}
void ATideObserver::SetPhase(int P){Log->Phase=P;Log->Age=0;Focus=-1;Look=Feed=FeedGrace=0;PrinterConfirmUntil=-1;PaintWorld();Save();}
bool ATideObserver::Aimed(const FVector& P,float Degrees)const{
    return FVector::DotProduct(Eye->GetForwardVector(),(P-Eye->GetComponentLocation()).GetSafeNormal())>FMath::Cos(FMath::DegreesToRadians(Degrees));
}
bool ATideObserver::WillLand(int I)const{if(I==16)return true;return FMath::Sin(Elapsed*.65f+I*1.9f)<.25f;}
void ATideObserver::PositionObjects(float Dt){
    const float t=Elapsed,drift=Log->Storm?1.5f:1.f;
    for(int i=0;i<Pages.Num();i++){
        int k=Log->Active.IndexOfByKey(i);
        auto* p=Pages[i].Get();bool active=k!=-1&&Log->Health[i]>0&&!Log->Frozen.Contains(i)&&Log->Phase==0;
        if(Training>0)active=false;
        const int secret=Log->Night==2?6:Log->Night==3?9:Log->Night==4?14:-1;
        if(i==secret && Log->CrabNight!=Log->Night && Log->Age<180)active=false;
        p->SetVisibility(active);if(!active)continue;
        int n=FMath::Min(Log->Active.Num(),5);int row=k/5;
        float y=(k%5-(n-1)*.5f)*35.f+4*FMath::Sin(t*.7f*drift+i);
        float x=72.f+row*43.f+7*FMath::Sin(t*.65f+i*1.9f);
        if(Log->Night>=2&&k==0&&Log->Lamp>=2)x-=13;
        if(Log->Comfort!=2){
            const FVector2D lanes[]={{30,-25},{167,86},{270,-138},{219,-91},{155,122}};
            const FVector2D lane=lanes[k%5];x+=lane.X;y+=lane.Y;
        }
        const float excursion=Log->Comfort==2?0.f:32.f*(1-FMath::Cos(t*.21f+i))*(k==0?1.f:.45f);
        FVector loc=Local(x+excursion,y+.30f*excursion,121.f+(Log->Comfort==2?0.f:(k%3)*17.f)+row*18+6*FMath::Sin(t*.62f*drift+k));
        if(Log->Night>=2 && k==0 && Log->Comfort!=2){
            const FVector eye=Eye->GetComponentLocation();
            const FVector lampAim=eye+Eye->GetForwardVector()*84.f;
            if(Log->Lamp<=2 && FVector::DistSquared(lampAim,loc)<140.f*140.f)
                loc+=.38f*(lampAim-loc);
            else if(Log->Lamp>=3 && Aimed(loc,16))
                loc+=(loc-eye).GetSafeNormal()*33.f;
        }
        p->SetWorldLocation(Dt>0&&Log->Night>=2&&k==0&&Log->Comfort!=2?FMath::VInterpTo(p->GetComponentLocation(),loc,Dt,1.65f):loc);p->SetWorldRotation(FRotator(FMath::Sin(t+i)*5,0,FMath::Sin(t*.55+i)*9));
        const float h=Log->Health[i]/100;
        if(PageDyes[i]){
            PageDyes[i]->SetScalarParameterValue("Integrity",h);
            PageDyes[i]->SetScalarParameterValue("PaperLight",BeamAt(Pages[i]->GetComponentLocation()));
            float light=Aimed(loc,8+Log->Lamp*2)?1.f+Log->Lamp*.16f:.66f;
            PageDyes[i]->SetVectorParameterValue("Wash",FLinearColor(light*(.38f+.62f*h),light*(.6f+.4f*h),light));
        }
        p->SetWorldScale3D(FVector(.7f+.3f*h));
    }
    float approach=Log->Phase==2?FMath::Clamp(Log->Age/35.f,0.f,1.f):Log->Phase>=3?1.f:0.f;
    const FVector courierHome=FVector(240-120*approach+7*FMath::Sin(t*.33f),69-43*approach+12*FMath::Sin(t*.24f),137+4*FMath::Sin(t*.8f));
    CourierSide=Dt>0?FMath::FInterpTo(CourierSide,Training>0?1.f:0.f,Dt,1.2f):float(Training>0);
    FVector courierGoal=GetActorLocation()+courierHome+FVector(56,116,15)*CourierSide;
    if(GetActorLocation().Y>450){
        const FVector eye=Eye->GetComponentLocation();
        if(GetActorLocation().X>620&&GetActorLocation().Y>840){
            courierGoal=eye+FVector(-102,-158,-34.+5.*FMath::Sin(t*.61));
            courierGoal.Z=FMath::Min(courierGoal.Z,TideSea::Height(courierGoal.X,courierGoal.Y,GetWorld()->GetTimeSeconds())-88.);
        }
        FHitResult bank;
        FCollisionQueryParams query(SCENE_QUERY_STAT(TideCourierRoute),true,this);
        if(GetWorld()->SweepSingleByChannel(bank,eye,courierGoal,FQuat::Identity,ECC_GameTraceChannel1,FCollisionShape::MakeSphere(18.f),query))
            courierGoal=bank.Location+bank.Normal*4.f;
    }
    Postman->SetWorldLocation(Dt>0?FMath::VInterpTo(Postman->GetComponentLocation(),courierGoal,Dt,1.4f):courierGoal);
    Postman->SetWorldRotation(FRotator(0,-95+12*FMath::Sin(t*.3f),(Log->Poem?9.f:4.f)*FMath::Sin(t*.7f)));
    Letter->SetVisibility(Log->Phase>=2);
    const float sheet=FMath::Clamp(Log->Age/PrintLength,0.f,1.f);
    Letter->SetWorldScale3D(Log->Phase==2?FVector(.82f,.14f+.52f*sheet,.64f+.30f*sheet):FVector(1.f));
    const float fly=Log->Phase==4?FMath::Clamp(Log->Age/3.f,0.f,1.f):0;
    const float wander=Log->Comfort!=2 && Log->Phase==3?FMath::Min(Log->Age,1.f):0.f;
    const FVector waiting=Local(57+42*wander*(1-FMath::Cos(t*.29f)),wander*26*FMath::Sin(t*.31f),113+wander*9*FMath::Sin(t*.38f));
    Letter->SetWorldLocation(FMath::Lerp(waiting,FVector(2000,810,540),fly));
    for(int i=0;i<Motes.Num();i++){
        Motes[i]->SetVisibility(Log->Phase==1||Log->Phase==0);
        const bool latched=Log->Phase==1&&i%3<FMath::FloorToInt(Feed);
        float spread=latched?.19f:1-Feed/5.f;Motes[i]->SetWorldLocation(Local(95+spread*9*FMath::Cos(i+t),spread*16*FMath::Sin(i*2+t*.5f),126+spread*9*FMath::Cos(i*1.8+t*.4f)));
        if(Log->Phase==0){
            const float a=i*2.39996f+t*.24f;
            Motes[i]->SetWorldLocation(PlanktonCenter()+FVector(23*FMath::Cos(a),29*FMath::Sin(a),4*(i-5)+3*FMath::Sin(t+i)));
        }
        Motes[i]->SetWorldScale3D(FVector(Log->Phase==1?(latched?.77f:.48f):.22f));
    }
    DustAge+=Dt;
    for(int i=0;i<Dust.Num();i++){
        Dust[i]->SetVisibility(DustAge<1.6f);if(DustAge>=1.6f)continue;
        Dust[i]->SetWorldLocation(DustOrigin+FVector(FMath::Cos(float(i))*10,FMath::Sin(i*2.f)*16,4+i)*DustAge);
        Dust[i]->SetWorldScale3D(FVector(.28f*(1-DustAge/1.6f)));
    }
    for(int i=0;i<Animals.Num();i++)Animals[i]->SetVisibility(i==2||(i==0&&Log->Night>=2&&Log->Lamp<=2)||(i==1&&Log->Night>=3)||(i==3&&Log->Storm&&WarningTime>=3));
    Animals[0]->SetWorldLocation(Local(75+3*FMath::Cos(t*.4f),-40+24*FMath::Sin(t*.4f),68));
    Animals[0]->SetWorldRotation(FRotator(0,15*FMath::Cos(t*.4f),0));
    Animals[1]->SetWorldLocation(Local(112+7*FMath::Sin(t*.22f),101+8*FMath::Cos(t*.26f),129+8*FMath::Sin(t*.55f)));
    Animals[1]->SetWorldRotation(FRotator(4*FMath::Sin(t*.29f),8*FMath::Cos(t*.22f),0));
    if(Frames.Num()>1){const FVector ledge=OpenPanels.Contains(1)?Frames[1]->GetComponentLocation():FVector(88,48,96);Animals[2]->SetWorldLocation(ledge+FVector(-2,-17+34*FMath::Clamp(Log->Age/210.f,0.f,1.f),12));}
    Animals[3]->SetWorldLocation(Local(60+12*FMath::Sin(t),28*FMath::Cos(t),140+5*FMath::Sin(t*2)));
    Animals[3]->SetWorldRotation(FRotator(0,-FMath::RadiansToDegrees(t),9*FMath::Cos(t)));
    School(Dt);ReefVisitors(Dt);BenthicLife(Elapsed);UpdateGarden(Dt);Wildlife.Tick(Eye->GetComponentLocation(),Dt);Investigation->MoveFauna(Dt);AnimalContacts.Resolve(Dt);Drift(Elapsed);UpdateFlow(Dt);
    if(GlassDye)GlassDye->SetVectorParameterValue("Wash",FLinearColor(1+Log->Lamp*.2f,1+Log->Lamp*.12f,.8f));
    Lever->SetRelativeRotation(FRotator(0,0,(Log->Lamp-3)*12));
    Seal->SetRelativeLocation(FVector(40,7,Log->Phase==4&&Log->Age<1?78:84));
}
void ATideObserver::StormLoss(int id){
    if(Log->Health[id]>0)return;
    Log->Health[id]=0;Log->Lost.AddUnique(id);if(Imprints.IsValidIndex(id))Imprints[id]->SetVisibility(true);Log->EchoId=id;Log->EchoUsed=false;Log->FadedNight++;Log->Words++;
    DustAge=0;DustOrigin=Pages[id]->GetComponentLocation();SoundAt(TEXT("Farewell"),DustOrigin);if(id==10){SoundAt(TEXT("Bell"),DustOrigin,false,.48f);EchoBellAt=Elapsed+.78f;Tell(TEXT("钟声旧页化成了灰印。听，第二声从观测台右侧的水母那里回来。"),8);}
    else Tell(TEXT("纸上的字化成了墨水浮游。神龛留下一枚灰印。"));
    Save();
}
void ATideObserver::ReadStory(int id){
    if(Log->Night==5&&Log->FifthRevisited<0&&HomecomingPage()==id)Log->FifthRevisited=id;
    Log->Heard.AddUnique(id);
    if(!Log->OnceHeard.Contains(id)){Log->OnceHeard.Add(id);Log->XP+=10;}
    if(Log->Full.Contains(id)&&!Log->OnceFull.Contains(id)){Log->OnceFull.Add(id);Log->XP+=15;}
    if(Log->Night>=2&&Log->Lamp<=2&&!Log->WordIds.Contains(id)){Log->WordIds.Add(id);Log->Words++;}
    FString line=Log->Full.Contains(id)?Stories[id]:HalfLine(id);
    PrintMemory(id,line);Save();
}
void ATideObserver::Study(float Dt){
    int next=-1;double best=.0;
    for(int id:Log->Active){
        if(!Pages[id]->IsVisible()||Log->Frozen.Contains(id))continue;
        const FVector P=Pages[id]->GetComponentLocation();
        if(FVector::DistSquared(P,Eye->GetComponentLocation())<450.f*450.f&&!SafeReadingLight()&&InkInLight(P)){
            float decay=Log->Storm?InkStorm:InkClear;
            if(Log->Night>=2&&id==Log->Active[0])decay*=InkLeading;
            Log->Health[id]=FMath::Max(0.f,Log->Health[id]-Dt*decay);
            if(DustAge>1.3f){DustOrigin=P+FVector(0,9,4);DustAge=.22f;}
            if(Log->Health[id]==0){StormLoss(id);continue;}
        }
        double aim=FVector::DotProduct(Eye->GetForwardVector(),(P-Eye->GetComponentLocation()).GetSafeNormal());
        if(FVector::DistSquared(P,Eye->GetComponentLocation())<300.f*300.f&&aim>best&&aim>.9925&&SafeReadingLight()&&InkInLight(P)){best=aim;next=id;}
    }
    if(next!=Focus){Focus=next;Look=0;}
    if(Focus>=0){float prev=Look;Look+=Dt;if(prev<2&&Look>=2)ReadStory(Focus);}
    if(Focus<0)Look=0;
    if(Log->Night==3&&Log->Age>=80&&Log->Active.Num()&&Log->Health[10]>0){
        int id=10;if(Log->Health[id]>0){Log->Frozen.Remove(id);Log->Health[id]=0;StormLoss(id);}
    }
    if(Log->Age>=ObserveLength){MarkShallows();SetPhase(1);Tell(Cue("Feed"),9);}
}
float ATideObserver::Rate()const{
    float ink=0;
    if(!Log->Active.IsEmpty()){
        for(int id:Log->Active)if(Log->Health.IsValidIndex(id))ink+=Log->Health[id];
        return ink/Log->Active.Num();
    }
    for(int id=0;id<Log->Health.Num();++id)if(Log->Frozen.Contains(id)&&!Log->Lost.Contains(id))ink+=Log->Health[id];
    return Log->Health.IsEmpty()?0.f:ink/Log->Health.Num();
}
void ATideObserver::FinishNight(){
    if(Log->Phase!=3)return;
    Log->Rates.Add(Rate());Log->Stamps|=1<<(Rate()>=90?0:Rate()>=70?1:Rate()>=40?2:3);Log->XP+=25;
    if(Log->FadedNight==0&&Rate()>0){Log->XP+=40;Log->Best=FMath::Max(Log->Best,++Log->Streak);}else Log->Streak=0;
    if(Log->Night==5)Log->EndingA=Retention()>=70.f;
    SetPhase(4);Sound(*FString::Printf(TEXT("Night%d"),FMath::Min(5,Log->Night)));
    if(Log->Night==5){Film->Start(Log->EndingA?1:2,Eye->GetComponentTransform());}
    bool written=WriteCard();UE_LOG(LogTemp,Display,TEXT("TIDE_STAMP night=%d rate=%.2f png=%d"),Log->Night,Rate(),written);
    Tell(Log->Night==5?(Log->EndingA?TEXT("五夜值守结束。旧信留存回执已归档。"):TEXT("有些故事，没能等到打印机。")):TEXT("观测章已落下。顺着信的方向，看一眼灯塔。"),10);
}
void ATideObserver::Tick(float Dt){
    Super::Tick(Dt);if(!Log)return;
    if(Film->Active()){
        Handbook->Update(Dt);
        const int cut=FMath::Clamp(int(Film->Playhead/5),0,2);
        if((Journey||TestMode())&&Film->Playhead>=cut*5+2&&Film->Playhead-Dt<cut*5+2){
            FString dir=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Journey"));IFileManager::Get().MakeDirectory(*dir,true);
            FScreenshotRequest::RequestScreenshot(dir/FString::Printf(TEXT("CG_%d_%d.png"),Film->Kind,cut),true,false);
        }
        const int kind=Film->Kind;
        if(Film->Advance(Dt)&&!Film->Active()){if(kind==0){Log->OpeningSeen=true;if(Training>0)Tell(Cue("Rules"),9);Sounding.Invite(*this);}else Log->EndingSeen=true;Save();}
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("TideResumeCheck"))&&Elapsed>2){
        const bool resumed=Log->Night==5&&Log->Phase==4&&Log->Rates.Num()==5&&Log->EndingSeen&&Film->FinishedMask==0;
        FFileHelper::SaveStringToFile(resumed?TEXT("PASS"):TEXT("FAIL"),*(FPaths::ProjectSavedDir()/TEXT("ResumeCheck.txt")));FPlatformMisc::RequestExitWithStatus(false,resumed?0:10);return;
    }
    AnimalContacts.BeginRoutes();
    Sounding.Tick(*this,Dt);
    if(Journey)JourneyTick(Dt);
    UpdateLamp(Dt);
    Elapsed+=Dt;if(Training<=0)Log->Age+=Dt*ClockRate;SaveTime+=Dt;if(Level()<3)Log->Soft=FMath::Max(0.f,Log->Soft-Dt);
    WarningTime=Log->Lamp>3?WarningTime+Dt:0;
    if(FMath::FloorToInt(Elapsed/10)!=FMath::FloorToInt((Elapsed-Dt)/10))Sound(TEXT("Tide"));
    TrackingComfort(Dt);ScanHand(Dt);if(!TrackingPaused&&!HeadObstructed)Swim(Dt);PositionObjects(Dt);
    if(VoiceWristHeld&&!VoiceWristFired && (VoicePressAge+=Dt)>.65f){VoiceWristFired=true;ListenForCase();}
    Investigation->Update(Dt);
    if(Log->Bubbles<2&&!LowAirNoted){LowAirNoted=true;Tell(Cue("Air"),6);}
    if(Log->Bubbles>15)LowAirNoted=false;
    ReviewTick(Dt);Handbook->Update(Dt);
    if(Training>0)return;
    UpdateEcho(Dt);
    if(Log->Phase==0)Study(Dt);
    else if(Log->Phase==1){
        bool target=FVector::Dist(Eye->GetComponentLocation(),Local(95,0,126))<310 && Aimed(Local(95,0,126),13);
        UpdateFeed(Dt,target&&(TriggerDown||FeedingPalm));
    }else if(Log->Phase==2&&Log->Age>=PrintLength){SetPhase(3);Tell(Cue("Stamp"),9);}
    if(HeldPanel>=0 && OpenPanels.Contains(HeldPanel)){
        FVector target=HandValid?HandPos:ControllerTracked?ControllerPos:Eye->GetComponentLocation()+Eye->GetForwardVector()*78;
        auto* frame=Frames[HeldPanel].Get();frame->SetWorldLocation(target);
    }
    PanelTime-=Dt;if(PanelTime<=0){RefreshPanels();PanelTime=.16f;}
    if(SaveTime>=5){Save();SaveTime=0;}
    if(TestMode()&&Elapsed>2&&!WasTested){
        WasTested=true;
        FString dir=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Checks"));IFileManager::Get().MakeDirectory(*dir,true);
        FScreenshotRequest::RequestScreenshot(dir/(TEXT("Harbour_")+TestPath+TEXT(".png")),false,false);
    }
    if(TestMode()&&Elapsed>5&&!TestDone)RunCheck();
}






