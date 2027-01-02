    // Native UE meshes share the layout's centimetre grid. The camera and actors can
    // orbit the whole room; only the foreground walls are cut away.
    USceneComponent *EastWall=nullptr,*WestWall=nullptr,*SideHalls[2]{},*OuterFacades[2]{};
    USceneComponent *CellarSet=nullptr,*StairCase=nullptr,*LeafFront=nullptr,*Vaults=nullptr;
    USceneComponent *Machines[4]{},*Foreman=nullptr,*Mallet=nullptr,*Porter=nullptr;
    USceneComponent *Worktops[4]{},*Closures[4]{},*LeftCasement=nullptr,*RightCasement=nullptr;
    UStaticMeshComponent* Pennants[2]{};
    UStaticMeshComponent* KitchenCasks=nullptr;
    UMaterialInstanceDynamic* WorkshopBoards=nullptr;
    float LastKit[4]={-2,-2,-2,-2};
    double DoorAngle=0.;
    UPointLightComponent* SealLight=nullptr;
    TArray<TWeakObjectPtr<AActor>> DistrictLights;
    bool InSunlight=false;
    TOptional<FPostProcessSettings> OutsideLook;

    UStaticMeshComponent* Joinery(USceneComponent* Parent,const TCHAR* Id,bool Shadows=true,FVector Offset={})
    {
        const TCHAR* Kit=FCString::Strncmp(Id,TEXT("Wing"),4)==0?TEXT("NightRavenWings"):TEXT("NightRaven");
        const bool LivingBowl=StoryCast && FCString::Strcmp(Id,TEXT("WingTonics"))==0;
        const FString Path=LivingBowl?TEXT("/Game/Building/HarborKit/RavenActors/SM_NR_Nursery.SM_NR_Nursery"):
            FString::Printf(TEXT("/Game/Building/HarborKit/%s/SM_NR_%s.SM_NR_%s"),Kit,Id,Id);
        UStaticMesh* Mesh=LoadObject<UStaticMesh>(nullptr,*Path);
        if(!Mesh){UE_LOG(LogGuildTrial,Error,TEXT("Night Raven missing %s"),*Path);return nullptr;}
        auto* M=NewObject<UStaticMeshComponent>(Actor);
        M->SetupAttachment(Parent);
        M->SetRelativeLocation(Offset);
        M->SetMobility(EComponentMobility::Movable);
        M->SetStaticMesh(Mesh);
        M->SetCanEverAffectNavigation(false);
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetCastShadow(Shadows);
        if(CellarSet && (Parent==CellarSet || Parent->IsAttachedTo(CellarSet)))M->SetLightingChannels(false,true,false);
        M->RegisterComponent();
        return M;
    }
