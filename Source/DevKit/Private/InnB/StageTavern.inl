// Furniture footprints deliberately leave a continuous aisle between tables and bar.
USceneComponent *GoalRing=nullptr,*Till=nullptr,*Mix=nullptr,*Rise=nullptr;
USceneComponent* Dishes[2][5]{};
USceneComponent *Handcart=nullptr,*Baked=nullptr;
USceneComponent *Hammer=nullptr,*HotSteel=nullptr;
UPointLightComponent* ForgeLight=nullptr;
UStaticMeshComponent* ForgeSparks[8]{};

void TablePlace(int Index,double X)
{
    auto* Desk=Group({X,-12,0},Inn);
    Block(Desk,{0,-32,50},{178,212,100});
    // NightRaven.blend stores both sets in room space. Retarget just the
    // occupied stool to Chair(Index), leaving the inner aisle clear.
    MountAt(Desk,Index?TEXT("SM_NR_TableR"):TEXT("SM_NR_TableL"),{},
        {Index?279.:-279.,-44.5,0},{.75,.75,.875});
    MountAt(Desk,Index?TEXT("SM_NR_SeatR"):TEXT("SM_NR_SeatL"),{0,-102,0},
        {Index?331.1:-226.9,-177.7,0},{.806,.806,.697});
    const FVector Meal(Index?34.:-16.,Index?0.:-31.,94.);
    for (int i=0;i<5;++i)
    {
        auto* Food=Dishes[Index][i]=Group(Meal,Desk);
        Good(Food,i);
        if(i==3)Food->SetRelativeRotation(FRotator(0,66,0));
    }
}

void Kitchen()
{
    // Use the actual Bakery.blend preparation board, oven, proofing plate and
    // tray as two independent work stations. B/C has no cellar or builder.
    auto* Bench=Group({-530,-234,0},Inn);
    Block(Bench,{0,-8,51},{194,183,102});
    Fit(Bench,TEXT("SM_NRB_Bench"),{0,11,0},{.65,.83,.90});
    Fit(Bench,TEXT("SM_NRB_Storage"),{13,-93,0},{.49,.42,.82});
    Fit(Bench,TEXT("SM_NRB_Crock"),{30,-91,81.5},FVector(.66));
    Fit(Bench,TEXT("SM_NRB_Bowl"),{67,-91,81.5},FVector(.73));
    Fit(Bench,TEXT("SM_NRB_Open"),{-82,-43,.5},FVector(.65));
    Fit(Bench,TEXT("SM_NRB_Footcloth"),{0,115,1.},{.62,.61,.81},false);
    Fit(Bench,TEXT("SM_NRB_Bowl"),{64,5,92.},FVector(.82));
    Mix=Group({-28,-4,92.},Bench);
    Fit(Mix,TEXT("SM_NRB_Idle"),{},FVector(.86));
    Lamp(Bench,{-32,41,200},{1.f,.71f,.36f},5,335);

    auto* Cabinet=Group({530,-234,0},Inn);
    Block(Cabinet,{0,-8,100},{194,183,200});
    Fit(Cabinet,TEXT("SM_NRB_Hearth"),{-10,-43,0},{.61,.48,.63});
    Fit(Cabinet,TEXT("SM_NRB_Bench"),{0,58,0},{.57,.45,.68});
    Lamp(Cabinet,{-9,19,99},{1.f,.4f,.098f},5,245);
    Rise=Group({-17,47,69.5},Cabinet);
    Fit(Rise,TEXT("SM_NRB_Platter"),{},FVector(1.14,.79,1.));
    Fit(Rise,TEXT("SM_NRB_Proof"),{},FVector(.81,.69,.84));
    Baked=Group({-17,47,69.5},Cabinet);
    Fit(Baked,TEXT("SM_NRB_Ready"),{},{.87,.76,.87});
    for(double Side:{-1.,1.})for(double Row:{-1.,1.})
        Fit(Baked,TEXT("SM_NRB_Batard"),{Side*22,Row*12,5.7},FVector(.69));
}

void Smithy()
{
    auto* G=Group({535,248,0},Inn);
    Block(G,{0,16,48},{195,198,95});
    MountAt(G,TEXT("SM_NR_Forge"),{53,21,0},{693.5,323.6,0},{.56,.58,.69});
    auto* Stump=Group({-42,-29,0},G);
    MountAt(Stump,TEXT("SM_NR_Anvil"),{},{540.5,370.8,0},FVector(.90));
    // The original hammer is exported in room space. Put its grip on a
    // separate pivot so a strike ends on the very same face of the anvil.
    Hammer=Group({-31.5,31.5,98.1},Stump);
    MountAt(Hammer,TEXT("SM_NR_Hammer"),{},{505.5,405.8,109},FVector(.90));
    HotSteel=Group({13,0,99.},Stump);
    Part(HotSteel,Fire,{0,0,3},{49,12,6});
    Part(HotSteel,Guide,{0,1,6},{29,9,1.5});
    for(int i=0;i<8;++i)
        ForgeSparks[i]=Part(HotSteel,i%2?Guide:Fire,{0,0,0},{4,4,12},Ball);
    ForgeLight=NewObject<UPointLightComponent>(Actor);
    ForgeLight->SetupAttachment(G);
    ForgeLight->SetMobility(EComponentMobility::Movable);
    ForgeLight->SetRelativeLocation({14,23,94});
    ForgeLight->SetLightColor({1.f,.28f,.04f});
    ForgeLight->SetIntensityUnits(ELightUnits::Candelas);
    ForgeLight->SetAttenuationRadius(242.f);
    ForgeLight->SetCastShadows(false);
    ForgeLight->RegisterComponent();
}

