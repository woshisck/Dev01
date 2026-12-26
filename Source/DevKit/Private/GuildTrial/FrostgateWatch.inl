// Project the route's entry, engagement and exit distances on the B set.
// These are the very same three character actors used by People() on the board.
// Never advance, heal or damage an actor here; FRun is the sole simulation.
    void WatchParty(const FRun& S,int RoomId)
    {
        const int K=S.Road.Find(RoomId);
        if(K<1)return;
        const double DoorAt=(K-.5)*Side;
        const float Rate=S.TimeStopped()?0.f:float(S.Speed);
        const double Lift=FMath::Clamp((S.Along-DoorAt+Side*.50)/54.,0.,1.);
        if(Grate)Grate->SetRelativeLocation({0,0,193.*Lift*Lift*(3.-2.*Lift)});
        for(int J=0;J<3;++J)
        {
            auto& F=Figures[J];
            const auto& H=S.Heroes[J];
            const bool Passed=(H.Visited & uint16(1<<RoomId))!=0;
            const bool Out=H.Gone || !H.Present || (!H.Forward() && !Passed && !H.Flee);
            const bool Fallen=H.HP<=0;
            const double D=(Fallen?S.FallenAt[J]:H.Flee?S.RunBack:S.Along)-DoorAt;
            const bool Visible=!Out && D>=-148. && (!Fallen || H.Fall<=1.8);
            Show(Contact[J],Visible);
            if(!Visible){F.Person->SetActorHiddenInGame(true);continue;}
            // Stagger the three silhouettes against the camera. The shield hits
            // the front of the group and the mage stays in the far lane.
            const double Spread=FMath::Clamp(1.+D/146.,0.,1.);
            const double Past=FMath::Clamp((D-154.)/240.,0.,1.);
            const double X=D<0?182.-D*.94:D<=91.?182.-D*1.43:51.87-(D-91.)*1.24;
            const double Offset=FMath::Lerp((J-1)*35.,J==A?10.:J==B?-29.:90.,Spread)*(1.-Past);
            const double Y=(15.+(1-J)*101.)*Spread;
            const V2 Feet(X+Offset,FMath::Lerp(Y,-136.,Past*Past));
            const bool Stride=!Fallen && (H.Flee || S.Clash!=RoomId) && S.TrialHold<=0.;
            const double Heading=H.Flee?0.:Fallen?180.:S.Clash==RoomId?FRun::Angle(V2(-94.,19.)-Feet):180.+25.*Past;
            const double Swing=FMath::Sin(PI*H.Swing/.39);
            const double Fall=FMath::Clamp(H.Fall/.46,0.,1.);
            const V2 Dir=V2(FRotator(0,Heading,0).Vector());
            const V2 Mark=Feet+Dir*(Swing*22.-Fall*21.);
            if(Contact[J])
            {
                Contact[J]->SetRelativeLocation({Mark.X+Fall*57.,Mark.Y,1.8});
                Contact[J]->SetRelativeScale3D({.61+Fall*.53,.45,1.});
            }
            const double StepUp=FMath::Clamp(1.-(Feet-V2(182.6,27.4)).Size()/91.,0.,1.);
            Pose(F,WorldPos(Mark,4.+StepUp*10.+Fall*24.+Swing*8.),Heading,Stride,Fallen?0.f:Rate*(Stride?.65f:1.f));
            Acting[J].Perform(false,!H.Flee,0.,Swing);
            if(Fall>0 || Swing>0 || H.Hurt>0)
                F.Person->SetActorRotation(FRotator(0,Heading-45.,-Fall*85.+Swing*15.-H.Hurt*28.));
        }
    }
    void ChamberPose(const FRun& S)
    {
        const int I=S.RoomView;
        const auto& R=S.Data.Rooms[I];
        const bool Fighting=S.Testing && S.Combat();
        const double FireJet=Fighting?S.Jets[I]:0.;
        if(Fighting)WatchParty(S,I);
        else
        {
            if(Grate)Grate->SetRelativeLocation(FVector::ZeroVector);
            for(auto* ShadowPool:Contact)Show(ShadowPool,false);
        }
        Show(Detail.Embers,R.Fire());
        if(R.Fire())
        {
            Show(Detail.Plumes,FireJet>0.);
            if(FireJet>0.)
                Detail.Plumes->SetRelativeScale3D({1.,1.,.21+1.34*FMath::Sin(PI*FireJet/1.07)+.09*FMath::Sin(FireJet*24)});
        }
        Show(Detail.Moss,R.Slime() && (!Fighting || S.Monster[I]>0));
        if(R.Slime() && Detail.Guard)GuardianBeat(Detail,I,S);
        else if(R.Slime())
        {
            const double Bounce=Fighting?FMath::Sin(PI*S.Bounce[I]/.42):0.;
            const double Pulse=(S.TimeStopped()?0.:.032*FMath::Sin(S.Time*2.83))+Bounce*.16;
            const double Aim=Fighting?FMath::Clamp((S.Along-(S.Road.Find(I)-1)*Side)/142.,0.,1.):0.;
            Detail.Body->SetRelativeLocation({Bounce*46.,Bounce*27.,1.+Bounce*32.});
            Detail.Body->SetRelativeScale3D({1.-Pulse*.54,1.-Pulse*.54,1.+Pulse});
            Detail.Body->SetRelativeRotation(FRotator(0,FMath::Lerp(18.+3.*FMath::Sin(S.Time*1.26),-60.,Aim),0));
        }
        MoonDust->SetRelativeLocation({1.5*FMath::Cos(S.Time*.44),0,4.2*FMath::Sin(S.Time*.63)});
    }
