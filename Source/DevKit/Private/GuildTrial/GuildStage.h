#pragma once
// Small transient builds, in cm. These sets use the axes of the Harbor camera.
// The ground under the pawn is real collision. Decorative details never block a route.
namespace GuildTrial
{
constexpr double InnX=-780., KeepX=780., DoorX=-564., ColStep=376., RoomX=-188., HallX=188., ThroneX=564.;
constexpr double MainY=-33., RowStep=301., SideY=MainY+RowStep;
const FVector2D Tap(-535,-238);
const FVector2D BrewAt(-380,-194);
const FVector2D GuestAt(0,98);

enum EColor { Ink,Rail,Pine,Wood,Cream,Gold,Jade,Mint,Red,Water,Sky,Night,Guide,Oak,FadedOak,Grain,Rust,
    Stamped,Patina,Steel,Tin,Zinc,Bolt,Cloth,Denim,Hide,Soot,Ochre,Bone,Wet,WetDark,Void,RimLight,TubeLight,
    Plum,Rock,Rock2,Granite,Wine,Fire,Violet,Aqua,Amber,Teal,Ice,Rose,Leaf,Black,Leather,Skin,Hair,Glow,Mist };
struct FModel
{
    ASkeletalMeshActor* Person=nullptr;
    bool Walking=false;
};
struct FStage
{
    UWorld* World=nullptr;
    AActor* Actor=nullptr;
    USceneComponent *Root=nullptr,*Inn=nullptr,*Keep=nullptr,*Bag=nullptr,*Slime=nullptr,*Pin=nullptr;
    USceneComponent *Rubble=nullptr,*Foundation=nullptr,*Grate=nullptr,*Flames=nullptr,*Fumes=nullptr,*Goyle=nullptr,*PortalGlow=nullptr;
    UStaticMeshComponent *Vapors[12]{}, *Dust[16]{};
    UStaticMesh *Cube=nullptr,*Drum=nullptr,*Ball=nullptr,*Cone=nullptr;
    USceneComponent *Flow[2]{}, *Meals[2]{}, *Purse=nullptr;
    TArray<UMaterialInstanceDynamic*> Paint;
    FModel Player,King,Figures[CastSize];
    TStrongObjectPtr<UAnimSequence> Idle,Walk;
    FVector Point(double X,double Y,double Z=0) const { return Root->GetComponentTransform().TransformPosition({X,Y,Z}); }
    FVector InnPoint(FVector2D P,double Z=0) const { return Point(InnX+P.X,P.Y,Z); }
    FVector RoomPoint(double X,double Y,double Z=0) const {return Point(KeepX+X,Y,Z);}
    FVector2D Plane(FVector Location) const
    {
        const auto Local=Root->GetComponentTransform().InverseTransformPosition(Location);
        return {Local.X-InnX,Local.Y};
    }
    USceneComponent* Group(FVector At,USceneComponent* Parent=nullptr,FName Name=NAME_None)
    {
        auto* N=NewObject<USceneComponent>(Actor,Name);
        N->SetupAttachment(Parent?Parent:Root);
        N->SetMobility(EComponentMobility::Movable); N->SetRelativeLocation(At); N->RegisterComponent();return N;
    }
    UStaticMeshComponent* Part(USceneComponent* Parent,EColor Color,FVector At,FVector Size,UStaticMesh* Shape=nullptr,
        FRotator Turn=FRotator::ZeroRotator,bool bSolid=false)
    {
        auto* M=NewObject<UStaticMeshComponent>(Actor);
        M->SetupAttachment(Parent); M->SetMobility(EComponentMobility::Movable);
        M->SetCanEverAffectNavigation(false);M->SetStaticMesh(Shape?Shape:Cube);
        M->SetMaterial(0,Paint[Color]); M->SetRelativeTransform(FTransform(Turn,At,Size/100.));
        M->SetCollisionEnabled(bSolid?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
        M->SetCollisionResponseToAllChannels(ECR_Block);M->SetCastShadow(Size.GetMin()>2.);
        M->RegisterComponent();return M;
    }
    void Block(USceneComponent* Parent,FVector At,FVector Size)
    {
        auto* Box=NewObject<UBoxComponent>(Actor);
        Box->SetupAttachment(Parent);Box->SetMobility(EComponentMobility::Movable);
        Box->SetRelativeLocation(At);Box->SetBoxExtent(Size*.5);Box->SetCanEverAffectNavigation(false);
        Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);Box->SetCollisionResponseToAllChannels(ECR_Ignore);
        Box->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);Box->RegisterComponent();
    }
    void Lamp(USceneComponent* Parent,FVector At,FLinearColor Tint,float Strength,float Radius)
    {
        auto* L=NewObject<UPointLightComponent>(Actor);
        L->SetupAttachment(Parent); L->SetMobility(EComponentMobility::Movable); L->SetRelativeLocation(At);
        L->SetLightColor(Tint);L->SetIntensityUnits(ELightUnits::Candelas);L->SetIntensity(Strength);
        L->SetSourceRadius(22);L->SetAttenuationRadius(Radius);L->SetCastShadows(false);L->RegisterComponent();
    }
    void Loaf(USceneComponent* G,FVector Pos)
    {
        Part(G,Ochre,Pos,{42,23,16},Ball);
        for (double d:{-9.,0.,9.})Part(G,Cream,Pos+FVector(d,0,6.65),{2.4,14,1.55},Ball,FRotator(0,-22,0));
    }
    // The Harbor stove supplies a serving board. This shop prepares black bread.
    void Fish(USceneComponent* G,UStaticMesh*,FVector Pos,double,FRotator) {Loaf(G,Pos);}
    #include "Harbor/YogHarborCabinProps.inl"

