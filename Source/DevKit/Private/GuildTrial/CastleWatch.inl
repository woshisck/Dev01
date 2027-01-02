// Extra residents are visual children of the live Frostgate floor. No save
// slots, path blocking, monster HP, targeting or encounter clocks live here.
struct FWatch
{
    WatchArt::FSoldier Bone[3];
    FTile Trio[3];
    FTile Puddle;
    RavenCast::FNightRose Rose;
    UStaticMeshComponent* RoseShade=nullptr;
    USceneComponent* Perch=nullptr;
    WatchArt::FStonewing Wing;
    bool OriginalWing=false;
    bool Active=false,Close=false,HUD=true,Paused=false,Cut=true;
    int Shot=0,LastRoom=-2;
    double Time=0.,Clock=0.,Last=-1.;
    int Room()const{return WatchArt::Chamber(Shot);}
    double Span()const
    {
        constexpr double Widths[WatchArt::Shots]={721.,714.,469.,653.,506.,782.,495.,604.,883.};
        return Widths[Shot];
    }
    FVector Focus()const
    {
        constexpr double Heights[WatchArt::Shots]={81.,71.,101.,91.,72.,77.,104.,92.,83.};
        return FVector(0.,0.,Heights[Shot]);
    }
    void Select(FRun& Run,int Next)
    {
        Shot=(Next+WatchArt::Shots)%WatchArt::Shots;
        Time=0.;Cut=true;
        Run.InspectCell(Room());
        UE_LOG(LogGuildTrial,Display,TEXT("CastleWatch live | shot=%d room=%02d close=%d"),Shot+1,Room()+1,int(Close));
    }
} Watch;

