// Six landings and continuous bridges. Prop instances belong to each branch so
// simultaneous placements in the two rooms never steal a mesh from each other.
static constexpr int CargoBits[]={4,8,32,64,128,256,512,1024};
static constexpr int CargoCount=UE_ARRAY_COUNT(CargoBits);
struct FBranch
{
    USceneComponent *Fiend=nullptr,*Trail=nullptr,*Money=nullptr,*Slime=nullptr,*Fog=nullptr;
    USceneComponent* Goods[CargoCount]{};
    UStaticMeshComponent* Drops[12]{};
    USceneComponent *Paving=nullptr,*Ruin=nullptr;
    FGelResponse Gel;
    RavenCast::FNightRose Ambusher;
};
FBranch Branches[2];
USceneComponent *ChestProp=nullptr,*LowerTrap=nullptr,*Spikes=nullptr,*Spark=nullptr;
UStaticMeshComponent* Sparks[12]{};
FGelResponse CagedGel,TrainingGel;

// B/C keeps its original six nodes and angled crossings. The existing
// room meshes share one centre, including each floor's own baked lighting.
// Side arches are cut at the passage so they never hide a travelling hero.
void Chamber(USceneComponent* Room,const TCHAR* Floor,const TCHAR* Detail)
{
    for(auto* Key:{TEXT("SM_FG_Foot"),TEXT("SM_FG_Rib"),TEXT("SM_FG_RibArch"),
                   TEXT("SM_FG_Sky"),TEXT("SM_FG_Shafts"),TEXT("SM_FG_Dust")})
        Fit(Room,Key,{},FVector::OneVector,false);
    if(Floor)Fit(Room,Floor,{},FVector::OneVector,false);
    if(Detail)Fit(Room,Detail,{},FVector::OneVector,false);
    if(Detail && !FCString::Strcmp(Detail,TEXT("SM_FG_Thorn")))
        Fit(Room,TEXT("SM_FG_Swords"),{},FVector::OneVector,false);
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
    GelKit.SpawnGel(Actor,CageSlime,CagedGel,.51);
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
    GelKit.SpawnGel(Actor,NestSlime,TrainingGel,.62);
    Rations=Group({84,75,48},Pit);
    Rations->SetRelativeScale3D(FVector(1.5));
    Part(Rations,Bone,{0,0,0},{66,66,8},Drum);
    Loaf(Rations,{0,0,12});
    Lamp(Pit,{0,40,198},{.29f,.97f,.76f},10,411);
}

void ThroneHall()
{
    Court=Group({KeepX,0,0});
    auto* Hall=Group({-75,0,0},Court);
    Hall->SetRelativeScale3D({1.63,1.35,1.03});
    Chamber(Hall,TEXT("SM_FG_RoyalFloor"),TEXT("SM_FG_Thorn"));
    for(double Sign:{-1.,1.})
    {
        Fit(Hall,TEXT("SM_FG_Flank"),{},{Sign,1,1},false);
        Fit(Hall,TEXT("SM_FG_FlankArch"),{},{Sign,1,1},false);
        Lamp(Court,{Sign*415,-161,285},{.29f,.49f,1.f},18,560);
    }
    Lamp(Court,{66,50,320},{1.f,.59f,.28f},23,533);
    Incubator(); Nursery();

    Glimmers=Group({0,0,0},Court);
    for (int i=0;i<12;++i)
        Motes[i]=Part(Glimmers,i%2?Mist:Guide,{0,0,0},{8,8,13},Ball);
}

