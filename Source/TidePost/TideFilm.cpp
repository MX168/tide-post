#include "TideFilm.h"
#include "Observatory.h"
#include "Camera/CameraComponent.h"
#include "CineCameraActor.h"
#include "CineCameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Misc/FileHelper.h"
#include "Materials/MaterialInterface.h"
#include "LevelSequence.h"
#include "LevelSequencePlayer.h"
#include "LevelSequenceActor.h"
#include "EngineUtils.h"
#include "Engine/LevelStreaming.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Misc/CommandLine.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"
#include "Components/WidgetComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "WreckInvestigation.h"
#include "Widgets/SLeafWidget.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

namespace {
constexpr float ShotLength=5.f;
const TCHAR* const Sequences[]={TEXT("Opening"),TEXT("Delivered"),TEXT("Unsent")};
const TCHAR* const Lines[3][3]={{TEXT("南栖号失联后，仍有人夜夜守着灯。"),TEXT("分拣舱里，七号邮袋的签收栏还是空的。"),TEXT("潮汐邮局，第 107 位观测者")},{TEXT("塔灯亮了。"),TEXT("邮袋里，旧墨还有温度。"),TEXT("第五班值夜，交灯。")},{TEXT("潮水掩住了最后一道光。"),TEXT("打印头吐出一页空白。"),TEXT("有些故事，没能等到。")}};
}
class STideFilm final : public SLeafWidget {
public:
    SLATE_BEGIN_ARGS(STideFilm){} SLATE_END_ARGS()
    void Construct(const FArguments&,UTideFilm* In){Film=In;SetCanTick(false);}
    FVector2D ComputeDesiredSize(float)const override{return {1280,720};}
    int32 OnPaint(const FPaintArgs&,const FGeometry& g,const FSlateRect&,FSlateWindowElementList& out,int32 layer,const FWidgetStyle&,bool)const override{
        if(!Film.IsValid()||Film->Kind<0)return layer;
        const FVector2D sz=g.GetLocalSize(); const int k=Film->Kind,cut=FMath::Clamp(int(Film->Playhead/ShotLength),0,2);
        const float t=FMath::Clamp(Film->Playhead/ShotLength-cut,0.f,1.f),fade=FMath::Min(FMath::Clamp(t*8.f,0.f,1.f),FMath::Clamp((1.f-t)*9.f,0.f,1.f));
        const double width=FMath::Min(sz.X,sz.Y*2.39),height=width/2.39, x=(sz.X-width)/2,y=(sz.Y-height)/2;
        const FSlateBrush* white=FCoreStyle::Get().GetBrush("WhiteBrush");
        auto box=[&](double a,double b,double w,double h,const FSlateBrush* brush,FLinearColor c,int z){FSlateDrawElement::MakeBox(out,z,g.ToPaintGeometry(FVector2f(w,h),FSlateLayoutTransform(FVector2f(a,b))),brush,ESlateDrawEffect::None,c);};
        if(Film->InHeadset)box(0,0,sz.X,sz.Y,white,FLinearColor::Black,layer);
        else{box(0,0,sz.X,y,white,FLinearColor::Black,layer);box(0,y+height,sz.X,y,white,FLinearColor::Black,layer);box(x,y,width,height,white,FLinearColor(0,0,0,1-fade),layer);}
        if(Film->InHeadset&&Film->FilmSheet){
            
            box(x,y,width,height,&Film->FilmBrush,FLinearColor::White,layer+1);
        }
        const float alpha=fade*FMath::Clamp(t*6.f-.55f,0.f,1.f);
        const double scale=width/1280.;
        auto label=[&](FString value,double lx,double ly,int pts,FLinearColor c){
            auto font=FSlateFontInfo(FPaths::EngineContentDir()/TEXT("Slate/Fonts/DroidSansFallback.ttf"),FMath::Max(9,FMath::RoundToInt(pts*scale)));
            FSlateDrawElement::MakeText(out,layer+2,g.ToPaintGeometry(FVector2f(width,80*scale),FSlateLayoutTransform(FVector2f(lx,ly))),value,font,ESlateDrawEffect::None,c);
        };
        if(Film->Exporting)return layer+2;
        label(k>0&&cut==1&&!Film->PersonalLine.IsEmpty()?Film->PersonalLine:FString(Lines[k][cut]),x+.075*width,y+.79*height,cut==2?35:24,FLinearColor(.96,.94,.87,alpha));
        if(Film->CanSkip)label(TEXT("Esc / B   跳过"),x+.82*width,y+height+4*scale,15,FLinearColor(.70,.75,.76,fade*.8f));
        return layer+2;
    }
private:TWeakObjectPtr<UTideFilm> Film;
};
void UTideFilm::Start(int32 choice,const FTransform& Eye){
    Finish();Kind=FMath::Clamp(choice,0,2);Playhead=0;
    auto* d=CastChecked<ATideObserver>(GetOwner());
    PersonalLine=Kind>0?d->KeepsakeLine():FString();
    VisitsSlot=d->Slot+TEXT("_FilmVisits");Visits=Cast<UTideFilmVisits>(UGameplayStatics::LoadGameFromSlot(VisitsSlot,0));
    if(!Visits)Visits=NewObject<UTideFilmVisits>(this);CanSkip=(Visits->Seen&(1<<Kind))!=0;
    Exporting=FParse::Param(FCommandLine::Get(),TEXT("TideFilmRender"));ExportFrame=0;LastShotTime=-10;
    auto* seq=LoadObject<ULevelSequence>(nullptr,*FString::Printf(TEXT("/Game/TidePost/Cinema/LS_%s"),Sequences[Kind]));
    const FName tag(*FString::Printf(TEXT("Film%s"),Sequences[Kind]));
    for(TActorIterator<ACineCameraActor> a(GetWorld());a;++a)if(a->ActorHasTag(tag)){Lens=*a;break;}
    FMovieSceneSequencePlaybackSettings settings;settings.bDisableCameraCuts=true;settings.bPauseAtEnd=true;
    if(seq){ALevelSequenceActor* actor=nullptr;Player=ULevelSequencePlayer::CreateLevelSequencePlayer(this,seq,settings,actor);Director=actor;}
    InHeadset=UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled();if(InHeadset&&Exporting)UHeadMountedDisplayFunctionLibrary::SetSpectatorScreenMode(ESpectatorScreenMode::Undistorted);
    UE_LOG(LogTemp,Display,TEXT("TIDE_CINE start %d player=%s lens=%s headset=%d"),Kind,*GetNameSafe(Player),*GetNameSafe(Lens),InHeadset);
    if(Player){Player->Play();Player->Pause();}
    if(!InHeadset&&Lens)if(auto* pc=GetWorld()->GetFirstPlayerController()){PreviousView=pc->GetViewTarget();pc->SetViewTarget(Lens);}
    if(d->Investigation){d->Investigation->ReleaseRelic();d->Investigation->HideCues();}
    d->Beam->SetVisibility(false);OldFish=d->Postman->GetComponentTransform();OldLetter=d->Letter->GetComponentTransform();LetterWasVisible=d->Letter->IsVisible();
    d->Postman->SetWorldLocation(FVector(239,67,137));
    d->Postman->SetWorldRotation(FRotator(0,-95,0));
    if(Kind==1)for(int i=0;i<4;++i){auto* page=d->Model(TEXT("Letter"),{});page->SetAbsolute(true,true,true);Flight.Add(page);}
    if(Kind==2){d->Letter->SetStaticMesh(d->BlankPage);d->Letter->SetVisibility(true);d->Letter->SetWorldLocation(FVector(128,31,145));}
    PrinterLight=NewObject<UPointLightComponent>(d);PrinterLight->SetMobility(EComponentMobility::Movable);PrinterLight->SetCastShadows(false);PrinterLight->SetAttenuationRadius(175);PrinterLight->SetLightColor(FLinearColor(1,.64,.28));PrinterLight->RegisterComponent();d->AddInstanceComponent(PrinterLight);
    for(const TCHAR* n:{TEXT("MailDressing"),TEXT("ChartDressing"),TEXT("HoldDressing")})if(auto* l=UGameplayStatics::GetStreamingLevel(this,n)){l->SetShouldBeLoaded(true);l->SetShouldBeVisible(true);}
    Evaluate();
    Screen=SNew(STideFilm,this);
    if(UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled()){
        Theater=NewObject<UWidgetComponent>(GetOwner());Theater->SetWidgetSpace(EWidgetSpace::World);Theater->SetDrawSize({1280,720});
        Theater->SetBlendMode(EWidgetBlendMode::Transparent);Theater->SetTwoSided(true);Theater->SetCollisionEnabled(ECollisionEnabled::NoCollision);Theater->SetTickWhenOffscreen(true);Theater->RegisterComponent();
        GetOwner()->AddInstanceComponent(Theater);Theater->SetWorldLocation(Eye.GetLocation()+Eye.GetRotation().GetForwardVector()*175);
        Theater->SetWorldRotation(Eye.Rotator()+FRotator(0,180,0));Theater->SetWorldScale3D(FVector(.17));Theater->SetSlateWidget(Screen);Theater->SetTranslucentSortPriority(55);
        if(auto* glass=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/TidePost/WreckCase/M_FieldNotesGlass")))Theater->SetMaterial(0,glass);
    }else if(GEngine&&GEngine->GameViewport)GEngine->GameViewport->AddViewportWidgetContent(Screen.ToSharedRef(),100);
    auto* sound=LoadObject<USoundBase>(nullptr,*FString::Printf(TEXT("/Game/TidePost/Audio/S_TP_Film%d"),Kind));
    if(sound)Score=UGameplayStatics::SpawnSound2D(this,sound,.70f);
}
void UTideFilm::Evaluate(){
    if(InHeadset){
        if(Theater){if(auto* pc=GetWorld()->GetFirstPlayerController()){if(auto* camera=pc->PlayerCameraManager.Get()){
            const FVector pos=camera->GetCameraLocation(),aim=camera->GetCameraRotation().Vector();
            if(Playhead<1.15f){const FVector centre=pos+aim*143;Theater->SetWorldLocation(centre);Theater->SetWorldRotation((pos-centre).Rotation());}
            if(Exporting&&ExportFrame==180){const FString proof=FString::Printf(TEXT("sheet=%s visible=%d camera=%s forward=%s screen=%s view_dot=%.3f"),*GetNameSafe(FilmSheet),Theater->IsVisible(),*pos.ToString(),*aim.ToString(),*Theater->GetComponentLocation().ToString(),FVector::DotProduct(aim,(Theater->GetComponentLocation()-pos).GetSafeNormal()));FFileHelper::SaveStringToFile(proof,*(FPaths::ProjectSavedDir()/TEXT("Projector.txt")));}
        }}}
        const int frame=FMath::Clamp(FMath::FloorToInt(Playhead*24),0,359),sheet=frame/24,tile=frame%24;
        if(sheet!=SheetIndex){const FString name=FString::Printf(TEXT("T_Cine%d_%02d"),Kind,sheet);FilmSheet=LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/TidePost/Cinema/Screen/%s.%s"),*name,*name));FilmBrush.SetResourceObject(FilmSheet);SheetIndex=sheet;}
        const FVector2d corner(double(tile%4)/4.,double(tile/4)/6.);const FVector2d halfTexel(.5/3072.,.5/1920.);FilmBrush.SetUVRegion(FBox2d(corner+halfTexel,corner+FVector2d(.25,1./6.)-halfTexel));LastShotTime=Playhead;return;
    }
    if(!Player||!Lens)return;
    Player->SetPlaybackPosition(FMovieSceneSequencePlaybackParams(Playhead,EUpdatePositionMethod::Jump));
    
    const int cut=FMath::Clamp(int(Playhead/ShotLength),0,2);
    const float fov=cut==0?63.f:cut==1?52.f:(Kind==2?31.f:48.f);
    auto* cam=Lens->GetCineCameraComponent();cam->SetFieldOfView(fov);cam->bConstrainAspectRatio=false;cam->FocusSettings.FocusMethod=ECameraFocusMethod::Disable;
    if(!InHeadset){if(auto* pc=GetWorld()->GetFirstPlayerController())if(pc->GetViewTarget()!=Lens)pc->SetViewTarget(Lens);}
    if(Exporting&&(ExportFrame==64||ExportFrame==180||ExportFrame==290))UE_LOG(LogTemp,Display,TEXT("TIDE_CAPTURE_POINT %s"),*Lens->GetActorLocation().ToString());
    PrinterLight->SetWorldLocation(Kind==2&&cut==2?FVector(172,356,64):FVector(223,52,129));
    PrinterLight->SetIntensity((Kind==2?150.f:190.f)*(cut==2?.35f+.65f*FMath::Clamp((Playhead-10.f)*1.7f,0.f,1.f):.22f));
    if(Kind==1)for(int i=0;i<Flight.Num();++i){const float v=Playhead-5.f-i*.55f;
        Flight[i]->SetVisibility(cut==1);Flight[i]->SetWorldLocation(FVector(116+v*11,18+i*12,126+v*9+i*3));Flight[i]->SetWorldRotation(FRotator(5.f*i,20+i*11,8.f*FMath::Sin(v)));}
    if(Kind==2){auto* d=CastChecked<ATideObserver>(GetOwner());d->Letter->SetWorldScale3D(FVector(FMath::Clamp(.25f+(Playhead-5.f)*.20f,.25f,1.f)));}
    LastShotTime=Playhead;
}
bool UTideFilm::Advance(float Delta){
    if(!Active())return false;
    if(Exporting){
        if(FScreenshotRequest::IsScreenshotRequested())return true;
        if(ExportFrame>=360){Finish();FPlatformMisc::RequestExitWithStatus(false,0);return true;}
        Playhead=ExportFrame/24.f;Evaluate();Screen->Invalidate(EInvalidateWidgetReason::Paint);
        const FString dir=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("FilmFrames"));IFileManager::Get().MakeDirectory(*dir,true);
        FScreenshotRequest::RequestScreenshot(dir/FString::Printf(TEXT("%04d.png"),ExportFrame++),!InHeadset,false);return true;
    }
    Playhead+=Delta;if(Playhead-LastShotTime>=1.f/24.f)Evaluate();
    Screen->Invalidate(EInvalidateWidgetReason::Paint);if(Playhead>=3*ShotLength)Finish();return true;
}
void UTideFilm::Finish(){
    if(!Active())return;
    FinishedMask|=1<<Kind;
    if(Visits&&!Exporting&&(CanSkip||Playhead>=3*ShotLength)){Visits->Seen|=1<<Kind;UGameplayStatics::SaveGameToSlot(Visits,VisitsSlot,0);}
    auto* d=CastChecked<ATideObserver>(GetOwner());
    d->Beam->SetVisibility(true);d->Postman->SetWorldTransform(OldFish);d->Letter->SetWorldTransform(OldLetter);d->Letter->SetVisibility(LetterWasVisible);
    for(const auto& page:Flight)if(page)page->DestroyComponent();Flight.Reset();
    if(Capture){Capture->DestroyComponent();Capture=nullptr;}if(PrinterLight){PrinterLight->DestroyComponent();PrinterLight=nullptr;}
    if(!InHeadset)if(auto* pc=GetWorld()->GetFirstPlayerController())pc->SetViewTarget(PreviousView.IsValid()?PreviousView.Get():GetOwner());PreviousView.Reset();
    FilmBrush.SetResourceObject(nullptr);FilmSheet=nullptr;SheetIndex=-1;if(Player)Player->Stop();if(Director)Director->Destroy();Player=nullptr;Director=nullptr;Lens=nullptr;
    if(Theater){Theater->SetSlateWidget(nullptr);Theater->DestroyComponent();Theater=nullptr;}
    else if(GEngine&&GEngine->GameViewport)GEngine->GameViewport->RemoveViewportWidgetContent(Screen.ToSharedRef());
    if(Score){Score->FadeOut(.25f,0);Score=nullptr;}Screen.Reset();Image=nullptr;Kind=-1;
}