bool MakeWatch()
{
    using namespace WatchArt;
    if(Watch.OriginalWing && !Watch.Wing.Skin)return false;
    auto* LightMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Building/HarborKit/RavenActors/CastleWatch/SM_NR_WatchSparks.SM_NR_WatchSparks"));
    auto* MopFriend=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Building/HarborKit/RavenActors/CastleWatch/SM_NR_WatchPuddle.SM_NR_WatchPuddle"));
    auto* FloorMat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Building/HarborKit/RavenActors/CastleWatch/M_NR_WatchFloor.M_NR_WatchFloor"));
    if(!FloorMat || !LightMesh || !LightMesh->GetMaterial(0) || !MopFriend || !MopFriend->GetMaterial(0) || !MopFriend->GetMaterial(1))return false;
#if WITH_EDITOR
    FloorMat->EnsureIsComplete();
    LightMesh->GetMaterial(0)->EnsureIsComplete();
    MopFriend->GetMaterial(0)->EnsureIsComplete();
    MopFriend->GetMaterial(1)->EnsureIsComplete();
#endif
    const TCHAR* Names[]={TEXT("SM_15A_Recruit_Field"),TEXT("SM_15B_Sentinel_Field"),TEXT("SM_15C_Orderly_Field")};
    for(int I=0;I<3;++I)
    {
        auto& Soldier=Watch.Bone[I];
        const FString Path=FString::Printf(TEXT("/Game/Building/HarborKit/RavenActors/CastleWatch/%s.%s"),Names[I],Names[I]);
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Path);
        if(!Mesh || !Mesh->GetMaterial(0) || Mesh->GetMaterial(0)->GetName()!=TEXT("M_NR_NightWatch"))return false;
#if WITH_EDITOR
        if(!I)Mesh->GetMaterial(0)->EnsureIsComplete();
#endif
        Soldier.Pivot=Group({},Keep);
        Soldier.Body=NewObject<UStaticMeshComponent>(Actor);
        Soldier.Body->SetupAttachment(Soldier.Pivot);
        Soldier.Body->SetMobility(EComponentMobility::Movable);
        Soldier.Body->SetCanEverAffectNavigation(false);
        Soldier.Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Soldier.Body->SetStaticMesh(Mesh);
        Soldier.Body->SetCastShadow(true);
        Soldier.Body->RegisterComponent();
        Soldier.Coat=Soldier.Body->CreateDynamicMaterialInstance(0);
        auto* ContactPlane=NewObject<UStaticMeshComponent>(Actor);
        ContactPlane->SetupAttachment(Soldier.Pivot);
        ContactPlane->SetMobility(EComponentMobility::Movable);
        ContactPlane->SetCanEverAffectNavigation(false);
        ContactPlane->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        ContactPlane->SetStaticMesh(GroundPlane.Get());
        ContactPlane->SetCastShadow(false);
        ContactPlane->SetRelativeLocation({0.,0.,.12});
        ContactPlane->SetRelativeScale3D(FVector(4.));
        ContactPlane->SetTranslucentSortPriority(-4);
        ContactPlane->RegisterComponent();
        Soldier.FloorInk=ContactPlane->CreateDynamicMaterialInstance(0,FloorMat);
        if(!Soldier.FloorInk || !Soldier.Coat)return false;
        auto* Spark=NewObject<UStaticMeshComponent>(Actor);
        Spark->SetupAttachment(Soldier.Pivot);
        Spark->SetMobility(EComponentMobility::Movable);
        Spark->SetCanEverAffectNavigation(false);
        Spark->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Spark->SetStaticMesh(LightMesh);
        Spark->SetCastShadow(false);
        Spark->SetTranslucentSortPriority(1);
        Spark->RegisterComponent();
        Soldier.Dust=Spark;
        Soldier.Stream=Spark->CreateDynamicMaterialInstance(0);
        if(!Soldier.Stream)return false;
        Soldier.Pose(I,EAction::Rest,0.,true);
        Show(Soldier.Pivot,false);
    }
    auto& Pal=Watch.Puddle;
    Pal.Body=Group({},Watch.Bone[2].Pivot);
    Pal.Guard=SpawnGel(Actor,Pal.Body,Pal.Gel,1.,false,3,MopFriend);
    if(!Pal.Guard || !Pal.Gel.Paint[0] || !Pal.Gel.Paint[1])return false;
    Show(Pal.Body,false);
    const auto* Cmd=FCommandLine::Get();
    Watch.Active=FParse::Param(Cmd,TEXT("CastleWatch")) && FParse::Param(Cmd,TEXT("FrostgatePractice"));
    UE_LOG(LogGuildTrial,Display,TEXT("CastleWatch 15ABC | 3 static carriers | 13 WPO clips | review=%d"),int(Watch.Active));
    if(!Watch.Active)return true;

    // The extra comparison animals only exist in the explicit rehearsal.
    int32 Index=1;
    FParse::Value(Cmd,TEXT("WatchShot="),Index);
    Watch.Shot=FMath::Clamp(Index-1,0,Shots-1);
    Watch.Close=FParse::Param(Cmd,TEXT("WatchClose"));
    Watch.HUD=!FParse::Param(Cmd,TEXT("WatchClean"));
    for(int Form=0;Form<3;++Form)
    {
        FTile& T=Watch.Trio[Form];
        T.Body=Group({},Keep);
        NewGuardian(T,Form==0?1.09:Form==1?.54:.44,false,Form);
        if(!T.Guard || !T.Gel.Paint[0] || !T.Gel.Paint[1])return false;
        Show(T.Body,false);
    }
    if(!Watch.Rose.Spawn(Actor,Keep,.91))return false;
    Watch.RoseShade=FrostPiece(Keep,TEXT("Shade"),{},0.,.69);
    Watch.Perch=Group({},Keep);
    if(!Watch.RoseShade || !Watch.Wing.Bind(FrostPiece(Watch.Perch,TEXT("VWing"),{-85.,-53.,-1.})))return false;
    if(!FrostPiece(Watch.Perch,TEXT("Shade"),{0.,0.,.35},0.,1.17))return false;
    Show(Watch.Rose.Visual,false);Show(Watch.RoseShade,false);Show(Watch.Perch,false);
    return true;
}

void WatchGel(int Form,V2 At,double Yaw,double Time,bool Cut)
{
    FTile& T=Watch.Trio[Form];
    const double Frame=FMath::Fmod(Time*24.,96.);
    double Z=0.;
    if(Form)
    {
        const auto& Path=WatchArt::EmeraldPaths[Form-1];
        const int L=FMath::Clamp(FMath::FloorToInt(Frame),0,95);
        auto AtKey=[&](int K){return FMath::Lerp(Path[L][K],Path[L+1][K],Frame-L);};
        At+=V2(AtKey(0),AtKey(1)).GetRotated(Yaw);
        Z=AtKey(2);Yaw+=AtKey(3);
    }
    T.Body->SetRelativeLocationAndRotation(XYZ(At,1.1+Z),FRotator(0.,Yaw,0.));
    T.Gel.Pin(Z);
    T.Gel.SourceFrame(float(Frame),Cut);
    T.Gel.Publish(FLinearColor(float(Time),0.,0.),FLinearColor::Black,FLinearColor::Black);
    T.Gel.Contact->SetVectorParameterValue(TEXT("Duty"),FLinearColor(0.,0.,float(FMath::Clamp(Z/36.,0.,1.))));
    T.Gel.HasPose=true;
}

