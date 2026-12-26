    // The original story uses three fixed workstations and three removable
    // pieces. The trading campaign has separate wings and a walkable cellar.
    FTile StoryNest;
    bool TavernSet()
    {
        if(Fusion()){TradeFloor(Inn);return true;}
        using RavenHall::At;
        using RavenHall::Mesh;
        const auto& Layout=GuildFlow01::Tavern();
        BackWall=Group({},Inn);
        EastWall=Group({},Inn);
        WestWall=Group({},Inn);
        if(!RavenHall::Mount(Actor,Inn,false,false,FVector(1.,1.,.88),BackWall,WestWall,EastWall))return false;

        // Fit the original workstation footprints. The portal stays on the right.
        auto* Taproom=Group(XYZ(Layout.Stations[0],1.),Inn);
        auto* Oven=Group(XYZ(Layout.Stations[1],1.),Inn);
        auto* Vat=Group(XYZ(Layout.Stations[2],1.),Inn);
        if(!Mesh(Actor,Taproom,TEXT("SM_NR_WingCopperTun"),{0,0,0},{.57,.87,.92}) ||
           !Mesh(Actor,BackWall,TEXT("SM_NR_WingTap"),{-519,-511,0},{.91,.86,.92}) ||
           !Mesh(Actor,BackWall,TEXT("SM_NR_WingTrophy"),{439,-511,0},{.89,1.,.88}) ||
           !Mesh(Actor,Oven,TEXT("SM_NRB_Bench"),{0,0,0},{.67,.82,.91}) ||
           !Mesh(Actor,Oven,TEXT("SM_NRB_Idle"),{-34,-14,93},FVector(.89)) ||
           !Mesh(Actor,Oven,TEXT("SM_NRB_Boule"),{45,-8,93},FVector(.91)) ||
           !Mesh(Actor,Oven,TEXT("SM_NRB_Batard"),{38,29,93},FVector(.78)) ||
           !Mesh(Actor,Inn,TEXT("SM_NRB_Hearth"),{656,392,1},{.61,.6,.75},true,38.))return false;
        Keg(Vat,{0,0,0});
        StoryNest.Body=Group({0,0,116},Vat);
        NewGuardian(StoryNest,.32);
        Lamp(Vat,{0,0,184},{.22f,1.f,.41f},3.2f,173);
        Lamp(Inn,{578,339,162},{1.f,.41f,.12f},9,346);
        Lamp(Inn,{0,336,312},{1.f,.77f,.54f},24,800);

        for(int I=0;I<3;++I)Bench[I]=Group(XYZ(Layout.Tables[I],1.),Inn);
        for(int I=0;I<2;++I)
        {
            const double TableSide=I?1.:-1.;
            // TableL/R already contain both side stools. Anchor their centres
            // to the original seats and leave the central passage clear.
            if(!At(Actor,Bench[I],I?TEXT("SM_NR_TableR"):TEXT("SM_NR_TableL"),
                   {},{TableSide*279.,16.8,0},{(I?139.:144.)/125.7,.85,.76}))return false;
        }
        for(const TCHAR* Key:{TEXT("SM_NR_Counter"),TEXT("SM_NR_Service")})
            if(!At(Actor,Bench[2],Key,{},{0,307.,0},{1.04,.73,.98},180.))return false;
        for(double Sign:{-1.,1.})
        {
            if(!At(Actor,Bench[2],TEXT("SM_NR_TallL"),{Sign*162.,113.,0},
                   {-221.8,155.8,0},{.92,.92,.71}) ||
               !Mesh(Actor,Inn,TEXT("SM_NR_WingBox"),{Sign*631.,-200.,1.},{1.35,.83,.96}))return false;
        }
        if(!Mesh(Actor,Inn,TEXT("SM_NR_WingBox"),{-640,452,1.},{1.31,1.,1.}) ||
           !Mesh(Actor,Inn,TEXT("SM_NR_WingDivider"),{697,0,0}))return false;
        UE_LOG(LogGuildTrial,Display,TEXT("Flow art ready | Original 01 Night Raven + R03 + RavenActors"));
        return true;
    }
