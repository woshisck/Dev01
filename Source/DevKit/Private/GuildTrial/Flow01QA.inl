    // Development only. Route synthetic pointer events through the real Slate
    // widget path; never skip a chapter or award an item to set up a test.
    FString Case;
    double Elapsed=0, Next=0, ProgressAt=0;
    int StepMark=-1,PhaseMark=-1;
    int Phase=0,Clicks=0,Drags=0,KeysSent=0,Tests=0;
    bool Stop=false,Inspected=false,HadShield=false,SawFire=false,
         SawBlind=false,SawMiss=false,Negative=false,WrongPlace=false;
    TSet<FString> Photos;
    FState Formal,Trial;
    FKey ToLift;
    void Capture(const FString& Tag)
    {
        FString Dir=FPaths::ProjectSavedDir()/TEXT("Flow01QA")/Case;
        IFileManager::Get().MakeDirectory(*Dir,true);
        auto File=FPaths::ConvertRelativePathToFull(Dir/(Tag+TEXT(".png")));
        FScreenshotRequest::RequestScreenshot(File,true,false);
        Photos.Add(Tag);
        UE_LOG(LogGuildTrial,Display,TEXT("Flow01 shot %s"),*File);
    }
    bool Shot(const TCHAR* Tag)
    {
        if(Photos.Contains(Tag))return false;
        Capture(Tag);return true;
    }
    void End(bool Ok,const FString& Why)
    {
        if(Stop)return;
        if(!Ok)Capture(TEXT("fault"));
        UE_LOG(LogGuildTrial,Display,TEXT("Flow01 QA %s %s | %s | step=%d phase=%d clicks=%d drags=%d keys=%d tests=%d sec=%.2f"),
            *Case,Ok?TEXT("PASS"):TEXT("FAIL"),*Why,int(S.Beat),Phase,Clicks,Drags,KeysSent,Tests,Elapsed);
        Stop=true;Next=Elapsed+.7;
    }
    bool Require(bool GoodValue,const TCHAR* Why){if(!GoodValue)End(false,Why);return GoodValue;}
    void KeyEvent(FKey K,EInputEvent Type)
    {
        PC->InputKey(FInputKeyEventArgs(Viewport->Viewport,FInputDeviceId::CreateFromInternalId(0),
            K,Type,FPlatformTime::Cycles64()));
    }
    void Tap(FKey K){ToLift=K;KeyEvent(K,IE_Pressed);++KeysSent;Next=Elapsed+.29;}
    bool Pointer(V2 Pos,bool Right=false,bool HoverOnly=false,const V2* Release=nullptr,bool Double=false,float Wheel=0.f,bool Middle=false)
    {
        auto& Slate=FSlateApplication::Get();
        FWidgetPath Path;
        if(!HUD || !Slate.GeneratePathToWidgetUnchecked(HUD.ToSharedRef(),Path))return false;
        const auto& Geo=Path.Widgets.Last().Geometry;
        auto Pt=[&](V2 AtPos){return Geo.LocalToAbsolute(FVector2f(Pixels(AtPos,Geo.GetLocalSize())));};
        const FVector2f Start=Pt(Pos),Dest=Release?Pt(*Release):Start;
        const TArray<TSharedRef<SWindow>> Windows={Path.GetWindow()};
        const auto Route=Slate.LocateWindowUnderMouse(Start,Windows,false,0);
        if(!Route.ContainsWidget(HUD.Get()))return false;
        const bool Last=Slate.GetHandleDeviceInputWhenApplicationNotActive();
        Slate.SetHandleDeviceInputWhenApplicationNotActive(true);
        const auto K=Middle?EKeys::MiddleMouseButton:Right?EKeys::RightMouseButton:EKeys::LeftMouseButton;
        const TSet<FKey> Pressed={K},Empty;
        const auto Index=FSlateApplication::CursorPointerIndex;
        Slate.RoutePointerMoveEvent(Route,FPointerEvent(Index,Start,Start-FVector2f(2,0),Empty,EKeys::Invalid,0,FModifierKeysState()),false);
        if(Wheel!=0.f)
            Slate.RouteMouseWheelOrGestureEvent(Route,FPointerEvent(Index,Start,Start,Empty,EKeys::Invalid,Wheel,FModifierKeysState()));
        else if(!HoverOnly)
        {
            const FPointerEvent Down(Index,Start,Start,Pressed,K,0,FModifierKeysState());
            if(Double)Slate.RoutePointerDoubleClickEvent(Route,Down);
            else Slate.RoutePointerDownEvent(Route,Down);
            if(Release)
            {
                Slate.RoutePointerMoveEvent(Route,FPointerEvent(Index,Dest,Start,Pressed,EKeys::Invalid,0,FModifierKeysState()),false);
                ++Drags;
            }
            Slate.RoutePointerUpEvent(Route,FPointerEvent(Index,Dest,Dest,Empty,K,0,FModifierKeysState()));
            ++Clicks;
        }
        Slate.SetHandleDeviceInputWhenApplicationNotActive(Last);
        Next=Elapsed+.25;return true;
    }
    bool Click(EAct Which,int Param=-2,const V2* EndAt=nullptr,bool Look=false)
    {
        // A desk can cover a world label and supply its own shortcut. Use
        // only a visible control with the exact action and argument.
        if(Fusion() && S.Live)
        {
            for(int I=Hits.Num()-1;I>=0;--I)
            {
                const auto H=Hits[I];
                if(H.Act!=Which || (Param!=-2 && H.Param!=Param))continue;
                const auto Top=At(H.Center());
                if(Top.Act==Which && Top.Param==H.Param)return Pointer(H.Center(),false,Look,EndAt);
            }
            if(Which==EAct::Guild && S.Panel() && Param>=int(EDeal::Order) && Param<=int(EDeal::Palace))
                Click(EAct::Guild,int(EDeal::Close));
            else if(Which==EAct::Guild && S.Trading() && S.MayPass() &&
                ((Param>=int(EDeal::Order) && Param<=int(EDeal::Dealer) && Downstairs(ShopPlace(EDeal(Param)))!=S.Backstage) ||
                (S.Backstage && (Param==int(EDeal::Stock) || Param==int(EDeal::OpenCastle) || Param==int(EDeal::FinishDay)))))
                Click(EAct::Passage);
            return false;
        }
        for(auto Hit:Hits)
        {
            if(Hit.Act==Which && (Param==-2 || Param==Hit.Param))
            {
                if(At(Hit.Center()).Act!=Which){End(false,TEXT("covered control"));return false;}
                return Pointer(Hit.Center(),false,Look,EndAt);
            }
        }
        return false;
    }
    bool DragOver(EItem Item,V2 To){return Click(EAct::Item,int(Item),&To);}
    bool Mix()
    {
        for(auto H:Hits)if(H.Act==EAct::Item && H.Param==int(EItem::Bread))return DragOver(EItem::Baby,H.Center());
        return false;
    }
    void RunStory()
    {
        using Step=EBeat;using E=EAct;using It=EItem;
        if(S.Beat==Step::Book && Phase>0)
        {
            End(S.Data==FState{} && !S.Endless && !S.Testing && !S.Menu && S.Page==0 &&
                Tests>=4 && SawFire && SawBlind && HadShield && Inspected && Negative && WrongPlace && SawMiss,
                TEXT("prologue through stage 5, retry and sandbox restoration"));
            return;
        }
        if(S.Age<.21 && S.Beat!=Step::Book)return;
        switch(S.Beat)
        {
        case Step::Book:
            if(bAwaitPlayer){if(!Shot(TEXT("00-ready")))Click(E::Next);break;}
            if(S.Page==0 && Shot(TEXT("00-book")))return;
            if(Case==TEXT("Book") || Case==TEXT("Natural") || Case==TEXT("JourneyNatural"))
            {
                if(S.Page>0 && S.Page<5 && S.Age>.4)Shot(*FString::Printf(TEXT("page-%d"),S.Page+1));
                if(S.Page<5 || S.Age<1.6)return;
            }
            if(S.Page<5)Pointer({695,333});
            else if(!Shot(TEXT("01-last")))
            {
                if(Case==TEXT("Book")){End(S.Age>0 && Elapsed>=15.,TEXT("automatic pages, final hold"));return;}
                Click(E::Next);
            }
            break;
        case Step::Repair:
            if(Phase==0)
            {
                if(Shot(TEXT("02-ruin")))return;
                if(!Require(S.Data.Gold==10 && S.Road.IsEmpty(),TEXT("invalid initial castle")))return;
                if(Pointer(Screen(Cell(1))))++Phase;
            }
            else if(Phase==1)
            {
                if(!Require(S.Focus<0,TEXT("tutorial lock")))return;
                if(Pointer(Screen(Cell(OldTrap))))++Phase;
            }
            else if(Phase==2)
            {
                if(!Require(S.Focus==OldTrap,TEXT("room pick")))return;
                if(Shot(TEXT("03-fix")))return;
                if(Pointer(Screen(Cell(OldTrap)),true))++Phase;
            }
            else if(Phase==3)
            {
                if(!Require(S.Focus<0,TEXT("right click cancellation")))return;
                KeyEvent(EKeys::E,IE_Pressed);KeyEvent(EKeys::W,IE_Pressed);Next=Elapsed+.42;++Phase;
            }
            else if(Phase==4)
            {
                KeyEvent(EKeys::E,IE_Released);KeyEvent(EKeys::W,IE_Released);
                if(!Require(FMath::Abs(Yaw)>1. && Pan.Size()>4.,TEXT("W / E disabled during tutorial")))return;
                ++Phase;
            }
            else if(Phase==5)
            {
                if(Shot(TEXT("04-rotate")))return;
                if(Click(E::Home))++Phase;
            }
            else if(S.Focus<0)Pointer(Screen(Cell(OldTrap)));
            else Click(E::Repair);
            break;
        case Step::Pack:
            if(!Require(S.Data.Gold==0 && S.Road==TArray<int>{0,4,5,6,7},TEXT("road or gold mismatch")))return;
            if(!Shot(TEXT("05-route")))Click(E::Tab,int(EBag::Castle));
            break;
        case Step::LayTrap:
            if(!Negative)
            {
                if(DragOver(It::Fire,Screen(Cell(NewTrap))))Negative=true;
            }
            else if(!Require(S.Have(It::Fire) && S.Data.Rooms[NewTrap]==ERoom::Floor,TEXT("invalid drop spent the trap")))return;
            else if(Phase==6){if(Click(E::Item,int(It::Fire),nullptr,true))++Phase;}
            else if(!Photos.Contains(TEXT("06-bag")))
            {
                if(Click(E::Item,int(It::Fire),nullptr,true))Shot(TEXT("06-bag"));
            }
            else DragOver(It::Fire,Screen(Cell(OldTrap)));
            break;
        case Step::Warning:
            if(S.Age<.55)return;
            if(!Require(S.Data.Rooms[OldTrap]==ERoom::Fire && !S.Have(It::Fire),TEXT("fire conversion failed")))return;
            if(Shot(TEXT("07-warning")))return;
            if(S.Focus<0)Pointer(Screen(Cell(OldTrap)));
            else if(!Shot(TEXT("08-room")))Click(E::Prepare);
            break;
        case Step::Pause:if(!Shot(TEXT("09-pause")))Click(E::Pause);break;
        case Step::Inspect:
            if(!S.Seen)
            {
                Pointer(Screen(S.Heroes[A].At,115),false,true);
                if(S.Seen)Shot(TEXT("10-inspect"));
            }
            else
            {
                Inspected=true;
                if(!Shot(TEXT("10-inspect")))Pointer({844,615},false,true);
            }
            break;
        case Step::Play:Inspected=S.Seen;Click(E::Normal);break;
        case Step::Ready:case Step::ReadyAgain:Click(E::Attack);break;
        case Step::March:
        {
            if(!S.Second && S.Heroes[B].HP==0 && S.Jets[OldTrap]>.25 && S.Jets[OldTrap]<.88)
            {
                SawFire|=S.Heroes[A].HP==10 && S.Heroes[B].HP==0;
                if(Shot(TEXT("11-fire")))return;
            }
            if(S.Dust>0)
            {
                SawBlind|=S.Heroes[A].Blind>0;
                if(Shot(TEXT("13-blind")))return;
            }
            if(S.Second && !S.Testing && S.Clash==OldTrap)
            {
                HadShield|=S.Heroes[A].Shield && S.Drank && S.Heroes[A].HP==20;
                if(Shot(TEXT("27-clash")))return;
            }
            if(S.Testing)
            {
                if(S.Speed==1 && S.Clash<0)Click(E::Fast);
                if(S.Clash==Dais && S.CanCast())Click(E::Ash);
                if(S.Result.Blocks>0)SawMiss=true;
            }
            else if(Case!=TEXT("Natural") && S.Speed==1 && S.Along<40)Click(E::Fast);
            break;
        }
        case Step::Ash:
            if(!Require(S.Speed==0 && S.Data.HP==45 && S.Heroes[A].HP==5 && S.Heroes[B].HP==0,TEXT("first exchange values")))return;
            if(!Shot(TEXT("12-ash")))Click(E::Ash);
            break;
        case Step::Defeated:if(!S.Second && S.Age>1.48)Shot(TEXT("13b-loot"));break;
        case Step::Gather:
            if(S.Age>1.61)Shot(TEXT("29c-pickup"));
            else if(S.Age>.33)Shot(TEXT("29b-loot"));
            break;
        case Step::Priest:Shot(TEXT("14-rescue"));break;
        case Step::Results:
            if(!Require(S.Result.Won && S.Result.Kills==(S.Second?1:2) && S.Result.Escaped==(S.Second?1:0),TEXT("raid tally")))return;
            if(!Shot(S.Second?TEXT("29-second"):TEXT("15-first")))Click(E::Done);
            break;
        case Step::ToInn:
            if(!Require(S.Data.Gold==20 && S.Data.HP==50 && S.Have(It::Sword) && S.Data.Souls==1,TEXT("loot or recovery")))return;
            if(!Shot(TEXT("16-seal")))Pointer(Screen(Set.PortalSite(),13));
            break;
        case Step::Crossing: Shot(TEXT("17-map"));break;
        case Step::Ale:case Step::Bread:case Step::Baby:
        {
            const int I=S.NeededStation();
            if(I==0 && Shot(TEXT("18-inn")))return;
            if(Fusion() && S.OnStairs())return;
            if(Fusion() && !S.Backstage){Click(EAct::Passage);return;}
            if(!S.Near(I))
            {
                if(S.Way.IsEmpty())
                {
                    const auto Point=Screen(Fusion()?AtStation(I):Tavern().Stations[I]+V2(0,131));
                    if(Elapsed-ProgressAt>.6 && !Photos.Contains(TEXT("pick-check")))Capture(TEXT("pick-check"));
                    Pointer(Point);
                }
            }
            else if(I!=0 || !Shot(TEXT("19-collect")))Tap(EKeys::F);
            break;
        }
        case Step::Mix:
            if(!S.OnStairs() && !Shot(TEXT("20-mix")))Mix();break;
        case Step::ServeA:
            if(!Require(S.Have(It::Stretch) && !S.Have(It::Bread) && !S.Have(It::Baby),TEXT("mixing quantities")))return;
            if(S.Age<1.8)return;
            if(!Shot(TEXT("21-service")))DragOver(It::Ale,Screen(Tavern().Seats[A],88));
            break;
        case Step::ServeC:
            if(!Require(S.Data.Gold==22,TEXT("ale price")))return;
            if(S.Age>1.2)DragOver(It::Stretch,Screen(Tavern().Seats[C],103));break;
        case Step::Memory:
            if(!Require(S.Data.Gold==27 && !S.Data.Anchor,TEXT("bread price or premature memory")))return;
            if(!Shot(TEXT("22-memory")))Click(E::Anchor);
            break;
        case Step::Explain:if(!Shot(TEXT("23-anchor")))Click(E::Next);break;
        case Step::ToCastle:if(!Shot(TEXT("24-return")))Click(E::Portal);break;
        case Step::Build:Click(E::Build);break;
        case Step::Recover:
            if(S.Focus<0)Pointer(Screen(Cell(OldTrap)));
            else if(!Shot(TEXT("25-reclaim")))Click(E::Recover);
            break;
        case Step::PutSlime:
            if(!Require(S.Data.Gold==7 && S.Have(It::Slime) && S.Have(It::Fire),TEXT("reclaim cost, stock")))return;
            DragOver(It::Slime,Screen(Cell(OldTrap)));break;
        case Step::PutFire:DragOver(It::Fire,Screen(Cell(NewTrap)));break;
        case Step::CloseBuild:if(!Shot(TEXT("26-rebuilt")))Click(E::Build);break;
        case Step::Drink:if(S.Age>1.)Shot(TEXT("26b-drink"));break;
        case Step::Panic:
            if(S.Age<.52)return;
            if(!Require(S.Heroes[A].HP==0 && S.Heroes[C].Sanity==0 && S.HasStaff && S.Speed==0 && S.Monster[OldTrap]==25,TEXT("slime hit order or fear")))return;
            if(!Shot(TEXT("28-panic")))Click(E::Next);
            break;
        case Step::Rest:
            if(!Require(S.Data.Gold==22 && S.Data.Souls==2 && S.Data.Threat==10 && S.Have(It::Sword) && S.Have(It::Staff) && S.Have(It::Mail),TEXT("merged inventory")))return;
            if(Shot(TEXT("30-chest")))return;
            Phase=10;Click(E::Portal);break;
        case Step::Free:case Step::Castle:case Step::Sandbox:case Step::TestEnd:AfterStory();break;
        default:break;
        }
    }
    void AfterStory()
    {
        using Step=EBeat;using E=EAct;using It=EItem;
        auto Advance=[&](bool Success){if(Success)++Phase;};
        auto MoveAndPick=[&](int I)
        {
            if(S.Near(I)){Tap(EKeys::F);++Phase;}
            else if(S.Way.IsEmpty())Pointer(Screen(Tavern().Stations[I]+V2(0,129)));
        };
        if(S.Beat==Step::TestEnd)
        {
            if(!Require(S.Data==Trial && S.Result.Kills>0,TEXT("pre-battle restoration")))return;
            if(Tests==0 && !Require(S.Result.Kills==2 && S.Result.Escaped==1 &&
                S.Monster[OldTrap]==40,TEXT("three heroes vs. restored slime")))return;
            if(Tests==3 && !Require(S.Result.Escaped==1 && S.Result.Kills==2,
                TEXT("fire shortcut did not split the party")))return;
            const TCHAR* Tag=Tests==0?TEXT("34b-trio"):Tests==1?TEXT("37-test"):Tests==2?TEXT("38-retest"):TEXT("38b-fire");
            if(!Shot(Tag) && Click(E::Done))++Tests;
            return;
        }
        if(S.Beat==Step::Sandbox && Tests==4 && Phase==135)
        {
            if(!Require(S.Data==Trial && S.Data.Gold==Formal.Gold,TEXT("retry changed stock")))return;
            if(Click(E::Sandbox))Phase=36;
            return;
        }
        switch(Phase)
        {
        case 10:if(!Shot(TEXT("31-free")))Advance(Click(E::Trade));break;
        case 11:if(!Shot(TEXT("32-shop")))Advance(Click(E::Sell,int(It::Sword)));break;
        case 12:
            if(!Require(S.Data.Gold==30 && !S.Have(It::Sword) && S.Have(It::Staff),TEXT("merchant sale")))return;
            if(Click(E::Close))Phase=120;break;
        case 120:
            Advance(Pointer(Screen({338,425})));break;
        case 121:
            if(!Require(FWalk(S.Data,true).Valid(S.Position),TEXT("entered a wall or prop")))return;
            if(S.Way.Num())break;
            if(!Require(V2::Distance(S.Position,V2(338,425))<3.,TEXT("front aisle unreachable")))return;
            if(!Shot(TEXT("32b-aisle")))Phase=13;
            break;
        case 13:MoveAndPick(1);break;
        case 14:MoveAndPick(2);break;
        case 15:Advance(Mix());break;
        case 16:
            if(!Require(S.Have(It::Stretch),TEXT("second recipe under free play")))return;
            Advance(Click(E::Build));break;
        case 17:Advance(Pointer(Screen(Tavern().Tables[0],85)));break;
        case 18:Advance(Click(E::Remove));break;
        case 19:
            if(!Require(!S.Data.Placed[0] && S.Have(It::Table),TEXT("furniture collection")))return;
            Advance(DragOver(It::Table,Screen({347,301})));break;
        case 20:
            if(!Require(!S.Data.Placed[0] && S.Have(It::Table),TEXT("free furniture placement allowed")))return;
            WrongPlace=true;Advance(DragOver(It::Table,Screen(Tavern().Tables[0])));break;
        case 21:
            if(!Require(S.Data.Placed[0] && !S.Have(It::Table),TEXT("table slot")))return;
            Advance(Pointer(Screen(Tavern().Tables[2],87)));break;
        case 22:Advance(Click(E::Remove));break;
        case 23:if(!Shot(TEXT("33-slots")))Advance(DragOver(It::Counter,Screen(Tavern().Tables[2])));break;
        case 24:
            if(!Require(S.Data.Placed[2] && !S.Have(It::Counter),TEXT("counter slot")))return;
            Advance(Click(E::Build));break;
        case 25:Advance(Click(E::Portal));break;
        case 26:Formal=S.Data;Advance(Click(E::Sandbox));break;
        case 27:
            if(!Require(S.Testing && S.Data.Qty(It::Fire)==5 && S.Data.Qty(It::Slime)==5,TEXT("sandbox stock")))return;
            if(Shot(TEXT("34-sandbox")))return;
            if(Tests==0){Trial=S.Data;Click(E::Test);break;}
            if(!Require(S.Data==Trial && S.Monster[OldTrap]==40,TEXT("restored monster room")))return;
            Advance(Pointer(Screen(Cell(1))));break;
        case 28:Advance(Click(E::Repair));break;
        case 29:Advance(Pointer(Screen(Cell(2))));break;
        case 30:Advance(Click(E::Repair));break;
        case 31:Advance(Pointer(Screen(Cell(3))));break;
        case 32:Advance(Click(E::Repair));break;
        case 33:
            if(!Require(S.Road==TArray<int>{0,1,2,3,7} && S.Data.Gold==Formal.Gold,TEXT("shortcut or infinite gold")))return;
            if(!Shot(TEXT("35-shortcut")))Advance(DragOver(It::Slime,Screen(Cell(4))));break;
        case 34:
            if(!Require(S.Data.Qty(It::Slime)==4 && S.Data.Rooms[4]==ERoom::Slime,TEXT("sandbox placement")))return;
            Trial=S.Data;Advance(Click(E::Test));break;
        case 35:
            if(!Require(S.Testing && S.Data==Trial && !S.Heroes[A].Potion,TEXT("sandbox rollback or potion")))return;
            if(Tests<3)Click(E::Test);
            else if(DragOver(It::Fire,Screen(Cell(1))))Phase=134;
            break;
        case 134:
            if(!Require(S.Data.Rooms[1]==ERoom::Fire && S.Data.Qty(It::Fire)==4,TEXT("new fire shortcut")))return;
            Trial=S.Data;Advance(Click(E::Test));break;
        case 36:
            if(!Require(!S.Testing && S.Data==Formal && S.Road==Formal.Route(),TEXT("exit sandbox restoration")))return;
            if(!Shot(TEXT("39-restored")) && Click(E::Sandbox))Phase=136;break;
        case 136:
            Advance(Pointer(Screen(Cell(1))));break;
        case 137:Advance(Click(E::Repair));break;
        case 138:
            if(!Require(S.Testing && S.Data.Rooms[1]==ERoom::Floor,TEXT("new sandbox edit")))return;
            if(Click(E::Portal))Phase=37;break;
        case 37:
            if(!Require(S.Beat==Step::Free && S.Data==Formal,TEXT("endless return")))return;
            if(Click(E::Menu))Phase=140;break;
        case 140:if(!Shot(TEXT("40-menu")))Advance(Click(E::Restart));break;
        case 141:Advance(Click(E::Close));break;
        case 142:
            if(!Require(S.Menu && !S.WantReset && S.Data==Formal,TEXT("cancel restart")))return;
            Advance(Click(E::Resume));break;
        case 143:if(Click(E::Restart))Phase=38;break;
        case 38:Advance(Click(E::Confirm));break;
        default:End(false,TEXT("unexpected free-play phase"));break;
        }
    }
    #include "GuildTrial/RavenPlayback.inl"
    #include "GuildTrial/CastleWatchQA.inl"
    #include "GuildTrial/JourneyQA.inl"
    #include "GuildTrial/FlowChecks.inl"
    #include "GuildTrial/CastQA.inl"
    #include "GuildTrial/FusionQA.inl"
    #include "GuildTrial/FrostgateQA.inl"
    #include "GuildTrial/FrostgateVisit.inl"
    #include "GuildTrial/FrostgateNightQA.inl"
    void Replay(double Dt)
    {
        Elapsed+=Dt;
        if(Case==TEXT("CastleWatch")){WatchFrames();return;}
        if(Case==TEXT("RavenGel") || Case==TEXT("RavenNest") || Case==TEXT("RavenGuard")){RecordGel();return;}
        if(Case==TEXT("InnTour")){Walkthrough();return;}
        if(Case==TEXT("FrostgateTour")){FrostTour();return;}
        if(ToLift.IsValid()){KeyEvent(ToLift,IE_Released);ToLift=FKey();}
        if(Case==TEXT("WorkshopTour")){TourWorkrooms();return;}
        if(CameraTake())return;
        if(Elapsed<1.7 || Elapsed<Next || FScreenshotRequest::IsScreenshotRequested())return;
        if(Stop){FPlatformMisc::RequestExit(false);return;}
        if(StepMark!=int(S.Beat) || PhaseMark!=Phase)
        {
            StepMark=int(S.Beat);PhaseMark=Phase;ProgressAt=Elapsed;
        }
        if(Elapsed>(Fusion()?540.:240.) || Elapsed-ProgressAt>32.)
        {
            End(false,FString::Printf(TEXT("timeout at (%.0f,%.0f) way=%d profile=%d focus=%d speed=%d input=%d"),
                S.Position.X,S.Position.Y,S.Way.Num(),S.Profile,S.Focus,S.Speed,int(At(Mouse).Act)));return;
        }
        Next=Elapsed+.09;
        if(Lesson)
        {
            const FString Tag=FString::Printf(TEXT("guide-%d"),Lesson);
            if(Shot(*Tag))return;
            if(Case==TEXT("JourneyNatural") && Lesson<8){Click(EAct::Lesson,Lesson+1);return;}
            if(Case==TEXT("Counter") && Lesson==5)Tap(EKeys::Enter);
            else Click(EAct::Lesson,0);
            return;
        }
        if(Case==TEXT("Journey") || Case==TEXT("JourneyNatural"))Journey();
        else if(Case==TEXT("JourneyRules"))JourneyRules();
        else if(Case==TEXT("RavenPortraits") || Case==TEXT("RavenGelPortrait") || Case==TEXT("RavenRosePortrait"))Photograph();
        else if(Case==TEXT("NightRavenCast"))CheckCast();
        else if(Case==TEXT("Frostgate"))FrostTest();
        else if(Case==TEXT("FrostgateAssembly"))VisitFort();
        else if(Case==TEXT("FrostgateNight") || Case==TEXT("FrostgateResume"))FrostNight();
        else if(Fusion())FusionTest();else RunStory();
    }
