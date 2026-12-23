// Six landings and continuous bridges. Prop instances belong to each branch so
// simultaneous placements in the two rooms never steal a mesh from each other.
static constexpr int CargoBits[]={4,8,32,64,128,256,512,1024};
static constexpr int CargoCount=UE_ARRAY_COUNT(CargoBits);
struct FBranch
{
    USceneComponent *Fiend=nullptr,*Trail=nullptr,*Money=nullptr,*Slime=nullptr,*Fog=nullptr;
    USceneComponent* Goods[CargoCount]{};
    UStaticMeshComponent* Drops[12]{};
};
FBranch Branches[2];
USceneComponent *Cracks=nullptr,*ChestProp=nullptr,*LowerTrap=nullptr;
USceneComponent *Spikes=nullptr,*Portal=nullptr,*Spark=nullptr;
UStaticMeshComponent* Sparks[12]{};

void SlimeBody(USceneComponent* G)
{
    Part(G,Jade,{0,0,14},{108,96,28},Ball);
    Part(G,Mint,{0,0,44},{106,92,88},Ball);
    for(double Side:{-1.,1.})
    {
        Part(G,Black,{Side*17,41,49},{10,13,18},Ball);
        Part(G,TubeLight,{Side*17,47,53},{4,4,5},Ball);
        Part(G,Rose,{Side*29,37,38},{10,6,5},Ball);
    }
    Part(G,Leaf,{12,0,98},{39,19,11},Ball,FRotator(37,0,0));
    Part(G,Jade,{0,0,87},{5,5,25},Drum);
    Part(G,Night,{0,45,37},{14,9,5},Ball);
}

// After the last raid the same camera frames the inner hall. Court is a sibling
// of Keep so hiding the raid never resets an animation in the palace.
USceneComponent *Court=nullptr,*Cage=nullptr,*BaitPlate=nullptr,*CageSlime=nullptr,*NestSlime=nullptr;
USceneComponent *Trainer=nullptr,*Rations=nullptr,*Sigils=nullptr,*Glimmers=nullptr;
UStaticMeshComponent* Motes[12]{};

void Incubator()
{
    auto* Station=Group({420,0,0},Court);
    // The empty stone socket remains visible until the merchant sells the apparatus.
    Part(Station,Granite,{0,0,11},{315,315,21},Drum);
    Part(Station,Gold,{0,0,23},{298,298,6},Drum);
    Part(Station,Night,{0,0,29},{286,286,7},Drum);
    Part(Station,Plum,{0,0,34},{246,246,6},Drum);
    for (int i=0;i<8;++i)
    {
        const double A=i*PI*.25;
        Part(Station,Gold,{132*FMath::Cos(A),132*FMath::Sin(A),35},{14,14,5},nullptr,FRotator(0,45*i,0));
    }
    Cage=Group({0,0,36},Station);
    Part(Cage,Steel,{0,0,9},{254,254,16},Drum);
    Part(Cage,Gold,{0,0,18},{244,244,6},Drum);
    Part(Cage,Denim,{0,0,24},{236,236,9},Drum);
    // Open crown and narrow brass ribs keep the bait readable from above.
    for(int i=0;i<12;++i)
    {
        const double A=i*PI/6.;
        auto* Rib=Group({112*FMath::Cos(A),112*FMath::Sin(A),0},Cage);
        Rib->SetRelativeRotation(FRotator(0,i*30,0));
        Part(Rib,Gold,{0,0,30},{22,21,24},Drum);
        const bool Door=i==2 || i==3 || i==4;
        if (!Door)
        {
            Part(Rib,Zinc,{0,0,114},{9,9,161},Drum);
            Part(Rib,Gold,{0,0,181},{17,17,15},Drum);
            Part(Rib,Steel,{-26,0,215},{9,9,73},Drum,FRotator(44,0,0));
            Part(Rib,Gold,{-50,0,241},{16,16,15},Ball);
            Part(Rib,Aqua,{-50,0,261},{12,12,33},Cone);
        }
        else Part(Rib,Mist,{0,0,49},{15,15,18},Ball);
        Part(Rib,Gold,{-5,0,185},{9,60,10});
        Part(Rib,Gold,{-54,0,241},{8,33,8});
    }
    auto* Eye=Group({0,-109,144},Cage);
    Part(Eye,Plum,{0,0,0},{79,9,79},nullptr,FRotator(45,0,0));
    Part(Eye,Gold,{0,6,0},{51,7,51},nullptr,FRotator(45,0,0));
    Part(Eye,Mist,{0,11,0},{34,11,34},Ball);
    Lamp(Cage,{0,54,144},{.22f,.65f,1.f},10,355);
    Sigils=Group({0,0,31},Cage);
    for (int i=0;i<12;++i)
    {
        const double A=i*PI/6.;
        Part(Sigils,i%2?Mist:Aqua,{92*FMath::Cos(A),92*FMath::Sin(A),1},{6,23,4},nullptr,
            FRotator(0,i*30,0));
    }
    BaitPlate=Group({0,32,36},Cage);
    Part(BaitPlate,Bone,{0,0,3},{116,80,6},Drum);
    BaitPlate->SetRelativeScale3D(FVector(1.38));
    Loaf(BaitPlate,{-17,6,16});
    Mug(BaitPlate,{22,-2,7});
    CageSlime=Group({0,-30,42},Cage);
    SlimeBody(CageSlime);
}

