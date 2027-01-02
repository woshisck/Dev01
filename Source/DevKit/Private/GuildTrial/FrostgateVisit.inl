    // Start through the public launcher. Click and inspect the same room
    // roots, open a shortcut, then verify that its fixtures survive a raid.
    bool Joints()
    {
        if(Set.OldGallery || Set.Doors.Num()!=Rows*(Cols-1)+Cols*(Rows-1))return false;
        for(int I=0;I<Count;++I)
        {
            const auto& M=Set.Chambers[I];
            const auto& T=Set.Tile[I];
            if(!M.Node || !M.Node->IsVisible() || T.Clear->IsVisible()!=S.Data.Open(I))return false;
            if(!M.Node->GetRelativeLocation().Equals(Art::FDiorama::XYZ(Vault::Centre(I)),.001))return false;
            if(T.Debris && T.Debris->IsVisible()==T.Clear->IsVisible())return false;
            if(!M.Surface || !M.Surface->GetStaticMesh() || M.Surface->IsVisible()!=S.Data.Open(I))return false;
            const bool Slate=FParse::Param(FCommandLine::Get(),TEXT("FrostgatePractice")) &&
                             FParse::Param(FCommandLine::Get(),TEXT("SlateRooms"));
            if(Vault::Ash())
            {
                // Read the actual deck edges and camera schedule after every repair.
                const UStaticMesh* Shape=M.Surface->GetStaticMesh();
                const FBox Box=Shape->GetBoundingBox().TransformBy(M.Surface->GetRelativeTransform());
                if(!FMath::IsNearlyEqual(Box.Min.X,-Vault::West(I),.03) ||
                   !Box.Max.Equals({Vault::EastEdge(I),600.,0.},.03) || !FMath::IsNearlyEqual(Box.Min.Y,-600.,.03))return false;
                if(Set.Ward.Cells[I].Lights.Num()!=5 || !M.Surface->GetMaterial(0) ||
                   !M.Surface->GetMaterial(0)->GetName().StartsWith(TEXT("MI_AW_")))return false;
                if(I!=Gate && I!=Dais && !M.BrokenFloor)return false;
            }
            else if(Slate)
            {
                // The practice set has two continuous receivers. Check the
                // actual mesh, material, top plane and footprint on each visit.
                const UStaticMesh* Deck=M.Surface->GetStaticMesh();
                const FString Field=I==4?TEXT("SM_SC_WellField"):TEXT("SM_SC_Field");
                const FBox Box=Deck->GetBoundingBox();
                if(Deck->GetName()!=Field || !M.Surface->GetMaterial(0) ||
                   M.Surface->GetMaterial(0)->GetName()!=TEXT("M_SC_Field") ||
                   !Box.Max.Equals({412.5,212.5,0.},.01) || !Box.Min.Equals({-412.5,-212.5,-17.1},.01) ||
                   !M.Surface->GetRelativeTransform().Equals(FTransform::Identity,.001))return false;
                if(I!=Gate && I!=Dais)
                {
                    const bool Hole=I==1 || I==8 || I==10 || I==11;
                    const FString Before=Hole?FString::Printf(TEXT("SM_FG_V%02dBreach"),I+1):Field;
                    if(!M.BrokenFloor || !M.BrokenFloor->GetStaticMesh() ||
                       M.BrokenFloor->GetStaticMesh()->GetName()!=Before)return false;
                }
            }
            else if(M.Surface->GetStaticMesh()->GetName()!=FString::Printf(TEXT("SM_FG_V%02dFloor"),I+1))return false;
            if(M.BrokenFloor && M.BrokenFloor->IsVisible()==M.Surface->IsVisible())return false;
            if(M.Winch && M.Winch->IsVisible()!=(S.Data.Open(I) && !S.Data.Open(I+Cols)))return false;
            for(int D=0;D<4;++D)
            {
                const int J=Vault::Peer(I,D);
                const bool Linked=J>=0;
                if(!M.Wall[D] || !!M.Header[D]!=(Linked || (I==Gate && D==0)) || !!M.Leaf[D]!=Linked)return false;
                if(!Linked)continue;
                const auto Sill=Art::FDiorama::XYZ(Vault::Sill(I,D));
                if(!M.Leaf[D]->GetRelativeLocation().Equals(Sill,.01))return false;
                const bool Through=S.Data.Open(I) && S.Data.Open(J);
                if(Through && (M.Leaf[D]->IsVisible() || M.Header[D]->IsVisible()))return false;
                if(Slate)
                {
                    int BackCount=0;
                    for(USceneComponent* Child:M.Leaf[D]->GetAttachChildren())
                    {
                        auto* Plate=Cast<UStaticMeshComponent>(Child);
                        if(!Plate || !Plate->GetStaticMesh() || Plate->GetStaticMesh()->GetName()!=TEXT("SM_SC_GateBack"))continue;
                        if(Plate->IsVisible()!=M.Leaf[D]->IsVisible() || (Through && Plate->IsVisible()))return false;
                        ++BackCount;
                    }
                    if(BackCount!=1)return false;
                }
                if((D==1 || D==2) && (!M.Return[D] || M.Return[D]->IsVisible()!=Through))return false;
            }
            if(I==Gate || I==Dais || !S.Data.Open(I))continue;
            if(!T.Embers || !T.Moss || !T.Body || T.Embers->IsVisible()!=S.Data.Rooms[I].Fire() ||
                T.Moss->IsVisible()!=S.Data.Rooms[I].Slime())return false;
        }
        for(const auto& D:Set.Doors)
        {
            const bool Open=S.Data.Open(D.L) && S.Data.Open(D.R);
            if(Open==D.Stop->IsVisible())return false;
            if(!D.Stop->GetRelativeLocation().Equals(Art::FDiorama::XYZ(Vault::Socket(D.L,D.R)),.001))return false;
            if(Open && D.R-D.L==Cols && (!Set.Chambers[D.R].Passage->IsVisible() || Set.Chambers[D.R].Wicket->IsVisible() ||
                !Set.Chambers[D.L].Bridge->IsVisible()))return false;
            if(Open && D.R==D.L+1 && Set.Chambers[D.L].Bar[0]->IsVisible())return false;
            for(double Lane:{-88.,0.,88.})for(int L:{D.L,D.R})
            {
                const int R=D.L+D.R-L;
                const V2 Mid=Vault::Socket(L,R);
                const int Dir=R-L==Cols?2:L-R==Cols?0:R>L?1:3;
                const V2 GatePoint=Vault::Centre(L)+Vault::Sill(L,Dir);
                const V2 Local=Vault::Sill(L,Dir);
                const double AtDoor=(Dir%2)?FMath::Abs(Local.X)/Vault::PitchX:FMath::Abs(Local.Y)/Vault::PitchY;
                const V2 Feet=Vault::Site(Vault::Walk(L,R,AtDoor,Lane));
                if((GatePoint-Feet).Size()>68.)return false;
                const V2 Mark=Vault::Site(Vault::Walk(L,R,.5,Lane));
                if((Mark-Mid).Size()>70.)return false;
                for(int T=0;T<=100;++T)
                {
                    const int Index=CellAt(Vault::Walk(L,R,.01*T,Lane));
                    if(Index!=L && Index!=R)return false;
                }
            }
        }
        return true;
    }
    void VisitFort()
    {
        using E=EAct;using It=EItem;
        auto Double=[&](int I){return Pointer(Screen(Cell(I)),false,false,nullptr,true);};
        auto Move=[&](bool OK){if(OK){++Phase;Next=Elapsed+.62;}};
        auto CheckRoom=[&](int I)
        {
            if(I!=S.RoomView || !Set.Chambers[I].Node->IsVisible() || !Set.WasDetail)return false;
            for(int J=0;J<Count;++J)if(J!=I && Set.Chambers[J].Node->IsVisible())return false;
            return true;
        };
        if(Phase>=1 && Phase<=24)
        {
            const int I=(Phase-1)/2;
            if(Phase%2)
            {
                if(!Require(S.RoomView<0 && Joints(),TEXT("visible modules, links and fittings")))return;
                Move(Double(I));return;
            }
            if(!Require(CheckRoom(I),TEXT("physical room under pointer")))return;
            if(!Shot(*FString::Printf(TEXT("room-%02d"),I)))Move(Click(E::InspectCell,-1));
            return;
        }
        if(Phase>=45 && Phase<=54)
        {
            constexpr int Rebuilt[]={1,3,8,10,11};
            const int I=Rebuilt[(Phase-45)/2];
            if(Phase%2)
            {
                if(!Require(S.RoomView<0 && Joints(),TEXT("restored connections before re-entry")))return;
                Move(Double(I));return;
            }
            const auto& M=Set.Chambers[I];
            if(!Require(CheckRoom(I) && M.Surface->IsVisible() && !Set.Tile[I].Debris->IsVisible() &&
                (!M.BrokenFloor || !M.BrokenFloor->IsVisible()),TEXT("repaired floor in room camera")))return;
            if(!Shot(*FString::Printf(TEXT("repaired-%02d"),I+1)))Move(Click(E::InspectCell,-1));
            return;
        }
        switch(Phase)
        {
        case 0:
            if(Elapsed<5.)return;
            if(S.RoomView>=0)
            {
                int32 Requested=0;
                if(!Require(FParse::Value(FCommandLine::Get(),TEXT("VesperRoom="),Requested) &&
                    CheckRoom(Requested-1),TEXT("requested Vesper room on first frame")))return;
                if(!Shot(TEXT("vesper-open")) && Click(E::InspectCell,-1))
                {
                    // The back button occupies the inventory position on the board.
                    Pointer({32.,66.},false,true);
                    Next=Elapsed+.62;
                }
                return;
            }
            if(!Require(S.Testing && S.RoomView<0 && Joints() && S.Road==TArray<int>{0,4,5,6,7},TEXT("opening layout")))return;
            for(int I=0;I<Count;++I)
            {
                const auto Pt=Screen(Cell(I));
                UE_LOG(LogGuildTrial,Display,TEXT("Frostgate map %d %.2f %.2f"),I,Pt.X,Pt.Y);
                if(!Require(CellAt(Plane(Pt))==I && At(Pt).Act==E::Nothing,TEXT("room input projection")))return;
            }
            Trial=S.Data;Move(Shot(TEXT("00-fort")));break;
        case 25:Move(Pointer(Screen(Cell(1))));break;
        case 26:
            if(!Require(S.Focus==1 && !S.Data.Open(1),TEXT("ruin focus")))return;
            if(!Shot(TEXT("21-inspect")))Move(Click(E::InspectCell,1));break;
        case 27:Move(CheckRoom(1) && Click(E::Repair));break;
        case 28:
            if(!Require(CheckRoom(1) && S.CanDress(1) && S.Data.Rooms[1].Empty() && S.Data.Gold==Trial.Gold &&
                        S.Road==TArray<int>{0,1,2,6,7},TEXT("new shortcut after clearing")))return;
            if(!Shot(TEXT("22-rebuilt")))Move(Click(E::FitSlot,int(It::Fire)));break;
        case 29:Move(Click(E::FitSlot,int(It::Slime)));break;
        case 30:
            if(!Require(S.Data.Rooms[1].Mixed() && Set.Tile[1].Moss->IsVisible() && Set.Tile[1].Embers->IsVisible(),
                TEXT("mixed fittings in rebuilt room")))return;
            if(!Shot(TEXT("23-refitted")))Move(Click(E::InspectCell,-1));break;
        case 31:
            if(!Require(Joints() && S.Data.Rooms[4]==Trial.Rooms[4],TEXT("three adjacent links, other modules preserved")))return;
            if(!Shot(TEXT("24-shortcut")))Move(Click(E::Test));break;
        case 32:
            if(S.Beat==EBeat::TestEnd){Move(Click(E::Done));break;}
            if(S.Jets[1]>.17 && S.Jets[1]<.62 && !Photos.Contains(TEXT("25-fire")))Shot(TEXT("25-fire"));
            if(S.Clash==1 && !Photos.Contains(TEXT("26-guard")))Shot(TEXT("26-guard"));
            break;
        case 33:
            if(!Require(S.Data.Rooms[1].Mixed() && Photos.Contains(TEXT("25-fire")) &&
                 Photos.Contains(TEXT("26-guard")) && Joints(),TEXT("new route triggers both fixtures and restores")))return;
            KeyEvent(EKeys::E,IE_Pressed);Next=Elapsed+.34;++Phase;break;
        case 34:
            KeyEvent(EKeys::E,IE_Released);++Phase;Next=Elapsed+.46;break;
        case 35:
            if(!Require(Yaw>10. && CellAt(Plane(Screen(Cell(10))))==10,TEXT("rotated input")))return;
            if(!Shot(TEXT("27-oblique"))){Tap(EKeys::Home);++Phase;}break;
        case 36:
            if(!Require(FMath::Abs(Yaw)<.1,TEXT("restore camera")))return;
            Move(Pointer(Screen(Cell(3))));break;
        case 37:Move(Click(E::Repair));break;
        case 38:
            if(!Require(S.Road==TArray<int>{0,1,2,3,7} && Joints(),TEXT("northern procession")))return;
            if(!Shot(TEXT("28-north")))Move(Pointer(Screen(Cell(8))));break;
        case 39:Move(Click(E::Repair));break;
        case 40:Move(Pointer(Screen(Cell(10))));break;
        case 41:Move(Click(E::Repair));break;
        case 42:Move(Pointer(Screen(Cell(11))));break;
        case 43:Move(Click(E::Repair));break;
        case 44:
            if(!Require(Joints(),TEXT("complete board links")))return;
            for(int I=0;I<Count;++I)if(!Require(S.Data.Open(I),TEXT("open floor")))return;
            Move(Shot(TEXT("29-all")));break;
        case 55:
            if(!Require(S.RoomView<0 && Joints(),TEXT("board after five repair visits")))return;
            UE_LOG(LogGuildTrial,Display,TEXT("Vesper verified | 17 double-ended thresholds | 3 lanes | 5 restored rooms | moving windlass"));
            End(true,TEXT("twelve rooms, seventeen links, five repairs, live shortcut, mixed defence and rotation"));
            break;
        default:End(false,TEXT("unknown castle phase"));break;
        }
    }
