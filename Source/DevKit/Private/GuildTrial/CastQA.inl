// Development-only wardrobe check. Enter the real inn through its title screen,
// capture the player view, then photograph each preset in the same light.
GuildTrial::FModel Fittings[3];
int FittingPage=-1;
double FittedAt=0.;
void CheckCast()
{
    using Stage=Art::FDiorama;
    if(!Require(Fusion() && Set.StoryCast,TEXT("Use the merged Night Raven map")))return;
    if(!S.Live && S.Beat==EBeat::Book)
    {
        if(!Shot(TEXT("title")))Click(EAct::Guild,int(EDeal::StartInn));
        return;
    }
    if(!S.Trading() || S.Age<.5)return;
    if(FittingPage<0)
    {
        if(S.Seller()<0)return;
        if(!Require(Set.Player.Look==Stage::Hostess && Set.King.Look==Stage::Regent &&
            Set.Figures[0].Look==(S.Pub.Chronicle?Stage::Rek:Stage::Cadet) && Set.Figures[1].Look==Stage::Mia &&
            Set.Assistant.Look==Stage::Lulu,TEXT("chronicle, identity and host mappings")))return;
        if(Shot(TEXT("counter")))return;
        FittingPage=0;
    }
    if(FittingPage>=Stage::LookCount/3){End(true,TEXT("18 tailored characters in the playable inn"));return;}
    if(Phase==FittingPage)
    {
        for(int J=0;J<3;++J)
        {
            const int Id=FittingPage*3+J;
            if(!Require(Set.LoadLook(Id),Stage::LookName(Id)))return;
            auto& Body=Fittings[J];
            if(!Body.Person)Body=Set.NewLook(Id);
            else Set.Dress(Body,Id);
            const double Height=Id==Stage::Lulu?1.65:1.;
            Body.Person->SetActorScale3D(FVector(Height));
            Set.Pose(Body,Set.WorldPos({(J-1)*153.,472.},Id==Stage::Lulu?80.:2.),90.+(J-1)*6.,false,1.f,false,true);
            UE_LOG(LogGuildTrial,Display,TEXT("Fitting %s bones=%d"),Stage::LookName(Id),Body.Person->GetSkeletalMeshComponent()->GetNumBones());
        }
        FittedAt=Elapsed;
        ++Phase;
    }
    if(Elapsed-FittedAt<.95)return;
    for(const auto& Body:Fittings)
    {
        auto* Mesh=Body.Person->GetSkeletalMeshComponent();
        if(!Require(Mesh->GetNumBones()>=59 && Mesh->GetBoneIndex(TEXT("pelvis"))!=INDEX_NONE &&
            Mesh->GetBoneIndex(TEXT("hand_r"))!=INDEX_NONE && Mesh->GetNumMaterials()==1 && Body.Take==3 && Mesh->GetSingleNodeInstance() && Mesh->GetPosition()>.05f &&
            Mesh->WasRecentlyRendered(.4f),TEXT("visible animated character")))return;
    }
    if(Shot(*FString::Printf(TEXT("look-%02d"),FittingPage+1)))return;
    ++FittingPage;
}
// Capture the actual rig and its own idle pose. The shared composition uses
// the head joint so adults, the dwarf and the tiny assistant have equal space.
void Photograph()
{
    using Stage=Art::FDiorama;
    const bool Gel=Case==TEXT("RavenGelPortrait");
    const bool RoseShot=Case==TEXT("RavenRosePortrait");
    if(!Require(Set.StoryCast && FParse::Param(FCommandLine::Get(),TEXT("RavenPortraitSource")),
                TEXT("source portrait job")))return;
    if(!Gel && !S.Live && S.Beat==EBeat::Book){Click(EAct::Guild,int(EDeal::StartInn));return;}
    if(!Gel && (!S.Trading() || S.Age<.35))return;
    if(Gel && !Require(Set.GelPlay.Active(),TEXT("existing live guardian")))return;
    const int Last=Gel?GelPortrait:RoseShot?RavenCast::FPortraits::RosePortrait:int(Stage::LookCount)-1;
    if(FittingPage<0){FittingPage=80;Phase=Gel || RoseShot?Last:0;}
    if(Phase>Last)
    {End(true,TEXT("game model icon captures"));return;}
    const FString Name=PortraitName(Phase);
    if(Photos.Contains(Name)){++Phase;FittedAt=0.;return;}
    if(FittedAt<=0.)
    {
        if(RoseShot)
        {
            // This isolated photo run reuses the live ambush component, which
            // is otherwise kept hidden with the castle while in the tavern.
            if(!Require(Set.Ambusher.IsReady(),TEXT("live 14B ambusher")))return;
            auto* Visual=Set.Ambusher.Visual;
            Visual->AttachToComponent(Set.Root,FAttachmentTransformRules::KeepWorldTransform);
            Visual->SetRelativeScale3D(FVector(1.));
            Visual->SetVisibility(true);
            Set.Ambusher.Ambush(Set.WorldPos({0.,472.},2.),Set.WorldPos({-13.,572.},2.),.42,20.);
        }
        else if(!Gel)
        {
            if(!Require(Set.LoadLook(Phase),Stage::LookName(Phase)))return;
            auto& Model=Fittings[0];
            if(!Model.Person)Model=Set.NewLook(Phase);else Set.Dress(Model,Phase);
            Model.Person->SetActorScale3D(FVector(Phase==Stage::Lulu?3.74:1.));
            const double Angle=Phase==Stage::Mia || Phase==Stage::Hostess?84.:Phase==Stage::Rek?97.:91.;
            Set.Pose(Model,Set.WorldPos({0.,472.},2.),Angle,false,1.f);
        }
        FittedAt=Elapsed;return;
    }
    if(Elapsed-FittedAt<.74)return;
    if(!Require(Size().X==Size().Y,TEXT("square capture viewport")))return;
    if(RoseShot && !Require(Set.Ambusher.Visual->WasRecentlyRendered(.4f),TEXT("14B visible")))return;
    if(!Gel && !RoseShot && !Require(Fittings[0].Person->GetSkeletalMeshComponent()->WasRecentlyRendered(.4f),TEXT("head visible")))return;
    Capture(Name);
}
void FrameHead()
{
    const bool Gel=Case==TEXT("RavenGelPortrait");
    FVector Target;
    double Width;
    if(Gel)
    {
        Target=Set.WorldPos(Vault::Centre(OldTrap)+Set.GelPlay.Pos,60.);
        Width=192.;
    }
    else if(Case==TEXT("RavenRosePortrait"))
    {
        // 174 cm hair line, plus the mesh's suspended idle pose and horns.
        Target=Set.WorldPos({0.,472.},178.);
        Width=65.;
    }
    else
    {
        auto* Figure=Fittings[0].Person;
        if(!Figure)return;
        static constexpr double Height[]={5.3,9.45,9.3,6.0,5.75,6.9,6.35,6.95,6.45,6.3,5.55,6.8,5.85,6.45,5.6,6.,7.9,6.};
        static constexpr double Crop[]={45.,55.,52.,46.,46.,48.,47.,48.,50.,47.,42.,47.,45.,49.,44.,46.,62.,45.};
        static_assert(UE_ARRAY_COUNT(Crop)==RavenStage::LookCount && UE_ARRAY_COUNT(Height)==RavenStage::LookCount);
        const int Id=Fittings[0].Look;
        if(Id<0 || Id>=RavenStage::LookCount)return;
        Target=Figure->GetSkeletalMeshComponent()->GetSocketLocation(TEXT("head"))+FVector(0.,0.,Height[Id]);
        Width=Crop[Id];
    }
    Boom->SetWorldRotation(FRotator(Gel?-12.:-2.5,-45.,0.));
    Boom->TargetArmLength=Width/(2.*FMath::Tan(FMath::DegreesToRadians(.5*Lens->FieldOfView)));
    Boom->TargetOffset=Target-Pawn->GetActorLocation();
    if(!Gel)
    {
        // Optical separation from the bar at small HUD sizes. This lens only
        // exists in the developer capture process.
        auto& Post=Lens->PostProcessSettings;
        Post.bOverride_DepthOfFieldFocalDistance=true;
        Post.DepthOfFieldFocalDistance=FMath::Max(10.f,float(Boom->TargetArmLength)-8.f);
        Post.bOverride_DepthOfFieldFstop=true;Post.DepthOfFieldFstop=2.72f;
        Post.bOverride_DepthOfFieldMinFstop=true;Post.DepthOfFieldMinFstop=1.2f;
        Post.bOverride_DepthOfFieldSensorWidth=true;Post.DepthOfFieldSensorWidth=36.f;
    }
}
void FrameCast()
{
    if(FittingPage>=100){FrameGel();return;}
    if(FittingPage==80 && Case==TEXT("RavenGelPortrait")){FrameHead();return;}
    Set.Player.Person->SetActorHiddenInGame(true);
    Set.Dealer.Person->SetActorHiddenInGame(true);
    Set.Assistant.Person->SetActorHiddenInGame(true);
    Set.Visitor.Person->SetActorHiddenInGame(true);
    for(auto& Body:Set.Figures)Body.Person->SetActorHiddenInGame(true);
    // The cellar entrance rises between the bar and the low portrait camera.
    for(auto* Part:{Set.CellarSet,Set.StairCase,Set.LeafFront})Part->SetHiddenInGame(true,true);
    for(USceneComponent* Part:Set.Inn->GetAttachChildren())
        if(auto* Mesh=Cast<UStaticMeshComponent>(Part);Mesh && Mesh->GetStaticMesh())
        {
            const FName Name=Mesh->GetStaticMesh()->GetFName();
            if(Name==TEXT("SM_NR_WingLanding") || Name==TEXT("SM_NR_WingApron"))Mesh->SetHiddenInGame(true);
        }
    if(FittingPage==80){FrameHead();return;}
    Boom->SetWorldRotation(FRotator(-11.,-45.,0.));
    Boom->TargetArmLength=482./(2.*FMath::Tan(FMath::DegreesToRadians(.5*Lens->FieldOfView)));
    Boom->TargetOffset=Set.WorldPos({0,472},94.)-Pawn->GetActorLocation();
}
