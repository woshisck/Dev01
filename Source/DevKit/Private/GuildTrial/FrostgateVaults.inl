    // A room owns a single physical hierarchy. The close camera isolates it
    // in place. Neither its material nor its fixture actors are ever swapped.
    struct FVault
    {
        USceneComponent *Node=nullptr,*North=nullptr,*East=nullptr,*West=nullptr,*Rear=nullptr;
        USceneComponent *Well=nullptr,*Bridge=nullptr,*Passage=nullptr,*Wicket=nullptr;
        USceneComponent *Moon=nullptr,*Approach=nullptr,*Paving=nullptr;
        USceneComponent *Swords=nullptr,*Sentry=nullptr,*Corral=nullptr,*Armory=nullptr;
        USceneComponent *Sill[4]{}, *Vent=nullptr;
        UStaticMeshComponent *Bar[2]{}, *SideHead[2]{}, *Head=nullptr;
    };
    FVault Chambers[Count];
    USceneComponent* Crossings=nullptr;
    USceneComponent* OverviewEdge=nullptr;
    USceneComponent* FocusBack=nullptr;
    int LensRoom=-1;
    bool Joined=false;
    V2 Plan(V2 P)const{return Joined?Vault::Site(P):P;}
    FVector Placed(V2 P,double Z=0)const{return XYZ(Plan(P),Z);}
    V2 PortalSite()const{return OldGallery?HallSeal:Vault::ReturnSeal();}
    const FTile& Viewed(int I)const{return OldGallery?Detail:Tile[I];}
    void BuildVault(int I)
    {
        auto& M=Chambers[I];auto& T=Tile[I];
        const V2 OriginXY=Vault::Centre(I);
        M.Node=Group(XYZ(OriginXY),Keep,FName(*FString::Printf(TEXT("Vault_%02d"),I)));
        auto* G=M.Node;
        FrostPiece(G,TEXT("Foot"));
        FrostPiece(G,TEXT("Martlet"));
        T.Clear=Group({},G);
        // The newest .blend uses the same wall and plinths in the damaged
        // rooms. Keep them in place while the floor and fittings are repaired.
        M.North=Group({},G);
        M.East=Group({},G);
        M.West=Group({},G);
        M.West->SetRelativeScale3D({-1.,1.,1.});
        M.Rear=Group({0,230,0},G);
        FrostPiece(M.Rear,TEXT("Chemin"));
        M.Bridge=Group({},T.Clear);
        FrostPiece(M.Bridge,TEXT("Bascule"));
        // Directions N, E, S, W. Sills are separate from floor and furniture.
        const FVector Stops[]={{-253,-228,0},{424,0,0},{-253,226,0},{-424,0,0}};
        for(int J=0;J<4;++J)
        {
            M.Sill[J]=Group(Stops[J],G);
            FrostPiece(M.Sill[J],TEXT("Bolted"),{},J%2?90.:0.);
        }
        for(int J=0;J<2;++J)
        {
            auto* Wall=J?M.West:M.East;
            FrostPiece(Wall,TEXT("Flank"));
            M.SideHead[J]=FrostPiece(Wall,TEXT("FlankArch"));
            M.Bar[J]=FrostPiece(Wall,TEXT("Portcullis"));
        }
        if(I!=Gate)
        {
            M.Wicket=Group({},M.North);
            FrostPiece(M.Wicket,TEXT("Wicket"));
            M.Passage=Group({},T.Clear);
            FrostPiece(M.Passage,TEXT("Landing"));
            M.Approach=Group({},M.North);
            FrostPiece(M.Approach,TEXT("Hall"));
        }
        M.Head=FrostPiece(M.North,TEXT("RibArch"));
        for(auto* Kind:{TEXT("Rib"),TEXT("Sky"),TEXT("Shafts")})FrostPiece(M.North,Kind);
        M.Moon=Group({},M.North);
        FrostPiece(M.Moon,TEXT("Dust"));
        if(I==Gate || I==Dais)
        {
            // The crown and the gate have their own architecture and receivers
            // but accept exactly the same east, west and south joins.
            FrostPiece(T.Clear,I==Gate?TEXT("CourtFloor"):TEXT("RoyalFloor"));
            FrostPiece(T.Clear,I==Gate?TEXT("RavenGate"):TEXT("Thorn"));
            if(I==Dais)FrostPiece(M.North,TEXT("Swords"));
            Lamp(T.Clear,{-57,-66,302},{.30f,.55f,1.f},I==Gate?12.f:6.f,373.f);
            for(double SideSign:{-1.,1.})
                Lamp(T.Clear,I==Gate?FVector(SideSign*209,-96,133):FVector(SideSign*207+52,-38,147),
                    I==Gate?FLinearColor(.085f,.63f,1.f):FLinearColor(1.f,.33f,.076f),7.5f,169.f);
            return;
        }
        M.Paving=FrostPiece(T.Clear,TEXT("Diagonal"));
        M.Swords=FrostPiece(M.North,TEXT("Swords"));
        M.Corral=FrostPiece(M.North,TEXT("Corral"));
        M.Sentry=FrostPiece(M.North,TEXT("Sentry"));
        if(I==4)
        {
            // The well cuts into the south connection. The intact version
            // must replace both the shaft and its receiver when the road opens.
            M.Well=Group({},T.Clear);
            FrostPiece(M.Well,TEXT("GaolFloor"));
            FrostPiece(M.Well,TEXT("Gaol"));
        }
        if(I==9)M.Armory=FrostPiece(T.Clear,TEXT("Armory"));
        Sockets(T);
        // The two plinths and the impact at the actual entrance share the
        // same jet clock in close view and on the board.
        M.Vent=Group({},T.Plumes);
        FrostPiece(M.Vent,TEXT("Flame"),{},180.,.64);
        Lamp(M.Vent,{0,0,60},{1.f,.18f,.02f},18.f,197.f);
        Lamp(T.Clear,{63,-92,234},{.32f,.60f,1.f},14.f,392.f);
        Lamp(T.Clear,{-361,-142,170},{1.f,.56f,.194f},6.f,132.f);
        Lamp(T.Clear,{337,126,197},{1.f,.56f,.19f},5.f,120.f);
        T.Debris=Group({},G);
        static const TCHAR* Broken[]={TEXT("Bellfall"),TEXT("Chasm"),TEXT("Effigy"),TEXT("Crane"),TEXT("Crypt")};
        static const TCHAR* Paving[]={TEXT("BellFloor"),TEXT("ChasmFloor"),TEXT("Diagonal"),TEXT("CraneFloor"),TEXT("CryptFloor")};
        const int Variant=Vault::Damage(I);
        FrostPiece(T.Debris,Broken[Variant]);
        FrostPiece(T.Debris,Paving[Variant]);
        Lamp(T.Debris,{0,33,232},{.22f,.40f,.82f},8.f,346.f);
        if(Variant==1)Lamp(T.Debris,{82,-41,52},{.027f,.51f,1.f},6.f,195.f);
    }
    void FrostBoard()
    {
        FrostPiece(Keep,TEXT("Abyss"),{0,0,-367},0.,1.98);
        Crossings=Group({},Keep);
        OverviewEdge=Group({},Keep);
        for(int I=0;I<Count;++I)
        {
            BuildVault(I);
            const V2 OriginXY=Vault::Centre(I);
            FrostPiece(OverviewEdge,TEXT("StringCourse"),XYZ(OriginXY));
            if(I/Cols==Rows-1)FrostPiece(OverviewEdge,TEXT("Chemin"),XYZ(OriginXY+V2(0,245.)));
            for(const int J:{I+1,I+Cols})
            {
                if(J>=Count || (J==I+1 && J%Cols==0))continue;
                auto* Stop=Group(XYZ(Vault::Socket(I,J)),Crossings);
                FrostPiece(Stop,TEXT("Bolted"),{},J==I+1?90.:0.);
                Doors.Add({I,J,Stop});
            }
        }
        check(Doors.Num()==Rows*(Cols-1)+(Rows-1)*Cols);
        for(int Row=0;Row<=Rows;++Row)for(int Col=0;Col<=Cols;++Col)
        {
            const double X=(Col-Cols*.5)*Vault::PitchX,Y=(Row-Rows*.5)*Vault::PitchY;
            FrostPiece(OverviewEdge,TEXT("Spur"),{X,Y,0});
        }
        FocusBack=Group({},Keep);
        for(auto& ShadowPool:Contact)ShadowPool=FrostPiece(FocusBack,TEXT("Shade"));
        UE_LOG(LogGuildTrial,Display,TEXT("FrostgateRooms05 | %d physical rooms | %d shared edges | %.0f x %.0f"),
            Count,Doors.Num(),Vault::PitchX,Vault::PitchY);
        UE_LOG(LogGuildTrial,Display,TEXT("Frostgate Rooms | Rib + Diagonal + Fang | 5 ruin types | independent fixtures"));
    }
    void Sections(const FRun& S,double Yaw)
    {
        // Cut away the near wall for the visitor shot without entering build
        // mode, which owns its own camera, hit testing and room HUD.
        const bool Audience=S.Beat==EBeat::Audience;
        const int DetailRoom=Audience?Dais:S.RoomView;
        const bool Focused=DetailRoom>=0;
        const double Turn=FMath::DegreesToRadians(Audience?Yaw+21.:Focused?22.33:Yaw);
        const bool Face=FMath::Cos(Turn)>-.24;
        const bool Right=FMath::Sin(Turn)>=-.07;
        Show(Crossings,!Focused);Show(OverviewEdge,!Focused);
        Show(FocusBack,Focused);
        LensRoom=DetailRoom;
        for(int I=0;I<Count;++I)
        {
            auto& M=Chambers[I];
            const bool Here=!Focused || DetailRoom==I;
            Show(M.Node,Here);
            if(!Here)continue;
            const bool Whole=S.Data.Open(I);
            auto& T=Tile[I];
            Show(T.Clear,Whole);Show(T.Debris,!Whole);
            const bool N=Whole && I>=Cols && S.Data.Open(I-Cols);
            const bool E=Whole && I%Cols<Cols-1 && S.Data.Open(I+1);
            const bool D=Whole && I+Cols<Count && S.Data.Open(I+Cols);
            const bool W=Whole && I%Cols>0 && S.Data.Open(I-1);
            Show(M.Sill[0],(!N && I!=Gate) && (!Face || !Whole));
            Show(M.Sill[1],!E && (!Right || !Whole));
            Show(M.Sill[2],!D && (!Focused || !Whole));
            Show(M.Sill[3],!W && (!Focused || !Whole) && (Right || !Whole));
            Show(M.Rear,!Face);
            // When looking back into the castle keep its actual throne and gate.
            Show(M.North,Face || I==Gate || I==Dais);
            // Each open gate keeps its threshold and jambs at both zoom levels.
            // Remove the load-bearing arch only where it would hide traffic.
            Show(M.East,Right);
            Show(M.West,!Right);
            Show(M.Bridge,D);
            const bool Well=Whole && I==4 && !D;
            const FChamber& R=S.Data.Rooms[I];
            const bool Store=I==9 && R.Empty();
            Show(M.Well,Well);
            Show(M.Paving,Whole && !Well);
            Show(M.Armory,Store);
            if(Face)
            {
                const bool Cell=Whole && R.Slime() && !Well;
                const bool Empty=R.Empty() && !Well && !Store;
                Show(M.Sentry,Empty);
                Show(M.Corral,Cell);
                Show(M.Swords,Whole?(!Empty && !Store && !Cell):Vault::Damage(I)==1);
            }
            if(M.Vent && S.Jets[I]>0.)
            {
                const int K=S.Road.Find(I);
                if(K>0)
                {
                    const int From=S.Road[K-1];
                    V2 Jet=Vault::Socket(From,I)-Vault::Centre(I);
                    if(From%Cols==I%Cols)Jet.Y=Jet.Y<0?-163.:152.;
                    else Jet.X=Jet.X<0?-353.:348.;
                    M.Vent->SetRelativeLocation(XYZ(Jet,8.));
                }
            }
            Show(M.Passage,N);
            if(Face || I==Dais)
            {
                Show(M.Head,(Focused && !S.Combat()) || !N);
                Show(M.Wicket,!N);
                Show(M.Approach,N && Focused);
                if(M.Moon)M.Moon->SetRelativeLocation({1.5*FMath::Cos(S.Time*.44+I),0,4.2*FMath::Sin(S.Time*.63+I)});
            }
            for(int J=0;J<2;++J)
            {
                auto* Grill=M.Bar[J];
                if(!Grill || Right!=(J==0))continue;
                const bool Lift=J?W:E;
                Show(M.SideHead[J],(Focused && !S.Combat()) || !Lift);
                Grill->SetRelativeLocation({0,0,Lift?193.:0.});
                // The teeth disappear into the lintel in the joined view.
                Show(Grill,!Lift);
            }
        }
        if(Focused)FocusBack->SetRelativeLocation(XYZ(Vault::Centre(DetailRoom)));
    }
