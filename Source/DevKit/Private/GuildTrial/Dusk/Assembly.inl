    // The level is a read-only placement template. No streaming, second world
    // tick, camera director, gameplay actor, import or model resizing is used.
    struct FCourtEye
    {
        FVector Location=FVector::ZeroVector;
        FRotator Rotation=FRotator::ZeroRotator;
        float Angle=0.f,Aspect=1.f;
        FPostProcessSettings Grade;
    };
    struct FCourtPart
    {
        UStaticMeshComponent* Object=nullptr;
        int32 Mask=0,Room=-1;
        bool Accent=false,Block=false,Overview=false;
        int Index=-1;
    };
    struct FCourtLight
    {
        ULightComponent* Source=nullptr;
        float Lumens=0.f;
        int32 Mask=0,Room=-1;
        bool Accent=false;
        FName Kind;
    };
    struct FGalleryDoor
    {
        UStaticMeshComponent* GateMesh=nullptr;
        int Left=-1,Right=-1;
    };
    struct FHall
    {
        USceneComponent* Centre=nullptr;
        TArray<ULightComponent*> Keys;
        TArray<float> Output;
        TArray<UStaticMeshComponent*> Sconces;
        int Interiors=0;
        USceneComponent* Inside=nullptr;
        TArray<UStaticMeshComponent*> Walls;
    };
    USceneComponent* NightSet=nullptr;
    FCourtEye CourtEyes[9];
    TArray<FCourtPart> NativeParts;
    TArray<FCourtLight> NativeLights;
    TArray<FGalleryDoor> Openings;
    TMap<int32,UStaticMeshComponent*> SixKit;
    UStaticMeshComponent *Portcullis=nullptr,*CopperCup=nullptr,*Ironwork=nullptr,*Prongs[Count]{},*Stoves[Count][2]{};
    FHall Halls[Count];
    int32 NativeFocus=-100,NativeBuilt=-1,NativeSwitch=-2;
    bool NativeShutter=false;
    int32 NativeErrors=0,NativeDrawn=0,NativeCount=0,NativeAdditions=0;
    bool NativeInFrame=true;
    static int CourtOwner(FName Title)
    {
        static const FName Names[]={TEXT("King"),TEXT("Library"),TEXT("Beast"),TEXT("Race"),
            TEXT("Fangs"),TEXT("Hatch"),TEXT("Turn"),TEXT("Reap"),TEXT("Heart")};
        static constexpr int Which[]={Dais,2,8,10,1,Gate,4,OldTrap,NewTrap};
        for(int J=0;J<9;++J)if(Title==Names[J])return Which[J];
        return -1;
    }
    static int PlateOwner(int Room,int32 Mask,FVector Where)
    {
        if(Room>=0)return Room;
        // Exterior detailing can be shared by a pair of adjacent plates.
        double Best=1.e15;int Match=0;
        for(int I:{10,1,Gate,4,OldTrap,NewTrap})
        {
            const int Code=1<<Court::Site(I).Lens;
            if(!(Mask&(Code|(Code<<9))))continue;
            const double Dist=(V2(Where)-Court::Local(Court::Exhibition(I).Mid)).SizeSquared();
            if(Dist<Best){Best=Dist;Match=I;}
        }
        return Match;
    }
    static FVector PlateShift(int Room)
    {
        // Remove only the three display-table offsets of L_NightCourt.
        if(Room==Dais || Room==2 || Room==8)
            return XYZ(Court::Core(Room))+FVector(2700.,Room==2?3000.:Room==8?6000.:0.,0.);
        if(Court::Linear() && Room>=0)
            return XYZ(Court::Core(Room)-Court::Exhibition(Room).Mid);
        return XYZ(Court::Local({0,0}));
    }
    UStaticMeshComponent* TakeStone(UStaticMeshComponent* Sample,USceneComponent* HostNode,const FTransform& PoseLocal)
    {
        if(!Sample || !Sample->GetStaticMesh()){++NativeErrors;return nullptr;}
        auto* NewPart=NewObject<UStaticMeshComponent>(Actor);
        NewPart->SetupAttachment(HostNode);NewPart->SetMobility(EComponentMobility::Movable);
        NewPart->SetCanEverAffectNavigation(false);NewPart->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        NewPart->SetStaticMesh(Sample->GetStaticMesh());
        for(int J=0;J<Sample->GetNumOverrideMaterials();++J)NewPart->SetMaterial(J,Sample->GetMaterial(J));
        NewPart->SetCastShadow(Sample->CastShadow);
        NewPart->bCastShadowAsTwoSided=Sample->bCastShadowAsTwoSided;
        NewPart->bAffectDistanceFieldLighting=Sample->bAffectDistanceFieldLighting;
        NewPart->LightingChannels=Sample->LightingChannels;
        NewPart->SetRelativeTransform(PoseLocal);
        NewPart->RegisterComponent();
        return NewPart;
    }
    void ClearShells()
    {
        // Only the old practice controller owns these scene nodes. Preserve its
        // animation sockets, fire jets, characters, shadows and inventory events.
        TArray<USceneComponent*> Under;
        Keep->GetChildrenComponents(true,Under);
        for(auto* Object:Under)
        {
            if(Object==FocusBack || Object->IsAttachedTo(FocusBack))continue;
            bool Stay=false;
            for(const auto& T:Tile)if((T.Moss && (Object==T.Moss || Object->IsAttachedTo(T.Moss))) ||
                (T.Plumes && (Object==T.Plumes || Object->IsAttachedTo(T.Plumes)))){Stay=true;break;}
            for(auto& Soldier:Watch.Bone)if(Soldier.Pivot &&
                (Object==Soldier.Pivot || Object->IsAttachedTo(Soldier.Pivot)))Stay=true;
            if(Stay)continue;
            if(auto* OldMesh=Cast<UStaticMeshComponent>(Object))
            {
                OldMesh->SetHiddenInGame(true,false);
                OldMesh->SetCastShadow(false);
                OldMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                OldMesh->SetStaticMesh(nullptr);
            }
            if(auto* Torch=Cast<ULightComponent>(Object)){Torch->SetIntensity(0);Torch->SetHiddenInGame(true,false);}
        }
        Doors.Reset();
        for(int J=0;J<Count;++J)
        {
            auto& T=Tile[J];
            if(T.Moss)T.Moss->SetRelativeLocation(XYZ(Court::Nest(J)-Court::Point(J),1.));
        }
        // Idle staff keep their own clips and transforms. Put the root of each
        // clip in the free space marked in the original staging file.
        for(int Index:{1,2})if(auto* Pivot=Watch.Bone[Index].Pivot)
        {
            const auto Offset=Index==1?Court::Core(2)+V2(-212.,223.)-Court::Point(2)-V2(0.,-13.):
                Court::Core(OldTrap)+V2(551.,43.)-Court::Point(OldTrap)-V2(184.,-54.);
            auto* Mount=Group(XYZ(Offset),Keep);
            Pivot->AttachToComponent(Mount,FAttachmentTransformRules::KeepRelativeTransform);
        }
    }
    static bool EmptyStone(int32 Mask)
    {
        // The six interconnected rooms have a second set of view flags with
        // their demo weapons removed and all individual paving plugs seated.
        return (Mask&(7|(504<<9)))!=0;
    }
    static bool PassageCut(int Id)
    {
        // Only the demonstration end cap at the south entrance and one blind
        // flank of the exit tunnel are opened. All other trims stay intact.
        return Id==206 || Id==540 || Id==619 || Id==642 || Id==480;
    }
    void BuildNative()
    {
        UWorld* Template=LoadObject<UWorld>(nullptr,TEXT("/Game/Building/HarborKit/NightCourt/L_NightCourt.L_NightCourt"));
        if(!Template || !Template->PersistentLevel)
        {
            UE_LOG(LogGuildTrial,Error,TEXT("Night Court | missing authored level"));++NativeErrors;return;
        }
        NightSet=Group({},Root,TEXT("NightCourtCentimetres"));
        int EyeCount=0,ExpectedParts=0,ExpectedLights=0;
        for(const auto& PlateActor:Template->PersistentLevel->Actors)
        {
            AActor* SourceActor=PlateActor;
            if(!SourceActor)continue;
            const auto& Tags=SourceActor->Tags;
            if(Tags.Num()<2)continue;
            const int Id=FCString::Atoi(*Tags[1].ToString());
            if(Tags[0]==TEXT("NC_Director") && Tags.Num()>=3)
            {
                ExpectedParts=Id;ExpectedLights=FCString::Atoi(*Tags[2].ToString());
            }
            else if(Tags[0]==TEXT("NC_Lens") && Id>=0 && Id<9 && Tags.Num()>=3)
            {
                const auto* LensSource=SourceActor->FindComponentByClass<UCameraComponent>();
                if(!LensSource){++NativeErrors;continue;}
                auto& Eye=CourtEyes[Id];
                const auto Form=SourceActor->GetRootComponent()->GetRelativeTransform();
                Eye.Location=Form.GetLocation()+PlateShift(CourtOwner(Tags[2]));
                Eye.Rotation=Form.Rotator();Eye.Angle=LensSource->FieldOfView;Eye.Aspect=LensSource->AspectRatio;
                Eye.Grade=LensSource->PostProcessSettings;
                ++EyeCount;
            }
            else if(Tags[0]==TEXT("NC_Light") && Tags.Num()>=4)
            {
                auto* Field=SourceActor->FindComponentByClass<ULightComponent>();
                if(!Field){++NativeErrors;continue;}
                const int Room=CourtOwner(Tags[3]);
                auto* Copy=NewObject<ULightComponent>(Actor,Field->GetClass(),NAME_None,RF_Transient,Field);
                auto Form=SourceActor->GetRootComponent()->GetRelativeTransform();
                Form.AddToTranslation(PlateShift(Room));
                Copy->SetupAttachment(NightSet);Copy->SetMobility(EComponentMobility::Movable);
                Copy->SetRelativeTransform(Form);Copy->SetHiddenInGame(false);Copy->SetVisibility(false);Copy->RegisterComponent();
                NativeLights.Add({Copy,Field->Intensity,Id,Room,Tags[2]==TEXT("Accent"),Tags.Num()>4?Tags[4]:NAME_None});
            }
            else if(Tags[0]==TEXT("NC_Part") && Tags.Num()>=6)
            {
                auto* Sample=SourceActor->FindComponentByClass<UStaticMeshComponent>();
                if(!Sample || !Sample->GetStaticMesh()){++NativeErrors;continue;}
                const int Index=Tags.Num()>=7?FCString::Atoi(*Tags[6].ToString()):-1;
                const int Room=CourtOwner(Tags[5]);
                auto Form=Sample->GetRelativeTransform();
                Form.AddToTranslation(PlateShift(Room));
                const bool Six=Tags[5]==TEXT("Six");
                ++NativeCount;
                if(Tags[2]==TEXT("Figure"))continue; // design height gauges, replaced by the live cast
                auto* Object=TakeStone(Sample,NightSet,Form);
                if(!Object)continue;
                if(Six)SixKit.Add(Index,Object);
                if(Room==Dais && Index==157)Portcullis=Object;
                if(Room==8 && Index==169)Ironwork=Object;
                if(Room==Dais && Index==174)CopperCup=Object;
                // The study views have solid black screens in the open ends
                // of In and Out. Only those views need the blocking planes.
                const bool Screen=Six && (Index==479 || Index==481 || Index==482);
                const bool FloorPlan=EmptyStone(Id) && !(Six && PassageCut(Index)) && !Screen;
                const int32 Visible=Six && PassageCut(Index)?0:Id;
                NativeParts.Add({Object,Visible,PlateOwner(Room,Id,Form.GetLocation()),Tags[4]==TEXT("Accent"),
                    Tags[2]==TEXT("Blocker"),FloorPlan,Index});
                if(!Object->GetRelativeScale3D().Equals(Sample->GetRelativeScale3D(),.00001) ||
                   !Object->GetRelativeTransform().Equals(Form,.001) ||
                   Object->GetStaticMesh()!=Sample->GetStaticMesh())++NativeErrors;
            }
        }
        if(EyeCount!=9 || NativeCount!=ExpectedParts || NativeLights.Num()!=ExpectedLights ||
            !Portcullis || !CopperCup || !SixKit.Contains(818) || !SixKit.Contains(1093))++NativeErrors;
        UE_LOG(LogGuildTrial,Display,TEXT("Night Court | map=%s | placement=%d/%d meshes=%d | lights=%d/%d | lenses=%d | transformErrors=%d"),
               *Template->GetName(),NativeCount,ExpectedParts,NativeParts.Num(),NativeLights.Num(),ExpectedLights,EyeCount,NativeErrors);
        if(NativeErrors)
        {
            UE_LOG(LogGuildTrial,Error,TEXT("Night Court | incomplete authored level, cannot assemble"));
            NightSet->SetVisibility(false,true);return;
        }
        ClearShells();
        Dusk=true;
        auto* Backdrop=Part(NightSet,Void,{0,0,-2800},{54000.,54000.,2.});
        Backdrop->SetCastShadow(false);
        if(Court::Linear())RaiseMasonry();
        else {ConnectCourt();FindCrownStones();}
        MakeReceivers();
        UE_LOG(LogGuildTrial,Display,TEXT("Night Court | 9 original rooms | %d galleries | %d links | %d original-size kit additions | %d errors"),Court::Sites()-9,
            Openings.Num(),NativeAdditions,NativeErrors);
    }
    #include "GuildTrial/Dusk/Galleries.inl"

    void MakeReceivers()
    {
        for(int I=0;I<Count;++I)
        {
            if(!Tile[I].Embers || I==Gate || I==Dais)continue;
            // The walkable strip in the library and the beast hall runs
            // east-west. The iron bed is the original 2 x 4 m mechanism.
            const bool Narrow=I==2 || I==8;
            const V2 Centre=Court::Torch(I);
            auto* Carrier=Group(XYZ(Centre-Court::Point(I)),Tile[I].Embers);
            Carrier->SetRelativeRotation(FRotator(0.,Narrow?90.:0.,0.));
            auto Add=[&](int Id,FVector At)
            {
                auto* Raw=SixKit.FindRef(Id);
                if(!Raw){++NativeErrors;return static_cast<UStaticMeshComponent*>(nullptr);}
                return TakeStone(Raw,Carrier,FTransform(Raw->GetRelativeRotation(),At));
            };
            Add(351,{0.,0.,3.5});Add(350,{0.,0.,5.});
            Add(241,{11.5,0.,6.});
            Prongs[I]=Add(203,{0.,0.,-100.});
            for(int K=0;K<2;++K)
            {
                const double X=K?95.:-95.;
                Stoves[I][K]=TakeStone(CopperCup,Carrier,FTransform(FVector(X,-109.,37.)));
                Lamp(Carrier,{X,-93.,61.},{1.f,.27f,.056f},14.f,198.f);
            }
        }
    }
    void UpdateReceivers(const FRun& S)
    {
        for(int I=0;I<Count;++I)
        {
            if(!S.Data.Rooms[I].Fire() || !Prongs[I])continue;
            const double Hot=S.Jets[I];
            const double GateTime=FMath::Clamp(FMath::Min((1.05-Hot)/.13,Hot/.36),.0,1.);
            Prongs[I]->SetRelativeLocation({0.,0.,-100.+90.*GateTime});
            if(Hot<=0.)continue;
            V2 Aim=Court::Point(I);
            for(const auto& H:S.Heroes)if(H.Forward() && CellAt(H.At)==I){Aim=H.At;break;}
            for(const auto& Man:S.Invaders)if(Man.H.Forward() && CellAt(Man.H.At)==I){Aim=Man.H.At;break;}
            // Aim the second burst at the last actor to touch the plate,
            // including the first instants of a fall.
            for(const auto& H:S.Heroes)if(H.Present && H.Hurt>0. && CellAt(H.At)==I){Aim=H.At;break;}
            if(S.Formal() && S.Year.InBattle())
            {
                for(const auto& Fighter:S.Year.War.Units)
                {
                    if(!Fighter.Human() || Fighter.CellId!=I || (!Fighter.Alive() && Fighter.Fall<=0.))continue;
                    const V2 P=Fighter.TravelPoint(0.);
                    if(Court::Within(I,P)){Aim=P;break;}
                }
            }
            const bool Narrow=I==2 || I==8;
            const V2 Base=Court::Torch(I);
            for(int K=0;K<2;++K)
            {
                auto* Jet=Chambers[I].Sprays[K];if(!Jet)continue;
                const double X=K?95.:-95.;
                const auto LocalAim=XYZ((Aim-Base).GetRotated(Narrow?-90.:0.),68.+5.*FMath::Sin(S.Time*21.+K));
                RavenHall::AimVesperJet(Jet,X,LocalAim,.15+.93*GateTime,.18+.18*GateTime);
                const auto Current=Jet->GetRelativeTransform();
                const FTransform PlacedAt(FRotator(0.,Narrow?90.:0.,0.),XYZ(Base-Court::Point(I)));
                Jet->SetRelativeTransform(Current*PlacedAt);
            }
        }
    }
    void UpdateNative(const FRun& S)
    {
        if(!NightSet || !Dusk)return;
        if(S.Inn())
        {
            if(NativeInFrame){NightSet->SetVisibility(false,true);NativeInFrame=false;NativeFocus=-100;}
            return;
        }
        const int Spot=S.Beat==EBeat::Audience?Dais:S.RoomView;
        int Built=0;
        for(int I=0;I<Count;++I)if(S.Data.Open(I))Built|=1<<I;
        UpdateReceivers(S);
        const int DoorSchedule=Court::Linear()?S.Data.Carved():-1;
        if(NativeInFrame && NativeFocus==Spot && NativeBuilt==Built &&
            NativeSwitch==LampOverride && NativeShutter==S.Data.LibraryDrill && CarvedLinks==DoorSchedule)return;
        if(!NativeInFrame)NightSet->SetVisibility(true,true);
        NativeInFrame=true;NativeFocus=Spot;NativeBuilt=Built;NativeSwitch=LampOverride;NativeShutter=S.Data.LibraryDrill;
        NightSet->SetVisibility(true,false);
        if(Court::Linear()){ApplySchedule(S,Spot,DoorSchedule);return;}
        const int EyeIndex=Spot<0?-1:Court::Site(Spot).Lens;
        const int ViewBit=EyeIndex<0?0:1<<(EyeIndex+(EyeIndex<3?0:9));
        NativeDrawn=0;
        for(auto& Surface:NativeParts)
        {
            const bool Ready=S.Data.Open(Surface.Room);
            const bool On=Ready && LampOverride!=0;
            const bool Visible=(Spot<0?Surface.Overview:(ViewBit&Surface.Mask)!=0) && (On || !Surface.Accent);
            auto* Obj=Surface.Object;
            if(Obj->IsVisible()!=Visible)Obj->SetVisibility(Visible,false);
            if(Surface.Block){Obj->SetHiddenInGame(true);Obj->SetCastHiddenShadow(Visible);}
            if(Visible)
            {
                Obj->SetCustomPrimitiveDataFloat(1,On?0.f:1.f);
                ++NativeDrawn;
            }
        }
        for(auto& Emitter:NativeLights)
        {
            const bool Ready=S.Data.Open(Emitter.Room);
            const bool Visible=(Spot<0 || (ViewBit&Emitter.Mask)!=0) &&
                (!Emitter.Accent || (Ready && LampOverride!=0));
            Emitter.Source->SetVisibility(Visible);
            if(Visible)Emitter.Source->SetIntensity(Emitter.Lumens*(Ready?1.f:.19f));
        }
        for(int I:{3,11,9,Gate})
        {
            auto& Hall=Halls[I];
            const bool Shown=Spot<0 || Spot==I;
            // The inspection camera isolates a single architectural plate.
            // Connectors extend into a neighbour only on the tactical board.
            auto* RootNode=Hall.Inside?Hall.Inside:Hall.Centre;
            RootNode->SetVisibility(Shown,true);
            if(Hall.Inside && Spot>=0)Hall.Centre->SetVisibility(false,true);
            if(!Shown)continue;
            for(int J=0;J<Hall.Keys.Num();++J)
            {
                auto* Light=Hall.Keys[J];
                // Keep the cut edges readable when the wing is closed.
                const bool Lit=S.Data.Open(I) && LampOverride!=0;
                const bool Visible=(Spot<0 || J<Hall.Interiors) && (Lit || J>0);
                Light->SetVisibility(Visible);
                if(Visible)Light->SetIntensity(Hall.Output[J]*(Lit?1.f:.16f));
            }
            for(auto* Source:Hall.Sconces)if(Source)
                Source->SetCustomPrimitiveDataFloat(1,S.Data.Open(I) && LampOverride!=0?0.f:1.f);
        }
        for(const auto& Door:Openings)
        {
            const bool Left=S.Data.Open(Door.Left),Right=S.Data.Open(Door.Right);
            const bool Shut=(Left!=Right) || S.Data.Shuttered(Door.Left,Door.Right);
            if(Door.GateMesh)Door.GateMesh->SetVisibility(Spot<0 && Shut);
        }
        UE_LOG(LogGuildTrial,Verbose,TEXT("Night Court view | room=%d original lens=%d | shown=%d | built=%03x"),Spot,EyeIndex,NativeDrawn,Built);
    }
    // Lower the view-facing slice of a real arch only while someone is
    // passing behind it. Keep its lighting shadow, sill and walkable space.
    struct FVisibleArch
    {
        V2 Sill;
        bool East;
        bool Cut=false;
        TArray<UStaticMeshComponent*> Crown;
        double Across(V2 P)const{return East?P.X-Sill.X:P.Y-Sill.Y;}
        double Along(V2 P)const{return East?P.Y-Sill.Y:P.X-Sill.X;}
        bool InFront(V2 P,FVector Eye)const
        {
            const double SideDist=Across(P),AlongDist=Along(P);
            if(FMath::Abs(SideDist)>984. || FMath::Abs(AlongDist)>1050.)return false;
            // Project the sight line up to the upper masonry. Stop if the
            // ray misses this one bay. A small lip prevents edge flicker.
            const double T=FMath::Clamp(606./FMath::Max(1.,Eye.Z-106.),0.,1.);
            const V2 Top=P+(V2(Eye)-P)*T;
            const double X=Across(Top),Y=Along(Top);
            const double Lip=Cut?124.:100.;
            // Clip against both axes. When the camera looks almost
            // parallel to a wall the sight line may stay inside its
            // thickness without ever crossing its mathematical centre.
            double Start=0.,End=1.;
            auto Clip=[&](double StartCoord,double EndCoord,double Half)
            {
                if(FMath::Abs(EndCoord-StartCoord)<.001)return FMath::Abs(StartCoord)<=Half;
                const double T0=(-Half-StartCoord)/(EndCoord-StartCoord),T1=(Half-StartCoord)/(EndCoord-StartCoord);
                Start=FMath::Max(Start,FMath::Min(T0,T1));
                End=FMath::Min(End,FMath::Max(T0,T1));
                return Start<=End;
            };
            return Clip(SideDist,X,Lip) && Clip(AlongDist,Y,Cut?250.:225.);
        }
    };
    #include "GuildTrial/Dusk/Masonry.inl"
    TArray<FVisibleArch> Slices;
    void FindCrownStones()
    {
        auto Register=[&](V2 Sill,int Room)
        {
            if(Slices.ContainsByPredicate([&](const auto& G){return G.Sill.Equals(Sill,2.);}))return;
            const auto D=Sill-Court::Core(Room),Half=Court::Site(Room).Half;
            FVisibleArch GateView;
            GateView.Sill=Sill;GateView.East=FMath::Abs(D.X/Half.X)>FMath::Abs(D.Y/Half.Y);
            Slices.Add(MoveTemp(GateView));
        };
        for(const auto& Road:Court::Links()){Register(Road.Exit(Road.A),Road.A);Register(Road.Exit(Road.B),Road.B);}
        FVisibleArch Junction;
        Junction.Sill=Court::Local({16.,-3800.});Junction.East=true;Slices.Add(MoveTemp(Junction));
        // A diagonal cutaway can look through the side bay beside a door.
        // Track each neighbouring masonry bay independently of the lintel.
        const int DoorCount=Slices.Num();
        for(int J=0;J<DoorCount;++J)for(double Sign:{-1.,1.})
        {
            FVisibleArch Bay;
            Bay.East=Slices[J].East;
            Bay.Sill=Slices[J].Sill+(Bay.East?V2(0.,400.*Sign):V2(400.*Sign,0.));
            Slices.Add(MoveTemp(Bay));
        }
        TArray<USceneComponent*> Objects;NightSet->GetChildrenComponents(true,Objects);
        for(auto* Item:Objects)
        {
            auto* Piece=Cast<UStaticMeshComponent>(Item);
            if(!Piece || !Piece->GetStaticMesh() || !Piece->GetStaticMesh()->GetName().StartsWith(TEXT("SM_NC_Six_")))continue;
            const auto P=Piece->GetRelativeLocation();
            if(P.Z<=119.)continue;
            for(auto& Portal:Slices)
            {
                if(FMath::Abs(Portal.Across(V2(P)))>105. || FMath::Abs(Portal.Along(V2(P)))>221.)continue;
                Portal.Crown.Add(Piece);break;
            }
        }
    }
    void SeeThroughDoors(const FRun& S,const UCameraComponent& Cam)
    {
        TArray<V2,TInlineAllocator<24>> Marchers;
        if(!S.Inn() && S.RoomView<0 && S.Beat!=EBeat::Audience)
        {
            auto Track=[&](const FHero& Man)
            {
                if(Man.Alive() || (Man.Present && Man.Fall>0. && Man.Fall<.91))Marchers.Add(Man.At);
            };
            if(S.Formal() && S.Year.InBattle())
            {
                for(const auto& Unit:Patrol)
                {
                    auto* Figure=Unit.Model.Person;
                    if(Figure && !Figure->IsHidden())Marchers.Add(V2(Root->GetComponentTransform().InverseTransformPosition(Figure->GetActorLocation())));
                }
            }
            else if(S.Testing){for(const auto& Guest:S.Invaders)Track(Guest.H);}
            else if(S.Combat() || S.Held() || S.Beat==EBeat::Drink || S.Beat==EBeat::Defeated)
                for(const auto& Man:S.Heroes)Track(Man);
        }
        const auto Eye=Root->GetComponentTransform().InverseTransformPosition(Cam.GetComponentLocation());
        if(Court::Linear()){CutMasonry(S,Cam,Marchers,Eye);return;}
        for(auto& Portal:Slices)
        {
            bool Needed=false;
            for(const auto& Man:Marchers)if(Portal.InFront(Man,Eye)){Needed=true;break;}
            if(Needed==Portal.Cut)continue;
            Portal.Cut=Needed;
            for(auto* Stone:Portal.Crown)
            {
                Stone->SetCastHiddenShadow(Needed);
                Stone->SetHiddenInGame(Needed,false);
            }
        }
    }
    // With all wings visible the original light cones can overlap the same
    // pixel. Use the castle preview's wider shadow mask only in a standalone
    // game. Keep it while the render thread retires the last wide frame.
    int SavedProjection=INDEX_NONE;
    bool WideProjection=false;
    uint64 LastBoardFrame=0;
    void ProjectionForHall(bool Show)
    {
        if(Show==WideProjection || !World || World->WorldType!=EWorldType::Game)return;
        WideProjection=Show;
        auto* Limit=IConsoleManager::Get().FindConsoleVariable(
            TEXT("r.Shadow.Virtual.OnePassProjection.MaxLightsPerPixel"));
        if(!Limit || (Limit->GetFlags()&ECVF_SetByMask)>=ECVF_SetByCommandline)return;
        if(Show && Limit->GetInt()<32)
        {
            SavedProjection=Limit->GetInt();
            Limit->SetWithCurrentPriority(32);
        }
        else if(!Show && SavedProjection!=INDEX_NONE)
        {
            if(Limit->GetInt()==32)Limit->SetWithCurrentPriority(SavedProjection);
            SavedProjection=INDEX_NONE;
        }
        UE_LOG(LogGuildTrial,Verbose,TEXT("Night Court | wide mask=%d shadow lights=%d"),Show,Limit->GetInt());
    }
    int LastCourtGrade=-100;
    TOptional<FPostProcessSettings> PreviousGrade;
    TArray<TWeakObjectPtr<AActor>> DistrictInCourt;
    void GradeCourt(const FRun& S,UCameraComponent& Cam)
    {
        const bool IsWide=!S.Inn() && S.RoomView<0 && S.Beat!=EBeat::Audience;
        if(IsWide)LastBoardFrame=GFrameCounter;
        ProjectionForHall(IsWide || (WideProjection && !S.Inn() && GFrameCounter-LastBoardFrame<8));
        SeeThroughDoors(S,Cam);
        if(S.Inn())
        {
            if(PreviousGrade)
            {
                Cam.PostProcessSettings=PreviousGrade.GetValue();
                PreviousGrade.Reset();
                for(auto& Source:DistrictInCourt)if(Source.IsValid())Source->SetActorHiddenInGame(false);
                DistrictInCourt.Reset();LastCourtGrade=-100;
            }
            return;
        }
        if(!PreviousGrade)
        {
            PreviousGrade.Emplace(Cam.PostProcessSettings);
            auto Quiet=[&](AActor* Source)
            {
                if(!Source->IsHidden()){Source->SetActorHiddenInGame(true);DistrictInCourt.Add(Source);}
            };
            for(TActorIterator<ADirectionalLight> It(World);It;++It)Quiet(*It);
            for(TActorIterator<ASkyLight> It(World);It;++It)Quiet(*It);
        }
        const int Room=S.Beat==EBeat::Audience?Dais:S.RoomView;
        if(LastCourtGrade==Room)return;
        LastCourtGrade=Room;
        const int Key=Room<0?-1:Court::Site(Room).Lens;
        auto& Grade=Cam.PostProcessSettings;
        Grade=CourtEyes[Key<0?7:Key].Grade;
        if(Room<0)Grade.AutoExposureBias=-3.14f;
    }
