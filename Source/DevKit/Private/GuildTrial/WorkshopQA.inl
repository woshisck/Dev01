    bool InspectRoutes()
    {
        // All four trades in every orientation. Only mutate an isolated layout.
        int Sets=0,Paths=0;
        for(int A0=0;A0<4;++A0)for(int A1=0;A1<4;++A1)for(int A2=0;A2<4;++A2)
        {
            if(A0==A1 || A0==A2 || A1==A2)continue;
            const int Index[]={A0,A1,A2,6-A0-A1-A2};
            FState D;
            D.DeviceMask=15;
            for(auto& Room:D.Shops.Sites)Room={true,-1,-1};
            for(int T=0;T<4;++T)
            {
                const int Place=Index[T];
                const int First=T+((A0+T)%2)*4;
                const int Second=First>=4?First-4:First+4;
                if(!Require(D.Shops.Put(Place,First) && !D.Shops.Put(Place,First) && D.StoredKit(Second) &&
                    !D.Shops.Put((Place+1)%4,Second) && D.Shops.Put(Place,Second) && D.Installed(T),
                    TEXT("placement order, pair ownership or duplicate check")))return false;
            }
            if(!Require(D.Shops.Sound(15),TEXT("invalid workshop permutation")))return false;
            for(int Mask=0;Mask<16;++Mask)
            {
                FState L=D;
                for(int T=0;T<4;++T)if(!(Mask&(1<<T)))L.Shops.Take(Index[T],T+4);
                const FWalk Graph(L,true,true);
                for(auto DeskId:{EPlace::Bench,EPlace::Rack,EPlace::Smithy,EPlace::Lab,EPlace::Garden,EPlace::Nest})
                {
                    const V2 Target=StopAt(L,DeskId);
                    const auto Waypoints=Graph.Find(Landing,Target);
                    if(!Require(Graph.Valid(Target) && Waypoints.Num() && (Waypoints.Last()-Target).Size()<1.,
                        *FString::Printf(TEXT("invalid trade approach desk=%d bay=%d mask=%d"),int(DeskId),Index[TradeId(DeskId)],Mask)))return false;
                    for(int I=1;I<Waypoints.Num();++I)
                        if(!Require(Graph.Clear(Waypoints[I-1],Waypoints[I]),TEXT("path crosses stored obstacle")))return false;
                    ++Paths;
                }
                ++Sets;
            }
        }
        UE_LOG(LogGuildTrial,Display,TEXT("Workshop permutations layouts=%d paths=%d"),Sets,Paths);
        return Sets==384 && Paths==2304;
    }
    void ExerciseWorkrooms()
    {
        using E=EAct;
        auto Go=[&](E Act,int Param=-2){if(Click(Act,Param))++Phase;};
        auto DragTo=[&](int Item,int Room)
        {
            const V2 Goal=Room<0?Screen({0,0},49.):Screen(Atelier::Centre(Room),60.);
            if(Click(E::WorkshopStock,Item,&Goal))++Phase;
        };
        auto Double=[&](int I)
        {
            if(Pointer(Screen(Atelier::Centre(I),61),false,false,nullptr,true))++Phase;
        };
        const auto& Setup=S.Data.Shops;
        if(S.OnStairs() || S.Workshop())return;
        switch(Phase)
        {
        case 0:
            if(!Require(S.Fitting && S.Backstage && S.Pub.Day==3 && S.Data.DeviceMask==15,TEXT("preview start")))return;
            if(!InspectRoutes())return;
            Formal=S.Data;++Phase;Next=Elapsed+.45;break;
        case 1:
            if(!Shot(TEXT("01-workrooms")))Double(0);break;
        case 2:
            if(!Require(S.FitDetail && S.FitBay==0,TEXT("double-click bakery")))return;
            if(!Shot(TEXT("02-bakery")))Go(E::WorkshopTake,4);break;
        case 3:
            if(!Require(Setup.Find(0)==0 && !S.Data.Installed(0) && S.Data.StoredKit(4) && S.YieldOf(9)==1 &&
                Set.Worktops[0]->IsVisible() && !Set.Machines[0]->IsVisible() && Set.Vaults->IsVisible(),
                TEXT("mill removal damaged oven or bonus")))return;
            if(!Shot(TEXT("03-solo")))Go(E::WorkshopTake,0);break;
        case 4:
            if(!Require(Setup.Sites[0].Empty() && S.Data.StoredKit(0) && !Set.Worktops[0]->IsVisible(),TEXT("empty shell")))return;
            if(!Require(S.PreviewKit(0,0) && S.PreviewKit(4,0) && !S.PreviewKit(0,2) &&
                !S.PreviewKit(0,-1),TEXT("drag preview room and corridor rules")))return;
            {
                // Check a moving preview over the owner's feet without changing the live route.
                TGuardValue<V2> Owner(S.Position,V2(-813.,-457.));
                if(!Require(FWalk(S.Data,true,true).Valid(S.Position) && !S.PreviewKit(0,0) &&
                    S.PreviewKit(4,0),TEXT("preview would block owner in the oven")))return;
            }
            if(!Shot(TEXT("04-empty")))Go(E::WorkshopShell,0);break;
        case 5:
            if(!Require(!Setup.Sites[0].Open && !S.PreviewKit(4,0) && Set.Closures[0]->IsVisible() && !FWalk(S.Data,true,true).Valid(Atelier::Centre(0)),
                TEXT("packed room remains accessible")))return;
            if(!Shot(TEXT("05-packed")))DragTo(4,0);break;
        case 6:
            if(!Require(S.Data.StoredKit(4) && !Setup.Sites[0].Open,TEXT("closed room spent stock")))return;
            Go(E::WorkshopShell,1);break;
        case 7:
            if(!Require(Setup.Sites[0].Open && !Set.Closures[0]->IsVisible(),TEXT("room not rebuilt")))return;
            Tap(EKeys::Right);++Phase;break;
        case 8:
            if(!Require(S.FitBay==2 && S.FitDetail,TEXT("right arrow did not reach forge")))return;
            if(!Shot(TEXT("06-forge")) && Pointer({760,428},false,false,nullptr,false,1.f))++Phase;break;
        case 9:
            if(!Require(FitZoom<.99,TEXT("wheel did not zoom")))return;
            Tap(EKeys::Home);++Phase;break;
        case 10:
            if(!Require(FMath::IsNearlyEqual(FitZoom,1.),TEXT("home did not reset zoom")))return;
            Tap(EKeys::Right);++Phase;break;
        case 11:
            if(!Require(S.FitBay==1 && S.FitDetail,TEXT("brewery view")))return;
            if(!Shot(TEXT("07-brewery")))Go(E::WorkshopZoom);break;
        case 12:
            if(!Require(!S.FitDetail && S.Fitting,TEXT("overview button")))return;
            DragTo(0,2);break;
        case 13:
            if(!Require(S.Data.StoredKit(0) && S.Data.Installed(2),TEXT("invalid replacement lost items")))return;
            DragTo(0,-1);break;
        case 14:
            if(!Require(S.Data.StoredKit(0),TEXT("aisle accepted a bench")))return;
            Go(E::Fitout,3);break;
        case 15:Go(E::WorkshopTake,3);break;
        case 16:
            if(!Require(Setup.Find(7)==3 && S.Data.StoredKit(3) && !Set.Worktops[3]->IsVisible() &&
                Set.Machines[3]->IsVisible() && S.YieldOf(2)==1,TEXT("device cannot stay by itself")))return;
            if(!Shot(TEXT("08-machine")))Go(E::WorkshopTake,7);break;
        case 17:DragTo(4,3);break;
        case 18:
            if(!Require(Setup.Find(4)==3 && !S.Data.Installed(0) && !S.Data.StoredKit(4) &&
                S.PreviewKit(0,3) && !S.PreviewKit(0,0),TEXT("device-first placement")))return;
            DragTo(0,0);break;
        case 19:
            if(!Require(S.Data.StoredKit(0) && Setup.Sites[0].Empty(),TEXT("a trade split across rooms")))return;
            DragTo(0,3);break;
        case 20:
            if(!Require(S.Data.Installed(0) && S.YieldOf(9)==2 && Setup.Find(0)==3,TEXT("paired mill in new room")))return;
            Go(E::Fitout,0);break;
        case 21:Go(E::WorkshopStock,3);break;
        case 22:Go(E::WorkshopPut,3);break;
        case 23:Go(E::WorkshopPut,7);break;
        case 24:
            if(!Require(Setup.Sound(15) && S.Data.Installed(3) && Setup.Find(7)==0 && S.YieldOf(2)==2 &&
                Set.Worktops[0]->GetRelativeScale3D().X<0 && Set.Machines[3]->GetRelativeScale3D().X<0,
                TEXT("cross-room placement and reflection")))return;
            if(!Shot(TEXT("09-swap")))Double(0);break;
        case 25:
            if(!Shot(TEXT("10-alchemy")) && Pointer({760,435},true))++Phase;
            break;
        case 26:
            if(!Require(S.Fitting && !S.FitDetail,TEXT("right-click exit near view")))return;
            Double(3);break;
        case 27:
            if(!Shot(TEXT("11-moved"))) {Tap(EKeys::Escape);++Phase;}break;
        case 28:
            if(!Require(S.Fitting && !S.FitDetail,TEXT("escape should restore overview")))return;
            Go(E::Fitout,-1);break;
        case 29:
            if(!Require(!S.Fitting && Setup.Find(0)==3 && S.Data.Gold==Formal.Gold && S.Data.DeviceMask==Formal.DeviceMask,
                TEXT("inventory or gold leak")))return;
            if(!Shot(TEXT("12-live"))){Tap(EKeys::Four);++Phase;}break;
        case 30:
            if(!Require(S.Desk==EPlace::Bench && (S.Position-StopAt(S.Data,EPlace::Bench)).Size()<3. && S.Position.X>0 && S.Position.Y>0,
                TEXT("worker walked to old room")))return;
            if(!Shot(TEXT("13-walk")))Go(E::ProductSlot,0);break;
        case 31:
            if(!Require(S.Pub.Qty[InnB::Dough]==1 && !S.Pub.Qty[InnB::Flour],TEXT("replacement worktop production")))return;
            if(!Shot(TEXT("14-dough")))Go(E::Guild,int(EDeal::Close));break;
        case 32:Tap(EKeys::J);++Phase;break;
        case 33:
            if(!Require(S.Fitting && Setup.Sound(S.Data.DeviceMask),TEXT("reenter workshop")))return;
            if(!Shot(TEXT("15-done")))End(true,TEXT("placement, storage, rebuild, optics, moved worker and recipe verified"));
            break;
        }
    }

    // Hold Slate capture over multiple frames. This tests the hover feedback
    // and release path that a one-frame drag cannot exercise.
    bool CarryKit(int Id,int Bay,int Frame)
    {
        constexpr int Duration=27;
        if(Frame<0 || Frame>Duration)return true;
        if(!Frame)
        {
            const auto* StockButton=Hits.FindByPredicate([&](const FHit& H){return H.Act==EAct::WorkshopStock && H.Param==Id;});
            if(!StockButton || At(StockButton->Center()).Act!=EAct::WorkshopStock)return false;
            CarryFrom=StockButton->Center();
        }
        else if(DragKit!=Id)return false;
        const V2 Goal=Screen(Atelier::Centre(Bay),58.);
        auto Point=[&](int Tick)
        {
            const double T=FMath::Clamp(Tick/23.,0.,1.);
            return FMath::Lerp(CarryFrom,Goal,T*T*(3.-2.*T))+V2(0,-45.*FMath::Sin(PI*T));
        };
        auto& Slate=FSlateApplication::Get();
        FWidgetPath Path;
        if(!HUD || !Slate.GeneratePathToWidgetUnchecked(HUD.ToSharedRef(),Path))return false;
        const auto& Geo=Path.Widgets.Last().Geometry;
        auto Pt=[&](int Tick){return Geo.LocalToAbsolute(FVector2f(Pixels(Point(Tick),Geo.GetLocalSize())));};
        const FVector2f Here=Pt(Frame),From=Pt(Frame-1);
        const TArray<TSharedRef<SWindow>> Windows={Path.GetWindow()};
        const auto Route=Slate.LocateWindowUnderMouse(Here,Windows,false,0);
        if(!Route.ContainsWidget(HUD.Get()))return false;
        const bool Old=Slate.GetHandleDeviceInputWhenApplicationNotActive();
        Slate.SetHandleDeviceInputWhenApplicationNotActive(true);
        const auto K=EKeys::LeftMouseButton;
        const TSet<FKey> Held={K},None;
        const auto Index=FSlateApplication::CursorPointerIndex;
        if(!Frame)
            Slate.RoutePointerDownEvent(Route,FPointerEvent(Index,Here,From,Held,K,0,FModifierKeysState()));
        else if(Frame<Duration)
            Slate.RoutePointerMoveEvent(Route,FPointerEvent(Index,Here,From,Held,EKeys::Invalid,0,FModifierKeysState()),false);
        else
        {
            Slate.RoutePointerUpEvent(Route,FPointerEvent(Index,Here,From,None,K,0,FModifierKeysState()));
            ++Drags;
        }
        Slate.SetHandleDeviceInputWhenApplicationNotActive(Old);
        return Frame<Duration?DragKit==Id:DragKit<0 && S.Data.Shops.Find(Id)==Bay;
    }
    V2 CarryFrom=V2::ZeroVector;
    void TourWorkrooms()
    {
        if(FScreenshotRequest::IsScreenshotRequested())return;
        if(Stop){FPlatformMisc::RequestExit(false);return;}
        if(Elapsed>42.){End(false,TEXT("workroom recording timeout"));return;}
        if(InnFrame<0)
        {
            if(Elapsed<2.1 || !S.Fitting)return;
            InnFrame=0;
        }
        using E=EAct;
        const int F=InnFrame;
        bool Ok=CarryKit(0,3,F-212) && CarryKit(4,3,F-249) && CarryKit(3,0,F-286) && CarryKit(7,0,F-323);
        const auto& Layout=S.Data.Shops;
        auto Inspect=[&](int Site){return Pointer(Screen(Atelier::Centre(Site),60),false,false,nullptr,true);};
        switch(F)
        {
        case 0:Ok=S.FitBay==0 && S.Data.DeviceMask==15 && Set.WorkshopBoards;break;
        case 27:Ok=Inspect(0);break;
        case 56:Ok=S.FitDetail && Click(E::WorkshopTake,4);break;
        case 77:Ok=Set.LastKit[0]==4.f && Click(E::WorkshopTake,0);break;
        case 98:Ok=Set.LastKit[0]==0.f && Click(E::WorkshopShell,0);break;
        case 121:Ok=Set.LastKit[0]==-1.f && Click(E::WorkshopShell,1);break;
        case 142:Ok=Click(E::WorkshopZoom);break;
        case 161:Ok=Click(E::Fitout,3);break;
        case 180:Ok=Click(E::WorkshopTake,3);break;
        case 198:Ok=Click(E::WorkshopTake,7);break;
        case 370:Ok=Layout.Find(0)==3 && Layout.Find(7)==0 && Set.LastKit[0]==15.f && Set.LastKit[3]==12.f && Inspect(3);break;
        case 403:Ok=S.FitDetail && S.FitBay==3 && Click(E::Fitout,-1);break;
        case 419:Tap(EKeys::Four);break;
        case 496:Ok=S.Desk==EPlace::Bench && Click(E::ProductSlot,0);break;
        case 576:
            End(Drags==4 && Layout.Sound(15) && S.Pub.Qty[InnB::Dough]==1 && S.Position.X>0 && S.Position.Y>0,
                TEXT("room rebuilt, four cross-frame drags, swapped lighting and fresh dough"));return;
        default:break;
        }
        if(!Require(Ok,*FString::Printf(TEXT("workroom tour frame %d, drag=%d position=(%.0f,%.0f)"),F,DragKit,Mouse.X,Mouse.Y)))return;
        Capture(FString::Printf(TEXT("frame%04d"),InnFrame++));
    }
