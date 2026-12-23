    // One remembered coordinate per adventurer. Read it before entering the
    // dungeon; posting the discovery cannot rewrite this run's decision.
    int ExpectedFire=-1, SeenFire=-1, Swings=0, ContactHit=0;
    bool Sipped=false, Fooled=false, Broken=false, Frightened=false, FireBlocked=false;
    float BurstAge=30, ReactionAge=30;
    FString Reaction;
    int ReactionIcon=-1;
    void React(int Art,const FString& Words)
    {
        ReactionAge=0;ReactionIcon=Art;Reaction=Words;
    }
    void EnterQuest()
    {
        int Role=Orders[Index].Role;
        ExpectedFire=FireIntel(Role);SeenFire=-1;
        Swings=ContactHit=0;
        Sipped=Fooled=Broken=Frightened=FireBlocked=false;
        BurstAge=ReactionAge=30;Reaction.Reset();
        if(Crusade()){EnemyMax+=4;EnemyLife=EnemyMax;++EnemyAtk;}
        EnemyAtk+=HeatTonight;
        if(Tampered(Sword))++EnemyAtk;
        if(Tampered(Coat))++EnemyDef;
        if(ReadTip(Role))
            React(MapArt,FString::Printf(TEXT("照%s的攻略，%s喝药！"),Profile(TipAuthor).Name,RoomTitle(ExpectedFire)));
        else if(ExpectedFire>=0)
            React(Potion,FString::Printf(TEXT("火抗留给%s，稳了！"),RoomTitle(ExpectedFire)));
        else if(HeatTonight)React(Sword,TEXT("有人回村报信了。今天动真格！"));
        else React(ChatArt,Role==0?TEXT("走上路！首杀是我的！"):Role==1?TEXT("出货就回村！"):
            Role==2?TEXT("这次千万别遇上雾……"):TEXT("听说这里掉金币？"));
    }
    bool Tampered(int I)const
    {
        const auto& O=Orders[Index];
        return Chronicle && O.Special && O.Paid && O.Want==I;
    }
    int PartyScore(int R,int Role)const
    {
        if(!Chronicle)return 0;
        if(R==1 && !Restored)return -100;
        int Score=R==0 && Role==0?3:0;
        if(Role==1 && HasBox() && R==1)Score+=3;
        if(FireIntel(Role)==R)Score+=2;
        if(Pin==R)Score+=3;
        return Score;
    }
    int BurnFor(int R)const
    {
        return Chronicle && R==FireSlot && R!=ExpectedFire?7:0;
    }
    void Burn(int R)
    {
        if(R==ExpectedFire)
        {
            Sipped=true;
            if(FireSlot!=R)
            {
                Fooled=true;
                React(Potion,R==2?TEXT("药喝完了，前厅的火呢？！"):TEXT("我都喝了，火房去哪儿了？！"));
            }
        }
        if(FireSlot!=R)return;
        SeenFire=R;BurstAge=0;
        if(R==ExpectedFire)
        {
            FireBlocked=true;React(Guard,TEXT("攻略没错！火抗刚好免掉这一击。"));return;
        }
        React(Spikes,Fooled?TEXT("火房搬到这儿了？！药白喝了！"):
            ExpectedFire>=0?TEXT("怎么提前喷火了？我还没喝药！"):TEXT("嘶……这间会喷火，记下来。"));
        ContactHit+=7;Hurt(7);
    }
    void TouchGate()
    {
        Leg=ELeg::Gate;Age=0;ContactHit=0;
        Burn(2);
    }
    bool RunsAway(int R)const
    {
        return Chronicle && Orders[Index].Role==2 && (Placed[R]&16)!=0;
    }
    void ReadDamage()
    {
        if(!Chronicle)return;
        ++Swings;
        if(Swings==1 && Tampered(Sword))
        {
            Broken=true;EnemyAtk-=4;
            React(WornSword,TEXT("刚磨的剑，一刀就卷刃了？！"));
        }
    }
    int PredictedLoss(int HP,int Miss,int R)const
    {
        if(Leg<=ELeg::Branch && RunsAway(R))return 0;
        if(Leg<=ELeg::Join)HP-=BurnFor(2);
        int Attack=EnemyAtk,Defence=EnemyDef,Turns=Swings,Loss=0;
        bool Turn=Leg!=ELeg::Duel || HeroTurn;
        while(HP>0)
        {
            if(Turn)
            {
                if(Miss)--Miss;
                else Loss+=FMath::Max(1,Attack-2);
                if(++Turns==1 && Tampered(Sword))Attack-=4;
            }
            else
            {
                HP-=FMath::Max(1,8-Defence);
                if(Tampered(Coat))Defence=FMath::Max(0,Profile(Orders[Index].Role).Def-1);
            }
            Turn=!Turn;
        }
        return Loss;
    }
    void WritePost()
    {
        const int Role=Orders[Index].Role;
        const FString RouteName=RoomTitle(Path);
        const FString FireName=RoomTitle(SeenFire);
        if(SeenFire>=0)
        {
            Guild.KnownFire[Role]=Guild.Published=SeenFire;
            Guild.Reporter=Role;
        }
        else if(Fooled)
        {
            Guild.KnownFire[Role]=-1;
            if(Guild.Published==ExpectedFire)Guild.Published=Guild.Reporter=-1;
        }
        if(Broken || Triggered)Guild.WaryMask|=1<<Role;
        if(Fooled)++Guild.Misled;
        FString Title,Body;
        int Art=Revive;
        if(Frightened)
        {
            Guild.Heat=FMath::Min(2,Guild.Heat+1);
            Title=TEXT("撤！我去喊骑士团");Art=Mist;
            Body=RouteName+TEXT("全是雾。已报信，下次来袭全队攻击 +1。");
        }
        else if(Escape)
        {
            ++Guild.RichReturns;
            Title=TEXT("下路出货了！我带新人再刷");Art=ChestArt;
            Body=TEXT("带宝回村。工会名望 +2，明早多一位客人。");
        }
        else if(Broken)
        {
            Title=Tampered(Sword)?TEXT("好剑。一刀就卷刃"):TEXT("新皮甲，挨一下就散了");Art=Tampered(Sword)?WornSword:WornCoat;
            Body=Fooled?TEXT("连火房都搬了！下次验货 +20。"):TEXT("老板娘说保修到下本。下次验货 +20。");
        }
        else if(Fooled)
        {
            Title=ReadTip(Role)?TEXT("你们谁写的攻略？出来！"):TEXT("昨天的攻略过期了！");Art=MapArt;
            Body=SeenFire>=0?FString::Printf(TEXT("在%s白喝一瓶。火房移到了%s！"),RoomTitle(ExpectedFire),*FireName):
                FString::Printf(TEXT("%s根本没有火！我白白浪费一瓶药。"),RoomTitle(ExpectedFire));
        }
        else if(FireBlocked)
        {
            Title=TEXT("攻略实测有效 · 火抗免伤");Art=Guard;
            Body=FireName+TEXT("没变。可惜没挡住最后的 BOSS。");
        }
        else if(Triggered)
        {
            Art=Effect;
            Title=Effect==Dizzy?TEXT("史莱姆一跳我就头晕"):TEXT("我怎么又去捡钱了？");
            Body=Effect==Dizzy?TEXT("进房眩晕，少打两次。老板娘那杯酒有问题。"):TEXT("没忍住追着金币跑，白白少打一次。");
        }
        else if(SeenFire>=0)
        {
            Title=FireName+TEXT("有火！下次别忘带药");Art=Potion;
            Body=Day==1?TEXT("村口刚复活，剑和甲都爆了。明天得去酒馆买把剑。"):
                TEXT("我把位置记下了，下次进这间房之前先喝火抗。");
        }
        else
        {
            Title=RouteName+TEXT("翻车，村口复活中");Art=Soul;
            Body=TEXT("装备又爆了。这家酒馆收不收回头客？");
        }
        if(Triggered && Art!=Effect)Body+=Effect==Dizzy?TEXT("  眩晕生效。"):TEXT("  贪婪生效。");
        if(SeenFire>=0 && !Title.Contains(FireName) && !Body.Contains(FireName))Body+=TEXT("  火在")+FireName+TEXT("。");
        Guild.Add({Day,Role,Path,Art,Title,Body});
    }
