// A single rest mesh is shared by the workshop hatchlings and all guardians.
// Their simulation inputs, per-instance springs and shader history stay separate.
FTile Nursery[3];
double LastMeal=-100.,LastCollect=-100.;
int PreviousLevel=INDEX_NONE,PreviousDay=INDEX_NONE;
bool CollectedOnce=false;

void NewGuardian(FTile& T,double Size,bool Cellar=false,int Form=INDEX_NONE)
{
    T.Guard=SpawnGel(Actor,T.Body,T.Gel,Size,Cellar,Form);
}
#include "GuildTrial/RavenGelPlay.inl"
void GuardianBeat(FTile& T,int I,const FRun& S)
{
    if(GelPlay.Room==I)return;
    const bool Waves=!S.Invaders.IsEmpty();
    const int Choice=Waves?S.WaveTarget(I):INDEX_NONE;
    const bool Engage=S.Combat() && (Waves?Choice!=INDEX_NONE:S.Clash==I);
    const bool Active=S.Combat() && S.Bounce[I]>0.;
    V2 Dir=V2(0.,1.).GetRotated(23.);
    // Keep the aim that actually landed the hit, including the lethal hit.
    // Turning to the next hero mid-jump would swing the whole body sideways.
    if(Active && T.Gel.HasPose)Dir=V2(0.,1.).GetRotated(T.Gel.Heading);
    else if(Engage)
    {
        const FHero* Target=Waves?&S.Invaders[Choice].H:nullptr;
        if(!Waves)for(const auto& H:S.Heroes)if(H.Forward()){Target=&H;break;}
        if(Target)
        {
            const V2 Gap=Plan(Target->At-Cell(I))-Vault::Guard();
            Dir=Gap.GetSafeNormal();
            // Allow for the projected nose, the armour and the extra WPO stretch.
            T.Gel.Reach=FMath::Clamp(Gap.Size()-117.,16.,52.);
        }
    }
    const double Aim=FRun::Angle(Dir)-90.;
    // Before the next hit, build tension on the actual defender cooldown.
    // On hit, follow the same .42s timer that was armed by Fight. Motion of
    // the actor only supplies the trajectory, never the deformation.
    const double Hold=Engage?FGelResponse::Smooth(.46,.88,Waves?S.GuardClock[I]:S.DefenderClock):0.;
    const double Attack=Active?1.-FMath::Clamp(S.Bounce[I]/.42,0.,1.):1.;
    const double Flight=Active?FMath::Sin(PI*FMath::Pow(Attack,.72)):0.;
    const double Land=Active?FGelResponse::Smooth(.44,.72,Attack)*(1.-FGelResponse::Smooth(.75,.98,Attack)):0.;
    const V2 Displacement=Dir*(T.Gel.Reach*Flight-14.*Hold);
    T.Gel.Advance(S.Time,S.Combat()?double(S.Speed):1.,S.TimeStopped(),Displacement,Aim,0.,Hold,Flight,Land);
    T.Gel.Pin(31.*Flight);
    T.Body->SetRelativeLocationAndRotation(XYZ(Displacement,4.1+31.*Flight),FRotator(0.,T.Gel.Heading,0.));
}
void SpawnNursery()
{
    for(int I=0;I<3;++I)
    {
        auto& T=Nursery[I];
        T.Body=Group({},Worktops[3]);
        NewGuardian(T,I==2?.196:.174,true,I==2?1:2);
        T.Gel.Clock=I*1.37;
    }
}
void CareForGel(const FRun& S)
{
    // Detect accepted orders from the existing simulation. Failed transactions,
    // reopening the desk and restoring a save must not retrigger them.
    const bool Here=S.Inn() && S.Data.Shops.Find(3)>=0;
    const auto& Pub=S.Pub;
    if(PreviousDay!=Pub.Day || S.Time<LastMeal || S.Time<LastCollect)
    {
        LastMeal=LastCollect=-100.;PreviousDay=Pub.Day;PreviousLevel=Pub.SlimeLevel;
        CollectedOnce=Pub.EarnedGoo;
    }
    if(Here && S.Trading() && S.Desk==EPlace::Nest)
    {
        if(Pub.SlimeLevel>PreviousLevel)LastMeal=S.Time;
        if(Pub.EarnedGoo && !CollectedOnce)LastCollect=S.Time;
    }
    PreviousLevel=Pub.SlimeLevel;CollectedOnce=Pub.EarnedGoo;
    const bool Luring=S.Trading() && S.Desk==EPlace::Nest && S.Job>=0 &&
        S.Job<int(UE_ARRAY_COUNT(MenuBook)) && MenuBook[S.Job].Output==InnB::Slime && S.WorkLeft>0.;
    const double Done=S.Chapter()?FMath::Clamp(1.-(S.Time-S.MadeAt[2])/.65,0.,1.):Luring?1.-S.WorkLeft/FMath::Max(.01,S.WorkDuration):0.;
    for(int I=0;I<3;++I)
    {
        auto& T=Nursery[I];
        if(!T.Guard)continue;
        if(!Here){T.Gel.Reset();continue;}
        const double Delay=I==2?0.:.13+.17*I;
        const double Eats=S.Time-LastMeal-Delay;
        const double DropsNow=S.Time-LastCollect-Delay;
        const double Eat=FGelResponse::Smooth(0.,.28,Eats)*(1.-FGelResponse::Smooth(1.,1.31,Eats));
        const double Lure=FGelResponse::Smooth(Delay*.4,.39,Done)*(1.-FGelResponse::Smooth(.78,1.,Done));
        const double Yield=FGelResponse::Smooth(0.,.31,DropsNow)*(1.-FGelResponse::Smooth(.38,.57,DropsNow));
        const double Hungry=FMath::Max(Eat,Lure);
        const double Attention=S.Desk==EPlace::Nest?1.:0.;
        // Rest on the existing copper bowl in workstation-local coordinates.
        // Approach the lip, then rock back when the food has been swallowed.
        const V2 Home=I==0?V2(341.,322.6):I==1?V2(303.,322.6):V2(322.,347.2);
        const double SideSign=I==1?-1.:I==2?0.:1.;
        const V2 Goal=Home+V2(SideSign*1.4,I==2?3.9:4.)*Hungry;
        const double Aim=(I==2?-8.:-SideSign*31.)+Attention*7.;
        T.Gel.Advance(S.Time,1.,S.TimeStopped(),Goal,Aim,Hungry,.78*Yield,0.,.44*Yield);
        T.Gel.Pin(1.1*Hungry);
        T.Body->SetRelativeLocationAndRotation(XYZ(Goal,45.47+1.1*Hungry),FRotator(0,T.Gel.Heading,0));
    }
}
