    // Development replays use the real viewport path and the same EKeys as the player.
    // No OS cursor movement, no direct dispatch of gameplay commands.
    FString Case;
    float ReplayTime=0, NextEvent=0, MarkTime=0, PausedClock=0, EffectReady=0;
    int32 Phase=0, HitCount=0;
    int32 IronBefore=0, HideBefore=0, SwordBefore=0;
    bool Stopping=false;
    TSet<FString> Photos;
    void InitReplay()
    {
        FParse::Value(FCommandLine::Get(),TEXT("InnBQA="),Case);
    }
    void Snap(const FString& Tag)
    {
        if (Photos.Contains(Tag) || FScreenshotRequest::IsScreenshotRequested())return;
        FString Dir=FPaths::ProjectSavedDir()/TEXT("InnBQA");
        IFileManager::Get().MakeDirectory(*Dir,true);
        const auto Path=FPaths::ConvertRelativePathToFull(Dir/(Tag+TEXT(".png")));
        FScreenshotRequest::RequestScreenshot(Path,true,false);
        Photos.Add(Tag);
        UE_LOG(LogInnB,Display,TEXT("Shot %s"),*Path);
    }
    void EndTest(bool Good,const TCHAR* Why)
    {
        if(Stopping)return;
        if(!Good)Snap(TEXT("Error"));
        UE_LOG(LogInnB,Display,TEXT("QA %s %s | %s step=%d day=%d place=%d panel=%d task=%d life=%d coins=%d sales=%d kills=%d gestures=%d faults=%d"),
            *Case,Good&&!Faults?TEXT("PASS"):TEXT("FAIL"),Why,Phase,S.Day,int(S.Place),int(S.Panel),int(S.Task),
            S.Life,S.Coins(),S.Sales,S.Slain,HitCount,Faults);
        Stopping=true;NextEvent=ReplayTime+.8f;
    }
    bool Test(bool OK,const TCHAR* Why){if(!OK)EndTest(false,Why);return OK;}
    bool Photo(const TCHAR* Tag)
    {
        if(Photos.Contains(Tag))return false;
        Snap(Tag);return true;
    }
    enum class EPointer { Tap, Start, Move, End };
    bool Touch(ECmd Cmd,EPointer How=EPointer::Tap,double Fraction=.5,double YFraction=.5)
    {
        auto& Slate=FSlateApplication::Get();FWidgetPath WidgetPath;
        if(!Root || !Slate.GeneratePathToWidgetUnchecked(Root.ToSharedRef(),WidgetPath))return false;
        const auto& Geo=WidgetPath.Widgets.Last().Geometry;
        FVector2D Pos(1100,482);
        if(Cmd==ECmd::None)
        {
            // Drop on unoccupied scenery, never a room, a card or an overlay.
            if(How!=EPointer::Move && How!=EPointer::End)return false;
            if(Find(Pos)!=Cmd)Pos={487,535};
        }
        else
        {
            const auto* Hit=Buttons.FindByPredicate([&](const auto& H){return H.Cmd==Cmd;});
            if(!Hit)return false;
            Pos=(Hit->Min+Hit->Max)*.5;Pos.X=FMath::Lerp(Hit->Min.X,Hit->Max.X,Fraction);Pos.Y=FMath::Lerp(Hit->Min.Y,Hit->Max.Y,YFraction);
        }
        if(Find(Pos)!=Cmd)return false;
        const FVector2f At=Geo.LocalToAbsolute(FVector2f(Pixels(Pos,Geo.GetLocalSize())));
        TArray<TSharedRef<SWindow>> Windows={WidgetPath.GetWindow()};
        const auto Ui=Slate.LocateWindowUnderMouse(At,Windows,false,0);
        if(!Ui.ContainsWidget(Root.Get()))return false;
        const bool Original=Slate.GetHandleDeviceInputWhenApplicationNotActive();
        Slate.SetHandleDeviceInputWhenApplicationNotActive(true);
        const bool Inspect=How==EPointer::Tap && (Cmd==ECmd::Left || Cmd==ECmd::Right);
        const auto Key=Inspect?EKeys::RightMouseButton:EKeys::LeftMouseButton;
        const TSet<FKey> Down={Key},Up;
        bool Held=How==EPointer::Move||How==EPointer::End;
        Slate.RoutePointerMoveEvent(Ui,FPointerEvent(FSlateApplication::CursorPointerIndex,At,At-FVector2f(1,0),Held?Down:Up,
            EKeys::Invalid,0,FModifierKeysState()),false);
        if(!Held)Slate.RoutePointerDownEvent(Ui,FPointerEvent(FSlateApplication::CursorPointerIndex,At,At,Down,Key,0,FModifierKeysState()));
        if(How==EPointer::Tap||How==EPointer::End)Slate.RoutePointerUpEvent(Ui,FPointerEvent(FSlateApplication::CursorPointerIndex,At,At,Up,Key,0,FModifierKeysState()));
        Slate.SetHandleDeviceInputWhenApplicationNotActive(Original);
        ++HitCount;NextEvent=ReplayTime+(How==EPointer::Tap?.20f:.30f);
        return true;
    }
    void Do(ECmd C,EPointer How=EPointer::Tap,double Fraction=.5,double YFraction=.5)
    {
        if(Touch(C,How,Fraction,YFraction))
        {
            UE_LOG(LogInnB,Display,TEXT("Replay %d click=%d"),Phase,int(C));
            ++Phase;MarkTime=ReplayTime;
        }
    }
    bool CheckWorkshops()
    {
        // Isolated rules only. Never replace the running session or its inventory.
        FRun Example;Example.OpenDay();Example.HasTrap=true;
        Example.Panel=EPanel::Trap;Example.Select(Bread);Example.Select(Ale);
        if(Example.CanMake())return false;
        Example.Go(EPlace::Palace);
        if(Example.CanTrain())return false;
        Example.Panel=EPanel::Trap;Example.Select(Bread);Example.Select(Ale);
        if(!Example.CanMake())return false;
        Example.Task=ETask::Catch;Example.Finish();
        if(!Example.CanTrain() || Example.SlimeDamage()!=7)return false;
        Example.Task=ETask::Train;Example.Finish();
        if(Example.SlimeDamage()!=9 || Example.Qty[Slime]!=1)return false;
        Example.Panel=EPanel::Bench;Example.Recipe=Ale;Example.Select(Malt);Example.Select(Water);
        if(Example.CanMake())return false;

        Example.Day=2;Example.OpenDay();
        if(Example.CanTrain())return false;
        Example.Qty[Iron]=Example.Qty[Hide]=Example.Qty[WornCoat]=Example.Qty[WornSword]=1;
        Example.Panel=EPanel::Forge;Example.Recipe=Coat;
        Example.Select(WornSword);
        if(Example.CanMake())return false;
        Example.Select(WornCoat);
        if(!Example.CanMake())return false;
        Example.Select(Iron);
        if(Example.CanMake() || Example.Restoring())return false;
        Example.Select(Hide);
        if(!Example.CanMake())return false;
        Example.Task=ETask::Craft;Example.Finish();
        if(Example.Qty[Iron] || Example.Qty[Hide] || Example.Qty[WornCoat]!=1 || Example.Qty[Coat]!=1)return false;
        Example.Panel=EPanel::Bench;Example.Recipe=Potion;Example.Qty[Herb]=1;
        Example.Select(Herb);Example.Select(Water);
        if(!Example.CanMake())return false;
        Example.Qty[Herb]=0;
        if(Example.CanMake())return false;
        Example.Task=ETask::Craft;Example.Finish();
        return Example.Qty[Potion]==0 && Example.Qty[Herb]==0;
    }
    bool CheckTrainingRetry()
    {
        // A lost second fight must return the trained card and the bait, and
        // undo the first kill's rewards without undoing the morning's sales.
        FRun Trial;
        Trial.Day=2;Trial.OpenDay();Trial.Orders[1].Paid=true;
        Trial.Life=4;Trial.HasTrap=true;Trial.SlimeLevel=2;
        Trial.Qty[Bread]=1;Trial.Qty[Slime]=1;
        const auto Initial=static_cast<const FStock&>(Trial);
        Trial.BeginRaid();
        Trial.Drop(Bread,0);Trial.Drop(Slime,0);
        if(Trial.Qty[Bread] || Trial.Qty[Slime] || Trial.Forecast(0)!=3)return false;
        for(int i=0;i<3500 && Trial.Night();++i)Trial.Tick(.05f);
        if(Trial.Place!=EPlace::Fallen || Trial.Slain!=1 || Trial.Essence!=Initial.Essence+1)return false;
        Trial.BeginRaid(true);
        if(Trial.Index || Trial.Slain || Trial.Life!=Initial.Life || Trial.Essence!=Initial.Essence ||
            Trial.SlimeLevel!=2 || !Trial.HasTrap || !Trial.Orders[1].Paid || Trial.Placed[0] || Trial.Placed[1])
            return false;
        for(int i=0;i<Count;++i)if(Trial.Qty[i]!=Initial.Qty[i])return false;
        return true;
    }
    bool CheckRules()
    {
        FRun Market;Market.OpenDay();Market.Go(EPlace::Dusk);
        Market.Coins()=11;
        Market.Trade(Flour,2,1);
        const int OriginalHerbs=Market.Qty[Herb];
        Market.Trade(Herb,3,1);
        if(!Market.Formula || Market.Coins()!=9 || Market.Qty[Herb]!=OriginalHerbs)return false;
        const int OriginalMalt=Market.Qty[Malt];
        Market.Trade(Malt,2,1);
        if(Market.Qty[Malt]!=OriginalMalt+1 || Market.Coins()!=7)return false;
        for(int i=0;i<5;++i)Market.Trade(Flour,2,1);
        Market.BeginRaid();
        if(Market.Coins()!=1 || !Market.CanPlace(Gold,0))return false;

        FRun Queued;Queued.Day=2;Queued.OpenDay();Queued.BeginRaid();
        for(int i=0;i<400 && Queued.Leg==ELeg::Door;++i)Queued.Tick(.05f);
        if(Queued.Leg!=ELeg::Branch || Queued.Path!=1)return false;
        Queued.Drop(Gold,1);
        if(Queued.Coins()!=4 || Queued.Placed[1])return false;
        Queued.Drop(Gold,0);
        for(int i=0;i<1800 && Queued.Index==0;++i)Queued.Tick(.05f);
        if(Queued.Index!=1 || Queued.RouteChoice()!=0 || Queued.Coins()!=3)return false;

        FRun R;R.OpenDay();R.Orders[0].Paid=true;
        R.BeginRaid();
        if(R.EnemyMax!=16||R.EnemyAtk!=5||R.EnemyDef!=2)return false;
        R.Drop(Gold,0);R.Drop(Gold,0);
        if(R.Coins()!=3 || R.RouteChoice()!=0)return false;
        R.Recall(0);if(R.Coins()!=4||R.RouteChoice()!=1)return false;
        R.Life=1;R.BeginRaid();
        for(int i=0;i<2600 && R.Night();i++)R.Tick(.05f);
        if(R.Place!=EPlace::Fallen)return false;
        R.BeginRaid(true);
        if(R.Life!=1||R.Index!=0||R.EnemyLife!=16)return false;
        R.Day=2;R.OpenDay();R.Life=38;R.Orders[1].Paid=true;R.BeginRaid();
        if(R.EnemyMax!=15)return false;
        R.Drop(Bread,0);if(R.RouteChoice()!=0)return false;
        for(int i=0;i<3500 && R.Night();i++)R.Tick(.05f);
        return R.Place==EPlace::Books && R.Slain==2 && R.EnemyAtk==7 && R.Life==12;
    }

    bool CheckNewRules()
    {
        FRun R;R.Day=3;R.OpenDay();
        if(!Test(R.InBar() && R.Num==3 && R.StarterPack && R.Qty[Bloom] && R.Qty[Goo] && R.Qty[Nail],
                 TEXT("first recipe is available without tending")))return false;
        R.Qty[Greed]=2;R.Fine[0]=1;R.UseDose(Greed,true);
        if(!Test(R.Qty[Greed]==1 && R.Fine[0]==1,TEXT("reserve the fine dose when fulfilling an army order")))return false;
        R.Decide(true);
        for(int i=0;i<80;++i)R.Tick(.05f);
        if(!Test(R.WaitingForSale()==0 && R.Orders[1].State==EVisit::Waiting,
                 TEXT("counter blocks next arrival")))return false;
        R.Panel=EPanel::Guest;R.Talking=0;R.Tray=Ale;
        R.Qty[Dizzy]=1;R.Dose(Dizzy);R.Orders[0].Role=2;R.Fame=1;
        if(!Test(!R.ServeCounter() && R.Orders[0].Exposed && R.Qty[Dizzy]==0 && R.Qty[Ale]==3 && !R.Fame,
                 TEXT("failed inspection spends only the dose and reduces fame")))return false;
        if(!Test(R.ServeCounter() && R.Qty[Ale]==2 && R.Orders[0].Effect<0 && R.Coins()==8,
                 TEXT("clean replacement can be sold")))return false;
        R.Day=2;R.OpenDay();R.Decide(false);
        if(!Test(R.Place==EPlace::Morning && !R.ShutDays,TEXT("tutorial has no closure option")))return false;
        R.Decide(true);
        for(int i=0;i<R.Num;++i)R.Orders[i].Change(EVisit::Gone);
        R.Sales=R.Num;R.Tick(.1f);R.Prepare();R.Build(0);R.Build(1);
        R.Life=1;R.BeginRaid();
        for(int i=0;i<3400 && R.Night();++i)R.Tick(.05f);
        if(!Test(R.Place==EPlace::Fallen && R.Escaped==1 && R.Fame==2 && R.BonusGuest,
                 TEXT("treasure and defeat in one raid")))return false;
        R.BeginRaid(true);
        if(!Test(!R.Fame && !R.Escaped && !R.BonusGuest && R.HasBox(),
                 TEXT("retry restores fame, recruitment and the chest")))return false;
        R.Day=4;R.OpenDay();R.Decide(false);
        R.Day=5;R.OpenDay();R.Decide(false);R.Day=6;R.OpenDay();
        if(!Test(R.Num==2 && R.ShutDays==2,
                 TEXT("consecutive closures lower footfall")))return false;
        R.Go(EPlace::Shop);R.Sow(Bloom);R.Sow(Wheat);
        for(int i=0;i<4;++i)R.Orders[i].State=EVisit::Gone;
        R.Panel=EPanel::Bench;R.Slots=1<<Water;
        R.Tick(25.f);R.HarvestPlants();
        if(!Test(R.Place==EPlace::Shop && R.Slots && R.Qty[Wheat]==2 && R.Qty[Bloom]>=3,
                 TEXT("a busy workbench stays open after the last visit")))return false;
        R.ClearPanel();R.Tick(.1f);
        if(!Test(R.Place==EPlace::Dusk,
                 TEXT("close after returning to the counter")))return false;
        R.Qty[Slime]=1;R.Orders[0].Effect=Dizzy;R.Blueprint=0;R.BeginRaid();
        R.Drop(Ale,1);R.Path=1;R.EnterRoom();
        if(!Test(!R.Triggered && !R.Shield,
                 TEXT("a drink cannot trigger slime venom")))return false;
        R.BeginRaid(true);R.Drop(Slime,1);R.Path=1;R.EnterRoom();
        if(!Test(R.Triggered && R.Shield==2 && R.Fog==4 && R.EnemyLife==9,TEXT("slime activates poison")))return false;
        R.Leg=ELeg::Duel;R.Ward();
        if(!Test(R.Shield==2 && !R.FlashUsed,TEXT("casting ward cannot overwrite a potion effect")))return false;
        R.Qty[Slime]=0;R.HasTrap=true;R.Go(EPlace::Palace);
        const int Stored=R.Qty[Goo];R.Tend();R.Tend();
        return Test(R.Qty[Goo]==Stored+R.SlimeLevel,TEXT("colony produces once even after deployment"));
    }
    FVector2D ParkedPosition;
    int ParkedLife=0;
    bool Missing(ECmd C)const
    {
        return !Buttons.ContainsByPredicate([C](const auto& Hit){return Hit.Cmd==C;});
    }
    bool VisitKey(bool Press)
    {
        PC->InputKey(FInputKeyEventArgs(Viewport->Viewport,FInputDeviceId::CreateFromInternalId(0),
            EKeys::Tab,Press?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
        NextEvent=ReplayTime+.15f;return true;
    }
    bool CheckTravel()
    {
        FRun T;T.Day=2;T.OpenDay();T.Coins()=0;
        T.Panel=EPanel::Garden;T.Sow(Wheat);T.Tick(15);T.HarvestPlants();T.SellCrop(Wheat);T.SellCrop(Wheat);T.SellCrop(Wheat);
        if(!Test(!T.Qty[Wheat] && T.Coins()==2,TEXT("crop sales work from zero cash")))return false;
        T.Go(EPlace::Dusk);T.Prepare();T.Build(0);T.Build(1);T.Life=1;T.BeginRaid();
        T.Drop(Gold,0);T.Path=0;T.Hurt(99);
        if(!Test(T.Qty[WornCoat]==1 && T.Coins()==1,TEXT("temporary raid reward")))return false;
        T.SwitchView();T.Tick(12);
        if(!Test(!T.Qty[WornCoat] && T.InvasionPaused() && !T.Age,TEXT("pending loot and paused raid")))return false;
        T.Panel=EPanel::Garden;T.Sow(Bloom);T.Tick(21);T.HarvestPlants();T.SellCrop(Bloom);
        T.SwitchView();
        if(!Test(T.Qty[WornCoat]==1 && T.Coins()==2,TEXT("return materializes each earned item once")))return false;
        T.BeginRaid(true);
        if(!Test(!T.Qty[WornCoat] && !T.Loot(WornCoat) && T.Coins()==3 && T.Qty[Bloom]==1,
                 TEXT("retry restores lure and preserves farming only")))return false;
        T.Life=FStock::MaxLife;
        for(int i=0;i<3600 && T.Night();i++)T.Tick(.05f);
        if(!Test(T.RaidWon && T.Loot(WornSword)==1,TEXT("night receipt includes the defeated mercenary")))return false;
        const int Loss=T.RaidLoss,Spent=T.RaidSpending;
        T.SwitchView();
        T.Panel=EPanel::Forge;T.Recipe=Sword;T.Select(WornSword);T.Task=ETask::Craft;T.Finish();
        T.Trade(Flour,2,1);
        T.SwitchView();
        return Test(T.Place==EPlace::Books && T.Qty[Sword]==1 && !T.Qty[WornSword] &&
            T.Loot(WornSword)==1 && T.RaidLoss==Loss && T.RaidSpending==Spent,
            TEXT("forging and restocking after victory leaves the raid receipt intact"));
    }
    int KeyCount=0;
    bool VerifyKeys()
    {
        const FKey KeysToTry[]={EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::One};
        const int KeyIndex=KeyCount/2;
        const bool ReleaseKey=(KeyCount&1)!=0;
        if(ReleaseKey && !Test(Rate()==(KeyIndex+1)%5+1,TEXT("number key did not change time scale")))return false;
        PC->InputKey(FInputKeyEventArgs(Viewport->Viewport,FInputDeviceId::CreateFromInternalId(0),
            KeysToTry[KeyIndex],ReleaseKey?IE_Released:IE_Pressed,FPlatformTime::Cycles64()));
        NextEvent=ReplayTime+.12f;
        return ++KeyCount==10;
    }
    #include "InnB/InnBReplay.inl"
    #include "InnC/PlayWeek.inl"