void TendCourt(const FStageFrame& S,float Rate)
{
    const double T=S.Time;
    King.Body->SetRelativeScale3D(FVector(1.));
    Pose(King,RoomPoint(65,-30,51),S.Training?128.:S.Luring?52.:90.,false,Rate,false,S.Luring || S.Training);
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
            CagedGel.Advance(T,1.,Rate<=0.,{0,-35},0.,Hop,0.,0.);
            CagedGel.Pin(18.+44.*Hop);
            CageSlime->SetRelativeLocation({0,-35,46.+44.*Hop});
        }
    }

    Show(NestSlime,S.Caught || S.Training);
    Show(Rations,S.Training);
    const double Cycle=FMath::Fmod(T*1.03,1.);
    const double Reach=S.Training?FMath::Square(FMath::Sin(Cycle*PI)):0.;
    if (NestSlime->IsVisible())
    {
        const double Leap=4*Reach*(1.-Reach);
        const FVector2D Offset(-91.*Reach,13.);
        TrainingGel.Advance(T,1.,Rate<=0.,Offset,27.*Reach,0.,.44*Reach,Leap,Reach);
        TrainingGel.Pin(56.*Leap);
        NestSlime->SetRelativeLocationAndRotation(FVector(Offset,56.+56.*Leap),FRotator(0,TrainingGel.Heading,0));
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

void Landing(double X,const TCHAR* Floor,const TCHAR* Detail)
{
    auto* Room=Group({X,0,0},Keep);
    Room->SetRelativeScale3D({.287,.41,.34});
    Chamber(Room,Floor,Detail);
    Lamp(Keep,{X,-37,120},{.28f,.51f,1.f},4.6f,238.f);
}

// The diagonal routes bend round the two rear buttresses. The actor, preview
// and nameplate share the same projection, while room entry times stay intact.
static FVector2D BridgePoint(FVector2D P)
{
    const double T=FMath::Clamp(FMath::Abs(P.Y)/222.,0.,1.);
    P.Y+=66.*FMath::Sin(PI*T);
    return P;
}

void Bridge(FVector2D A,FVector2D B,USceneComponent* Trail,EColor Hue)
{
    const double Heading=FVector(B-A,0).Rotation().Yaw;
    const bool Diagonal=A.Y!=B.Y;
    const FVector Centre((A+B)*.5+FVector2D(0,Diagonal?50.:0.),0);
    const double Len=(B-A).Size()-(Diagonal?110.:195.);
    const FRotator HeadingRot(0,Heading,0);
    auto* Span=Group(Centre,Keep);
    Span->SetRelativeRotation(HeadingRot);
    // Two north landings meet at their outer edge. The master centres the
    // stair at (-253,-253.5) cm and ends its paving at Y=-290 cm.
    // Sink the overlapping ends below the flags, including the raised stone
    // trim (51.55 cm in the master), without covering the deck on the span.
    Part(Span,Night,{0,0,-53},{Len,106,91});
    const FVector Scale(.52,Len/155.,.088);
    for(double Side:{-1.,1.})
    {
        Fit(Span,TEXT("SM_FG_Landing"),{-Side*289.8*Scale.Y,Side*253.*Scale.X,-5.6},
            Scale,false,Side*90.);
    }
    auto* Arrows=Group(Centre,Trail);
    Arrows->SetRelativeRotation(HeadingRot);
    for(int i=-1;i<=1;++i) for(double Side:{-1.,1.})
        Part(Arrows,Hue,{i*21.,Side*4.,2},{15,3,2},nullptr,FRotator(0,-Side*37,0));
}

void Branch(int Index,double Y)
{
    auto& B=Branches[Index];
    const bool IsTrap=Index==0;
    const auto GlowColor=IsTrap?Fire:Aqua;
    auto* Cell=Group({0,Y,0},Keep);
    const FVector Size(.36,.43,.34);
    auto* Shell=Group({},Cell);
    Shell->SetRelativeScale3D(Size);
    Chamber(Shell,nullptr,nullptr);
    B.Paving=Group({},Shell);
    B.Ruin=Group({},Shell);
    Fit(B.Paving,TEXT("SM_FG_Diagonal"),{},FVector::OneVector,false);
    Fit(B.Paving,IsTrap?TEXT("SM_FG_Swords"):TEXT("SM_FG_Corral"),{},FVector::OneVector,false);
    Fit(B.Ruin,IsTrap?TEXT("SM_FG_BellFloor"):TEXT("SM_FG_Diagonal"),{},FVector::OneVector,false);
    Fit(B.Ruin,IsTrap?TEXT("SM_FG_Bellfall"):TEXT("SM_FG_Effigy"),{},FVector::OneVector,false);
    B.Trail=Group({0,0,0},Keep);
    Bridge({-305,0},{0,Y},B.Trail,GlowColor);
    Bridge({0,Y},{293,0},B.Trail,GlowColor);
    if (IsTrap)
    {
        Spikes=Group({0,0,1},Cell);
        if(!Kiln)
        {
            Fit(B.Paving,TEXT("SM_FG_Fang"),{},FVector::OneVector,false);
            for(int i=-2;i<=2;++i)for(int j=-1;j<=1;++j)
            {
                FVector P(i*34.,j*35.,0.);
                Part(Cell,Fire,P+FVector(0,0,2),{25,25,3},Drum);
                Part(Spikes,Steel,P+FVector(0,0,19),{23,23,38},Cone);
                Part(Spikes,Zinc,P+FVector(0,0,33),{9,9,15},Cone);
            }
            Lamp(Cell,{0,0,111},{1.f,.12f,.04f},6,264);
        }
    }
    else
    {
        // The open lid must clear the rear piers and hanging cages.
        ChestProp=Group({0,18,4},Cell);
        ChestProp->SetRelativeScale3D(FVector(.69));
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
        LowerTrap=Group({0,0,1},Cell);
        for(int k=-2;k<=2;++k)for(int j=-1;j<=1;++j)
            Part(LowerTrap,Steel,{k*34.,j*35.,19},{23,23,38},Cone);
        Lamp(Cell,{0,0,146},{.23f,.56f,1.f},11,392);
    }

    B.Money=Group({-89,65,14},Cell);
    B.Money->SetRelativeScale3D(FVector(1.45));
    Sack(B.Money,false);
    for(int i=0;i<4;++i)
        Part(B.Money,Gold,{14.+8*i,21.-(i%2)*11.,4.+(i%2)*3},{14,14,6},Drum);
    B.Slime=Group({72,0,15},Cell);
    GelKit.SpawnGel(Actor,B.Slime,B.Gel,.45);
    B.Fiend=Group({74,0,15},Cell);
    if(!B.Ambusher.Spawn(Actor,B.Fiend,.54))
    {
        Part(B.Fiend,Plum,{0,0,28},{60,61,61},Ball);
        Part(B.Fiend,Violet,{0,0,72},{78,79,71},Ball);
        for(double D:{-1.,1.})
        {
            Part(B.Fiend,Gold,{D*17,34,72},{12,11,18},Ball);
            Part(B.Fiend,Plum,{D*29,0,108},{25,23,40},Cone,FRotator(D*24,0,0));
            Part(B.Fiend,Plum,{D*45,0,48},{27,27,62},Cone,FRotator(D*35,0,0));
        }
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
    Landing(-574,TEXT("SM_FG_CourtFloor"),TEXT("SM_FG_RavenGate"));
    Landing(-305,TEXT("SM_FG_Diagonal"),TEXT("SM_FG_Sentry"));
    Landing(293,TEXT("SM_FG_Diagonal"),TEXT("SM_FG_Sentry"));
    Landing(565,TEXT("SM_FG_RoyalFloor"),TEXT("SM_FG_Thorn"));
    Bridge({-574,0},{-305,0},R,Guide);
    Bridge({293,0},{565,0},R,Guide);
    if(FParse::Param(FCommandLine::Get(),TEXT("InnCTutorial")))BuildKiln();
    Branch(0,-222.);Branch(1,222.);
    Lamp(R,{584,30,161},{1.f,.43f,.18f},7,241);
    Lamp(R,{-290,60,404},{.42f,.49f,1.f},20,971);
    Lamp(R,{241,0,395},{.39f,.52f,1.f},19,895);
    Spark=Group({0,0,0},R);
    for(int i=0;i<12;++i)
        Sparks[i]=Part(Spark,i%2?Guide:Fire,{0,0,0},{6,6,22},Ball);
}

void Battle(const FStageFrame& S,float Rate,bool* Visible)
{
    const double T=S.Time;
    const double Spike=Pulse(S.SpikeAge,1.15);
    if(Kiln)TendKiln(S);
    Show(ChestProp,S.Chest);Show(LowerTrap,S.ExtraSpikes);
    LowerTrap->SetRelativeScale3D({1.,1.,.64+1.28*Spike});
    Spikes->SetRelativeScale3D({1.,1.,.64+1.28*Spike});
    for(int i=0;i<2;++i)
    {
        auto& B=Branches[i];
        const bool Ruined=i==0?S.Chronicle && !S.Rebuilt:S.Ruined;
        Show(B.Paving,!Ruined);
        Show(B.Ruin,Ruined);
        const int Mask=S.Items[i];
        Show(B.Trail,S.Path<0 || S.Path==i);
        if (S.Path==i) B.Trail->SetRelativeLocation({FMath::Fmod(T*20.,21.)-10.,0,0});
        else B.Trail->SetRelativeLocation(FVector::ZeroVector);
        Show(B.Money,(Mask&1)!=0);
        // Inventory is debited on entry. Keep the impact visible after that debit.
        const bool InRoom=FMath::Abs(S.Hero.Pos.X)<2. && FMath::Abs(S.Hero.Pos.Y-(i?222.:-222.))<2.;
        Show(B.Fiend,(Mask&2048)!=0 || (InRoom && S.ImpAge<1.1));
        if(B.Fiend->IsVisible())
        {
            const double Age=InRoom?S.ImpAge:20.;
            const double Y=i?222.:-222.;
            if(B.Ambusher.IsReady())B.Ambusher.Ambush(RoomPoint(76,Y,4),RoomPoint(0,Y,4),T,Age);
            else B.Fiend->SetRelativeLocation({76.-48.*Pulse(Age),0,18.+11.*FMath::Sin(T*3.)});
        }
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
            const double Fade=InRoom && !(Mask&2)?FMath::Clamp((1.16-S.SlimeAge)/.37,.02,1.):1.;
            const FVector2D Position(72.-48.*Jump,0.);
            B.Gel.Advance(T,1.,Rate<=0.,Position,InRoom?78.:32.,0.,0.,Jump,InRoom?Pulse(S.SlimeAge-.52,.36):0.);
            B.Slime->SetRelativeScale3D(FVector(Fade));
            B.Slime->SetRelativeLocationAndRotation(FVector(Position,3.+47.*Jump),FRotator(0,B.Gel.Heading,0));
            B.Gel.Pin(47.*Jump/Fade);
        }
        else B.Gel.Reset();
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
    King.Body->SetRelativeScale3D(FVector(.72));
    Pose(King,RoomPoint(590.+13*Strike-38*Counter,-9,17.+10*Counter),S.Duel?170.:115.,false,Rate,false,Counter>0.);
    const bool ShowHit=FMath::Min(S.KingHitAge,S.HeroHitAge)<.58 && H.Role>=0;
    Show(Spark,ShowHit);
    if (ShowHit)
    {
        const bool KingHit=S.KingHitAge<S.HeroHitAge;
        Spark->SetRelativeLocation(KingHit?FVector(559,6,104):FVector(H.Pos,77));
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
        Figures[H.Role].Body->SetRelativeScale3D(FVector(.72));
        const FVector2D Foot=BridgePoint(H.Pos);
        double Face=H.Face;
        if(H.Walking && FMath::Abs(H.Pos.Y)>1.)
        {
            const FVector2D Ahead=BridgePoint(H.Pos+FVector2D(FRotator(0,H.Face,0).Vector()));
            Face=FVector(Ahead-Foot,0).Rotation().Yaw;
        }
        Pose(Figures[H.Role],RoomPoint(Foot.X+Shift,Foot.Y,3.+17.*Spike+9.*Strike-248.*Sink),
            S.Duel?10.:Face,H.Walking,Rate*(H.Walking?.27f:1.f));
        Visible[H.Role]=true;
    }
}
