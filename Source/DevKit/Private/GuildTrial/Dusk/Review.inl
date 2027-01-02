    // Optional QA capture. Only enabled when playing the Journey suite with
    // -DuskCourse=1 or 4 and -DuskMotion. Run at a fixed 24 fps. The actors,
    // inventory and the chamber lens come from the live game, without a pose override.
    int DuskFrame=0, DuskDetail=0;
    int CourtFilmFrame=0;
    bool FilmCourse()const
    {
        return !Stop && Case==TEXT("Journey") && Phase==1 && DuskCourse>=1 && DuskCourse<=3 &&
            S.Combat() && S.Testing && Court::Active() && FParse::Param(FCommandLine::Get(),TEXT("CourtTraverse"));
    }
    void RecordCourse()
    {
        if(S.Speed!=3 || FScreenshotRequest::IsScreenshotRequested() || S.Road.Num()<2 ||
           S.WaveTime>Court::TravelTo(S.Road,S.Road.Num()-1)/Court::Pace+12.)return;
        const FString Dir=FPaths::ProjectSavedDir()/TEXT("Flow01QA")/Case/TEXT("Motion");
        if(!CourtFilmFrame)IFileManager::Get().MakeDirectory(*Dir,true);
        const FString Name=FString::Printf(TEXT("route-%04d.png"),CourtFilmFrame++);
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(Dir/Name),false,false);
    }
    bool DuskFilm()
    {
        // Capture between input samples too. Never skip the movement checks,
        // skill activations or the ordinary stop condition for a recording.
        if(Elapsed<Next && FilmCourse())RecordCourse();
        // Capture the first approach through the bridge and the arch,
        // at the player's current speed. Let the standard fire assertion
        // run on its own frame; alter neither controls nor simulation.
        if(!Stop && Case==TEXT("JourneyNatural") && S.Beat==EBeat::March && !S.Second &&
            !S.Testing && !S.Formal() && S.Speed>0 && S.Along>=200. && S.Along<3230. &&
            Court::Active() && FParse::Param(FCommandLine::Get(),TEXT("CourtMotion")) &&
            (S.Heroes[B].HP>0 || S.Jets[OldTrap]>.9 || SawFire))
        {
            if(FScreenshotRequest::IsScreenshotRequested())return true;
            const FString Dir=FPaths::ProjectSavedDir()/TEXT("Flow01QA")/Case/TEXT("Motion");
            if(!CourtFilmFrame)IFileManager::Get().MakeDirectory(*Dir,true);
            const FString Name=FString::Printf(TEXT("approach-%04d.png"),CourtFilmFrame++);
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(Dir/Name),false,false);
            return true;
        }
        if(Stop || Case!=TEXT("Journey") || !DuskCourse ||
            !FParse::Param(FCommandLine::Get(),TEXT("DuskMotion")))return false;
        if(Elapsed<1.7 || Elapsed<Next || FScreenshotRequest::IsScreenshotRequested())return true;
        const bool Army=DuskCourse==1;
        if(Army && !Phase)return false;
        if(!Army && DuskCourse!=4)return false;
        auto Film=[&](const TCHAR* Sequence,int Index,bool UI)
        {
            const FString Dir=FPaths::ProjectSavedDir()/TEXT("Flow01QA")/Case/TEXT("Motion");
            if(!DuskFrame)IFileManager::Get().MakeDirectory(*Dir,true);
            const FString Name=FString::Printf(TEXT("%s-%04d.png"),Sequence,Index);
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(Dir/Name),UI,false);
            if(!Index)UE_LOG(LogGuildTrial,Display,TEXT("Dusk motion | %s | cell=%d clock=%.3f"),Sequence,S.RoomView,S.Time);
            ++DuskFrame;
        };
        if(Army)
        {
            if(DuskFrame>=240)return false;
            if(!Require(S.Combat() && S.Testing && S.Teams>0,TEXT("practice did not enter live battle")))return true;
            Film(TEXT("march"),DuskFrame,true);return true;
        }
        if(DuskFrame==0 && S.RoomView<0)
        {
            Trial=S.Data;
            Pointer(Screen(Cell(OldTrap)),false,false,nullptr,true);
            Next=Elapsed+.66;return true;
        }
        if(!Require(S.Testing && S.Beat==EBeat::Sandbox && !S.TimeStopped(),TEXT("practice clock stopped")))return true;
        if(DuskFrame<96)
        {
            if(Require(S.RoomView==OldTrap && S.Data.Rooms[OldTrap].Empty(),TEXT("empty court expected")))
                Film(TEXT("sweep"),DuskFrame,false);
        }
        else if(DuskFrame<168)
        {
            if(!S.Data.Rooms[OldTrap].Slime()){Click(EAct::FitSlot,int(EItem::Slime));Next=Elapsed+.73;return true;}
            if(Require(S.RoomView==OldTrap && Set.Tile[OldTrap].Moss->IsVisible(),TEXT("no animated guard")))
                Film(TEXT("guard"),DuskFrame-96,false);
        }
        else if(DuskFrame<264)
        {
            if(S.Data.Rooms[OldTrap].Slime()){Click(EAct::Recover,int(EItem::Slime));Next=Elapsed+.3;return true;}
            if(S.RoomView!=2){Click(EAct::InspectCell,2);Next=Elapsed+.62;return true;}
            Film(TEXT("books"),DuskFrame-168,false);
        }
        else if(DuskFrame<408)
        {
            if(S.RoomView!=9){Click(EAct::InspectCell,9);Next=Elapsed+.7;return true;}
            Film(TEXT("watch"),DuskFrame-264,false);
        }
        else if(Court::Active() && DuskFrame<480)
        {
            if(S.RoomView!=8){Click(EAct::InspectCell,8);Next=Elapsed+.72;return true;}
            Film(TEXT("beast"),DuskFrame-408,false);
        }
        else if(Court::Active() && DuskFrame<576)
        {
            if(S.RoomView!=Dais){Click(EAct::InspectCell,Dais);Next=Elapsed+.72;return true;}
            Film(TEXT("throne"),DuskFrame-480,false);
        }
        else End(S.Data==Trial,Court::Active()?TEXT("real-time room visit, 576 frames, item returned"):
            TEXT("real-time room visit, 408 frames, item returned"));
        return true;
    }
    bool DuskArrival()
    {
        if(S.Beat!=EBeat::Pause || !Set.Dusk || DuskDetail>=5 ||
            !FParse::Param(FCommandLine::Get(),TEXT("DuskEvidence")))return false;
        if(Court::Active() && DuskDetail==0 && !S.ShowPath)
        {
            if(Shot(TEXT("09-entry")))return true;
            Click(EAct::Paths);Next=Elapsed+.91;
            return true;
        }
        // Exercise the actual camera keys and wheel. Leave the map and heroes untouched.
        switch(DuskDetail++)
        {
        case 0:KeyEvent(Court::Active() && !Court::Linear()?EKeys::D:EKeys::A,IE_Pressed);
            KeyEvent(Court::Active()?EKeys::S:EKeys::W,IE_Pressed);Next=Elapsed+(Court::Linear()?.13:Court::Active()?1.02:.46);break;
        case 1:KeyEvent(Court::Active()?EKeys::S:EKeys::W,IE_Released);Next=Elapsed+(Court::Linear()?1.49:Court::Active()?.23:.32);break;
        case 2:
            KeyEvent(Court::Active() && !Court::Linear()?EKeys::D:EKeys::A,IE_Released);
            Pointer(Court::Active()?Screen(Cell(Gate)):V2(780.,346.),false,false,nullptr,false,Court::Active()?10.f:5.f);
            Next=Elapsed+.47;break;
        case 3:
            if(Require(Court::Linear()?(Pan.X<-1480. && Zoom<.28):Court::Active()?(Pan.X>1500. && Pan.Y>1260. && Zoom<.28):(Pan.X<-300. && Pan.Y<-130. && Zoom<.71),TEXT("cannot frame the arrivals")))
                Shot(TEXT("09a-north"));
            break;
        case 4:
            if(Court::Active() && S.ShowPath)Click(EAct::Paths);
            Click(EAct::Home);Next=Elapsed+.70;break;
        }
        return true;
    }

    // Inspection uses the actual sandbox and its UI for each transition. This
    // route runs only with -Guild01QA=Journey plus an explicit DuskCourse.
    bool InspectPlates()
    {
        if(!Require(Set.NightSet && Set.NativeErrors==0 && Set.NativeCount>1700 &&
                    Set.NativeLights.Num()>=90 && Set.Openings.Num()==Court::Links().Num() &&
                    Set.NativeDrawn>0,TEXT("level, plates, photometry or doors missing")))return false;
        int Samples=0;
        for(const auto& E:Court::Links())
        {
            if(!Require(Court::Exits(E.A).Contains(E.B) && Court::Exits(E.B).Contains(E.A) &&
                E.Length>=760. && E.Enter(E.A)>0. && E.Enter(E.B)>0.,TEXT("invalid doorway")))return false;
            for(double LaneOffset:{-88.,0.,88.})for(int N=0;N<=120;++N)
            {
                const double T=N/120.;
                const V2 XY=Court::Walk(E.A,E.B,T,LaneOffset);
                if(!Require(!XY.ContainsNaN() && (XY-Court::Walk(E.B,E.A,1.-T,LaneOffset)).Size()<.01 &&
                    (N!=0 || CellAt(XY)==E.A) && (N!=120 || CellAt(XY)==E.B),TEXT("asymmetric floor route")))return false;
                ++Samples;
            }
            UE_LOG(LogGuildTrial,Display,TEXT("Night Court | route %d>%d length=%.2fcm threshold=%.2fcm"),E.A+1,E.B+1,E.Length,E.Enter(E.A));
        }
        for(int I=0;I<Court::Sites();++I)
        {
            if(!Require(CellAt(Court::Point(I))==I && CellAt(Court::Nest(I))==I &&
                CellAt(Court::Core(I))==I,TEXT("room action outside floor")))return false;
            const auto R=Screen(Court::Point(I));
            if(!Require(CellAt(Plane(R))==I,TEXT("screen, ground and room disagree")))return false;
        }
        if(DuskCourse==2 && !Require(S.Road.Contains(2) && (Court::Linear()?S.Road.Contains(8):S.Data.LibraryDrill),TEXT("missing library detour")))return false;
        if(DuskCourse==3 && !Require(S.Road.Contains(Court::Linear()?10:9) && !S.Road.Contains(2),TEXT("missing hub shortcut")))return false;
        UE_LOG(LogGuildTrial,Display,TEXT("Night Court | route samples verified=%d | scale=1.0 | rooms=%d | course=%d"),Samples,Court::Sites(),DuskCourse);
        return true;
    }
    EViewModeIndex OldCourtView=VMI_Lit;
    FString OldCourtBuffer;
    void CourtBuffer(bool Enable)
    {
        if(!Court::Active() || !Viewport.IsValid())return;
        auto* Target=IConsoleManager::Get().FindConsoleVariable(TEXT("r.BufferVisualizationTarget"));
        if(!Target)return;
        if(Enable)
        {
            OldCourtView=static_cast<EViewModeIndex>(Viewport->ViewModeIndex);OldCourtBuffer=Target->GetString();
            Target->Set(TEXT("BaseColor"),ECVF_SetByConsole);
            Viewport->SetViewMode(VMI_VisualizeBuffer);
        }
        else
        {
            Target->Set(*OldCourtBuffer,ECVF_SetByConsole);
            Viewport->SetViewMode(OldCourtView);
        }
    }
    int DuskWalks=0,DuskGrip=0;
    uint32 DuskVisits=0;
    bool DuskFrozen=false;
    int RoomAudit=-2;
    void AuditSnap(const FString& Tag)
    {
        const auto Folder=FPaths::ProjectSavedDir()/TEXT("Flow01QA")/Case;
        IFileManager::Get().MakeDirectory(*Folder,true);
        const FString File=FPaths::ConvertRelativePathToFull(Folder/(Tag+TEXT(".png")));
        FScreenshotRequest::RequestScreenshot(File,false,false);
        Photos.Add(Tag);Next=Elapsed+.38;
    }
    bool AuditSills()
    {
        if(!Court::Active() || !FParse::Param(FCommandLine::Get(),TEXT("CourtSurvey")))return false;
        if(RoomAudit==-2)
        {
            // Record what the game actually renders, including all repeated
            // stones. Export only attached, active parts of this set.
            const auto Folder=FPaths::ProjectSavedDir()/TEXT("Flow01QA")/Case;
            IFileManager::Get().MakeDirectory(*Folder,true);
            FString Table=TEXT("mesh,x,y,z,pitch,yaw,roll,scaleX,scaleY,scaleZ\n");
            TArray<USceneComponent*> Parts;
            Set.NightSet->GetChildrenComponents(true,Parts);
            const auto Anchor=Set.Root->GetComponentTransform();
            // Occlusion is view-only. Always test against the standing wall
            // mesh, including the hidden upper shafts but not their cut caps.
            TSet<UStaticMeshComponent*> Vertical,Temporary;
            if(Court::Linear())for(const auto& Face:Set.Faces)if(Face.Visible)for(const auto& Stone:Face.Items)
            {
                if(Stone.Kind==1)Vertical.Add(Stone.Mesh);
                if(Stone.Kind==2)Temporary.Add(Stone.Mesh);
            }
            for(auto* Item:Parts)
            {
                auto* Model=Cast<UStaticMeshComponent>(Item);
                if(!Model || !Model->GetStaticMesh() || !Model->IsVisible() || Temporary.Contains(Model) ||
                   (Model->bHiddenInGame && !Vertical.Contains(Model)))continue;
                const auto ID=Model->GetStaticMesh()->GetName();
                if(!ID.StartsWith(TEXT("SM_NC_")))continue;
                const FTransform Tf=Model->GetComponentTransform().GetRelativeTransform(Anchor);
                const auto Size3=Tf.GetScale3D();
                const auto At=Tf.GetLocation();const V2 Centre=Court::Drawing(V2(At));
                const auto R=Tf.Rotator();
                Table+=FString::Printf(TEXT("%s,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f\n"),
                    *ID,Centre.X,Centre.Y,At.Z,R.Pitch,R.Yaw,R.Roll,Size3.X,Size3.Y,Size3.Z);
                if(!Require(Size3.Equals(FVector(1.),.0001),TEXT("non-unit temple component")))return true;
            }
            FFileHelper::SaveStringToFile(Table,*(Folder/TEXT("Sills.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
            // Verify the wide ranks in both directions as well as the
            // three centreline lanes. Replay these points against Sills.csv.
            FString Paths=TEXT("from,to,index,x,y\n");
            for(const auto& Road:Court::Links())for(int From:{Road.A,Road.B})
            {
                Charter::FUnit U;
                U.From=From;U.CellId=Road.Other(From);U.Duration=Road.Length/Court::RoundRun;
                const int Steps=FMath::CeilToInt((Road.Length+(Court::Linear()?430.:0.))/12.);
                for(int Lane=0;Lane<12;++Lane)
                {
                    const double Sideways=(Lane%4-1.5)*94.;
                    auto Slot=[&](int Room)
                    {
                        const double D=Room==Dais?-103.-94.*(Lane/4):177.*(Lane/4-1);
                        return Court::Formation(Room,V2(D,Sideways));
                    };
                    U.Origin=Slot(From);U.Position=Slot(U.CellId);
                    if(Court::Linear())U.Through(Lane,12);
                    for(int Index=0;Index<=Steps;++Index)
                    {
                        U.Walk=U.Duration*(1.-double(Index)/Steps);
                        const V2 P=Court::Drawing(U.TravelPoint(Court::Linear()?U.Aisle:(Lane%3-1)*32.));
                        Paths+=FString::Printf(TEXT("%d,%d,%d,%.5f,%.5f\n"),From+1,U.CellId+1,Lane,P.X,P.Y);
                    }
                }
            }
            if(!Require(FFileHelper::SaveStringToFile(Paths,*(Folder/TEXT("March.csv")),
                FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM),TEXT("march export")))return true;
            ++RoomAudit;CourtBuffer(true);Next=Elapsed+.36;return true;
        }
        if(RoomAudit==-1){++RoomAudit;AuditSnap(TEXT("02-board-colour"));return true;}
        const int Total=Court::Links().Num();
        if(RoomAudit==0)CourtBuffer(false);
        const int Pos=RoomAudit/2;
        if(Pos==Total){RoomAudit+=2;ResetCam();Next=Elapsed+.67;return true;}
        if(Pos>=Total)return false;
        const auto& Edge=Court::Links()[Pos];
        if(RoomAudit%2==0)
        {
            CourtHand=true;HandTilt=-54.;
            Zoom=(Edge.Length>1800.?3620.:2620.)/BoardWidth(Size().X/Size().Y,0.);
            Pan=(Edge.Exit(Edge.A)+Edge.Exit(Edge.B))*.5;Next=Elapsed+.43;
        }
        else AuditSnap(FString::Printf(TEXT("edge-%02d-%02d"),Edge.A+1,Edge.B+1));
        ++RoomAudit;
        return true;
    }
    FTransform ComparisonView=FTransform::Identity;
    int JoinStep=0,ProbeWall=0,OcclusionSamples=0,ConnectSamples=0;
    int ExpectedDoors=Court::Spine;
    bool VisitedThroughGlass=false;
    // Camera capture goes through the same E key state as normal play.
    // At 24 Hz the 102-frame hold covers one full revolution. A few frames
    // at each end show that the stationary wall returns and holds.
    int TurnFrame=0;
    bool RecordTurn()
    {
        if(JoinStep!=29 || TurnFrame>=133 || Stop ||
            !FParse::Param(FCommandLine::Get(),TEXT("CourtTurn")))return false;
        if(FScreenshotRequest::IsScreenshotRequested())return true;
        if(TurnFrame==132)
        {
            ++TurnFrame;
            if(!Require(FMath::Abs(RoomOrbit)<=7.,TEXT("turn did not close")))return true;
            Tap(EKeys::Home);Next=Elapsed+.52;
            return true;
        }
        const FString Dir=FPaths::ProjectSavedDir()/TEXT("Flow01QA")/Case/TEXT("Motion");
        if(!TurnFrame)IFileManager::Get().MakeDirectory(*Dir,true);
        if(TurnFrame==14)KeyEvent(EKeys::E,IE_Pressed);
        if(TurnFrame==116)KeyEvent(EKeys::E,IE_Released);
        const FString Name=FString::Printf(TEXT("turn-%04d.png"),TurnFrame++);
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(Dir/Name),false,false);
        return true;
    }
    int ThroughStraight=0,ThroughInner=0,ThroughThrone=0;
    bool LinkRaid()const
    {
        return Court::Linear() && DuskCourse==4 &&
            FParse::Param(FCommandLine::Get(),TEXT("CourtLinkRaid"));
    }
    bool TestMasonry()
    {
        if(!Court::Linear() || DuskCourse!=4 || (!LinkRaid() && !FParse::Param(FCommandLine::Get(),TEXT("CourtCarve"))))return false;
        using Act=EAct;
        const auto Bay=[&](int Room){return Screen(Court::Core(Room),18.);};
        const auto Passages=[&](int State)
        {
            bool Visible=S.Data.Carved()==State && Set.CarvedLinks==State;
            for(int EdgeIndex=0;EdgeIndex<Court::Choices;++EdgeIndex)
            {
                const int Flag=1<<EdgeIndex;
                const bool Linked=(State&Flag)!=0;
                const auto& Way=Court::Links()[EdgeIndex];
                int Walls=0,Arches=0,Tiles=0;
                for(const auto& BaySet:Set.Faces)if(BaySet.Link==Flag)
                {
                    bool Shown=false;
                    for(const auto& Object:BaySet.Items)
                        if(Object.Mesh && Object.Mesh->IsVisible())Shown=true;
                    if(Shown!=BaySet.Visible)Visible=false;
                    if(!Shown)continue;
                    if(BaySet.Outside){if(BaySet.Side<0)++Tiles;}
                    else if(BaySet.Door)++Arches;
                    else ++Walls;
                }
                Visible&=Arches==(Linked?2:0) && Walls==(Linked?0:2) &&
                    Tiles==(Linked && Way.Out!=Way.In?1:0) && S.Data.Joined(Way.A,Way.B)==Linked;
                ++ConnectSamples;
            }
            return Require(Visible,TEXT("constructed bays and drawn paths disagree"));
        };
        const int WithStraight=Court::Spine|Court::MaskOf(6,10);
        const int WithBook=WithStraight|Court::MaskOf(4,2);
        auto ZoomOn=[&](int L,int R)
        {
            const auto* Edge=Court::Edge(L,R);
            CourtHand=true;HandTilt=-52.;Yaw=0.;Pan=(Edge->Exit(L)+Edge->Exit(R))*.5;
            Pan.Y+=214.;
            Zoom=3800./BoardWidth(Size().X/Size().Y,0.);Next=Elapsed+.78;
        };
        auto PoseLog=[&](int ViewRoom,const TCHAR* StageName)
        {
            double Totals[4]={};int N[4]={};
            int Transitional=0;
            for(const auto& Piece:Set.Faces)
            {
                if(!Piece.Visible || Piece.Side<0 || Piece.Room!=ViewRoom || Piece.Outside)continue;
                Totals[Piece.Side]+=Piece.Fade;++N[Piece.Side];
                if(Piece.Fade>=.01 && Piece.Fade<=.99)++Transitional;
                for(const auto& Part:Piece.Items)
                {
                    if(!Part.Mesh || !Part.Mesh->IsVisible())continue;
                    if(!Require(Part.Kind!=1 || Part.Masked,TEXT("missing material transition")))return false;
                    if(Part.Kind==1)
                    {
                        const auto& Values=Part.Mesh->GetCustomPrimitiveData().Data;
                        const double Alpha=Piece.Fade*Piece.Fade*(3.-2.*Piece.Fade);
                        if(!Require(!Part.Mesh->bHiddenInGame && FMath::IsNearlyEqual(
                            Values.IsValidIndex(4)?double(Values[4]):0.,Alpha,.001),TEXT("render proxy and wall state differ")))return false;
                    }
                }
            }
            for(int K=0;K<4;++K)
            {
                if(!Require(N[K]>0,TEXT("one side missing")))return false;
                Totals[K]/=N[K];
            }
            UE_LOG(LogGuildTrial,Display,TEXT("Masonry angle | %s yaw=%.2f E=%.3f S=%.3f W=%.3f N=%.3f moving=%d"),
                StageName,S.RoomView>=0?RoomOrbit:Yaw,Totals[0],Totals[1],Totals[2],Totals[3],Transitional);
            if(S.RoomView>=0 && Transitional==0)
            {
                const auto Eye=Set.Root->GetComponentTransform().InverseTransformPosition(Lens->GetComponentLocation());
                const V2 Direction=(V2(Eye)-Court::Core(ViewRoom)).GetSafeNormal();
                for(int K=0;K<4;++K)
                {
                    const auto Dot=V2::DotProduct(Direction,Court::Normal(K));
                    if(Dot>.29 && !Require(Totals[K]>.99,TEXT("near wall stayed up")))return false;
                    if(Dot<-.29 && !Require(Totals[K]<.01,TEXT("far wall failed to return")))return false;
                }
            }
            ++OcclusionSamples;return true;
        };
        if(LinkRaid())
        {
            // Build the detour with real pointer events in the empty 3x3 trial.
            // The dormant spur at 5 stays open so a wrong turn is observable.
            if(Phase!=0)return false;
            static constexpr int DragPath[][2]={{6,10},{10,1},{1,3},{3,4},{4,5}};
            if(!JoinStep)
            {
                if(!Require(S.CanWire() && S.Testing && !S.Wiring && S.Beat==EBeat::Sandbox &&
                    S.Road==TArray<int>({0,4,5,6,7}),TEXT("expected empty linear board")))return true;
                Formal=S.BeforeBox;
                Tap(EKeys::L);Next=Elapsed+.45;
            }
            else if(JoinStep<=int(UE_ARRAY_COUNT(DragPath)))
            {
                if(!Require(S.Wiring && S.Road==TArray<int>({0,4,5,6,7}),TEXT("premature detour")) || !Passages(ExpectedDoors))return true;
                const int FromRoom=DragPath[JoinStep-1][0],ToRoom=DragPath[JoinStep-1][1];
                const auto EndAt=Bay(ToRoom);
                if(!Require(Pointer(Bay(FromRoom),false,false,&EndAt) && WireDrag,TEXT("could not drag between bays")))return true;
                ResolveWireRelease();
                ExpectedDoors^=Court::MaskOf(FromRoom,ToRoom);
                Next=Elapsed+.60;
            }
            else if(JoinStep==6)
            {
                if(!Passages(ExpectedDoors) || !Require(S.Road==TArray<int>({0,4,3,1,10,6,7}) &&
                    Drags==5,TEXT("reroute did not select the straight gallery")))return true;
                Shot(TEXT("00-drawn"));Next=Elapsed+.45;
            }
            else if(JoinStep==7){Tap(EKeys::L);Next=Elapsed+.45;}
            else
            {
                if(!Require(!S.Wiring && S.Data.Doors==ExpectedDoors,TEXT("editor reset the edited path")))return true;
                Trial=S.Data;
                if(Click(Act::Test))Phase=1;
                return true;
            }
            ++JoinStep;
            return true;
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("CourtPairs")))
        {
            // Paired views isolate one doorway. The sandbox accepts temporary
            // disconnections, so no alternate path or adjacent door is needed.
            if(JoinStep==0)
            {
                if(!Require(S.CanWire() && S.Testing && !S.Wiring,TEXT("expected a ready sandbox")))return true;
                Trial=S.Data;
                S.WireAction(Court::EditDoors);
                if(!Require(S.Rewire(0),TEXT("cannot close all doors in the sandbox")))return true;
                ++JoinStep;Next=Elapsed+.45;return true;
            }
            const int DoorOrdinal=(JoinStep-1)/5;
            const int PoseIndex=(JoinStep-1)%5;
            if(DoorOrdinal==Court::Choices)
            {
                if(!PoseIndex)
                {
                    if(!Passages(0) || !Require(S.Rewire(Trial.Doors),TEXT("cannot restore initial door set")))return true;
                    S.EndWire();ResetCam();++JoinStep;Next=Elapsed+.55;return true;
                }
                if(!Passages(Trial.Doors))return true;
                End(S.Data==Trial && !S.Wiring && Photos.Num()==Court::Choices*2,
                    TEXT("14 isolated doors, 28 matched views and sandbox restoration"));return true;
            }
            const auto& Span=Court::Links()[DoorOrdinal];
            ++JoinStep;
            if(!PoseIndex)
            {
                Phase=DoorOrdinal+1;
                const bool AlongX=Court::SideOf(Span.A,Span.Exit(Span.A))%2==0;
                const bool AcrossGap=Span.Out!=Span.In;
                CourtHand=true;HandTilt=AcrossGap?-50.:-43.;
                Yaw=AlongX?-90.:0.;
                Pan=(Span.Exit(Span.A)+Span.Exit(Span.B))*.5+V2(0.,AcrossGap?249.:100.).GetRotated(Yaw);
                Zoom=(AcrossGap?2230.:1790.)/BoardWidth(Size().X/Size().Y,Yaw);
                Next=Elapsed+.96;
            }
            else if(PoseIndex==1 || PoseIndex==3)
            {
                const bool Through=PoseIndex==3;
                if(!Passages(Through?1<<DoorOrdinal:0))return true;
                if(!Through)ComparisonView=Lens->GetComponentTransform();
                else if(!Require(ComparisonView.Equals(Lens->GetComponentTransform(),.1),
                    TEXT("camera changed between matching door views")))return true;
                AuditSnap(FString::Printf(TEXT("%s-%02d-%02d"),Through?TEXT("through"):TEXT("sealed"),Span.A+1,Span.B+1));
            }
            else
            {
                S.WireAction(Court::InspectBay+Span.A);
                S.WireAction(Court::InspectBay+Span.B);
                Next=Elapsed+.70;
            }
            return true;
        }
        switch(JoinStep++)
        {
        case 0:
            if(!Require(S.Beat==EBeat::Sandbox && !S.Wiring && Set.NativeErrors==0 && Set.FadePieces>400 &&
                S.Road==TArray<int>({0,4,5,6,7}),TEXT("bad linear sandbox entry")) || !Passages(Court::Spine))return true;
            Trial=S.Data;AuditSnap(TEXT("line-base"));break;
        case 1:Shot(TEXT("line-ready"));break;
        case 2:Click(Act::InspectCell,Court::EditDoors);break;
        case 3:
            if(!Require(S.Wiring,TEXT("open passage control")))return true;
            Pointer(Bay(6));break;
        case 4:
            if(!Require(S.WireFrom==6,TEXT("select inner hall")))return true;
            Pointer(Bay(10),false,true);break;
        case 5:Pointer(Bay(10),false,true);Shot(TEXT("wire-preview"));break;
        case 6:Pointer(Bay(10));Next=Elapsed+.66;break;
        case 7:if(Passages(WithStraight))Shot(TEXT("wire-complete"));break;
        case 8:ZoomOn(6,10);break;
        case 9:AuditSnap(TEXT("direct-open"));break;
        case 10:Pointer(Bay(6));break;
        case 11:Pointer(Bay(10));Next=Elapsed+.65;break;
        case 12:if(Passages(Court::Spine))AuditSnap(TEXT("direct-closed"));break;
        case 13:
        {
            const auto EndAt=Bay(10);
            if(!Require(Pointer(Bay(6),false,false,&EndAt) && (Mouse-EndAt).Size()<2. && WireDrag,
                TEXT("missing Slate drag release position")))return true;
            // Synthetic offscreen cursor events are followed by the desktop's
            // idle position. Process their actual up event before that tick.
            ResolveWireRelease();Next=Elapsed+.62;break;
        }
        case 14:if(Passages(WithStraight))AuditSnap(TEXT("direct-reopened"));break;
        case 15:Tap(EKeys::Home);Next=Elapsed+.8;break;
        case 16:Pointer(Bay(4));break;
        case 17:Pointer(Bay(8));break;
        case 18:
            if(!Require(S.WireFrom==4 && S.Data.Carved()==WithStraight,TEXT("diagonal bridge slipped through")))return true;
            Pointer(Bay(2));break;
        case 19:if(Passages(WithBook))ZoomOn(4,2);break;
        case 20:AuditSnap(TEXT("bridge-open"));break;
        case 21:Pointer(Bay(2));break;
        case 22:Pointer(Bay(4));Next=Elapsed+.65;break;
        case 23:if(Passages(WithStraight))AuditSnap(TEXT("bridge-closed"));break;
        case 24:Tap(EKeys::Home);Next=Elapsed+.86;break;
        case 25:Click(Act::InspectCell,Court::RestoreSpine);break;
        case 26:
            if(!Require(Trial==S.Data,TEXT("restoring road changed resources")) || !Passages(Court::Spine))return true;
            Click(Act::InspectCell,Court::EditDoors);break;
        case 27:Phase=1;Pointer(Bay(6),false,false,nullptr,true);Next=Elapsed+.87;break;
        case 28:
            if(!Require(S.RoomView==6 && !S.Wiring,TEXT("double click after draw")) || !PoseLog(6,TEXT("front")))return true;
            AuditSnap(TEXT("room-front"));break;
        case 29:KeyEvent(EKeys::E,IE_Pressed);Next=Elapsed+1.055;break;
        case 30:KeyEvent(EKeys::E,IE_Released);Next=Elapsed+.65;break;
        case 31:
            if(!Require(RoomOrbit>73. && RoomOrbit<109.,TEXT("E rotation in single room")) || !PoseLog(6,TEXT("right")))return true;
            AuditSnap(TEXT("room-right"));break;
        case 32:KeyEvent(EKeys::E,IE_Pressed);Next=Elapsed+1.055;break;
        case 33:KeyEvent(EKeys::E,IE_Released);Next=Elapsed+.65;break;
        case 34:
            if(!Require(FMath::Abs(RoomOrbit)>148.,TEXT("180 degree turn")) || !PoseLog(6,TEXT("back")))return true;
            AuditSnap(TEXT("room-back"));break;
        case 35:KeyEvent(EKeys::E,IE_Pressed);Next=Elapsed+1.055;break;
        case 36:KeyEvent(EKeys::E,IE_Released);Next=Elapsed+.65;break;
        case 37:if(PoseLog(6,TEXT("left")))AuditSnap(TEXT("room-left"));break;
        case 38:KeyEvent(EKeys::Q,IE_Pressed);Next=Elapsed+1.055;break;
        case 39:KeyEvent(EKeys::Q,IE_Released);Next=Elapsed+.65;break;
        case 40:
            if(!Require(FMath::Abs(RoomOrbit)>145.,TEXT("Q reverse in single room")) || !PoseLog(6,TEXT("reverse")))return true;
            Tap(EKeys::Home);Next=Elapsed+.7;break;
        case 41:
            if(!Require(FMath::Abs(RoomOrbit)<.01,TEXT("reset spin")) || !PoseLog(6,TEXT("home")))return true;
            AuditSnap(TEXT("room-restored"));break;
        case 42:Click(Act::InspectCell,-1);Next=Elapsed+.72;break;
        case 43:KeyEvent(EKeys::Q,IE_Pressed);Next=Elapsed+1.044;break;
        case 44:KeyEvent(EKeys::Q,IE_Released);Next=Elapsed+.57;break;
        case 45:
            if(!Require(S.RoomView<0 && Yaw<-72. && Yaw>-109.,TEXT("Q rotation in overview")))return true;
            if(PoseLog(6,TEXT("wide-q")))AuditSnap(TEXT("wide-side"));
            break;
        case 46:Tap(EKeys::Home);Next=Elapsed+.58;break;
        case 47:Phase=2;Tap(EKeys::L);Next=Elapsed+.32;break;
        case 48:
        {
            if(!Require(S.Wiring,TEXT("L enters the same editor as the button")))return true;
            // First open the ten optional links, then disconnect the four
            // original ones. Verify the manifested faces before each edit.
            if(!Passages(ExpectedDoors))return true;
            if(ProbeWall==2*Court::Choices)break;
            const int Index=(4+ProbeWall/2)%Court::Choices;
            const auto& Link=Court::Links()[Index];
            const bool Complete=(ProbeWall&1)!=0;
            const int Where=Complete?Link.B:Link.A;
            if(!Require(Pointer(Bay(Where)),TEXT("missing door input")))return true;
            if(Complete)ExpectedDoors^=1<<Index;
            if(!Require(S.Data.Doors==ExpectedDoors && (Complete?S.WireFrom==-1:S.WireFrom==Where),
                TEXT("an adjacent pair did not toggle exactly one link")))return true;
            ++ProbeWall;--JoinStep;break;
        }
        case 49:
            if(!Require(S.Road.IsEmpty(),TEXT("test route should be broken")))return true;
            if(!Require(Click(Act::Test),TEXT("cannot check disconnected entrance")))return true;
            break;
        case 50:
            if(!Require(!S.Combat() && S.Data.Doors==ExpectedDoors,TEXT("campaign entered through closed door")))return true;
            if(!S.Wiring){Tap(EKeys::L);--JoinStep;Next=Elapsed+.32;break;}
            Click(Act::InspectCell,Court::RestoreSpine);break;
        case 51:
            if(!Passages(Court::Spine))return true;
            Tap(EKeys::L);Next=Elapsed+.32;break;
        default:
            if(!Require(!S.Wiring && S.Data==Trial,TEXT("L did not leave the editor cleanly")))return true;
            UE_LOG(LogGuildTrial,Display,TEXT("Masonry editor | checks=%d views=%d drags=%d transition=%d"),
                ConnectSamples,OcclusionSamples,Drags,int(VisitedThroughGlass));
            End(Passages(Court::Spine) && Drags>0 && ConnectSamples>=112 && S.Data==Trial && VisitedThroughGlass,
                TEXT("native 3x3, auto jambs and bridge, undo, Q/E both cameras, full restoration"));break;
        }
        return true;
    }

    void InspectDusk()
    {
        using Step=EBeat;using ActionType=EAct;using Kind=EItem;
        if(TestMasonry())return;
        if(Phase==0)
        {
            if(!Require(Set.Dusk && S.Testing && S.Beat==Step::Sandbox && S.Road.Num()>=5 &&
                (Court::Active()?Set.NightSet!=nullptr:(Set.DuskAssets.Num()==35 && Set.Doors.Num()==17)),TEXT("entry, door or practice configuration")))return;
            if(S.RoomView>=0 && !Photos.Contains(TEXT("01-plan")))
            {
                if(Shot(TEXT("00-in-room")))return;
                Click(ActionType::InspectCell,-1);return;
            }
            if(Court::Active() && !Photos.Contains(TEXT("01-board")))
            {
                const FString Folder=FPaths::ProjectSavedDir()/TEXT("Flow01QA")/Case;
                IFileManager::Get().MakeDirectory(*Folder,true);
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(Folder/TEXT("01-board.png")),false,false);
                Photos.Add(TEXT("01-board"));Next=Elapsed+.35;return;
            }
            if(Shot(TEXT("01-plan")))return;
            if(AuditSills())return;
            Formal=S.BeforeBox;Trial=S.Data;
            if(Court::Active() && !InspectPlates())return;
            if(!Court::Active())for(int I=0;I<Count;++I)
            {
                const auto* Deck=Set.Chambers[I].Surface;
                if(!Require(Deck && Deck->GetStaticMesh()->GetName()==FString(TEXT("SM_DK_Floor"))+
                    Set.Interior(I).Floor,TEXT("wrong paving or parent")))return;
                for(int D=0;D<4;++D)
                {
                    const int J=Vault::Peer(I,D);if(J<0)continue;
                    const V2 Mid=Vault::Site(Vault::Walk(I,J,.5,0.));
                    if(!Require((Mid-Vault::Socket(I,J)).Size()<.01 &&
                        (Mid-Vault::Site(Vault::Walk(J,I,.5,0.))).Size()<.01,TEXT("unpaired crossing")))return;
                }
            }
            if(DuskCourse!=4){if(Click(ActionType::Test))++Phase;return;}
            ++Phase;
        }
        if(DuskCourse==4 && !LinkRaid())
        {
            const int Cycle=(Phase-1)/16,Stage=(Phase-1)%16;
            if(Cycle>=Court::Sites())
            {
                if(S.RoomView>=0){Click(ActionType::InspectCell,-1);return;}
                End(S.Data==Trial && Set.Dusk,Court::Linear()?TEXT("3x3, entry, throne, 14 door pairs, original materials, removal"):Court::Active()?TEXT("9 original interiors, 3 galleries, 13 crossings, lights, base colour, grey and removal"):TEXT("12 interiors, kit IDs, 17 crossings, lamp, albedo, grey, service and removal"));return;
            }
            const auto Tag=[&](const TCHAR* Name){return FString::Printf(TEXT("room-%02d-%s"),Cycle+1,Name);};
            auto Snap=[&](const TCHAR* Name)
            {
                if(Court::Active() && FParse::Param(FCommandLine::Get(),TEXT("CourtPlates")))
                    AuditSnap(Tag(Name));
                else {Capture(Tag(Name));Next=Elapsed+.28;}
                ++Phase;
            };
            auto Hold=[&](){Next=Elapsed+.64;++Phase;};
            auto& Grade=Lens->PostProcessSettings;
            if(Stage==0)
            {
                if(S.RoomView==Cycle){Hold();return;}
                if(S.RoomView<0)Pointer(Screen(Cell(Cycle)),false,false,nullptr,true);
                else Click(ActionType::InspectCell,Cycle);
                return;
            }
            if(!Require(S.RoomView==Cycle && Set.Chambers[Cycle].Node->IsVisible() && Set.Tile[Cycle].Clear->IsVisible(),
                TEXT("room selection or floor visibility")))return;
            const auto& Bay=S.Data.Rooms[Cycle];
            switch(Stage)
            {
            case 1:Snap(TEXT("empty"));return;
            case 2:CourtBuffer(true);Set.PigmentView=true;Hold();return;
            case 3:Snap(TEXT("pigment"));return;
            case 4:CourtBuffer(false);Set.PigmentView=false;Grade.bOverride_ColorSaturation=true;Grade.ColorSaturation=FVector4(1.,1.,1.,0.);Hold();return;
            case 5:Snap(TEXT("grey"));return;
            case 6:if(Court::Active()){Set.LastCourtGrade=-100;}else Grade.bOverride_ColorSaturation=false;Set.LampOverride=Set.Interior(Cycle).Lit?0:1;Hold();return;
            case 7:Snap(TEXT("switch"));return;
            case 8:
                Set.LampOverride=-1;
                if(Cycle==Gate || Cycle==Dais){Phase+=8;return;}
                if(Click(ActionType::FitSlot,int(Kind::Fire)))Hold();
                return;
            case 9:
                if(Require(Bay.Fire() && Set.Tile[Cycle].Embers->IsVisible(),TEXT("fire socket not visible")))Snap(TEXT("fire"));
                return;
            case 10:
                if(Click(ActionType::FitSlot,int(Kind::Slime)))Hold();return;
            case 11:
                if(Require(Bay.Mixed() && Set.Tile[Cycle].Moss->IsVisible(),TEXT("guard not visible")))Snap(TEXT("both"));
                return;
            case 12:if(Click(ActionType::Recover,int(Kind::Fire)))Hold();return;
            case 13:if(Require(Bay.Slime() && !Bay.Fire(),TEXT("wrong trap returned")))Snap(TEXT("guard"));return;
            case 14:if(Click(ActionType::Recover,int(Kind::Slime)))Hold();return;
            case 15:
                if(Require(S.Data==Trial && !Set.Tile[Cycle].Moss->IsVisible() &&
                    !Set.Tile[Cycle].Embers->IsVisible(),TEXT("room did not revert")))Snap(TEXT("cleared"));
                return;
            }
        }
        if(Phase==1)
        {
            if(S.Combat())
            {
                for(const auto& Man:S.Invaders)
                {
                    if(Man.H.Alive() && Man.Room>=0 && Man.Room<Count)
                    {
                        if(LinkRaid())
                        {
                            if(!Require(Man.Trail==S.Road && S.Road==TArray<int>({0,4,3,1,10,6,7}) &&
                                !S.CanWire() && Man.Room!=5 && Man.Team>=0 && Man.Team<5 && Man.Kind>=0 && Man.Kind<3,
                                TEXT("squad failed to keep the user route")))return;
                            const int Bit=1<<(Man.Team*3+Man.Kind);
                            if(Man.Room==10)ThroughStraight|=Bit;
                            if(Man.Room==6 && (ThroughStraight&Bit))ThroughInner|=Bit;
                            if(Man.Room==Dais && (ThroughInner&Bit))ThroughThrone|=Bit;
                        }
                        if(Court::Active() && !(DuskVisits&(1u<<Man.Room)))
                            UE_LOG(LogGuildTrial,Display,TEXT("Night Court | visit %02d at %.2fs %s"),
                                Man.Room+1,S.WaveTime,Court::Site(Man.Room).Name);
                        ++DuskWalks;DuskVisits|=(1u<<Man.Room);
                        if(!Require(S.Data.Open(Man.Room),TEXT("hero crossed a damaged wall")))return;
                    }
                }
                if(!DuskFrozen && S.WaveTime>1.2)
                {
                    if(S.Speed!=0){if(Click(ActionType::Pause))FrozenWave=S.WaveTime;return;}
                    if(!Require(FrozenWave==S.WaveTime,TEXT("actors moved on pause")))return;
                    if(Shot(TEXT("02-pause")))return;
                    if(Court::Active() && !LinkRaid())
                    {
                        if(!DuskGrip)
                        {
                            if(!Require(FollowingDrill(),TEXT("practice camera not tracking")))return;
                            KeyEvent(EKeys::W,IE_Pressed);KeyEvent(EKeys::Q,IE_Pressed);
                            Next=Elapsed+.28;++DuskGrip;return;
                        }
                        if(DuskGrip==1)
                        {
                            KeyEvent(EKeys::W,IE_Released);KeyEvent(EKeys::Q,IE_Released);
                            if(!Require(CourtHand && !FollowingDrill() && FMath::Abs(Yaw)>5.,TEXT("manual control did not detach")))return;
                            Pointer({845.,412.},false,false,nullptr,false,1.f);
                            Next=Elapsed+.38;++DuskGrip;return;
                        }
                        if(DuskGrip==2)
                        {
                            if(Shot(TEXT("02b-oblique")))return;
                            Tap(EKeys::Home);++DuskGrip;return;
                        }
                        if(!Require(FollowingDrill() && !CourtHand && FMath::Abs(Yaw)<.1,TEXT("Home did not resume follow")))return;
                    }
                    DuskFrozen=true;
                }
                if(DuskFrozen && S.Speed!=3){Click(ActionType::Triple);return;}
                if(!FilmCourse())
                {
                    if(S.Teams>=2 && Shot(TEXT("03-march")))return;
                    if(S.Teams>=4 && Shot(TEXT("04-guard")))return;
                }
                if(LinkRaid())
                {
                    if(ThroughInner && Shot(TEXT("04b-crossed")))return;
                }
                else if(S.CanCast())Click(ActionType::Ash);
                if(FilmCourse())RecordCourse();
                return;
            }
            if(!Require(S.Beat==Step::TestEnd && S.Teams==5 && S.Result.Kills+S.Result.Escaped+S.Breaches==15 &&
                S.Data==Trial && DuskFrozen && DuskWalks>0,TEXT("settlement or post-wave inventory")))return;
            if(Court::Active())
            {
                for(int RequiredRoom:Trial.Route())
                    if(!Require((DuskVisits&(1u<<RequiredRoom))!=0,TEXT("a practice party must actually reach every room on this course")))return;
            }
            if(LinkRaid())
            {
                if(!Require(ThroughStraight==0x7fff && ThroughInner==ThroughStraight && ThroughThrone==ThroughInner &&
                    S.Data.Doors==ExpectedDoors,TEXT("not all 15 reached the throne via the new north door")))return;
                UE_LOG(LogGuildTrial,Display,TEXT("Masonry detour | changes=%d schedule=%04x straight=%04x inner=%04x throne=%04x"),
                    Drags,ExpectedDoors,ThroughStraight,ThroughInner,ThroughThrone);
            }
            if(Shot(TEXT("05-report")))return;
            UE_LOG(LogGuildTrial,Display,TEXT("Dusk waves | course=%d samples=%d visited=%03x | killed=%d left=%d breaches=%d"),
                DuskCourse,DuskWalks,DuskVisits,S.Result.Kills,S.Result.Escaped,S.Breaches);
            if(Click(ActionType::Done))++Phase;
            return;
        }
        if(Phase==2){if(Click(ActionType::Sandbox))++Phase;return;}
        End(!S.Testing && S.Data==Formal,TEXT("five parties, pause, 3x, approach, rollback"));
    }
