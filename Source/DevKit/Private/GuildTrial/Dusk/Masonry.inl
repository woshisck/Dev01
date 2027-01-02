    // Construct each 4 m wall bay from the level's own meshes. There is
    // one door schedule. Closing a link restores its original facing, the
    // plinth and the temporary 4 m landing, without touching the model.
    struct FFaceStone
    {
        UStaticMeshComponent* Mesh=nullptr;
        int Kind=0;   // 0 remains, 1 fades, 2 cut cap
        bool Masked=false;
        bool Candle=false;
    };
    struct FWallBay
    {
        int Room=-1,Side=-1,Other=-1,Link=0;
        bool Door=false,Outside=false,Visible=false;
        int Shared=INDEX_NONE;
        V2 Anchor=V2::ZeroVector;
        double Fade=-1.,Desired=0.;
        TArray<FFaceStone> Items;
    };
    struct FLandingLamp
    {
        ULightComponent* Lamp=nullptr;
        int Room=0,Link=0;
        float Intensity=0.f;
        bool Outside=false;
    };
    TArray<FWallBay> Faces;
    TArray<FLandingLamp> LandingLamps;
    TMap<FName,UMaterialInterface*> Transitions;
    int CarvedLinks=-1,LinearStones=0,SpansBuilt=0,OpenFaces=0,FadePieces=0;
    int LastScrim=-300;
    bool LinearDirty=true;
    UMaterialInterface* SectionOf(UMaterialInterface* Stone)
    {
        if(!Stone)return nullptr;
        const auto Key=Stone->GetFName();
        if(auto* Found=Transitions.Find(Key))return *Found;
        FString Name=Stone->GetName();
        if(!Name.RemoveFromStart(TEXT("M_NC_")))return nullptr;
        const auto Path=FString::Printf(TEXT("/Game/Building/HarborKit/CourtCut/M_CC_%s.M_CC_%s"),*Name,*Name);
        // A missing optional shader still gives a clear hard cut, never an
        // invisible floor, a crash or a permanently closed door.
        UMaterialInterface* Out=FPackageName::DoesPackageExist(Path.Left(Path.Find(TEXT("."))))?
            LoadObject<UMaterialInterface>(nullptr,*Path):nullptr;
        if(!Out)UE_LOG(LogGuildTrial,Warning,TEXT("Masonry | no transition for %s"),*Name);
        Transitions.Add(Key,Out);
        return Out;
    }
    void RegisterStone(int Slot,UStaticMeshComponent* PartMesh,int Kind,bool Candle=false)
    {
        if(!PartMesh){++NativeErrors;return;}
        bool Fades=Kind!=0;
        if(Fades)
        {
            for(int Index=0;Index<PartMesh->GetNumMaterials();++Index)
            {
                auto* Mat=SectionOf(PartMesh->GetMaterial(Index));
                if(!Mat){Fades=false;continue;}
                PartMesh->SetMaterial(Index,Mat);
            }
            if(Fades)++FadePieces;
        }
        if(Kind==2)PartMesh->SetCastShadow(false);
        if(!PartMesh->GetRelativeScale3D().Equals(FVector::OneVector,.00001))++NativeErrors;
        PartMesh->SetVisibility(false);
        Faces[Slot].Items.Add({PartMesh,Kind,Fades,Candle});
        ++LinearStones;
    }
    void RaiseMasonry()
    {
        TMap<int,TArray<int>> Catalogue,Trimmings;
        TMap<int,UStaticMeshComponent*> Originals;
        const auto Recipe=[](int I,int D,int T){return (I*8+D+1)*4096+T+1600;};
        auto Fill=[&](int I,int D,int T,std::initializer_list<int> Ids)
        {
            auto& A0=Catalogue.Add(Recipe(I,D,T));
            for(int Id:Ids)A0.Add(Id);
        };
        auto Fixture=[&](int I,int D,int T,std::initializer_list<int> Ids)
        {
            auto& A0=Trimmings.Add(Recipe(I,D,T));
            for(int Id:Ids)A0.Add(Id);
        };
        #include "GuildTrial/Dusk/Bays.inl"
        for(auto& Surface:NativeParts)
        {
            Surface.Object->SetVisibility(false);
            if(Surface.Index>=0 && (Surface.Room==Dais || Surface.Room==2 || Surface.Room==8))
                Originals.Add(Surface.Room*2048+Surface.Index,Surface.Object);
        }
        const auto NewFace=[&](int Room,int D,V2 Pivot,int Link=0,bool Aperture=false,bool Outside=false)
        {
            const int Row=Faces.AddDefaulted();
            auto& F=Faces[Row];
            F.Room=Room;F.Side=D;F.Anchor=Pivot;F.Link=Link;F.Door=Aperture;F.Outside=Outside;
            if(D>=0 && !Outside)
            {
                const int Mate=Court::Pick(Pivot+Court::Normal(D)*90.);
                if(Mate!=Room)F.Other=Mate;
            }
            return Row;
        };
        auto Clone=[&](int Slot,int Id,V2 Pivot,V2 Centre,double Twist,int Type,bool Candle=false,double Rise=0.)
        {
            auto* Form=SixKit.FindRef(Id);
            if(!Form){++NativeErrors;return;}
            const auto Base=Form->GetRelativeTransform();
            const auto Translation=Court::Drawing(V2(Base.GetLocation()))-Pivot;
            const auto Q=FRotator(0.,Twist,0.).Quaternion()*Base.GetRotation();
            auto* Extra=TakeStone(Form,NightSet,FTransform(Q,XYZ(Centre+Translation.GetRotated(Twist),Rise+Base.GetLocation().Z)));
            RegisterStone(Slot,Extra,Type,Candle);
            ++NativeAdditions;
        };
        auto Model=[&](int Slot,int Id,V2 XY,double Z,double Yaw0=0.,int Kind=0,bool Candle=false)
        {
            auto* Extra=TakeStone(SixKit.FindRef(Id),NightSet,FTransform(FRotator(0.,Yaw0,0.),XYZ(XY,Z)));
            RegisterStone(Slot,Extra,Kind,Candle);
            ++NativeAdditions;
        };
        // Furnishings, carpeting, sockets, reliefs and windows move together.
        // A source window is exchanged as a unit with its reveal and sash.
        auto Authored=[&](int Slot,const TArray<int>* SetOfParts)
        {
            if(!SetOfParts)return;
            const int Room=Faces[Slot].Room;
            const bool Suite=Room==Dais || Room==2 || Room==8;
            for(int Id:*SetOfParts)
            {
                auto* PartSource=Suite?Originals.FindRef(Room*2048+Id):SixKit.FindRef(Id);
                if(!PartSource)
                {
                    UE_LOG(LogGuildTrial,Error,TEXT("Masonry | room=%d missing part=%d"),Room,Id);
                    ++NativeErrors;continue;
                }
                auto TF=PartSource->GetRelativeTransform();
                if(!Suite)TF.AddToTranslation(XYZ(Court::Site(Room).Mid-Court::Exhibition(Room).Mid));
                auto* Piece=TakeStone(PartSource,NightSet,TF);
                const auto Height=TF.GetLocation().Z;
                const bool Veil=Faces[Slot].Side>=0 && Height>61.;
                const bool Candle=!Suite && (Id==134 || Id==133 || Id==764 || Id==981 ||
                    (Id>=137 && Id<=173) || Id==177 || Id==454 || Id==603 || Id==773 || Id==987 || Id==1115);
                RegisterStone(Slot,Piece,Veil?1:0,Candle);
            }
        };
        auto Flag=[&](int Slot,V2 Q)
        {
            Model(Slot,818,Q,0.);
            for(double Shift:{-100.,100.})Model(Slot,250,Q+V2(Shift,0.),-70.);
        };
        auto FixtureLight=[&](int Room,int Bit,V2 Q,double Z,double Yaw0,bool Outside,bool Lamp=false)
        {
            for(const auto& Source:NativeLights)
            {
                if(Source.Room!=(Lamp?NewTrap:10) || Source.Kind!=(Lamp?TEXT("Gate"):TEXT("Key")))continue;
                auto* Field=NewObject<ULightComponent>(Actor,Source.Source->GetClass(),NAME_None,RF_Transient,Source.Source);
                Field->SetupAttachment(NightSet);
                Field->SetMobility(EComponentMobility::Movable);
                const auto Axis=Lamp?FRotator(0.,Yaw0,0.).Quaternion()*Source.Source->GetRelativeRotation().Quaternion():
                    FRotator(-66.,Yaw0,0.).Quaternion();
                Field->SetRelativeTransform(FTransform(Axis,XYZ(Q,Z)));
                if(!Lamp)if(auto* Rect=Cast<URectLightComponent>(Field))
                {
                    Rect->SetBarnDoorAngle(36.f);Rect->SetBarnDoorLength(40.f);
                    Rect->SetAttenuationRadius(Outside?562.f:857.f);
                }
                Field->SetVisibility(false);
                Field->RegisterComponent();
                // Same fixture and colour. A shorter throw to the landing
                // takes proportionally less flux than the room's key.
                const float Level=Source.Lumens*(Lamp?1.f:float(.52*Z*Z/(514.*514.)));
                LandingLamps.Add({Field,Room,Bit,Level,Outside});
                return;
            }
            ++NativeErrors;
        };
        auto FaceStone=[&](int Slot,V2 XY,int D,bool Port,bool Cloth=false)
        {
            const double Twist=90.*(D+1);
            if(Port)
            {
                for(int Id:{1062,1067,1068,1073,1091,1092,1093,1095,1099,1101})
                    Clone(Slot,Id,{200,-3200},XY,Twist,(Id==1067 || Id==1068 || Id==1073)?0:1);
            }
            else
            {
                for(int Id:{2,15,81,101,112,122,334})
                    if(Id!=334 || !(Faces[Slot].Room==2 || Faces[Slot].Room==8 || Faces[Slot].Outside))
                    Clone(Slot,Id,{200,-1200},XY,Twist,(Id==15 || Id==112 || Id==334)?0:1);
                if(Cloth)for(int Id:{134,136})Clone(Slot,Id,{200,-1200},XY,Twist,1,true);
            }
        };
        auto Coping=[&](int Slot,V2 XY,int D,bool Port)
        {
            if(!Port)Clone(Slot,196,{200,0},XY,90.*(D-1),2);
        };

        // Shared column cores get one visible instance even when two rooms
        // meet at a corner. Interior attached shafts are specific to each face.
        auto Pier=[&](int I,int D,V2 XY,bool Core,V2 Probe,int Bit=0,bool Outside=false)
        {
            const int Slot=NewFace(I,D,Probe,Bit,Bit!=0,Outside);
            const double Twist=90.*(D+1);
            if(Core)
            {
                Faces[Slot].Shared=(FMath::RoundToInt(XY.X)+4200)*10000+FMath::RoundToInt(XY.Y)+4200;
                for(int Id:{43,56})Clone(Slot,Id,{0,-1200},XY,0.,Id==56?1:0);
                Clone(Slot,178,{0,0},XY,0.,2);
            }
            else
            {
                const bool Narrow=I==2 || I==8 || I==3 || I==9 || Outside ||
                    (I==OldTrap && D==2 && XY.Y<Court::Core(I).Y-500.);
                // Inlaid parapets use the original 64 cm square bearing. No
                // projecting stepped plinth in the 2 m southern aisles.
                if(!Narrow)
                {
                    for(int Id:{65,290,310})Clone(Slot,Id,{0,-1200},XY,Twist,Id==310?0:1);
                    Clone(Slot,185,{0.,0.},XY,Twist+180.,2);
                }
                else Clone(Slot,65,{0,-1200},XY,Twist,1);
            }
        };
        Faces.Reserve(840);
        for(int I=0;I<Court::Sites();++I)
        {
            const auto Centre=Court::Core(I),H=Court::Site(I).Half;
            const int FloorSlot=NewFace(I,-1,Centre);
            if(Court::Site(I).Lens>=0)Authored(FloorSlot,Catalogue.Find(Recipe(I,-1,0)));
            else
            {
                for(double X=-H.X+200.;X<H.X;X+=400.)for(double Y=-H.Y+200.;Y<H.Y;Y+=400.)
                    Flag(FloorSlot,Centre+V2(X,Y));
                FixtureLight(I,0,Centre+V2(-181.,0.),483.,0.,false);
                FixtureLight(I,0,Centre+V2(248.,130.),470.,177.,false);
            }
            for(int D=0;D<4;++D)
            {
                const V2 N=Court::Normal(D),Across=D%2?V2(1.,0.):V2(0.,1.);
                const int Radius=FMath::RoundToInt(D%2?H.X:H.Y);
                const V2 Middle=Centre+H*N;
                for(int T0=-Radius;T0<=Radius;T0+=400)
                {
                    const V2 XY=Middle+Across*T0;
                    const V2 Probe=Middle+Across*FMath::Clamp(T0,200-Radius,Radius-200);
                    if(T0>-Radius && T0<Radius)Pier(I,D,XY,true,Probe);
                    else if(D%2)Pier(I,D,XY,true,Probe);
                    Pier(I,D,XY,false,Probe);
                }
                for(int T0=200-Radius;T0<Radius;T0+=400)
                {
                    const V2 XY=Middle+Across*T0;
                    const int Lookup=Recipe(I,D,T0);
                    const int Slot=NewFace(I,D,XY);
                    const bool StartDoor=I==Gate && D==2 && T0==0;
                    const int Bit=[&]()
                    {
                        for(int J:Court::Exits(I))if(const auto* El=Court::Edge(I,J))
                            if(El->Exit(I).Equals(XY,.1))return Court::MaskOf(I,J);
                        return 0;
                    }();
                    Faces[Slot].Link=Bit;
                    Faces[Slot].Door=StartDoor;
                    if(StartDoor)FaceStone(Slot,XY,D,true);
                    else if(const auto* Panel=Catalogue.Find(Lookup))Authored(Slot,Panel);
                    else FaceStone(Slot,XY,D,false,(I==3 || I==9) && D==3 && T0==-400);
                    Coping(Slot,XY,D,StartDoor);
                    if(Bit)
                    {
                        const int Hole=NewFace(I,D,XY,Bit,true);
                        FaceStone(Hole,XY,D,true);
                    }
                    if(const auto* Hardware=Trimmings.Find(Lookup))
                    {
                        const int Brace=NewFace(I,D,XY);
                        Authored(Brace,Hardware);
                    }
                    if((I==9 || I==3) && D==3 && T0==400)
                    {
                        const int Brace=NewFace(I,D,XY);
                        Model(Brace,1115,XY+V2(-200.,75.),196.,0.,1,true);
                        FixtureLight(I,0,XY+V2(-200.,109.),200.,0.,false,true);
                    }
                }
            }
        }
        auto FittedLanding=[&](int I,int Bit,V2 Centre,int Direction)
        {
            const int Ground=NewFace(I,-1,Centre,Bit,Bit!=0,true);
            Flag(Ground,Centre);
            const V2 Ahead=Court::Normal(Direction);
            const auto D1=(Direction+1)&3,D2=(Direction+3)&3;
            for(int D:{D1,D2})
            {
                const V2 XY=Centre+Court::Normal(D)*200.;
                const int Wall=NewFace(I,D,XY,Bit,Bit!=0,true);
                FaceStone(Wall,XY,D,false);Coping(Wall,XY,D,false);
                if(!Bit)Pier(I,D,XY+Ahead*200.,true,XY,Bit,true);
            }
            FixtureLight(I,Bit,Centre,403.,90.*Direction,true);
        };
        FittedLanding(Gate,0,Court::Origin(),2);
        for(const auto& Way:Court::Links())
        {
            const int I=Way.A,J=Way.B,Bits=Court::MaskOf(I,J);
            const auto Out=Way.Exit(I),In=Way.Exit(J);
            const int Direction=Court::SideOf(I,Out);
            const double Gap=(In-Out).Size();
            if(FMath::Abs(Gap-400.*FMath::RoundToDouble(Gap/400.))>.01){++NativeErrors;continue;}
            for(double Along=200.;Along<Gap;Along+=400.)
            {
                ++SpansBuilt;
                FittedLanding(I,Bits,Out+Court::Normal(Direction)*Along,Direction);
            }
            Openings.Add({nullptr,I,J});
            int Portals=0;
            for(const auto& F:Faces)if(!F.Outside && F.Link==Bits && F.Door)++Portals;
            if(Portals!=2){++NativeErrors;UE_LOG(LogGuildTrial,Error,TEXT("Masonry | bad door pairing %d %d %d"),I,J,Portals);}
        }
        UE_LOG(LogGuildTrial,Display,TEXT("Masonry | rooms=%d wall groups=%d faces=%d components=%d fade=%d potential landings=%d errors=%d"),
            Court::Sites(),Faces.Num(),2*Court::Choices,LinearStones,FadePieces,SpansBuilt,NativeErrors);
    }
    void ApplySchedule(const FRun& S,int Spot,int Carved)
    {
        TSet<int> Occupied;
        CarvedLinks=Carved;OpenFaces=0;NativeDrawn=0;
        for(auto& F:Faces)
        {
            bool ShowBay=(Spot<0 || (!F.Outside && F.Room==Spot)) &&
                (F.Link==0 || ((F.Link&Carved)!=0)==F.Door);
            if(ShowBay && F.Shared>=0)
            {
                if(Occupied.Contains(F.Shared))ShowBay=false;
                else Occupied.Add(F.Shared);
            }
            if(ShowBay && F.Door && F.Link!=0 && !F.Outside)++OpenFaces;
            const bool Lit=S.Data.Open(F.Room) && LampOverride!=0;
            F.Visible=ShowBay;
            F.Fade=-1.;
            for(auto& Item:F.Items)
            {
                const bool Enabled=ShowBay && (!Item.Candle || Lit);
                auto* Stone=Item.Mesh;
                if(Enabled)
                {
                    ++NativeDrawn;
                    Stone->SetCustomPrimitiveDataFloat(1,Lit?0.f:1.f);
                    Stone->SetHiddenInGame(false,false);
                }
                Stone->SetVisibility(Enabled,false);
            }
        }
        for(const auto& Lamp:LandingLamps)
        {
            const bool Lit=S.Data.Open(Lamp.Room) && LampOverride!=0;
            const bool On=(Spot<0 || (!Lamp.Outside && Spot==Lamp.Room)) && (!Lamp.Link || !!(Carved&Lamp.Link));
            Lamp.Lamp->SetVisibility(On);
            if(On)Lamp.Lamp->SetIntensity(Lamp.Intensity*(Lit?1.f:.16f));
        }
        for(const auto& Source:NativeParts)
        {
            // Exclude the original study's mesh proxies; keep only its
            // authored local beam in the three glazed window bays.
            const bool ApertureBeam=Source.Index<0 && Source.Room>=0 && (Spot<0 || Spot==Source.Room)
                && S.Data.Open(Source.Room) && LampOverride!=0;
            Source.Object->SetVisibility(ApertureBeam,false);
        }
        for(auto& L:NativeLights)
        {
            const bool Ready=S.Data.Open(L.Room);
            const bool Visible=(Spot<0 || Spot==L.Room) && (!L.Accent || (Ready && LampOverride!=0));
            L.Source->SetVisibility(Visible);
            if(Visible)L.Source->SetIntensity(L.Lumens*(Ready?1.f:.19f));
        }
        LinearDirty=true;
        UE_LOG(LogGuildTrial,Verbose,TEXT("Masonry | room=%d carved=%04x revealed=%d visible=%d"),Spot,CarvedLinks,OpenFaces,NativeDrawn);
    }

    void CutMasonry(const FRun& S,const UCameraComponent& Cam,const TArray<V2,TInlineAllocator<24>>& Walkers,FVector Eye)
    {
        if(!NativeInFrame || S.Inn())return;
        const bool General=NativeFocus<0;
        const auto Forward=Root->GetComponentTransform().InverseTransformVectorNoScale(Cam.GetForwardVector());
        const V2 Look=V2(Eye)-V2(Forward)*((Eye.Z-84.)/FMath::Min(-.08,Forward.Z));
        const auto Direction=-V2(Forward).GetSafeNormal();
        // In the full plan a common wall is an obstruction to the room behind
        // it. In a close shot favour the room the camera is actually following.
        const int Focus=General && Eye.Z<6800.?Court::Pick(Look):NativeFocus;
        const double Seconds=FMath::Clamp(double(World->GetDeltaSeconds()),.0001,.055);
        const bool Snap=LastScrim!=NativeFocus;
        LastScrim=NativeFocus;
        for(auto& F:Faces)
        {
            if(!F.Visible || F.Side<0)continue;
            const auto Out=Court::Normal(F.Side);
            const auto View=General?Direction:(V2(Eye)-Court::Core(F.Room)).GetSafeNormal();
            double Value=V2::DotProduct(View,Out);
            if(General && F.Other>=0)
            {
                if(Focus==F.Other)Value=-Value;
                else if(Focus!=F.Room)Value=FMath::Abs(Value);
            }
            if(General)
            {
                // A landing is a one-bay room. Its blind flank projects
                // farther than its whole length in an axial top-down shot.
                if(F.Outside && F.Link && FMath::Abs(Value)<.46)Value=1.;
                if(Focus!=F.Room && F.Other<0 && !F.Outside && F.Door && F.Link && Value<-.2)
                {
                    const int Beyond=Court::Pick(F.Anchor+Out*506.);
                    if(Beyond>=0 && Beyond!=F.Room)Value=-Value;
                }
                // A perpendicular wall can end partway along a wider room.
                // Project both ends of the cornice back to the playing plane.
                // Cut the return only if it masks the interior of a third bay.
                if(Focus!=F.Room && (Focus<0 || F.Other!=Focus) && FMath::Abs(Value)<.53)
                {
                    const double Height=649.;
                    const auto Ratio=Height/FMath::Max(500.,Eye.Z-Height-64.);
                    const V2 End(Out.Y*199.,-Out.X*199.);
                    for(const auto& Pt:{F.Anchor-End,F.Anchor+End})
                    {
                        const V2 Behind=Pt+(Pt-V2(Eye))*Ratio;
                        const int RoomId=Court::Pick(Behind);
                        if(RoomId<0 || RoomId==F.Room || RoomId==F.Other)continue;
                        if(Court::Within(RoomId,Behind,F.Desired>.5?-62.:-104.)){Value=1.;break;}
                    }
                }
            }
            // At a crossing the projecting arch itself can occlude the
            // walker, even at a very shallow angle along a corridor.
            bool Crossing=false;
            if(General && Value<.34 && !Walkers.IsEmpty())
            {
                FVisibleArch Portal;
                Portal.East=F.Side%2==0;Portal.Sill=F.Anchor;
                Portal.Cut=F.Fade>.5;
                for(const auto& W:Walkers)if(Portal.InFront(W,Eye)){Crossing=true;break;}
            }
            F.Desired=Crossing || Value>(F.Desired>.5?.135:.225)?1.:0.;
            if(F.Fade==F.Desired && !LinearDirty)continue;
            const double Old=F.Fade;
            F.Fade=Old<0. || Snap?F.Desired:FMath::FInterpConstantTo(Old,F.Desired,Seconds,4.6);
            const float Alpha=float(F.Fade*F.Fade*(3.-2.*F.Fade));
            for(auto& Item:F.Items)
            {
                if(!Item.Kind || !Item.Mesh->IsVisible())continue;
                auto* Piece=Item.Mesh;
                const float Amount=Item.Kind==2?1.f-Alpha:Alpha;
                // Never recreate the scene proxy of a dissolving element.
                // The shadow pass of a masked wall always sees the full bay.
                if(Item.Masked)
                {
                    Piece->SetCustomPrimitiveDataFloat(4,Amount);
                    continue;
                }
                const bool Hide=Amount>=.5f;
                if(Piece->bHiddenInGame!=Hide)
                {
                    Piece->SetCastHiddenShadow(Hide && Item.Kind==1);
                    Piece->SetHiddenInGame(Hide,false);
                }

            }
        }
        LinearDirty=false;
    }