void Nursery()
{
    auto* Pit=Group({-420,0,0},Court);
    Part(Pit,Oak,{0,0,13},{287,287,25},Drum);
    Part(Pit,Gold,{0,0,26},{290,290,7},Drum);
    Part(Pit,Teal,{0,0,32},{270,270,7},Drum);
    Part(Pit,Jade,{0,0,40},{228,228,26},Ball);
    Part(Pit,Cloth,{0,0,42},{191,191,29},Ball);
    for (int i=0;i<14;++i)
    {
        const double A=i*PI/7;
        Part(Pit,i%2?FadedOak:Grain,{138*FMath::Cos(A),138*FMath::Sin(A),26},
            {14,42,43},nullptr,FRotator(0,i*180./7,0));
    }
    // Cushions to rest on and a sprung wooden sparring target next to the nest.
    for (double Side:{-1.,1.})
    {
        Part(Pit,Denim,{79*Side,-58,64},{70,71,48},Ball);
        Part(Pit,Teal,{81*Side,-56,76},{62,66,32},Ball);
        Part(Pit,Gold,{79*Side,-55,92},{10,10,7},Ball);
    }
    Part(Pit,Pine,{-171,-13,17},{67,69,34},Drum);
    Trainer=Group({-171,-13,31},Pit);
    Part(Trainer,FadedOak,{0,0,80},{17,17,158},Drum);
    Part(Trainer,Bone,{0,0,140},{52,52,51},Ball);
    Part(Trainer,Leather,{0,0,85},{60,53,73},Drum);
    Part(Trainer,Ochre,{0,0,168},{71,67,11},Drum);
    Part(Trainer,Gold,{0,0,184},{44,42,23},Cone);
    for(double Side:{-1.,1.})
    {
        Part(Trainer,Black,{Side*9,23,145},{6,7,10},Ball);
        Part(Trainer,Oak,{Side*41,0,101},{38,15,16});
    }
    for(int i=0;i<3;++i)
        Part(Trainer,i%2?Bone:Wine,{0,27.+i*3,90},{52.-16*i,52.-16*i,5},Drum,FRotator(0,0,90));
    NestSlime=Group({0,0,54},Pit);
    SlimeBody(NestSlime);
    Rations=Group({84,75,48},Pit);
    Rations->SetRelativeScale3D(FVector(1.5));
    Part(Rations,Bone,{0,0,0},{66,66,8},Drum);
    Loaf(Rations,{0,0,12});
    Lamp(Pit,{0,40,198},{.29f,.97f,.76f},10,411);
}

