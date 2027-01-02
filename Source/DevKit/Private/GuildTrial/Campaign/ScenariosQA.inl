    // Deliberately fixed event slots. The main replay never needs to force
    // random encounters; this one exercises every branch with known stock.
    int CourtyardCuts=0;
    void CampaignScenarios()
    {
        using Q=Charter::ECall;using It=EItem;using Event=Charter::EEvent;using Pg=Charter::EPage;
        auto& Y=S.Year;
        auto& W=Y.War;
        // The old shortcut at save ID 1 is now a western branch. Test
        // knockback across the real south door of the first bridge turn.
        const int FirstTurn=Court::Active()?4:1,Hatchery=Court::Active()?1:4;
        if(Court::Active() && Phase==98 && W.Active && W.Rounds!=LastMeasuredRound)
        {ProgressAt=Elapsed;LastMeasuredRound=W.Rounds;}
        // Check repeated render-state recreation while a meal and a workshop
        // order are in progress. Do not add any pause to real player input.
        if(Phase==52 && Court::Linear() && FParse::Param(FCommandLine::Get(),TEXT("CourtCutTest")))
        {
            if(!Require(S.Inn()==((CourtyardCuts&1)==0) && Y.Lab.Jobs[2].Amount==2,
                TEXT("switch did not restore the expected room and queue")))return;
            if(CourtyardCuts<24)
            {
                static constexpr double Dwell[]={.2,.53,.8,.29,.42,1.05};
                Tap(EKeys::Tab);Next=Elapsed+Dwell[CourtyardCuts%UE_ARRAY_COUNT(Dwell)];++CourtyardCuts;return;
            }
            UE_LOG(LogGuildTrial,Display,TEXT("Masonry transitions | %d toggles, inn and work preserved"),CourtyardCuts);
        }
        auto StepBy=[&](bool Sent){if(Sent)++Phase;};
        auto HitButton=[&](Q Op,int Arg=0){StepBy(DayHit(Op,Arg));};
        auto KeyTap=[&](FKey K){Tap(K);++Phase;};
        auto DragTo=[&](It Id,int J){StepBy(DragOver(Id,Screen(Cell(J))));};
        auto Today=[&](int Day,Event Picked)
        {
            if(!S.Inn())S.ChangeSide();
            Y.Date.Day=Day-1;S.NewDawn();
            Y.Date.Special=true;Y.Date.Today=Y.Date.Extra=Picked;
            ResetCam();CheckFloor();++Phase;
        };
        if(SlidingKitchen())return;
        switch(Phase)
        {
        case 0:
            S.PreviewLessonEnd();S.BeginSeason();
            while(Y.Bar.Guests.Num()<6)Y.Bar.Guests.AddDefaulted();
            for(auto& G:Y.Bar.Guests)G.Wants=G.Remaining=Charter::Thirsty;
            HostBefore=S.Position;Phase=200;break;
        case 200:HitButton(Q::Agree);break;
        case 201:
            if(Shot(TEXT("00a-six-guests")))return;
            KeyEvent(EKeys::E,IE_Pressed);KeyEvent(EKeys::D,IE_Pressed);Next=Elapsed+.27;++Phase;break;
        case 202:
            KeyEvent(EKeys::E,IE_Released);KeyEvent(EKeys::D,IE_Released);
            if(!Require(FMath::Abs(Yaw)>1. && Pan.Size()>4. && HostBefore.Equals(S.Position,1.),TEXT("formal D and E camera only")))return;
            ++Phase;break;
        case 203:
            if(Shot(TEXT("00b-rotated")))return;
            for(int J=0;J<6;++J)
            {
                const auto Body=At(Screen(Charter::GuestAt(S.Data,J),70.));
                if(!Require(Body.Act==EAct::Guild && Body.Param==Charter::Command(Q::Talk,J),TEXT("rotated target under each guest")))return;
            }
            StepBy(Pointer(Screen(Charter::GuestAt(S.Data,4),70.)));break;
        case 204:
            if(!Require(Y.Guest==4 && Y.Menu.Num()==1 && Y.Menu[0]==It::Ale,TEXT("only valid drink")))return;
            HeldOffer=int(It::Ale);
            StepBy(DayHit(Q::Offer,HeldOffer,true));break;
        case 205:
            if(Y.Selected!=It::Ale)return;
            if(!Require(RealTime-Y.HoverSince>=1. && Y.LastHover==HeldOffer,TEXT("stable one-item hover")))return;
            if(!Shot(TEXT("00c-one-drink")) && DayHit(Q::Serve,HeldOffer)){HeldOffer=-1;++Phase;}
            break;
        case 206:
            if(!Require(Y.Bar.Waiting()==5 && Y.Page==Pg::Closed,TEXT("single drink served")))return;
            KeyTap(EKeys::Home);break;
        case 207:
            if(!Require(FMath::Abs(Yaw)<1. && HostBefore.Equals(S.Position,1.),TEXT("formal Home")))return;
            KeyEvent(EKeys::Q,IE_Pressed);KeyEvent(EKeys::A,IE_Pressed);Next=Elapsed+.25;++Phase;break;
        case 208:
            KeyEvent(EKeys::Q,IE_Released);KeyEvent(EKeys::A,IE_Released);
            if(!Require(Yaw<0. && Pan.Size()>4.,TEXT("formal A and Q")))return;
            KeyTap(EKeys::Home);break;
        case 209:StepBy(Click(EAct::Build));break;
        case 210:StepBy(Pointer(Screen(Tavern().Tables[2],73.)));break;
        case 211:StepBy(Click(EAct::Remove));break;
        case 212:
            if(!Require(!S.Data.Placed[2] && S.Have(It::Counter) && Y.Shelf==Charter::EShelf::Special,TEXT("furniture in formal storage")))return;
            if(Shot(TEXT("00d-counter")))return;
            StepBy(DragOver(It::Counter,Screen(Tavern().Tables[2])));break;
        case 213:
            if(!Require(S.Data.Placed[2] && !S.Have(It::Counter),TEXT("restore counter after handoff")))return;
            StepBy(Click(EAct::Build));break;
        case 214:
            Y.Rng.Initialize(8877);Phase=0;
            S.Data.Gold=316;S.Data.Souls=40;
            for(int J=0;J<Stock;++J)if(Charter::Contraband(It(J)))S.Data.Goods[J]=5;
            S.Data.Qty(It::Baby)=6;S.Data.Qty(It::Heavy)=1;S.Data.Qty(It::Shield)=1;S.Data.Qty(It::BadShield)=1;
            Today(7,Event::Wreck);break;
        case 1:if(!Shot(TEXT("01-special")))HitButton(Q::Hold);break;
        case 2:if(!Shot(TEXT("02-held")))HitButton(Q::Talk);break;
        case 3:
            if(!Require(Y.Date.Held && Y.Page==Pg::Closed && S.Notice==TEXT("请先决定今日事件"),TEXT("freeze on contact")))return;
            if(!Shot(TEXT("03-readonly")))KeyTap(EKeys::B);break;
        case 4:HitButton(Q::Work);break;
        case 5:HitButton(Q::Pick,int(It::Bread));break;
        case 6:
            if(!Require(!Y.Lab.Num[0] && S.Notice==TEXT("请先决定今日事件"),TEXT("frozen stock")))return;
            if(!Shot(TEXT("04-locked-work")))HitButton(Q::Dismiss);break;
        case 7:KeyTap(EKeys::G);break;
        case 8:HitButton(Q::Agree);break;
        case 9:if(!Shot(TEXT("05-route")))HitButton(Q::Salvage,1);break;
        case 10:HitButton(Q::Salvage,4);break;
        case 11:HitButton(Q::Salvage,6);break;
        case 12:if(!Shot(TEXT("06-risk")))HitButton(Q::Salvage,9);break;
        case 13:
            if(!Require(Y.Date.Resolved && Y.Roadside.Last==10 && Y.Suspicion==15,TEXT("ledger and high risk")))return;
            if(!Shot(TEXT("07-exit")))HitButton(Q::Resolve);break;
        case 14:Today(6,Event::Search);break;
        case 15:HitButton(Q::Agree);break;
        case 16:if(!Shot(TEXT("08-patrol")))HitButton(Q::Search,1);break;
        case 17:HitButton(Q::Conceal,int(It::Bomb));break;
        case 18:HitButton(Q::Hide,Y.Patrol.Draw[0]);break;
        case 19:if(!Shot(TEXT("09-conceal")))HitButton(Q::FinishSearch);break;
        case 20:
            if(!Require(Y.Page==Pg::Board && !S.Have(It::Bomb) && Y.Suspicion==25,TEXT("patrol penalty")))return;
            if(!Shot(TEXT("10-fine")))HitButton(Q::Dismiss);break;
        case 21:Today(9,Event::Sale);break;
        case 22:HitButton(Q::Agree);break;
        case 23:HitButton(Q::Visit,2);break;
        case 24:if(!Shot(TEXT("11-clearance")))HitButton(Q::Buy,int(It::Bomb));break;
        case 25:HitButton(Q::ShopSide,1);break;
        case 26:if(!Shot(TEXT("12-contraband")))HitButton(Q::Dismiss);break;
        case 27:KeyTap(EKeys::B);break;
        case 28:HitButton(Q::Work,1);break;
        case 29:HitButton(Q::Pick,int(It::Bomb));break;
        case 30:HitButton(Q::Pick,int(It::Ale));break;
        case 31:if(!Shot(TEXT("13-infusion")))HitButton(Q::Cook);break;
        case 32:if(!Shot(TEXT("14-discovery")))HitButton(Q::Dismiss);break;
        case 33:KeyTap(EKeys::N);break;
        case 34:HitButton(Q::Section,1);break;
        case 35:if(!Shot(TEXT("15-locked-dishes")))HitButton(Q::Section,2);break;
        case 36:if(!Shot(TEXT("16-unlocked-drink")))HitButton(Q::Dismiss);break;
        case 37:HitButton(Q::Work,3);break;
        case 38:HitButton(Q::SelectGear,int(It::BadPlate));break;
        case 39:if(!Shot(TEXT("17-repair")))HitButton(Q::Process,1);break;
        case 40:HitButton(Q::SelectGear,int(It::Heavy));break;
        case 41:HitButton(Q::Process,0);break;
        case 42:if(!Shot(TEXT("18-two-orders")))HitButton(Q::Dismiss);break;
        case 43:HitButton(Q::Work,4);break;
        case 44:HitButton(Q::SelectGear,int(It::Shield));break;
        case 45:HitButton(Q::Process,2);break;
        case 46:HitButton(Q::SelectGear,int(It::BadShield));break;
        case 47:HitButton(Q::Process,2);break;
        case 48:
            if(!Require(Y.Lab.Jobs[2].Amount==2,TEXT("stack to furnace")))return;
            if(!Shot(TEXT("19-furnace")))HitButton(Q::Dismiss);break;
        case 49:KeyTap(EKeys::Tab);break;
        case 50:
            if(!Require(!S.Inn(),TEXT("keyboard side switch")))return;
            HitButton(Q::Sign);break;
        case 51:HitButton(Q::Switch);break;
        case 52:HitButton(Q::Sign);break;
        case 53:if(!Shot(TEXT("20-night")))HitButton(Q::EndDay);break;
        case 54:
            if(!Require(S.Data.Qty(It::Ingot)==2 && Y.Lab.Jobs[1].Days==1,TEXT("real night input")))return;
            HitButton(Q::Agree);break;
        case 55:
            S.Data.Qty(It::Goblins)=S.Data.Qty(It::Knight)=S.Data.Qty(It::Nest)=S.Data.Qty(It::Cage)=1;
            S.Data.Qty(It::Holy)=2;S.Data.Qty(It::Smoke)=S.Data.Qty(It::Acid)=1;
            Y.Wins=2;Y.Milestones=1;Today(8,Event::Alchemists);break;
        case 56:HitButton(Q::Agree);break;
        case 57:HitButton(Q::Switch);break;
        case 58:StepBy(Pointer(Screen(Cell(1))));break;
        case 59:if(!Shot(TEXT("21-repair-room")))HitButton(Q::Fix,1);break;
        case 60:DragTo(It::Axe,FirstTurn);break;
        case 61:HitButton(Q::Shelf,int(Charter::EShelf::Addition));break;
        case 62:DragTo(It::Log,FirstTurn);break;
        case 63:if(!Shot(TEXT("22-direction")))HitButton(Q::Orient,Court::Active()?1:2);break;
        case 64:HitButton(Q::Collect,FirstTurn);break;
        case 65:if(!Shot(TEXT("23-clear-warning")))HitButton(Q::Dismiss);break;
        case 66:HitButton(Q::CancelAim);break;
        case 67:HitButton(Q::Shelf,int(Charter::EShelf::Base));break;
        case 68:DragTo(It::Nest,Hatchery);break;
        case 69:HitButton(Q::Shelf,int(Charter::EShelf::Addition));break;
        case 70:DragTo(It::Rocks,Hatchery);break;
        case 71:HitButton(Q::CancelAim);break;
        case 72:StepBy(Pointer(Screen(Cell(8))));break;
        case 73:HitButton(Q::Fix,8);break;
        case 74:HitButton(Q::Shelf,int(Charter::EShelf::Base));break;
        case 75:
            if(Court::Active())
            {
                const auto Target=Screen(Cell(8));
                if(!Require(CellAt(Plane(Target))==8 && At(Target).Act==EAct::Nothing &&
                    Y.CanDrop(S.Data,It::Cage,8),TEXT("blocked south aisle in beast court")))return;
            }
            DragTo(It::Cage,8);break;
        case 76:HitButton(Q::CancelAim);break;
        case 77:
            if(!Require(Y.Rooms[8].Base==It::Cage && Y.Rooms[Hatchery].Extra==It::Rocks && Y.Rooms[FirstTurn].Extra==It::Log,
                        TEXT("accessories and cage")))return;
            if(!Shot(TEXT("24-built")))HitButton(Q::Muster);break;
        case 78:HitButton(Q::Engage);break;
        case 79:DragTo(It::Smoke,Gate);break;
        case 80:DragTo(It::Acid,Gate);break;
        case 81:HitButton(Q::Order,1);break;
        case 82:StepBy(Pointer(Screen(Cell(Gate))));break;
        case 83:
            if(!Shot(TEXT("25-claw")))HitButton(Q::Unit,2);
            break;
        case 84:DragTo(It::Holy,Gate);break;
        case 85:if(!Shot(TEXT("26-holy")))HitButton(Q::Unit,2);break;
        case 86:HitButton(Q::Shelf,int(Charter::EShelf::Allies));break;
        case 87:DragTo(It::Goblins,OldTrap);break;
        case 88:DragTo(It::Knight,OldTrap);break;
        case 89:
            if(!Require(W.GroupsAt(OldTrap)==2 && W.Zones[Gate].Smoke && W.Zones[Gate].Acid &&
                S.Data.Qty(It::Holy)==1 && W.Units[2].Curse==0,TEXT("real battle items")))return;
            if(!Shot(TEXT("27-aid")))HitButton(Q::Next);break;
        case 90:if(W.Rounds<4)DayHit(Q::Next);else ++Phase;break;
        case 91:
            if(W.Anim>0.)return;
            if(!Require(W.Living(true,FirstTurn)>0,TEXT("wave reaches the armed turn")))return;
            if(!Shot(TEXT("28-contact")))HitButton(Q::Trigger,FirstTurn);break;
        case 92:if(!Shot(TEXT("29-knock")))HitButton(Q::Order,2);break;
        case 93:StepBy(Pointer(Screen(Cell(FirstTurn))));break;
        case 94:
            if(!Require(!Y.Rooms[FirstTurn].Used && W.Spent==1,TEXT("refresh a room")))return;
            HitButton(Q::Log);break;
        case 95:if(!Shot(TEXT("30-log")))HitButton(Q::Dismiss);break;
        case 96:StepBy(Click(EAct::Triple));break;
        case 97:HitButton(Q::Auto);break;
        case 98:
            if(W.Active)return;
            if(!Require(Y.Page==Pg::Win && W.Kills==7,TEXT("chemist event cleared")))return;
            if(!Shot(TEXT("31-alchemist")))HitButton(Q::Proceed);break;
        case 99:
            Y.Suspicion=201;S.Data.HP=12;Today(11,Event::Search);break;
        case 100:HitButton(Q::Agree);break;
        case 101:HitButton(Q::Switch);break;
        case 102:
            if(!Require(Y.Date.Escalated && Y.Date.Today==Event::Siege,TEXT("forced siege")))return;
            HitButton(Q::Muster);break;
        case 103:HitButton(Q::Engage);break;
        case 104:DragTo(It::Holy,Dais);break;
        case 105:HitButton(Q::Unit,0);break;
        case 106:
            if(!Require(Y.Page==Pg::Defeat && S.Data.HP==0,TEXT("direct defeat")))return;
            if(!Shot(TEXT("32-defeat")))End(true,TEXT("special events, forge, construction, live inputs, alchemists and defeat"));
            break;
        default:break;
        }
    }
