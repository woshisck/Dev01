// Furniture footprints deliberately leave a continuous aisle between tables and bar.
USceneComponent *GoalRing=nullptr,*Till=nullptr,*Mix=nullptr,*Rise=nullptr;
USceneComponent *Dishes[2][5]{}, *Sitting[4]{}, *Heads[4]{}, *Arms[4]{};
USceneComponent *Handcart=nullptr;
USceneComponent *Roller=nullptr,*Baked=nullptr;
USceneComponent *Hammer=nullptr,*HotSteel=nullptr,*Forgelight=nullptr;
UStaticMeshComponent* ForgeSparks[8]{};
double SatAt[4]{};

void SeatedBody(int Role)
{
    const auto Hue=Hues[Role];
    auto* Body=Sitting[Role]=Group({0,0,0},Inn);
    // Feet touch the floor, shins vertical, thighs supported by the seat.
    for (double Side:{-1.,1.})
    {
        Part(Body,Denim,{Side*13,16,59},{25,58,22},Ball);
        Part(Body,Denim,{Side*13,36,35},{19,19,51},Drum);
        Part(Body,Leather,{Side*13,36,19},{23,24,36},Drum);
        Part(Body,Leather,{Side*13,47,9},{23,41,17},Ball);
        Part(Body,Gold,{Side*13,36,34},{24,25,5},Drum);
        Part(Body,Steel,{Side*13,43,51},{22,17,24},Ball);
    }
    Part(Body,Hue,{0,-21,81},{54,11,74},nullptr,FRotator(0,0,-10));
    Part(Body,Hue,{0,1,79},{49,43,45},Drum);
    Part(Body,Leather,{0,1,71},{50,44,9},Drum);
    Part(Body,Gold,{0,23,71},{12,5,9});
    Part(Body,Hue,{0,4,100},{64,51,57},Ball);
    Part(Body,Gold,{0,8,116},{52,49,14},Ball);
    Part(Body,Cloth,{0,11,119},{43,42,12},Ball);
    Part(Body,Hue,{0,29,114},{14,9,14},Ball);
    for (double Side:{-1.,1.})
    {
        auto* Joint=Group({Side*28,9,106},Body);
        if(Side<0.) Arms[Role]=Joint;
        Part(Joint,Denim,{Side*5,7,-10},{21,22,42},Ball,FRotator(0,0,-20));
        Part(Joint,Tin,{Side*2,0,4},{29,34,22},Ball);
        Part(Joint,Leather,{Side*4,25,-14},{19,45,19},Ball,FRotator(0,0,-21));
        Part(Joint,Gold,{Side*4,36,-10},{20,7,20},Drum,FRotator(0,0,90));
        Part(Joint,Skin,{Side*4,44,-7},{16,19,17},Ball);
    }
    auto* Head=Heads[Role]=Group({0,7,122},Body);
    Part(Head,Skin,{0,2,13},{36,36,35},Ball);
    Part(Head,Steel,{0,-4,18},{42,42,39},Ball);
    Part(Head,Gold,{0,1,23},{45,46,6},Drum);
    for(double Side:{-1.,1.})
    {
        Part(Head,Black,{Side*7,18,13},{4.5,5,7},Ball);
        Part(Head,Tin,{Side*17,4,9},{7,17,22},Ball);
    }
    if (Role==2)
    {
        Part(Head,Violet,{0,0,28},{73,70,5},Drum);
        Part(Head,Plum,{0,-5,57},{54,54,64},Cone,FRotator(12,0,0));
        Part(Head,Guide,{6,-6,83},{12,12,12},Ball);
    }
    else
    {
        Part(Head,Hue,{0,-6,39},{15,34,27},Ball);
        Part(Head,Hue,{0,-20,35},{11,27,18},Ball,FRotator(0,0,-33));
    }
}

