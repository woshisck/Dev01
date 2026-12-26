    // The inventory is shared by purchases, the kitchen, commissions and the
    // actual attackers. A workshop consumes materials only on completion.
    BShop Pub,BeforeNight;
    FState Ward;
    FInvader RaidGuest[3];
    FNightBook Night;
    bool Live=false,EndDay=false,QuietNight=false,GotLoot=false,WonGuild=false;
    bool SaveFailed=false,CrownedToday=false;
    int SavedDay=0;
    int Lure=-1,RetryLure=-1,QueueOrder=-1,CartPage=0,Job=-1;
    int MistUses=0,ImpUses=0;
    EPlace Desk=EPlace::None,WalkingTo=EPlace::None;
    double WorkLeft=0,WorkDuration=0,MistLeft=0,ImpLeft=0;
    V2 ImpTarget=V2::ZeroVector;
    bool Trading()const{return Live && Beat==EBeat::Free;}
    bool Planning()const{return Live && Beat==EBeat::Castle && !Testing;}
    bool RaidActive()const{return Live && !Testing && !Inn() && (Combat() || Beat==EBeat::Results);}
    int PlannedJob=-1;
    bool Approaching()const{return Workroom(Desk) && WalkingTo==Desk;}
    bool MayPlan()const{return !Workshop() || (Approaching() && PlannedJob==-1);}
    bool Workshop()const{return OnStairs() || WorkLeft>0 || WalkingTo!=EPlace::None || QueueOrder>=0;}
    bool Panel()const{return Desk!=EPlace::None;}
    bool CanTransfer()const{return !Backstage && !CrewBusy() && !Workshop() && !Panel() && !Building && !Menu && !WantReset;}
    int Grade()const{return Pub.Stars();}
    int Seller()const{return Pub.WaitingForSale();}
    bool NeedFood()const{return Pub.Day==1 && !Pub.Baking;}
    bool DoneForDay()const{return Live && Pub.AllDone() && !NeedFood() && !Workshop() && !CrewBusy();}
    static V2 GuestPosition(V2 P){return {P.X*276./244.,P.Y*1.21};}
    #include "GuildTrial/DiningService.inl"
    #include "GuildTrial/CellarService.inl"
    double Rate()const
    {
        if(!Fusion())return (Combat()?Speed:1.);
        if(Held())return 0.;
        if(Chapter())return CanTime()?Speed:1.;
        if(CanTime())return Speed*1.13;
        return 1.13;
    }
    void CloseDesk()
    {
        if(WorkLeft>0 || QueueOrder>=0)return;
        PlannedJob=-1;Desk=WalkingTo=EPlace::None;CartPage=0;
        Pub.ClearPanel();Way.Reset();Focus=Profile=-1;NoticeTime=0;
    }
    void BeginBusiness(bool Skip)
    {
        if(!Fusion() || Live)return;
        if(Skip)
        {
            Data=FState{};Data.Gold=22;Data.Souls=2;Data.Threat=10;Data.Anchor=true;
            Data.Rooms[OldTrap]=ERoom::Slime;Data.Rooms[NewTrap]=ERoom::Fire;
            for(auto Item:{EItem::Sword,EItem::Mail,EItem::Staff})++Data.Qty(Item);
        }
        Pub=BShop{};
        Pub.Chronicle=true;Pub.HasTrap=Pub.Formula=true;
        RememberPrologue();
        Pub.Qty[InnB::WornSword]+=Data.Qty(EItem::Sword);
        Pub.Qty[InnB::WornCoat]+=Data.Qty(EItem::Mail);
        Data.Qty(EItem::Sword)=Data.Qty(EItem::Mail)=0;
        Pub.Qty[InnB::Bread]=2;Pub.Qty[InnB::Ale]=1;
        Pub.Qty[InnB::Malt]=Pub.Qty[InnB::Flour]=Pub.Qty[InnB::Herb]=1;
        ++Data.Qty(EItem::Coffer);
        Live=Second=Endless=ShowHP=HasChest=HasPantry=true;
        Pub.Day=1;OpenBusiness();
    }
    void RememberPrologue()
    {
        Pub.Guild.KnownFire[0]=Data.Anchor?OldTrap:-1;
        Pub.Guild.Add({1,0,OldTrap,InnB::WornSword,TEXT("酒馆来了一位熟客"),
            TEXT("那把落在地牢的短剑，缺口怎么这么眼熟？")});
    }
    void CheckMorning()
    {
        if(!Fusion() || FParse::Param(FCommandLine::Get(),TEXT("NightRavenPractice")))return;
        FMorning Last;
        SavedDay=Last.Latest()?Last.Bar.Day:0;
    }
    void ResumeBusiness()
    {
        if(!Fusion() || Live || Beat!=EBeat::Book)return;
        FMorning Last;
        if(!Last.Latest()){SavedDay=0;return;}
        Data=Last.Keep;Pub=MoveTemp(Last.Bar);
        Pub.Chronicle=Pub.HasTrap=Pub.Formula=true;
        UserRate=Last.Speed;WonGuild=Last.Champion;
        SavedDay=Pub.Day;
        OpenBusiness(true);
        UE_LOG(LogGuildTrial,Display,TEXT("Fusion resumed morning day=%d"),Pub.Day);
    }
    void OpenBusiness(bool Restoring=false)
    {
        if(Pub.Day>1 && !Restoring && !FParse::Param(FCommandLine::Get(),TEXT("NightRavenPractice")))
        {
            FMorning Save;
            Save.Keep=Data;Save.Bar=Pub;Save.Speed=UserRate;Save.Champion=WonGuild;
            SaveFailed=!Save.Write();
            if(!SaveFailed)SavedDay=Pub.Day;
            else UE_LOG(LogGuildTrial,Warning,TEXT("Fusion morning save failed day=%d"),Pub.Day);
        }
        Live=Second=Endless=ShowHP=HasChest=HasPantry=true;
        Testing=Building=Shop=Menu=WantReset=EndDay=QuietNight=GotLoot=CrownedToday=false;
        Bag=EBag::Shut;Desk=WalkingTo=EPlace::None;QueueOrder=Job=Lure=PlannedJob=-1;
        ResetCellar();Way.Reset();WorkLeft=0;ImpLeft=MistLeft=0;Position=HostSpot;Facing=-90;
        Pub.Coins()=Data.Gold;Pub.OpenDay();Pub.Go(InnB::EPlace::Shop);
        Pub.DynamicSeating=true;
        Visits.Reset();Visits.SetNum(Pub.Num);
        // The prologue already gave us these damaged pieces. Sell one back
        // immediately rather than giving the player another free weapon.
        if(Pub.Day==1){Pub.Orders[0].Want=InnB::Sword;Pub.Orders[1].Want=InnB::Ale;}
        Pub.Qty[InnB::Slime]=0;
        Pub.Recipe=InnB::Dough;Pub.Blend=InnB::Dizzy;Pub.Powder=Pub.Swirl=0;
        CartPage=0;
        SetBeat(EBeat::Free);ResetRaid();Road=Data.Route();
        if(SaveFailed)Note(TEXT("未能保存今早的进度。仍可继续营业。"),6.);
        UE_LOG(LogGuildTrial,Display,TEXT("Fusion morning day=%d trade=%d raid=%d fame=%d gold=%d"),
            Pub.Day,Pub.Num,Pub.Raiders(),Pub.Fame,Data.Gold);
    }
    void OpenDesk(EPlace D)
    {
        if(Downstairs(D) && Data.Shops.Find(TradeId(D))<0)return;
        if(!Live || WorkLeft>0 || QueueOrder>=0 || WalkingTo!=EPlace::None || Building)return;
        Pub.ClearPanel();CartPage=0;Focus=Profile=-1;NoticeTime=0;
        Desk=D;
        if(D==EPlace::Guest)
        {
            const int I=Seller();
            if(I<0){Desk=EPlace::None;return;}
            Pub.Panel=InnB::EPanel::Guest;Pub.Talking=I;
        }
        if(D==EPlace::Lab)Pub.Panel=InnB::EPanel::Lab;
    }
    void AskFor(EPlace D)
    {
        if(!Live || OnStairs() || WorkLeft>0 || QueueOrder>=0 || Building)return;
        if(D==EPlace::Palace && Planning()){OpenDesk(D);return;}
        if(!Trading() || D==EPlace::None || Fitting)return;
        if(Downstairs(D) && Data.Shops.Find(TradeId(D))<0)
        {
            Note(FString::Printf(TEXT("%s已收回。到后场打开「布置工坊」放回工位。"),Atelier::Label(TradeId(D))));return;
        }
        // Reframing the same worktop must preserve an order placed on the way.
        if(Desk==D && (Workroom(D) || D==EPlace::Guest))return;
        if(D==EPlace::Lab && Pub.Day<3){Note(TEXT("第 3 天解锁炼金。先在后场种一株月光花。"));return;}
        if(D==EPlace::Garden && Pub.Day<2){Note(TEXT("明早就能播种。"));return;}
        if(D==EPlace::Nest && Pub.Day<2){Note(TEXT("明早培育窝就能使用。"));return;}
        CloseDesk();Bag=EBag::Shut;Fitting=false;
        if(Downstairs(D))ChangeFloor(true);
        else if(D==EPlace::Guest || D==EPlace::Dealer)ChangeFloor(false);
        if(D!=EPlace::Board && D!=EPlace::Stock && Downstairs(D)!=Backstage)return;
        if(D==EPlace::Guest || D==EPlace::Board || D==EPlace::Stock){OpenDesk(D);return;}
        const V2 Goal=StopAt(Data,D);
        if((Position-Goal).Size()<35){OpenDesk(D);return;}
        if(Workroom(D))OpenDesk(D);
        Walk(Goal);
        if(Way.Num() && (Way.Last()-Goal).Size()<=35.)WalkingTo=D;
        else {CloseDesk();Note(TEXT("通往工位的路被挡住了。"));}
    }
    void SendOrder(int ProductId)
    {
        const int I=Seller();
        if(I<0 || !Trading() || !Data.Placed[2] || Workshop())return;
        if(Backstage)ChangeFloor(false);
        if(Desk!=EPlace::Guest)OpenDesk(EPlace::Guest);
        if(ProductId>=0 && ProductId<InnB::Count)Pub.Tray=ProductId;
        if(!Pub.CanServe()){Note(TEXT("先看气泡里的订单，再选一份有库存的商品。"));return;}
        Desk=EPlace::None;Walk(HostSpot);
        if(!Way.Num() && (Position-HostSpot).Size()>35.){OpenDesk(EPlace::Guest);return;}
        QueueOrder=I;WorkDuration=.45;WorkLeft=WorkDuration;
    }
    void FinishOrder()
    {
        const int I=QueueOrder;QueueOrder=-1;
        if(I<0 || I>=Pub.Num || I!=Pub.Talking)return;
        auto& Order=Pub.Orders[I];
        Pub.Coins()=Data.Gold;Facing=-90;
        if(!AssignChair(I))
        {
            OpenDesk(EPlace::Guest);Note(TEXT("没有可到达的空位，请稍后再交付。"));return;
        }
        if(!Pub.ServeCounter())
        {
            Visits[I]=FTrip{};
            OpenDesk(EPlace::Guest);
            Note(Order.Exposed?TEXT("药剂被识破，名望 -1。原货还在，重新交付即可。"):TEXT("材料不足，补齐后可以再交付。"),4.5);
            return;
        }
        Data.Gold=Pub.Coins();Desk=EPlace::None;Bell=1;
        Pop(Tavern().Seats[B],FString::Printf(TEXT("+%d 金币"),Pub.PaidPrice),0xffdb75,181);
        UE_LOG(LogGuildTrial,Display,TEXT("Fusion sold day=%d customer=%d item=%d gold=%d fame=%d"),
            Pub.Day,Order.Role,Order.Want,Data.Gold,Pub.Fame);
    }
    bool CanCook(int I)const
    {
        if(I<0 || I>=int(UE_ARRAY_COUNT(MenuBook)))return false;
        const auto& F=MenuBook[I];
        if(F.Output==InnB::Dough && (Pub.Qty[InnB::Dough] || Pub.Baking || Pub.Ripe))return false;
        return Pub.Qty[F.First]>0 && (F.Second<0 || Pub.Qty[F.Second]>0);
    }
    void BeginWork(int I,double Duration)
    {
        if(!Trading() || !MayPlan())return;
        if(Approaching())
        {
            PlannedJob=I;WorkDuration=Duration;
            return; // No inventory mutation until the action completes.
        }
        Job=I;WorkDuration=WorkLeft=Duration;NoticeTime=0;Bell=0;
    }
    void Cook(int I)
    {
        if(!CanCook(I) || MenuBook[I].Site!=Desk)return;
        BeginWork(I,RecipeTime(I));
    }
    void WorkDone()
    {
        const int I=Job;Job=-1;Bell=1;
        if(I>=0 && CanCook(I))
        {
            const auto& R=MenuBook[I];
            --Pub.Qty[R.First];if(R.Second>=0)--Pub.Qty[R.Second];
            const int Made=YieldOf(I);
            if(R.Output==InnB::Slime)++Data.Qty(EItem::Slime);
            else Pub.Qty[R.Output]+=Made;
            Note(FString::Printf(TEXT("%s  +%d"),ItemName(R.Output),Made),2.2);
        }
        else if(I==-2 && Pub.CanLoad())
        {
            --Pub.Qty[InnB::Dough];Pub.Baking=true;
            Note(TEXT("面团开始发酵。明早来这里收 4 份黑面包。"),3.5);
        }
        else if(I==-3 && Pub.Ripe)
        {
            Pub.Ripe=false;Pub.FreshBread=true;Pub.Qty[InnB::Bread]+=4;
            Note(TEXT("新鲜出炉    黑面包 +4"));
        }
        else if(I==-4 && Pub.Ingredients())
        {
            Pub.CompleteBrew();Pub.Task=InnB::ETask::Idle;
            Note(Pub.FineBrew()?TEXT("精制成功，隐蔽 95。已记下配方。"):TEXT("粗制成功，隐蔽 55。交付前留意验货。"));
        }
        if(NoticeTime>0 && !Panel())Pop(Position,Notice,0xffdb78,190);
    }
    void MarketTick(double Dt)
    {
        if(!Trading() || Building || Desk==EPlace::Board)return;
        Pub.Tick(float(Dt));StaffTick(Dt);
        if(OnStairs() || Way.Num())return;
        if(WalkingTo!=EPlace::None)
        {
            const EPlace D=WalkingTo;WalkingTo=EPlace::None;
            Facing=Angle(WorkPoint(Data,D)-Position);
            if(Desk!=D)OpenDesk(D);
            if(PlannedJob!=-1)
            {
                const int Chosen=PlannedJob;
                PlannedJob=-1;
                if(Chosen>=0)Cook(Chosen);
                else if(Chosen==-2 && Pub.CanLoad())BeginWork(-2,1.3);
                else if(Chosen==-3 && Pub.Ripe)BeginWork(-3,.8);
            }
        }
        if(WorkLeft>0)
        {
            WorkLeft=FMath::Max(0.,WorkLeft-Dt);
            if(WorkLeft<=0)
            {
                if(QueueOrder>=0)FinishOrder();else WorkDone();
            }
        }
    }
    void BuyStock(int Id)
    {
        if(!Trading() || Desk!=EPlace::Dealer || Id<0 || Id>=int(UE_ARRAY_COUNT(Cart)))return;
        const auto& Offer=Cart[Id];
        if(Data.Gold<Offer.Price){Note(TEXT("金币不足。可以出售战利品或收成。"));return;}
        Data.Gold-=Offer.Price;Pub.Costs+=Offer.Price;Pub.Qty[Offer.Id]+=Offer.Count;
        Note(FString::Printf(TEXT("买入%s ×%d   −%d 金币"),ItemName(Offer.Id),Offer.Count,Offer.Price));Bell=1;
    }
    void VendorSale(int& Qty,int Price)
    {
        if(Desk!=EPlace::Dealer || Qty<=0)return;
        --Qty;Pub.Revenue+=Price;Data.Gold+=Price;Bell=1;
        Note(FString::Printf(TEXT("游商已收购    +%d 金币"),Price));
    }
    void GrowShop(EDeal Act)
    {
        namespace R=InnB;
        if(!Trading() || WorkLeft>0 || QueueOrder>=0)return;
        Pub.Coins()=Data.Gold;
        switch(Act)
        {
        case EDeal::Talk:if(Desk==EPlace::Guest && Pub.Talking>=0)Pub.Orders[Pub.Talking].Talked=true;break;
        case EDeal::Counterfeit:Pub.Season();break;
        case EDeal::Dizzy:Pub.Dose(R::Dizzy);break;
        case EDeal::Greedy:Pub.Dose(R::Greed);break;
        case EDeal::Serve:SendOrder(-1);break;
        case EDeal::Refuse:
            if(Pub.Day>=4 && Desk==EPlace::Guest && Pub.Talking>=0)
            {
                Pub.Orders[Pub.Talking].Change(R::EVisit::Refused);Pub.Fame=FMath::Max(0,Pub.Fame-1);
                CloseDesk();Note(TEXT("婉拒了这单。名望 −1，晚上的勇者仍会入侵。"));
            }
            break;
        case EDeal::CloseDay:
            if(Pub.Day>=4 && !Pub.AllDone())
            {
                CloseDesk();
                for(int J=0;J<Pub.Num;++J)if(!Pub.Orders[J].Paid)Pub.Orders[J].Change(R::EVisit::Gone);
                Note(TEXT("停止接单。已成交的客人用餐后会自行离开。"));
            }
            break;
        case EDeal::Contract:
            if(Desk==EPlace::Board && Pub.CanContract())
            {
                Pub.DeliverContract();Data.Gold=Pub.Coins();Bell=1;Note(TEXT("工会委托已交付，酬金已入账。"));
            }
            break;
        case EDeal::Load:if(Desk==EPlace::Bench && Pub.CanLoad())BeginWork(-2,1.3);break;
        case EDeal::TakeBread:if(Desk==EPlace::Bench && Pub.Ripe)BeginWork(-3,.8);break;
        case EDeal::SowGrain:if(Desk==EPlace::Garden)Pub.Sow(R::Wheat);break;
        case EDeal::SowFlower:if(Desk==EPlace::Garden)Pub.Sow(R::Bloom);break;
        case EDeal::Harvest:if(Desk==EPlace::Garden){Pub.HarvestPlants();Bell=1;Note(Pub.Notice);}break;
        case EDeal::Grind:case EDeal::Malt:
            if(Desk==EPlace::Garden && Pub.Qty[R::Wheat])
            {
                Pub.ProcessGrain(Act==EDeal::Grind?R::Flour:R::Malt);
                if(Act==EDeal::Grind && Data.Installed(0))
                {Pub.Qty[R::Flour]+=YieldOf(9)-1;Note(FString::Printf(TEXT("面粉 +%d"),YieldOf(9)));}
                else Note(Pub.Notice);
                Bell=1;
            }
            break;
        case EDeal::SellBlade:
            if(Pub.Day>1 || Pub.Sales || Pub.Qty[R::Sword])VendorSale(Pub.Qty[R::WornSword],5);
            break;
        case EDeal::SellMail:VendorSale(Pub.Qty[R::WornCoat],5);break;
        case EDeal::SellStaff:VendorSale(Data.Qty(EItem::Staff),10);break;
        case EDeal::SellWheat:VendorSale(Pub.Qty[R::Wheat],1);break;
        case EDeal::SellFlower:VendorSale(Pub.Qty[R::Bloom],1);break;
        case EDeal::NextPage:++CartPage;break;
        case EDeal::PrevPage:CartPage=FMath::Max(0,CartPage-1);break;
        case EDeal::ChangeBlend:Pub.Blend=Pub.Blend==R::Dizzy?R::Greed:R::Dizzy;break;
        case EDeal::Brew:case EDeal::Copy:
            if(Desk==EPlace::Lab)
            {
                Pub.StartBrew(Act==EDeal::Copy);
                if(Pub.Task==R::ETask::Brew)BeginWork(-4,1.9);
            }
            break;
        case EDeal::Train:
            if(Desk==EPlace::Nest && Pub.Qty[R::Bread] && Pub.SlimeLevel<3)
            {--Pub.Qty[R::Bread];++Pub.SlimeLevel;Note(TEXT("所有史莱姆的攻击力提升了。"));Bell=1;}
            break;
        case EDeal::Call:
            if(Desk==EPlace::Nest && !Pub.CalledImp && Pub.Qty[R::Ale])
            {--Pub.Qty[R::Ale];Pub.CalledImp=true;++Pub.Qty[R::Nail];++Pub.Qty[R::Imp];Note(TEXT("小恶魔加入，获得指甲与伏击机会。"));Bell=1;}
            break;
        case EDeal::Collect:
            if(Desk==EPlace::Nest && !Pub.EarnedGoo)
            {Pub.EarnedGoo=true;Pub.Qty[R::Goo]+=Pub.SlimeLevel;Note(FString::Printf(TEXT("黏液 +%d"),Pub.SlimeLevel));Bell=1;}
            break;
        default:break;
        }
    }
