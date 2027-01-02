    // The MoonGallery compatibility switch keeps its own legacy close camera.
    USceneComponent* Chamber=nullptr;
    USceneComponent* MoonDust=nullptr;
    UStaticMeshComponent* Grate=nullptr;
    UStaticMeshComponent* Contact[3]{};
    FTile Detail;
    bool WasDetail=false;
    bool OldGallery=false;
    UStaticMeshComponent* FrostPiece(USceneComponent* Parent,const TCHAR* Name,FVector At={},double Yaw=0.,double Scale=1.)
    {
        const FString Key=FString(TEXT("FG_"))+Name;
        UStaticMesh** Found=Props.Find(Key);
        if(!Found)
        {
            const FString Path=FString::Printf(TEXT("/Game/Building/HarborKit/Frostgate/SM_%s.SM_%s"),*Key,*Key);
            Found=&Props.Add(Key,LoadObject<UStaticMesh>(nullptr,*Path));
            if(!*Found)UE_LOG(LogGuildTrial,Error,TEXT("Frostgate missing %s"),*Path);
        }
        if(!*Found)return nullptr;
        auto* M=NewObject<UStaticMeshComponent>(Actor);
        M->SetupAttachment(Parent);
        M->SetMobility(EComponentMobility::Movable);
        M->SetCanEverAffectNavigation(false);
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetStaticMesh(*Found);
        M->SetRelativeTransform(FTransform(FRotator(0,Yaw,0),At,FVector(Scale)));
        M->SetCastShadow(Key==TEXT("FG_Guardian") || Key==TEXT("FG_Cinder") || Key==TEXT("FG_Rook"));
        M->RegisterComponent();
        return M;
    }
    void Sockets(FTile& T,int Index=INDEX_NONE)
    {
        const FVector Nest=XYZ(Vault::Guard(),2.1);
        constexpr double Size=1.;
        T.Embers=Group(OldGallery?XYZ(Vault::Plate(),2.5):FVector::ZeroVector,T.Clear);
        T.Plumes=Group({},T.Embers);
        if(OldGallery || Index==INDEX_NONE)
        {
            FrostPiece(T.Embers,TEXT("Cinder"));
            FrostPiece(T.Plumes,TEXT("Flame"));
            Lamp(T.Embers,{0,0,42},{1.f,.194f,.025f},3.8f,164.f);
            Lamp(T.Plumes,{0,0,90},{1.f,.27f,.033f},36.f,251.f);
        }
        else
        {
            const bool Middle=Vault::MidGate(Index);
            if(auto* Heads=FrostPiece(T.Embers,Middle?TEXT("VFang"):TEXT("VJaw")))
                Heads->SetCustomPrimitiveDataFloat(1,1.f);
            // The older vertical plume animates its parent Z scale. Preserve
            // the authored nozzle height even at the start of a short burst.
            auto* Pair=Group({},T.Plumes);
            Pair->SetAbsolute(false,false,true);
            for(int K=0;K<2;++K)
            {
                const double X=Vault::MouthX(Middle,K);
                Lamp(T.Embers,{X,-115.,38.},{1.f,.14f,.025f},6.7f,171.f);
                Chambers[Index].Sprays[K]=FrostPiece(Pair,TEXT("Flame"));
                Lamp(Pair,{X*.64,-72.,51.},{1.f,.27f,.033f},18.f,187.f);
            }
        }
        // The isolated Vesper viewer may show the original stone-wing study.
        // Campaign/inventory identity and the default gel remain unchanged.
        const bool StoneWing=Index==OldTrap && FParse::Param(FCommandLine::Get(),TEXT("FrostgatePractice"))
            && FParse::Param(FCommandLine::Get(),TEXT("VesperStonewing"));
        T.Moss=Group(StoneWing?FVector(85.,53.,1.):Nest,T.Clear);
        FrostPiece(T.Moss,TEXT("Shade"),{0,0,.12},0,1.1*Size);
        if(!StoneWing)FrostPiece(T.Moss,TEXT("Nest"),{},0,Size);
        T.Body=Group({},T.Moss);
        // The B look-dev launcher pins the sculpt used by the source .blend.
        // Keep the shared Night Raven actors and the campaign's animated guardian.
        if(StoneWing)
        {
            Watch.OriginalWing=true;
            Watch.Wing.Bind(FrostPiece(T.Body,TEXT("VWing"),{-85.,-53.,-1.}));
        }
        else if(StoryCast && !FParse::Param(FCommandLine::Get(),TEXT("FrostgateHorned")))NewGuardian(T,Size);
        else FrostPiece(T.Body,TEXT("Guardian"),{},0,Size);
        Lamp(T.Moss,{0,0,61},{.038f,1.f,.712f},2.2f,167.f);
    }
    void MakeChamber()
    {
        Chamber=Group({0,0,0},Root,TEXT("Frostgate_B"));
        for(auto Mesh:{TEXT("Foot"),TEXT("Flags"),TEXT("North"),TEXT("East"),TEXT("Shaft"),
            TEXT("Cage"),TEXT("Sky"),TEXT("Hall"),TEXT("Step"),TEXT("Windlass"),
            TEXT("Debris"),TEXT("Shafts")})FrostPiece(Chamber,Mesh);
        Grate=FrostPiece(Chamber,TEXT("Portcullis"));
        MoonDust=Group({},Chamber);
        FrostPiece(MoonDust,TEXT("Dust"));
        Detail.Clear=Chamber;
        Sockets(Detail);
        for(auto& ShadowPool:Contact)ShadowPool=FrostPiece(Chamber,TEXT("Shade"));
        Lamp(Chamber,{63,-92,234},{.32f,.60f,1.f},14.f,392.f);
        Lamp(Chamber,{-361,-142,170},{1.f,.56f,.194f},6.f,132.f);
        Lamp(Chamber,{337,126,197},{1.f,.56f,.19f},5.f,120.f);
        // Cover distant TideLane geometry below the playable slice.
        FrostPiece(Chamber,TEXT("Abyss"),{0,0,-367});
        Show(Chamber,false);
    }
    #include "GuildTrial/FrostgateWatch.inl"
    #include "GuildTrial/VesperVaults.inl"