    void Mug(USceneComponent* G,FVector Pos)
    {
        Part(G,Oak,Pos+FVector(0,0,11),{18,18,23},Drum);
        Part(G,Cream,Pos+FVector(0,0,24),{18,18,4},Ball);
        for(double h:{4.,19.})Part(G,Gold,Pos+FVector(0,0,h),{19,19,2.4},Drum);
        Part(G,Gold,Pos+FVector(11,0,12),{5,5,12});
    }
    void Candle(USceneComponent* G,FVector Pos)
    {
        Part(G,Gold,Pos+FVector(0,0,3),{18,18,6},Drum);
        Part(G,Cream,Pos+FVector(0,0,16),{8,8,26},Drum);
        Part(G,Guide,Pos+FVector(0,0,33),{6,6,12},Ball);
        Lamp(G,Pos+FVector(0,0,42),{1.f,.47f,.13f},.85f,170.f);
    }
    void Keg(USceneComponent* G,FVector Pos)
    {
        Part(G,Oak,Pos+FVector(0,0,60),{92,92,120},Drum);
        Part(G,Wood,Pos+FVector(0,0,60),{102,102,81},Drum);
        for(double h:{9.,29.,89.,112.})Part(G,Rail,Pos+FVector(0,0,h),{105,105,7},Drum);
        Part(G,FadedOak,Pos+FVector(0,0,120),{82,82,5},Drum);
        Part(G,Gold,Pos+FVector(0,56,63),{8,8,24},Drum,FRotator(0,0,90));
        Part(G,Gold,Pos+FVector(0,66,56),{7,7,18},Drum);
    }
    void Tavern()
    {
        auto* R=Inn;
        auto* Floor=Part(R,Hide,{0,0,-24},{1370,842,48},nullptr,FRotator::ZeroRotator,true);
        Floor->SetCastShadow(false);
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
        for(double S:{-1.,1.})
        {
            Block(R,{S*682,0,125},{17,848,250}); Block(R,{0,S*407,125},{1370,18,250});
            Part(R,Pine,{S*672,0,19},{22,833,45});
            Part(R,Gold,{S*666,0,43},{9,833,3});
            Part(R,Pine,{0,416*S,11},{1365,11,23});
        }
        Part(R,Pine,{0,-400,137},{1350,28,279});
        for(int i=0;i<10;i++)Part(R,Grain,{0,-383,i*26.+14},{1330,12,24});
        for(double X:{-650.,-405.,-140.,140.,405.,650.})
        {
            Part(R,Hide,{X,-368,145},{23,33,292});
            Part(R,Gold,{X,-368,264},{27,38,9});
        }
        Part(R,Pine,{0,-376,283},{1360,52,22});
        Part(R,Guide,{0,-371,181},{228,8,143});
        for(double X:{-116.,-39.,39.,116.}) Part(R,Hide,{X,-363,181},{9,12,153});
        for(double Z:{110.,179.,250.}) Part(R,Hide,{0,-362,Z},{236,15,9});
        Part(R,Oak,{0,-350,103},{260,46,16});
        for (double S : {-1.,1.})
        {
            const double X=S*270;
            for(int j=0;j<3;j++)
            {
                Part(R,FadedOak,{X,-358,94.+j*65},{217,39,8});
                for(int k=-3;k<=3;k++)
                {
                    const FVector P(X+27*k,-354,100.+j*65);
                    auto C=(k+j)%3==0?Teal:(k+j)%2?Red:Gold;
                    double H=Rand.FRandRange(20,33);
                    Part(R,C,P+FVector(0,0,H*.5),{14,14,H},Drum);
                    Part(R,C,P+FVector(0,0,H),{7,7,24},Drum);
                    Part(R,Cloth,P+FVector(0,0,13),{15,15,9},Drum);
                }
            }
            auto* Banner=Group({S*406,-330,211},R);
            Part(Banner,Wine,{0,0,0},{62,5,116});
            Part(Banner,Gold,{0,5,8},{29,2,29},nullptr,FRotator(45,0,0));
            Part(Banner,Wine,{0,7,8},{19,2,19},nullptr,FRotator(45,0,0));
        }
        Block(R,{0,-376,116},{1320,81,240});
        Keg(R,{-598,-300,1});Keg(R,{-481,-300,1});Keg(R,{-552,-184,1});
        Block(R,{-546,-244,79},{216,209,158});
        auto* Cooker=Group({535,-231,0},R);
        Stove(Cooker,nullptr);
        Part(Cooker,Patina,{0,-33,148},{143,27,124});
        Part(Cooker,Steel,{0,-25,213},{157,66,16});
        Part(Cooker,Zinc,{0,-25,236},{38,35,38});
        Part(Cooker,Fire,{0,-17,157},{88,9,51});
        Lamp(Cooker,{0,5,161},{1.f,.27f,.055f},6,255);
        Block(R,{539,-241,87},{182,180,177});
        Part(R,Pine,{0,-37,47},{599,93,94});
        Block(R,{0,-37,54},{602,92,108});
        for(int i=-8;i<=8;i++)Part(R,i%2?Wood:Oak,{i*34.6,9,50},{33,7,81});
        for(int i=0;i<3;i++)Part(R,FadedOak,{0,-73.+36*i,99},{618,35,13});
        Part(R,Gold,{0,17,97},{626,6,5});
        Part(R,Wine,{0,211,1.3},{267,373,1.1});
        for(double S:{-1.,1.})
        {
            Part(R,Gold,{121*S,211,2},{3.5,368,1.1});
            Candle(R,{S*215,-55,106});
            Mug(R,{S*271,-29,106});
            const double X=S*446;
            auto* Table=Group({X,229,0},R);
            Block(Table,{0,0,46},{225,147,96});
            Part(Table,Pine,{0,0,51},{32,32,90},Drum);
            Part(Table,Hide,{0,0,85},{164,164,15},Drum);
            Part(Table,FadedOak,{0,0,96},{163,163,8},Drum);
            Part(Table,Cream,{15,27,101},{55,55,4},Drum);
            Loaf(Table,{14,28,109});Mug(Table,{-32,-21,100});Candle(Table,{28,-31,100});
            for(double J:{-1.,1.})
            {
                Part(Table,Pine,{J*108,0,27},{18,18,54},Drum);
                Part(Table,Oak,{J*108,0,56},{54,54,12},Drum);
            }
            Lamp(R,{425*S,45,328},{1.f,.656f,.365f},19,752);
        }
        Loaf(R,{107,-31,112});Mug(R,{-145,-32,106});Mug(R,{-182,-41,106});
        Part(R,Hide,{-44,-36,109},{65,48,6});Part(R,Bone,{-44,-36,112},{63,45,3});
        Part(R,Ochre,{-44,-36,114},{2,44,1});
        Lamp(R,{0,-110,360},{1.f,.716f,.423f},32,862);
        Lamp(R,{0,308,254},{1.f,.68f,.39f},11,525);
        Meals[0]=Group({12,2,106},R); Mug(Meals[0],{0,0,0});
        Meals[1]=Group({57,1,111},R);
        Part(Meals[1],Aqua,{0,0,17},{28,28,32},Ball);
        Part(Meals[1],Gold,{0,0,32},{12,12,19},Drum);
        Part(Meals[1],Oak,{0,0,45},{14,14,8},Drum);
        Purse=Group({0,0,0},R);
        for (int i=0;i<4;++i)
        {
            Part(Purse,Gold,{-29.+20*i,5.,i%2?6.:16.},{20,20,5},Drum,FRotator(60,20,0));
            Part(Purse,Guide,{-29.+20*i,5.,i%2?6.:16.},{13,13,5.5},Drum,FRotator(60,20,0));
        }
        // Structural beams and a pair of lights just below the public entrance.
        for(double I:{-1.,1.})
        {
            for (double X:{132.,460.,642.})
                Part(R,Hide,{X*I,413,-29},{47,36,64});
            Part(R,Oak,{357*I,423,-17},{435,14,28});
            Part(R,Gold,{357*I,432,-4},{441,8,4});
            Part(R,Gold,{134*I,403,19},{44,44,41});
            Part(R,Guide,{134*I,403,55},{30,30,39});
            Part(R,Pine,{134*I,403,82},{49,49,22},Cone);
            Lamp(R,{134*I,403,70},{1.f,.49f,.12f},3,204);
        }
        Pin=Group({0,0,4},R);
        for(int i=0;i<8;++i)
        {
            const double A=i*45.;
            Part(Pin,Guide,FRotator(0,A,0).Vector()*28,{5,18,2},nullptr,FRotator(0,A,0));
        }
    }
    // Four columns, three rows. The old memory is the second cell on row two.
    // The blocked rooms stay physically below the walkable floor.
    void Dungeon()
    {
        auto* R=Keep;
        FRandomStream Rand(267);
        auto Floor=[&](USceneComponent* G,double W,double D,bool Hall=false)
        {
            Part(G,Night,{0,0,-62},{W,D,100});
            Part(G,Granite,{0,0,-18},{W+7,D+7,16});
            const int nx=FMath::Max(1,FMath::RoundToInt(W/62.));
            const int ny=FMath::Max(1,FMath::RoundToInt(D/53.));
            for(int i=0;i<nx;++i)for(int j=0;j<ny;++j)
                Part(G,Rand.FRand()<.52?Rock:Rock2,{W*((i+.5)/nx-.5),D*((j+.5)/ny-.5),-6},{W/nx-2,D/ny-2,12});
            if (!Hall)for(double A:{-1.,1.})for(double B:{-1.,1.})
            {
                FVector Pos(A*(W/2-15),B*(D/2-15),4);
                Part(G,Granite,Pos,{36,36,12});
                Part(G,Rock2,Pos+FVector(0,0,15),{28,28,30});
                Part(G,Gold,Pos+FVector(0,0,32),{32,32,5});
            }
        };
        for(int c=0;c<4;++c)
        {
            const double X=DoorX+ColStep*c;
            for(int j=-1;j<=1;++j)
            {
                const double Y=MainY+RowStep*j;
                const bool Main=c==1 && j==0, Broken=j<0 || (j==1 && c==3);
                auto* G=Group({X,Y,0},R);
                if (!Broken)
                {
                    if (Main)
                    {
                        Rubble=G;G=Group({X,Y,0},R);Foundation=G;
                    }
                    Floor(G,306,232);
                    if(!Main)continue;
                    G=Rubble;
                }
                G->SetRelativeLocation({X,Y,Main?-39.:-85.});
                Part(G,Night,{0,0,-65},{292,210,116});
                for(int x=-2;x<=2;++x) for(int y=-1;y<=1;++y)
                {
                    auto At=FVector(x*57.+Rand.FRandRange(-4,4),y*65.,Rand.FRandRange(-20,17));
                    Part(G,Main?Rock2:Granite,At,{58,64,Rand.FRandRange(24,57)},nullptr,
                        FRotator(Rand.FRandRange(-19,20),Rand.FRandRange(-15,16),Rand.FRandRange(-20,17)));
                }
                for(int k=0;k<7;++k)
                {
                    const double Height=Rand.FRandRange(57.,147.);
                    Part(G,Main?Rock:k%2?Violet:Denim,{Rand.FRandRange(-100,95),Rand.FRandRange(-77,22),Height*.35},
                         {31,38,Height},Broken?Cone:Cube,FRotator(Rand.FRandRange(-22,22),40,0));
                }
                if (Broken)Lamp(G,{0,-10,88},{.29f,.16f,.8f},4,315);
            }
        }
        for(int j=0;j<2;++j)
        {
            auto* Trail=Group({0,0,0},R); Flow[j]=Trail;
            const double Y=j?SideY:MainY;
            for(int c=0;c<(j?2:3);++c)
            {
                const double X=DoorX+ColStep*(c+.5);
                Floor(Group({X,Y,0},R),74,116,true);
                for(double A:{-1.,1.}) Part(Trail,Guide,{X,Y+10*A,5},{37,7,6},nullptr,FRotator(0,-A*33,0));
                for(int k=1;k<6;++k)for(double T:{-1.,1.})
                    Part(Trail,Guide,{X+24*k*T,Y,4},{11,5,4},Drum);
            }
        }
        for(double X:{DoorX,HallX})
        {
            Floor(Group({X,(MainY+SideY)*.5,0},R),114,RowStep-230,true);
            for(int k=2;k<11;++k)Part(Flow[1],Guide,{X,MainY+RowStep*k/12,4},{6,12,5},Drum);
        }
        for(double A:{-1.,1.})
        {
            Part(R,Granite,{DoorX+A*74,MainY-68,78},{35,47,160});
            Part(R,Rock,{DoorX+A*74,MainY-68,144},{45,51,20});
            Part(R,Gold,{ThroneX+A*76,MainY-87,139},{16,34,212});
            Part(R,Gold,{ThroneX+A*76,MainY-87,263},{34,34,51},Cone);
            Part(R,Stamped,{ThroneX+A*119,MainY-96,57},{28,28,133},Drum);
            Part(R,Fire,{ThroneX+A*119,MainY-96,140},{28,28,60},Ball);
            Lamp(R,{ThroneX+A*119,MainY-81,152},{1.f,.23f,.16f},6,270);
            for(double Y:{MainY,SideY})
            {
                FVector B(RoomX+129*A,Y-96,0);
                Part(R,Stamped,B+FVector(0,0,55),{21,21,95},Drum);
                Part(R,Gold,B+FVector(0,0,97),{32,32,10},Drum);
                Part(R,Y==MainY?Fire:Aqua,B+FVector(0,0,125),{19,19,44},Ball);
            }
        }
        for (int i=0;i<=10;++i)
        {
            const double A=i*PI/10;
            Part(R,Rock2,{DoorX+73*FMath::Cos(A),MainY-68,144+74*FMath::Sin(A)},{28,44,28},nullptr,FRotator(i*18.,0,0));
        }
        PortalGlow=Group({DoorX,MainY-68,0},R);
        Part(PortalGlow,Aqua,{0,0,78},{108,11,159});
        Part(PortalGlow,Aqua,{0,0,150},{108,10,102},Ball);
        Lamp(PortalGlow,{0,17,105},{.1f,.64f,1.f},6,274);
        // The trap, the old floor and the illusion are independent. Relocating
        // the grate does not change the remembered cell.
        Grate=Group({RoomX,MainY,0},R);
        Part(Grate,Wine,{0,0,2},{252,162,4});
        Part(Grate,Soot,{0,0,6},{226,140,6});
        Flames=Group({0,0,9},Grate);
        for(int i=-2;i<=2;++i)
        {
            for(int j=-1;j<=1;++j)
            {
                const double H=Rand.FRandRange(65.,145.);
                const FVector P(i*41.,j*39.,0);
                Part(Grate,Fire,P+FVector(0,0,9),{34,33,4},Drum);
                Part(Flames,Fire,P+FVector(0,0,.44*H),{27,25,H},Cone,FRotator(i*4.,29,0));
                Part(Flames,Guide,P+FVector(0,9,.24*H),{15,16,H*.59},Cone,FRotator(-9,31,0));
            }
            Part(Grate,Stamped,{i*41.+20,0,11},{5,136,6});
        }
        Lamp(Grate,{0,6,95},{1.f,.145f,.02f},20,336);
        Fumes=Group({RoomX,MainY,0},R);
        Part(Fumes,Soot,{0,0,4},{228,162,7});
        for(double I:{-1.,1.})for(double J:{-1.,1.})
        {
            Part(Fumes,Steel,{89*I,J*48,26},{40,40,46},Drum);
            Part(Fumes,Mist,{89*I,J*48,50},{34,34,3},Drum);
        }
        for (int k=0;k<12;++k)
        {
            Vapors[k]=Part(Fumes,k%3?Jade:Mist,{0,0,0},{35,35,35},Ball);
        }
        Lamp(Fumes,{0,21,106},{.125f,1.f,.37f},18,295);
        Part(R,Wine,{ThroneX,MainY,2},{198,213,4});
        for(int i=0;i<3;++i)Part(R,Plum,{ThroneX+21,MainY-25.,9.+i*15},{204.-i*23,161.-i*29,15});
        Part(R,Wine,{ThroneX+18,MainY-85,140},{142,32,220});
        Part(R,Gold,{ThroneX+18,MainY-81,255},{149,31,10});
        Lamp(R,{ThroneX,MainY+46,243},{1.f,.27f,.19f},16,412);
        Lamp(R,{-290,92,402},{.42f,.51f,1.f},33,1055);
        Lamp(R,{241,0,395},{.64f,.44f,1.f},27,895);
        Goyle=Group({ThroneX+99,MainY+76,0},R);
        Part(Goyle,Granite,{0,0,19},{68,61,39});
        Part(Goyle,Zinc,{0,0,65},{54,44,73},Ball);
        Part(Goyle,Steel,{-5,2,99},{53,47,47},Ball);
        for(double A:{-1.,1.})
        {
            Part(Goyle,Tin,{A*17,1,123},{13,17,35},Cone,FRotator(-A*28,0,0));
            Part(Goyle,Guide,{A*9-5,22,102},{9,9,7},Ball);
            Part(Goyle,Steel,{A*34,-8,81},{34,17,99},Cone,FRotator(-A*37,0,0));
        }
        Slime=Group({RoomX+49,SideY,0},R);
        Part(Slime,Mint,{0,0,49},{119,105,94},Ball);
        for(double A:{-1.,1.})
        {
            Part(Slime,Black,{A*17,46,54},{10,13,18},Ball);
            Part(Slime,TubeLight,{A*17,53,58},{4,4,5},Ball);
        }
        Part(Slime,Leaf,{12,0,100},{39,19,11},Ball,FRotator(37,0,0));
        Part(Slime,Jade,{0,0,89},{5,5,24},Drum);
        Part(Slime,Night,{0,49,41},{14,9,5},Ball);
        Bag=Group({0,0,0},R);
        Part(Bag,Amber,{0,0,24},{59,54,52},Ball);
        Part(Bag,Oak,{0,0,51},{28,28,8},Drum);
        Part(Bag,Gold,{0,0,63},{27,27,18},Drum);
        Part(Bag,Guide,{0,25,23},{19,7,20},Ball);
        for (auto& Particle:Dust)Particle=Part(R,TubeLight,{0,0,0},{17,17,17},Ball);
    }