void WorkForge(const FStageFrame& S)
{
    const double T=S.Time;
    const double Beat=FMath::Fmod(T*1.65,1.);
    const double Lift=S.Forging?FMath::Square(FMath::Sin(Beat*PI)):0.;
    ForgeLight->SetIntensity(float(5.1+.55*FMath::Sin(T*7.)+.4*FMath::Sin(T*11.)+3.*Lift));
    Show(HotSteel,S.Forging);
    Hammer->SetRelativeRotation(FRotator(41.*Lift,0,22.*Lift));
    Hammer->SetRelativeLocation({-31.5,31.5,S.Forging?104.1:98.1});
    if(!S.Forging)return;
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
    for(auto* Key:{TEXT("SM_NR_Counter"),TEXT("SM_NR_Service")})
        MountAt(Bar,Key,{},{0,301.9,0},{.92,.64,.84});
    Lamp(Bar,{0,-22,283},{1.f,.69f,.36f},14,605);
}

USceneComponent *Planter=nullptr,*Sprouts=nullptr,*Kettle=nullptr,*Bubbles[5]{};
void MakeBackroom(USceneComponent* R)
{
    Planter=Group({-530,-14,0},R);
    Fit(Planter,TEXT("SM_NR_WingBox"),{7,0,0},{1.12,1.22,.65});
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
    MountAt(Kettle,TEXT("SM_NR_Lab"),{},{-656.6,341.1,0},{.84,.68,.86});
    for(int j=0;j<5;++j)Bubbles[j]=Part(Kettle,Aqua,{0,0,0},{15,15,15},Ball);
    Lamp(Kettle,{6,-8,158},{.10f,.95f,.66f},2.3f,194);
}

void Tavern()
{
    auto* R=Inn;
    // This invisible floor retains the original collision and controller
    // height. All Night Raven meshes are nonblocking decoration.
    auto* Floor=Part(R,Hide,{0,0,-24},{1370,842,48},nullptr,FRotator::ZeroRotator,true);
    Floor->SetHiddenInGame(true);
    Floor->SetCastShadow(false);
    for(double Side:{-1.,1.})
    {
        Block(R,{Side*682,0,125},{17,848,250});
        Block(R,{0,Side*407,125},{1370,18,250});
        Lamp(R,{Side*162,-324,157},{1.f,.45f,.11f},3.3f,245);
    }
    Block(R,{0,-376,116},{1320,81,240});
    Lamp(R,{0,-297,75},{.18f,.76f,.81f},1.2f,225);
    MountAt(R,TEXT("SM_NR_Brewery"),{564,-21,0},{540.6,-426.3,0},{.405,.53,.58});
    TablePlace(0,-244);TablePlace(1,244);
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
    for (int i=0;i<2;++i)
    {
        const auto& G=S.Guests[i];
        const int Role=G.Role;
        for (int j=0;j<5;++j) Show(Dishes[i][j],Role>=0 && G.Seated && (G.Meal & (1<<j))!=0);
        if(Role<0 || Role>=4) continue;
        Figures[Role].Body->SetRelativeScale3D(FVector::OneVector);
        Pose(Figures[Role],InnPoint(G.Pos,3),G.Face,G.Walking,Rate*.62f,G.Seated);
        Visible[Role]=true;
    }
    Show(Till,S.PaidTable>=0 && S.PaidAge>=0 && S.PaidAge<1.7);
    if (Till->IsVisible())
    {
        const double T=S.PaidAge/1.7;
        Till->SetRelativeLocation({30.*(1.-T),155.+85.*T,115+126*Pulse(S.PaidAge,1.7)});
    }
    Show(GoalRing,S.HasGoal);
    if(S.HasGoal)GoalRing->SetRelativeLocation(FVector(S.Goal,6));
    Show(Mix,S.Dough || S.Kneading);
    const double Stroke=S.Kneading?FMath::Sin(S.Time*6.):0.;
    Mix->SetRelativeScale3D({1.+.12*Stroke,1.-.08*Stroke,1.-.18*Stroke});
    Show(Rise,S.Ferment && !S.Ripe);Show(Baked,S.Ripe);
    WorkForge(S);
}