void TablePlace(int Index,double X)
{
    auto* Desk=Group({X,-12,0},Inn);
    Block(Desk,{0,-32,50},{178,212,100});
    Part(Desk,Hide,{0,0,9},{90,90,17},Drum);
    Part(Desk,Pine,{0,0,49},{43,43,81},Drum);
    Part(Desk,Hide,{0,0,80},{181,181,13},Drum);
    Part(Desk,Gold,{0,0,87},{181,181,3},Drum);
    Part(Desk,FadedOak,{0,0,91},{180,180,7},Drum);
    Part(Desk,Hide,{2,-23,95},{68,68,1},Drum);
    Part(Desk,Cream,{2,-23,97},{64,64,3},Drum);
    Part(Desk,Bone,{2,-23,99},{51,51,2},Drum);
    for(double Side:{-1.,1.})
    {
        Part(Desk,Tin,{40*Side,-22,96},{3.5,32,2});
        Part(Desk,Steel,{40*Side,-9,96},{7,13,2},Ball);
        Part(Desk,FadedOak,{Side*29,-133,49},{8,9,98});
        Part(Desk,Oak,{Side*29,-86,24},{8,9,48});
    }
    Part(Desk,Pine,{0,-134,90},{70,10,42});
    Part(Desk,Gold,{0,-134,110},{74,11,4});
    Part(Desk,FadedOak,{0,-105,44},{69,66,10});
    Part(Desk,Wine,{0,-106,49},{65,64,7},Ball);
    Candle(Desk,{-54,28,96});
    Part(Desk,Cloth,{28,50,96},{44,24,2},nullptr,FRotator(0,20,0));
    const FVector At[5]={{2,-22,101},{-54,-27,95},{53,-17,95},{-25,30,97},{21,27,98}};
    for (int i=0;i<5;++i)
    {
        auto* Food=Dishes[Index][i]=Group(At[i],Desk);
        Good(Food,i);
        if (i==3) Food->SetRelativeRotation(FRotator(0,51,0));
    }
}

void Kitchen()
{
    // Dry ingredients, a marble kneading slab and rolling pin.
    auto* Bench=Group({-530,-234,0},Inn);
    Block(Bench,{0,-8,51},{194,183,102});
    for (double X:{-85.,85.}) for(double Y:{-65.,65.})
        Part(Bench,Pine,{X,Y,46},{19,19,92});
    Part(Bench,Oak,{0,0,31},{191,152,12});
    Part(Bench,Pine,{0,0,89},{200,166,16});
    Part(Bench,Gold,{0,0,97},{201,167,4});
    Part(Bench,Bone,{0,0,103},{200,165,10});
    for (int i=0;i<3;++i)
    {
        auto* Flour=Group({-68.+i*57,-47,108},Bench);
        Flour->SetRelativeScale3D(FVector(i==1?1.46:1.23));
        Sack(Flour,true);
    }
    Part(Bench,Wood,{-23,32,112},{116,80,7});
    Part(Bench,Hide,{65,28,126},{56,56,35},Drum);
    Part(Bench,FadedOak,{65,28,143},{62,62,6},Drum);
    Part(Bench,Cream,{65,28,146},{52,52,5},Ball);
    Roller=Group({-26,57,125},Bench);
    Part(Roller,Leather,{0,0,0},{9,9,112},Drum,FRotator(90,0,0));
    Part(Roller,Ochre,{0,0,0},{22,22,81},Drum,FRotator(90,0,0));
    Mix=Group({-17,13,117},Bench);
    Part(Mix,Cream,{0,0,11},{63,45,31},Ball);
    Lamp(Bench,{-32,41,212},{1.f,.71f,.36f},4,335);

    // Front-open cabinet with a separate visible tray for the overnight batch.
    auto* Cabinet=Group({530,-234,0},Inn);
    Block(Cabinet,{0,-8,100},{194,183,200});
    Part(Cabinet,Hide,{0,-68,96},{184,24,193});
    for (double X:{-88.,88.})
    {
        Part(Cabinet,Pine,{X,1,94},{15,158,190});
        Part(Cabinet,Gold,{X,81,98},{10,6,182});
    }
    for(int i=0;i<4;++i)
    {
        double H=13.+i*58.;
        Part(Cabinet,Oak,{0,2,H},{187,164,13});
        Part(Cabinet,FadedOak,{0,80,H},{188,11,14});
        if(i!=3) Part(Cabinet,Guide,{0,-49,H+10},{148,7,5});
    }
    Part(Cabinet,Jade,{0,-30,194},{180,99,5});
    Part(Cabinet,Gold,{0,18,195},{178,4,6});
    for (double Side:{-1.,1.})
    {
        Part(Cabinet,Gold,{Side*87,80,190},{19,17,15});
        Part(Cabinet,Gold,{Side*87,80,204},{15,15,16},Ball);
    }
    Rise=Group({0,17,0},Cabinet);
    Baked=Group({0,17,0},Cabinet);
    for(double Side:{-1.,1.}) for(int j=0;j<2;++j)
    {
        Part(Rise,Cream,{Side*37.,26,88.+58*j},{55,47,28},Ball);
        Loaf(Baked,{Side*37.,26,85.+58*j});
    }
    Candle(Cabinet,{66,-15,197});
    Lamp(Cabinet,{0,59,101},{1.f,.54f,.18f},3,253);
}

