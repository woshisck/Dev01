    // The main campaign uses the original Night Court level. Only explicit
    // compact or classic replays retain the old gallery presentation.
    struct FDuskPlan
    {
        const TCHAR* Floor;
        const TCHAR* Name;
        int Palette;       // blue stone, violet court or star-blue keep
        int Lantern;       // bay on the north elevation, -1 if there isn't one
        bool Lit;
    };
    static const FDuskPlan& Interior(int I)
    {
        static constexpr FDuskPlan PlanByCell[Count]={
            {TEXT("Hatch"),   TEXT("北门室"),  0,2,false},
            {TEXT("Fangs"),   TEXT("穿堂"),    0,0,true},
            {TEXT("Library"), TEXT("锁书阁"),  1,-1,true},
            {TEXT("Heart"),   TEXT("内厅"),    0,2,true},
            {TEXT("Turn"),    TEXT("折廊"),    0,2,true},
            {TEXT("Beast"),   TEXT("缚兽牢庭"),2,-1,true},
            {TEXT("Race"),    TEXT("直廊"),    0,0,true},
            {TEXT("King"),    TEXT("王座之间"),1,-1,true},
            {TEXT("Reap"),    TEXT("横厅"),    0,0,true},
            {TEXT("Fangs"),   TEXT("穿堂"),    0,2,true},
            {TEXT("Beast"),   TEXT("缚兽牢庭"),2,-1,true},
            {TEXT("Heart"),   TEXT("内厅"),    0,1,true}};
        check(I>=0 && I<Count);
        if(!Court::Active())return PlanByCell[I];
        static constexpr FDuskPlan Plates[Count]={
            {TEXT("Hatch"),TEXT("北门室"),0,2,true},{TEXT("Fangs"),TEXT("穿堂"),0,0,true},
            {TEXT("Library"),TEXT("锁书阁"),1,-1,true},{TEXT("West"),TEXT("西折廊"),0,1,true},
            {TEXT("Turn"),TEXT("折廊"),0,2,true},{TEXT("Reap"),TEXT("横厅"),0,0,true},
            {TEXT("Heart"),TEXT("内厅"),0,1,true},{TEXT("King"),TEXT("王座之间"),1,-1,true},
            {TEXT("Beast"),TEXT("缚兽牢庭"),2,-1,true},{TEXT("Fork"),TEXT("分岔廊"),0,1,true},
            {TEXT("Race"),TEXT("直廊"),0,0,true},{TEXT("Kennel"),TEXT("兽门廊"),0,1,true}};
        return Plates[I];
    }
    struct FInterior
    {
        USceneComponent *Portal[4]{},*Lantern=nullptr,*Study=nullptr;
        UStaticMeshComponent *Pendants[2]{};
        UStaticMeshComponent *Glass=nullptr;
        TArray<UStaticMeshComponent*,TInlineAllocator<48>> Masonry;
        double LightX=0.;
        int Previous=-1;
        UPointLightComponent* KeyLight=nullptr;
    };
    FInterior Interiors[Count];
    bool Dusk=false;
    TMap<FString,TStrongObjectPtr<UStaticMesh>> DuskAssets;
    bool ReadDusk()
    {
        const TCHAR* Cmd=FCommandLine::Get();
        if(OldGallery || FParse::Param(Cmd,TEXT("VesperClassic")) ||
            FParse::Param(Cmd,TEXT("SlateRooms")) || FParse::Param(Cmd,TEXT("CastleWatch")) ||
            FParse::Param(Cmd,TEXT("RavenGelPractice")) ||
            (!Fusion() && !FParse::Param(Cmd,TEXT("DuskRooms"))))return false;
        // Resolve the complete kit before touching any room. A workspace with
        // code but no art can still play the previous defence map.
        const TCHAR* Names[]={
            TEXT("FloorHatch"),TEXT("FloorFangs"),TEXT("FloorLibrary"),TEXT("FloorHeart"),
            TEXT("FloorTurn"),TEXT("FloorBeast"),TEXT("FloorRace"),TEXT("FloorKing"),TEXT("FloorReap"),
            TEXT("Arch"),TEXT("ArchWall"),TEXT("Blind"),TEXT("BlindWall"),TEXT("Column"),
            TEXT("Tracery"),TEXT("TraceryWall"),TEXT("Glass"),TEXT("Grill"),
            TEXT("Lamp"),TEXT("Dais"),TEXT("Carpet"),TEXT("Crown"),TEXT("Valance"),TEXT("Candles"),
            TEXT("Shelves"),TEXT("Folio"),TEXT("Ring"),TEXT("Bars"),TEXT("Anchors"),
            TEXT("Axe"),TEXT("Pivot"),TEXT("Prayer"),TEXT("Harbour"),TEXT("Pennant"),TEXT("Vigil")};
        TSet<UMaterialInterface*> Ready;
        for(const TCHAR* Name:Names)
        {
            const FString Path=FString::Printf(TEXT("/Game/Building/HarborKit/Dusk/SM_DK_%s.SM_DK_%s"),Name,Name);
            auto* Model=LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn);
            auto* Finish=Model?Model->GetMaterial(0):nullptr;
            if(!Finish || !Finish->GetName().StartsWith(TEXT("M_DK_")))
            {
                UE_LOG(LogGuildTrial,Warning,TEXT("Dusk | incomplete kit at %s | using Vesper"),Name);
                DuskAssets.Empty();return false;
            }
            if(!Ready.Contains(Finish)){Finish->EnsureIsComplete();Ready.Add(Finish);}
            DuskAssets.Add(FString(Name),TStrongObjectPtr<UStaticMesh>(Model));
        }
        UE_LOG(LogGuildTrial,Display,TEXT("Dusk | loaded %d meshes, %d surfaces | Vesper 12 rooms, 17 shared crossings"),DuskAssets.Num(),Ready.Num());
        return true;
    }
    UStaticMeshComponent* DuskPart(USceneComponent* Parent,const TCHAR* Name,FVector At={},
        double Yaw=0.,FVector Scale=FVector::OneVector,int Palette=0,bool CastShadow=true)
    {
        UStaticMeshComponent* Mesh=NewObject<UStaticMeshComponent>(Actor);
        Mesh->SetupAttachment(Parent);
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetStaticMesh(DuskAssets.FindChecked(FString(Name)).Get());
        Mesh->SetRelativeTransform(FTransform(FRotator(0.,Yaw,0.),At,Scale));
        Mesh->SetCastShadow(CastShadow);
        Mesh->SetLightingChannels(false,false,true);
        Mesh->SetCustomPrimitiveDataFloat(4,float(Palette));
        Mesh->RegisterComponent();
        return Mesh;
    }
    // Keep the old thresholds, leaves, bridges and independent doors. Only the
    // old facing meshes leave the frame. SetVisibility still controls room cuts.
    void DuskElevation(int I,int D)
    {
        auto& Room=Chambers[I];auto& SetPiece=Interiors[I];
        const auto& Design=Interior(I);
        auto* Line=Room.Wall[D];
        const bool Along=(D%2)==0;
        const int NextRoom=Vault::Peer(I,D);
        const bool Entry=I==Gate && D==0;
        const bool Door=NextRoom>=0 || Entry;
        TArray<USceneComponent*> Existing;
        Line->GetChildrenComponents(false,Existing);
        for(auto* Item:Existing)
        {
            auto* Shell=Cast<UStaticMeshComponent>(Item);
            if(Item==Room.Leaf[D] || !Shell)continue;
            if(Entry && Shell->GetStaticMesh() && Shell->GetStaticMesh()->GetName()==TEXT("SM_FG_VHall"))
                Shell->SetRelativeScale3D({1.,1.,.89});
            else Shell->SetHiddenInGame(true);
        }
        if(D==0 && Room.Return[D])Room.Return[D]->SetRelativeScale3D({1.,1.,.88});
        const double Yaw=90.*D;
        const V2 Sill=Vault::Sill(I,D).GetRotated(-Yaw);
        const int Opening=!Door?-1:Sill.X<-100.?0:Sill.X>100.?2:1;
        double Ends[]={-412.5,-131.25,131.25,412.5};
        if(!Along)
        {
            Ends[0]=-212.5;Ends[3]=212.5;
            Ends[1]=Sill.X-114.;Ends[2]=Sill.X+114.;
        }
        else if(Opening==0)Ends[1]=2.*Sill.X-Ends[0];
        else if(Opening==2)Ends[2]=2.*Sill.X-Ends[3];
        auto* Face=Group(XYZ(V2(0.,Sill.Y).GetRotated(Yaw)),Line);
        Face->SetRelativeRotation(FRotator(0.,Yaw,0.));
        auto Bay=[&](USceneComponent* On,const TCHAR* Part,FVector Where,FVector Stretch)
        {
            auto* Mesh=DuskPart(On,Part,Where,0.,Stretch,Design.Palette);
            SetPiece.Masonry.Add(Mesh);
            return Mesh;
        };
        for(int K=0;K<3;++K)
        {
            const double Mid=(Ends[K]+Ends[K+1])*.5;
            const bool Passage=K==Opening;
            const bool Port=D==0 && K==Design.Lantern && !Passage;
            const bool Pane=!Passage && !Port && Along &&
                (Design.Palette?K==1:((K==0 && I%3==0) || (K==2 && I%3==2)));
            const FVector Size((Ends[K+1]-Ends[K])*.0025,.58,.565);
            auto* Surface=Face;
            if(Passage && !Entry)Surface=SetPiece.Portal[D]=Group({},Face);
            Bay(Surface,Passage || Port?TEXT("ArchWall"):Pane?TEXT("TraceryWall"):TEXT("BlindWall"),{Mid,0.,0.},Size);
            Bay(Surface,Passage || Port?TEXT("Arch"):Pane?TEXT("Tracery"):TEXT("Blind"),{Mid,0.,0.},Size);
            if(Port)
            {
                SetPiece.LightX=Mid*.01;
                SetPiece.Glass=Bay(Surface,TEXT("Glass"),{Mid,6.,0.},Size);
                Bay(Surface,TEXT("Grill"),{Mid,27.,0.},Size*FVector(1.12,.96,1.02));
                SetPiece.Lantern=Group({Mid,33.,162.},Surface);
                Lamp(SetPiece.Lantern,{0.,49.,-22.},{.082f,.82f,.52f},1.28f,211.f);
            }
            if(Entry)
            {
                Bay(Surface,TEXT("Grill"),{Mid,25.,0.},Size*FVector(1.08,.96,1.04));
                Lamp(Surface,{Mid,-22.,135.},{.09f,.55f,.72f},4.4f,203.f);
            }
            if(D==0 && !Passage && !Port && !Pane)
            {
                if((I==6 || I==8 || I==1 || I==9) && K!=1)
                    Bay(Face,I==8?TEXT("Pennant"):TEXT("Vigil"),{Mid,3.,0.},Size);
                else if(I!=2 && I!=Dais && K==1)
                    Bay(Face,TEXT("Prayer"),{Mid,5.,36.},FVector(.58));
            }
            if(K>0)Bay(Face,TEXT("Column"),{Ends[K],0.,0.},{.53,.53,.565});
        }
        for(int SideIndex:{0,3})
            Bay(Face,TEXT("Column"),{Ends[SideIndex],0.,0.},{.55,.55,.565});
    }

    #include "GuildTrial/Dusk/Assembly.inl"
    void BuildDusk()
    {
        if(Court::Active()){BuildNative();return;}
        Dusk=ReadDusk();
        if(!Dusk)return;
        for(int I=0;I<Count;++I)
        {
            auto& V=Chambers[I];auto& InteriorState=Interiors[I];
            const auto& Design=Interior(I);
            auto& T=Tile[I];
            // Never touch a pending study's asset. Only redirect these gameplay instances.
            for(int D=0;D<4;++D)DuskElevation(I,D);
            TArray<USceneComponent*> Under;
            T.Clear->GetChildrenComponents(false,Under);
            for(auto* K:Under)if(K!=V.Surface && Cast<UStaticMeshComponent>(K))K->SetHiddenInGame(true);
            if(V.Winch)V.Winch->SetHiddenInGame(true);
            for(auto* Child:Under)if(auto* L=Cast<UPointLightComponent>(Child))L->SetIntensity(0.f);
            if(V.Pen)V.Pen->SetHiddenInGame(true);
            if(V.Armory)V.Armory->SetHiddenInGame(true);
            if(V.Beam)V.Beam->SetHiddenInGame(true);
            V.Surface->SetStaticMesh(DuskAssets.FindChecked(FString(TEXT("Floor"))+Design.Floor).Get());
            V.Surface->SetCustomPrimitiveDataFloat(4,float(Design.Palette));
            V.Surface->SetCustomPrimitiveDataFloat(6,float(InteriorState.LightX));
            auto Furniture=[&](USceneComponent* Parent,const TCHAR* Key,FVector At={},FVector Size=FVector::OneVector)
            {
                return DuskPart(Parent,Key,At,0.,Size,Design.Palette);
            };
            if(I==Dais)
            {
                Furniture(T.Clear,TEXT("Dais"));
                Furniture(T.Clear,TEXT("Crown"));
                Furniture(T.Clear,TEXT("Carpet"));
                Furniture(V.Wall[0],TEXT("Valance"));
                for(double X:{-30.5,203.5})
                {
                    Furniture(T.Clear,TEXT("Candles"),{X,6.,0.});
                    Lamp(T.Clear,{X,7.,119.},{1.f,.44f,.19f},2.7f,150.f);
                }
            }
            if(I==Gate)Furniture(T.Clear,TEXT("Harbour"),{0.,-212.5,0.},FVector(.65));
            if(I==2)
            {
                InteriorState.Study=Group({0.,-212.5,0.},V.Wall[0]);
                Furniture(InteriorState.Study,TEXT("Shelves"),{0.,23.,.4});
                Furniture(T.Clear,TEXT("Folio"));
            }
            if(Design.Palette==2)
            {
                // No permanent bars in the walking lane. The ironwork is fitted
                // when a captured-hero cage is actually bought and placed.
                Furniture(T.Clear,TEXT("Ring"));
            }
            if(Design.Palette>0)
            {
                // Hang the two lamps from the cutaway itself. The rig and the
                // bookcase are on the same wall, so rotation never leaves a
                // floating lamp in the walking area. Only its light switches.
                const bool Royal=Design.Palette==1;
                InteriorState.Lantern=Group({},V.Wall[0]);
                for(int K=0;K<2;++K)
                {
                    const double X=(K?1.:-1.)*(I==Dais?167.:Royal?138.:202.)+(I==Dais?86.5:0.);
                    const FVector Hook(X,-130.,371.);
                    auto* Pendant=Furniture(V.Wall[0],TEXT("Lamp"),Hook);
                    InteriorState.Pendants[K]=Pendant;
                    Lamp(InteriorState.Lantern,Hook-FVector(0.,0.,119.),
                        Royal?FLinearColor(1.f,.54f,.29f):FLinearColor(.39f,.66f,.94f),
                        Royal?5.4f:3.7f,259.f);
                }
            }
            // These are the diorama's own two coloured bounces. Leave the inn,
            // actor lamps, flame emitters and all ambient settings untouched.
            TArray<USceneComponent*> Direct;
            V.Node->GetChildrenComponents(false,Direct);
            for(auto* Child:Direct)if(auto* L=Cast<UPointLightComponent>(Child))L->SetIntensity(0.f);
            // Enough reflected light to read sealed thresholds and loose masonry.
            // A ruin cannot borrow the repaired room's lamps or projected pattern.
            if(T.Debris)Lamp(T.Debris,{28.,-27.,234.},{.53f,.61f,.72f},4.3f,459.f);
            const bool Violet=Design.Palette==1,Star=Design.Palette==2;
            const auto High=Violet?FLinearColor(.76f,.48f,.93f):Star?
                FLinearColor(.32f,.52f,1.f):FLinearColor(.13f,.45f,.83f);
            const auto Bounce=Violet?FLinearColor(.94f,.48f,.35f):Star?
                FLinearColor(.29f,.51f,.92f):FLinearColor(.15f,.39f,.76f);
            auto* KeyLight=InteriorState.KeyLight=NewObject<UPointLightComponent>(Actor);
            KeyLight->SetupAttachment(T.Clear);
            KeyLight->SetMobility(EComponentMobility::Movable);
            KeyLight->SetRelativeLocation({-115.,-50.,293.});
            KeyLight->SetLightColor(High);
            KeyLight->SetIntensityUnits(ELightUnits::Candelas);
            KeyLight->SetIntensity(Violet?20.f:Star?18.f:16.5f);
            KeyLight->SetSourceRadius(39.f);
            KeyLight->SetAttenuationRadius(614.f);
            KeyLight->SetCastShadows(false);
            KeyLight->RegisterComponent();
            Lamp(T.Clear,{246.,42.,196.},Bounce,Violet?9.7f:8.f,403.f);
            Lamp(T.Clear,{-325.,-93.,125.},Violet||Star?FLinearColor(.98f,.49f,.21f):FLinearColor(.45f,.57f,1.f),2.1f,192.f);
            // Channel 2 is reserved for the roofed cutaway. The TideLane sun
            // cannot pour through the section. The same local lights still
            // reach the travelling party on channel 0.
            TArray<USceneComponent*> Parts;
            V.Node->GetChildrenComponents(true,Parts);
            for(auto* Child:Parts)
            {
                if(auto* Stone=Cast<UStaticMeshComponent>(Child))
                {
                    Stone->SetLightingChannels(false,false,true);
                    if(UStaticMesh* Shape=Stone->GetStaticMesh())
                    {
                        const FName Kind=Shape->GetFName();
                        if(Kind==TEXT("SM_FG_VFang") || Kind==TEXT("SM_FG_VJaw"))Stone->SetCastShadow(true);
                    }
                }
                if(auto* Source=Cast<UPointLightComponent>(Child))
                    Source->SetLightingChannels(true,false,true);
            }
        }
    }
    // LampOverride is only for the isolated light test. Zero keeps all the lantern
    // ironwork but switches both the light and its patterned transmission off.
    int LampOverride=-1;
    bool PigmentView=false;
    void DuskState(const FRun& S)
    {
        if(Court::Active()){UpdateNative(S);return;}
        if(!Dusk || S.Inn())return;
        const bool Audience=S.Beat==EBeat::Audience;
        const int Focused=Audience?Dais:S.RoomView;
        for(int I=0;I<Count;++I)
        {
            if(Focused>=0 && Focused!=I)continue;
            auto& H=Interiors[I];const auto& R=Interior(I);
            auto& V=Chambers[I];
            const bool Built=S.Data.Open(I);
            if(H.KeyLight)H.KeyLight->SetCastShadows(Built && Focused==I);
            for(int D=0;D<4;++D)if(H.Portal[D] && V.Wall[D]->IsVisible())
            {
                const int Peer=Vault::Peer(I,D);
                const bool Open=Built && Peer>=0 && S.Data.Open(Peer);
                Show(H.Portal[D],!Open || (Focused>=0 && !S.Combat()));
            }
            const bool North=V.Wall[0]->IsVisible();
            if(H.Study)Show(H.Study,North && Built);
            // The gate area, the projecting pane and the standing light use
            // the exact same visibility as the corresponding cutaway wall.
            const bool Bright=H.Lantern && North && Built && (LampOverride<0?R.Lit:LampOverride>0);
            if(H.Lantern)Show(H.Lantern,Bright);
            for(auto* Pendant:H.Pendants)if(Pendant)Show(Pendant,North && Built);
            const int State=int(Built)+2*int(Bright)+4*int(PigmentView);
            if(State!=H.Previous)
            {
                H.Previous=State;
                V.Surface->SetCustomPrimitiveDataFloat(5,float(Bright));
                if(H.Glass)H.Glass->SetCustomPrimitiveDataFloat(5,float(Bright));
                for(auto* Pendant:H.Pendants)if(Pendant)Pendant->SetCustomPrimitiveDataFloat(5,float(Bright));
                for(auto* PartMesh:H.Masonry)PartMesh->SetCustomPrimitiveDataFloat(0,float(!Built));
                TArray<USceneComponent*> All;
                V.Node->GetChildrenComponents(true,All);
                for(auto* Component:All)if(auto* Mesh=Cast<UStaticMeshComponent>(Component))
                {
                    UStaticMesh* Shape=Mesh->GetStaticMesh();
                    if(Shape && Shape->GetName().StartsWith(TEXT("SM_DK_")))
                        Mesh->SetCustomPrimitiveDataFloat(7,float(PigmentView));
                }
            }
        }
    }
