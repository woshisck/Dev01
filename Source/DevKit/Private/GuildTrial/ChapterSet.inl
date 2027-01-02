    // Attached to the existing rooms. Use the same nursery mesh, shader and
    // grounding code for the temporary form as for a hatchling in the vat.
    FTile Hatchling;
    USceneComponent *SphereStand=nullptr,*Charged=nullptr,*Envelope=nullptr,*AudienceGate=nullptr;
    TArray<FStandIn> Patrol;
    // Inline skinning on 5.8 can restore a mid-blink rig with a fresh pair
    // of GPU buffers and an invalid previous sample. Let the body produce
    // its first visible poses before re-enabling Blink and Focus. Keep each
    // actor, its pose and the animation clock running across the transition.
    uint64 CourtCurveFrame=0,ThroneCurveFrame=0;
    void GuardFacialCurves(const FRun& S)
    {
        if(!Court::Active() || !StoryCast)return;
        // The throne alternates its skinned actor with the strike pose.
        // Avoid stale facial samples on the first normal pose after each hit.
        if(S.Inn() || S.Combat() || (S.Formal() && S.Year.InBattle()) || S.KingStrike>0. || S.Dust>0.)
            ThroneCurveFrame=GFrameCounter+6;
        if(ThroneCurveFrame)
        {
            const bool Striking=GFrameCounter<ThroneCurveFrame;
            for(auto* Rig:{&King,&Supervisor})
                if(Rig->Person)Rig->Person->GetSkeletalMeshComponent()->bDisableMorphTarget=Striking;
            if(!Striking)ThroneCurveFrame=0;
        }
        if(!S.Inn())CourtCurveFrame=GFrameCounter+6;
        if(!CourtCurveFrame)return;
        const bool Crossing=GFrameCounter<CourtCurveFrame;
        for(auto* Rig:{&Player,&Dealer,&Assistant,&Visitor})
            if(Rig->Person)Rig->Person->GetSkeletalMeshComponent()->bDisableMorphTarget=Crossing;
        for(auto& Rig:Figures)
            if(Rig.Person)Rig.Person->GetSkeletalMeshComponent()->bDisableMorphTarget=Crossing;
        if(!Crossing)CourtCurveFrame=0;
    }
    #include "GuildTrial/Dusk/Interiors.inl"
    void ChapterProps()
    {
        BuildDusk();
        if(!Fusion())return;
        Hatchling.Body=Group({});NewGuardian(Hatchling,.26);
        SphereStand=Group(XYZ(Vault::Site(FRun::OrbSpot()),2.));
        for(int J=0;J<4;++J)
        {
            const double R=82.-9.*J;
            Piece(SphereStand,J%2?Gold:Ink,{0,0,4.+J*7},{R,R,8},Drum);
        }
        Piece(SphereStand,Violet,{0,0,55},{38,38,64},Drum);
        for(double Y:{-1.,1.})for(double X:{-1.,1.})
        {
            Piece(SphereStand,Gold,{14.*X,14.*Y,52},{6,6,53},Drum);
            Piece(SphereStand,Gold,{19.*X,19.*Y,93},{9,9,36},Cone);
        }
        Piece(SphereStand,Gold,{0,0,82},{64,64,11},Drum);
        Piece(SphereStand,Plum,{0,0,111},{58,58,58},Ball);
        Piece(SphereStand,Ice,{11,15,131},{10,9,10},Ball);
        Charged=Group({0,0,113},SphereStand);
        Piece(Charged,Aqua,{0,0,0},{60,60,60},Ball);
        Piece(Charged,TubeLight,{7,18,21},{15,16,15},Ball);
        Lamp(Charged,{0,0,42},{.14f,.74f,1.f},8.f,250.f);
        AudienceGate=Group(XYZ(Vault::Site(FRun::VisitorSpot())+V2(-61.,69.),4.));
        for(int J=0;J<40;++J)
        {
            const V2 Q=V2(92.,0).GetRotated(9.*J);
            Piece(AudienceGate,Rose,XYZ(Q),{J%5?11.:22.,12.,2.},Cube,FRotator(0.,9.*J,0.),PinkMat);
            if(J%8==0)
            {
                const V2 End=Q.GetRotated(144.);
                Piece(AudienceGate,Guide,XYZ((Q+End)*.5,2.),{(Q-End).Size(),4.,3.},Cube,FRotator(0.,FRun::Angle(End-Q),0.),PinkMat);
            }
        }
        Lamp(AudienceGate,{0,0,79},{.73f,.11f,.87f},10.f,238.f);
        Envelope=Group(XYZ(FRun::LetterSpot(),116.),CellarSet);
        Envelope->SetRelativeRotation(FRotator(0.,-17.,0.));
        auto PagePiece=[&](EColor Hue,FVector Where,FVector Dims,UStaticMesh* Mesh,FRotator Turn=FRotator::ZeroRotator)
        {auto* M=Part(Envelope,Hue,Where,Dims,Mesh,Turn);M->SetLightingChannels(false,true,false);};
        PagePiece(Cream,{0,0,0},{57,41,2.4},Cube);
        PagePiece(Gold,{0,0,1.5},{7,42,1.4},Cube);
        for(double Sign:{-1.,1.})PagePiece(Ochre,{Sign*14,-7,1.7},{32,1,1},Cube,FRotator(0.,-Sign*29.,0.));
        PagePiece(Wine,{0,0,3},{14,14,4},Drum);
        PagePiece(Gold,{0,0,5},{6,6,1},Drum);
        Show(Envelope,false);Show(Hatchling.Body,false);Show(SphereStand,false);Show(AudienceGate,false);
    }
    void ClearPatrol()
    {
        for(auto& ScoutModel:Patrol)if(ScoutModel.Model.Person && IsValid(ScoutModel.Model.Person))ScoutModel.Model.Person->Destroy();
        Patrol.Reset();
    }
    #include "GuildTrial/Campaign/Scene.inl"
    void ChapterPose(const FRun& S)
    {
        DuskState(S);
        GuardFacialCurves(S);
        if(!SphereStand)return;
        const bool Audience=S.Beat==EBeat::Audience;
        const bool Here=S.Chapter() && !S.Inn() && (S.RoomView<0 || S.RoomView==Dais);
        Show(Envelope,!S.Formal() && S.Chapter() && S.Beat==EBeat::Free && S.Backstage && !S.HasLetter());
        Show(SphereStand,Here && (S.CrystalHere() || (Audience && S.AudienceStep==5)));
        if(SphereStand->IsVisible())
        {
            Show(Charged,S.Data.CrystalRaids==0 && !S.Data.Summoned);
            Charged->SetRelativeLocation({0,0,113.+2.*FMath::Sin(3.*S.Time)});
        }
        Show(AudienceGate,Here && S.PatronHere());
        AudienceGate->SetRelativeRotation(FRotator(0.,42.*S.Time,0.));
        Show(Hatchling.Body,Here && S.Data.Disguised);
        if(Hatchling.Body->IsVisible())
        {
            Hatchling.Body->SetRelativeLocation(XYZ(Vault::Site(Vault::Altar()),52.));
            Hatchling.Gel.Advance(S.Time,1.,S.TimeStopped(),V2::ZeroVector,0.,0.,0.,0.,S.KingHit);
            Hatchling.Gel.Pin(0.);
        }
        UpdateFixtures(S);
        if(S.Formal()){SeasonCompany(S);return;}
        if(S.Invaders.IsEmpty()){if(Patrol.Num())ClearPatrol();return;}
        while(Patrol.Num()<S.Invaders.Num())
        {
            const int I=Patrol.Num()%3;
            auto& Stand=Patrol.AddDefaulted_GetRef();
            Stand.Model=NewLook(I==A?Rek:I==B?Scout:Apprentice);
            Stand.Seated.Make(Stand.Model);
        }
        const float Rate=S.TimeStopped()?0.f:float(S.Speed);
        for(int I=0;I<Patrol.Num();++I)
        {
            const auto& U=S.Invaders[I];
            const auto& H=U.H;
            auto& M=Patrol[I];
            if(H.Gone || (S.RoomView>=0 && U.Room!=S.RoomView)){M.Model.Person->SetActorHiddenInGame(true);continue;}
            const double Swing=FMath::Sin(PI*H.Swing/.39);
            const double Fall=FMath::Clamp(H.Fall/.46,0.,1.);
            const V2 Facing=V2(1.,0.).GetRotated(H.Turn);
            const V2 Spot=Plan(H.At)+Facing*(Swing*28.-Fall*52.);
            const auto LocalPoint=Spot-Vault::Centre(U.Room);
            const double Floor=U.Room==Dais?Vault::DaisZ(LocalPoint):
                (!Court::Active() && LocalPoint.Y>45. && FMath::Abs(LocalPoint.X-Vault::Stair)<97. && S.Data.Open(U.Room+Cols)?14.:0.);
            Pose(M.Model,WorldPos(Spot,Floor+5.+Fall*22.),H.Turn,H.Alive() && !U.Melee,
                 H.Alive()?Rate*(U.Melee?1.f:H.Flee?.79f:.47f):0.f);
            M.Seated.Perform(false,!H.Flee,0.,Swing);
            if(Fall>0 || Swing>0 || H.Hurt>0)
                M.Model.Person->SetActorRotation(FRotator(0,H.Turn-45.,-Fall*86.+Swing*13.-H.Hurt*28.));
        }
    }
