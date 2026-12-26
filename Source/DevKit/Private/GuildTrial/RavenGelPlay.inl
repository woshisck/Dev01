// Interactive practice uses the actual guardian in the regular Frostgate room.
// No extra actor, map, save slot or skill damage is created by this controller.
struct FSlimePractice
{
    int Room=INDEX_NONE;
    bool Paused=false,Following=false,Food=false,WindUp=false,Jumping=false,Swallowing=false,HUD=true;
    V2 Pos=V2(-76.,5.),Goal=Pos,Bait=Pos,Velocity=V2::ZeroVector,From=Pos;
    double Time=0.,Yaw=0.,Bite=0.,Charge=0.,Flight=0.,Hit=0.,Remaining=0.;
    UStaticMeshComponent* Crumbs[9]{};
    UStaticMeshComponent* Pedestal=nullptr;
    USceneComponent* Trail=nullptr;
    int Meals=0,Leaps=0;
    bool Active()const{return Room!=INDEX_NONE;}
    static V2 Limit(V2 P)
    {
        return {FMath::Clamp(P.X,-258.,258.),FMath::Clamp(P.Y,-109.,109.)};
    }
    void Seek(V2 P,bool Eat)
    {
        if(!Active() || Paused || Jumping || WindUp || P.X< -3000.)return;
        Goal=Limit(P);
        Food=Eat;
        Swallowing=false;
        Bite=0.;
        if(Food)
        {
            Bait=Goal;
            const V2 To=Bait-Pos;
            const V2 Arrow=To.Size()>8.?To.GetSafeNormal():V2(0.,1.);
            Goal=Limit(Bait-Arrow*121.);
            Yaw=FRun::Angle(Arrow)-90.;
        }
    }
    void AimAt(V2 P)
    {
        if(!WindUp || Paused || P.X< -3000.)return;
        Goal=Limit(P);
        if((Goal-Pos).Size()>1.)Yaw=FRun::Angle(Goal-Pos)-90.;
    }
    void ChargeAt(V2 P)
    {
        if(Paused || Jumping || WindUp || !Active())return;
        WindUp=true;Following=Food=Swallowing=false;
        AimAt(P.X< -3000.?Pos+V2(0.,1.).GetRotated(Yaw)*198.:P);
        Velocity=V2::ZeroVector;Charge=0.;Bite=0.;
    }
    const TCHAR* Label()const
    {
        if(Paused)return TEXT("已暂停");
        if(WindUp)return TEXT("蓄力");
        if(Jumping)return TEXT("扑击");
        if(Hit>.015)return TEXT("回弹");
        if(Food)return Swallowing?TEXT("吸食"):TEXT("寻食");
        return Velocity.SizeSquared()>1.?TEXT("滑行"):TEXT("待机");
    }
} GelPlay;

