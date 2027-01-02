// Driven in -game, after the same camera / actor update as interactive play.
// Keep the actor clock separate from GPU throughput and screenshot stalls.
int WatchStart=0,WatchCount=1,WatchStep=1,WatchFrame=0,WatchEnd=0,WatchHold=0;
double WatchFrozen=0.;
bool WatchInputs=false;
void CheckWatchKeys()
{
    if(ToLift.IsValid()){KeyEvent(ToLift,IE_Released);ToLift=FKey();}
    if(Elapsed<Next)return;
    const auto& W=Set.Watch;
    switch(Phase++)
    {
    case 1:Capture(TEXT("overview"));Tap(EKeys::Two);break;
    case 2:if(Require(W.Shot==1 && S.RoomView==OldTrap,TEXT("select nursery")))Tap(EKeys::V);break;
    case 3:if(Require(W.Close,TEXT("closer lens")))Tap(EKeys::SpaceBar);break;
    case 4:WatchFrozen=W.Time;Next=Elapsed+.4;break;
    case 5:if(Require(W.Paused && W.Time==WatchFrozen,TEXT("clock advanced on pause"))){Capture(TEXT("paused"));Tap(EKeys::R);}break;
    case 6:if(Require(W.Time==0.,TEXT("rewind")))Tap(EKeys::H);break;
    case 7:if(Require(!W.HUD,TEXT("clean display")))Tap(EKeys::Right);break;
    case 8:if(Require(W.Shot==2 && S.RoomView==9,TEXT("next take")))Tap(EKeys::Left);break;
    case 9:if(Require(W.Shot==1 && S.RoomView==OldTrap,TEXT("previous take")))Tap(EKeys::SpaceBar);break;
    case 10:if(Require(W.Time>0. && !W.Paused,TEXT("resume")))Tap(EKeys::Escape);break;
    case 11:
        if(Require(!W.Active && S.Testing && S.RoomView==OldTrap && !W.Trio[0].Body->IsVisible()
            && Set.Tile[OldTrap].Guard->IsVisible() && W.Bone[2].Body->IsVisible()
            && S.Data.Rooms[OldTrap].Slime(),TEXT("restore actual guardian + orderly")))Capture(TEXT("live"));
        break;
    default:End(true,TEXT("rehearsal keys and return to live room"));break;
    }
}
void WatchFrames()
{
    if(Stop){if(Elapsed>=Next)FPlatformMisc::RequestExit(false);return;}
    if(FScreenshotRequest::IsScreenshotRequested())return;
    auto& W=Set.Watch;
    if(Phase==0)
    {
        if(!Require(W.Active && W.Room()==S.RoomView && S.Testing && Set.Joined,TEXT("Frostgate rehearsal entry")))return;
        const auto* Cmd=FCommandLine::Get();
        WatchInputs=FParse::Param(Cmd,TEXT("WatchKeys"));
        FParse::Value(Cmd,TEXT("WatchStart="),WatchStart);
        FParse::Value(Cmd,TEXT("WatchCount="),WatchCount);
        FParse::Value(Cmd,TEXT("WatchStride="),WatchStep);
        if(!Require(WatchStart>=0 && WatchCount>0 && WatchCount<=720 && WatchStep>0 && WatchStep<=144,TEXT("watch bounds")))return;
        WatchEnd=FParse::Param(Cmd,TEXT("WatchTour"))?Art::WatchArt::Shots-1:W.Shot;
        if(!WatchInputs){W.Paused=true;W.Time=WatchStart/24.;}
        ++Phase;Next=2.5;return;
    }
    if(WatchInputs){CheckWatchKeys();return;}
    if(Elapsed<Next)return;
    if(WatchHold>0){--WatchHold;return;}
    if(WatchFrame>=WatchCount)
    {
        if(W.Shot>=WatchEnd){End(true,TEXT("Frostgate WPO frames and MID readback"));return;}
        W.Select(S,W.Shot+1);WatchFrame=0;WatchHold=18;
        W.Time=WatchStart/24.;return;
    }
    if(!Require(W.Room()==S.RoomView && W.Active && S.Testing && !Set.Tile[W.Room()].Moss->IsVisible(),TEXT("unexpected extra defender")))return;
    const int Frame=WatchStart+WatchFrame*WatchStep;
    int Bones=0,Jades=0;
    for(int I=0;I<3;++I)
    {
        const auto& Soldier=W.Bone[I];
        if(Soldier.Body->IsVisible())
        {
            const float Row=Soldier.Coat->K2_GetScalarParameterValue(TEXT("FrameRow"));
            if(!Require(Soldier.Body->GetCollisionEnabled()==ECollisionEnabled::NoCollision && Row==Soldier.Row && Row>=192.f && Row<1493.f,
                TEXT("carrier row / collision")))return;
            if(!Require(Soldier.Dust->IsVisible()==(Soldier.LastFrame>=0) &&
                (Soldier.LastFrame<0 || Soldier.Stream->K2_GetScalarParameterValue(TEXT("TakeFrame"))==float(Soldier.LastFrame)),
                TEXT("effect clip and carrier time")))return;
            ++Bones;
        }
        const auto& Animal=W.Trio[I];
        if(Animal.Guard->IsVisible())
        {
            const auto& G=Animal.Gel;
            if(!Require(G.Form==I && FMath::Abs(G.Cycle-float(Frame%96))<.002f
                && G.Paint[0]->K2_GetScalarParameterValue(TEXT("Cycle"))==G.Cycle
                && G.Paint[1]->K2_GetScalarParameterValue(TEXT("Cycle"))==G.Cycle
                && FMath::Abs(G.Ground->GetComponentLocation().Z-Set.WorldPos(Vault::Centre(W.Room()),1.1+.37*G.Unit).Z)<.1,
                TEXT("gel body/trim and contact")))return;
            ++Jades;
        }
    }
    const auto& Pal=W.Puddle;
    if(!Require(Pal.Guard->IsVisible()==(W.Shot==4) && (!Pal.Guard->IsVisible() ||
        (Pal.Gel.Paint[0]->K2_GetScalarParameterValue(TEXT("Cycle"))==Pal.Gel.Cycle &&
        Pal.Gel.Paint[1]->K2_GetScalarParameterValue(TEXT("Cycle"))==Pal.Gel.Cycle &&
        FMath::Abs(Pal.Gel.Cycle-float(Frame%144))<.002f)),TEXT("sweep and companion phase")))return;
    constexpr int Nb[]={3,0,1,2,1,3,0,0,3},Ng[]={2,3,0,0,0,0,0,0,0};
    if(!Require(Bones==Nb[W.Shot] && Jades==Ng[W.Shot] && W.Rose.Visual->IsVisible()==(W.Shot==6)
        && W.Wing.Mesh->IsVisible()==(W.Shot==7),TEXT("room cast and isolation")))return;
    if(W.Shot==7 && !Require(W.Wing.Skin->K2_GetVectorParameterValue(TEXT("Stage")).Equals(W.Wing.Last,.0002f),TEXT("wing WPO stage")))return;
    ++Tests;
    Capture(FString::Printf(TEXT("shot%02d-%04d"),W.Shot+1,WatchFrame));
    ++WatchFrame;
    W.Time=(WatchStart+WatchFrame*WatchStep)/24.;
}
