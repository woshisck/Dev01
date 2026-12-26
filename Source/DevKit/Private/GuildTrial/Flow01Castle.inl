    // Authored in cm with the same pivot as the simulation. Everything is
    // attached to the original state groups, so repairing a room still switches
    // its rubble, neighbours and traversable floor together.
    void Gallery(USceneComponent* Parent,const TCHAR* Name,FVector At={},double Yaw=0,double Scale=1.)
    {
        const FString Key(Name);
        UStaticMesh** Found=Props.Find(Key);
        if(!Found)
        {
            const FString Path=FString::Printf(TEXT("/Game/Building/HarborKit/MoonGallery/SM_MG_%s.SM_MG_%s"),Name,Name);
            Found=&Props.Add(Key,LoadObject<UStaticMesh>(nullptr,*Path));
            if(!*Found)UE_LOG(LogGuildTrial,Error,TEXT("Missing MoonGallery mesh %s"),*Path);
        }
        if(!*Found)return;
        auto* Object=NewObject<UStaticMeshComponent>(Actor);
        Object->SetupAttachment(Parent);
        Object->SetMobility(EComponentMobility::Movable);
        Object->SetCanEverAffectNavigation(false);
        Object->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Object->SetStaticMesh(*Found);
        Object->SetRelativeTransform(FTransform(FRotator(0,Yaw,0),At,FVector(Scale)));
        Object->RegisterComponent();
    }
    void BuildChamber(int I,FRandomStream& Rng)
    {
        auto& T=Tile[I];
        auto* G=Group(XYZ(Cell(I)),Keep);
        T.Debris=Group({},G);T.Clear=Group({},G);
        Gallery(T.Clear,TEXT("Floor"));
        const TCHAR* Ruins[]={TEXT("RuinA"),TEXT("RuinB"),TEXT("RuinC")};
        const int Variant[Count]={0,1,2,0, 2,0,1,2, 1,2,0,1};
        const int Facing[Count]={0,0,1,2, 3,1,2,3, 3,0,0,1};
        Gallery(T.Debris,Ruins[Variant[I]],{},90.*Facing[I]);
        if(I==1 || I==3 || I==8 || I==10)
        {
            const FVector Geode(I==8 || I==3?119.:-118.,I==10?-66.:106.,6);
            Gallery(T.Debris,TEXT("Geode"),Geode,73.*I,I==8?1.34:1.15);
            Lamp(T.Debris,Geode+FVector(0,0,57),{.53f,.065f,1.f},5.3f,148.f);
        }
        if(I%2)Gallery(T.Debris,TEXT("Ivy"),{119,-140,11},-17.*I,1.38);
        Lamp(T.Debris,{0,0,167},{.21f,.31f,.77f},5.f,335.f);
        Lamp(T.Clear,{0,-45,196},I==Gate?FLinearColor(1.f,.43f,.13f):I==Dais?FLinearColor(.95f,.42f,.19f):
            FLinearColor(.38f,.48f,1.f),I==Gate?11.f:8.f,340.f);
        if(I==Dais || I==Gate)return;
        T.Embers=Group({},T.Clear);T.Plumes=Group({},T.Embers);
        for(double X:{-105.,0.,105.})for(double Y:{-105.,0.,105.})
        {
            Gallery(T.Embers,TEXT("FireGrate"),{X,Y,1});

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
        // The four northern bays form one rotating cutaway, toggled in Update.
        if(EW && L<0)return;
        auto* Line=Group(XYZ(P),Keep);
        if(!EW)Line->SetRelativeRotation(FRotator(0,P.X<0?90:-90,0));
        if(Outer)
        {
            Gallery(Line,TEXT("Rampart"));
            Gallery(Line,TEXT("Ivy"),{P.X>0?92.:-55.,3,69},0.,1.44);
            return;
        }
        Gallery(Line,TEXT("Partition"));
        auto* Blocker=Group({},Line);
        Gallery(Blocker,TEXT("Breach"));
        if((L+R)%3!=0)Gallery(Blocker,TEXT("Ivy"),{24,-3,55},-4);
        Doors.Add({L,R,Blocker});
    }

    void GalleryBackdrop()
    {
        Arch=Group({0,-600,0},Keep);
        NorthCut=Group({0,-600,0},Keep);
        for(int I=0;I<=Cols;++I)
        {
            const double X=-800.+Side*I;
            Gallery(Arch,TEXT("Pillar"),{X,0,0});
            Gallery(NorthCut,TEXT("Pier"),{X,0,0});
            if(I==Cols)continue;
            const double Mid=X+Side*.5;
            Gallery(Arch,I==0?TEXT("Gate"):I==2?TEXT("Portrait"):I==1?TEXT("Window"):TEXT("Apse"),{Mid,0,0});
            if(I!=0)Gallery(NorthCut,TEXT("Rampart"),{Mid,0,0},180);
            if(I==0)Lamp(Arch,{Mid,61,114},{1.f,.39f,.085f},21,350);
            else if(I==2)Lamp(Arch,{Mid-40,66,101},{1.f,.42f,.12f},5,196);
            else Lamp(Arch,{Mid,74,144},{.16f,.37f,1.f},I==1?13.f:8.f,360);
            for(double S:{-1.,1.})
            {
                if((I==3 && S>0) || (I==1 && S<0))continue;
                Lamp(Arch,{Mid+149*S,44,130},{1.f,.34f,.069f},3.7f,168.f);
            }
        }
    }
    void CastleSet()
    {
        FRandomStream Rng(2221);
        Piece(Keep,Night,{0,0,-92},{1624,1224,91});
        for(int I=0;I<Count;++I)BuildChamber(I,Rng);
        GalleryBackdrop();
        for(int J=0;J<=Rows;++J)for(int K=0;K<=Cols;++K)
        {
            const double X=-800.+Side*K,Y=-600.+Side*J;
            if(K<Cols)Wall({X+200,Y},true,J==0?-1:(J-1)*Cols+K,J==Rows?-1:J*Cols+K);
            if(J<Rows)Wall({X,Y+200},false,K==0?-1:J*Cols+K-1,K==Cols?-1:J*Cols+K);
            if(J==0)continue;
            Gallery(Keep,TEXT("Pier"),{X,Y,0});
            if((K==0 || K==Cols || (K==2 && J==1)) && J!=Rows)
            {
                Gallery(Keep,TEXT("Lamp"),{X,Y,94});
                Lamp(Keep,{X,Y,141},{1.f,.38f,.084f},12,320);
            }
        }
        // A dark, irregular border stays outside the input and movement grid.
        for(int I=0;I<Rows+2;++I)
        {
            const double Y=-800.+I*Side;
            Gallery(Keep,I%2?TEXT("GardenA"):TEXT("GardenB"),{-807,Y,-30},90);
            Gallery(Keep,I%2?TEXT("GardenB"):TEXT("GardenA"),{807,Y,-30},-90);
        }
        for(int I=0;I<Cols;++I)
        {
            const double X=-600.+I*Side;
            Gallery(Keep,I%2?TEXT("GardenA"):TEXT("GardenB"),{X,-605,-25},180);
            Gallery(Keep,I%2?TEXT("GardenB"):TEXT("GardenA"),{X,605,-60});
        }
        SeatBack=Group({692,0,0},Keep);
        SeatBack->SetRelativeRotation(FRotator(0,90,0));
        Gallery(SeatBack,TEXT("Throne"));
        for(double S:{-1.,1.})Lamp(SeatBack,{132*S,7,123},{1.f,.38f,.071f},8,227);
        Lamp(Keep,{-343,22,536},{.27f,.41f,1.f},34,1250);
        Lamp(Keep,{428,0,457},{.29f,.42f,.95f},28,1100);
        Lamp(Keep,{672,94,210},{1.f,.39f,.14f},9,435);
    }