void StartGelPractice(int I)
{
    auto& T=Tile[I];
    if(!T.Guard)return;
    auto& P=GelPlay;
    P.Room=I;
    // The original plate stays in the room, hidden only for free movement.
    for(USceneComponent* Child:T.Moss->GetAttachChildren())
        if(auto* M=Cast<UStaticMeshComponent>(Child);M && M->GetStaticMesh() &&
            M->GetStaticMesh()->GetName().EndsWith(TEXT("_Nest")))P.Pedestal=M;
    if(P.Pedestal)P.Pedestal->SetHiddenInGame(true);
    P.Trail=Group({},T.Clear);
    for(int K=0;K<9;++K)
    {
        P.Crumbs[K]=Part(P.Trail,K%3==1?Gold:Grain,{0,0,4},{7.,6.,6.},K%2?Ball:Cube,
                         FRotator(11.*K,23.*K,44.+K*3.));
        P.Crumbs[K]->SetCastShadow(true);
    }
    Show(P.Trail,false);
    T.Gel.Reset();
    UE_LOG(LogGuildTrial,Display,TEXT("Raven Gel practice | physical room %d, 1 rest mesh, live WPO"),I);
}
void StopGelPractice()
{
    auto& P=GelPlay;
    if(!P.Active())return;
    auto& T=Tile[P.Room];
    Show(P.Trail,false);
    if(P.Pedestal)P.Pedestal->SetHiddenInGame(false);
    T.Moss->SetRelativeLocation(XYZ(Vault::Guard(),2.1));
    T.Gel.Reset();
    P.Room=INDEX_NONE;
}
void MoveGel(double Dt,bool Holding)
{
    auto& P=GelPlay;
    if(!P.Active())return;
    auto& T=Tile[P.Room];
    if(P.Paused)
    {
        T.Gel.Advance(P.Time,1.,true,P.Pos,P.Yaw,0.,0.,0.);
        return;
    }
    // Seek by acceleration and braking distance. Contact, rather than any
    // particular frame, starts aspiration or triggers the landing impulse.
    for(double Left=Dt;Left>1.e-7;)
    {
        const double D=FMath::Min(Left,1./120.);Left-=D;
        P.Time+=D;
        P.Hit=FMath::Max(0.,P.Hit-7.2*D);
        if(P.WindUp)
        {
            P.Charge=FMath::Min(1.,P.Charge+D*1.96);
            if(!Holding && P.Charge>.84)
            {
                P.From=P.Pos;P.WindUp=false;P.Jumping=true;P.Flight=0.;
                P.Remaining=.46+.00033*(P.Goal-P.Pos).Size();
            }
        }
        else if(P.Jumping)
        {
            P.Flight=FMath::Min(1.,P.Flight+D/P.Remaining);
            P.Pos=FMath::Lerp(P.From,P.Goal,P.Flight);
            if(P.Flight>=1.){P.Jumping=false;P.Hit=1.;++P.Leaps;}
        }
        else
        {
            const V2 Delta=P.Goal-P.Pos;
            const double Distance=Delta.Size();
            if(!P.Food && Distance>8.)P.Yaw=FRun::Angle(Delta)-90.;
            const V2 GoalVelocity=Delta.GetSafeNormal()*FMath::Min(260.,FMath::Sqrt(2.*960.*Distance));
            P.Velocity+=(GoalVelocity-P.Velocity).GetClampedToMaxSize(1150.*D);
            if(Distance<=FMath::Max(.42,P.Velocity.Size()*D))
            {P.Pos=P.Goal;P.Velocity=V2::ZeroVector;}
            else P.Pos=FSlimePractice::Limit(P.Pos+P.Velocity*D);
            if(P.Food && Distance<9. && FMath::Abs(FMath::FindDeltaAngleDegrees(T.Gel.Heading,P.Yaw))<12.)
            {
                P.Swallowing=true;
                P.Bite+=D;
                if(P.Bite>=1.48){P.Food=false;P.Swallowing=false;P.Bite=0.;++P.Meals;}
            }
            if(!P.Food && Distance<.5 && P.Hit<=0.)
                P.Yaw+=FMath::Clamp(FMath::FindDeltaAngleDegrees(P.Yaw,0.),-D*106.,D*106.);
        }
    }
    const double Air=P.Jumping?4.*P.Flight*(1.-P.Flight):0.;
    const double Suction=P.Swallowing?1.-FGelResponse::Smooth(1.16,1.46,P.Bite):0.;
    T.Gel.Advance(P.Time,1.,false,P.Pos,P.Yaw,Suction,P.WindUp?P.Charge:0.,Air,P.Hit);
    T.Gel.Pin(Air*87.);
    T.Moss->SetRelativeLocation(XYZ(P.Pos,2.12));
    T.Body->SetRelativeLocationAndRotation({0.,0.,Air*87.},FRotator(0.,T.Gel.Heading,0.));
    Show(P.Trail,P.Food);
    if(P.Food)
    {
        const V2 Front=V2(0.,1.).GetRotated(T.Gel.Heading);
        for(int K=0;K<9;++K)
        {
            const double U=FGelResponse::Smooth(.3+.07*K,.6+.07*K,P.Bite);
            const V2 Jitter=V2(12.+K*2.,0.).GetRotated(K*137.);
            const V2 Here=FMath::Lerp(P.Bait+Jitter,P.Pos+Front*116.,U)
                +V2(Front.Y,-Front.X)*(FMath::Sin(PI*U)*FMath::Sin(8.7*U+K)*7.);
            const double Radius=(K%2?.085:.055)*(1.-U);
            auto* Crumb=P.Crumbs[K];
            Crumb->SetRelativeLocation(XYZ(Here,5.+17.*U+5.*FMath::Sin(PI*U)));
            Crumb->SetRelativeScale3D(FVector(FMath::Max(.0001,Radius)));
            Crumb->SetRelativeRotation(FRotator(73.*K+280.*U,33.*K,19.+29.*K+150.*U));
        }
    }
}
