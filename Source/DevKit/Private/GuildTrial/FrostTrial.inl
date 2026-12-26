    // Flow A keeps its original 4 x 3 interaction grid and clocks. Only the
    // north-south threshold sits off axis in the Frostgate master.
    static constexpr double TrialX=ColStep/900., TrialY=RowStep/580., TrialZ=.42;
    static double TrialOffset(double Y)
    {
        const double T=FMath::Clamp(FMath::Min(Y-MainY,SideY-Y)/(RowStep*.30),0.,1.);
        return -253.*TrialX*T*T*(3.-2.*T);
    }
    GuildFlow01::Art::FGelResponse GuardGel;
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
        bool Complete=true;
        const FVector Size(TrialX,TrialY,TrialZ);
        auto Fit=[&](USceneComponent* Parent,const TCHAR* Name,FVector Shift=FVector::ZeroVector)
        {
            const FString Key=FString(TEXT("SM_FG_"))+Name;
            Complete&=RavenHall::Mesh(Actor,Parent,*Key,Shift,Size,false)!=nullptr;
        };
        // Refuge, route, reserve. The repair cell has its own pair of
        // receiver meshes so that the hole closes when the foundation rises.
        const TCHAR* Floors[]={TEXT("BellFloor"),TEXT("Diagonal"),TEXT("CraneFloor"),TEXT("CryptFloor"),
            TEXT("CourtFloor"),TEXT("Diagonal"),TEXT("Diagonal"),TEXT("RoyalFloor"),
            TEXT("Diagonal"),TEXT("Diagonal"),TEXT("Diagonal"),TEXT("ChasmFloor")};
        const TCHAR* PropsA[]={TEXT("Bellfall"),TEXT("Effigy"),TEXT("Crane"),TEXT("Crypt"),
            TEXT("RavenGate"),TEXT("Swords"),TEXT("Sentry"),TEXT("Thorn"),
            TEXT("Sentry"),TEXT("Corral"),TEXT("Sentry"),TEXT("Chasm")};
        for(int Row=0;Row<3;++Row)for(int Col=0;Col<4;++Col)
        {
            const int I=Row*4+Col;
            const FVector Origin(DoorX+Col*ColStep,MainY+(Row-1)*RowStep,0.);
            auto* CellRoot=Group(Origin,Keep);
            for(auto* Key:{TEXT("Foot"),TEXT("Martlet"),TEXT("Rib"),TEXT("Sky"),TEXT("Shafts"),TEXT("Flank")})
                Fit(CellRoot,Key);
            const bool Stair=(Col==0 || Col==2);
            if(Row==2 && Stair)Fit(CellRoot,TEXT("Landing"));
            else
            {
                Fit(CellRoot,TEXT("RibArch"));
                if(I!=4)Fit(CellRoot,TEXT("Wicket"));
            }
            if(Row==1 && Stair)Fit(CellRoot,TEXT("Bascule"));
            if(!Row || Col==3 || I==10)
            {
                Fit(CellRoot,TEXT("FlankArch"));
                Fit(CellRoot,TEXT("Portcullis"));
            }
            auto* Surface=CellRoot;
            if(I==5)
            {
                Rubble=Group(Origin,Keep);
                Fit(Rubble,TEXT("BellFloor"));Fit(Rubble,TEXT("Bellfall"));
                Foundation=Group(Origin,Keep);
                Surface=Foundation;
            }
            Fit(Surface,Floors[I]);Fit(Surface,PropsA[I]);
            if(I==7 || I==11)Fit(Surface,TEXT("Swords"));
            Lamp(CellRoot,{0,-24,146},{.35f,.61f,1.f},5.f,235.f);
            Lamp(CellRoot,{-148,-67,95},{1.f,.53f,.21f},2.f,107.f);
        }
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
            Part(Flow[1],Guide,{X+TrialOffset(Y),Y,11},{6,12,5},Drum);
        }
        PortalGlow=Group({DoorX-253*TrialX,MainY-91,0},Keep);
        Lamp(PortalGlow,{0,17,76},{.1f,.64f,1.f},6,169);
        Grate=Group({RoomX,MainY,0},Keep);
        Fit(Grate,TEXT("Fang"));
        Flames=Group({},Grate);
        for(double X:{-107.,280.})
        {
            Fit(Flames,TEXT("Flame"),{X*TrialX,-37.,4.});
            Lamp(Grate,{X*TrialX,-42.,32},{1.f,.145f,.02f},5.f,128.f);
        }
        Fumes=Group({RoomX,MainY,0},Keep);
        Fit(Fumes,TEXT("Cinder"));
        for(int K=0;K<12;++K)Vapors[K]=Part(Fumes,K%3?Jade:Mist,{0,0,0},{35,35,35},Ball);
        Lamp(Fumes,{0,21,106},{.125f,1.f,.37f},18,295);
        Lamp(Keep,{ThroneX,MainY+46,243},{1.f,.27f,.19f},16,412);
        Goyle=Group({ThroneX+87,MainY+61,0},Keep);
        Complete&=RavenHall::Mesh(Actor,Goyle,TEXT("SM_FG_Wing"),{-22,-10,1},FVector(.31))!=nullptr;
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
