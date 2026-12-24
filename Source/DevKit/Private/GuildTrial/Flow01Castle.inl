    void BuildChamber(int I,FRandomStream& Rng)
    {
        auto& T=Tile[I];auto* G=Group(XYZ(Cell(I)),Keep);
        T.Debris=Group({},G);T.Clear=Group({},G);
        Piece(G,Soot,{0,0,-84},{397,397,129});
        for(int J=0;J<4;++J)for(int K=0;K<4;++K)
        {
            const double X=(J-1.5)*98.,Y=(K-1.5)*98.;
            Piece(T.Clear,Rng.FRand()>.5f?Rock:Granite,{X,Y,-11},{96.,96.,22},Cube,FRotator(0,90.*(J+K),0),StoneMat);
            Piece(T.Debris,Denim,{X,Y,-25.+Rng.FRandRange(-6,6)},{98,97,39},Cube,
                  FRotator(Rng.FRandRange(-7,7),Rng.FRandRange(-3,3),Rng.FRandRange(-8,8)),DustMat);
        }
        for(int K=0;K<11;++K)
        {
            FVector At(Rng.FRandRange(-156,156),Rng.FRandRange(-153,148),Rng.FRandRange(-3,12));
            Piece(T.Debris,K%3?Denim:Rail,At,{Rng.FRandRange(29,73),Rng.FRandRange(18,46),Rng.FRandRange(17,41)},Cube,
                FRotator(Rng.FRandRange(-22,15),Rng.FRandRange(-80,80),Rng.FRandRange(-26,22)),DustMat);
        }
        const double Sign=I%2?1.:-1.;
        Relic(T.Debris,I%3==1?TEXT("Rubble02"):I%3==0?TEXT("Rubble01"):TEXT("Rubble03"),
            {Sign*51.,-53.,20},{221,163,56},Rng.FRandRange(-27,47));
        for(int K=0;K<3;++K) Piece(T.Debris,K==1?Grain:Hide,{Sign*(K*38.-64.),49.+K*8.,24.+K*6.},
            {Rng.FRandRange(98,206),18,15},Cube,FRotator(9.-9*K,(34.-K*53)*Sign,3));
        Lamp(T.Debris,{0,0,152},{.23f,.34f,.62f},3.4f,331.f);
        Lamp(T.Clear,{0,-45,196},I==Gate?FLinearColor(.16f,.62f,1.f):I==Dais?FLinearColor(1.f,.12f,.07f):
            FLinearColor(1.f,.66f,.32f),I==Gate?20.f:15.f,365.f);
        if(I==Dais || I==Gate)return;
        T.Embers=Group({},T.Clear);T.Plumes=Group({},T.Embers);
        for(double X:{-105.,0.,105.})for(double Y:{-105.,0.,105.})
        {
            Piece(T.Embers,Ink,{X,Y,4},{69,69,9},Drum);
            Piece(T.Embers,Gold,{X,Y,10},{57,57,5},Drum);
            Piece(T.Embers,Black,{X,Y,13},{46,46,5},Drum);
            Piece(T.Embers,Fire,{X,Y,16},{28,28,3},Drum);
            for(double U:{-13.,0.,13.})Piece(T.Embers,Steel,{X+U,Y,19},{5,39,5});
            Piece(T.Plumes,Fire,{X,Y,57},{46,52,113},Cone,FRotator(8,0,5));
            Piece(T.Plumes,Guide,{X-5,Y+5,39},{28,25,81},Cone,FRotator(-7,0,-5));
        }
        Lamp(T.Embers,{0,0,112},{1.f,.18f,.016f},13,350);
        Lamp(T.Plumes,{0,0,120},{1.f,.35f,.024f},52,405);
        T.Moss=Group({},T.Clear);
        for(int K=0;K<11;++K)
        {
            const double W=Rng.FRandRange(50,112);
            Piece(T.Moss,K%2?Jade:Leaf,{Rng.FRandRange(-125,125),Rng.FRandRange(-125,125),2},{W,W*.69,6},Ball);
        }
        T.Body=Group({55,0,1},T.Moss);
        auto* Gummy=T.Body;
        Piece(Gummy,Jade,{0,0,62},{190,182,139},Ball);
        Piece(Gummy,Leaf,{0,0,39},{191,187,74},Ball);
        Piece(Gummy,Night,{0,84,55},{93,24,55},Ball);
        for(double S:{-1.,1.})
        {
            Piece(Gummy,Black,{S*35,77,87},{38,22,24},Ball,FRotator(23*S,0,0));
            Piece(Gummy,Guide,{S*34,84,84},{23,13,10},Ball,FRotator(24*S,0,0));
            Piece(Gummy,Ice,{S*52,34,116},{26,30,8},Ball,FRotator(-25*S,0,25));
            Piece(Gummy,Leaf,{S*86,22,23},{65,70,46},Ball);
            for(double X:{14.,34.})Piece(Gummy,Cream,{X*S,95,69},{13,13,23},Cone,FRotator(180,0,0));
        }
        Lamp(Gummy,{0,42,178},{.23f,1.f,.29f},13,345);
    }
    void Wall(V2 P,bool EW,int L,int R)
    {
        const bool Outer=L<0 || R<0;
        if(L<0 && R==Gate)return;
        auto* Line=Group(XYZ(P),Keep);
        if(!EW)Line->SetRelativeRotation(FRotator(0,90,0));
        const double H=Outer?(P.Y< -550?120:58):69;
        auto Half=[&](USceneComponent* G,double X,double W)
        {
            Piece(G,Denim,{X,0,H*.5},{W,28,H},Cube,FRotator::ZeroRotator,DustMat);
            for(int I=-1;I<=1;++I)Piece(G,Steel,{X+W*I/3.,0,H+5},{W/3.-1,33,10},Cube,FRotator::ZeroRotator,StoneMat);
            Piece(G,Ink,{X,0,12},{W,32,15});
        };
        if(Outer){Half(Line,0,389);return;}
        for(double S:{-1.,1.})
        {
            Half(Line,S*154,91);
            Piece(Line,Rock2,{S*109,0,46},{26,38,92},Cube,FRotator::ZeroRotator,DustMat);
            Piece(Line,Granite,{S*109,0,95},{32,46,15},Cube,FRotator::ZeroRotator,StoneMat);
            Piece(Line,Gold,{S*109,0,83},{31,40,5});
        }
        auto* Blocker=Group({},Line);Half(Blocker,0,211);
        for(double S:{-1.,1.})
            Piece(Blocker,Hide,{S*41,0,H+13},{86,13,10},Cube,FRotator(0,14*S,0));
        Doors.Add({L,R,Blocker});
    }
    void CastleSet()
    {
        FRandomStream Rng(2221);
        Piece(Keep,Night,{0,0,-134},{1624,1224,38});
        for(int I=0;I<Count;++I)BuildChamber(I,Rng);
        for(int J=0;J<=Rows;++J)for(int K=0;K<=Cols;++K)
        {
            const double X=-800.+400*K,Y=-600.+400*J;
            if(K<Cols)Wall({X+200,Y},true,J==0?-1:(J-1)*Cols+K,J==Rows?-1:J*Cols+K);
            if(J<Rows)Wall({X,Y+200},false,K==0?-1:J*Cols+K-1,K==Cols?-1:J*Cols+K);
            const double H=J==0?143:(J==Rows?77:109);
            Piece(Keep,Rock2,{X,Y,H*.5},{53,53,H},Cube,FRotator::ZeroRotator,DustMat);
            Piece(Keep,Granite,{X,Y,H},{60,60,17},Cube,FRotator::ZeroRotator,StoneMat);
            Piece(Keep,Rail,{X,Y,H-16},{57,57,9});
        }
        Arch=Group({-600,-590,0},Keep);
        for(double S:{-1.,1.})
        {
            Piece(Arch,Denim,{S*154,0,135},{83,84,270},Cube,FRotator::ZeroRotator,DustMat);
            for(int K=0;K<4;++K)
                Piece(Arch,Rock,{S*154,0,K*76.+34.},{94,94,17},Cube,FRotator::ZeroRotator,StoneMat);
            Piece(Arch,Gold,{S*154,0,212},{90,87,8});
            Sconce(Arch,{S*151,63,128},true);
        }
        for(int I=-4;I<=4;++I)
        {
            const double Theta=I*PI/9;
            Piece(Arch,I==0?Gold:Rock,{130*FMath::Sin(Theta),0,151+130*FMath::Cos(Theta)},
                {52,66,I==0?64.:47.},Cube,FRotator(-I*20.,0,0),I==0?nullptr:StoneMat);
        }
        Piece(Arch,Teal,{0,-18,91},{241,16,182});
        Piece(Arch,Aqua,{0,10,3},{222,70,5});
        Lamp(Arch,{0,86,114},{.07f,.63f,1.f},25,372);
        SeatBack=Group({692,0,0},Keep); SeatBack->SetRelativeRotation(FRotator(0,90,0));
        auto* Throne=SeatBack;
        Piece(Throne,Wine,{0,62,2},{219,312,3});
        for(double S:{-1.,1.})
        {
            Piece(Throne,Gold,{S*96.,53,5},{4,291,3});
            Piece(Throne,Gold,{S*64.,-61,144},{10,14,277});
            Piece(Throne,Gold,{S*64.,-61,293},{27,27,55},Cone);
            Sconce(Throne,{S*148.,13.,119.});
        }
        for(int I=0;I<3;++I)Piece(Throne,Rock,{0,0,I*14.+11},{227.-I*24,174.-I*21,14},Cube,FRotator::ZeroRotator,StoneMat);
        Piece(Throne,Wine,{0,-64,153},{126,35,214});
        Piece(Throne,Gold,{0,-61,249},{130,31,14});
        Piece(Throne,Guide,{0,-43,196},{34,10,34},Cube,FRotator(45,0,0));
        Piece(Throne,Wine,{0,0,67},{141,97,42});
        for(double S:{-1.,1.})Piece(Throne,Gold,{S*66.,0,89},{13,108,50});
        Lamp(Keep,{-343,22,536},{.34f,.51f,1.f},40,1230);
        Lamp(Keep,{428,0,457},{.48f,.53f,.92f},42,1160);
        Lamp(Keep,{679,99,207},{1.f,.13f,.052f},16,473);
        for(int I:{4,5,6})
        {
            auto* G=Tile[I].Clear;
            for(double S:{-1.,1.})Sconce(G,{S*138,-160,79});
        }
    }