void Smithy()
{
    auto* G=Group({535,248,0},Inn);
    // Same solid footprint as the path planner uses. The smith works from the open north side.
    Block(G,{0,16,48},{195,198,95});
    Part(G,Soot,{0,17,4},{203,198,7});
    for (int X=-1;X<=1;++X) for (int Y=-1;Y<=1;++Y)
        Part(G,(X+Y)%2?Steel:Patina,{66.*X,17.+64.*Y,8},{64,62,6});

    // Oak stump and iron anvil, with the horn pointing toward the counter.
    auto* Stump=Group({-33,-29,11},G);
    Part(Stump,Grain,{0,0,27},{76,76,54},Drum);
    for(double Z:{9.,46.}) Part(Stump,Rail,{0,0,Z},{79,79,7},Drum);
    Part(Stump,FadedOak,{0,0,54},{73,73,3},Drum);
    Part(Stump,Stamped,{0,0,61},{52,44,10});
    Part(Stump,Steel,{0,0,73},{29,31,22});
    Part(Stump,Tin,{0,0,88},{83,38,14});
    Part(Stump,Tin,{-53,0,88},{24,21,37},Cone,FRotator(-90,0,0));
    Part(Stump,Black,{27,2,95},{8,8,2});
    HotSteel=Group({0,0,96},Stump);
    Part(HotSteel,Fire,{0,0,3},{49,12,6});
    Part(HotSteel,Guide,{0,1,6},{29,9,1.5});

    // Pivot about the grip nearest the player so the head travels in an arc.
    Hammer=Group({13,-56,88},Stump);
    Part(Hammer,Oak,{0,25,6},{8,8,67},Drum,FRotator(0,0,90));
    Part(Hammer,Leather,{0,5,6},{10,10,22},Drum,FRotator(0,0,90));
    Part(Hammer,Steel,{0,55,6},{22,20,38});
    for (double Z:{-13.,25.}) Part(Hammer,Tin,{0,55,Z},{25,22,5});
    for(int i=0;i<8;++i)
        ForgeSparks[i]=Part(HotSteel,i%2?Guide:Fire,{0,0,0},{4,4,12},Ball);

    // Ember bowl, tongs and a rack of ready tools.
    auto* Hearth=Group({55,20,12},G);
    Part(Hearth,Granite,{0,0,26},{87,87,54},Drum);
    Part(Hearth,Steel,{0,0,57},{95,95,15},Drum);
    Part(Hearth,Fire,{0,0,65},{79,79,4},Drum);
    Forgelight=Group({0,0,65},Hearth);
    for (int i=0;i<7;++i)
    {
        const double A=i*PI/3;
        const FVector P=i==6?FVector::ZeroVector:FVector(24*FMath::Cos(A),24*FMath::Sin(A),0);
        const double H=i==6?72.:38.+(i%3)*8.;
        Part(Forgelight,Fire,P+FVector(0,0,H*.43),{21,22,H},Cone);
        Part(Forgelight,Guide,P+FVector(0,0,10),{17,17,28},Ball);
    }
    Lamp(Hearth,{0,0,110},{1.f,.27f,.045f},5,220);
    Part(G,Pine,{-45,75,24},{98,52,28});
    Part(G,Oak,{-45,75,41},{105,57,10});
    for(int i=0;i<3;++i)
        Part(G,Zinc,{-65.+i*22,76,51},{18,39,10},nullptr,FRotator(0,9,0));
    for(double Side:{-1.,1.})
        Part(G,Stamped,{42.+Side*6,-50,18},{5,55,6},nullptr,FRotator(0,Side*23,0));
}