void ThroneHall()
{
    Court=Group({KeepX,0,0});
    Part(Court,Night,{0,0,-54},{1489,648,106});
    for(int i=-6;i<=6;++i) for(int j=-2;j<=2;++j)
    {
        const bool Light=(i+j)%2!=0;
        Part(Court,Light?Rock2:Granite,{113.*i,127.*j,-5},{111,125,11});
    }
    Part(Court,Gold,{0,313,3},{1471,5,5});
    Part(Court,Plum,{0,-304,136},{1481,38,278});
    Part(Court,Gold,{0,-285,18},{1481,8,10});
    Part(Court,Night,{0,-302,288},{1492,55,30});
    Part(Court,Gold,{0,-270,281},{1498,7,6});
    Part(Court,Wine,{0,141,3},{292,350,5});
    for(int i=0;i<3;++i)
    {
        Part(Court,Granite,{0,-109.,8.+i*16},{427.-i*49,271.-i*47,16});
        Part(Court,Gold,{0,25.-i*23.5,12.+i*16},{422.-i*49,5,4});
    }
    // A raised throne, red carpet and golden crown link the room to the battle set.
    Part(Court,Plum,{0,-136,70},{224,83,51});
    Part(Court,Wine,{0,-184,179},{210,31,247});
    for(double Side:{-1.,1.})
    {
        Part(Court,Gold,{Side*136,151,6},{4,325,3});
        Part(Court,Gold,{Side*111,-185,189},{15,35,296});
        Part(Court,Gold,{Side*109,-182,345},{38,35,54},Cone,FRotator(Side*22,0,0));
        Part(Court,Gold,{Side*99,-118,112},{26,140,28});
        Part(Court,Gold,{Side*98,-59,85},{21,21,78});
        Part(Court,Gold,{Side*49,-182,288},{104,31,11},nullptr,FRotator(-Side*18,0,0));
        // Stained windows, buttresses and high violet lanterns frame the two stations.
        for(double X:{206.,684.})
        {
            Part(Court,Granite,{Side*X,-257,151},{88,89,292});
            for(double Z:{23.,259.,301.})
                Part(Court,Steel,{Side*X,-257,Z},{103,103,22});
            Part(Court,Gold,{Side*X,-257,275},{94,93,9});
            Part(Court,Violet,{Side*X,-209,182},{69,10,152});
            Part(Court,Gold,{Side*X,-202,186},{41,6,41},nullptr,FRotator(45,0,0));
            Part(Court,Aqua,{Side*X,-198,186},{23,6,23},nullptr,FRotator(45,0,0));
        }
        auto* Window=Group({Side*438,-269,0},Court);
        Part(Window,Denim,{0,0,153},{252,22,226});
        for(int j=-2;j<=2;++j)
        {
            const double H=174.-FMath::Abs(j)*25.;
            Part(Window,Violet,{44.*j,15,65.+H*.5},{36,14,H});
            Part(Window,Ice,{44.*j,20,69.+H*.5},{21,9,H-13});
            Part(Window,Aqua,{44.*j,26,54.+H},{15,5,18},nullptr,FRotator(45,0,0));
        }
        for(double X:{246.,680.})
        {
            auto* Torch=Group({Side*X,-96,0},Court);
            Part(Torch,Soot,{0,0,66},{27,27,127},Drum);
            Part(Torch,Gold,{0,0,126},{65,65,25},Cone,FRotator(180,0,0));
            Part(Torch,Fire,{0,0,169},{46,46,97},Ball);
            Part(Torch,Guide,{0,0,151},{57,57,40},Ball);
            Lamp(Torch,{0,0,178},{1.f,.39f,.13f},9,341);
        }
        Lamp(Court,{Side*418,-141,287},{.53f,.25f,1.f},36,664);
    }
    Part(Court,Gold,{0,-168,292},{60,25,60},nullptr,FRotator(45,0,0));
    Part(Court,Fire,{0,-154,292},{32,12,32},nullptr,FRotator(45,0,0));
    Lamp(Court,{0,82,324},{1.f,.57f,.27f},28,582);
    Incubator(); Nursery();

    Glimmers=Group({0,0,0},Court);
    for (int i=0;i<12;++i)
        Motes[i]=Part(Glimmers,i%2?Mist:Guide,{0,0,0},{8,8,13},Ball);
}

