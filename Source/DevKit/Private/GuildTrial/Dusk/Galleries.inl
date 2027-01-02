    // Three walkable galleries use individual stones, pillars, archways and
    // practicals already authored in Six. Only rigid motion is permitted.
    void ConnectCourt()
    {
        auto Stone=[&](int Bay,int Index,V2 Drawing,double Z=0.,double Turn=0.)
        {
            auto& Hall=Halls[Bay];
            if(!Hall.Centre)Hall.Centre=Group({},NightSet);
            const auto Form=FTransform(FRotator(0.,Turn,0.),XYZ(Court::Local(Drawing),Z));
            ++NativeAdditions;
            return TakeStone(SixKit.FindRef(Index),Hall.Centre,Form);
        };
        auto Unit=[&](int Bay,V2 Where,bool Half=false,double Yaw=0.)
        {
            Stone(Bay,Half?210:818,Where,0.,Yaw);
            if(Half)Stone(Bay,250,Where,-70.,Yaw);
            else for(int Across:{-100,100})Stone(Bay,250,Where+V2(Across,0.).GetRotated(Yaw),-70.,Yaw);
        };
        auto Span=[&](int Bay,int Index,V2 Original,V2 At,double Yaw=0.)
        {
            auto* Source=SixKit.FindRef(Index);
            if(!Source){++NativeErrors;return;}
            const auto Form=Source->GetRelativeTransform();
            const auto Offset=Court::Drawing(V2(Form.GetLocation()))-Original;
            const V2 XY=At+Offset.GetRotated(Yaw);
            const auto Twist=FRotator(0.,Yaw,0.).Quaternion()*Form.GetRotation();
            auto* Result=TakeStone(Source,Halls[Bay].Centre,FTransform(Twist,XYZ(Court::Local(XY),Form.GetLocation().Z)));
            if(Result && Form.GetLocation().Z>130.)Halls[Bay].Walls.Add(Result);
            ++NativeAdditions;
        };
        auto Pier=[&](int Bay,V2 P,double Yaw=0.)
        {
            for(int Id:{43,56,65,290,310})Span(Bay,Id,{0,-1200},P,Yaw);
        };
        auto BayWall=[&](int Bay,V2 P,double Yaw=0.,bool Cloth=false)
        {
            for(int Id:{2,15,81,101,112,122,334})Span(Bay,Id,{200,-1200},P,Yaw);
            if(Cloth)for(int Id:{134,136})Span(Bay,Id,{200,-1200},P,Yaw);
        };
        auto Archway=[&](int Bay,V2 P,double Yaw=0.)
        {
            for(int Id:{1062,1067,1068,1073,1091,1092,1093,1095,1099,1101})Span(Bay,Id,{200,-3200},P,Yaw);
        };
        auto Low=[&](int Bay,V2 P,double Yaw=0.)
        {
            for(int Id:{25,196})Span(Bay,Id,{200,0},P,Yaw);
        };
        auto Foot=[&](int Bay,V2 P,double Yaw=0.)
        {
            for(int Id:{40,178,185})Span(Bay,Id,{0,0},P,Yaw);
        };
        // Reuse the original photometry, beam shape and linear colour. No
        // outside light source is introduced in these windowless passages.
        auto Practical=[&](int Bay,int Sample,FName Kind,V2 Q,double Z,double Turn=0.,bool Down=false)
        {
            for(const auto& L:NativeLights)if(L.Room==Sample && L.Kind==Kind)
            {
                auto* Field=L.Source;
                auto* Copy=NewObject<ULightComponent>(Actor,Field->GetClass(),NAME_None,RF_Transient,Field);
                Copy->SetupAttachment(Halls[Bay].Centre);Copy->SetMobility(EComponentMobility::Movable);
                const auto Look=Down?FRotator(-64.,Turn,0.).Quaternion():
                    FRotator(0.,Turn,0.).Quaternion()*Field->GetRelativeRotation().Quaternion();
                Copy->SetRelativeTransform(FTransform(Look,XYZ(Court::Local(Q),Z)));
                if(Down)
                {
                    if(auto* Rect=Cast<URectLightComponent>(Copy))
                    {
                        // A corridor needs overlapping footprints, not the
                        // narrow accent slit above the race mechanism.
                        Rect->SetBarnDoorAngle(35.f);
                        Rect->SetBarnDoorLength(38.f);
                        Rect->SetAttenuationRadius(825.f);
                    }
                }
                if(!Down && Kind==TEXT("Service"))
                {
                    if(auto* Rect=Cast<URectLightComponent>(Copy))Rect->SetAttenuationRadius(975.f);
                }
                // The same fixture falls closer to a vertical surface normal
                // than at its original raking angle. Compensate for that
                // shorter throw, preserving the diffuse-lit stone value.
                const float Flux=L.Lumens*(Down?FMath::Clamp(float(.55*Z*Z/(514.*514.)),.28f,.6f):1.f);
                Copy->SetIntensity(Flux);Copy->SetVisibility(true);Copy->RegisterComponent();
                Halls[Bay].Keys.Add(Copy);Halls[Bay].Output.Add(Flux);
                return;
            }
            ++NativeErrors;
            UE_LOG(LogGuildTrial,Warning,TEXT("Night Court | missing %s practical for gallery %d"),*Kind.ToString(),Bay+1);
        };
        auto Lantern=[&](int Bay,V2 Wall,double Turn=0.)
        {
            const auto Normal=V2(0.,1.).GetRotated(Turn);
            Halls[Bay].Sconces.Add(Stone(Bay,1115,Wall+Normal*75.,196.,Turn));
            Practical(Bay,NewTrap,TEXT("Gate"),Wall+Normal*109.,200.,Turn);
        };
        auto Well=[&](int Bay,V2 At,double Turn=0.,double Height=475.)
        {
            Practical(Bay,10,TEXT("Key"),At,Height,Turn,true);
        };
        for(int Bay:{3,11,9})
        {
            const auto& Plot=Court::Site(Bay);
            const V2 Top=Plot.Mid-V2(0.,Plot.Half.Y);
            const V2 Bottom=Plot.Mid+V2(0.,Plot.Half.Y);
            for(int X:{-400,0,400})for(double Y=Top.Y+200.;Y<Bottom.Y;Y+=400.)Unit(Bay,{Top.X+X,Y});
            BayWall(Bay,Top+V2(-400,0),0.,Bay!=11);
            BayWall(Bay,Top+V2(400,0),0.,Bay==11);
            Archway(Bay,Top);
            for(int X:{-600,-200,200,600})
            {
                Pier(Bay,Top+V2(X,0));
                Foot(Bay,Bottom+V2(X,0));
            }
            for(int X:{-400,0,400})if(X!=0 || Bay!=9)Low(Bay,Bottom+V2(X,0));
            for(double Y=Top.Y+200.;Y<Bottom.Y;Y+=400.)
            {
                // West bend opens on the east, Beast door on the west,
                // the hub opens to the north, south and east.
                if((Bay!=3 || Y!=-600.) && (Bay!=9 || Y!=-3800.))Low(Bay,{Top.X+600.,Y},-90.);
                if(Bay!=11 || Y!=-2200.)BayWall(Bay,{Top.X-600.,Y},-90.);
                if(Y+200.<Bottom.Y)
                {
                    Pier(Bay,{Top.X-600.,Y+200.},-90.);
                    Foot(Bay,{Top.X+600.,Y+200.},-90.);
                }
            }
            Lantern(Bay,Top+V2(Bay==11?200:-200,0));
            Well(Bay,Plot.Mid+V2(Bay==3?140:-184,0),Bay==3?180.:0.);
            Practical(Bay,10,TEXT("Service"),Plot.Mid+V2(290,90),530.);
            if(Bay==9)
            {
                Lantern(Bay,Top+V2(200,0));
                Well(Bay,Plot.Mid+V2(147.,325.),-70.,516.);
            }
            if(Bay==11)
            {
                // Reuse the two hanging iron leaves, racked against the east
                // edge of the beast passage, clear of the west and north doors.
                for(int Y:{-2550,-2280})
                    TakeStone(Ironwork,Halls[Bay].Centre,FTransform(FRotator(0.,90.,0.),
                        XYZ(Court::Local({-921.,double(Y)}),164.)));
            }
            Halls[Bay].Interiors=Halls[Bay].Keys.Num();
            Halls[Bay].Inside=Halls[Bay].Centre;
            Halls[Bay].Centre=Group({},Halls[Bay].Inside);
        }
        // A full 4 m flag at the Race sill with two edge stones. The two
        // 53 cm sill plates lap the sunken support, never the walking face.
        Unit(3,{-1800,-600});
        for(double X:{-1575.,-1525.})Stone(3,1073,{X,-600},-2.,90.);
        // In is the actual 15 x 3.4 m paved strip in Six. Continue the
        // west wing masonry along its blank flank and keep the front cut.
        for(int X:{-1800,-1400,-1000,-600,-200})
        {
            BayWall(3,{double(X),-848.},0.,X==-1400 || X==-200);
            Low(3,{double(X),-397.});
            Pier(3,{double(X-200),-848.});
            Foot(3,{double(X-200),-397.});
        }
        Lantern(3,{-1200,-848});Lantern(3,{-400,-848});
        Well(3,{-1870,-602},0.,406.);Well(3,{-953,-602},0.,407.);Well(3,{-270,-597},180.,413.);
        for(double Y:{-1400.,-1800.})Unit(3,{-2600,Y});
        for(double X:{-2783.,-2417.})Stone(3,348,{X,-1600},28.);
        Well(3,{-2600,-1680},90.,404.);
        Unit(11,{-1400,-3000});
        Low(11,{-1600,-3000},90.);Low(11,{-1200,-3000},-90.);
        Well(11,{-1400,-3060},90.,423.);
        Unit(9,{-1400,-4600});Unit(9,{-1400,-4900},true,90.);
        for(double X:{-1600.,-1200.})Low(9,{X,-4600},X<-1400.?90.:-90.);
        Well(9,{-1400,-4780},90.,412.);
        // Library east door meets the throne's west threshold directly.
        for(double X:{-600.,-200.})
        {
            Unit(9,{X,-5200});Low(9,{X,-5000});
            BayWall(9,{X,-5448});
        }
        Pier(9,{-400,-5448});
        Lantern(9,{-400,-5448});Well(9,{-515,-5150},0.,405.);
        // Replace the blind western side of the original Out tunnel with
        // an 8 m cross passage and a proper 4 m arched portal.
        for(double X:{-600.,-200.})
        {
            Unit(9,{X,-3800});Low(9,{X,-3600});Low(9,{X,-4000},180.);
        }
        // Seat the original sill 16 cm into the tunnel so it laps both flags.
        Archway(9,{16,-3800},90.);
        Pier(9,{0,-4000},90.);Pier(9,{0,-3600},90.);
        BayWall(9,{0,-4200},-90.);BayWall(9,{0,-3400},-90.);
        // Use a short stone at the end, then the two original lengths
        // of bridge parapet on the open east edge of the Out tunnel.
        Foot(9,{-3,-4515},90.);
        Stone(9,348,{408,-4200},28.);Low(9,{410,-3600},-90.);
        Foot(9,{410,-3302},-90.);
        Well(9,{-554,-3800},0.,401.);
        Well(9,{223,-4290},90.,412.);Well(9,{213,-3460},-90.,390.);
        Unit(Gate,{3400,200});
        for(int X:{3200,3600})
        {
            Low(Gate,{double(X),200},X<3400?90.:-90.);
            Foot(Gate,{double(X),400});
        }
        Well(Gate,{3400,116},-90.,412.);
        Well(Gate,{3400,-1660},90.,434.);
        for(const auto& Street:Court::Links())
        {
            const auto Sill=Street.Exit(Street.A);
            const V2 D=Sill-Court::Core(Street.A);
            const auto Half=Court::Site(Street.A).Half;
            const double Turn=FMath::Abs(D.X/Half.X)>FMath::Abs(D.Y/Half.Y)?90.:0.;
            auto* Mesh=TakeStone(Portcullis,NightSet,FTransform(FRotator(0.,Turn,0.),XYZ(Sill,241.)));
            Openings.Add({Mesh,Street.A,Street.B});
        }
    }
