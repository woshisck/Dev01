    bool RaidWon=false;
    bool Tutorial()const{return Day<=3;}
    const FDesk& BarDesk()const{return InBar()?static_cast<const FDesk&>(*this):Other;}
    const FDesk& KeepDesk()const{return InBar()?Other:static_cast<const FDesk&>(*this);}
    bool InvasionPaused()const{return InBar() && Other.Place==EPlace::Keep;}
    bool ReadyToFight()const
    {
        const auto& Bar=BarDesk();
        return !RaidWon && KeepDesk().Place==EPlace::Plan && Bar.Place==EPlace::Dusk &&
            !Bar.Busy() && (Day>1 || Baking);
    }
    bool CanVisit()const
    {
        return Place!=EPlace::Letter && Place!=EPlace::Report && Place!=EPlace::Fallen &&
            Place!=EPlace::Rumor && Panel!=EPanel::Shut;
    }
    // Do not let a retry duplicate loot from this unfinished raid. Only the
    // inventory available at retreat can be used for intermission production.
    int Reserved[Count]={},OnReturn[Count]={};
    void SwitchView()
    {
        if(!CanVisit())return;
        if(Night())
        {
            for(int i=0;i<Count;++i)
            {
                Reserved[i]=FMath::Max(0,Qty[i]-BeforeRaid.Qty[i]);
                Qty[i]-=Reserved[i];
                OnReturn[i]=Qty[i];
            }
        }
        else if(InvasionPaused())
        {
            for(int i=0;i<Count;++i)
            {
                BeforeRaid.Qty[i]+=Qty[i]-OnReturn[i];
                Qty[i]+=Reserved[i];
                Reserved[i]=0;
            }
        }
        Swap(static_cast<FDesk&>(*this),Other);
        if(Counter() && Magic>=0 && !Qty[Magic])Magic=-1;
        if(Counter() && Tray>=0 && !Qty[Tray])Tray=-1;
    }
    // A task started at the other location finishes off camera. If an item
    // was used in the meantime, leave the remaining ingredients untouched.
    void BackgroundWork(float Dt)
    {
        if(!Other.Busy())return;
        Other.Work+=Dt;
        if(Other.Work<Duration(Other.Task))return;
        const bool ProtectSupply=Night();
        int Before[Count];
        if(ProtectSupply)for(int i=0;i<Count;++i)Before[i]=Qty[i];
        Swap(static_cast<FDesk&>(*this),Other);
        Finish();
        Swap(static_cast<FDesk&>(*this),Other);
        if(ProtectSupply)
            for(int i=0;i<Count;++i)BeforeRaid.Qty[i]+=Qty[i]-Before[i];
        if(Counter() && Magic>=0 && !Qty[Magic])Magic=-1;
        if(Counter() && Tray>=0 && !Qty[Tray])Tray=-1;
    }
    bool CanSellCrop(int I)const
    {
        return InBar() && Panel==EPanel::Garden && (I==Wheat || I==Bloom) && Qty[I]>0;
    }
    void SellCrop(int I)
    {
        if(!CanSellCrop(I))return;
        --Qty[I];++Coins();++Revenue;
        Say(FString::Printf(TEXT("农户收走一份%s，金币 +1。"),Goods[I].Name),2.f);
    }
