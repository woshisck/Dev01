    int Quote(int Who,EItem Id)const
    {
        const auto& G=Year.Bar.Guests[Who];
        const bool Crafted=Id!=EItem::Ale && Id!=EItem::Bread;
        const bool Comfortable=Data.Placed[0] && Data.Placed[1] && Data.Placed[2];
        const int Bonus=(Crafted?1:0)-(Comfortable?0:1);
        const bool Last=(G.Remaining&(G.Remaining-1))==0;
        return Charter::Price(Id)+(Last?FMath::Clamp(G.Stars+Bonus,-1,1):0);
    }
    void PickOffer(int Arg)
    {
        auto& Y=Year;
        if(Y.Page!=DayPage::Service || !Y.Bar.Guests.IsValidIndex(Y.Guest) || Arg<0 || Arg>=Stock)return;
        if(Y.Menu.Contains(EItem(Arg)) && Have(EItem(Arg)) && Y.Bar.Guests[Y.Guest].Accepts(EItem(Arg)))Y.Selected=EItem(Arg);
    }
    void HandOver(int Arg)
    {
        auto& Y=Year;
        if(Y.Page!=DayPage::Service || !Y.Bar.Guests.IsValidIndex(Y.Guest) || Arg!=int(Y.Selected) || !Have(Y.Selected))return;
        auto& G=Y.Bar.Guests[Y.Guest];
        const EItem Id=Y.Selected;
        if(!G.Accepts(Id))return;
        const int Pay=Quote(Y.Guest,Id);
        Data.Gold+=Pay;Y.Bar.Earnings+=Pay;Y.Bar.Tips+=Pay-Charter::Price(Id);--Data.Qty(Id);Bell=1;
        G.Remaining&=~(Charter::Drink(Id)?Charter::Thirsty:Charter::Hungry);
        if(Id!=EItem::Ale && Id!=EItem::Bread)++G.Stars;
        if(!Data.Placed[0] || !Data.Placed[1] || !Data.Placed[2])--G.Stars;
        const uint8 Prior=G.Poison;
        if(Kitchen::Weak(Id))G.Poison|=Charter::Weak;
        if(Kitchen::Sticky(Id))G.Poison|=Charter::Stiff;
        if(Id==EItem::BurnAle)G.Poison|=Charter::Tinder;
        const uint8 Added=G.Poison&~Prior;
        Y.Doses.Record(Y.Date.Day,Y.Guest,G.Role,Added);
        if(!G.Remaining)
        {
            G.Reply=G.Stars>0?TEXT("这味道，明天还来！"):G.Stars<0?TEXT("下次记得摆好桌椅。"):TEXT("多谢款待！");
            G.Departed=Time;
            const V2 Start=Charter::GuestAt(Data,Y.Guest);
            G.ExitPath=FWalk(Data,true).Find(Start,Doorway());
            if(G.ExitPath.Num())G.ExitPath.Insert(Start,0);
            ShowDay(DayPage::Closed);
        }
        else
        {
            // Keep row positions until the guest finishes. A second click can
            // never sell the item underneath the one that just disappeared.
            for(auto& Row:Y.Menu)if(Row!=EItem::None && (!Have(Row) || !G.Accepts(Row)))Row=EItem::None;
            Y.Selected=EItem::None;Y.LastHover=-1;
            if(!Y.Menu.ContainsByPredicate([](EItem Item){return Item!=EItem::None;}))ShowDay(DayPage::Closed);
        }
        Note(FString::Printf(TEXT("%s   +%d 金币%s"),Charter::Name(Id),Pay,Added && G.Role<5?TEXT("   ·   已记下这名勇者的状态"):TEXT("")));
    }
    void CounterAction(DayCall Act,int Arg)
    {
        using Store=Charter::EShop;
        using Cmd=DayCall;
        auto& Y=Year;
        if(Y.InBattle())return;
        if(Act==Cmd::Visit)
        {
            if(Arg<0 || Arg>3 || (Inn()==(Store(Arg)==Store::Crown)))return;
            if(Y.Date.Pending && Inn()){Authorize();return;}
            if(Store(Arg)==Store::Pedlar && Y.Date.Today!=Charter::EEvent::Pedlar)return;
            if(Store(Arg)==Store::Black && Y.Date.Today!=Charter::EEvent::Market && Y.Date.Today!=Charter::EEvent::Sale)return;
            Y.Store=Store(Arg);Y.Selling=false;ShowDay(DayPage::Shop);return;
        }
        if(Act==Cmd::ShopSide && Y.Page==DayPage::Shop)
        {
            Y.Selling=Arg!=0 && Y.Store!=Store::Supply && Y.Store!=Store::Crown;
            Y.Leaf=0;Y.Selected=EItem::None;return;
        }
        if(!Authorize())return;
        if(Act==Cmd::Gossip || Act==Cmd::Talk)
        {
            if(!Inn() || Backstage || !Y.Bar.Guests.IsValidIndex(Arg))return;
            auto& G=Y.Bar.Guests[Arg];
            if(Act==Cmd::Gossip)
            {
                if(!G.Heard && !G.Tip.IsEmpty()){G.Heard=true;Y.StoreNotes(G.Tip);Note(TEXT("已记入事件板的「特别留心的事」"));}
                return;
            }
            if(!G.Remaining){Note(G.Reply);return;}
            Y.Guest=Arg;Y.Menu.Reset();Way.Reset();
            for(int J=0;J<Stock;++J)if(Have(EItem(J)) && G.Accepts(EItem(J)))Y.Menu.Add(EItem(J));
            ShowDay(DayPage::Service);return;
        }
        if(Act==Cmd::Offer){PickOffer(Arg);return;}
        if(Act==Cmd::Serve){HandOver(Arg);return;}
        if(Y.Page!=DayPage::Shop || Arg<0 || Arg>=Stock)return;
        const auto Id=EItem(Arg);
        if(Act==Cmd::Buy && !Y.Selling)
        {
            for(const auto& Offer:Charter::Offers(Y.Store))if(Offer.Id==Id)
            {
                int& Wallet=Offer.Souls?Data.Souls:Data.Gold;
                const int Cost=Y.Cost(Offer);
                if(!Y.Left(Offer) || Wallet<Cost)return;
                Wallet-=Cost;++Data.Qty(Id);if(Offer.Limit>0)++Y.Bar.Bought[Arg];
                Y.Reveal(Id,Data);Bell=1;
                Note(FString::Printf(TEXT("%s  +1   ·   %d %s"),Charter::Name(Id),-Cost,Offer.Souls?TEXT("灵魂"):TEXT("金币")));return;
            }
        }
        if(Act==Cmd::Sell && Y.Selling && Y.Ready(Data,Id)>0 && Charter::Buys(Y.Store,Id))
        {
            --Data.Qty(Id);Data.Gold+=Charter::Price(Id);Bell=1;
            Y.Leaf=FMath::Min(Y.Leaf,FMath::Max(0,Y.SellList(Data).Num()-1)/Charter::PerPage);
            Note(FString::Printf(TEXT("售出%s    +%d 金币"),Charter::Name(Id),Charter::Price(Id)));
        }
    }
    void IncidentAction(DayCall Act,int Arg)
    {
        auto& Y=Year;
        if(!Y.Date.Checkpoint())return;
        if(Y.Page==DayPage::Caravan && Act==DayCall::Salvage)
        {
            auto& Carts=Y.Roadside;
            if(!Carts.Choose(Arg,Y.Rng))return;
            if(Carts.Last>=7)
            {
                Y.Outcome=Carts.Settle(Data,Y.Suspicion,Y.Rng);
                Y.Date.Resolved=true;Y.StoreNotes(Y.Outcome);
            }
            return;
        }
        if(Y.Page!=DayPage::Search)return;
        auto& F=Y.Patrol;
        if(Act==DayCall::Conceal && F.Hiding)
        {
            F.Carry=(Arg>=0 && Arg<Stock && Have(EItem(Arg)) && Charter::Contraband(EItem(Arg)))?EItem(Arg):EItem::None;
            return;
        }
        if(Act==DayCall::Hide && F.Hiding)
        {
            if(Arg<0 || Arg>=int(UE_ARRAY_COUNT(F.Cache)) || (Arg<3 && !Data.Placed[Arg]))return;
            const int J=F.Carry!=EItem::None?F.Where(F.Carry):-1;
            if(J>=0)F.Cache[J]=EItem::None;
            F.Cache[Arg]=F.Carry;F.Carry=EItem::None;return;
        }
        if(Act==DayCall::Search && Arg==1){F.Hiding=!F.Hiding;F.Carry=EItem::None;return;}
        if(Act==DayCall::Search && Arg==2)
        {
            if(F.Level.Bribe<0 || Data.Gold<F.Level.Bribe)return;
            Data.Gold-=F.Level.Bribe;Y.Suspicion=FMath::Max(0,Y.Suspicion-5);
            Y.Outcome=FString::Printf(TEXT("付出 %d 金币，稽查队离开了。"),F.Level.Bribe);
        }
        else if((Act==DayCall::Search && Arg==0 && !F.Hiding) || (Act==DayCall::FinishSearch && F.Hiding))
        {
            if(F.Hiding)
            {
                bool Hidden=false,HasGoods=false;
                for(int J=0;J<Stock;++J)if(Data.Goods[J] && Charter::Contraband(EItem(J)))
                {HasGoods=true;if(F.Where(EItem(J))>=0)Hidden=true;}
                if(HasGoods && !Hidden){Note(TEXT("先挑一种违禁品，再指定藏匿地点。"));return;}
            }
            const auto Lost=F.Found(Data,Y.Rng);
            if(Lost==EItem::None){Y.Suspicion=0;Y.Outcome=TEXT("顺利过关，怀疑度已清零。");}
            else
            {
                Y.Outcome=FString::Printf(TEXT("查获并没收%s ×%d，怀疑度 +10。"),Charter::Name(Lost),Data.Qty(Lost));
                Data.Qty(Lost)=0;Y.Suspicion+=10;
            }
        }
        else return;
        Y.Date.Resolved=true;Y.StoreNotes(Y.Outcome);
        ShowDay(DayPage::Board);
    }
