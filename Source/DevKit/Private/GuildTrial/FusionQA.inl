    #include "GuildTrial/AnnexQA.inl"
    #include "GuildTrial/WorkshopQA.inl"
    int WeekFame=0,WeekBread=0,CameraPass=0;
    #include "GuildTrial/Campaign/ScenariosQA.inl"
    void FusionTest()
    {
        if(Case==TEXT("JourneyScenarios")){CampaignScenarios();return;}
        if(Case==TEXT("JourneyCampaign")){PlayCampaign();return;}
        using E=EAct;using K=EDeal;using D=EPlace;
        if(!S.Live && S.Beat==EBeat::Book && Case==TEXT("Defence"))
        {
            if(!Require(S.SavedDay==3 && bAwaitPlayer,TEXT("third morning saved")))return;
            if(Click(E::Guild,int(K::Continue)))Phase=90;
            return;
        }
        if(!S.Live && S.Beat==EBeat::Book && Phase==122)
        {
            if(!Require(S.SavedDay==8 && bAwaitPlayer,TEXT("resume choice")))return;
            if(!Shot(TEXT("79-saved")) && Click(E::Guild,int(K::Continue)))++Phase;
            return;
        }
        if(!S.Live && S.Beat==EBeat::Book && Case.StartsWith(TEXT("Resume")))
        {
            const int Want=FCString::Atoi(*Case.RightChop(6));
            if(!Require(S.SavedDay==Want && bAwaitPlayer,TEXT("startup checkpoint selection")))return;
            Click(E::Guild,int(K::Continue));return;
        }
        if(!S.Live && S.Beat==EBeat::Book && Case!=TEXT("Fusion"))
        {
            if(!Shot(TEXT("00-pickup")))Click(E::Guild,int(K::StartInn));
            return;
        }
        if(!S.Live){RunStory();return;}
        if(Case==TEXT("Workrooms")){ExerciseWorkrooms();return;}
        if(Case==TEXT("Builder")){ExerciseBuilder();return;}
        if(Case==TEXT("Counter") && S.Approaching() && Phase==13)
        {
            if(!Require(S.Desk==D::Smithy && S.Pub.Qty[InnB::WornSword]==1 && S.Pub.Qty[InnB::Sword]==0,
                TEXT("early workshop resources")))return;
            if(S.PlannedJob==-1)
            {
                if(!Shot(TEXT("44-forge")))Click(E::ProductSlot,3);
                return;
            }
            if(!Require(S.PlannedJob==3 && S.WorkLeft<=0,TEXT("queued work began before arrival")))return;
            if(!Shot(TEXT("44-queued")))++Phase;
            return;
        }
        if(S.Beat==EBeat::Crossing || S.Age<.25)return;
        if(S.Workshop() && !(Case==TEXT("Counter") && Phase==10 && AnnexStep>=25 && AnnexStep<=29))return;
        const bool Moved=Case==TEXT("Resume3Layout");
        const bool Production=Moved || Case==TEXT("Resume3");
        if(Production && Phase>=200){VerifySupplies();return;}
        if(Case.StartsWith(TEXT("Resume")))
        {
            const int Want=FCString::Atoi(*Case.RightChop(6));
            const bool SecondDawn=Want==2;
            if(!Require(S.Trading() && S.Pub.Day==Want && S.Pub.Sales==0 && S.Pub.Guild.Contracts==(SecondDawn?0:1) &&
                S.Pub.Guild.Wins==Want-1 && S.Pub.Num==(SecondDawn?4:3) && S.Pub.Ripe==SecondDawn &&
                S.Pub.Fame==(SecondDawn?4:9) && S.Data.Gold==(SecondDawn?23:71) &&
                S.Data.Open(1) && S.Pub.Guild.RichReturns==1 && !S.SaveFailed,TEXT("reconstructed dawn")))return;
            const bool Old=Case==TEXT("Resume3Legacy");
            if(!Require(S.Data.WingMask==(Old?0:3) && S.Data.DeviceMask==(Old?0:1) && Dining::Seats(S.Data)==(Old?14:26),TEXT("incorrect saved wings")))return;
            const auto& Rooms=S.Data.Shops;
            if(!Require(Rooms.Sound(S.Data.DeviceMask) && Rooms.Find(0)==(Moved?3:0) && Rooms.Find(4)==(Old?-1:Moved?3:0) &&
                Rooms.Find(3)==(Moved?0:3) && Rooms.Find(1)==(Moved?-1:1) && Rooms.Sites[1].Open!=Moved,
                TEXT("restored workshop layout differs from saved slots")))return;
            if(Shot(TEXT("restored")))return;
            if(Production)Phase=200;
            else End(true,TEXT("morning recovered after relaunch"));
            return;
        }
        if(Phase<10)Phase=10;
        const auto& V=S.Pub;
        auto Move=[&](bool Success){if(Success)++Phase;};
        auto Button=[&](K Act){Move(Click(E::Guild,int(Act)));};
        auto ClosePanel=[&](){Button(K::Close);};
        auto Product=[&](int Id){Move(Click(E::ProductSlot,Id));};
        auto Meal=[&](int Id){Move(Click(E::Meal,Id));};
        auto Target=[&](int I){Move(Pointer(Screen(Cell(I),10)));};
        auto Guard=[&](bool Valid,const TCHAR* Info){return Require(Valid,Info);};
        switch(Phase)
        {
        case 10:
            if(!Guard(V.Day==1 && S.Data.Gold==22 && V.Qty[InnB::WornSword]==1 && V.Qty[InnB::WornCoat]==1 &&
                S.Data.Rooms[OldTrap]==ERoom::Slime && S.Data.Rooms[NewTrap]==ERoom::Fire,TEXT("tutorial transfer")))return;
            if(S.Seller()<0 || Shot(TEXT("41-guild")))return;
            if(CameraPass==0)
            {
                KeyEvent(EKeys::Q,IE_Pressed);KeyEvent(EKeys::D,IE_Pressed);
                Next=Elapsed+.34;++CameraPass;return;
            }
            if(CameraPass==1)
            {
                KeyEvent(EKeys::Q,IE_Released);KeyEvent(EKeys::D,IE_Released);
                if(!Guard(Yaw<-5 && Pan.X>4.,TEXT("tavern pan or rotation")))return;
                Shot(TEXT("41-camera"));++CameraPass;return;
            }
            if(CameraPass==2){Tap(EKeys::Home);++CameraPass;return;}
            if(!ExerciseAnnex())return;
            if(!Guard(Pan.IsNearlyZero() && FMath::IsNearlyZero(Yaw),TEXT("camera did not reset")))return;
            Move(Pointer(Screen(FRun::GuestPosition({0,141}),100),true));break;
        case 11:
            if(!Guard(S.Desk==D::Guest && V.Talking==0,TEXT("right click order")))return;
            if(!Shot(TEXT("42-missing")))Button(K::Talk);break;
        case 12:if(!Shot(TEXT("43-memory")))Button(K::Smithy);break;
        case 13:
            if(!Guard(Case!=TEXT("Counter"),TEXT("walk-up selection was bypassed")))return;
            if(!Shot(TEXT("44-forge")))Product(3);break;
        case 14:
            if(!Guard(V.Qty[InnB::Sword]==1 && !V.Qty[InnB::WornSword],TEXT("repair materials")))return;
            Button(K::Order);break;
        case 15:if(!Shot(TEXT("45-tray")))Meal(InnB::Sword);break;
        case 16:if(!Shot(TEXT("46-selected")))Button(K::Serve);break;
        case 17:
            if(!Guard(V.Sales==1 && S.Data.Gold==30 && V.Fame==1 && V.Qty[InnB::Sword]==0,TEXT("delivery not atomic")))return;
            if(Shot(TEXT("47-sale")))Tap(EKeys::Three);else if(S.Speed==3 && S.Seller()==1)Button(K::Order);
            break;
        case 18:
        {
            if(!Guard(V.Talking==1,TEXT("second order")))return;
            const auto To=Screen(FRun::GuestPosition({0,141}),104);
            Move(Click(E::Meal,InnB::Ale,&To));break;
        }
        case 19:
            if(Case==TEXT("Counter"))
            {
                if(!Guard(S.Visits.Num()>=2 && S.Visits[0].Slot>=12 && S.Visits[1].Slot>=12 &&
                    S.Visits[0].Slot!=S.Visits[1].Slot,TEXT("side seating assignment")))return;
                if(S.SeatedCount()==0 || Shot(TEXT("47-dining")))return;
            }
            if(!Guard(S.Data.Gold==34 && V.Sales==2 && V.Fame==2,TEXT("drag sale")))return;
            Button(K::Bench);break;
        case 20:if(!Shot(TEXT("48-bench")))Product(0);break;
        case 21:
            if(Guard(S.Desk==D::Bench && V.Qty[InnB::Dough]==1,TEXT("knead at the bakery")))++Phase;break;
        case 22:if(!Shot(TEXT("49-ferment")))Button(K::Load);break;
        case 23:
            if(!Guard(V.Baking && !V.Qty[InnB::Dough],TEXT("dough was duplicated")))return;
            ClosePanel();break;
        case 24:if(S.DoneForDay())Button(K::OpenCastle);break;
        case 25:
            if(!S.Planning())return;
            if(!Shot(TEXT("50-planning")))Target(1);break;
        case 26:if(!Shot(TEXT("51-fix")))Move(Click(E::Repair));break;
        case 27:
            if(!Guard(S.Data.Gold==24 && S.Data.Open(1),TEXT("repair charged once")))return;
            Target(4);break;
        case 28:Button(K::Pin);break;
        case 29:
            if(!Guard(S.Lure==4 && S.Road.Num()>=4 && S.Road[1]==4 && S.Data.Gold==23,TEXT("gold reroute")))return;
            Move(DragOver(EItem::Coffer,Screen(Cell(4))));break;
        case 30:
            if(!Guard(S.TreasureCell()==4 && !S.Have(EItem::Coffer),TEXT("coffer placement")))return;
            if(!Shot(TEXT("52-coffer")))Button(K::Raid);break;
        case 31:
            if(!Guard(S.Power(0)==6 && S.Speed==3,TEXT("real weapon attack or selected speed")))return;
            Tap(EKeys::SpaceBar);++Phase;break;
        case 32:
            if(S.Speed!=0)return;
            if(S.Profile!=A)
            {
                const auto Pos=Screen(S.Heroes[A].At,115);
                if(!Pointer(Pos,false,true))return;
                if(!Guard(Hero(Mouse)==A,TEXT("paused hero hover")))return;
                Pointer(Pos);return;
            }
            if(!Shot(TEXT("52-preview"))){Tap(EKeys::Two);++Phase;}
            break;
        case 33:
            if(!Guard(S.Profile<0,TEXT("selected hero stuck after resume")))return;
            if(S.RaidGuest[0].Loot)Shot(TEXT("53-treasure"));
            if(S.Beat!=EBeat::Results)return;
            if(!Guard(S.Result.Escaped==1 && S.Result.Kills==0 && V.BonusGuest==1 && V.Fame==4 && S.Data.Souls==2,TEXT("escape reward")))return;
            if(!Shot(TEXT("54-fame")))Button(K::Claim);break;
        case 34:
            if(!Guard(V.Day==2 && V.Num==4 && V.Ripe,TEXT("extra visit and overnight fermentation")))return;
            if(!Shot(TEXT("55-dawn")))Button(K::Bench);break;
        case 35:Button(K::TakeBread);break;
        case 36:
            if(!Guard(V.Qty[InnB::Bread]==6 && !V.Ripe,TEXT("bread batch")))return;
            Button(K::Garden);break;
        case 37:Button(K::SowGrain);break;
        case 38:Button(K::SowFlower);break;
        case 39:if(!Shot(TEXT("56-plants")))Button(K::Dealer);break;
        case 40:if(!Shot(TEXT("57-dealer")))Product(103);break;
        case 41:Product(104);break;
        case 42:Button(K::NextPage);break;
        case 43:if(!Shot(TEXT("58-sell")))Button(K::SellStaff);break;
        case 44:
            if(!Guard(!S.Have(EItem::Staff) && V.Qty[InnB::Iron]==1 && V.Qty[InnB::Hide]==1 && S.Data.Gold==28,TEXT("trade accounting")))return;
            Button(K::Smithy);break;
        case 45:Product(5);break;
        case 46:Product(4);break;
        case 47:Button(K::Rack);break;
        case 48:if(!Shot(TEXT("58-brew")))Product(1);break;
        case 49:Button(K::Nest);break;
        case 50:Button(K::Collect);break;
        case 51:Button(K::Train);break;
        case 52:Button(K::Call);break;
        case 53:if(!Shot(TEXT("59-monsters")))Button(K::Garden);break;
        case 54:if(V.RipeBed(0) && V.RipeBed(1) && !Shot(TEXT("60-harvest")))Button(K::Harvest);break;
        case 55:ClosePanel();break;
        case 56:Tap(EKeys::G);++Phase;break;
        case 57:if(!Shot(TEXT("61-board")))Button(K::Contract);break;
        case 58:
            if(!Guard(V.Guild.Contracts==1 && V.SlimeLevel==2 && V.Qty[InnB::Goo] && V.Qty[InnB::Nail] && V.Qty[InnB::Bloom],TEXT("nest, contract or crops")))return;
            ClosePanel();break;
        case 59:Button(K::Stock);break;
        case 60:if(!Shot(TEXT("62-storage")))ClosePanel();break;
        case 61:if(S.Seller()==0)Button(K::Order);break;
        case 62:Button(K::Counterfeit);break;
        case 63:if(!Shot(TEXT("63-trick")))Button(K::Serve);break;
        case 64:case 67:case 70:
            if(S.Seller()>=0)Button(K::Order);break;
        case 65:case 68:case 71:if(S.Seller()>=0)Meal(V.Orders[S.Seller()].Want);break;
        case 66:case 69:case 72:Button(K::Serve);break;
        case 73:if(S.DoneForDay())Button(K::OpenCastle);break;
        case 74:if(S.Planning())Button(K::Palace);break;
        case 75:if(!Shot(TEXT("64-palace")))Button(K::BuyMist);break;
        case 76:ClosePanel();break;
        case 77:Button(K::Raid);break;
        case 78:if(!S.Combat())return;Button(K::ThrowMist);break;
        case 79:if(!Shot(TEXT("65-mist")))Button(K::Ambush);break;
        case 80:
            if(S.ImpLeft>0 && Shot(TEXT("65-imp")))return;
            if(S.Beat!=EBeat::Results){if(S.CanCast())Click(E::Ash);return;}
            if(!Guard(S.Result.Won && S.Result.Kills==2 && S.Data.Souls==3 && !V.Qty[InnB::Imp] && !V.Qty[InnB::Mist],TEXT("day 2 casualties or stock")))return;
            if(!Shot(TEXT("66-kills")))Button(K::Claim);break;
        case 81:
            if(S.Trading() && V.Day==3)
            {
                if(Case==TEXT("Counter")){Tap(EKeys::Seven);++Phase;}
                else Button(K::Lab);
            }
            break;
        case 82:
            for(const auto H:Hits)if(H.Act==E::BrewPad)
            {
                const V2 Aim=H.Min+(H.Max-H.Min)*V2(V.GrindGoal(),1.-V.StirGoal());
                Move(Pointer(H.Center(),false,false,&Aim));break;
            }
            break;
        case 83:if(!Guard(V.FineBrew(),TEXT("alchemy pad")))return;
            if(!Shot(TEXT("67-lab")))Button(K::Brew);break;
        case 84:
            if(Case==TEXT("Counter") && Zoom<.95){Tap(EKeys::Home);return;}
            if(!Guard(V.Fine[1]==1 && V.Qty[InnB::Dizzy]==1,TEXT("refined dose")))return;
            if(!V.Qty[InnB::Ale])
            {
                if(S.Desk!=D::Dealer)Click(E::Guild,int(K::Dealer));
                else Click(E::ProductSlot,106);
                return;
            }
            if(S.Seller()==0)Button(K::Order);break;
        case 85:Meal(InnB::Ale);break;
        case 86:Button(K::Dizzy);break;
        case 87:if(!Shot(TEXT("68-dose")))Button(K::Serve);break;
        case 88:
            if(!Guard(V.Orders[0].Effect==InnB::Dizzy && !V.Qty[InnB::Dizzy] &&
                !S.SaveFailed && S.SavedDay==3,TEXT("dose consumption or morning checkpoint")))return;
            if(Shot(TEXT("69-thirdday")))return;
            if(Case==TEXT("Counter"))End(true,TEXT("trade, fermentation, gear, treasure, crops, lure, raids, commission, alchemy"));
            else {Tap(EKeys::Three);++Phase;}
            break;
        case 89:if(S.Speed==3)++Phase;break;
        // Continue using only visible actions. Restock at the trader or
        // salvage last night's gear, place a chest and finish all seven days.
        case 90:
        {
            if(!Guard(!S.SaveFailed && S.SavedDay==V.Day && S.Trading(),TEXT("next dawn")))return;
            if(V.Day==8)
            {
                if(!Guard(V.Guild.Wins==5 && V.Guild.RichReturns==4 && V.Guild.Contracts>=1 &&
                    S.WonGuild && V.Fame>=30 && S.Grade()==3,TEXT("weekly title or guild ledger")))return;
                if(Shot(TEXT("78-week-two")))return;
                Formal=S.Data;WeekFame=V.Fame;WeekBread=V.Qty[InnB::Bread];
                if(Click(E::Menu))Phase=120;return;
            }
            if(V.Day==4 && Shot(TEXT("72-rest")))return;
            if(V.Day==6 && Shot(TEXT("74-crusade")))return;
            if(V.Day==7 && Shot(TEXT("76-fair")))return;
            if(S.DoneForDay())
            {
                if(S.Panel()){Click(E::Guild,int(K::Close));return;}
                if(Click(E::Guild,int(V.Quiet()?K::FinishDay:K::OpenCastle)))Phase=V.Quiet()?105:100;
                return;
            }
            if(S.Seller()<0)return;
            const int Need=V.Orders[S.Seller()].Want;
            if(V.Qty[Need]>0){Button(K::Order);return;}
            const bool Metal=Need==InnB::Coat || Need==InnB::Sword;
            const int Source=Need==InnB::Coat?InnB::WornCoat:InnB::WornSword;
            if(Metal && (V.Qty[Source] || (V.Qty[InnB::Iron] && V.Qty[InnB::Hide])))
            {
                if(S.Desk!=D::Smithy)Click(E::Guild,int(K::Smithy));
                else Click(E::ProductSlot,(V.Qty[Source]?3:5)+int(Need==InnB::Coat));
                return;
            }
            if(S.Desk!=D::Dealer){Click(E::Guild,int(K::Dealer));return;}
            int Slot=Need==InnB::Bread?105:Need==InnB::Ale?106:107;
            if(Metal)Slot=V.Qty[InnB::Iron]?104:103;
            Click(E::ProductSlot,Slot);break;
        }
        case 91:
            if(!Guard(S.Seller()>=0 && V.Talking==S.Seller(),TEXT("later counter")))return;
            Meal(V.Orders[V.Talking].Want);break;
        case 92:if(Click(E::Guild,int(K::Serve)))Phase=90;break;
        case 100:
            if(!S.Planning())return;
            if(Case==TEXT("Defence")){Formal=S.Data;Phase=130;return;}
            Button(K::Palace);break;
        case 101:Button(K::BuyCoffer);break;
        case 102:ClosePanel();break;
        case 103:Move(DragOver(EItem::Coffer,Screen(Cell(1))));break;
        case 104:
            if(!Guard(S.TreasureCell()==1 && S.Road[1]==1,TEXT("chest on shortcut")))return;
            if(V.Day==3 && Shot(TEXT("70-three")))return;
            Button(K::Raid);break;
        case 105:
            if(S.Beat!=EBeat::Results){if(S.CanCast())Tap(EKeys::R);return;}
            if(!Guard(S.Result.Won && V.Quiet()==S.QuietNight &&
                (S.QuietNight?(S.Result.Kills==0 && S.Result.Souls==0 && S.Night.Bags==0):S.Night.Reputation==2),
                TEXT("nightly outcome or duplicate loot")))return;
            if(V.Day==3 && Shot(TEXT("71-expedition")))return;
            if(V.Day==4 && Shot(TEXT("73-recovery")))return;
            if(V.Day==6 && Shot(TEXT("75-crusade-result")))return;
            if(V.Day==7 && Shot(TEXT("77-champion")))return;
            if(Click(E::Guild,int(K::Claim)))Phase=90;
            break;
        case 120:Move(Click(E::Restart));break;
        case 121:Move(Click(E::Confirm));break;
        case 123:
            if(!Guard(V.Day==8 && S.Data==Formal && V.Fame==WeekFame && S.WonGuild &&
                V.Qty[InnB::Bread]==WeekBread && V.Guild.Wins==5 && V.Sales==0 && S.Speed==3,TEXT("continue from saved morning")))return;
            if(!Shot(TEXT("80-continue")))End(true,TEXT("seven days and five raids, guild title, resume from saved morning"));break;
        // Start from the same saved third morning as the normal player.
        // Exercise a sandbox build and two real defeats before recovering.
        case 130:Move(Click(E::Sandbox));break;
        case 131:if(S.Testing)Target(2);break;
        case 132:Move(Click(E::Repair));break;
        case 133:
            if(!Guard(S.Testing && S.Data.Open(2) && S.Data.Gold==Formal.Gold,TEXT("practice charged real money")))return;
            if(!Shot(TEXT("practice")))Move(Click(E::Sandbox));break;
        case 134:
            if(!Guard(!S.Testing && S.Data==Formal && S.Road==Formal.Route(),TEXT("practice leaked into campaign")))return;
            Target(OldTrap);break;
        case 135:Move(Click(E::Recover));break;
        case 136:Target(NewTrap);break;
        case 137:Move(Click(E::Recover));break;
        case 138:Trial=S.Data;Button(K::Raid);break;
        case 139:case 140:
            if(S.Beat!=EBeat::Results)return;
            if(!Guard(!S.Result.Won && S.Data.HP==0 && S.Data.Gold==Trial.Gold &&
                S.Data.Souls==Trial.Souls && V.Guild.Wins==2,TEXT("defeat rewards")))return;
            if(!Shot(TEXT("lost")))Button(Phase==139?K::Retry:K::RetryPlan);break;
        case 141:
            if(!Guard(S.Planning() && S.Data==Trial && V.Sales==3 && V.Guild.Wins==2,TEXT("retry touched daytime orders")))return;
            Move(DragOver(EItem::Slime,Screen(Cell(OldTrap))));break;
        case 142:Move(DragOver(EItem::Fire,Screen(Cell(NewTrap))));break;
        case 143:
            if(!Guard(S.Data==Formal,TEXT("rebuilt room stock mismatch")))return;
            Button(K::Raid);break;
        case 144:
            if(S.Beat!=EBeat::Results){if(S.CanCast())Click(E::Ash);return;}
            if(!Guard(S.Result.Won && S.Result.Kills==2 && S.Data.Souls==Formal.Souls+2 &&
                V.Sales==3 && V.Guild.Wins==3,TEXT("retry leaked rewards or changed sales")))return;
            if(!Shot(TEXT("recovered")))End(true,TEXT("sandbox, defeat twice, replan and collect exactly once"));
            break;
        default:End(false,TEXT("unexpected combined flow phase"));break;
        }
    }