void TendCourt(const FStageFrame& S,float Rate)
{
    const double T=S.Time;
    Pose(King,RoomPoint(0,-74,48),S.Training?128.:S.Luring?52.:90.,false,Rate);
    Show(Cage,S.Trap);
    if (S.Trap)
    {
        Show(BaitPlate,S.Luring);
        Show(CageSlime,S.Luring);
        Sigils->SetRelativeRotation(FRotator(0,FMath::Fmod(T*(S.Luring?99.:12.),360.),0));
        if (S.Luring)
        {
            const double Hop=.5+.5*FMath::Sin(5*T);
            BaitPlate->SetRelativeLocation({0,51,39.+6.*Hop});
            CageSlime->SetRelativeLocation({0,-35,49.+58.*Hop});
            CageSlime->SetRelativeScale3D({.82,.82,.61+.26*Hop});
        }
    }

    Show(NestSlime,S.Caught || S.Training);
    Show(Rations,S.Training);
    const double Cycle=FMath::Fmod(T*1.03,1.);
    const double Reach=S.Training?FMath::Square(FMath::Sin(Cycle*PI)):0.;
    if (NestSlime->IsVisible())
    {
        const double Leap=4*Reach*(1.-Reach);
        NestSlime->SetRelativeLocation({-91.*Reach,13.,54.+56.*Leap});
        NestSlime->SetRelativeRotation(FRotator(0,27*Reach,0));
        NestSlime->SetRelativeScale3D({1.29,1.29,1.24+.07*FMath::Sin(T*3.)+.18*Leap-.16*Reach});
    }
    const double Knock=S.Training && Cycle>.45?Pulse(Cycle-.45,.44):0.;
    Trainer->SetRelativeRotation(FRotator(-22.*Knock,0,0));
    Show(Glimmers,S.Luring || S.Training);
    if (Glimmers->IsVisible())
    {
        Glimmers->SetRelativeLocation({S.Training?-420.:420.,0,51});
        for(int i=0;i<12;++i)
        {
            const double U=FMath::Fmod(T*.79+i/12.,1.);
            const double A=U*3.8+i*PI/3.;
            Motes[i]->SetRelativeLocation({95.*FMath::Cos(A),90.*FMath::Sin(A),179.*U});
            Motes[i]->SetRelativeScale3D(FVector(.112*FMath::Sin(PI*U)));
        }
    }
}

void Landing(FVector At,double W,double D)
{
    auto* G=Group(At,Keep);
    Part(G,Night,{0,0,-78},{W-12,D-12,124});
    Part(G,Rock2,{0,0,-19},{W+6,D+6,14});
    Part(G,Denim,{0,0,-11},{W,D,9});
    const int Nx=FMath::RoundToInt(W/55.),Ny=FMath::RoundToInt(D/55.);
    for (int i=0;i<Nx;++i)for(int j=0;j<Ny;++j)
        Part(G,((i+2*j)%3==0)?Rock2:Rock,{W*((i+.5)/Nx-.5),D*((j+.5)/Ny-.5),-5},
            {W/Nx-1.9,D/Ny-1.9,10});
    for(double X:{-1.,1.})for(double Y:{-1.,1.})
    {
        FVector P(X*(W/2-11),Y*(D/2-11),1.);
        Part(G,Granite,P,{29,29,9});
        Part(G,Steel,P+FVector(0,0,14),{20,20,27});
        Part(G,Gold,P+FVector(0,0,29),{26,26,5});
    }
}

void Bridge(FVector2D A,FVector2D B,USceneComponent* Trail,EColor Hue)
{
    const double Heading=FVector(B-A,0).Rotation().Yaw;
    const double Len=(B-A).Size()-154.;
    const FRotator HeadingRot(0,Heading,0);
    auto* Span=Group(FVector((A+B)*.5,0),Keep);
    Span->SetRelativeRotation(HeadingRot);
    Part(Span,Night,{0,0,-58},{Len,98,89});
    const int N=FMath::Max(2,FMath::RoundToInt(Len/37.));
    for (int i=0;i<N;++i)
        Part(Span,i%2?Rock:Rock2,{Len*((i+.5)/N-.5),0,-10},{Len/N-1.5,96,13});
    for(double Side:{-1.,1.})
    {
        Part(Span,Granite,{0,Side*49,-11},{Len,8,14});
        Part(Span,Gold,{0,Side*49,-3},{Len,5,3});
    }
    auto* Arrows=Group(FVector((A+B)*.5,0),Trail);
    Arrows->SetRelativeRotation(HeadingRot);
    for(int i=-1;i<=1;++i) for(double Side:{-1.,1.})
        Part(Arrows,Hue,{i*30.,Side*6.,3},{21,5,3},nullptr,FRotator(0,-Side*37,0));
}

