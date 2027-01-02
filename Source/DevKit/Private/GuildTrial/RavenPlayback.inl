// Development captures at -benchmark -fps=24. No alternate playback meshes or
// material keyframes. The input path, work receipts and combat events are live.
int GelFrame=-100;
FLinearColor PausedMotion=FLinearColor::Black;
V2 PausedPos=V2::ZeroVector;
double HighestFeed=0.,HighestCoil=0.,HighestLeap=0.,HighestDrag=0.,LowestSquash=0.;
int MealsBefore=0,GuardiansBefore=0;
bool ReadGel(const Art::FTile& Unit)
{
    const auto& G=Unit.Gel;
    if(!Require(Unit.Guard && G.Form>=0 && G.Form<3 && Unit.Guard->GetStaticMesh()==Set.Emerald(G.Form) &&
        Unit.Body->GetRelativeScale3D().Equals(FVector::OneVector) &&
        Unit.Guard->GetRelativeScale3D().Equals(FVector(G.Unit)) && G.Paint[0] && G.Paint[1] &&
        G.Paint[0]!=G.Paint[1] && G.Ground && G.Contact &&
        G.Contact->K2_GetVectorParameterValue(TEXT("Duty")).Equals(G.Duty,.0002f),
        TEXT("constant rest mesh, scale, two surfaces and floor contact")))return false;
    for(auto* M:G.Paint)
    {
        if(!Require(M->K2_GetVectorParameterValue(TEXT("Motion")).Equals(G.Motion,.0002f) &&
            M->K2_GetVectorParameterValue(TEXT("Duty")).Equals(G.Duty,.0002f) &&
            M->K2_GetVectorParameterValue(TEXT("Elastic")).Equals(G.Elastic,.0002f),
            TEXT("both surfaces follow the same driver")))return false;
    }
    HighestFeed=FMath::Max(HighestFeed,G.Feed.X);
    HighestCoil=FMath::Max(HighestCoil,G.Coil.X);
    HighestLeap=FMath::Max(HighestLeap,G.Launch.X);
    HighestDrag=FMath::Max(HighestDrag,G.Glide.X);
    LowestSquash=FMath::Min(LowestSquash,G.Squash.X);
    UE_LOG(LogGuildTrial,Display,TEXT("GelSample %d %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f"),
        GelFrame,G.Clock,G.Glide.X,G.Feed.X,G.Coil.X,G.Launch.X,G.Squash.X,G.Sway.X,G.Ring.X);
    return true;
}
void ReplayGelAim()
{
    // A headless viewport sends an OS cursor event at its upper-left corner
    // on every paint. Deliver the intended Slate hover before processing keys.
    if(GelFrame<148 || GelFrame>176 || Stop)return;
    const V2 Target=GelFrame<158?V2(-90.,109.):V2(-62.,107.);
    if(!Require(Pointer(Screen(Target,2.),false,true),TEXT("route charge aim")))return;
    if((Plane(Mouse,2.)-Target).Size()>=3.)
        UE_LOG(LogGuildTrial,Display,TEXT("Gel mouse %s goal %s"),*Mouse.ToString(),*Set.GelPlay.Goal.ToString());
}
void ReadPlay()
{
    auto& P=Set.GelPlay;
    auto& T=Set.Tile[OldTrap];
    bool Routed=true;
    switch(GelFrame)
    {
    case 0:
        if(!Require(P.Active() && S.Testing && S.RoomView==OldTrap && T.Guard && T.Guard->WasRecentlyRendered(.4f),
            TEXT("existing practice room and visible guardian")))return;
        Trial=S.Data;break;
    case 18:Tap(EKeys::H);break;
    case 25:Routed=Pointer(Screen({156.,-61.},2.));break;
    case 76:
        if(!Require(!P.HUD && (P.Pos-V2(156.,-61.)).Size()<4.,TEXT("left click reached target")))return;
        Routed=Pointer(Screen({-35.,101.},2.),true);break;
    case 148:
        if(!Require(P.Meals==1 && !P.Food,TEXT("right click food consumed")))return;
        Routed=Pointer(Screen({-90.,109.},2.),false,true);break;
    case 151:Tap(EKeys::H);break;
    case 153:KeyEvent(EKeys::SpaceBar,IE_Pressed);++KeysSent;break;
    case 158:
        if(!Require(P.WindUp,TEXT("charge started")))return;
        Routed=Pointer(Screen({-62.,107.},2.),false,true);break;
    case 165:Tap(EKeys::H);break;
    case 176:
        if(!Require((P.Goal-V2(-62.,107.)).Size()<3.,TEXT("charging tracked the moved cursor")))return;
        KeyEvent(EKeys::SpaceBar,IE_Released);break;
    case 207:
        if(!Require(P.Leaps==1 && (P.Pos-V2(-62.,107.)).Size()<3.,TEXT("hold and release reached floor")))return;
        {
            const V2 Release=Screen({133.,51.},2.);
            Routed=Pointer(Screen({85.,-68.},2.),false,false,&Release);
        }
        break;
    case 221:Tap(EKeys::P);break;
    case 224:PausedMotion=T.Gel.Motion;PausedPos=P.Pos;break;
    case 235:
        if(!Require(P.Paused && PausedMotion==T.Gel.Motion && PausedPos==P.Pos,TEXT("pause freezes transform and material")))return;
        Tap(EKeys::P);break;
    case 287:
        if(!Require((P.Pos-V2(133.,51.)).Size()<3.,TEXT("drag reaches the released location")))return;
        Tap(EKeys::H);break;
    case 295:Tap(EKeys::Escape);break;
    case 301:
        End(!P.Active() && P.HUD && S.Data==Trial && S.RoomView==OldTrap &&
            HighestFeed>.85 && HighestCoil>.87 && HighestLeap>.74 && HighestDrag>.68 &&
            LowestSquash<-.09 && T.Moss->GetRelativeLocation().Equals(Set.XYZ(Vault::Guard(),2.1)),
            TEXT("slide, feed, recoil, pause and restored practice loadout"));
        return;
    default:break;
    }
    if(!Require(Routed,TEXT("practice pointer")) || (P.Active() && !ReadGel(T)))return;
    Capture(FString::Printf(TEXT("frame%04d"),GelFrame));
}
void ReadKeep()
{
    auto& T=Set.Tile[OldTrap];
    if(GelFrame==0)
    {
        if(!Require(S.Testing && S.RoomView==4 && S.Data.Rooms[OldTrap].Slime() && T.Guard,
                    TEXT("start from the shared Frostgate practice")))return;
        Trial=S.Data;
        if(!Require(Click(EAct::InspectCell,OldTrap),TEXT("choose slime room")))return;
    }
    if(GelFrame==24)
    {
        if(!Require(S.RoomView==OldTrap && Click(EAct::Test),TEXT("begin room trial")))return;
    }
    if(GelFrame==33)FittingPage=100;
    if(GelFrame>24 && !ReadGel(T))return;
    if(GelFrame>45 && S.Beat==EBeat::TestEnd)
    {
        End(S.Data==Trial && HighestCoil>.79 && HighestLeap>.62 && LowestSquash<-.075,
            TEXT("defender cooldown and actual hit reached the vertex shader"));return;
    }
    if(GelFrame>425){End(false,TEXT("combat did not end"));return;}
    Capture(FString::Printf(TEXT("frame%04d"),GelFrame));
}
void ReadNest()
{
    namespace R=InnB;
    auto& V=S.Pub;
    auto& T=Set.Nursery[2];
    if(Phase==0)
    {
        if(!Require(S.Fitting && S.Trading() && S.Backstage && S.Pub.Day==3 && T.Guard,TEXT("start in fitted workshop")))return;
        if(!Require(Click(EAct::Fitout,-1),TEXT("leave furniture mode")))return;
        V.Qty[R::Bread]=2;V.Qty[R::Ale]=1; // ingredients in the disposable QA profile only
        MealsBefore=V.SlimeLevel;
        GuardiansBefore=S.Data.Qty(EItem::Slime);
        ++Phase;return;
    }
    if(Phase==1)
    {
        if(GelFrame<12)return;
        if(!Require(Click(EAct::Guild,int(EDeal::Nest)),TEXT("navigate to the working terrarium")))return;
        ++Phase;return;
    }
    if(Phase==2)
    {
        if(GelFrame>310){End(false,TEXT("workstation unreachable"));return;}
        if(S.Desk!=EPlace::Nest || S.Workshop())return;
        Capture(TEXT("order"));GelFrame=-9;++Phase;return;
    }
    if(GelFrame==0 && !Require(Click(EAct::InspectNest),TEXT("open terrarium view")))return;
    if(GelFrame==13 && !Require(WatchingNest && T.Guard->WasRecentlyRendered(.3f),
                               TEXT("visible nursery")))return;
    if(GelFrame==24 && !Require(Click(EAct::Guild,int(EDeal::Train)),TEXT("feed through menu")))return;
    if(GelFrame==85 && !Require(Click(EAct::Guild,int(EDeal::Collect)),TEXT("collect through menu")))return;
    if(GelFrame==128 && !Require(Click(EAct::ProductSlot,7),TEXT("order lure through menu")))return;
    if(GelFrame==205 && !Require(Click(EAct::InspectNest),TEXT("return to workshop")))return;
    if(GelFrame==215)
    {
        End(!WatchingNest && !Set.Player.Person->IsHidden() && V.SlimeLevel==MealsBefore+1 && V.EarnedGoo && !V.Qty[R::Bread] && !V.Qty[R::Ale] &&
            S.Data.Qty(EItem::Slime)==GuardiansBefore+1 && HighestFeed>.87 && HighestCoil>.53 &&
            FMath::Abs(T.Gel.Feed.X)<.05,TEXT("food, collection, lure and return to rest"));
        return;
    }
    if(!ReadGel(T))return;
    if(GelFrame==29 && !Require(T.Gel.Feed.X>Set.Nursery[1].Gel.Feed.X &&
        T.Gel.Paint[0]!=Set.Nursery[1].Gel.Paint[0],TEXT("independent animals, staggered response")))return;
    Capture(FString::Printf(TEXT("frame%04d"),GelFrame));
}
void FrameGel()
{
    const FVector Pivot=Set.WorldPos(Vault::Centre(OldTrap)+Vault::Guard()+V2(-56.,14.),78.);
    const double Width=556.;
    Boom->SetWorldRotation(FRotator(-34.,-55.,0.));
    Boom->TargetArmLength=Width/(2.*FMath::Tan(FMath::DegreesToRadians(.5*Lens->FieldOfView)));
    Boom->TargetOffset=Pivot-Pawn->GetActorLocation();
}
void RecordGel()
{
    if(FScreenshotRequest::IsScreenshotRequested())return;
    if(Stop){FPlatformMisc::RequestExit(false);return;}
    if(ToLift.IsValid()){KeyEvent(ToLift,IE_Released);ToLift=FKey();}
    if(++GelFrame<0)return;
    if(Case==TEXT("RavenGel"))ReadPlay();
    else if(Case==TEXT("RavenNest"))ReadNest();
    else ReadKeep();
}
