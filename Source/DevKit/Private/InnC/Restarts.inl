    // Only C stores local progress. A replay of a board restores its uncharged
    // layout, inventory, orders and previous reviews as a single operation.
    TOptional<FRun> DayStart,BeforePlan;
    bool OnDisk=false;
    void LoadDawn()
    {
        if(!S.Chronicle)return;
        FRun Loaded;
        if(FDawnFile::Read(Loaded) && Loaded.Day>1)
        {
            DayStart=MoveTemp(Loaded);OnDisk=true;
            UE_LOG(LogInnB,Display,TEXT("Chronicle resume available day=%d"),DayStart->Day);
        }
    }
    void StartDay()
    {
        if(S.Chronicle)
        {
            OnDisk=FDawnFile::Save(S);
            if(!OnDisk)UE_LOG(LogInnB,Warning,TEXT("Failed to store Flow C dawn %d"),S.Day);
        }
        S.OpenDay();
        if(S.Chronicle)
        {
            DayStart=S;BeforePlan.Reset();
            UE_LOG(LogInnB,Display,TEXT("Chronicle dawn day=%d saved=%d"),S.Day,int(OnDisk));
        }
    }
    void ShowRun()
    {
        Selected=Drag=PlanCard=PlanChoice=-1;DoneAge=ReturnAge=RippleAge=10;
        CanHint=false;LastDone=ETask::Idle;Tuning=Overlay=ECmd::None;
        Buttons.Reset();Place();Frame();Sync(1.f);Bell(3);
    }
    void BackToMorning()
    {
        if(!S.Chronicle || !DayStart.IsSet())return;
        Stop();S=DayStart.GetValue();BeforePlan.Reset();ShowRun();
    }
    void BackToPlan()
    {
        if(!S.Chronicle || !BeforePlan.IsSet())return;
        Stop();S=BeforePlan.GetValue();ShowRun();
        S.Say(TEXT("已恢复开战前的库存和布置。可以先点撤销。"),5);
    }