void Branch(int Index,double Y)
{
    auto& B=Branches[Index];
    const bool IsTrap=Index==0;
    const auto GlowColor=IsTrap?Fire:Aqua;
    auto* Cell=Group({0,Y,0},Keep);
    Landing({0,Y,0},296,216);
    B.Trail=Group({0,0,0},Keep);
    Bridge({-305,0},{0,Y},B.Trail,GlowColor);
    Bridge({0,Y},{293,0},B.Trail,GlowColor);
    for(double Side:{-1.,1.})
    {
        auto* Sconce=Group({Side*127,-88,0},Cell);
        Part(Sconce,Stamped,{0,0,42},{21,21,83},Drum);
        Part(Sconce,Gold,{0,0,81},{38,38,11},Drum);
        Part(Sconce,GlowColor,{0,0,104},{20,20,42},Ball);
        Part(Sconce,Guide,{0,0,95},{25,25,19},Ball);
    }
    if (IsTrap)
    {
        Part(Cell,Wine,{0,0,2},{236,163,4});
        Part(Cell,Black,{0,0,5},{216,146,4});
        Spikes=Group({0,0,10},Cell);
        for(int i=-2;i<=2;++i)for (int j=-1;j<=1;++j)
        {
            FVector P(i*40.,j*43.,0.);
            if(!Kiln)Part(Cell,Fire,P+FVector(0,0,9),{34,34,5},Drum);
            Part(Spikes,Steel,P+FVector(0,0,29),{32,32,58},Cone);
            Part(Spikes,Zinc,P+FVector(0,0,49),{13,13,24},Cone);
        }
        Lamp(Cell,{0,0,141},{1.f,.12f,.04f},16,359);
    }
    else
    {
        Cracks=Group({0,0,8},Cell);
        for(int k=0;k<11;++k)
            Part(Cracks,k%2?Rock:Granite,{(k%4-1.5)*49,(k/4-1.)*41.,10.+(k%3)*6},{47,40,36},nullptr,FRotator(k*23.,k*19.,k*2.));
        ChestProp=Group({0,-19,10},Cell);
        Part(ChestProp,Oak,{0,0,32},{122,83,64});
        Part(ChestProp,Gold,{0,0,58},{128,89,12});
        Part(ChestProp,Oak,{0,-61,94},{122,26,77},nullptr,FRotator(0,0,-24));
        for(double D:{-1.,1.})
        {
            Part(ChestProp,Gold,{43*D,0,31},{11,88,62});
            Part(ChestProp,Gold,{43*D,-61,94},{11,30,79},nullptr,FRotator(0,0,-24));
        }
        Part(ChestProp,Gold,{0,42,40},{26,10,33});
        Part(ChestProp,Black,{0,49,43},{10,3,10},Ball);
        for(int j=0;j<12;++j)Part(ChestProp,j%3?Amber:Guide,{(j%4-1.5)*23,(j/4-1.)*22.,63.+(j%5)*3},{30,28,13},Drum);
        LowerTrap=Group({0,0,9},Cell);
        Part(LowerTrap,Wine,{0,0,3},{204,146,6});
        for(int k=-2;k<=2;++k)for(int j=-1;j<=1;++j)
            Part(LowerTrap,Steel,{k*39.,j*41.,38},{34,34,76},Cone);
        for (int j=0;j<4;++j)
            Part(Cell,j==1?Teal:j==2?Rock2:Denim,{0,0,1.+j},{157.-j*11,157.-j*11,2},Drum);
        for (int i=0;i<8;++i)
        {
            double A=i*PI/4;
            Part(Cell,Gold,{66*FMath::Cos(A),66*FMath::Sin(A),6},{9,9,2},nullptr,FRotator(0,45,0));
        }
        Lamp(Cell,{0,0,146},{.23f,.56f,1.f},11,392);
    }

    B.Money=Group({-89,65,14},Cell);
    B.Money->SetRelativeScale3D(FVector(1.45));
    Sack(B.Money,false);
    for(int i=0;i<4;++i)
        Part(B.Money,Gold,{14.+8*i,21.-(i%2)*11.,4.+(i%2)*3},{14,14,6},Drum);
    B.Slime=Group({72,0,15},Cell);
    SlimeBody(B.Slime);
    B.Fiend=Group({74,0,15},Cell);
    Part(B.Fiend,Plum,{0,0,28},{60,61,61},Ball);
    Part(B.Fiend,Violet,{0,0,72},{78,79,71},Ball);
    for(double D:{-1.,1.})
    {
        Part(B.Fiend,Gold,{D*17,34,72},{12,11,18},Ball);
        Part(B.Fiend,Plum,{D*29,0,108},{25,23,40},Cone,FRotator(D*24,0,0));
        Part(B.Fiend,Plum,{D*45,0,48},{27,27,62},Cone,FRotator(D*35,0,0));
    }
    B.Fog=Group({0,0,6},Cell);
    for(double X:{-1.,1.})
    {
        Part(B.Fog,Steel,{X*106,-68,27},{36,36,41},Drum);
        Part(B.Fog,Mist,{X*106,-68,47},{34,34,4},Drum);
    }
    for(int k=0;k<12;++k)
        B.Drops[k]=Part(B.Fog,k%3?Jade:Mist,{0,0,0},{33,33,33},Ball);
    for(int j=0;j<CargoCount;++j)
    {
        B.Goods[j]=Group({-60,0,15},Cell);
        auto* Prop=B.Goods[j];
        Prop->SetRelativeScale3D(FVector(j==3?1.32:2.));
        if (j==3) Prop->SetRelativeRotation(FRotator(0,34,0));
        Part(Prop,Gold,{0,0,-1},{54,54,3},Drum);
        if (CargoBits[j]==512)
        {
            for(double Side:{-1.,1.})
            {
                Part(Prop,Steel,{0,Side*9,6},{38,16,12});
                Part(Prop,Zinc,{0,Side*9,12},{36,14,4});
            }
            Part(Prop,Tin,{0,0,20},{36,16,12});
            Part(Prop,Zinc,{0,0,27},{32,14,3});
        }
        else if (CargoBits[j]==2048)
        {
            // A square tool satchel. Leather roll, sheet metal and fresh herbs.
            Part(Prop,Leather,{0,0,14},{36,27,27});
            Part(Prop,Oak,{0,12,18},{38,7,17});
            Part(Prop,Gold,{0,16,16},{8,3,8});
            Part(Prop,Ochre,{0,3,31},{13,13,43},Drum,FRotator(90,0,0));
            for(double D:{-1.,1.})
            {
                Part(Prop,Hide,{D*12,3,31},{14,14,4},Drum,FRotator(90,0,0));
                Part(Prop,Tin,{-9.+D*3,-8,34},{11,4,22},nullptr,FRotator(D*21,0,0));
                Part(Prop,Leaf,{11.+D*5,-7,37},{9,7,26},Ball,FRotator(D*34,0,0));
            }
        }
        else if (CargoBits[j]==1024)
        {
            // Soft unscored dough in a teal mixing bowl, distinct from a baked loaf.
            Part(Prop,Teal,{0,0,11},{43,43,23},Ball);
            Part(Prop,Jade,{0,0,15},{46,46,6},Drum);
            Part(Prop,Denim,{0,0,18},{42,42,2},Drum);
            Part(Prop,Cream,{0,0,20},{36,35,25},Ball);
            Part(Prop,Cloth,{4,-2,27},{24,23,13},Ball);
        }
        else Good(Prop,j);
    }
}