void WatchRose(V2 Centre,double Time)
{
    using namespace NightRose;
    FShot R;
    R.Clock=Time;
    double T=FMath::Fmod(Time,6.);
    for(auto Action:{EMove::Wing,EMove::Thorn,EMove::Garden})
    {
        T-=.4;
        if(T<0.)break;
        if(T<Length(Action)){R.Move=Action;R.Age=T;break;}
        T-=Length(Action);
    }
    R.From=WorldPos(Centre+V2(8.,-26.),3.);
    R.Aim=WorldPos(Centre+V2(-112.,153.),3.);
    const auto Body=Evaluate(R);
    Apply(Watch.Rose.Visual,Watch.Rose.BodyPaint,R,Body);
    Watch.RoseShade->SetRelativeLocation(XYZ(LocalXY(Body.Body),1.2));
}

// Two tangent straights and two semicircles. Integrating the actual authored
// speed around the bends also prevents a jump at the end of the route.
static V2 PatrolArc(double Time,double Speed,double Straight,double Bend,double& Heading)
{
    const double Half=Straight+Bend;
    const double Phase=FMath::Fmod(Time,2.*Half);
    const bool Back=Phase>=Half;
    const double U=Back?Phase-Half:Phase;
    const double HalfSpan=.5*Speed*Straight,Radius=Speed*Bend/PI;
    const double Turn=PI*FMath::Clamp((U-Straight)/Bend,0.,1.);
    Heading+=Back?180.:0.;
    const V2 Along=V2(0.,1.).GetRotated(Heading);
    const V2 SideAxis(-Along.Y,Along.X);
    Heading+=FMath::RadiansToDegrees(Turn);
    return Along*(FMath::Min(Straight,U)*Speed-HalfSpan+Radius*FMath::Sin(Turn))-SideAxis*(Radius*FMath::Cos(Turn));
}