#include "GuildTrial/NRBakery.inl"
    void SunRoom()
    {
        auto* Sun=NewObject<UDirectionalLightComponent>(Actor);
        Sun->SetupAttachment(Inn);
        Sun->SetMobility(EComponentMobility::Movable);
        Sun->SetRelativeRotation(FRotator(-41.67,149.28,0));
        Sun->SetLightColor(FLinearColor::FromSRGBColor(FColor(255,234,208)));
        Sun->SetLightSourceAngle(2.25f);
        Sun->SetIntensity(6.f);
        Sun->SetCastShadows(true);
        Sun->RegisterComponent();
        auto* WindowSun=NewObject<UDirectionalLightComponent>(Actor);
        WindowSun->SetupAttachment(CellarSet);WindowSun->SetMobility(EComponentMobility::Movable);
        WindowSun->SetRelativeRotation(FRotator(-41.324,151.541,0));
        WindowSun->SetLightColor(FLinearColor::FromSRGBColor(FColor(255,225,189)));
        WindowSun->SetLightSourceAngle(0.74f);WindowSun->SetIntensity(5.03f);
        WindowSun->SetCastShadows(true);WindowSun->SetLightingChannels(false,true,false);WindowSun->RegisterComponent();
        auto Glow=[this](FVector At,FColor Color,double Candela,double Reach,double Radius,USceneComponent* Parent=nullptr)
        {
            auto* L=NewObject<UPointLightComponent>(Actor);
            L->SetupAttachment(Parent?Parent:Inn);
            L->SetMobility(EComponentMobility::Movable);
            L->SetRelativeLocation(At);
            L->SetLightColor(FLinearColor::FromSRGBColor(Color));
            L->SetIntensityUnits(ELightUnits::Candelas);
            L->SetIntensity(Candela);
            L->SetSourceRadius(Radius);
            L->SetAttenuationRadius(Reach);
            L->SetCastShadows(false);
            // Both practicals travel with the baker's bench. The fire sits behind
            // the arch. One high, off-axis light casts the moving workpiece shadow.
            if(BakerIdle && Parent && Parent==Worktops[0])
            {
                if(At.Z>200.)
                {
                    L->SetRelativeLocation({-558.,-424.,314.});
                    L->SetLightColor(FLinearColor::FromSRGBColor(FColor(255,237,210)));
                    L->SetIntensity(23.f);
                    L->SetAttenuationRadius(536.f);
                    L->SetSourceRadius(31.f);
                    L->SetCastShadows(true);
                    L->SetShadowBias(.32f);
                    L->SetShadowSlopeBias(.31f);
                    L->ContactShadowLengthInWS=true;
                    L->ContactShadowLength=13.f;
                    L->ContactShadowCastingIntensity=.82f;
                }
                else
                {
                    L->SetRelativeLocation({-793.,-406.,159.});
                    L->SetIntensity(10.4f);
                    L->SetSourceRadius(24.f);
                    L->SetAttenuationRadius(288.f);
                }
            }
            if(Parent && (Parent==CellarSet || Parent->IsAttachedTo(CellarSet)))L->SetLightingChannels(false,true,false);
            L->RegisterComponent();
            return L;
        };
        auto* Hall=Inn;
        auto* Rear=BackWall;
        auto* East=EastWall;
        auto* West=WestWall;
        auto* Extra0=SideHalls[0];
        auto* Extra1=SideHalls[1];
        auto* Outer0=OuterFacades[0];
        auto* Outer1=OuterFacades[1];
        auto* Left=Bench[0];
        auto* Right=Bench[1];
        auto* Bar=Bench[2];
        auto* Smith=HammerHead;
        auto* Lower=CellarSet;
        auto* Porch=StairCase;
        auto* Shutter=LeafFront;
        auto* Vault=Vaults;
        auto* LeftSill=LeftCasement;auto* RightSill=RightCasement;
        auto* Closed0=Closures[0];auto* Closed1=Closures[1];
        auto* Closed2=Closures[2];auto* Closed3=Closures[3];
        auto* Bench0=Worktops[0];auto* Bench1=Worktops[1];
        auto* Bench2=Worktops[2];auto* Bench3=Worktops[3];
        auto* Device0=Machines[0];auto* Device1=Machines[1];
        auto* Device2=Machines[2];auto* Device3=Machines[3];
        MountBakery();
        auto Fit=[this](USceneComponent* Parent,const TCHAR* Id,FVector Offset,FVector Size,bool Casts)
        {
            if(BakerIdle && (Parent==Worktops[0] || Parent==Machines[0]) && IsR01BakingPart(Id))return;
            if(Parent==HammerHead || Parent==LeafFront)Offset-=Parent->GetRelativeLocation();
            // The shared trial's blue backdrop is at -283 cm. Keep the black
            // mask between it and the underside of the cellar (-253.55 cm).
            if(!FCString::Strcmp(Id,TEXT("WingSurround")))Offset.Z+=55.;
            auto* Part=Joinery(Parent,Id,Casts,Offset);
            if(!Part)return;
            Part->SetRelativeScale3D(Size);
            const bool IsDeck=!FCString::Strcmp(Id,TEXT("WingDeck"));
#if WITH_EDITOR
            // The practice launcher goes directly into this room. Resolve
            // new material shader maps before taking the first playable frame.
            if((IsDeck || !FCString::Strcmp(Id,TEXT("Floor")) || !FCString::Strcmp(Id,TEXT("WingGlass"))) && Part->GetMaterial(0))
                Part->GetMaterial(0)->EnsureIsComplete();
#endif
            if(IsDeck)WorkshopBoards=Part->CreateDynamicMaterialInstance(0);
            if(!FCString::Strcmp(Id,TEXT("WingBakerPennant")))Pennants[0]=Part;
            if(!FCString::Strcmp(Id,TEXT("WingSmithPennant")))Pennants[1]=Part;
            if(!FCString::Strcmp(Id,TEXT("Shade")) || !FCString::Strcmp(Id,TEXT("WingLightwell")))
            {
                Part->SetRenderInMainPass(false);
                Part->SetRenderInDepthPass(false);
                Part->bCastShadowAsTwoSided=true;
            }
        };
#include "GuildTrial/InnPieces.inl"
        // The trader is present only in the playable scene.
        Glow({586,367,297},{255,215,161},12,428,84);
    }
    void FrameInn(const FRun& S,double Orbit,UCameraComponent& Lens)
    {
        if(Court::Active() && Dusk && S.Inn())GradeCourt(S,Lens);
        if(S.Inn()!=InSunlight)
        {
            InSunlight=S.Inn();
            Seal->SetHiddenInGame(InSunlight && !S.Chapter(),true);
            auto& Grade=Lens.PostProcessSettings;
            if(InSunlight)
            {
                OutsideLook.Emplace(Grade);
                Grade.bOverride_AutoExposureBias=true;Grade.AutoExposureBias=0.f;
                Grade.bOverride_VignetteIntensity=true;Grade.VignetteIntensity=.49f;
                Grade.bOverride_BloomIntensity=true;Grade.BloomIntensity=.68f;
                Grade.bOverride_LensFlareIntensity=true;Grade.LensFlareIntensity=0.f;
                Grade.bOverride_ColorSaturation=true;Grade.ColorSaturation=FVector4(1,1,1,.925);
                Grade.bOverride_ColorOffset=true;Grade.ColorOffset=FVector4(0,0,0,0);
                auto ShadeDistrict=[this](AActor* Light)
                {
                    if(!Light->IsHidden()){DistrictLights.Add(Light);Light->SetActorHiddenInGame(true);}
                };
                for(TActorIterator<ADirectionalLight> It(World);It;++It)ShadeDistrict(*It);
                for(TActorIterator<ASkyLight> It(World);It;++It)ShadeDistrict(*It);
            }
            else
            {
                for(auto& Light:DistrictLights)if(Light.IsValid())Light->SetActorHiddenInGame(false);
                DistrictLights.Reset();
                Grade=OutsideLook.GetValue();
                OutsideLook.Reset();
            }
        }
        if(!InSunlight){if(Court::Active() && Dusk)GradeCourt(S,Lens);return;}
        const double Angle=FMath::DegreesToRadians(Orbit);
        Show(Vaults,FMath::Cos(Angle)>-.28);
        Show(LeftCasement,FMath::Sin(Angle)<.35);
        Show(RightCasement,FMath::Sin(Angle)>-.35);
        for(int I=0;I<4;++I)
        {
            const auto& Layout=S.Data.Shops;
            const bool BuildingHere=I==S.CrewJob;
            const int Site=Layout.SiteOf(I);
            const auto& Bay=Layout.Sites[I];
            Show(Closures[I],!Bay.Open);
            if(WorkshopBoards)
            {
                // M_NR_Deck uses the low two bits for orientation and two
                // presence flags. The fraction fades in the builder's work.
                static const FName Slots[]={TEXT("Bay0"),TEXT("Bay1"),TEXT("Bay2"),TEXT("Bay3")};
                float Code=S.Formal() && I==1?0.f:!Bay.Open?-1.f:Bay.Empty()?0.f:float(Bay.Trade()+(Bay.Bench>=0?4:0)+(Bay.Machine>=0?8:0));
                if(S.CrewJob>=0 && S.CrewJob==Bay.Bench)Code+=FMath::Clamp(float(S.Built),0.f,.997f);
                if(LastKit[I]!=Code)
                {
                    WorkshopBoards->SetScalarParameterValue(Slots[I],Code);
                    LastKit[I]=Code;
                }
            }
            if(Site>=0)
            {
                // Each workshop is built in the same grid. Mirroring keeps
                // chimneys on exterior walls and the service aisles clear.
                const double Flip=(Site<2)==(I<2)?1.:-1.;
                const auto Origin=XYZ(Atelier::Move(I,Site,V2::ZeroVector));
                Worktops[I]->SetRelativeLocation(Origin);
                Worktops[I]->SetRelativeScale3D({Flip,1,1});
                // Front wall has a low cornice. Hang the banner below its
                // cap while keeping its horizontal anchor beside the shelf.
                if((I&1)==0 && Pennants[I/2])Pennants[I/2]->SetRelativeScale3D({1,1,(Site&1)?.56:1.});
                Machines[I]->SetRelativeLocation(Origin);
                Machines[I]->SetRelativeScale3D({Flip,1.,BuildingHere?.1+.9*S.Built:1.});
            }
            Show(Worktops[I],Layout.Find(I)>=0 && (!S.Formal() || I!=1));
            Show(Machines[I],S.Formal()?I==3:Layout.Find(I+4)>=0 || BuildingHere);
        }
        // Keep the tutorial's full-size brewery exactly where it was. The
        // formal kitchen adds a copy of the authored cask rack beside the
        // bread counter. Its old bay is reserved for the next workshop.
        if(S.Formal() && !KitchenCasks)
        {
            constexpr double Size=.66;
            const V2 RackOrigin=Charter::Casks()-V2(-399.,124.)*Size;
            KitchenCasks=Joinery(CellarSet,TEXT("WingLedger"),true,XYZ(RackOrigin));
            if(KitchenCasks)KitchenCasks->SetRelativeScale3D({Size,Size,.71});
        }
        Show(KitchenCasks,S.Formal());
        RefreshBread(S);
        // The same brass hinge is visible from either end of the stairwell.
        const double Target=(S.AtDoor() || S.DoorOpen)?92.:0.;
        DoorAngle=FMath::FInterpConstantTo(DoorAngle,Target,double(World->GetDeltaSeconds()),515.);
        LeafFront->SetRelativeRotation(FRotator(0,DoorAngle,0));
        Show(StairCase,true);Show(LeafFront,true);
        Show(EastWall,FMath::Sin(Angle)>-.35);
        Show(WestWall,FMath::Sin(Angle)<.35);
        for(int I=0;I<2;++I)
        {
            const bool Open=S.Data.HasWing(I);
            Show(SideHalls[I],Open);
            Show(OuterFacades[I],Open && FMath::Cos(Angle)>-.37);
            auto* Outer=I?EastWall:WestWall;
            Outer->SetRelativeLocation({Open?(I?560.:-560.):0.,0,0});
        }
        // The copper inlay stays in the floor even when the gate is inactive.
        SealLight->SetIntensity(S.Seal()?float(1.1+.48*FMath::Sin(S.Time*3.)):.4f);
    }
    void BuildInn()
    {
        BackWall=Group({},Inn);
        EastWall=Group({},Inn);
        WestWall=Group({},Inn);
        for(int I=0;I<2;++I)
        {
            SideHalls[I]=Group({},Inn);
            OuterFacades[I]=Group({},Inn);
        }
        for(auto& TableGroup:Bench)TableGroup=Group({},Inn);
        CellarSet=Group(XYZ(CellarOffset,CellarZ),Inn);
        Vaults=Group({},CellarSet);
        StairCase=Group({},Inn);LeafFront=Group({147,622,-9},Inn);
        for(auto& Device:Machines)Device=Group({},CellarSet);
        for(auto& Worktop:Worktops)Worktop=Group({},CellarSet);
        for(auto& Closure:Closures)Closure=Group({},CellarSet);
        LeftCasement=Group({},CellarSet);RightCasement=Group({},CellarSet);
        HammerHead=Group({568,-273,143},Worktops[2]);
        // The smith stays with the equipment. Opening the door lets the
        // smaller porter carry supplies directly down the service stairs.
        Foreman=Group({},CellarSet);
        Joinery(Foreman,TEXT("WingCrew"));
        Mallet=Group({34.9,22.4,74.6},Foreman);
        Joinery(Mallet,TEXT("WingMallet"));
        Show(Foreman,false);
        Porter=Group({},Inn);
        if(auto* Helper=Joinery(Porter,TEXT("WingCrew")))Helper->SetLightingChannels(true,true,false);
        Piece(Porter,Wood,{0,49,55},{94,54,62});
        for(double Strap:{-1.,1.})Piece(Porter,Gold,{Strap*30.,49,55},{7,57,65});
        for(double Z:{29.,81.})Piece(Porter,Oak,{0,49,Z},{98,58,9});
        Piece(Porter,Teal,{0,79,58},{22,6,22},Cube,FRotator(45.,0,0));
        Show(Porter,false);
        SunRoom();
        UE_LOG(LogGuildTrial,Display,TEXT("Night Raven | GuildFusion dining and private workshops ready"));
    }
