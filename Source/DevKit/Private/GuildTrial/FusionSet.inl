    // Simulation-driven props mount on the imported Night Raven set.
    USceneComponent *CropBases[2]{},*Blooms[2]{},*Wheat[2]{},*BreadTray=nullptr,*Rise=nullptr,
        *CofferBody=nullptr,*LureBody=nullptr,*Breath=nullptr,*HammerHead=nullptr;
    USceneComponent *MistSwirl=nullptr,*ImpBody=nullptr;
    UStaticMeshComponent* Vents[18]{};
    RavenCast::FNightRose Ambusher;
    #include "GuildTrial/NightRaven.inl"
    void TradeFloor(USceneComponent* R)
    {
        BuildInn();
        if(StoryCast)SpawnNursery();
        // Fermentation and crops follow the existing game state.
        R=CellarSet;
        if(!BakerIdle)
        {
            Rise=Group({-488,-394,108},Worktops[0]);
            Piece(Rise,Cloth,{0,0,0},{78,35,27},Ball);
            BreadTray=Group({-471,-363,114},Worktops[0]);
            Piece(BreadTray,Wood,{0,0,0},{146,63,8});
            for(double X:{-48.,0.,48.})Loaf(BreadTray,{X,0,12});
        }
        auto* Garden=Group(XYZ(Herbs,32),Worktops[1]);
        for(int I=0;I<2;++I)
        {
            CropBases[I]=Group({I?23.:-32.,0,0},Garden);
            Wheat[I]=Group({},CropBases[I]);Blooms[I]=Group({},CropBases[I]);
            for(int K=-2;K<=2;++K)
            {
                const double X=K*9.,Y=(K%2)?-8.:8.,H=77+K*5.;
                for(auto* Stem:{Wheat[I],Blooms[I]})
                {
                    Piece(Stem,Jade,{X,Y,H*.5},{4,4,H},Drum);
                    Piece(Stem,Leaf,{X+7,Y,H*.69},{10,16,32},Ball,FRotator(0,0,37));
                }
                Piece(Wheat[I],Gold,{X,Y,H},{13,13,39},Ball);
                for(int P=0;P<4;++P)
                {
                    const V2 Offset=V2(10,0).GetRotated(90.*P);
                    Piece(Blooms[I],Violet,{X+Offset.X,Y+Offset.Y,H},{15,15,13},Ball);
                }
                Piece(Blooms[I],TubeLight,{X,Y,H+7},{10,10,10},Ball);
            }
        }
        Breath=Group({},Machines[3]);
        for(int K=-1;K<=1;++K)Piece(Breath,Teal,{K*26.,7.+K*12,K?4.:11.},{10,10,12},Ball);
        auto* Chest=Group({0,0,0},Keep);CofferBody=Chest;
        Piece(Chest,Hide,{0,0,31},{142,98,62});Piece(Chest,Wood,{0,0,67},{146,101,45},Ball);
        for(double X:{-52.,52.})Piece(Chest,Gold,{X,0,45},{15,102,89});
        Piece(Chest,Gold,{0,50,52},{143,7,10});Piece(Chest,Amber,{0,55,41},{33,10,27});
        for(double X:{-49.,-17.,24.,76.})Piece(Chest,Gold,{X,80+X*.16,7},{34,34,12},Drum);
        LureBody=Group({0,0,0},Keep);
        Piece(LureBody,Ochre,{0,0,28},{80,74,63},Ball);
        Piece(LureBody,Gold,{0,0,56},{48,43,13},Drum);
        Piece(LureBody,Grain,{0,0,71},{57,53,21},Drum);
        Piece(LureBody,Gold,{0,33,29},{29,9,29},Ball);
        // Short-lived cues stay in world space. They follow the same camera
        // and stop with simulation time, without obscuring names and health.
        MistSwirl=Group({0,0,0},Keep);
        for(int I=0;I<18;++I)Vents[I]=Part(MistSwirl,I%3?Aqua:Ice,{0,0,0},{10,9,9},Ball);
        ImpBody=Group({0,0,0},Keep);
        if(StoryCast && Ambusher.Spawn(Actor,ImpBody,.82))return;
        // Keep the original primitive for a legacy art kit without 14B.
        Piece(ImpBody,Wine,{0,0,0},{63,48,53},Ball);
        for(double SideSign:{-1.,1.})
        {
            Piece(ImpBody,Bone,{SideSign*23.,0,26},{11,13,28},Ball,FRotator(0,0,SideSign*21.));
            Piece(ImpBody,Fire,{SideSign*12.,21,2},{12,9,15},Ball);
            Piece(ImpBody,Plum,{SideSign*45.,-6,6},{55,12,22},Ball,FRotator(0,0,SideSign*29.));
        }
        Piece(ImpBody,Gold,{0,22,-16},{22,8,19},Ball);
    }
    void UpdateShop(const FRun& S)
    {
        const auto& P=S.Pub;
        if(StoryCast)CareForGel(S);
        Show(CofferBody,!S.Inn() && S.TreasureCell()>=0 && (S.RoomView<0 || S.RoomView==S.TreasureCell()));
        if(!S.Inn() && S.TreasureCell()>=0)CofferBody->SetRelativeLocation(Placed(Cell(S.TreasureCell()),8));
        Show(LureBody,!S.Inn() && S.Lure>=0 && (S.RoomView<0 || S.RoomView==S.Lure) && !S.Testing && (S.Planning() || S.Combat()));
        if(!S.Inn() && S.Lure>=0)LureBody->SetRelativeLocation(Placed(Cell(S.Lure)+V2(-97.,79.),12+3*FMath::Sin(S.Time*4)));
        const bool Fog=S.RaidActive() && S.Combat() && S.MistLeft>0;
        Show(MistSwirl,Fog);
        if(Fog)
        {
            const double T=4.-S.MistLeft;
            V2 OriginSum=V2::ZeroVector;
            int Moving=0;
            for(const auto& Hero:S.Heroes)if(Hero.Forward()){OriginSum+=Hero.At;++Moving;}
            MistSwirl->SetRelativeLocation(Placed(OriginSum/double(FMath::Max(1,Moving))));
            for(int I=0;I<18;++I)
            {
                const double Lift=FMath::Frac(T*.54+I/18.);
                const double Turn=I*.349066+T*2.4;
                const double Radius=111.+29.*FMath::Sin(2.*Turn+T);
                const double Fade=FMath::Min(1.,S.MistLeft*3.)*FMath::Sin(Lift*PI);
                Vents[I]->SetRelativeLocation({Radius*FMath::Cos(Turn),Radius*FMath::Sin(Turn),10.+Lift*117.});
                Vents[I]->SetRelativeRotation(FRotator(7.,FMath::RadiansToDegrees(Turn)+90.,0));
                Vents[I]->SetRelativeScale3D({.6*Fade,.099*Fade,.085*Fade});
            }
        }
        const bool Flying=S.RaidActive() && S.Combat() && S.ImpLeft>0;
        Show(ImpBody,Flying);
        if(Flying && Ambusher.IsReady())
        {
            // ImpTarget stays locked to the successful strike even after a kill.
            // The countdown already accounts for pause, time scale and raid end.
            const double Elapsed=1.25-S.ImpLeft;
            const double Escape=Vault::Smooth((Elapsed-.36)/.89);
            const V2 Target=Plan(S.ImpTarget);
            // Approach from the open side of this room. Keep contact within
            // the wing's 125 cm reach, clear of the cutaway front wall.
            const int Room=CellAt(S.ImpTarget);
            const V2 Centre=Room>=0?Plan(Cell(Room)):Target;
            const double SideSign=Target.X>=Centre.X?-1.:1.;
            const double Inward=FMath::Clamp(Centre.Y-Target.Y,-38.,38.);
            const V2 Foot=Target+V2(SideSign*(118.+103.*Escape),Inward*(1.+Escape));
            ImpBody->SetRelativeLocation(XYZ(Foot,10.+108.*Escape));
            ImpBody->SetRelativeScale3D(FVector(FMath::Clamp(S.ImpLeft/.37,.01,1.)));
            Ambusher.Ambush(ImpBody->GetComponentLocation(),WorldPos(Target),Elapsed,Elapsed);
        }
        else if(Flying)
        {
            const double T=1.-S.ImpLeft/1.25;
            ImpBody->SetRelativeLocation(Placed(S.ImpTarget+V2(285.*T-86.,54.),124.+119.*FMath::Sin(T*PI)));
            ImpBody->SetRelativeRotation(FRotator(0.,-36.,17.-42.*T));
            ImpBody->SetRelativeScale3D(FVector(1.1*FMath::Min(1.,(1.-T)*3.)));
        }
        const bool SeeCrew=S.Trading() && S.CrewBusy();
        Show(Foreman,SeeCrew);
        if(SeeCrew)
        {
            static const V2 JobSite[]={{-457,-155},{-480,580},{496,-145},{588,535}};
            const auto Mark=S.Data.Shops.World(S.CrewJob,JobSite[S.CrewJob]);
            const double Phase=FMath::Max(0.,FMath::Sin(6.7*S.Time));
            Foreman->SetRelativeLocation(XYZ(Mark,3.+Phase*2.));
            Foreman->SetRelativeRotation(FRotator(0,S.Data.Shops.World(S.CrewJob,Atelier::Mount(S.CrewJob)).X>Mark.X?-58.:58.,0));
            Foreman->SetRelativeScale3D(FVector(1.17));
            Mallet->SetRelativeRotation(FRotator(0,0,42.-74.*Phase));
        }
        const bool Loading=SeeCrew && S.DoorOpen;
        Show(Porter,Loading);
        if(Loading)
        {
            // Keep the stair's centre clear for the host. Match the staircase
            // rise and run, with a short turn at each end of the delivery.
            const double T=S.Time*2.65,Down=.5-.5*FMath::Cos(T);
            const double Bob=FMath::Abs(FMath::Sin(T*6.))*3.6;
            Porter->SetRelativeLocation({269.,680.+163.*Down,-25.-91.*Down+Bob});
            Porter->SetRelativeRotation(FRotator(0.,-90.+90.*FMath::Clamp(FMath::Sin(T)*3.,-1.,1.),0));
            Porter->SetRelativeScale3D(FVector(.57));
        }
        if(!S.Inn())return;
        for(int I=0;I<2;++I)
        {
            Show(CropBases[I],S.Live && P.Crop[I]>=0 && S.Data.Shops.Find(1)>=0);
            if(!S.Live || P.Crop[I]<0 || S.Data.Shops.Find(1)<0)continue;
            const double Size=.18+.82*FMath::Clamp(double(P.Growth[I]/P.GrowTime(P.Crop[I])),0.,1.);
            CropBases[I]->SetRelativeScale3D({.65+.35*Size,.65+.35*Size,Size});
            Show(Wheat[I],P.Crop[I]==InnB::Wheat);Show(Blooms[I],P.Crop[I]==InnB::Bloom);
        }
        Breath->SetRelativeLocation({731.,594.,149.+6*FMath::Sin(S.Time*4.)});
        const double Lift=S.WorkLeft>0 && S.Desk==EPlace::Smithy?FMath::Abs(FMath::Sin(S.Time*9)):0.;
        HammerHead->SetRelativeLocation({568.,-273.,143.+Lift*45});
        HammerHead->SetRelativeRotation(FRotator(Lift*32.,0,-Lift*32.));
    }