void Dungeon()
{
    auto* R=Keep;
    Landing({-574,0,0},214,205);
    Landing({-305,0,0},210,205);
    Landing({293,0,0},184,205);
    Landing({565,0,0},252,245);
    Bridge({-574,0},{-305,0},R,Guide);
    Bridge({293,0},{565,0},R,Guide);
    if(FParse::Param(FCommandLine::Get(),TEXT("InnCTutorial")))BuildKiln();
    Branch(0,-222.);Branch(1,222.);
    for (double Side:{-1.,1.})
    {
        auto* Tower=Group({-574+Side*74,-69,0},R);
        Part(Tower,Granite,{0,0,78},{35,41,160});
        Part(Tower,Rock,{0,0,144},{45,51,22});
        Part(Tower,Aqua,{0,0,140},{44,54,5});
        auto* Torch=Group({563+Side*100,-90,0},R);
        Part(Torch,Stamped,{0,0,68},{30,30,139},Drum);
        Part(Torch,Gold,{0,0,138},{40,40,12},Drum);
        Part(Torch,Fire,{0,0,169},{31,31,65},Ball);
        Lamp(Torch,{0,2,178},{1.f,.23f,.16f},5,271);
        for(double Back:{-1.,1.})
        {
            // Small lit rock clusters outside the traversable paths.
            auto* V=Group({Side*490,Back*249,-76},R);
            Part(V,Night,{0,0,-50},{124,126,118},Drum);
            Part(V,Rock2,{0,0,8},{127,129,12},Drum);
            for(int j=-1;j<=1;++j)
                Part(V,j?Plum:Violet,{j*31.,j*16.,j?41.:62.},{39,37,j?95.:124.},Cone,FRotator(j*14.,24,0));
            Lamp(V,{0,0,117},{.49f,.21f,1.f},3,247);
        }
    }
    for(int i=0;i<=10;++i)
    {
        const double A=i*PI/10;
        Part(R,Rock2,{-574+73*FMath::Cos(A),-69,144+74*FMath::Sin(A)},
            {27,44,27},nullptr,FRotator(i*18.,0,0));
    }
    Portal=Group({-574,-69,0},R);
    Part(Portal,Aqua,{0,0,78},{108,11,159});
    Part(Portal,Aqua,{0,0,150},{108,10,102},Ball);
    Lamp(Portal,{0,17,105},{.1f,.64f,1.f},6,274);

    Part(R,Wine,{565,0,2},{189,222,4});
    for(int i=0;i<3;++i)
        Part(R,Plum,{592,-20.,10.+i*14},{176.-i*17,146.-i*17,15});
    Part(R,Wine,{584,-83,148},{129,35,225});
    for (double Side:{-1.,1.})
    {
        Part(R,Gold,{584+Side*66,-84,139},{17,34,237});
        Part(R,Gold,{584+Side*66,-84,274},{33,33,64},Cone,FRotator(Side*19,0,0));
        Part(R,Gold,{584+Side*58,-22,67},{19,95,34});
    }
    Part(R,Gold,{584,-82,254},{149,32,13});
    Part(R,Guide,{584,-83,270},{28,21,28},nullptr,FRotator(45,0,0));
    Lamp(R,{565,49,243},{1.f,.27f,.19f},15,405);
    Lamp(R,{-290,60,404},{.42f,.49f,1.f},30,971);
    Lamp(R,{241,0,395},{.55f,.42f,1.f},24,895);
    Spark=Group({0,0,0},R);
    for(int i=0;i<12;++i)
        Sparks[i]=Part(Spark,i%2?Guide:Fire,{0,0,0},{6,6,22},Ball);
}

