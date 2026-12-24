    // World pieces reuse the same surfaces, palette and models as GameFlow01.
    // The inn opens north. Guests walk the central runner. Staff keep a clear
    // lane down either side, between the workstations and the two round tables.
    USceneComponent *CropBases[2]{},*Blooms[2]{},*Wheat[2]{},*BreadTray=nullptr,*Rise=nullptr,
        *CofferBody=nullptr,*LureBody=nullptr,*Breath=nullptr,*HammerHead=nullptr;
    USceneComponent *MistSwirl=nullptr,*ImpBody=nullptr;
    UStaticMeshComponent* Vents[18]{};
    void TradeFloor(USceneComponent* R)
    {
        Piece(R,Wine,{0,-138,2},{193,797,2});
        for(double Sign:{-1.,1.})
        {
            Piece(R,Gold,{Sign*89,-138,3},{3,797,2});
            Piece(R,Ochre,{Sign*80,-138,3},{2,797,2});
            Piece(BackWall,Wood,{Sign*128,46,134},{24,50,273});
            Piece(BackWall,Gold,{Sign*128,47,228},{36,58,15});
            Sconce(BackWall,{Sign*139,84,194});
            Cabinet(BackWall,{Sign*300,43},Sign>0?131:327);
            Piece(BackWall,Cloth,{Sign*636,28,152},{221,17,138});
            for(double D:{-67.,0.,67.})Piece(BackWall,Wood,{Sign*636+D,42,152},{9,14,142});
            Piece(BackWall,Wood,{Sign*636,42,156},{221,16,10});
            Lamp(BackWall,{Sign*620,76,149},{1.f,.71f,.35f},8,340);
        }
        for(double Y=-461;Y<=193;Y+=136.)
        for(double X:{-1.,1.})for(double D:{-1.,1.})
            Piece(R,Ochre,{X*34,Y+34*D,3},{96,3,1},Cube,FRotator(0,X*D*-45,0));
        Piece(BackWall,Ink,{0,41,122},{238,24,254});
        Piece(BackWall,Teal,{0,56,115},{209,13,231});
        for(double X:{-90.,-60.,-30.,0.,30.,60.,90.})
            Piece(BackWall,Denim,{X,72,113},{26,8,222});
        Piece(BackWall,Gold,{0,51,253},{291,39,14});
        Piece(BackWall,Wood,{0,71,6},{252,143,15});
        Lamp(BackWall,{0,168,166},{.31f,.56f,1.f},11,383);
        auto* Rack=Group(XYZ(GuildFlow01::Tavern().Stations[0]),R);
        for(double X:{-87.,87.})Piece(Rack,Hide,{X,-76,103},{19,18,200});
        for(double Z:{48.,107.,180.})Piece(Rack,Wood,{0,-76,Z},{190,70,13});
        Piece(Rack,Teal,{0,-74,188},{178,64,7});
        Rise=Group({0,-61,130},Rack);Piece(Rise,Cloth,{0,0,0},{102,48,29},Ball);
        BreadTray=Group({0,-68,199},Rack);
        for(double X:{-54.,0.,54.})Loaf(BreadTray,{X,0,7});
        Keg(Rack,{0,25,2});Mug(Rack,{0,27,124});
        auto* Garden=Group(XYZ(Herbs),R);
        for(int I=0;I<2;++I)
        {
            auto* Bed=Group({0,I?69.:-69.,0},Garden);
            Piece(Bed,Wood,{0,0,28},{161,124,58});
            Piece(Bed,Hide,{0,0,64},{152,118,15});
            Piece(Bed,Oak,{0,0,75},{129,102,11},Cube,FRotator::ZeroRotator,TimberMat);
            for(double T:{-1.,1.})Piece(Bed,Gold,{T*77,0,56},{8,124,7});
            CropBases[I]=Group({0,0,80},Bed);
            Wheat[I]=Group({0,0,0},CropBases[I]);Blooms[I]=Group({0,0,0},CropBases[I]);
            for(int K=-2;K<=2;++K)
            {
                const double X=K*24.,Y=(K%2)?-22.:22.,H=61+K*6.;
                for(auto* Stem:{Wheat[I],Blooms[I]})
                {
                    Piece(Stem,Jade,{X,Y,H*.5},{5,5,H},Drum);
                    Piece(Stem,Leaf,{X+7,Y,H*.45},{10,17,38},Ball,FRotator(0,0,37));
                }
                Piece(Wheat[I],Gold,{X,Y,H},{15,15,42},Ball);
                for(int P=0;P<4;++P)
                {
                    const V2 Offset=V2(13,0).GetRotated(90.*P);
                    Piece(Blooms[I],Violet,{X+Offset.X,Y+Offset.Y,H},{21,21,18},Ball);
                }
                Piece(Blooms[I],TubeLight,{X,Y,H+7},{15,15,14},Ball);
            }
        }
        auto* Lab=Group(XYZ(Kettle),R);
        Piece(Lab,Rock,{0,0,18},{184,184,35},Drum);
        Piece(Lab,Fire,{0,0,45},{127,127,28},Drum);
        Piece(Lab,Rail,{0,0,95},{165,165,124},Ball);
        Piece(Lab,Gold,{0,0,127},{158,158,12},Drum);
        Piece(Lab,Violet,{0,0,136},{145,145,11},Drum);
        Piece(Lab,Grain,{45,-16,164},{12,12,119},Drum,FRotator(-34,0,0));
        Breath=Group({0,0,136},Lab);
        for(int K=-1;K<=1;++K)Piece(Breath,Teal,{K*32.,7.+K*12,K?16.:31.},{21,21,24},Ball);
        Lamp(Lab,{0,0,195},{.57f,.20f,1.f},6,256);
        auto* Forge=Group(XYZ(Smith),R);
        Piece(Forge,Granite,{0,0,17},{202,210,31});
        Piece(Forge,Ink,{53,-31,69},{95,113,107},Drum);
        Piece(Forge,Fire,{53,-31,121},{81,105,20},Drum);
        for(double D:{-23.,7.,21.})Piece(Forge,Guide,{48+D,-31+D,141.},{32,35,60},Ball);
        Piece(Forge,Wood,{-46,32,55},{86,92,63},Drum);
        Piece(Forge,Rail,{-46,32,88},{58,42,44});
        Piece(Forge,Steel,{-46,32,116},{121,60,17});
        Piece(Forge,Steel,{-108,32,116},{36,30,14},Ball);
        HammerHead=Group({-24,44,138},Forge);
        Piece(HammerHead,Oak,{19,0,0},{90,12,12});Piece(HammerHead,Rail,{-21,0,0},{27,51,27});
        Lamp(Forge,{64,0,191},{1.f,.24f,.04f},14,331);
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
        Show(CofferBody,!S.Inn() && S.TreasureCell()>=0);
        if(!S.Inn() && S.TreasureCell()>=0)CofferBody->SetRelativeLocation(XYZ(Cell(S.TreasureCell()),8));
        Show(LureBody,!S.Inn() && S.Lure>=0 && !S.Testing && (S.Planning() || S.Combat()));
        if(!S.Inn() && S.Lure>=0)LureBody->SetRelativeLocation(XYZ(Cell(S.Lure)+V2(-97.,79.),12+3*FMath::Sin(S.Time*4)));
        const bool Fog=S.RaidActive() && S.Combat() && S.MistLeft>0;
        Show(MistSwirl,Fog);
        if(Fog)
        {
            const double T=4.-S.MistLeft;
            V2 OriginSum=V2::ZeroVector;
            int Moving=0;
            for(const auto& Hero:S.Heroes)if(Hero.Forward()){OriginSum+=Hero.At;++Moving;}
            MistSwirl->SetRelativeLocation(XYZ(OriginSum/double(FMath::Max(1,Moving))));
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
        if(Flying)
        {
            const double T=1.-S.ImpLeft/1.25;
            ImpBody->SetRelativeLocation(XYZ(S.ImpTarget+V2(285.*T-86.,54.),124.+119.*FMath::Sin(T*PI)));
            ImpBody->SetRelativeRotation(FRotator(0.,-36.,17.-42.*T));
            ImpBody->SetRelativeScale3D(FVector(1.1*FMath::Min(1.,(1.-T)*3.)));
        }
        if(!S.Inn())return;
        Show(Rise,S.Live && P.Baking);Show(BreadTray,S.Live && P.Ripe);
        for(int I=0;I<2;++I)
        {
            Show(CropBases[I],S.Live && P.Crop[I]>=0);
            if(!S.Live || P.Crop[I]<0)continue;
            const double Size=.18+.82*FMath::Clamp(double(P.Growth[I]/P.GrowTime(P.Crop[I])),0.,1.);
            CropBases[I]->SetRelativeScale3D({.65+.35*Size,.65+.35*Size,Size});
            Show(Wheat[I],P.Crop[I]==InnB::Wheat);Show(Blooms[I],P.Crop[I]==InnB::Bloom);
        }
        Breath->SetRelativeLocation({0.,0.,141.+7*FMath::Sin(S.Time*4.)});
        const double Lift=S.WorkLeft>0 && S.Desk==EPlace::Smithy?FMath::Abs(FMath::Sin(S.Time*9)):0.;
        HammerHead->SetRelativeLocation({-24.,44.,138.+Lift*65});
        HammerHead->SetRelativeRotation(FRotator(-Lift*45.,0,0));
    }
