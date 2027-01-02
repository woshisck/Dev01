    void SetMapRoom(int J)
    {
        const auto Id=Year.Rooms[J].Base;
        auto& CellRoom=Data.Rooms[J];
        CellRoom=ERoom::Floor;
        if(Id==EItem::Fire || Id==EItem::Axe)CellRoom.Trap=Id;
        else if(Id!=EItem::None)CellRoom.Guardian=Id;
        Monster[J]=Id==EItem::Slime?125.:0.;FloorFlash=J;Glow=.67;Focus=-1;Bell=0;
        Road=Data.Route();
    }
    void ClearPost(int J,bool Confirmed)
    {
        if(!Data.Open(J) || Year.InBattle() || !Authorize())return;
        auto& Post=Year.Rooms[J];
        if(!Post.Refundable(Data)){Note(Post.Prisoners?TEXT("先转移俘虏。"):TEXT("收回所需资源不足。"));return;}
        if(Post.Extra!=EItem::None && !Confirmed){Year.Area=J;ShowDay(DayPage::Clear);return;}
        if(Post.Souls())Data.Souls-=Post.Fee();else Data.Gold-=Post.Fee();
        ++Data.Qty(Post.Base);Year.Reveal(Post.Base,Data);
        Post=Charter::FRoom{};SetMapRoom(J);EndPage();Year.Area=J;Note(TEXT("已收回基础道具。"));
    }
    void BattleState()
    {
        auto& Y=Year;
        auto& War=Y.War;
        if(!War.Active)return;
        Data.HP=War.Units[0].HP;
        if(War.Units[0].Slash>0)KingStrike=.36;
        if(War.Units[0].Hit>0)KingHit=.33;
        for(const auto& U:War.Units)
        {
            if(U.Type!=Charter::EType::Slime)continue;
            Monster[U.CellId]=U.HP;
            if(U.Slash>0)Bounce[U.CellId]=.35;
        }
        for(int J=0;J<Count;++J)if(War.Zones[J].Flash>0 && Y.Rooms[J].Base==EItem::Fire)Jets[J]=.64;
        if(Data.HP>0)
        {
            if(War.Living(true))return;
            if(War.Waves<Charter::Formation(War.Event).Num())
            {War.Join();War.Lock();War.Arrange();return;}
        }
        War.Finish(Data,Y.Recovery,Y.Rng);
        Y.Aim=-1;Y.Drop=EItem::None;Y.Area=-1;
        if(!Data.HP){ShowDay(DayPage::Defeat);return;}
        Y.Date.Resolved=true;++Y.Wins;
        if(Y.Date.Today==Charter::EEvent::Siege)++Y.Milestones;
        if(Y.Date.Escalated)Y.Suspicion=0;
        Y.Doses=War.SavedDoses;
        for(int J=0;J<Count;++J)if(Y.Rooms[J].Base==EItem::Slime)Monster[J]=125.;
        Y.SetShelf(Charter::EShelf::Gear);Bell=1;
        ShowDay(DayPage::Win);
        UE_LOG(LogGuildTrial,Display,TEXT("Campaign won | event=%s waves=%d rounds=%d hp=%d kills=%d coin=%d souls=%d"),
            Charter::Headline(War.Event).Title,War.Waves,War.Rounds,Data.HP,War.Kills,War.Coins,War.Souls);
    }
    void SpendRound()
    {
        if(!Year.InBattle() || !Speed || Year.War.Anim>.01 || Modal())return;
        Year.War.Round(Data,Year.Rooms,Year.Rng);BattleState();
    }
    void CampaignTick(double Dt)
    {
        if(Year.InBattle())
        {
            Year.War.Animate(Dt);
            if(Court::Active())
            {
                for(int J=0;J<Count;++J)if(Year.Rooms[J].Base==EItem::Fire)
                {
                    const auto& Z=Year.War.Zones[J];
                    if(Z.Flash>0.)Jets[J]=FMath::Max(Jets[J],Z.Flash+.11);
                }
            }
            if(Year.War.Auto && Year.War.Anim<=0.)SpendRound();
        }
    }
    void DropDay(EItem Id,int J)
    {
        auto& Y=Year;
        if(Inn() || Modal() || !Authorize() || !Have(Id))return;
        if(!Y.CanDrop(Data,Id,J)){Note(TEXT("此处无法放置，道具已保留。"));return;}
        if(Y.InBattle())
        {
            if(Id==EItem::Holy){Y.Drop=Id;Y.Area=J;ShowDay(DayPage::Unit);return;}
            if(!Y.War.Deploy(Id,J,Y.Rng))return;
            --Data.Qty(Id);Y.Offset=FMath::Min(Y.Offset,FMath::Max(0,Y.Stacks(Data)-7));Bell=1;BattleState();return;
        }
        auto& Post=Y.Rooms[J];
        Y.Area=J;
        if(Id==EItem::Log){Y.Drop=Id;ShowDay(DayPage::Direction);return;}
        if(Charter::ShelfOf(Id)==Charter::EShelf::Base)Post.Base=Id;else Post.Extra=Id;
        --Data.Qty(Id);SetMapRoom(J);Y.Drop=EItem::None;
        Note(Court::Active()?FString::Printf(TEXT("%s    已布置%s"),Court::Site(J).Name,Charter::Name(Id)):FString::Printf(TEXT("第 %02d 室    已布置%s"),J+1,Charter::Name(Id)));
    }
    void TargetRoom(int J)
    {
        auto& Y=Year;
        if(Inn() || J<0 || J>=Count)return;
        if(Y.Drop!=EItem::None){DropDay(Y.Drop,J);return;}
        if(Y.InBattle() && Data.Open(J))
        {
            if(Y.Aim==0 || Y.Aim==2)
            {
                if(Y.War.Cast(Charter::EOrder(Y.Aim),J,Y.Rooms,Y.Rng)){Y.Aim=-1;Bell=0;}
                else Note(TEXT("请选择本场已激活过加盖的房间。"));
                return;
            }
            if(Y.Aim==1 && !Y.War.Living(true,J)){Note(TEXT("请选择有勇者的房间。"));return;}
            Y.Area=J;ShowDay(DayPage::Unit);return;
        }
        Y.Area=Y.Area==J?-1:J;
    }
    void DefenceAction(DayCall Act,int Arg)
    {
        using Cmd=DayCall;
        auto& Y=Year;
        auto& War=Y.War;
        if(Act==Cmd::Examine && Arg>=0 && Arg<Stock)
        {
            if(Have(EItem(Arg)))Y.Selected=EItem(Arg);
            return;
        }
        if(Inn())return;
        if(Act==Cmd::Room){TargetRoom(Arg);return;}
        if(Act==Cmd::CancelAim){Y.Aim=-1;Y.Drop=EItem::None;Y.Area=-1;return;}
        if(Act==Cmd::Proceed && Y.Page==DayPage::Win){ShowDay(DayPage::Closed);return;}
        if(!Authorize())return;
        if(Act==Cmd::Muster && Y.Date.Raid() && !War.Active)
        {
            Y.Area=-1;Y.Drop=EItem::None;ShowDay(DayPage::Muster);return;
        }
        if(Act==Cmd::Engage && Y.Page==DayPage::Muster && Y.Date.Raid() && !Y.InBattle())
        {
            EndWire();
            ShowDay(DayPage::Closed);Y.SetShelf(Charter::EShelf::Weapons);
            War.Open(Y.Date.Today,Data,Y.Rooms,Y.LineupSeed,Y.Doses);
            ShowPath=false;RoomView=-1;Bell=0;
            UE_LOG(LogGuildTrial,Display,TEXT("Campaign muster | day=%d event=%s"),Y.Date.Day,Charter::Headline(Y.Date.Today).Title);
            return;
        }
        if(War.Active)
        {
            if(Act==Cmd::Next){War.Auto=false;SpendRound();return;}
            if(Act==Cmd::Auto)
            {
                War.Auto=!War.Auto;
                if(War.Auto && !Speed)SetTime(UserRate);
                return;
            }
            if(Act==Cmd::Trigger)
            {
                if(!War.Trigger(Data,Y.Rooms,Arg,Y.Rng)){Note(TEXT("该加盖未就绪，或房间里没有敌人。"));return;}
                Bell=0;BattleState();return;
            }
            if(Act==Cmd::Order && Y.CanUse(Arg) && !War.Cooling[Arg] && (Arg!=2 || War.Spent<2))
            {
                War.Auto=false;Y.Aim=Y.Aim==Arg?-1:Arg;Y.Drop=EItem::None;Y.Area=-1;return;
            }
            if(Act==Cmd::Unit && Y.Page==DayPage::Unit && War.Units.IsValidIndex(Arg) && War.Units[Arg].CellId==Y.Area)
            {
                if(Y.Drop==EItem::Holy && Have(EItem::Holy) && War.Bless(Arg,Y.Rng))--Data.Qty(EItem::Holy);
                else if(Y.Aim==1 && !War.Cast(Charter::EOrder::Claw,Arg,Y.Rooms,Y.Rng)){Note(TEXT("请选择一名勇者。"));return;}
                else if(Y.Aim!=1)return;
                EndPage();Bell=0;BattleState();
            }
            return;
        }
        if(Act==Cmd::Fix && Court::Listed(Arg) && !Data.Open(Arg) && Data.Gold>=RepairCost)
        {
            Data.Gold-=RepairCost;SetMapRoom(Arg);Y.Area=Arg;
            Note(Court::Linear()?TEXT("已修复。按 L 连接相邻房间，再拖入布防道具。"):TEXT("已修复。把基础道具拖进空房间。"));return;
        }
        if(Act==Cmd::Collect){ClearPost(Arg,false);return;}
        if(Act==Cmd::ConfirmClear && Y.Page==DayPage::Clear){ClearPost(Y.Area,true);return;}
        if(Act==Cmd::Orient && Y.Page==DayPage::Direction && Arg>=0 && Arg<4 && Y.CanDrop(Data,EItem::Log,Y.Area))
        {
            auto& Room=Y.Rooms[Y.Area];Room.Extra=EItem::Log;Room.Direction=Arg;
            --Data.Qty(EItem::Log);EndPage();Note(FString(TEXT("悬木已安装   ·   "))+Charter::Compass[Arg]);
        }
    }
