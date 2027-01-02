    bool DayHit(Charter::ECall Which,int Arg=0,bool OnlyHover=false)
    {
        const int Signal=Charter::Command(Which,Arg);
        for(int J=Hits.Num()-1;J>=0;--J)
        {
            const auto H=Hits[J];
            if(H.Act!=EAct::Guild || H.Param!=Signal)continue;
            const auto Top=At(H.Center());
            if(Top.Act==H.Act && Top.Param==Signal)return Pointer(H.Center(),false,OnlyHover);
        }
        return false;
    }
    // An offscreen Slate window synthesises a move to its origin between
    // frames. Route the held pointer through the widget on every test tick.
    int HeldOffer=-1;
    int LastMeasuredRound=-1;
    void HoldSalePointer()
    {
        if(HeldOffer<0 || Stop)return;
        const double Scheduled=Next;
        DayHit(Charter::ECall::Offer,HeldOffer,true);
        Next=Scheduled;
    }
    int BeforeServe=0,BeforeFruit=0,BeforeAle=0,BeforeBread=0,BeforeBrew=0;
    V2 HostBefore=V2::ZeroVector;
    int FormalLinks=0;
    void PlayCampaign()
    {
        using Q=Charter::ECall;using Pg=Charter::EPage;using It=EItem;
        const bool Quick=Case==TEXT("JourneyCampaign");
        if(Quick && Phase==0)
        {
            // Only this explicitly named replay gets a short fixture. Journey
            // and JourneyNatural enter via the real five-team sandbox exit.
            if(S.Formal()){Phase=90;return;}
            S.PreviewLessonEnd();ResetInput();ResetCam();Phase=89;return;
        }
        if(Phase==89){if(DayHit(Q::Begin))++Phase;return;}
        if(!Require(S.Formal() && S.Chapter() && !S.Testing,TEXT("stage 5 handoff")))return;
        auto& Y=S.Year;const auto& Cx=Y.Date;
        if(SlidingKitchen())return;
        auto To=[&](bool Sent){if(Sent)++Phase;};
        auto Command=[&](Q What,int Arg=0){To(DayHit(What,Arg));};
        auto KeyTap=[&](FKey K){Tap(K);++Phase;};
        switch(Phase)
        {
        case 90:
            if(!Require(Cx.Day==1 && Y.Page==Pg::News && S.Inn() && S.Data.HP==200 &&
                (Quick || (S.Data.Gold==Formal.Gold && S.Data.Souls==Formal.Souls && S.Data.Recipes==Formal.Recipes &&
                    S.Data.Qty(It::Baby)==Formal.Qty(It::Baby))),TEXT("progress transfer")))return;
            if(!Shot(TEXT("60-dawn")))Command(Q::Agree);break;
        case 91:
            if(!Require(Y.Bar.Guests.Num()>=4 && Y.Bar.Guests.Num()<=6 && !Cx.Pending,TEXT("day one guests")))return;
            if(!Shot(TEXT("61-hall")))Command(Q::Board);break;
        case 92:if(!Shot(TEXT("62-board")))Command(Q::Dismiss);break;
        case 93:Command(Q::Visit);break;
        case 94:if(!Shot(TEXT("63-supplies")))Command(Q::Buy,int(It::Apple));break;
        case 95:Command(Q::Buy,int(It::Gelatin));break;
        case 96:if(S.Data.Qty(It::Wheat)<4)DayHit(Q::Buy,int(It::Wheat));else Command(Q::Dismiss);break;
        case 97:HostBefore=S.Position;BeforeAle=S.Data.Qty(It::Ale);BeforeBread=S.Data.Qty(It::Bread);KeyTap(EKeys::B);break;
        case 98:
            if(!Require(S.Backstage && !S.OnStairs(),TEXT("B to workshop")))return;
            if(Shot(TEXT("64-backstage")))return;
            for(auto H:Hits)if(H.Act==EAct::Take && H.Param==0){To(Pointer(H.Center(),true));break;}
            break;
        case 99:To(Click(EAct::Take,1));break;
        case 100:To(Click(EAct::Take,1));break;
        case 101:
            if(!Require(S.Position==HostBefore && S.Data.Qty(It::Bread)==BeforeBread+2 && S.Data.Qty(It::Ale)==BeforeAle+1,
                        TEXT("staples went to the bag without moving the host")))return;
            BeforeFruit=S.Data.Qty(It::FruitBread);Command(Q::Work,0);break;
        case 102:Command(Q::Prepare,0);break;
        case 103:if(!Shot(TEXT("65-cook")))Command(Q::Cook);break;
        case 104:
            if(!Require(S.Data.Qty(It::FruitBread)==BeforeFruit+1,TEXT("fruit bun")))return;
            Command(Q::Dismiss);break;
        case 105:if(!S.Have(It::Baby))Click(EAct::Take,2);else To(Click(EAct::OpenPot));break;
        case 106:BeforeBrew=S.Data.Qty(It::WeakPotion);Command(Q::Prepare,6);break;
        case 107:if(!Shot(TEXT("66-brew")))Command(Q::Cook);break;
        case 108:
            if(!Require(Y.Lab.Jobs[3].Days==1 && S.Data.Qty(It::WeakPotion)==BeforeBrew,TEXT("one-day potion")))return;
            Command(Q::Dismiss);break;
        case 109:KeyTap(EKeys::N);break;
        case 110:if(!Shot(TEXT("67-notebook")))Command(Q::Dismiss);break;
        case 111:KeyTap(EKeys::B);break;
        case 112:
            if(!Require(!S.Backstage && S.Position==HostBefore,TEXT("return to hall")))return;
            Command(Q::Gossip);break;
        case 113:
            if(!Require(Y.Notes.Num()==1,TEXT("gossip recorded")))return;
            To(Pointer(Screen(Charter::GuestAt(S.Data,0),76.)));break;
        case 114:
            if(!Require(Y.Page==Pg::Service && Y.Guest==0 && Y.Menu.Num()>0,TEXT("model click")))return;
            for(It Id:Y.Menu)if(!Require(Y.Bar.Guests[0].Accepts(Id) && S.Have(Id),TEXT("filtered sale list")))return;
            if(Shot(TEXT("68-orders")))return;
            HeldOffer=int(Y.Menu[0]);To(DayHit(Q::Offer,HeldOffer,true));break;
        case 115:
            if(Y.Selected==It::None)return;
            if(!Require(HeldOffer==int(Y.Selected) && Y.LastHover==HeldOffer,TEXT("hover selects the pointed row")))return;
            if(!Require(RealTime-Y.HoverSince>=1.,TEXT("one second hover")))return;
            BeforeServe=S.Data.Gold;
            if(!Shot(TEXT("69-offer")) && DayHit(Q::Serve,int(Y.Selected))){HeldOffer=-1;++Phase;}
            break;
        case 116:
            if(!Require(S.Data.Gold>BeforeServe,TEXT("sale")))return;
            if(Y.Page==Pg::Service)
            {
                if(Y.Selected!=It::None)DayHit(Q::Serve,int(Y.Selected));
                else for(It Id:Y.Menu)if(Id!=It::None){DayHit(Q::Offer,int(Id));break;}
            }
            else ++Phase;
            break;
        case 117:if(!Shot(TEXT("70-reply")))Command(Q::Sign);break;
        case 118:
            if(!Require(Cx.Closed && !Cx.StoodDown && Y.Lab.Jobs[3].Days==1,TEXT("one side must not tick production")))return;
            if(!Shot(TEXT("71-closed")))Command(Q::Sign);break;
        case 119:
            if(!Require(!Cx.Closed && Cx.Day==1,TEXT("undo closing")))return;
            Command(Q::Sign);break;
        case 120:Command(Q::Switch);break;
        case 121:
            if(!Require(!S.Inn() && !Y.InBattle(),TEXT("switch before combat")))return;
            if(Court::Linear() && FormalLinks<6)
            {
                switch(FormalLinks++)
                {
                case 0:if(!Require(S.CanWire() && Click(EAct::InspectCell,Court::EditDoors),TEXT("campaign connection control")))return;break;
                case 1:if(!Require(S.Wiring && Pointer(Screen(Court::Core(NewTrap))),TEXT("campaign click inner hall")))return;break;
                case 2:if(!Require(S.WireFrom==NewTrap && Pointer(Screen(Court::Core(Dais))),TEXT("campaign select last link")))return;break;
                case 3:
                    if(!Require(S.Data.Joined(NewTrap,Dais) && S.Road.Num()>=5 && S.WireFrom<0,TEXT("cannot sever the last royal route")))return;
                    Shot(TEXT("72a-only-road"));break;
                case 4:Pointer(Screen(Court::Core(OldTrap)),true);break;
                case 5:if(!Require(!S.Wiring && !S.Modal(),TEXT("right click leaves campaign edit")))return;break;
                }
                return;
            }
            if(!Shot(TEXT("72-keep")))Command(Q::Visit,3);break;
        case 122:if(!Shot(TEXT("73-shop")))Command(Q::Buy,int(It::Gargoyle));break;
        case 123:Command(Q::ShopPage,1);break;
        case 124:Command(Q::Buy,int(It::Bomb));break;
        case 125:Command(Q::Dismiss);break;
        case 126:Command(Q::Category,1);break;
        case 127:To(DragOver(It::Gargoyle,Screen(Cell(4))));break;
        case 128:
            if(!Require(Y.Rooms[4].Base==It::Gargoyle && S.Have(It::Bomb),TEXT("room drag")))return;
            if(!Shot(TEXT("74-built")))Command(Q::Sign);break;
        case 129:
            if(!Require(Y.Page==Pg::Night && S.Data.Qty(It::WeakPotion)==BeforeBrew+1 && !Y.Lab.Jobs[3].Days,
                TEXT("finish job overnight")))return;
            if(!Shot(TEXT("75-night")))
            {
                // Reproduce either visitor and the following two assaults.
                // This input belongs to the automation driver, never to play.
                int32 ReplaySeed=0;
                if(Court::Linear() && FParse::Value(FCommandLine::Get(),TEXT("CourtDayTwoSeed="),ReplaySeed))
                {
                    S.Year.Rng.Initialize(ReplaySeed);
                    UE_LOG(LogGuildTrial,Display,TEXT("Campaign replay | before day 2 seed=%d"),ReplaySeed);
                }
                Command(Q::EndDay);
            }
            break;
        case 130:
            if(!Require(Cx.Day==2 && S.Inn() && Y.Page==Pg::News,TEXT("next dawn")))return;
            if(!Shot(TEXT("76-trader")))Command(Q::Agree);break;
        case 131:if(!Shot(TEXT("77-visitors")))Command(Q::Visit,Cx.Today==Charter::EEvent::Pedlar?1:2);break;
        case 132:if(!Shot(TEXT("78-merchant")))Command(Q::Dismiss);break;
        case 133:Command(Q::Sign);break;
        case 134:Command(Q::Switch);break;
        case 135:Command(Q::Sign);break;
        case 136:Command(Q::EndDay);break;
        case 137:if(!Shot(TEXT("79-raid")))Command(Q::Agree);break;
        case 138:
            if(!Require(Cx.Day==3 && Cx.Raid() && !Y.InBattle() && S.Inn(),TEXT("raid must wait")))return;
            if(!Shot(TEXT("80-reminder")))Command(Q::Switch);break;
        case 139:Command(Q::Sign);break;
        case 140:
            if(!Require(Cx.Raid() && !Cx.StoodDown && !Y.War.Active,TEXT("raid cannot be skipped")))return;
            if(!Shot(TEXT("81-guard")))Command(Q::Muster);break;
        case 141:if(!Shot(TEXT("82-muster")))Command(Q::Engage);break;
        case 142:
            if(!Require(!S.CanWire() && !S.Wiring && Y.InBattle() && Y.War.Waves==1 && Y.War.Living(true)==3,TEXT("first wave")))return;
            if(!Shot(TEXT("83-ready")))To(DragOver(It::Bomb,Screen(Cell(Gate))));break;
        case 143:
            if(!Require(!S.Have(It::Bomb) && Y.War.Rounds==0,TEXT("free active item")))return;
            Command(Q::Order,0);break;
        case 144:To(Pointer(Screen(Cell(Gate))));break;
        case 145:
            if(!Require(Y.War.Zones[Gate].Sand && Y.War.Cooling[0],TEXT("sand cast")))return;
            if(!Shot(TEXT("84-dust")))Command(Q::Next);break;
        case 146:
            if(!Require(Y.War.Rounds==1,TEXT("step advances once")))return;
            To(Click(EAct::Pause));break;
        case 147:
            if(!Require(!S.Speed && Y.War.Rounds==1,TEXT("pause during animation")))return;
            if(!Shot(TEXT("85-pause")))To(Click(EAct::Triple));break;
        case 148:Command(Q::Auto);break;
        case 149:case 160:
        {
            const bool Large=Cx.Day==5;
            if(Y.InBattle())
            {
                // A large raid can legitimately take longer than the idle
                // watchdog. Require another resolved turn, not an animated frame.
                if(Court::Active() && S.Speed>0 && LastMeasuredRound!=Y.War.Rounds)
                {
                    LastMeasuredRound=Y.War.Rounds;
                    ProgressAt=Elapsed;
                }
                if(Y.War.Rounds>4 && Shot(Large?TEXT("90-battle"):TEXT("86-motion")))return;
                if(Y.War.Waves>=2)Shot(Large?TEXT("90b-assault"):TEXT("86b-assault"));
                return;
            }
            if(!Require(Y.Page==Pg::Win && Y.Wins==(Large?2:1) && Y.War.Waves==(Large?3:2) && !Cx.Raid(),
                        TEXT("settlement of all waves")))return;
            if(!Shot(Large?TEXT("91-milestone"):TEXT("87-loot")))Command(Q::Proceed);break;
        }
        case 150:Command(Q::Sign);break;
        case 151:Command(Q::Switch);break;
        case 152:Command(Q::Sign);break;
        case 153:Command(Q::EndDay);break;
        case 154:
            if(!Require(Cx.Day==4,TEXT("rest day")))return;
            Command(Q::Agree);break;
        case 155:if(S.Inn() && !Cx.Closed)DayHit(Q::Sign);else Command(Q::Switch);break;
        case 156:
            // Spend real rewards from the first raid. Use both shelves and
            // check that the second day of preparation cannot reroll the units.
            if(Y.Page==Pg::Night)Command(Q::EndDay);
            else if(!S.Have(It::Goblins) && DayHit(Q::Visit,3))Phase=170;
            else if(S.Have(It::Goblins) && S.Have(It::Bomb))DayHit(Q::Sign);
            break;
        case 170:Command(Q::ShopPage,1);break;
        case 171:Command(Q::Buy,int(It::Goblins));break;
        case 172:Command(Q::Buy,int(It::Bomb));break;
        case 173:if(DayHit(Q::Dismiss))Phase=156;break;
        case 157:
            if(!Require(Cx.Day==5 && !Cx.Special,TEXT("milestone day")))return;
            if(!Shot(TEXT("88-lock")))Command(Q::Agree);break;
        case 158:
            if(S.Inn())DayHit(Q::Switch);
            else if(Y.Page!=Pg::Muster)DayHit(Q::Muster);
            else if(!Shot(TEXT("89-size")))Command(Q::Engage);
            break;
        case 159:
            if(S.Speed!=3)Click(EAct::Triple);
            else if(DragOver(It::Bomb,Screen(Cell(Gate))))Phase=175;
            break;
        case 175:Command(Q::Shelf,int(Charter::EShelf::Allies));break;
        case 176:To(DragOver(It::Goblins,Screen(Cell(4))));break;
        case 177:
            if(!Require(Y.War.GroupsAt(4)==1 && !S.Have(It::Bomb) && !Y.War.Rounds,TEXT("milestone supplies acquired and used")))return;
            if(!Shot(TEXT("89b-goblins")) && DayHit(Q::Auto))Phase=160;
            break;
        case 161:
            if(!Require(Y.CanUse(2) && Y.CanUse(1),TEXT("learned both spells")))return;
            if(Y.Page==Pg::Night)Command(Q::EndDay);
            else if(S.Inn() || !Cx.StoodDown)DayHit(Q::Sign);
            else DayHit(Q::Switch);
            break;
        case 162:
            if(!Require(Cx.Day==6 && Y.Page==Pg::News,TEXT("second cycle")))return;
            if(Shot(TEXT("92-cycle")))return;
            if(Quick){End(true,TEXT("short fixture, formal hall, work, trade, defence, five-day cycle"));return;}
            if(Cx.Special)Command(Q::Decline);else Command(Q::Agree);
            break;
        case 163:Command(Q::Review);break;
        case 164:if(Click(EAct::Restart))Phase=84;break;
        default:break;
        }
    }
