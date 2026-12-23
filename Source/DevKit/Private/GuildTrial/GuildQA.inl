    // Development replays use the real viewport path and the same EKeys as the player.
    // No OS cursor movement, no direct dispatch of gameplay commands.
    FString Case;
    float ReplayTime=0, NextEvent=0, MarkTime=0;
    int32 Phase=0, HitCount=0;
    bool Stopping=false;
    TSet<FString> Photos;
    void InitReplay()
    {
        FParse::Value(FCommandLine::Get(),TEXT("GuildQA="),Case);
    }
    void Snap(const FString& Tag)
    {
        if (Photos.Contains(Tag) || FScreenshotRequest::IsScreenshotRequested())return;
        FString Dir=FPaths::ProjectSavedDir()/TEXT("GuildQA");
        IFileManager::Get().MakeDirectory(*Dir,true);
        const auto Path=FPaths::ConvertRelativePathToFull(Dir/(Tag+TEXT(".png")));
        FScreenshotRequest::RequestScreenshot(Path,true,false);
        Photos.Add(Tag);
        UE_LOG(LogGuildTrial,Display,TEXT("Shot %s"),*Path);
    }
    void QAEnd(bool Pass,const FString& Reason)
    {
        const auto& S=Game();
        UE_LOG(LogGuildTrial,Display,TEXT("QA %s %s | %s | stage=%d life=%d money=%d sales=%d essence=%d kills=%d gas=%d sugar=%d deflect=%d fled=%d threat=%d bait=%d blind=%d avoided=%d pointer=%d faults=%d"),
            *Case,Pass && !Faults?TEXT("PASS"):TEXT("FAIL"),*Reason,int32(S.Stage),S.Life,S.Gold,S.Sales,S.Essence,S.Deaths,
            S.Gas,S.Tricked,S.Resisted,S.Fled,S.Threat,S.Lured,S.Casts,S.Misses,HitCount,Faults);
        Stopping=true;
        NextEvent=ReplayTime+.65f;
    }
    void SimKey(FKey K,EInputEvent Action)
    {
        PC->InputKey(FInputKeyEventArgs(Viewport->Viewport,FInputDeviceId::CreateFromInternalId(0),
            K,Action,FPlatformTime::Cycles64()));
    }
    bool Gesture(FVector2D Pos,bool Right,ECmd Expected=ECmd::None,bool HoverOnly=false)
    {
        auto& Slate=FSlateApplication::Get();
        FWidgetPath Path;
        if(!Root || !Slate.GeneratePathToWidgetUnchecked(Root.ToSharedRef(),Path))return false;
        const auto& G=Path.Widgets.Last().Geometry;
        const auto Local=Pixels(Pos,G.GetLocalSize());
        const FVector2f At=G.LocalToAbsolute(FVector2f(Local));
        const TArray<TSharedRef<SWindow>> Windows={Path.GetWindow()};
        const auto Route=Slate.LocateWindowUnderMouse(At,Windows,false,0);
        if(!Route.ContainsWidget(Root.Get()))return false;
        if (Expected!=ECmd::None && Find(Pos)!=Expected)
        {
            QAEnd(false,FString::Printf(TEXT("obstructed command %d by %d"),int32(Expected),int32(Find(Pos))));
            return false;
        }
        const bool Previous=Slate.GetHandleDeviceInputWhenApplicationNotActive();
        Slate.SetHandleDeviceInputWhenApplicationNotActive(true);
        auto K=Right?EKeys::RightMouseButton:EKeys::LeftMouseButton;
        const TSet<FKey> Down={K},Up;
        Slate.RoutePointerMoveEvent(Route,FPointerEvent(FSlateApplication::CursorPointerIndex,At,At-FVector2f(1,0),Up,
            EKeys::Invalid,0,FModifierKeysState()),false);
        if (HoverOnly)
        {
            Slate.SetHandleDeviceInputWhenApplicationNotActive(Previous);
            return true;
        }
        Slate.RoutePointerDownEvent(Route,FPointerEvent(FSlateApplication::CursorPointerIndex,At,At,Down,K,0,FModifierKeysState()));
        Slate.RoutePointerUpEvent(Route,FPointerEvent(FSlateApplication::CursorPointerIndex,At,At,Up,K,0,FModifierKeysState()));
        Slate.SetHandleDeviceInputWhenApplicationNotActive(Previous);
        ++HitCount;NextEvent=ReplayTime+.21f;
        return true;
    }
    bool Press(ECmd Cmd)
    {
        if (FScreenshotRequest::IsScreenshotRequested())return false;
        for (const auto& Hit:Buttons)
        {
            if (Hit.Cmd==Cmd)
                return Gesture((Hit.Min+Hit.Max)*.5,Cmd==ECmd::Villager || Cmd==ECmd::Barrel || Cmd==ECmd::Knight || Cmd==ECmd::Wizard,Cmd);
        }
        return false;
    }
    bool Replaying=false, TriedPause=false, SawConcurrent=false, SlowChecked=false, ShoppedFirst=false;
    int32 WalkPhase=0;
    float MarkClock=0, OriginX=0;
    bool Photo(const TCHAR* Tag)
    {
        if (Photos.Contains(Tag))return false;
        Snap(Tag);return true;
    }
    bool Check(bool Ok,const TCHAR* Why)
    {
        if (!Ok)QAEnd(false,Why);
        return Ok;
    }
    bool FastCase() const {return Case==TEXT("Retry") || Case==TEXT("Honest");}
    void TestFlow()
    {
        auto& S=Game();
        const bool Slow=Case==TEXT("Learn"), Hazard=FastCase() && !Replaying;
        if(FScreenshotRequest::IsScreenshotRequested())return;
        if (Case==TEXT("Prep") && S.Stage==EStage::Ready)
        {
            if(Photo(TEXT("ready")))return;
            QAEnd(true,TEXT("defenses placed"));return;
        }
        if (Phase==1)
        {
            if (!Check(Overlay==ECmd::Pause && FMath::Abs(S.Played-MarkClock)<.05f,TEXT("pause advanced")))return;
            if (Photo(TEXT("pause")))return;
            if (Gesture(Project(Set.RoomPoint(RoomX,MainY,20)),false,ECmd::None,true))Phase=6;return;
        }
        if (Phase==6)
        {
            if (!Check(Overlay==ECmd::Pause && FMath::Abs(S.Played-MarkClock)<.05f,TEXT("inspection advanced")))return;
            if (Photo(TEXT("inspect")))return;
            if (Slow) {TapKey(EKeys::F1);Phase=2;}
            else if (Press(ECmd::Journal))Phase=2;
            return;
        }
        if (Phase==2)
        {
            if (!Check(Overlay==ECmd::Journal && FMath::Abs(S.Played-MarkClock)<.05f,TEXT("book advanced")))return;
            if (Photo(TEXT("book")))return;
            if (Slow) {TapKey(EKeys::F1);Phase=3;}
            else if (Press(ECmd::Resume))Phase=3;
            return;
        }
        if (Phase==3)
        {
            if (!Check(Overlay==ECmd::Pause,TEXT("book should return to pause")))return;
            if (Press(ECmd::Resume))Phase=0;
            return;
        }
        if (Phase==4)
        {
            if (!Check(Overlay==ECmd::None && Pace==0 && S.RaidTime-MarkClock>.85f && S.RaidTime-MarkClock<1.23f,
                TEXT("half speed failed"))) return;
            TapKey(EKeys::Two);Phase=0;return;
        }
        if (Phase==10 || Phase==11)
        {
            if(!Check(Overlay==ECmd::Pause && S.Talking==Knight && FMath::Abs(S.Played-MarkClock)<.05f,
                      TEXT("tavern pause lost the order")))return;
            if (Phase==10)
            {
                if (Gesture(Project(Set.InnPoint(FStage::GuestPlace(Knight),82)),false,ECmd::None,true))Phase=11;
                return;
            }
            if(Photo(TEXT("inn-inspect")))return;
            TapKey(EKeys::Escape);Phase=0;return;
        }
        if (Phase>=20){CheckMenu();return;}
        if (S.Over())
        {
            if (S.Stage==EStage::Lost)
            {
                if (Photo(TEXT("lost")))return;
                if(!Check(Hazard && S.Resisted && !S.Gas && S.Sales==3 && S.Life==0,TEXT("unexpected loss")))return;
                if (Case==TEXT("Honest")){QAEnd(true,TEXT("true elixir and ignored defense"));return;}
                if (Press(ECmd::Retry))Replaying=true;
                return;
            }
            if(Photo(TEXT("ending")))return;
            if (!Check(!Hazard && SawConcurrent && S.Remembered && S.Tricked && !S.Resisted &&
                S.Sales==3 && S.Beer==0 && S.Life>0 && S.Misses>0 && S.Casts>=(Replaying?1:2) && S.Guests[Knight].Sold==EOffer::Syrup,
                TEXT("story outcome mismatch")))return;
            if (Case==TEXT("Fires"))
            {
                QAEnd(!S.Gas && !S.Fled && S.Deaths==4 && S.Threat==0 && S.Essence==4 &&
                    !S.Fooled && S.Gold==10,TEXT("unchanged fire and normal ale"));return;
            }
            if (!Check(S.Gas && S.Fooled && S.Fled && S.Threat==10 && S.Deaths==3 && S.Essence==2 &&
                       S.Gold==(S.Lured?7:8),TEXT("gas or accounting mismatch")))return;
            if (Slow){if(Press(ECmd::Journal))Phase=20;return;}
            QAEnd(true,Replaying?TEXT("lost, returned to inn, changed and won"):TEXT("tavern consequences"));return;
        }
        if (Overlay!=ECmd::None){QAEnd(false,TEXT("unexpected overlay"));return;}
        switch(S.Stage)
        {
        case EStage::Ruin:
            if (Photo(TEXT("ruin")))return;
            if(Slow && S.Played<24.f)return;
            Press(ECmd::Fix);break;
        case EStage::Empty:
            if(S.Played-S.Built<1.2f || Photo(TEXT("repair")))return;
            Press(ECmd::Fire);break;
        case EStage::Lit:
            if(Photo(TEXT("guard")))return;
            Press(ECmd::Guard);break;
        case EStage::Ready:
            if(Photo(TEXT("ready")))return;
            Press(ECmd::Open);break;
        case EStage::Raid:
            if(FastCase() && Pace!=2) {TapKey(EKeys::Three);return;}
            if (S.Heroes[0].Visible() && S.Heroes[1].Visible())SawConcurrent=true;
            if (!S.ReturnRaid && S.Remembered && S.RaidTime<22.f &&
                !Check(S.Heroes[1].Leg==ELeg::Pending,TEXT("two lessons overlapped")))return;
            if (!S.ReturnRaid && S.RaidTime>2 && !TriedPause)
            {
                TriedPause=true;MarkClock=S.Played;Phase=1;TapKey(EKeys::SpaceBar);NextEvent=ReplayTime+1.25f;return;
            }
            if (Slow && S.RaidTime>7 && !SlowChecked)
            {
                SlowChecked=true;MarkClock=S.RaidTime;Phase=4;TapKey(EKeys::One);NextEvent=ReplayTime+2.f;return;
            }
            if(!S.ReturnRaid && S.Remembered && S.Heroes[0].Age>1.25f)Snap(TEXT("burn"));
            if(S.CanBait())
            {
                if(S.Heroes[1].Age<5.2f || Photo(TEXT("bait")))return;
                if(!Hazard){if(Slow)TapKey(EKeys::Q);else Press(ECmd::Bait);}
                return;
            }
            if(S.Lured && !S.ReturnRaid && S.Heroes[1].Leg==ELeg::ToRoom && S.Heroes[1].Progress()>.56)
                Snap(TEXT("detour"));
            if(S.GuardHP<12 && S.Heroes[1].Leg==ELeg::Room)Snap(TEXT("intercept"));
            if(S.ReturnRaid && S.Fooled && S.Heroes[0].Age>1.1f)Snap(TEXT("memory"));
            if(S.ReturnRaid && S.Tricked && S.Heroes[0].Age>1.1f)Snap(TEXT("sugar"));
            if(S.ReturnRaid && S.Resisted && S.Heroes[0].Age>1.1f)Snap(TEXT("elixir"));
            if(S.ReturnRaid && S.Heroes[1].Leg==ELeg::Flee && S.Heroes[1].Age>2)Snap(TEXT("flee"));
            if (S.Siege())
            {
                if(Photo(S.ReturnRaid?TEXT("return-throne"):TEXT("throne")))return;
                if(S.CanBlind() && !Hazard)
                {
                    if(S.ReturnRaid)TapKey(EKeys::Q);else Press(ECmd::Blind);return;
                }
                if(S.Blind>3 && S.Misses)Snap(TEXT("blind"));
                if(!S.Shield && Hazard)Snap(TEXT("no-shield"));
            }
            break;
        case EStage::Rescue:
            if(Photo(TEXT("rescue")))return;
            if(!Check(S.Remembered && S.Deaths==2 && S.Essence==2 && S.Loot==2 && S.Lured!=Hazard &&
                S.GuardHP==(Hazard?12:4) && S.Life>0 && SawConcurrent,TEXT("first defense mismatch")))return;
            Press(ECmd::Portal);break;
        case EStage::Plan:
            if (S.Inn())TestInn(Hazard);
            else if (!S.AllServed())
            {
                if (!Check(Slow && S.Guests[Knight].Spoke && !S.Guests[Knight].Served && S.Sales==1,
                           TEXT("unexpected early return")))return;
                if (Photo(TEXT("peek")))return;
                Press(ECmd::Portal);
            }
            else
            {
                if (!Check(S.Guests[Knight].Spoke && S.Guests[Mage].Spoke && S.Sales==3,TEXT("missed clues")))return;
                if (!Hazard && Case!=TEXT("Fires") && !S.Gas)
                {
                    if (Photo(TEXT("old-fire")))return;
                    Press(ECmd::Remodel);return;
                }
                if(S.Gas && Slow && !ShoppedFirst)
                {
                    if (!Check(S.Gold==7 && S.Essence==1,TEXT("swap cost wrong")))return;
                    if (Press(ECmd::Remodel))ShoppedFirst=true;
                    return;
                }
                if (S.Gas && Photo(TEXT("gas")))return;
                Press(ECmd::Open);
            }
            break;
        default:break;
        }
    }
    void TestInn(bool Hazard)
    {
        auto& S=Game();
        const bool Slow=Case==TEXT("Learn");
        if (S.AllServed())
        {
            if (S.LocalTime-S.Paid<4.f || Photo(TEXT("sold")))return;
            Press(ECmd::Portal);return;
        }
        if (!S.Guests[Local].Served)
        {
            if(!S.ActiveGuest(Local))return;
            if (Photo(TEXT("inn")))return;
            if(Slow && WalkPhase==0)
            {
                OriginX=S.Position.X;
                if(Gesture(Project(Set.InnPoint({-360,84},2)),false))WalkPhase=1;
                return;
            }
            if(Slow && WalkPhase==1)
            {
                if(S.Job!=EJob::Idle)return;
                if(!Check(FMath::Abs(S.Position.X-OriginX)>150,TEXT("floor pick lost")))return;
                WalkPhase=2;
            }
            if(Slow && WalkPhase==9)
            {
                SimKey(EKeys::D,IE_Released);
                if(!Check(S.Job==EJob::Idle && S.Position.X>OriginX+20 && S.Beer==0 && !S.Cooked,
                          TEXT("manual movement did not take over brewing")))return;
                WalkPhase=3;
            }
            if(Slow && WalkPhase==8)
            {
                if(!Check(S.Job==EJob::Idle && S.Talking==Local && S.Sales==0 && S.Beer==2,
                          TEXT("escape did not cancel service")))return;
                WalkPhase=4;
            }
            if (S.Talking==INDEX_NONE){Press(ECmd::Villager);return;}
            if(S.Job==EJob::Brew)
            {
                if(Slow && WalkPhase==2)
                {
                    OriginX=S.Position.X;WalkPhase=9;
                    SimKey(EKeys::D,IE_Pressed);NextEvent=ReplayTime+.55f;
                    return;
                }
                if(S.Route.IsEmpty() && S.Work>1.f)Snap(TEXT("brew"));
                return;
            }
            if (S.Job==EJob::Serve)
            {
                if(Slow && WalkPhase==3)
                {
                    TapKey(EKeys::Escape);WalkPhase=8;
                    return;
                }
                if(S.Route.IsEmpty())Snap(TEXT("serve"));
                return;
            }
            if (!S.Beer)
            {
                if(Photo(TEXT("order")))return;
                Press(ECmd::Barrel);return;
            }
            if (!Check(S.Beer==2 && S.Sales==0 && S.Gold==S.SavedGold,TEXT("cancel or brew inventory")))return;
            Press(ECmd::Serve);return;
        }
        if (S.Busy())return;
        if (S.Talking==INDEX_NONE)
        {
            if(!S.Guests[Mage].Served && !S.ActiveGuest(Mage))return;
            if(Photo(TEXT("visitors")))return;
            if(Case==TEXT("Fires") && !S.Guests[Mage].Served)Press(ECmd::Wizard);
            else Press(S.Guests[Knight].Served?ECmd::Wizard:ECmd::Knight);
            return;
        }
        if (S.Talking==Knight)
        {
            if (Photo(TEXT("knight")))return;
            if (Slow && WalkPhase==4)
            {
                MarkClock=S.Played;
                WalkPhase=5;NextEvent=ReplayTime+25.f;return;
            }
            if (Slow && WalkPhase==5)
            {
                if(!Check(S.Played-MarkClock>24.f && S.ActiveGuest(Knight) && S.ActiveGuest(Mage),
                        TEXT("timed out a guest")))return;
                MarkClock=S.Played;WalkPhase=7;Phase=10;TapKey(EKeys::SpaceBar);return;
            }
            if(Slow && WalkPhase==7)
            {
                if(Press(ECmd::Portal))WalkPhase=6;
                return;
            }
            if (S.Cart==EOffer::None){Press(ECmd::Potion);return;}
            if (S.Cart==EOffer::Elixir && !Hazard){Press(ECmd::Fake);return;}
            if (!Hazard && Photo(TEXT("fake")))return;
        }
        else
        {
            if (S.Cart==EOffer::None)
            {
                Press(Hazard || Case==TEXT("Fires")?ECmd::Ale:ECmd::Bitter);return;
            }
            if(Photo(TEXT("mage")))return;
        }
        Press(ECmd::Serve);
    }
    void CheckMenu()
    {
        if(Phase==20)
        {
            if(Photo(TEXT("final-log")))return;
            if(Press(ECmd::Previous))Phase=21;
        }
        else if(Phase==21)
        {
            if(!Check(BookPage==1,TEXT("earlier records unavailable")))return;
            if(Press(ECmd::Later))Phase=22;
        }
        else if(Phase==22)
        {
            if(!Check(BookPage==0,TEXT("later records unavailable")))return;
            if(Press(ECmd::Resume))Phase=23;
        }
        else if(Phase==23)
        {
            if (Press(ECmd::Restart))Phase=24;
        }
        else if(Phase==24)
        {
            if (Press(ECmd::Confirm))Phase=25;
        }
        else QAEnd(Game().Stage==EStage::Ruin && Game().Sales==0 && Game().Life==Game().MaxLife &&
                Game().Record.Num()==1 && !Game().Gas && !Game().Remembered,TEXT("wait, handoff, book and restart"));
    }
    FKey Released;
    void TapKey(const FKey& Key)
    {
        SimKey(Key,IE_Pressed); Released=Key;
    }
    void Replay(float Dt)
    {
        if (const auto* Loading=Set.World->GetGameInstance()->GetSubsystem<ULoadingScreenManager>())
            if (Loading->GetLoadingScreenDisplayStatus()) return;
        if (Released.IsValid()){SimKey(Released,IE_Released);Released=FKey();}
        ReplayTime+=Dt;
        if (ReplayTime<1.65f || ReplayTime<NextEvent)return;
        if (Stopping){FPlatformMisc::RequestExit(false);return;}
        if (ReplayTime>370 || Faults>0)
        {
            Snap(TEXT("fault"));
            QAEnd(false,FString::Printf(TEXT("timeout phase=%d stage=%d inn=%d job=%d talking=%d"),Phase,
                int32(Game().Stage),Game().Inn(),int32(Game().Job),Game().Talking));return;
        }
        NextEvent=ReplayTime+.10f;
        if (Case==TEXT("Stage"))
        {
            Snap(TEXT("start"));
            if (ReplayTime>2.7f)QAEnd(Game().Stage==EStage::Ruin,TEXT("loaded"));
        }
        else TestFlow();
    }
