    // The journey suite starts on page one with the player's real ten coins.
    // Exercise both mouse buttons on both physical props and their labels.
    bool MakeFor(int I,int Total)
    {
        if(S.Data.Qty(Product(I))>=Total)return true;
        if(SlidingKitchen())return false;
        if(!S.Backstage){Click(EAct::Passage);return false;}
        const int Requested=S.Data.Qty(Product(I));
        const bool Right=(Requested+I)%2==0;
        if(!Requested && I==0)Pointer(Screen({-804.,453.},143.),Right);
        else if(!Requested && I==1)Pointer(Screen({-812.,-454.},140.),Right);
        else for(auto H:Hits)if(H.Act==EAct::Take && H.Param==I)
        {Pointer(H.Center(),Right,false,nullptr,Requested==1);break;}
        return false;
    }
    bool MoveItem(EItem Item,EAct Target,int Param)
    {
        for(const auto& H:Hits)if(H.Act==Target && H.Param==Param)
        {
            const V2 Q=H.Center();
            return DragOver(Item,Q);
        }
        return false;
    }
    bool InsertItem(EItem Item,int Index)
    {
        if(!MoveItem(Item,EAct::PotSlot,Index))
        {
            if(S.RibbonStart>0)Pointer({88,824},false,false,nullptr,false,1.f);
            return false;
        }
        return true;
    }
    // Optional 30 fps take from an actual service. The standard Journey
    // replay continues with the same guests and inventory after Home.
    int LensFrame=0;
    #include "GuildTrial/Dusk/Review.inl"
    bool CameraTake()
    {
        if(JoinStep>0 && !VisitedThroughGlass && S.RoomView==6)
        {
            for(const auto& Face:Set.Faces)if(Face.Visible && Face.Side>=0 && Face.Fade>.0 && Face.Fade<1.)
                {VisitedThroughGlass=true;break;}
        }
        if(RecordTurn() || DuskFilm())return true;
        if(Case!=TEXT("Journey") || Phase!=10 || S.Beat!=EBeat::Mix ||
            !FParse::Param(FCommandLine::Get(),TEXT("JourneyCamera")) || Stop)return false;
        if(!LensFrame && Elapsed<Next)return true;
        if(LensFrame==240)return false;
        const int Frame=LensFrame++;
        if(!Require(S.Position.Equals(HostSpot,1.) && !S.OnStairs() && S.Way.IsEmpty(),TEXT("lens moved host")))return true;
        if(Frame==12)KeyEvent(EKeys::S,IE_Pressed);
        if(Frame==65)KeyEvent(EKeys::S,IE_Released);
        if(Frame==79 && !Require(S.Backstage,TEXT("continuous kitchen pan")))return true;
        if(Frame==79 || Frame==86 || Frame==112 || Frame==183 || Frame==215)Tap(EKeys::B);
        if(Frame==105 && !Require(S.Backstage,TEXT("interrupted kitchen move")))return true;
        if(Frame==135 && !Require(!S.Backstage,TEXT("return to hall")))return true;
        if(Frame==136 || Frame==140 || Frame==144)Pointer({800,449},false,false,nullptr,false,1.f);
        if(Frame==150)KeyEvent(EKeys::D,IE_Pressed);
        if(Frame==172)KeyEvent(EKeys::D,IE_Released);
        if(Frame==182 && !Require(Pan.X>245 && Zoom<.76,TEXT("off-centre zoom")))return true;
        if(Frame==205 && !Require(S.Backstage && Zoom<.76,TEXT("B lost zoom")))return true;
        if(Frame==234)Tap(EKeys::Home);
        const auto Centre=Set.LocalXY(View.Focus);
        UE_LOG(LogGuildTrial,Display,TEXT("Journey lens %03d | %.3f %.3f %.3f %.3f %.3f %d"),
            Frame,Centre.X,Centre.Y,View.Pitch,View.Fov,View.Width,int(S.Backstage));
        Capture(FString::Printf(TEXT("lens-%03d"),Frame));
        return true;
    }
    void JourneyInn()
    {
        using E=EAct;using It=EItem;using K=FRun::EPage;
        auto To=[&](bool Did){if(Did)++Phase;};
        if(!Require(!S.OnStairs() && S.Way.IsEmpty() && S.Position.Equals(HostSpot,1.),TEXT("kitchen moved host")))return;
        if(SlidingKitchen())return;
        switch(Phase)
        {
        case 7:
        {
            if(!Require(S.Have(It::WeakPotion) && S.Data.Souls==1 && S.Data.HP==50 && S.Bag==EBag::Inn &&
                S.Data.Qty(It::Ale)==3 && S.Data.Qty(It::Bread)==2 && !S.Backstage,TEXT("opening warehouse")))return;
            if(Shot(TEXT("18-order")))return;
            const V2 DragTo(920,487);
            To(Pointer({800,450},false,false,&DragTo,false,0.f,true));break;
        }
        case 8:
            if(!Require(!Panning && Pan.Size()>60. && Drag==It::None,TEXT("middle pan or capture")))return;
            To(Pointer({800,450},false,false,nullptr,false,1.f));break;
        case 9:
            if(!Require(Zoom<.95 && View.Width<2700.,TEXT("wheel zoom")))return;
            if(!Shot(TEXT("18b-pan-zoom"))){Tap(EKeys::Home);++Phase;}
            break;
        case 10:
            if(!Require(Pan.IsNearlyZero() && Zoom==1.,TEXT("home framing")))return;
            Phase=12;break;
        case 12:To(DragOver(It::Bread,Screen(S.Heroes[A].At,110.)));break;
        case 13:
            if(!Require(S.Data.Gold==20 && S.Data.Qty(It::Bread)==2,TEXT("wrong order consumed food")))return;
            To(DragOver(It::Ale,Screen(S.Heroes[A].At,110.)));break;
        case 14:To(DragOver(It::Ale,Screen(S.Heroes[A].At,110.)));break;
        case 15:
            if(!Require(S.Data.Gold==22 && S.Data.Qty(It::Ale)==2 && !S.Happy(A),TEXT("duplicate ale")))return;
            if(!Shot(TEXT("21-duplicate")))To(DragOver(It::Bread,Screen(S.Heroes[C].At,110.)));
            break;
        case 16:To(DragOver(It::Bread,Screen(S.Heroes[C].At,110.)));break;
        case 17:
            if(!Require(S.Data.Gold==24 && S.Data.Qty(It::Bread)==1 && !S.Happy(C),TEXT("duplicate bread")))return;
            To(MoveItem(It::Ale,E::Item,int(It::Bread)));break;
        case 18:
            if(!Require(S.Marked && S.Knows(It::Stretch) && S.Have(It::Stretch) && !S.Have(It::Bread) &&
                S.Have(It::WeakPotion) && S.Have(It::Ale),TEXT("shared ingredients")))return;
            if(Shot(TEXT("21b-monster")))return;
            if(Case==TEXT("JourneyNatural")){Tap(EKeys::B);++Phase;}
            else if(!S.Backstage)
            {
                if(!PanningToKitchen){PanningToKitchen=true;KeyEvent(EKeys::S,IE_Pressed);}
            }
            else{KeyEvent(EKeys::S,IE_Released);PanningToKitchen=false;Tap(EKeys::Home);++Phase;}
            break;
        case 19:
            if(Shot(TEXT("19-kitchen")) || !MakeFor(2,1))return;
            if(!Require(S.Data.Qty(It::Baby)==1 && S.Data.Qty(It::Wheat)==4 && S.Bag==EBag::Inn,TEXT("instant stock")))return;
            if(!Shot(TEXT("20-goods")))To(Click(E::Passage));
            break;
        case 20:To(MoveItem(It::Ale,E::Item,int(It::WeakPotion)));break;
        case 21:
            if(!Require(S.Have(It::WeakAle) && !S.Have(It::WeakPotion) && S.Knows(It::WeakAle),TEXT("spike drink")))return;
            To(Click(E::Recipes));break;
        case 22:
            if(S.Section==int(Kitchen::ESection::Spiked))
            {
                if(!Shot(TEXT("21d-formula")))Click(E::RecipeTab,int(Kitchen::ESection::Monster));
                break;
            }
            if(!Require(S.RecipeFocus==It::Stretch && !S.Have(It::Ale),TEXT("monster notebook and ale ledger")))return;
            if(!Shot(TEXT("21d-stretch")))To(Click(E::RecipeTab,0));break;
        case 23:
            if(!Require(S.RecipeFocus==It::None && S.Sheet==K::Notes && !S.Marked,TEXT("empty tab")))return;
            To(Click(E::DismissPage));break;
        case 24:
            if(Case==TEXT("JourneyNatural"))
            {
                if(!S.Backstage){Click(E::Passage);return;}
                if(!Shot(TEXT("21h-send")))To(MoveItem(It::WeakAle,E::Go,A));
            }
            else To(DragOver(It::Stretch,Screen(S.Heroes[C].At,102.)));
            break;
        case 25:
            if(Case==TEXT("JourneyNatural"))
            {
                if(!Require(S.Beat==EBeat::ServeC && S.Happy(A) && S.Data.Gold==26,TEXT("drink first")))return;
                if(!Shot(TEXT("21e-sold")))To(MoveItem(It::Stretch,E::Go,C));
            }
            else
            {
                if(!Require(S.Happy(C) && S.Data.Gold==29,TEXT("food first")))return;
                if(!Shot(TEXT("21e-sold")))To(DragOver(It::WeakAle,Screen(S.Heroes[A].At,105.)));
            }
            break;
        case 26:
            if(!Require(S.Data.Gold==31 && S.Heroes[A].Weak && S.Happy(A),TEXT("weak consumed")))return;
            if(S.Age>.9 && !Shot(TEXT("21f-both")))To(Pointer(Screen(S.Heroes[A].At,88.)));break;
        case 27:if(S.Age>1.7)Shot(TEXT("21g-weak"));break;
        default:break;
        }
    }
    bool BrewPair(EItem L,EItem R,EItem Out)
    {
        using E=EAct;using K=FRun::EPage;
        if(S.Sheet==K::Discovery)
        {
            if(!Require(S.Discovery==Out && S.Knows(Out) && S.Have(Out),TEXT("first discovery")))return false;
            if(Shot(*FString::Printf(TEXT("40-recipe-%d"),int(Out))))return false;
            return Click(E::DismissPage);
        }
        if(S.LastBrew==Out && S.Have(Out))return true;
        if(!S.Measures[0].Total){InsertItem(L,0);return false;}
        if(!S.Measures[2].Total){InsertItem(R,2);return false;}
        if(Out==EItem::WeakPotion && Shot(TEXT("39-correct")))return false;
        Click(E::Distill);return false;
    }
    double FrozenWave=-1.;
    bool PanningToKitchen=false;
    void JourneyFree()
    {
        using E=EAct;using It=EItem;using K=FRun::EPage;
        if(S.OnStairs() || SlidingKitchen())return;
        auto To=[&](bool Did){if(Did)++Phase;};
        switch(Phase)
        {
        case 31:
            if(!Require(S.Finished() && !S.Live && S.Heroes[C].Present,TEXT("chapter five arrival")))return;
            if(S.Age<1.7)return;
            if(!Shot(TEXT("31-rest")))Phase=33;break;
        case 33:To(Click(E::Trade));break;
        case 34:if(!Shot(TEXT("33-dealer")))To(Click(E::Sell,int(It::Sword)));break;
        case 35:if(S.Have(It::Gelatin))++Phase;else To(Click(E::Buy,int(It::Gelatin)));break;
        case 36:if(S.Data.Qty(It::Apple)<3)Click(E::Buy,int(It::Apple));else ++Phase;break;
        case 37:
            if(!Require(!S.Have(It::Sword) && S.Data.Gold==26 && S.Have(It::Gelatin),TEXT("shop balance")))return;
            To(Click(E::Close));break;
        case 38:To(Click(E::Passage));break;
        case 39:if(!Shot(TEXT("34-lettertable")))To(Click(E::ReadLetter));break;
        case 40:if(!Shot(TEXT("35-letter")))To(Click(E::DismissPage));break;
        case 41:
            if(!Require(S.Sheet==K::Discovery && S.Knows(It::WeakPotion) && S.HasLetter(),TEXT("letter unlock")))return;
            if(!Shot(TEXT("36-learn")))To(Click(E::DismissPage));break;
        case 42:To(Click(E::Item,int(It::Letter)));break;
        case 43:To(Click(E::DismissPage));break;
        case 44:
            if(!Require(S.Data.Qty(It::Letter)==1 && S.Sheet==K::None,TEXT("letter reread")))return;
            To(MakeFor(0,1));break;
        case 45:To(MakeFor(1,1));break;
        case 46:To(MakeFor(2,3));break;
        case 47:
            if(Case==TEXT("JourneyNatural"))To(Pointer(Screen(FRun::PotSpot(),113.),true));
            else To(Click(E::OpenPot));
            break;
        case 48:
            if(!Require(S.Sheet==K::Cauldron && S.Way.IsEmpty(),TEXT("mouse did not open pot")))return;
            if(!Shot(TEXT("37-pot")))To(InsertItem(It::Baby,1));break;
        case 49:To(InsertItem(It::Baby,1));break;
        case 50:To(InsertItem(It::Apple,2));break;
        case 51:To(Click(E::Distill));break;
        case 52:
            if(!Photos.Contains(TEXT("38-refund")) &&
                !Require(S.Data.Qty(It::Baby)==3 && S.Data.Qty(It::Apple)==3 && !S.Measures[1].Total,TEXT("wrong counts failed to refund")))return;
            if(!Shot(TEXT("38-refund")))To(BrewPair(It::Baby,It::Gelatin,It::WeakPotion));break;
        case 53:To(BrewPair(It::Bread,It::Apple,It::FruitBread));break;
        case 54:To(BrewPair(It::Ale,It::Apple,It::FruitBeer));break;
        case 55:To(BrewPair(It::Baby,It::Apple,It::StickyPotion));break;
        case 56:To(Click(E::DismissPage));break;
        case 57:To(Click(E::Recipes));break;
        case 58:if(!Shot(TEXT("41-book")))To(Click(E::DismissPage));break;
        case 59:
            if(S.Speed!=3){Click(E::Triple);return;}
            To(MakeFor(2,21));break;
        case 60:
            if(S.Speed!=1){Click(E::Normal);return;}
            if(!Require(S.StackCount(EBag::Inn)>Kitchen::Window,TEXT("missing overflow stacks")))return;
            if(!Shot(TEXT("42-overflow")))To(MoveBar(1.));break;
        case 61:if(Require(S.RibbonStart==S.LastStack(),TEXT("ribbon drag")))To(MoveBar(0.));break;
        case 62:
            if(Require(S.RibbonStart==0,TEXT("ribbon return")))To(Click(E::Passage));break;
        case 63:if(S.Bag!=EBag::Inn)Click(E::Tab,int(EBag::Inn));else ++Phase;break;
        case 64:
            if(!DragOver(It::FruitBeer,Screen(S.Heroes[A].At,101.)))Pointer({91,824},false,false,nullptr,false,-1.f);
            else ++Phase;
            break;
        case 65:
            if(!Require(S.Data.Gold==31 && !S.Have(It::FruitBeer),TEXT("free trade")))return;
            To(Click(E::Build));break;
        case 66:To(Pointer(Screen(Tavern().Tables[2],73.)));break;
        case 67:if(!Shot(TEXT("43-furniture")))To(Click(E::Remove));break;
        case 68:To(DragOver(It::Counter,Screen(Tavern().Tables[2])));break;
        case 69:
            if(!Require(S.Data.Placed[2] && !S.Have(It::Counter),TEXT("replace bar")))return;
            To(Click(E::Build));break;
        case 70:To(Click(E::Portal));break;
        case 71:
            if(S.Shop)
            {
                if(!Require(S.ClosingShop,TEXT("missed restock before castle")))return;
                if(!Shot(TEXT("43b-restock")))Click(E::Close);
                return;
            }
            if(!Require(S.Data.CrystalRaids==1 && S.Data.HasCrystal,TEXT("formal orb charge")))return;
            Formal=S.Data;
            if(!Shot(TEXT("44-castle")))To(Click(E::Sandbox));break;
        case 72:
            if(!Require(S.Testing && S.Data.Qty(It::Fire)==5 && S.Data.Qty(It::Slime)==5,TEXT("sandbox supplies")))return;
            if(!Shot(TEXT("45-sandbox")))To(Click(E::Crystal));break;
        case 73:if(!Shot(TEXT("46-summon")))To(Click(E::Patron));break;
        case 74:if(!Shot(TEXT("47-offer")))To(Click(E::SendAway));break;
        case 75:
            if(!Require(S.Data.Disguised && S.Data.HP==Formal.HP && S.Data.CrystalRaids==2,TEXT("cosmetic curse")))return;
            if(!Shot(TEXT("48-gel")))To(Pointer(Screen(Cell(1))));break;
        case 76:To(Click(E::Repair));break;
        case 77:To(DragOver(It::Fire,Screen(Cell(1))));break;
        case 78:
            if(!Require(S.Data.Rooms[1].Fire() && S.Data.Qty(It::Fire)==4,TEXT("sandbox fork")))return;
            Trial=S.Data;To(Click(E::Test));break;
        case 79:case 80:
            if(S.Combat())
            {
                if(S.Teams>=2 && !Photos.Contains(TEXT("49-paused")))
                {
                    if(S.Speed!=0){if(Click(E::Pause))FrozenWave=S.WaveTime;return;}
                    if(!Require(FrozenWave==S.WaveTime,TEXT("the scouts kept moving while paused")))return;
                    for(const auto& Unit:S.Invaders)if(Unit.H.Alive())
                    {
                        const auto Q=Screen(Unit.H.At,107.);
                        if(Pointer(Q,false,true) && Hero(Mouse,true)!=INDEX_NONE)Shot(TEXT("49-paused"));
                        return;
                    }
                }
                if(S.Speed!=3){Click(E::Triple);return;}
                if(S.Teams>=4 && Shot(TEXT("49-assault")))return;
                if(S.CanCast())Click(E::Ash);
                return;
            }
            if(!Require(S.Beat==EBeat::TestEnd && S.Teams==5 && S.Result.Kills+S.Result.Escaped+S.Breaches==15 &&
                !S.Data.Disguised && S.Data.CrystalRaids==(Phase==79?1:0) &&
                S.Data.Rooms[1]==Trial.Rooms[1] && S.Data.Gold==Trial.Gold && S.Data.Souls==Trial.Souls &&
                S.Data.Threat==Trial.Threat && S.Data.HP==Trial.HP && S.Monster[OldTrap]==40.,TEXT("wave settlement")))return;
            if(!Shot(Phase==79?TEXT("50-win"):TEXT("51-again")) && Click(E::Done)){++Tests;++Phase;}
            break;
        case 81:To(Click(E::Sandbox));break;
        case 82:
            if(!Require(!S.Testing && S.Data==Formal,TEXT("sandbox rollback")))return;
            To(Click(E::Portal));break;
        case 83:
            if(!Require(S.Beat==EBeat::Free && S.HasLetter() && S.Knows(It::StickyPotion) && S.Data==Formal,TEXT("roundtrip")))return;
            if(!Shot(TEXT("52-roundtrip")) && DayHit(Charter::ECall::Begin))Phase=90;break;
        case 84:To(Click(E::Confirm));break;
        default:break;
        }
    }
    bool MoveBar(double T)
    {
        for(const auto& H:Hits)if(H.Act==EAct::ScrollBag)
        {
            const V2 Dest=FMath::Lerp(H.Min,H.Max,T);
            return Pointer(H.Center(),false,false,&Dest);
        }
        return false;
    }
    #include "GuildTrial/Campaign/PlayQA.inl"
    int LastMarchMark=0;
    void Journey()
    {
        // Renew the idle watchdog only when the party has actually advanced
        // a metre. A frozen route still trips the existing 32 second guard.
        if(Court::Active() && S.Combat() && S.Speed>0)
        {
            double Distance=S.Along-S.RunBack;
            for(const auto& Scout:S.Invaders)Distance+=Scout.Travel;
            for(const auto& Guest:S.RaidGuest)Distance+=Guest.Retreat;
            const int Mark=FMath::FloorToInt(Distance/100.);
            if(Mark!=LastMarchMark){ProgressAt=Elapsed;LastMarchMark=Mark;}
        }
        using T=EBeat;using E=EAct;using It=EItem;
        if(DuskCourse){InspectDusk();return;}
        if(DuskArrival())return;
        if(!Require(S.Chapter(),TEXT("wrong entry")))return;
        if(!FParse::Param(FCommandLine::Get(),TEXT("VesperClassic")) &&
            !Require(Set.Dusk && (Court::Active()?(Set.NightSet && Set.NativeErrors==0):Set.DuskAssets.Num()==35),TEXT("incomplete Dusk kit")))return;
        if(S.Beat==T::Repair && !Photos.Contains(TEXT("01b-castle")))
        {
            const FString Folder=FPaths::ProjectSavedDir()/TEXT("Flow01QA")/Case;
            IFileManager::Get().MakeDirectory(*Folder,true);
            const FString Photo=FPaths::ConvertRelativePathToFull(Folder/TEXT("01b-castle.png"));
            FScreenshotRequest::RequestScreenshot(Photo,false,false);
            Photos.Add(TEXT("01b-castle"));Next=Elapsed+.18;return;
        }
        if((S.Beat==T::PutSlime || S.Beat==T::PutFire || S.Beat==T::CloseBuild || S.Beat==T::Warning ||
            S.Beat==T::Pack) && S.Glow>.025)return;
        if(Court::Active() && ((S.Beat==T::Repair && Phase==0 && S.Age<2.48) ||
            ((S.Beat==T::Recover || S.Beat==T::Warning || S.Beat==T::PutFire || S.Beat==T::CloseBuild) && S.Age<.84)))return;
        if(S.Beat==T::Recover && S.Focus<0 && Shot(TEXT("24b-fire")))return;
        if(S.Beat==T::PutSlime && Shot(TEXT("25b-empty")))return;
        if(S.Beat==T::PutFire && Shot(TEXT("25c-guard")))return;
        if(Phase>=90){PlayCampaign();return;}
        if(Case==TEXT("JourneyNatural") && S.Beat==T::Repair && !Photos.Contains(TEXT("guide-8")))
        {Tap(EKeys::F1);return;}
        if(S.Beat==T::Pack && !Photos.Contains(TEXT("05b-preview")))
        {
            if(!S.ShowPath){Click(E::Paths);Next=Elapsed+.98;}else Shot(TEXT("05b-preview"));
            return;
        }
        if(S.Beat==T::Pack && S.ShowPath){Click(E::Paths);Next=Elapsed+.86;return;}
        if(S.Beat==T::Sit && S.Age>1.7)Shot(TEXT("17-arrive"));
        if(S.Beat==T::Book && Phase==85)
        {
            End(S.Data==FState{} && S.Page==0 && !bAwaitPlayer && !S.Testing && !S.Formal() && Inspected && SawBlind && SawFire && HadShield && Tests==2,
                TEXT("prologue, both raids, kitchen journal, crystal, five independent teams twice, rollback, five formal days, two raids, restart"));return;
        }
        if(S.Beat==T::Crossing){RunStory();return;}
        if(Phase>=31)
        {
            if(Phase==80 && S.Beat==T::Sandbox){Click(E::Test);return;}
            JourneyFree();return;
        }
        if(S.Beat>=T::Ale && S.Beat<=T::Thank){JourneyInn();return;}
        switch(S.Beat)
        {
        case T::Memory:
            if(!Require(S.Data.Gold==31 && !S.Data.Anchor,TEXT("first offers or memory")))return;
            if(!Shot(TEXT("22-memory")))Click(E::Anchor);return;
        case T::ToCastle:
            if(S.Shop)
            {
                if(Shot(TEXT("23b-merchant")))return;
                if(!S.Have(It::Gelatin)){Click(E::Buy,int(It::Gelatin));return;}
                if(Require(S.Data.Gold==29 && S.Data.Qty(It::Gelatin)==1,TEXT("first merchant purchase")))Click(E::Close);
                return;
            }
            RunStory();return;
        case T::Audience:
            if(S.Age>.8 && !Shot(*FString::Printf(TEXT("24-talk-%d"),S.AudienceStep)))Click(E::AudienceNext);
            return;
        case T::Build:
            if(!Require(S.Data.Qty(It::Slime)==1 && S.Data.CrystalRaids==2 && S.Heroes[A].Weak,TEXT("gift and debuff")))return;
            if(S.Sheet==FRun::EPage::CrystalHelp){if(!Shot(TEXT("24-orb")))Click(E::DismissPage);return;}
            if(!Photos.Contains(TEXT("24-orb")))Click(E::Crystal);
            else Click(E::Build);
            return;
        case T::PutSlime:
            if(!Require(S.Data.Gold==9 && S.Data.Qty(It::Slime)==1 && S.Have(It::Fire),TEXT("reclaim spent once")))return;
            if(!Photos.Contains(TEXT("25a-guardian")))
            {if(Click(E::Item,int(It::Slime),nullptr,true))Shot(TEXT("25a-guardian"));return;}
            DragOver(It::Slime,Screen(Cell(OldTrap)));return;
        case T::Panic:
            if(!Require(S.Heroes[A].HP==0 && S.Heroes[C].Sanity==0 && S.HasStaff && S.Speed==0 &&
                S.Monster[OldTrap]==27.5,TEXT("weak 2.5 + mage 10, then panic")))return;
            if(S.Age>.5 && !Shot(TEXT("28-panic")))Click(E::Next);return;
        case T::Rest:
            if(!Require(S.Data.Gold==24 && S.Data.Souls==2 && S.Data.Threat==10 && S.Have(It::Sword) &&
                S.Have(It::Mail) && S.Have(It::Staff),TEXT("merged warehouse")))return;
            if(!Shot(TEXT("30-chest")) && Click(E::Portal))Phase=31;
            return;
        default:RunStory();break;
        }
    }
