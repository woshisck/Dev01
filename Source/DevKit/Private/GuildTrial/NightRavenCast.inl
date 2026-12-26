// Presentation-only. One guest can have a different queue index, chair and raid slot.
// Lookups use their persistent role, never the temporary combat array position.
FModel Assistant,Supervisor;
bool StoryCast=false, NaturalLight=false, Moonlit=false;
void Dress(FModel& FigureModel,int Id,FActing* ActingPart=nullptr)
{
    if(FigureModel.Look==Id)return;
    auto* Body=FigureModel.Person->GetSkeletalMeshComponent();
    if(!FWardrobe::Dress(Body,Id))return;
    FigureModel.Take=0;FigureModel.Look=Id;
    if(ActingPart && ActingPart->Display)
    {
        ActingPart->Display->SetSkinnedAssetAndUpdate(Body->GetSkeletalMeshAsset());
        ActingPart->Display->SetMaterial(0,Body->GetMaterial(0));
    }
}
FModel NewLook(int Id,double Scale=1.)
{
    FActorSpawnParameters Params;
    Params.ObjectFlags|=RF_Transient;
    Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    FModel Model;
    Model.Person=World->SpawnActor<ASkeletalMeshActor>(Root->GetComponentLocation(),FRotator::ZeroRotator,Params);
    Model.Person->SetActorEnableCollision(false);
    Model.Person->SetActorHiddenInGame(true);
    auto* M=Model.Person->GetSkeletalMeshComponent();
    M->SetMobility(EComponentMobility::Movable);
    M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    M->SetCanEverAffectNavigation(false);
    M->SetCastShadow(true);
    Dress(Model,Id);
    Model.Person->SetActorScale3D(FVector(Scale));
    return Model;
}
#include "GuildTrial/RavenGel.inl"
bool CastMain()
{
    // Validate the everyday actors eagerly. The full-house guests are streamed
    // on first use by PreviewSeats instead of keeping every .uasset resident.
    for(int Id:{Hostess,Regent,Rek,Mia,Apprentice,Cadet,Scout,Baker,Farmer,Brewer,Lulu,Overlord})
        if(!LoadLook(Id))return false;
    if(!LoadPaint(NaturalLight) || !LoadGel())return false;
    Player=NewLook(Hostess);King=NewLook(Regent,1.04);
    Figures[0]=NewLook(Rek);Figures[1]=NewLook(Cadet);Figures[2]=NewLook(Apprentice);
    Figures[Local]=NewLook(Brewer);Visitor=NewLook(Baker);Dealer=NewLook(Farmer);
    Assistant=NewLook(Lulu,1.45);
    Supervisor=NewLook(Overlord);
    UE_LOG(LogGuildTrial,Display,TEXT("Night Raven cast ready | RavenActors assembled | 18 tailored | live gel | story=%d"),!NaturalLight);
    return true;
}
static int GuestOutfit(const FRun& S,int Role)
{
    return OutfitForRole(Role,S.Pub.Chronicle);
}
void MatchParty(const FRun& S)
{
    if(Moonlit==S.Inn())
    {
        Moonlit=!S.Inn();
        CastPaint->SetScalarParameterValue(TEXT("Moonlight"),Moonlit?1.f:0.f);
    }
    // Match InnC::Profile. The chronicle replaces the slot-zero cadet
    // with Rek. That same slot can be remapped to a different raid index.
    static constexpr int Prologue[]={Rek,Cadet,Apprentice};
    for(int I=0;I<3;++I)
    {
        const int Role=S.Trading()?I:(S.RaidActive()?S.RaidGuest[I].Role:-1);
        const int Id=Role>=0 && Role<4?GuestOutfit(S,Role):S.TableGuest(I)?(I==A?Mia:Baker):
            S.Chapter() && I==B?Scout:Prologue[I];
        Dress(Figures[I],Id,&Acting[I]);
    }
    // The fourth daytime customer and the tutorial villager share a scene slot.
    Dress(Visitor,S.Trading()?GuestOutfit(S,3):Baker,&Acting[4]);
    static constexpr int Traders[]={Farmer,Baker,Brewer};
    Dress(Dealer,S.Trading()?Traders[FMath::Max(0,int(S.Pub.Day)-1)%3]:Farmer);
    // The player stays on the dais. The supervisor visits only during a
    // supply negotiation, and does not take part in raids.
    if(S.PatronHere() && (S.RoomView<0 || S.RoomView==Dais))
    {
        const double Entry=S.Beat==EBeat::Audience && S.AudienceStep==0?Vault::Smooth(S.Age/1.15):1.;
        const V2 At=Plan(FRun::VisitorSpot())+V2(-61.,69.)*(1.-Entry);
        Pose(Supervisor,WorldPos(At,4.),29.,Entry<1.,S.TimeStopped()?0.f:1.f,false,S.AudienceStep==2 || S.Data.Summoned);
    }
    else if(S.Planning() && S.Desk==EPlace::Palace && (S.RoomView<0 || S.RoomView==Dais))
        Pose(Supervisor,WorldPos(Plan(Vault::Altar())+V2(153.,108.),8.),147.,false,S.TimeStopped()?0.f:1.f,false,true);
    else Supervisor.Person->SetActorHiddenInGame(true);
}
void Pose(FModel& Model,FVector At,double Facing,bool Moving,float Speed=1.f,bool Sitting=false,bool Working=false)
{
    if(Model.Look<0){FStage::Pose(Model,At,Facing,Moving,Speed);return;}
    auto* Person=Model.Person;
    if(Person->IsHidden())Person->SetActorHiddenInGame(false);
    auto* Body=Person->GetSkeletalMeshComponent();
    if(Sitting && Wardrobe[Model.Look].Extra.IsValid())At.Z+=34.; // sit clip already lowers the pelvis
    Person->SetActorLocationAndRotation(At,FRotator(0,Facing-45.,0));
    FWardrobe::Pose(Body,Model.Look,Model.Take,Moving,Speed,Sitting,Working);
    Model.Walking=Moving;
}