void WorkForge(const FStageFrame& S)
{
    const double T=S.Time;
    const double Beat=FMath::Fmod(T*1.65,1.);
    const double Lift=FMath::Square(FMath::Sin(Beat*PI));
    Forgelight->SetRelativeScale3D({1,1,.95+.13*FMath::Sin(T*7.)+.09*FMath::Sin(T*11.)});
    Show(HotSteel,S.Forging);
    if (!S.Forging)
    {
        Hammer->SetRelativeLocation({53,-14,111});
        Hammer->SetRelativeRotation(FRotator(0,75,0));
        return;
    }
    Hammer->SetRelativeLocation({0,-55,117});
    Hammer->SetRelativeRotation(FRotator(0,0,-Lift*52.));
    for(int i=0;i<8;++i)
    {
        const double A=i*PI*.25;
        const double U=FMath::Min(1.,Beat*1.75);
        ForgeSparks[i]->SetRelativeLocation({U*55.*FMath::Cos(A),U*47.*FMath::Sin(A),8+156*U*(1.-U)});
        ForgeSparks[i]->SetRelativeScale3D(FVector(.05,.05,.16)*(1.-U));
    }
}

void Counter()
{
    auto* Bar=Group({0,268,0},Inn);
    Block(Bar,{0,0,52},{620,102,104});
    Part(Bar,Pine,{0,0,46},{620,101,92});
    for (int i=-8;i<=8;++i) Part(Bar,i%2?Wood:Oak,{i*36.,52,47},{34,9,89});
    for(int j=-1;j<=1;++j) Part(Bar,FadedOak,{0,39.*j,97},{638,38,13});
    for(double Side:{-1.,1.})
    {
        Part(Bar,Gold,{0,57*Side,96},{641,6,7});
        Part(Bar,Gold,{311*Side,0,103},{8,120,7});
        Part(Bar,Pine,{307*Side,54,50},{19,11,93});
        Candle(Bar,{Side*269,-22,104});
        Mug(Bar,{Side*224,15,104});
        Loaf(Bar,{Side*166,-21,113});
        for (int i=0;i<2;++i) Mug(Bar,{Side*(129.+i*34),18,104});
        auto* Page=Group({Side*23,0,105},Bar);
        Page->SetRelativeRotation(FRotator(-Side*5,0,0));
        Part(Page,Leather,{0,0,0},{47,67,5});
        Part(Page,Bone,{0,0,4},{44,63,5});
        for(int i=0;i<4;++i) Part(Page,Oak,{0,-15.+i*9,7},{26,2,1});
    }
    Part(Bar,Ink,{72,-12,114},{22,22,20},Drum);
    Part(Bar,Cloth,{80,-20,139},{13,7,52},Ball,FRotator(21,0,0));
    Lamp(Bar,{0,-22,283},{1.f,.69f,.36f},14,605);
}

