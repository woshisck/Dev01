    // A keeps the original timing and twelve cells. Both detours now pass
    // through the centered Vesper door pairs (01 to 05 and 03 to 07).
    static constexpr double TrialX=ColStep/900., TrialY=RowStep/580., TrialZ=.42;
    GuildFlow01::Art::FGelResponse GuardGel;
    USceneComponent* TrialJets[2]{};
    void TrialGuardian(const FSession& S,bool Active,double Time,float Rate)
    {
        Slime->SetVisibility(Active,true);
        if(!Active){GuardGel.Reset();return;}
        const double Jump=Pulse(Time-S.GuardSwing,.9);
        const FVector2D P(RoomX+49.-55.*Jump,SideY);
        GuardGel.Advance(Time,1.,Rate<=0.,P,69.,0.,0.,Jump,Pulse(Time-S.GuardHit));
        GuardGel.Pin(49.*Jump);
        Slime->SetRelativeLocationAndRotation({P.X,P.Y,1.+49.*Jump},FRotator(0,GuardGel.Heading,0));
    }
    bool FrostTrial()
    {
        bool Complete=RavenHall::PrepareVesper();
        const FVector Size(TrialX,TrialY,TrialZ);
        auto Fit=[&](USceneComponent* Parent,const TCHAR* Name,FVector Shift=FVector::ZeroVector,double Angle=0.)
        {
            const FString Key=FString(TEXT("SM_FG_"))+Name;
            Complete&=RavenHall::Mesh(Actor,Parent,*Key,Shift,Size,false,Angle)!=nullptr;
        };
        // One module of each kind. This tutorial places the active cells
        // on the middle row and uses the lower pen for a second route.
        constexpr int RoomsA[]={11,4,10,12, 1,2,3,8, 5,6,7,9};
        for(int Row=0;Row<3;++Row)for(int Col=0;Col<4;++Col)
        {
            const int I=Row*4+Col,Room=RoomsA[I];
            const FVector Origin(DoorX+Col*ColStep,MainY+(Row-1)*RowStep,0.);
            auto* CellRoot=Group(Origin,Keep);
            auto TilePart=[&](USceneComponent* Parent,const TCHAR* PartKey)
            {
                Fit(Parent,*FString::Printf(TEXT("V%02d%s"),Room,PartKey));
            };
            TilePart(CellRoot,TEXT("Base"));TilePart(CellRoot,TEXT("N"));
            if(Room==1 || Room==2 || Room==3 || Room==5 || Room==9)TilePart(CellRoot,TEXT("Beam"));
            const bool Stair=Col==0 || Col==2;
            if(Room==1 || Room>=5)
            {
                if(Row!=2 || !Stair)
                {
                    TilePart(CellRoot,TEXT("NTop"));
                    const double Centre=Room==9?262.5:Room==1 || Room==5 || Room==7 || Room==11?0.:-262.5;
                    Fit(CellRoot,TEXT("VSeal"),{Centre*TrialX,-212.5*TrialY,0.});
                }
            }
            if(Row==1 && Stair)Fit(CellRoot,TEXT("VLinkNS"),{0.,290.*TrialY,0.});
            if(Col==3)
            {
                TilePart(CellRoot,TEXT("E"));
                if(Room==9)
                {
                    TilePart(CellRoot,TEXT("ETop"));
                    Fit(CellRoot,TEXT("VSeal"),{412.5*TrialX,-25.*TrialY,0.},90.);
                }
            }
            if((Row==1 && Col<3) || (Row==2 && Col<2))
            {
                auto* Deck=Group({ColStep*.5,0,0},CellRoot);
                Deck->SetRelativeScale3D({TrialX,TrialY,TrialZ});
                Complete&=RavenHall::Mesh(Actor,Deck,TEXT("SM_FG_VLinkEW"),{},FVector::OneVector,false,90.)!=nullptr;
            }
            if(I==5)
            {
                Rubble=Group(Origin,Keep);Foundation=Group(Origin,Keep);
                TilePart(Rubble,TEXT("Breach"));TilePart(Rubble,TEXT("Relic"));
                TilePart(Foundation,TEXT("Floor"));
            }
            else
            {
                const bool Cut=Room==9 || Room==11 || Room==12;
                TilePart(CellRoot,Cut?TEXT("Breach"):TEXT("Floor"));
                if(Cut || Room==1 || Room==4 || Room==5 || Room==8 || Room==10)
                    TilePart(CellRoot,TEXT("Relic"));
                if(Room==5)TilePart(CellRoot,TEXT("Winch"));
                if(Room==6)TilePart(CellRoot,TEXT("Pen"));
            }
            Lamp(CellRoot,{0,-24,146},{.35f,.61f,1.f},5.f,235.f);
            Lamp(CellRoot,{-121,-62,64},{1.f,.53f,.21f},2.f,107.f);
        }
        UE_LOG(LogTemp,Display,TEXT("Frostgate Vesper | A | 12 shells | 2 centered detour gates"));
        for(int J=0;J<2;++J)
        {
            Flow[J]=Group({},Keep);
            const double Y=J?SideY:MainY;
            for(int C=0;C<(J?2:3);++C)
            {
                const double X=DoorX+ColStep*(C+.5);
                for(double Sign:{-1.,1.})
                {
                    Part(Flow[J],Guide,{X,Y+10*Sign,6},{37,7,6},nullptr,FRotator(0,-Sign*33,0));
                    for(int K=1;K<6;++K)Part(Flow[J],Guide,{X+24*K*Sign,Y,5},{11,5,4},Drum);
                }
            }
        }
        for(double X:{DoorX,HallX})for(int K=2;K<11;++K)
        {
            const double Y=MainY+RowStep*K/12.;
            Part(Flow[1],Guide,{X,Y,11},{6,12,5},Drum);
        }
        PortalGlow=Group({DoorX,MainY-91,0},Keep);
        Lamp(PortalGlow,{0,17,76},{.1f,.64f,1.f},6,169);
        Grate=Group({RoomX,MainY,0},Keep);
        Fit(Grate,TEXT("VJaw"));
        Flames=Group({},Grate);
        Flames->SetRelativeScale3D(Size);
        for(int K=0;K<2;++K)
        {
            const double X=K?279.8:-106.8;
            auto* Jet=TrialJets[K]=Group({},Flames);
            Complete&=RavenHall::Mesh(Actor,Jet,TEXT("SM_FG_Flame"),{},FVector::OneVector,false)!=nullptr;
            Lamp(Grate,{X*TrialX,-68.,32},{1.f,.145f,.02f},5.f,128.f);
        }
        Fumes=Group({RoomX,MainY,0},Keep);
        Fit(Fumes,TEXT("Cinder"));
        for(int K=0;K<12;++K)Vapors[K]=Part(Fumes,K%3?Jade:Mist,{0,0,0},{35,35,35},Ball);
        Lamp(Fumes,{0,21,106},{.125f,1.f,.37f},18,295);
        Lamp(Keep,{ThroneX,MainY+46,243},{1.f,.27f,.19f},16,412);
        Goyle=Group({ThroneX+87,MainY+61,0},Keep);
        Complete&=RavenHall::Mesh(Actor,Goyle,TEXT("SM_FG_VWing"),{-22,-10,1},FVector(.31))!=nullptr;
        Slime=Group({RoomX+49,SideY,0},Keep);
        Complete&=SpawnGel(Actor,Slime,GuardGel,.79)!=nullptr;
        Lamp(Slime,{0,0,75},{.06f,1.f,.75f},3.f,161.f);
        Bag=Group({},Keep);
        Part(Bag,Amber,{0,0,24},{59,54,52},Ball);
        Part(Bag,Oak,{0,0,51},{28,28,8},Drum);
        Part(Bag,Gold,{0,0,63},{27,27,18},Drum);
        Part(Bag,Guide,{0,25,23},{19,7,20},Ball);
        for(auto& Particle:Dust)Particle=Part(Keep,TubeLight,{0,0,0},{17,17,17},Ball);
        return Complete;
    }