void Battle(const FStageFrame& S,float Rate,bool* Visible)
{
    const double T=S.Time;
    Portal->SetRelativeScale3D({1,1,1.+.028*FMath::Sin(T*3.)});
    const double Spike=Pulse(S.SpikeAge,1.15);
    if(Kiln)TendKiln(S);
    Show(Cracks,S.Ruined);Show(ChestProp,S.Chest);Show(LowerTrap,S.ExtraSpikes);
    LowerTrap->SetRelativeScale3D({1.,1.,.64+1.28*Spike});
    Spikes->SetRelativeScale3D({1.,1.,.64+1.28*Spike});
    for(int i=0;i<2;++i)
    {
        auto& B=Branches[i];
        const int Mask=S.Items[i];
        Show(B.Trail,S.Path<0 || S.Path==i);
        if (S.Path==i) B.Trail->SetRelativeLocation({FMath::Fmod(T*20.,21.)-10.,0,0});
        else B.Trail->SetRelativeLocation(FVector::ZeroVector);
        Show(B.Money,(Mask&1)!=0);
        // Inventory is debited on entry. Keep the impact visible after that debit.
        const bool InRoom=FMath::Abs(S.Hero.Pos.X)<2. && FMath::Abs(S.Hero.Pos.Y-(i?222.:-222.))<2.;
        Show(B.Fiend,(Mask&2048)!=0 || (InRoom && S.ImpAge<1.1));
        if(B.Fiend->IsVisible())B.Fiend->SetRelativeLocation({76.-48.*Pulse(S.ImpAge),0,18.+11.*FMath::Sin(T*3.)});
        Show(B.Slime,(Mask&2)!=0 || (InRoom && S.SlimeAge<1.16));
        Show(B.Fog,(Mask&16)!=0 || (InRoom && S.FogActive));
        for(int j=0;j<CargoCount;++j)
        {
            auto* Prop=B.Goods[j];
            Show(Prop,(Mask&CargoBits[j])!=0);
            if (Prop->IsVisible())
                Prop->SetRelativeLocation({-70,-49,46.+6.*FMath::Sin(T*2.3)});
        }
        if (B.Money->IsVisible())
            B.Money->SetRelativeLocation({-89,65,27.+6.*FMath::Sin(T*3.1)});
        if (B.Slime->IsVisible())
        {
            const double Jump=InRoom?Pulse(S.SlimeAge,.89):0.;
            B.Slime->SetRelativeLocation({72-59*Jump,0,14+67*Jump});
            B.Slime->SetRelativeRotation(FRotator(0,28,0));
            const double Fade=InRoom && !(Mask&2)?FMath::Clamp((1.16-S.SlimeAge)/.37,.02,1.):1.;
            B.Slime->SetRelativeScale3D(FVector(1,1,.96+.067*FMath::Sin(T*3.7)+.22*Jump)*Fade);
        }
        if (B.Fog->IsVisible())for(int k=0;k<12;++k)
        {
            const double A=FMath::Fmod(T*.43+k*.31,1.);
            B.Drops[k]->SetRelativeLocation({(k&1?106.:-106.)*(1.-A*.79),-68.+88.*A,43.+66.*A});
            B.Drops[k]->SetRelativeScale3D(FVector(.32*FMath::Sin(A*PI)));
        }
    }

    // A short lunge, recoil and sparks on contact identify which side took damage.
    const auto& H=S.Hero;
    const double Strike=Pulse(S.KingHitAge),Counter=S.Duel?Pulse(S.HeroHitAge):0.;
    Pose(King,RoomPoint(584.+18*Strike-49*Counter,0,46.+10*Counter),S.Duel?170.:115.,false,Rate);
    const bool ShowHit=FMath::Min(S.KingHitAge,S.HeroHitAge)<.58 && H.Role>=0;
    Show(Spark,ShowHit);
    if (ShowHit)
    {
        const bool KingHit=S.KingHitAge<S.HeroHitAge;
        Spark->SetRelativeLocation(KingHit?FVector(552,10,173):FVector(H.Pos,103));
        const double Age=FMath::Clamp((KingHit?S.KingHitAge:S.HeroHitAge)/.58,0.,1.);
        for(int i=0;i<12;++i)
        {
            const double A=(PI/6)*i;
            const double Radius=(i%2?99.:68.)*Age;
            Sparks[i]->SetRelativeLocation({Radius*FMath::Cos(A),Radius*FMath::Sin(A),
                (i%2?103.:77.)*Age-97.*Age*Age});
            Sparks[i]->SetRelativeScale3D(FVector(.08,.08,.31)*(1.-Age));
        }
    }
    if (H.Role>=0 && H.Role<CastSize)
    {
        const double Shift=43.*Strike-20.*Pulse(S.HeroHitAge);
        const double Sink=FMath::Clamp(S.Sink,0.,1.);
        Pose(Figures[H.Role],RoomPoint(H.Pos.X+Shift,H.Pos.Y,3.+17.*Spike+9.*Strike-248.*Sink),
            S.Duel?10.:H.Face,H.Walking,Rate*(H.Walking?.27f:1.f));
        Visible[H.Role]=true;
    }
}