USceneComponent *Planter=nullptr,*Sprouts=nullptr,*Kettle=nullptr,*Bubbles[5]{};
void MakeBackroom(USceneComponent* R)
{
    Planter=Group({-530,-14,0},R);
    Part(Planter,Oak,{0,0,31},{164,97,61});
    Part(Planter,Gold,{0,0,59},{169,101,8});
    Part(Planter,Leather,{0,0,66},{151,86,10});
    Sprouts=Group({0,0,69},Planter);
    for(int j=-2;j<3;++j)
    {
        double X=j*28.,Y=(j%2)*19.;
        Part(Sprouts,Leaf,{X,Y,22},{5,5,44},Drum);
        for(double D:{-1.,1.})Part(Sprouts,Jade,{X+D*9,Y,20},{28,19,7},Ball,FRotator(D*38,0,0));
        Part(Sprouts,j%2?Violet:Amber,{X,Y,46},{23,23,28},Ball);
        Part(Sprouts,Guide,{X,Y+8,52},{13,13,13},Ball);
    }
    Kettle=Group({-520,231,0},R);
    Part(Kettle,Granite,{0,0,11},{144,144,22},Drum);
    Part(Kettle,Amber,{0,0,30},{94,94,34},Ball);
    Part(Kettle,Plum,{0,0,76},{140,140,106},Ball);
    Part(Kettle,Gold,{0,0,109},{130,130,15},Drum);
    Part(Kettle,Jade,{0,0,118},{116,116,10},Drum);
    for(int j=0;j<5;++j)Bubbles[j]=Part(Kettle,Aqua,{0,0,0},{15,15,15},Ball);
    for(double D:{-1.,1.})Part(Kettle,Gold,{D*69,0,99},{33,47,12},Drum);
}