void UpdateWatch(const FRun& S)
{
    using namespace WatchArt;
    if(OldGallery)return;
    auto& W=Watch;
    const bool RoomCut=W.LastRoom!=S.RoomView || W.Cut;
    if(!W.Active && Joined && !S.TimeStopped() && W.Last>=0.)
        W.Clock+=FMath::Clamp(S.Time-W.Last,0.,.18);
    W.Last=S.Time;W.LastRoom=S.RoomView;
    W.Cut=false;
    const double Now=W.Active?W.Time:W.Clock;
    // A placed trap/monster wins the floor. The orderly keeps clear of the
    // nest and steps out of the way once a raid or manual test starts.
    const bool Free=Joined && !S.Combat() && S.Beat!=EBeat::Audience && S.Beat!=EBeat::Spark && !GelPlay.Active();
    const int Focused=W.Active?W.Room():OldTrap;
    const V2 Centre=Vault::Centre(Focused);
    for(int I=0;I<3;++I)
    {
        auto& Soldier=W.Bone[I];
        V2 At(0.,0.);
        double Yaw=23.,Scale=.89,T=Now;
        EAction ActingTake=EAction::Rest;
        bool On=false;
        if(W.Active)
        {
            // Keep the line roughly parallel to the back wall; the real
            // isometric camera sees the same floor and the same lights.
            const double X=(I-1)*213.;
            switch(W.Shot)
            {
            case 0:
                On=true;At=V2(X,I==1?-52.:-5.);Yaw=11.+13.*I;
                T+=I*.47;break;
            case 2:
                On=I==0;ActingTake=EAction::Catch;Scale=.97;Yaw=36.;break;
            case 3:
                On=I<2;At=V2(I?131.:-129.,I?-26.:3.);Yaw=I?39.:6.;
                ActingTake=EAction::Duty;break;
            case 4:
                On=I==2;At=V2(28.,-49.);Yaw=26.;Scale=.95;ActingTake=EAction::Duty;break;
            case 5:
                On=true;At=V2(X,I==1?-39.:21.);Yaw=13.+10.*I;ActingTake=EAction::Reform;break;
            case 8:
                {
                    On=true;ActingTake=EAction::March;Yaw=78.;
                    const auto& Clip=Clips[I][int(ActingTake)];
                    At=V2(X*.78,(I-1)*58.)+PatrolArc(T,Clip.Speed*Scale,4.75,1.25,Yaw);
                }
                break;
            default:break;
            }
            At+=Centre;
        }
        else if(Free)
        {
            const int Home=I==0?9:I==1?2:OldTrap;
            const auto& R=S.Data.Rooms[Home];
            On=(S.RoomView<0 || Home==S.RoomView) && (R.Empty() || (I==2 && R.Slime() && !R.Fire() && Tile[Home].Guard));
            At=Vault::Centre(Home)+V2(I==2?184.:I?0.:-33.,I==2?-54.:I?-13.:29.);
            Scale=I==1?.82:.76;
            Yaw=I==2?19.:I?17.:25.;
            if(I==2)ActingTake=EAction::Duty;
            if(I==1)
            {
                T=FMath::Fmod(T,21.);
                if(T>=15.){T-=15.;ActingTake=EAction::Duty;}
            }
            if(I==0)
            {
                const auto& Clip=Clips[I][int(EAction::March)];
                const double Cycle=Clip.Frames/24.;
                T=FMath::Fmod(T+2.,12.+Cycle*8.);
                const bool March=T>=12.;
                const double PathTime=March?T-12.:0.;
                Yaw=77.;
                At=Vault::Centre(Home)+V2(-47.,25.)+PatrolArc(PathTime,Clip.Speed*Scale,3.*Cycle,Cycle,Yaw);
                if(March){ActingTake=EAction::March;T=PathTime;}
                else
                {
                    Yaw-=53.*FGelResponse::Smooth(0.,.8,T)*(1.-FGelResponse::Smooth(11.2,12.,T));
                    if(T>=3. && T<9.){ActingTake=EAction::Catch;T-=3.;}
                }
            }
        }
        const bool Cut=RoomCut || !Soldier.Pivot->IsVisible();
        Show(Soldier.Pivot,On);
        if(On)
        {
            Soldier.Pivot->SetRelativeTransform(FTransform(FRotator(0.,Yaw,0.),XYZ(At,1.05),FVector(Scale)));
            Soldier.Pose(I,ActingTake,T,Cut);
        }
    }
    // Companion's geometry shares the broom's clock. Only the contact disc
    // needs the root projection on the CPU, including during the two hops.
    const bool Visit=W.Bone[2].Pivot->IsVisible() && W.Bone[2].Take==Clips[2][int(EAction::Duty)].First
        && (W.Active || S.Data.Rooms[OldTrap].Slime());
    auto& Pal=W.Puddle;
    Show(Pal.Body,Visit);
    if(Visit)
    {
        const float Frame=W.Bone[2].Row-float(W.Bone[2].Take);
        const int Left=FMath::Clamp(FMath::FloorToInt(Frame),0,143);
        auto KeyAt=[&](int K){return FMath::Lerp(BroomTrack[Left][K],BroomTrack[Left+1][K],double(Frame-Left));};
        Pal.Gel.SourceFrame(Frame,RoomCut);
        Pal.Gel.Publish(FLinearColor(float(Now),0.,0.),FLinearColor::Black,FLinearColor::Black);
        Pal.Gel.Ground->SetRelativeLocation({KeyAt(0),KeyAt(1),.39});
        Pal.Gel.Ground->SetRelativeScale3D(FVector(1.33));
        Pal.Gel.Contact->SetVectorParameterValue(TEXT("Duty"),FLinearColor(0.,0.,float(FMath::Clamp(KeyAt(2)/55.,0.,1.))));
    }
    if(!W.Perch)return;
    for(int I=0;I<3;++I)
    {
        const bool On=W.Active && (W.Shot==1 || (W.Shot==0 && I!=0));
        Show(W.Trio[I].Body,On);
        if(!On)continue;
        V2 Foot;
        if(W.Shot==0)Foot=I==1?V2(-104.,57.):V2(74.,93.);
        else Foot=I==0?V2(0.,-47.):I==1?V2(206.,22.):V2(-246.,58.);
        WatchGel(I,Centre+Foot,I==0?23.:I==1?46.:3.,Now,RoomCut);
    }
    const bool RoseOn=W.Active && W.Shot==6;
    Show(W.Rose.Visual,RoseOn);Show(W.RoseShade,RoseOn);
    if(RoseOn)WatchRose(Centre,Now);
    const bool WingOn=W.Active && W.Shot==7;
    Show(W.Perch,WingOn);
    if(WingOn)
    {
        W.Perch->SetRelativeLocation(XYZ(Centre,1.2));
        W.Wing.Pose(Now,RoomCut,true);
    }
}
