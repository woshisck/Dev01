    // Reuse the existing cast pool. Slots identify a persistent order/unit,
    // not a location, so a promoted backup or a dead unit cannot swap outfits.
    FStandIn& GuestModel(int Id,int Outfit,double Scale=1.)
    {
        while(Patrol.Num()<=Id)Patrol.AddDefaulted();
        auto& StageGuest=Patrol[Id];
        if(!StageGuest.Model.Person)
        {
            StageGuest.Model=NewLook(LoadLook(Outfit)?Outfit:Cadet);
            StageGuest.Seated.Make(StageGuest.Model);
        }
        else if(StageGuest.Model.Look!=Outfit && LoadLook(Outfit))
            Dress(StageGuest.Model,Outfit,&StageGuest.Seated);
        if(StageGuest.Model.Person->GetActorScale3D().X!=Scale)
            StageGuest.Model.Person->SetActorScale3D(FVector(Scale));
        return StageGuest;
    }
    void SeasonCompany(const FRun& S)
    {
        using Kind=Charter::EType;
        const auto& Y=S.Year;
        const float Rate=S.TimeStopped()?0.f:float(S.Rate());
        static constexpr int Travellers[]={Scout,Rek,Cadet,Apprentice,SunPriest};
        static constexpr int Locals[]={Mia,Baker,Brewer,Locksmith};
        int CountUsed=0;
        auto Hide=[this](int Slot)
        {
            if(Patrol.IsValidIndex(Slot) && Patrol[Slot].Model.Person)
                Patrol[Slot].Model.Person->SetActorHiddenInGame(true);
        };
        if(S.Inn())
        {
            for(const auto& G:Y.Bar.Guests)
            {
                const int J=CountUsed++;
                const bool Still=G.Seated(S.Time);
                const double Wait=S.Time-G.Departed-3.;
                const double Duration=FMath::Max(.8,FRun::FTrip::Length(G.ExitPath)/280.);
                if(!Still && (Wait>=Duration || G.ExitPath.Num()<2)){Hide(J);continue;}
                const int LookId=G.Role<5?Travellers[G.Role]:Locals[J%4];
                auto& Extra=GuestModel(J,LookId);
                const int Slot=Charter::Seat(S.Data,J);
                InnB::FGuestPose Place;
                Place.Pos=Dining::Chair(Slot);Place.Face=Dining::Face(Slot);
                if(!Still)FRun::FTrip::Follow(Place,G.ExitPath,Wait/Duration);
                Pose(Extra.Model,WorldPos(Place.Pos,Still?-32.:2.),Place.Face,!Still,Rate,Still);
                Extra.Seated.Perform(Still,false,Still?.11+.26*(J%3):0.);
            }
            if(Charter::Trader(Y.Date.Today) && !Y.Date.Pending)
            {
                auto& Envoy=GuestModel(CountUsed++,Y.Date.Today==Charter::EEvent::Pedlar?Miner:Pickpocket);
                Pose(Envoy.Model,WorldPos(Charter::Envoy(),2.),-27.,false,Rate,false,Y.Page==Charter::EPage::Shop);
                Envoy.Seated.Perform(false,false);
            }
        }
        else if(Y.InBattle())
        {
            for(const auto& U:Y.War.Units)
            {
                if(U.Type==Kind::Slime || U.Type==Kind::Gargoyle || U.Type==Kind::Lord)continue;
                const int J=CountUsed++;
                if((!U.Alive() && U.Fall<=0.) || (S.RoomView>=0 && S.RoomView!=U.CellId)){Hide(J);continue;}
                const int LookId=U.Human()?Travellers[int(U.Type)]:
                    U.Type==Kind::Assassin?Pickpocket:U.Type==Kind::Imp?Lulu:Vigil;
                auto& Extra=GuestModel(J,LookId,U.Human()?1.:U.Type==Kind::Knight?1.13:U.Type==Kind::Imp?1.32:.78);
                const double T=Vault::Smooth(1.-U.Walk/.55);
                V2 Spot=FMath::Lerp(U.Origin,U.Position,T);
                double Turn=U.Human()?0.:180.;
                if(U.Walk<=0. && U.StepTime>0.)
                {
                    Spot=FMath::Lerp(U.PriorSlot,U.Position,Vault::Smooth(1.-U.StepTime/.41));
                    Turn=FRun::Angle(Plan(U.Position-U.PriorSlot));
                }
                if(U.Walk>0. && U.From!=U.CellId)
                {
                    const double Lane=(J%3-1)*32.;
                    Spot=Vault::Walk(U.From,U.CellId,T,Lane);
                    const auto Near=Vault::Walk(U.From,U.CellId,0.,Lane);
                    const auto Far=Vault::Walk(U.From,U.CellId,1.,Lane);
                    Spot+=(U.Origin-Near)*FMath::Max(0.,1.-3.*T)+(U.Position-Far)*FMath::Max(0.,3.*T-2.);
                    Turn=FRun::Angle(Plan(Cell(U.CellId)-Cell(U.From)));
                }
                else
                {
                    double Best=1.e9;
                    for(const auto& Other:Y.War.Units)
                    {
                        if(Other.Human()==U.Human() || Other.CellId!=U.CellId || !Other.Alive())continue;
                        const V2 Span=Plan(Other.Position-U.Position);
                        if(Span.SizeSquared()<Best){Best=Span.SizeSquared();Turn=FRun::Angle(Span);}
                    }
                }
                const double Swing=FMath::Sin(PI*U.Slash/.42);
                const double Hit=FMath::Sin(PI*U.Hit/.35);
                const double Fall=U.Alive()?0.:1.-U.Fall/.50;
                const V2 Feet=Plan(Spot)+V2(1.,0.).GetRotated(Turn)*(43.*Swing-17.*Hit-Fall*42.);
                const V2 Offset=Feet-Vault::Centre(U.CellId);
                const double Height=U.CellId==Dais?Vault::DaisZ(Offset):
                    (Offset.Y>45. && FMath::Abs(Offset.X-Vault::Stair)<97. && S.Data.Open(U.CellId+Cols)?14.:0.);
                const double Descent=U.Drop/.52;
                Pose(Extra.Model,WorldPos(Feet,Height+4.+Fall*24.+219.*Descent*Descent),Turn,
                     U.Walk>0. || U.StepTime>0.,U.Alive() && !U.Stun?Rate:0.f);
                Extra.Seated.Perform(false,true,0.,Swing);
                if(Fall>0 || Swing>0 || Hit>0)
                    Extra.Model.Person->SetActorRotation(FRotator(0,Turn-45.,-Fall*86.+Swing*13.-Hit*18.));
            }
        }
        for(int J=CountUsed;J<Patrol.Num();++J)Hide(J);
    }
    #include "GuildTrial/Campaign/Fixtures.inl"
