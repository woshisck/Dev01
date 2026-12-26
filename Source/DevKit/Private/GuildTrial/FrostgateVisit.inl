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
        switch(Phase)
        {
        case 0:
            if(Elapsed<5.)return;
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
            if(!Shot(TEXT("29-all")))End(true,TEXT("twelve rooms, seventeen links, two repair flows, live shortcut, mixed defence and rotation"));
            break;
        default:End(false,TEXT("unknown castle phase"));break;
        }
    }
