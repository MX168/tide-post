#include "Observatory.h"
#include "TideFilm.h"
#include "WreckInvestigation.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"

bool ATideObserver::PracticeReady() const {
    return Training>0 && Log && Log->ListenDie>0 && !Film->Active() && !Sounding.Awaiting &&
        Sounding.RollAge<0 && Sounding.Clock>=Sounding.DiceUntil;
}

void ATideObserver::SkipPractice(){
    if(!PracticeReady())return;
    if(Elapsed<=SkipConfirmUntil){TutorialEnd();return;}
    SkipConfirmUntil=Elapsed+4.f;
    Sound(TEXT("Panel"));
}

void ATideObserver::UpdateFeed(float dt,bool delivering){
    const int before=FMath::FloorToInt(Feed);
    if(delivering){FeedGrace=.55f;Feed=FMath::Min(3.f,Feed+dt);}
    else{
        const float decay=FMath::Max(0.f,dt-FeedGrace);
        FeedGrace=FMath::Max(0.f,FeedGrace-dt);
        Feed=FMath::Max(0.f,Feed-decay*.72f);
    }
    const int after=FMath::FloorToInt(Feed);
    if(after>before){
        SoundAt(after==3?TEXT("Print"):TEXT("Dial"),Local(95,0,126),false,.28f+.12f*after);
        if(after<3)Tell(FString::Printf(TEXT("齿轮咬合  %d / 3  ·  保持送光"),after),1.1f);
    }
    if(Feed>=3){SetPhase(2);Tell(TEXT("三声齿轮都扣上了。纸带正在展开。可以去走一段邮路，或在台前等出件。"),7);}
}

float ATideObserver::NextTideAge() const{
    if(Log->Night==3)return 83.f;
    return Log->Night==1?48.f:Log->Night==4?36.f:30.f;
}

bool ATideObserver::TideBell(bool byHand){
    if(!Log||Training>0||Log->Phase!=0||WristOpen||!Shell->IsVisible())return false;
    const FVector bell=Shell->GetComponentLocation();
    if(!byHand&&(!Aimed(bell,9)||FVector::DistSquared(Eye->GetComponentLocation(),bell)>120.f*120.f))return false;
    if(Log->Age<NextTideAge()||(Log->Night==3&&!Log->Lost.Contains(10))){
        Tell(TEXT("潮水还在涨。再守一会儿，观测台的盐钟就可以叫回 MS-03。"),4);return true;
    }
    if(Elapsed<=PrinterConfirmUntil){
        MarkShallows();SetPhase(1);SoundAt(TEXT("Bell"),bell,false,.55f);Tell(Cue("Feed"),7);return true;
    }
    PrinterConfirmUntil=Elapsed+5.f;
    Tell(TEXT("要结束今夜的观潮吗？再碰一次盐钟，MS-03 就会回来。还想读信，可以让潮水自己走。"),5);
    return true;
}

bool ATideObserver::PrinterAction(bool byHand){
    if(!Log||Training>0||(Log->Phase!=2&&Log->Phase!=3))return false;
    const FVector page=Letter->GetComponentLocation();
    if(!byHand&&(FVector::DistSquared(Eye->GetComponentLocation(),page)>150.f*150.f||!Aimed(page,18)))return false;
    if(Log->Phase==3){FinishNight();return true;}
    const float settle=FMath::Min(PrintLength,Log->Night==1?22.f:15.f);
    if(Log->Age<settle){
        Tell(FString::Printf(TEXT("纸带刚开始吃墨。再过 %d 秒，便能在这里等它印完。"),FMath::CeilToInt(settle-Log->Age)),4);return true;
    }
    if(Elapsed<=PrinterConfirmUntil){
        SetPhase(3);PositionObjects(0);Sound(TEXT("Print"));
        Tell(TEXT("你陪它等到了最后一行。信封已经折好，再按一次盖章。"),6);return true;
    }
    PrinterConfirmUntil=Elapsed+5.f;
    Tell(FString::Printf(TEXT("已印 %.0f%%。再调查一次，留在台前等到出件；也可以转身继续探索。"),100.f*Log->Age/PrintLength),5);
    return true;
}

int ATideObserver::HomecomingPage() const{
    if(!Log||Log->Night!=5||Log->Phase!=0||Log->FifthRevisited>=0)return INDEX_NONE;
    auto eligible=[this](int id){return Log->Active.Contains(id)&&Log->Health.IsValidIndex(id)&&Log->Health[id]>0&&!Log->Frozen.Contains(id);};
    for(int i=Log->OnceFull.Num()-1;i>=0;--i)if(eligible(Log->OnceFull[i]))return Log->OnceFull[i];
    for(int i=Log->OnceHeard.Num()-1;i>=0;--i)if(eligible(Log->OnceHeard[i]))return Log->OnceHeard[i];
    for(int id:Log->Active)if(eligible(id))return id;
    return INDEX_NONE;
}

int ATideObserver::EchoTarget() const{
    if(!Log||Log->Night<3)return INDEX_NONE;
    if(Log->Lost.Contains(10)&&!Log->EchoedRecords.Contains(10))return 10;
    const int id=Log->EchoId;
    return Stories.IsValidIndex(id)&&!Log->EchoUsed&&!Log->EchoedRecords.Contains(id)?id:INDEX_NONE;
}

bool ATideObserver::InspectGray(){
    if(!Log||!Log->Lost.Contains(10)||!Imprints.IsValidIndex(10))return false;
    const FVector gray=Imprints[10]->GetComponentLocation();
    if(!Aimed(gray,9)||FVector::DistSquared(Eye->GetComponentLocation(),gray)>115.f*115.f)return false;
    SoundAt(TEXT("Bell"),gray,false,.42f);EchoBellAt=Elapsed+.78f;
    if(Log->EchoedRecords.Contains(10))PrintMemory(10,RecordLine(10));
    else Tell(TEXT("灰印有一道细细的钟纹。观测台右边的水母也响了。靠近，用一档光看它两秒。"),7);
    return true;
}

