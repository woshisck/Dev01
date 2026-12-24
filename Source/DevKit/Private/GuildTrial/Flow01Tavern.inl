    void Stool(USceneComponent* G,V2 P,double H)
    {
        Piece(G,Wood,XYZ(P,H-7),{83,83,15},Drum);
        Piece(G,Gold,XYZ(P,H-16),{76,76,4},Drum);
        for(double X:{-1.,1.})for(double Y:{-1.,1.})
            Piece(G,Pine,XYZ(P+V2(X*21,Y*21),H*.5),{10,10,H-10},Cube,FRotator(X*8,0,Y*8));
    }
    void Supper(USceneComponent* G,int I)
    {
        const double R=I?102.:107.;
        if(Fusion())Stool(G,{0,-146},46);
        else for(double S:{-1.,1.})Stool(G,{S*(R+37),0},46);
        Piece(G,Grain,{0,0,41},{63,63,82},Drum);
        Piece(G,Gold,{0,0,67},{90,90,9},Drum);
        Piece(G,Pine,{0,0,78},{2*R,2*R,14},Drum);
        Piece(G,FadedOak,{0,0,86},{2*R-6,2*R-6,8},Drum);
        Piece(G,Wine,{0,0,91},{39,183,2});
        for(double S:{-1.,1.})
        {
            Piece(G,Cloth,{S*62.,0,92},{48,48,5},Drum);
            Loaf(G,{S*62.,0,102});Mug(G,{S*47,S*45,93});
        }
        Candle(G,{0,7,94});
    }
    void Cabinet(USceneComponent* G,V2 P,int Seed)
    {
        auto* Rack=Group(XYZ(P),G);
        FRandomStream Gen(Seed);
        for(double S:{-1.,1.})Piece(Rack,Hide,{119*S,0,115},{14,47,219});
        for(int J=0;J<3;++J)
        {
            Piece(Rack,FadedOak,{0,0,J*57.+104.},{242,47,9});
            for(int K=-3;K<=3;++K)
            {
                const FVector Spot(30.*K,0,J*57.+110.);
                const EColor Color=K==-3 || K==1?Jade:K==0 || K==3?Red:K==2?Amber:Teal;
                const double H=Gen.FRandRange(18,36);
                Piece(Rack,Color,Spot+FVector(0,0,H*.5),{17,17,H},Drum);
                Piece(Rack,Color,Spot+FVector(0,0,H),{8,8,19},Drum);
                Piece(Rack,Gold,Spot+FVector(0,0,H+8),{9,9,4},Drum);
                Piece(Rack,Cream,Spot+FVector(0,0,H*.5),{18,18,9},Drum);
            }
        }
    }
    void TavernSet()
    {
        auto* R=Inn;
        FRandomStream RNG(25391);
        Piece(R,Hide,{0,0,-54},{1617,1212,105});
        Piece(R,Pine,{0,0,-102},{1631,1228,27});
        for(int J=0;J<25;++J)
        {
            double X=-797.;
            while(X<796.)
            {
                double L=RNG.FRandRange(212.,383.);
                if(X+L>690.)L=797.-X;
                Piece(R,J%3==1?Wood:Oak,{X+L/2.,-576.+48.*J,-4},{L-1.4,46.5,9},Cube,
                    FRotator(0,180.*(J%2),0),TimberMat);
                for(double S:{-1.,1.})Piece(R,Ink,{X+9,-576.+48.*J+S*13,.7},{3,3,1},Drum);
                X+=L;
            }
        }
        BackWall=Group({0,-585,0},R);
        Piece(BackWall,Pine,{0,0,126},{1610,29,264});
        for(int J=0;J<9;++J)
            Piece(BackWall,Oak,{0,17,14.+J*28},{1590,14,26.5},Cube,FRotator::ZeroRotator,TimberMat);
        for(double X:{-780.,-416.,-149.,127.,414.,780.})
        {
            Piece(BackWall,Hide,{X,23,130},{31,37,266});
            Piece(BackWall,Gold,{X,23,234},{36,41,12});
        }
        Piece(BackWall,Pine,{0,12,267},{1615,57,26});
        for(double S:{-1.,1.})
        {
            Piece(R,Pine,{S*790,0,43},{29,1199,87});
            Piece(R,Grain,{S*790,0,92},{37,1199,13});
            Piece(R,Hide,{S*465,584,35},{657,32,66});
            Piece(R,Grain,{S*465,584,75},{670,41,16});
            for(int I=0;I<7;++I)
            {
                Piece(R,Hide,{S*782,187.*I-552.,53},{43,42,134});
                Piece(R,Gold,{S*782,187.*I-552.,112},{46,45,10});
            }
            for(double X:{152.,475.,776.})
            {
                Piece(R,Hide,{S*X,581,56},{41,49,112});
                Piece(R,Gold,{S*X,581,115},{43,52,11});
            }
            Sconce(R,{S*472,556,110});
            if(Fusion())continue;
            Piece(R,Hide,{S*746,-200,117},{53,51,234});
            Piece(R,Hide,{S*636,-200,64},{234,27,123});
            Piece(R,FadedOak,{S*636,-200,131},{255,33,14});
            Piece(R,Hide,{S*526,-200,109},{36,41,214});
            Sconce(R,{S*520,-183,162});
        }
        for(int J=0;J<3;++J)Piece(R,Granite,{0,621+J*38.,-6.-J*12.},{267,40,15},Cube,FRotator::ZeroRotator,StoneMat);
        if(Fusion())TradeFloor(R);
        else
        {
        Piece(R,Wine,{239,107,1.8},{217,546,2});
        Piece(R,Wine,{122,465,1.6},{450,176,2});
        for(double S:{-1.,1.})
        {
            Piece(R,Gold,{239+S*96,109,3},{3,516,2});
            Piece(R,Gold,{114,467+S*77,3},{429,3,2});
        }
        Cabinet(BackWall,{-285,43},1221);Cabinet(BackWall,{272,43},1345);
        Piece(BackWall,Guide,{-12,26,166},{224,16,142});
        for(double X:{-126.,-48.,26.,100.})Piece(BackWall,Hide,{X,40,166},{9,17,164});
        for(double Z:{94.,161.,240.})Piece(BackWall,Hide,{-12,40,Z},{246,17,12});
        Lamp(BackWall,{-8,81,192},{1.f,.61f,.22f},17,547);
        auto* Taproom=Group(XYZ(GuildFlow01::Tavern().Stations[0]),R);
        Keg(Taproom,{0,0,2});Keg(Taproom,{-104,-34,1});
        Mug(Taproom,{0,0,125});
        }
        auto* Baker=Group(XYZ(GuildFlow01::Tavern().Stations[1]),R);
        for(double S:{-1.,1.})for(double U:{-1.,1.})
            Piece(Baker,Hide,{S*81,U*48,51},{17,17,102});
        Piece(Baker,Wood,{0,0,97},{207,121,22});
        Piece(Baker,Cloth,{0,0,111},{161,93,7});
        for(double X:{-44.,13.,48.})Loaf(Baker,{X,X*.46,123});
        Loaf(Baker,{-12,21,125});Candle(Baker,{85,-41,109});
        auto* Tub=Group(XYZ(GuildFlow01::Tavern().Stations[2]),R);
        Piece(Tub,Oak,{0,0,48},{133,133,96},Drum);
        for(double Z:{16.,68.,95.})Piece(Tub,Rail,{0,0,Z},{144,144,12},Drum);
        Piece(Tub,Teal,{0,0,101},{124,124,6},Drum);
        Piece(Tub,Leaf,{0,0,112},{72,69,57},Ball);
        for(double X:{-1.,1.})
        {
            Piece(Tub,Black,{X*13,26,125},{11,11,12},Ball);
            Piece(Tub,TubeLight,{X*13,30,127},{5,5,5},Ball);
        }
        Lamp(Tub,{0,0,169},{.18f,1.f,.42f},3.8f,161);
        for(int I=0;I<3;++I)Bench[I]=Group(XYZ(GuildFlow01::Tavern().Tables[I]),R);
        Supper(Bench[0],0);Supper(Bench[1],1);
        auto* Bar=Bench[2];
        Piece(Bar,Pine,{0,0,53},{683,94,106});
        for(int I=-10;I<=10;++I)Piece(Bar,Wood,{I*32.,51,54},{30,8,97});
        for(int I=-1;I<=1;++I)Piece(Bar,FadedOak,{0,I*37.,113},{715,36,18});
        for(double S:{-1.,1.})
        {
            Piece(Bar,Gold,{0,S*55,105},{714,7,7});
            Piece(Bar,Hide,{S*342,0,57},{26,105,112});
            Candle(Bar,{S*307,-25,123});
            Mug(Bar,{S*198,7,123});Mug(Bar,{S*258,9,123});
            if(!Fusion())Stool(Bar,{S*162,113},61);
        }
        if(Fusion())
        {
            Piece(Bar,Hide,{0,0,124},{129,81,5});
            for(double Sign:{-1.,1.})Piece(Bar,Cloth,{Sign*31,0,128},{57,73,4});
            for(int I=0;I<6;++I)Piece(Bar,Ink,{30,I*9.-25.,131},{42,2,2});
            Candle(Bar,{-83,15,123});
        }
        else
        {
        Keg(R,{-693,452,1});Keg(R,{-571,459,1});
        Keg(R,{694,-62,1});Keg(R,{697,56,1});
        auto* Firebox=Group({664,387,0},R);
        Firebox->SetRelativeRotation(FRotator(0,35,0));
        Stove(Firebox,nullptr);
        Piece(Firebox,Ink,{0,-22,154},{159,37,131});
        Piece(Firebox,Wine,{0,-1,149},{111,9,63});
        Piece(Firebox,Fire,{0,6,133},{99,13,35});
        Piece(Firebox,Steel,{0,-17,215},{174,61,15});
        Piece(Firebox,Ink,{0,-23,246},{63,63,59});
        Sconce(Firebox,{0,25,142});
        Lamp(R,{594,338,164},{1.f,.24f,.04f},13,337);
        }
        Lamp(R,{-421,-211,406},{1.f,.60f,.29f},52,1055);
        Lamp(R,{133,153,526},{.92f,.82f,.72f},65,1241);
        Lamp(R,{600,-284,437},{.41f,.59f,1.f},34,984);
    }
