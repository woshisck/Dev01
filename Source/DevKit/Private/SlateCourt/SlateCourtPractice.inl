    // Included inside FDiorama. Practice reuses the twelve existing cells.
    // This switch never runs on the campaign or the legacy close-up board.
    static bool SlatePractice()
    {
        const TCHAR* Opt = FCommandLine::Get();
        return FParse::Param(Opt,TEXT("FrostgatePractice")) && FParse::Param(Opt,TEXT("SlateRooms"));
    }
    static UMaterialInterface* SlateCoat(const TCHAR* Id)
    {
        const FString Path=FString::Printf(TEXT("/Game/Building/HarborKit/SlateCourt/Materials/M_SC_%s.M_SC_%s"),Id,Id);
        auto* Material=LoadObject<UMaterialInterface>(nullptr,*Path);
        if(!Material)UE_LOG(LogGuildTrial,Error,TEXT("SlateCourt missing %s"),*Path);
        return Material;
    }
    static void SlateReady()
    {
#if WITH_EDITOR
        // The first practice view can be faster than shader compilation on a
        // clean cache. Resolve all the lit surfaces before the first fixture.
        for(const TCHAR* Id : {TEXT("Ash"),TEXT("Cut"),TEXT("Rook"),TEXT("Opal"),
                               TEXT("Deck"),TEXT("Field"),TEXT("Hardware"),TEXT("Dais"),TEXT("Sentinel"),TEXT("Regalia")})
            if(auto* M=SlateCoat(Id))M->EnsureIsComplete();
#endif
    }
    UStaticMeshComponent* SlatePart(USceneComponent* Parent, const TCHAR* Id, FVector At, double Yaw,
                                    FVector Scale, bool Shadows = true)
    {
        const FString Key=FString(TEXT("SC_"))+Id;
        auto** Ref=Props.Find(Key);
        if(!Ref)
        {
            const FString Path=FString::Printf(TEXT("/Game/Building/HarborKit/SlateCourt/Meshes/SM_%s.SM_%s"),*Key,*Key);
            Ref=&Props.Add(Key,LoadObject<UStaticMesh>(nullptr,*Path));
            if(!*Ref)UE_LOG(LogGuildTrial,Error,TEXT("SlateCourt missing %s"),*Path);
        }
        if(!*Ref)return nullptr;
        auto* Piece=NewObject<UStaticMeshComponent>(Actor);
        Piece->SetupAttachment(Parent);
        Piece->SetMobility(EComponentMobility::Movable);
        Piece->SetCanEverAffectNavigation(false);
        Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Piece->SetStaticMesh(*Ref);
        Piece->SetRelativeTransform(FTransform(FRotator(0,Yaw,0),At,Scale));
        Piece->SetCastShadow(Shadows);
        Piece->bCastShadowAsTwoSided=true;
        Piece->SetLightingChannels(false,false,true);
        Piece->RegisterComponent();
        return Piece;
    }
    static void SlateFinish(UStaticMeshComponent* Part, bool Deck=false)
    {
        if (!Part) return;
        auto* Material=SlateCoat(Deck ? TEXT("Deck") : TEXT("Hardware"));
        if (!Material)return;
        Part->SetMaterial(0,Material);
        Part->SetLightingChannels(false,false,true);
        Part->SetCastShadow(true);
    }

    void SlateElevation(int I,int D)
    {
        // +Y faces the interior. Rotate entire elevations, never scale an arch by one axis.
        auto& M=Chambers[I];
        USceneComponent* Wall=M.Wall[D];
        const bool Short=D%2!=0;
        const bool Passage=Vault::Peer(I,D)>=0 || (I==Gate && D==0);
        const V2 Sill=Vault::Sill(I,D);
        const double Offset=(Short ? Sill.Y:Sill.X)*(D<2?1.:-1.);
        const double Yaw=D*90.;
        const FRotator Axis(0.,Yaw,0.);
        constexpr double Rail=223.25,Bay=262.5,Half=Bay*.5,Ratio=Bay/400.;
        auto Along=[=](double X,double Y=0.,double Z=0.)
        {
            return Axis.RotateVector({X,Y-(Short?412.5:Rail),Z});
        };
        auto Unit=[&](const TCHAR* Id,double X,double W=1.,double Depth=1.)
        {
            return SlatePart(Wall,Id,Along(X),Yaw,{Ratio*W,Ratio*Depth,Ratio});
        };
        auto Bearing=[&](double X,bool Main)
        {
            if(Main)
            {
                Unit(TEXT("KFoot"),X);
                Unit(TEXT("KBody"),X);
            }
            Unit(TEXT("ShaftBody"),X);
            // The practice set has only 4.25 metres between thresholds.
            // Recess the north plinths to clear the two angled jets. The
            // 49.32 cm cap still supports the 47.23 cm shaft projection.
            const double Depth=(D==0 && I!=Gate && I!=Dais) ? .641 : 1.;
            Unit(TEXT("PlinthFoot"),X,1.,Depth);
            Unit(TEXT("PlinthBody"),X,1.,Depth);
        };
        auto Span=[&](double X,TCHAR Face)
        {
            const FString Id=FString::Printf(TEXT("%ca"),Face);
            Unit(*(Id+TEXT("Foot")),X);
            auto* BayBody=Unit(*(Id+TEXT("Body")),X);
            if(Face=='P')M.Header[D]=BayBody;
            else
            {
                Unit(TEXT("ApronFoot"),X);
                if(Face=='I')Unit(TEXT("BlindIBody"),X);
                if(Face=='G')Unit(TEXT("BlindGBody"),X);
                if(Face=='V')Unit(TEXT("BlindVBody"),X);
            }
        };
        if(Short)
        {
            Span(Offset,Passage?'P':(I%2?'G':'B'));
            for(double Flank : {-1.,1.})
            {
                const double Abut=Offset+Flank*Half;
                const double Width=Rail-Flank*Abut;
                const double X=(Abut+Flank*Rail)*.5;
                // At the existing door offsets (0, 25 and 37.5 cm), only five straight infills are needed.
                Unit(*FString::Printf(TEXT("Infill%d"),FMath::RoundToInt(2.*Width)),X);
                Unit(TEXT("SaFoot"),X,Width/Bay);
                Bearing(Abut,true);
            }
        }
        else
        {
            constexpr const TCHAR* Fields[Count]={
                TEXT("VSV"), TEXT("VVS"), TEXT("GBS"), TEXT("SSI"),
                TEXT("GSI"), TEXT("SSG"), TEXT("IBS"), TEXT("SSS"),
                TEXT("GIS"), TEXT("SBS"), TEXT("SGI"), TEXT("SVS")};
            for(int K=-1;K<=1;++K)
            {
                const double X=K*Bay;
                const bool GateBay=Passage && FMath::Abs(X-Offset)<1.;
                Span(X,GateBay ? TCHAR('P') : D==0 ? Fields[I][K+1] : (K==0 ? TCHAR('B'):TCHAR('S')));
            }
            for(double X : {-3.*Half,-Half,Half,3.*Half})Bearing(X,true);
        }
        // One working service lantern, tied to an entrance jamb or a blind pier.
        if(D==0)
        {
            const double X=Passage ? Offset+(Offset>=0.?-Half:Half) : -Half;
            SlatePart(Wall,TEXT("Sconce_02"),Along(X,83.234*Ratio,194.808*Ratio),Yaw,FVector(Ratio),false);
            auto* Light=NewObject<UPointLightComponent>(Actor);
            Light->SetupAttachment(Wall);
            Light->SetMobility(EComponentMobility::Movable);
            Light->SetRelativeLocation(Along(X,108.4*Ratio,200.1*Ratio));
            Light->SetLightingChannels(false,false,true);
            Light->SetIntensityUnits(ELightUnits::Lumens);
            Light->SetLightColor(FLinearColor(1.f,.71f,.46f));
            Light->SetIntensity(9.f);
            Light->SetSourceRadius(8.f);
            Light->SetAttenuationRadius(202.f);
            Light->SetCastShadows(true);
            Light->RegisterComponent();
        }
    }

    USceneComponent* SlateReveal(USceneComponent* Parent, const FVector& Foot, int Dir)
    {
        // The isolated view ends in a short gallery. It starts at the sill,
        // never past the board link. The board retains the real shared deck.
        auto* Passage=Group(Foot,Parent);
        Passage->SetRelativeRotation(FRotator(0.,90.*Dir,0.));
        auto* Inner=FrostPiece(Passage,TEXT("VHall"));
        SlateFinish(Inner);
        for(double Sign : {-1.,1.})
        {
            const FVector At(103.*Sign,-18.,0.);
            SlatePart(Passage,TEXT("Infill109"),At,90.*Sign,{.46,.38,.442});
            SlatePart(Passage,TEXT("SaFoot"),At,90.*Sign,{.095,.38,.442});
        }
        // A dim spill from a service fixture only in the visible return.
        SlateCourtFixture(Passage,{12.,-94.,241.},{-8.,-124.,25.},
                          FLinearColor(.756f,.798f,.817f),24.f,87.f,48.f,290.f,false);
        return Passage;
    }

    void SlateLighting(int I)
    {
        auto* Parent=Chambers[I].Node;
        const double Hand=I==2 || I==4 || I==8 || I==10 ? 1.:-1.;
        // Bound shadow influence to the local bay. Avoid overlapping shadow
        // clusters across three rows when the whole keep is visible.
        const FLinearColor Warm(1.f,.834f,.636f);
        const FLinearColor Service(.588f,.675f,.778f);
        SlateCourtFixture(Parent,{235.*Hand,43.,316.},{-118.*Hand,13.,-11.},Warm,225.f,110.f,63.f,589.f,true);
        SlateCourtFixture(Parent,{-188.*Hand,62.,306.},{57.*Hand,-177.,97.},Service,115.f,151.f,74.f,562.f,false);
        SlateCourtFixture(Parent,{201.*Hand,-126.,327.},{294.*Hand,116.,-2.},Service,75.f,165.f,90.f,480.f,false);
        // Broad return over the near half keeps iron and broken stone legible.
        SlateCourtFixture(Parent,{-152.*Hand,117.,284.},{-240.*Hand,-7.,16.},
                          FLinearColor(.719f,.763f,.792f),73.f,288.f,133.f,476.f,false);
    }

    // Retain the live actor, recoil and game-driven plume, including the
    // actual two mouth centres. The floor reads the original four CPD fields.
    static void SlateSockets(FTile& T)
    {
        TArray<USceneComponent*> Children;
        T.Embers->GetChildrenComponents(true,Children);
        for(auto* Child:Children)
        {
            if(auto* Source=Cast<UPointLightComponent>(Child))
            {
                const bool Pulse=Source->IsAttachedTo(T.Plumes);
                Source->SetLightingChannels(true,false,true);
                Source->SetIntensity(Pulse ? 6.f : .75f);
                Source->SetLightColor(Pulse ? FLinearColor(1.f,.38f,.104f):FLinearColor(1.f,.55f,.235f));
                Source->SetAttenuationRadius(Pulse ? 156.f:108.f);
            }
            if(Child->GetAttachParent()==T.Embers)SlateFinish(Cast<UStaticMeshComponent>(Child));
        }
        // The guardian keeps both histories, the source mesh and the game's
        // atlas. Only this instance receives the practice's two surface slots.
        if(T.Guard)
        {
            auto* BodyCoat=SlateCoat(TEXT("Sentinel"));
            auto* Fittings=SlateCoat(TEXT("Regalia"));
            if(BodyCoat && Fittings)
            {
                T.Gel.Paint[0]=T.Guard->CreateDynamicMaterialInstance(0,BodyCoat);
                T.Gel.Paint[1]=T.Guard->CreateDynamicMaterialInstance(1,Fittings);
                T.Guard->SetLightingChannels(false,false,true);
                T.Guard->SetCastShadow(true);
            }
        }
        Children.Reset();
        T.Moss->GetChildrenComponents(true,Children);
        for(auto* Child:Children)
        {
            if(auto* Light=Cast<UPointLightComponent>(Child))
            {
                Light->SetIntensity(.58f);
                Light->SetLightColor(FLinearColor(.55f,.865f,.77f));
            }
            if(auto* Part=Cast<UStaticMeshComponent>(Child))
            {
                if(Part->GetStaticMesh() && Part->GetStaticMesh()->GetName()==TEXT("SM_FG_Nest"))SlateFinish(Part);
            }
        }
    }