    FModel Figure(USkeletalMesh* Model,EColor ClothColor,int32 Style)
    {
        FActorSpawnParameters P; P.ObjectFlags|=RF_Transient;
        P.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        auto* A=World->SpawnActor<ASkeletalMeshActor>(Root->GetComponentLocation(),FRotator::ZeroRotator,P);
        A->SetActorEnableCollision(false);
        auto* M=A->GetSkeletalMeshComponent();
        M->SetMobility(EComponentMobility::Movable); M->SetSkeletalMesh(Model);
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);M->SetCanEverAffectNavigation(false);
        M->PlayAnimation(Idle.Get(),true);
        auto* CastMat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Building/HarborKit/M_HarborCast.M_HarborCast"));
        if (CastMat)
        {
            if (auto* Body=M->CreateDynamicMaterialInstance(0,CastMat))
            {
                Body->SetVectorParameterValue(TEXT("Color"),Style==-1?FLinearColor(.115f,.038f,.095f):
                    Style==-2?FLinearColor(.066f,.021f,.052f):FLinearColor(.062f,.084f,.13f));
                for (int i=1;i<M->GetNumMaterials();i++) M->SetMaterial(i,Body);
            }
        }
        // Work from the actual skeleton's reference pose, as the Harbor wardrobe does.
        const auto& Skeleton=Model->GetRefSkeleton();
        auto Bind=Skeleton.GetRefBonePose();
        for(int i=1;i<Bind.Num();i++)
        {
            const int Parent=Skeleton.GetParentIndex(i);
            if (Parent!=INDEX_NONE) Bind[i]*=Bind[Parent];
        }
        auto Wear=[&](const TCHAR* Bone,UStaticMesh* Mesh,EColor C,FVector Offset,FVector Size,FRotator R=FRotator::ZeroRotator)
        {
            int32 i=Skeleton.FindBoneIndex(FName(Bone)); if (i<0) return;
            auto* Item=NewObject<UStaticMeshComponent>(A);
            Item->SetupAttachment(M,FName(Bone));Item->SetMobility(EComponentMobility::Movable);
            Item->SetCanEverAffectNavigation(false);Item->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Item->SetStaticMesh(Mesh);Item->SetMaterial(0,Paint[C]);
            Item->SetRelativeTransform(FTransform(R,Bind[i].GetLocation()+Offset,Size/100.).GetRelativeTransform(Bind[i]));
            Item->RegisterComponent();
        };
        const TCHAR *Head=TEXT("head"),*Chest=TEXT("spine_03"),*Waist=TEXT("spine_01");
        const bool bOwner=Style==-1,bLord=Style==-2;
        Wear(Chest,Ball,ClothColor,{0,-1,0},{58,46,49});
        Wear(Waist,Drum,ClothColor,{0,0,0},{46,39,37});
        Wear(Waist,Drum,Leather,{0,0,-6},{47,40,8});
        Wear(Waist,Cube,Gold,{0,19,-5},{11,4,9});
        Wear(Chest,Ball,bOwner?Cloth:Gold,{0,10,12},{37,29,14});
        Wear(Head,Ball,bLord?Black:Skin,{0,3,10},{27,30,30});
        Wear(Head,Ball,bOwner?Hair:bLord?Black:Steel,{0,-4,14},{34,34,33});
        Wear(Head,Ball,bLord?Black:Skin,{0,8,10},{26,23,25});
        for (double I:{-1.,1.})
        {
            Wear(Head,Ball,bLord?Fire:Black,{I*5.8,18.6,10},{3.5,3.8,5.9});
            Wear(Chest,Ball,bOwner?Cream:bLord?Gold:Tin,{I*24,0,8},{22,27,20});
            if (bOwner||bLord)Wear(Head,Cone,bLord?Gold:Rose,{I*15,-1,31},{13,14,25},FRotator(-I*23,0,0));
            if (bOwner)Wear(Head,Ball,Hair,{I*14,-5,2},{13,23,45});
        }
        if (bOwner)
        {
            Wear(Waist,Cone,Plum,{0,-2,-12},{69,62,95});
            Wear(Waist,Cube,Cloth,{0,25,-12},{29,6,39},FRotator(0,0,8));
            Wear(Chest,Ball,Red,{0,23,14},{14,9,8});
        }
        else
        {
            Wear(Head,Drum,Gold,{0,0,22},{36,37,6});
            if (bLord)
            {
                for (double X:{-12.,0.,12.}) Wear(Head,Cone,Gold,{X,9,29},{10,13,X==0?28.:19.});
                Wear(Head,Ball,Fire,{0,17,24},{7,6,10});
            }
            else if (Style==Mage)
            {
                Wear(Head,Drum,Violet,{0,-3,26},{72,72,5});
                Wear(Head,Cone,Plum,{0,-8,52},{54,51,64},FRotator(9,0,0));
                Wear(Head,Ball,Guide,{0,-12,86},{13,13,13});
            }
            else if (Style==Knight && ClothColor==Steel)
            {
                Wear(Head,Ball,Steel,{0,1,18},{39,41,32});
                Wear(Head,Cube,Ink,{0,19,12},{31,6,12});
                for(double X:{-13.,-6.5,0.,6.5,13.})Wear(Head,Cube,Tin,{X,22,12},{3,3,14});
                Wear(Head,Ball,Wine,{0,-8,39},{16,39,24},FRotator(0,0,18));
                Wear(Head,Ball,Red,{0,-25,34},{13,25,17},FRotator(0,0,-20));
                Wear(Chest,Cube,Tin,{0,18,0},{37,9,32});
                for(double X:{-1.,1.})Wear(Chest,Ball,Steel,{29*X,0,7},{29,41,28});
            }
            else if (Style==Raider && ClothColor==Leather)
            {
                Wear(Head,Ball,Leather,{0,-4,21},{39,38,25});
                Wear(Chest,Cube,Hide,{0,21,0},{14,7,49},FRotator(-35,0,0));
            }
            else if (Style==Local)Wear(Head,Drum,Ochre,{0,-1,24},{56,53,9});
            else Wear(Head,Ball,ClothColor,{0,-6,34},{15,30,26});
            Wear(Chest,Cube,ClothColor,{0,-24,-25},{47,6,84},FRotator(0,0,-11));
            if (Style==Mage)
            {
                Wear(TEXT("hand_r"),Drum,FadedOak,{0,19,0},{7,7,140});
                Wear(TEXT("hand_r"),Ball,Mist,{0,19,73},{24,24,29});
            }
            else if (Style!=Local)
            {
                Wear(TEXT("hand_l"),Drum,Gold,{-4,1,5},{49,49,7},FRotator(90,0,0));
                Wear(TEXT("hand_l"),Drum,ClothColor,{-8,1,5},{41,41,6},FRotator(90,0,0));
                Wear(TEXT("hand_r"),Cube,Zinc,{0,29,8},{6,68,8},FRotator(0,0,-15));
                Wear(TEXT("hand_r"),Cube,Gold,{0,6,0},{6,6,24});
            }
        }
        A->SetActorScale3D(FVector(bLord?1.28:1.04));
        return {A,false};
    }
    bool Init(UWorld* InWorld, bool bBuildOriginalSet=true)
    {
        World=InWorld;
        Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
        Drum=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
        Ball=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
        Cone=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cone.Cone"));
        auto* Model=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/FluidNinjaLive/Tutorial/UE_Mannequin_UsageExamples/Character/Mesh/SK_Mannequin.SK_Mannequin"));
        Idle.Reset(LoadObject<UAnimSequence>(nullptr,TEXT("/Game/FluidNinjaLive/Tutorial/UE_Mannequin_UsageExamples/Animations/ThirdPersonIdle.ThirdPersonIdle")));
        Walk.Reset(LoadObject<UAnimSequence>(nullptr,TEXT("/Game/FluidNinjaLive/Tutorial/UE_Mannequin_UsageExamples/Animations/ThirdPersonWalk.ThirdPersonWalk")));
        auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Building/HarborKit/M_HoldMetal.M_HoldMetal"));
        auto* Lit=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/EmissiveMeshMaterial.EmissiveMeshMaterial"));
        if (!Model||!Idle.IsValid()||!Walk.IsValid()||!Cube||!Drum||!Ball||!Cone||!Mat||!Lit) return false;
        FActorSpawnParameters P;P.ObjectFlags|=RF_Transient;
        Actor=World->SpawnActor<AActor>(P);
        Root=NewObject<USceneComponent>(Actor);Actor->SetRootComponent(Root);
        Root->SetMobility(EComponentMobility::Movable);Root->RegisterComponent();
        Actor->SetActorLocationAndRotation({32000,32000,2800},FRotator(0,45,0));
        static const uint32 Colors[]={
            0x302634,0x554351,0x4c2922,0x9b572b,0xf6d8a0,0xe8a846,0x288568,0x34edac,0xd64d43,0x416f98,0x8acaff,0x201d35,
            0xffc868,0x804125,0xc9823b,0x724124,0x863a1c,0x534650,0x575e63,0x767a82,0xadacaa,0xdbd9ce,0xb0a592,0xf7edd9,
            0x35415b,0x452322,0x251f29,0x93481f,0xdab48d,0x75596f,0x554352,0x000000,0xffac4b,0xffffef,
            0x63295e,0x665d84,0x534870,0x978aab,0x832138,0xff541a,0x964cc6,0x5ae6ff,0xf99f35,0x40beac,0x658bff,0xf55469,0x85c44f,0x181425,0x743b29,0xedab78,0x852660,0xf7dd91,0x7af8a1
        };
        static_assert(UE_ARRAY_COUNT(Colors)==Mist+1);
        for (int i=0;i<=Mist;i++)
        {
            const uint32 V=Colors[i];
            const bool bLight=i==Guide||i==TubeLight||i==Fire||i==Aqua||i==RimLight||i==Mist;
            auto* M=UMaterialInstanceDynamic::Create(i==Void||bLight?Lit:Mat,Actor);
            if (i==Void) M->SetVectorParameterValue(TEXT("Color"),FLinearColor(.0039f,.0043f,.0099f));
            else
            {
                const FLinearColor Tint=FLinearColor::FromSRGBColor(FColor(V>>16,(V>>8)&255,V&255));
                M->SetVectorParameterValue(TEXT("Color"),bLight?Tint*2.f:Tint);
                if (!bLight)
                {
                    M->SetScalarParameterValue(TEXT("Metal"),(i==Tin||i==Gold||i==Zinc)?.42f:.025f);
                    M->SetScalarParameterValue(TEXT("Wet"),0.f);
                }
            }
            Paint.Add(M);
        }
        Part(Root,Void,{0,0,-283},{12500,12500,15})->SetCastShadow(false);
        Inn=Group({InnX,0,0}); Keep=Group({KeepX,0,0});
        if (bBuildOriginalSet){Tavern();Dungeon();}
        Player=Figure(Model,Plum,-1); King=Figure(Model,Wine,-2);
        const EColor Hues[CastSize]={bBuildOriginalSet?Amber:Steel,bBuildOriginalSet?Teal:Leather,Violet,FadedOak};
        for(int i=0;i<CastSize;i++)Figures[i]=Figure(Model,Hues[i],i);
        UE_LOG(LogGuildTrial,Display,TEXT("Stage ready | TideLane props + HarborKit + ThirdPersonWalk | %d components"),Actor->GetComponents().Num());
        return true;
    }
    void Pose(FModel& M,FVector At,double Facing,bool bWalk,float Speed=1.f)
    {
        auto* Person=M.Person;
        if (Person->IsHidden()) Person->SetActorHiddenInGame(false);
        Person->SetActorLocationAndRotation(At,FRotator(0,Facing-45.,0));
        auto* Body=Person->GetSkeletalMeshComponent();
        if (bWalk!=M.Walking)
        {
            M.Walking=bWalk; Body->PlayAnimation(bWalk?Walk.Get():Idle.Get(),true);
        }
        Body->GlobalAnimRateScale=Speed;
    }
    static FVector2D GuestPlace(int Role)
    {
        return Role==Local?GuestAt:Role==Knight?FVector2D(-186,101):FVector2D(186,101);
    }
    // Constant speed through each corner, including the longer route to the guard.
    struct FWalkSample { FVector2D P; double Facing=0; bool Moving=false; };
    static FWalkSample Sample(const FInvader& H)
    {
        const auto Leg=H.Leg==ELeg::Down?H.DiedAt:H.Leg;
        const double T=H.Progress();
        const FVector2D Start(DoorX,MainY), Mid(RoomX-29,MainY), Side(RoomX-57,SideY), Hall(HallX,MainY);
        const FVector2D Seat(ThroneX-99,MainY+(H.Role==Knight?-13:76));
        auto Line=[](FVector2D A,FVector2D B,double U)
        {
            return FWalkSample{FMath::Lerp(A,B,U),FVector(B-A,0).Rotation().Yaw,true};
        };
        switch(Leg)
        {
        case ELeg::Entry:
        {
            const double A=FMath::Min(H.Age/4.,1.);
            return {{DoorX,MainY-57+57*A},A<1?90.:32.,A<1};
        }
        case ELeg::ToRoom:
            if (!H.Detour)return Line(Start,Mid,T);
            if(T<.48)return Line(Start,{DoorX,SideY},T/.48);
            return Line({DoorX,SideY},Side,(T-.48)/.52);
        case ELeg::Room:return {H.Detour?Side:Mid,8.,false};
        case ELeg::Across:
            if (!H.Detour)return Line(Mid,Hall,T);
            if(T<.58)return Line(Side,{HallX,SideY},T/.58);
            return Line({HallX,SideY},Hall,(T-.58)/.42);
        case ELeg::Hall:return {Hall,22.,false};
        case ELeg::Advance:return Line(Hall,Seat,T);
        case ELeg::Siege:return {Seat,H.Role==Knight?0.:-38.,false};
        case ELeg::Flee:
            if(T<.83)return Line(Mid,Start,T/.83);
            return Line(Start,{DoorX,MainY-60},(T-.83)/.17);
        default:return {Start,0.,false};
        }
    }
    static double Pulse(double Time,double Length=.68)
    {
        return FMath::Sin(PI*FMath::Clamp(Time/Length,0.,1.));
    }
    void Sync(const FSession& S, ACharacter* Pawn,float Rate)
    {
        const bool AtBar=S.Inn();
        if (Inn->IsVisible()!=AtBar) Inn->SetVisibility(AtBar,true);
        if (Keep->IsVisible()==AtBar) Keep->SetVisibility(!AtBar,true);
        bool Visible[CastSize]={};
        const double Time=S.Played;
        if (AtBar)
        {
            const bool bWalking=Pawn->GetVelocity().SizeSquared2D()>24.;
            Pose(Player,InnPoint(S.Position,2), bWalking?Pawn->GetVelocity().Rotation().Yaw-45.:
                S.Job==EJob::Brew?179.:85.,bWalking,Rate);
            const bool Serve=S.Job==EJob::Serve && S.Route.IsEmpty();
            const bool GivingPotion=Serve && S.Talking==Knight;
            Meals[0]->SetVisibility(Serve && !GivingPotion,true);
            Meals[1]->SetVisibility(GivingPotion,true);
            if (Serve) Meals[GivingPotion?1:0]->SetRelativeLocation({GuestPlace(S.Talking).X,1,107});
            const double T=S.LocalTime-S.Paid;
            Purse->SetVisibility(T<1.7,true);
            if (T<1.7)
                Purse->SetRelativeLocation({GuestPlace(S.LastCustomer).X+32*T,-14-67*T,118+90*Pulse(T,1.7)});
            Pin->SetVisibility(!S.Route.IsEmpty(),true);
            if (!S.Route.IsEmpty())Pin->SetRelativeLocation(FVector(S.Route.Last(),6));
            for (int i:{int(Local),int(Knight),int(Mage)})
            {
                const auto& G= S.Guests[i];
                if (!G.Present(S.LocalTime))continue;
                const auto To=GuestPlace(i);
                const bool Out=G.Leave>=0 && S.LocalTime>G.Leave;
                const double A=FMath::Clamp(double(Out?S.LocalTime-G.Leave:S.LocalTime-G.Arrive)/FGuest::WalkTime,0.,1.);
                const FVector2D Door(i==Knight?-52:i==Mage?52:0,408);
                const double Heading=FVector(To-Door,0).Rotation().Yaw;
                Pose(Figures[i],InnPoint(FMath::Lerp(Door,To,Out?1.-A:A),3),Heading+(Out?180.:0.),A<1,Rate*.56f);
                Visible[i]=true;
            }
        }
        else
        {
            Player.Person->SetActorHiddenInGame(true);
            Pose(King,RoomPoint(ThroneX+15-41*Pulse(Time-S.LordSwing),MainY-25,51),
                S.Siege()?161.:111.,false,Rate);
            const bool Repaired=S.Stage!=EStage::Ruin;
            const bool Armed=Repaired && S.Stage!=EStage::Empty;
            const bool HasGuard=Armed && S.Stage!=EStage::Lit && S.GuardHP>0;
            const double BuiltAge=Time-S.Built;
            Rubble->SetVisibility(!Repaired,true);
            Foundation->SetVisibility(Repaired,true);
            Foundation->SetRelativeLocation({RoomX,MainY,S.Stage==EStage::Empty?-87.*FMath::Max(0.,1.-BuiltAge/.95):0.});
            PortalGlow->SetRelativeScale3D({1,1,1.+.04*FMath::Sin(Time*2.9)});
            Grate->SetVisibility(Armed,true);
            Grate->SetRelativeLocation({S.Gas?HallX:RoomX,MainY,0});
            const double Blast=Pulse(Time-S.Burst[S.Gas?1:0],2.7);
            Flames->SetRelativeScale3D({1,1,.78+.13*FMath::Sin(7.*Time)+.09*FMath::Sin(11.*Time)+1.01*Blast});
            Fumes->SetVisibility(S.Gas,true);
            if (S.Gas)for(int k=0;k<12;++k)
            {
                const double A=FMath::Fmod(Time*.46+k*.37,1.);
                Vapors[k]->SetRelativeLocation({(k&1?89.:-89.)*(1.-A*.5), (k&2?1.:-1.)*(48.+10*FMath::Sin(k+Time)),
                              41+A*(83.+86.*Pulse(Time-S.Burst[0],3.))});
                Vapors[k]->SetRelativeScale3D(FVector(.35*FMath::Sin(PI*A)));
            }
            const bool FirstPath=S.Stage==EStage::Ready || S.Stage==EStage::Plan || (S.Fighting() && S.Heroes[0].Leg<=ELeg::Advance);
            const bool Trail=S.Fighting() && !S.ReturnRaid && S.Lured && S.Heroes[1].Leg<=ELeg::Room;
            Flow[0]->SetVisibility(FirstPath,true);
            Flow[1]->SetVisibility(Trail || S.CanBait(),true);
            for(auto* Track:Flow)Track->SetRelativeLocation({FMath::Fmod(23*Time,21.)-10.,0,0});
            Goyle->SetVisibility(S.Shield>0,true);
            Goyle->SetRelativeScale3D({1,1,(S.Shield==2?1.:.81)+.32*Pulse(Time-S.ShieldHit)});
            Slime->SetVisibility(HasGuard,true);
            const double Jump=Pulse(Time-S.GuardSwing,.9);
            Slime->SetRelativeLocation({RoomX+49-55*Jump,SideY,4+49*Jump});
            Slime->SetRelativeRotation(FRotator(0,16,0));
            Slime->SetRelativeScale3D({1.,1.,1.+.065*FMath::Sin(4.*Time)-.23*Pulse(Time-S.GuardHit)});
            Bag->SetVisibility(Trail,true);
            if (Trail)
            {
                double A=FMath::Min((Time-S.ThrownAt)/1.4,1.);
                Bag->SetRelativeLocation({FMath::Lerp(ThroneX,RoomX-24,A),FMath::Lerp(MainY,SideY+49,A),3.+207.*FMath::Sin(A*PI)});
            }
            for(int k=0;k<UE_ARRAY_COUNT(Dust);++k)
            {
                const bool Powder=S.Blind>0;
                const bool Smoke=S.Tricked && Time-S.SyrupAt<4.2;
                auto* D=Dust[k];
                D->SetVisibility(Powder || Smoke);
                if (!D->IsVisible())continue;
                const double A=FMath::Fmod(Time*.67+k*.37,1.);
                D->SetMaterial(0,Paint[Powder?TubeLight:Soot]);
                D->SetRelativeLocation({(Powder?ThroneX-115.:S.Gas?HallX:RoomX)+65*FMath::Cos(k*.87+A*3.),
                    MainY+26+61*FMath::Sin(k*.84+A),70.+(Powder?146.:213.)*A});
                D->SetRelativeScale3D(FVector((Powder?.11:.20)*FMath::Sin(A*PI)));
            }
            for (const auto& H:S.Heroes)
            {
                if (!H.Visible())continue;
                auto W=Sample(H);
                W.P.X+=27*Pulse(Time-H.HitAt)-16*Pulse(Time-H.Impact,.49);
                const double Sink=H.Leg==ELeg::Down?212.*FMath::Square(H.Progress()):0.;
                Pose(Figures[H.Role],RoomPoint(W.P.X,W.P.Y,3-Sink),W.Facing,W.Moving,Rate*.34f);
                Visible[H.Role]=true;
            }
        }
        if (King.Person->IsHidden()!=AtBar) King.Person->SetActorHiddenInGame(AtBar);
        for (int i=0;i<CastSize;++i) if (!Visible[i]&&!Figures[i].Person->IsHidden()) Figures[i].Person->SetActorHiddenInGame(true);
    }
};
}