void ATideObserver::UpdateEcho(float dt){
    if(EchoBellAt>=0&&Elapsed>=EchoBellAt){
        EchoBellAt=-1;SoundAt(TEXT("Bell"),Animals[1]->GetComponentLocation(),false,.37f);
    }
    const int id=EchoTarget();
    if(id<0||!Animals[1]->IsVisible()){EchoLook=0;return;}
    const FVector jelly=Animals[1]->GetComponentLocation();
    if(!SafeReadingLight()||!Aimed(jelly,8)||FVector::DistSquared(Eye->GetComponentLocation(),jelly)>260.f*260.f){EchoLook=0;return;}
    EchoLook+=dt;
    if(EchoLook<2.f)return;
    EchoLook=0;Log->EchoedRecords.AddUnique(id);if(id==Log->EchoId)Log->EchoUsed=true;
    Log->Glow=FMath::Min(5,Log->Glow+1);
    PrintMemory(id,TEXT("借听 · ")+Stories[id]);MemoryPosition=jelly+FVector(0,0,26);
    SoundAt(TEXT("Bell"),jelly,false,.55f);Save();
}

FString ATideObserver::HalfLine(int id) const{
    const FString& line=Stories[id];
    const int half=FMath::Clamp(line.Len()/2,1,FMath::Max(1,line.Len()-1));
    for(int i=half;i>=half/2;--i){
        if(i<line.Len()&&FString(TEXT("。！？，、")).Contains(line.Mid(i,1)))return line.Left(i)+TEXT("……");
    }
    return line.Left(half)+TEXT("……");
}

FString ATideObserver::RecordLine(int id) const{
    if(!Stories.IsValidIndex(id)||!Log->Health.IsValidIndex(id))return {};
    const bool gray=Log->Health[id]<=0||Log->Lost.Contains(id);
    FString state=gray?TEXT("灰印 · "):Log->Frozen.Contains(id)?TEXT("已封存 · "):TEXT("");
    if(Log->EchoedRecords.Contains(id))return state+TEXT("借听找回  ")+Stories[id];
    if(Log->OnceFull.Contains(id)||Log->Full.Contains(id))return state+TEXT("亲手承接  ")+Stories[id];
    if(Log->OnceHeard.Contains(id)||Log->Heard.Contains(id))return state+TEXT("亲耳听见半句  ")+HalfLine(id);
    return state+(gray?TEXT("未曾听见"):TEXT("字迹留存，未拆读"));
}

FString ATideObserver::ReceiptGrade() const{
    if(Log->Night==5&&Log->Active.IsEmpty()){
        const int sealed=Log->Frozen.FilterByPredicate([this](int id){return Log->Health.IsValidIndex(id)&&Log->Health[id]>0&&!Log->Lost.Contains(id);}).Num();
        if(!sealed)return TEXT("全数散佚");
        return sealed==Log->Health.Num()?TEXT("封存回执"):TEXT("封存与散佚");
    }
    const float r=Rate();
    return r>=90?TEXT("盐晶"):r>=70?TEXT("完好"):r>=40?TEXT("缺损"):TEXT("散佚");
}

FString ATideObserver::ReceiptRows() const{
    FString rows;
    for(int id:Log->Active)rows+=FString::Printf(TEXT("%02d  %s  ·  %.0f%%  %s\n"),id+1,*Titles[id],Log->Health[id],*RecordLine(id));
    if(Log->Active.IsEmpty()){
        int sealed=0,lost=0;
        for(int id=0;id<Log->Health.Num();++id){
            if(Log->Health[id]<=0||Log->Lost.Contains(id))++lost;
            else if(Log->Frozen.Contains(id))++sealed;
        }
        rows+=FString::Printf(TEXT("本夜没有可投递的残页。神龛封存 %d 页，散佚 %d 页。\n"),sealed,lost);
    }
    if(Log->Lost.Contains(10)&&!Log->Active.Contains(10)&&Log->EchoedRecords.Contains(10))
        rows+=TEXT("钟声旁注 · ")+RecordLine(10)+TEXT("\n");
    if(EchoTarget()==10)rows+=TEXT("灰印旁注 · 去观测台右侧，在一档灯下听水母两秒。\n");
    if(Log->ReplyId>=0&&Stories.IsValidIndex(Log->ReplyId))rows+=TEXT("寄给灰印的回信 · ")+Stories[Log->ReplyId]+TEXT("\n");
    if(Investigation)rows+=TEXT("七号家书签收栏 · ")+Investigation->SignatureLine()+TEXT("\n");
    return rows;
}

FString ATideObserver::KeepsakeLine() const{
    const int id=!Log->EchoedRecords.IsEmpty()?Log->EchoedRecords.Last():!Log->OnceFull.IsEmpty()?Log->OnceFull.Last():INDEX_NONE;
    if(Titles.IsValidIndex(id))return FString::Printf(TEXT("你%s的《%s》，灯塔记下了。"),Log->EchoedRecords.Contains(id)?TEXT("借听找回"):TEXT("亲手接住"),*Titles[id]);
    if(!Log->OnceHeard.IsEmpty()&&Titles.IsValidIndex(Log->OnceHeard.Last()))return TEXT("你听过的半句，留在《")+Titles[Log->OnceHeard.Last()]+TEXT("》的回执上。");
    return Log->EndingA?TEXT("那些未拆的旧信，也有人替它们守过夜。"):TEXT("灰印留下了位置，后来的人会知道这里曾有过信。");
}