void Tavern()
{
    auto* R=Inn;
    Part(R,Hide,{0,0,-24},{1370,842,48},nullptr,FRotator::ZeroRotator,true)->SetCastShadow(false);
    FRandomStream Rand(129);
    for(int j=0;j<18;j++)
    {
        double X=-680;
        while(X<679)
        {
            const double Len=FMath::Min(680.-X,215.+Rand.FRand()*236.);
            Part(R,Rand.FRand()<.55f?Wood:Oak,{X+Len*.5,-392.+46*j,0},{Len-1.5,44.65,2.});
            X+=Len;
        }
    }
    Part(R,Wine,{0,-86,1.4},{181,574,1});
    for (double Side:{-1.,1.})
    {
        Block(R,{Side*682,0,125},{17,848,250});
        Block(R,{0,Side*407,125},{1370,18,250});
        Part(R,Pine,{Side*672,0,19},{22,833,45});
        Part(R,Gold,{Side*666,0,43},{9,833,3});
        Part(R,Pine,{0,416*Side,11},{1365,11,23});
        Part(R,Gold,{Side*81,-86,2.2},{4,570,1});
        Part(R,Gold,{Side*68,-86,2.2},{1.5,570,1});
        Part(R,Gold,{Side*36,-274,2.2},{4,101,1},nullptr,FRotator(0,45*Side,0));
        Part(R,Gold,{Side*36,-203,2.2},{4,101,1},nullptr,FRotator(0,-45*Side,0));
        Part(R,Pine,{Side*384,-400,137},{569,28,279});
        for(int i=0;i<10;i++) Part(R,Grain,{Side*384,-383,i*26.+14},{569,12,24});
        for(double X:{-650.,-405.,-114.})
        {
            Part(R,Hide,{X*Side,-368,145},{23,33,292});
            Part(R,Gold,{X*Side,-368,264},{27,38,9});
        }
        auto* Shelf=Group({Side*261,-354,0},R);
        for(int j=0;j<3;j++)
        {
            Part(Shelf,FadedOak,{0,-4,95.+j*65},{212,39,8});
            for(int k=-3;k<=3;k++)
            {
                const FVector P(k*28.,0,99.+j*65);
                auto C=(k+j)%3==0?Teal:(k+j)%2?Red:Gold;
                double H=Rand.FRandRange(20,33);
                Part(Shelf,C,P+FVector(0,0,H*.5),{14,14,H},Drum);
                Part(Shelf,C,P+FVector(0,0,H),{7,7,24},Drum);
                Part(Shelf,Cloth,P+FVector(0,0,13),{15,15,9},Drum);
            }
        }
        auto* Window=Group({534*Side,-374,0},R);
        Part(Window,Guide,{0,0,182},{179,8,143});
        for(double X:{-89.,-30.,30.,89.}) Part(Window,Hide,{X,8,182},{9,12,151});
        for(double Z:{110.,179.,250.}) Part(Window,Hide,{0,11,Z},{182,15,9});
        Part(Window,Oak,{0,24,103},{197,46,16});
        Part(R,Wine,{Side*403,-333,203},{51,6,123});
        Part(R,Gold,{Side*403,-328,207},{28,4,28},nullptr,FRotator(45,0,0));
        Part(R,Wine,{Side*403,-324,207},{19,4,19},nullptr,FRotator(45,0,0));
        Lamp(R,{Side*408,38,345},{1.f,.63f,.32f},18,724);
        for(double Y:{-105.,130.,395.})
        {
            Part(R,Hide,{Side*666,Y,44},{35,37,97});
            Part(R,Gold,{Side*666,Y,94},{41,42,11});
        }
    }
    Part(R,Pine,{0,-376,283},{1360,52,22});
    Block(R,{0,-376,116},{1320,81,240});
    // The back entrance is recessed for an unobstructed walk to either chair.
    Part(R,Night,{0,-411,132},{224,16,264});
    Part(R,Denim,{0,-399,111},{182,9,219});
    Part(R,Ice,{0,-400,15},{183,11,16});
    for(double Side:{-1.,1.})
    {
        auto* Door=Group({Side*92,-389,0},R);
        Door->SetRelativeRotation(FRotator(0,Side*44,0));
        Part(Door,Oak,{-Side*34,0,119},{69,12,223});
        for (double Z:{27.,182.,210.}) Part(Door,Hide,{-Side*34,9,Z},{68,6,9});
        Part(Door,Gold,{-Side*52,12,88},{12,10,12},Ball);
        Part(R,Gold,{Side*97,-357,117},{6,7,230});
    }
    Lamp(R,{0,-323,111},{.21f,.52f,1.f},8,329);
    Lamp(R,{0,-113,400},{1.f,.73f,.49f},26,880);
    // A small cellar dock carries the casks outside the player collision rail.
    Part(R,Pine,{-743,231,-18},{147,249,28});
    Part(R,Gold,{-811,231,-6},{7,245,7});
    for(double Y:{174.,287.}) Keg(R,{-743,Y,-3});
    TablePlace(0,-244);TablePlace(1,244);
    for (int i=0;i<4;++i) SeatedBody(i);
    Kitchen();Smithy();Counter();MakeBackroom(R);

    Handcart=Group({0,0,0},R);
    Part(Handcart,Oak,{0,0,39},{109,101,12});
    for (double Side:{-1.,1.})
    {
        Part(Handcart,FadedOak,{Side*50,0,55},{8,103,29});
        Part(Handcart,Wood,{0,Side*46,54},{93,9,26});
        Part(Handcart,Leather,{Side*35,71,44},{5,84,7},nullptr,FRotator(0,0,-11));
        Part(Handcart,Hide,{Side*59,0,35},{64,64,11},Drum,FRotator(90,0,0));
        Part(Handcart,Gold,{Side*65,0,35},{16,16,6},Drum,FRotator(90,0,0));
        Sack(Group({Side*23,-12,47},Handcart),true);
    }
    Sack(Group({0,21,48},Handcart),true);

    Till=Group({0,0,0},R);
    for (int i=0;i<4;++i)
    {
        Part(Till,Gold,{-29.+20*i,5.,i%2?6.:16.},{20,20,5},Drum,FRotator(60,20,0));
        Part(Till,Guide,{-29.+20*i,5.,i%2?6.:16.},{13,13,5.5},Drum,FRotator(60,20,0));
    }
    GoalRing=Group({0,0,4},R);
    for(int i=0;i<8;++i)
    {
        const double A=i*45.;
        Part(GoalRing,Guide,FRotator(0,A,0).Vector()*28,{5,18,2},nullptr,FRotator(0,A,0));
    }
}

void Serve(const FStageFrame& S,float Rate,bool* Visible)
{
    Show(Planter,S.Plant);Show(Sprouts,S.Growing && S.Plant);Show(Kettle,S.Alchemy);
    if(S.Alchemy)for(int j=0;j<5;++j)
    {
        double A=FMath::Fmod(S.Time*.45+j*.37,1.);
        Bubbles[j]->SetRelativeLocation({FMath::Sin(j*12.+A*2)*33,25*FMath::Cos(j*2.+A),118+73*A});
        Bubbles[j]->SetRelativeScale3D(FVector(.16*FMath::Sin(A*PI)));
    }
    const auto& Farmer=S.Farmer;
    Show(Handcart,Farmer.Role==4 && Farmer.Pos.Y>-267.);
    if(Farmer.Role==4)
    {
        if(Handcart->IsVisible())
            Handcart->SetRelativeLocation({0,Farmer.Pos.Y-106.,1});
        Pose(Figures[4],InnPoint(Farmer.Pos,3),Farmer.Face,Farmer.Walking,Rate*.6f);
        Visible[4]=true;
    }
    bool Seated[4]={};
    for (int i=0;i<2;++i)
    {
        const auto& G=S.Guests[i];
        const int Role=G.Role;
        for (int j=0;j<5;++j) Show(Dishes[i][j],Role>=0 && G.Seated && (G.Meal & (1<<j))!=0);
        if(Role<0 || Role>=4) continue;
        if (G.Seated)
        {
            Seated[Role]=true;
            const double Phase=S.Time*2.3+Role*1.8;
            auto* Body=Sitting[Role];
            if (!Body->IsVisible() || SatAt[Role]>S.Time) SatAt[Role]=S.Time;
            const double Lower=FMath::Square(FMath::Clamp(1.-(S.Time-SatAt[Role])/.42,0.,1.));
            Body->SetRelativeLocation({i==0?-244.:244.,-114.-4.*Lower,31.*Lower});
            Body->SetRelativeRotation(FRotator(0,(i==0?46.:-46.)*Lower,0));
            Heads[Role]->SetRelativeRotation(FRotator(0,12*FMath::Sin(Phase*.56),4*FMath::Sin(Phase)));
            Arms[Role]->SetRelativeRotation(FRotator(0,0,G.Meal?-25.-18.*FMath::Sin(Phase*2.):0.));
        }
        else
        {
            Pose(Figures[Role],InnPoint(G.Pos,3),G.Face,G.Walking,Rate*.62f);
            Visible[Role]=true;
        }
    }
    for(int i=0;i<4;++i)Show(Sitting[i],Seated[i]);
    Show(Till,S.PaidTable>=0 && S.PaidAge>=0 && S.PaidAge<1.7);
    if (Till->IsVisible())
    {
        const double T=S.PaidAge/1.7;
        Till->SetRelativeLocation({30.*(1.-T),155.+85.*T,115+126*Pulse(S.PaidAge,1.7)});
    }
    Show(GoalRing,S.HasGoal);
    if(S.HasGoal)GoalRing->SetRelativeLocation(FVector(S.Goal,6));
    Show(Mix,S.Dough || S.Kneading);
    if (S.Kneading)
    {
        const double Stroke=FMath::Sin(S.Time*6.);
        Roller->SetRelativeLocation({-17,14.+20.*Stroke,144.-3.*Stroke*Stroke});
        Roller->SetRelativeRotation(FRotator(0,0,Stroke*92.));
        Mix->SetRelativeScale3D({1.+.1*Stroke,.98,.74-.09*Stroke});
    }
    else
    {
        Roller->SetRelativeLocation({-26,57,125});
        Roller->SetRelativeRotation(FRotator(0,-11,0));
        Mix->SetRelativeScale3D(FVector::OneVector);
    }
    Show(Rise,S.Ferment && !S.Ripe);Show(Baked,S.Ripe);
    WorkForge(S);
}
