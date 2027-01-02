    // Vesper. One physical set per cell. The detail camera isolates the same
    // hierarchy, so a repair, lamp, creature and trap survive a change of lens.
    struct FVault
    {
        USceneComponent *Node=nullptr,*Bridge=nullptr,*Passage=nullptr,*EastLink=nullptr;
        USceneComponent *Wall[4]{},*Edge[4]{},*Return[4]{};
        UStaticMeshComponent *Header[4]{},*Leaf[4]{},*Surface=nullptr,*BrokenFloor=nullptr;
        USceneComponent *Pen=nullptr,*Winch=nullptr,*Armory=nullptr;
        USceneComponent* Sprays[2]{};
        USceneComponent* Lateral[2]{};
        UStaticMeshComponent* Beam=nullptr;
        enum class ELook : uint8 { Unset, Ruin, Repaired, Armed, Firing };
        ELook Shading=ELook::Unset;
        USceneComponent *Wicket=nullptr,*Bar[2]{};
    };
    FVault Chambers[Count];
    USceneComponent* Crossings=nullptr;
    USceneComponent* FocusBack=nullptr;
    int LensRoom=-1;
    bool Joined=false;
    V2 Plan(V2 P)const{return Joined?Vault::Site(P):P;}
    FVector Placed(V2 P,double Z=0)const{return XYZ(Plan(P),Z);}
    V2 PortalSite()const{return OldGallery?HallSeal:Vault::ReturnSeal();}
    const FTile& Viewed(int I)const{return OldGallery?Detail:Tile[I];}

    #include "SlateCourt/SlateCourtPractice.inl"
    #include "AshWard/AshWard.inl"
    void BuildVault(int I)
    {
        if(Vault::Ash()){BuildAsh(I);return;}
        auto& M=Chambers[I];auto& T=Tile[I];
        auto* G=M.Node=Group(XYZ(Vault::Centre(I)),Keep,FName(*FString::Printf(TEXT("Vesper_%02d"),I+1)));
        auto RoomPart=[&](USceneComponent* Parent,const TCHAR* Suffix)
        {
            return FrostPiece(Parent,*FString::Printf(TEXT("V%02d%s"),I+1,Suffix));
        };
        const bool Slate=SlatePractice();
        auto* Skirt=RoomPart(G,TEXT("Base"));
        if(Slate)SlateFinish(Skirt);
        static const TCHAR* Sides[]={TEXT("N"),TEXT("E"),TEXT("S"),TEXT("W")};
        static const TCHAR* Tops[]={TEXT("NTop"),TEXT("ETop"),TEXT("STop"),TEXT("WTop")};
        for(int D=0;D<4;++D)
        {
            auto* Wall=M.Wall[D]=Group({},G);
            if(Slate)SlateElevation(I,D);
            else RoomPart(Wall,Sides[D]);
            const bool Entrance=I==Gate && D==0;
            if(Vault::Peer(I,D)<0 && !Entrance)continue;
            if(!Slate)M.Header[D]=RoomPart(Wall,Tops[D]);
            const V2 Foot=Vault::Sill(I,D);
            if(Entrance)
            {
                if(Slate)SlateReveal(Wall,XYZ(Foot),D);
                else FrostPiece(Wall,TEXT("VHall"),XYZ(Foot));
                continue;
            }
            // Each cut side retains a threshold. Its door and overdoor are
            // independent so an actor can be seen crossing a shared wall.
            M.Leaf[D]=FrostPiece(Wall,TEXT("VSeal"),XYZ(Foot),90.*D);
            if(Slate)
            {
                SlateFinish(M.Leaf[D]);
                // Inside the throat. Parent visibility removes the back of a
                // closed leaf as soon as this side of the link is opened.
                if(M.Leaf[D])SlatePart(M.Leaf[D],TEXT("GateBack"),{0.,-32.,0.},0.,FVector(1.));
            }
            M.Edge[D]=FrostPiece(G,TEXT("Bolted"),XYZ(Foot),90.*D);
            if(D==0)
            {
                M.Passage=Group(XYZ(Foot),G);
                if(Slate)Lamp(M.Passage,{0,-33,132},{.66f,.72f,.79f},1.2f,154.f);
                else Lamp(M.Passage,{0,-33,132},{.42f,.59f,.87f},3.f,164.f);
                M.Return[D]=Slate ? SlateReveal(G,XYZ(Foot),D) : FrostPiece(G,TEXT("VHall"),XYZ(Foot));
            }
            else
            {
                const V2 Tip=Foot+V2(D==1?37.5:D==3?-37.5:0.,D==2?77.5:0.);
                M.Return[D]=FrostPiece(G,D==2?TEXT("VLinkNS"):TEXT("VLinkEW"),XYZ(Tip),90.*D);
                if(Slate && D%2)M.Lateral[D/2]=SlateReveal(G,XYZ(Foot),D);
            }
        }
        M.Wicket=M.Leaf[0];M.Bar[0]=M.Leaf[1];M.Bar[1]=M.Leaf[3];
        // Exactly one deck for each edge on the board, owned by the upper or
        // left room. The other side supplies the light at the landing.
        M.Bridge=M.Return[2];M.EastLink=M.Return[1];
        // The left-hand service decks keep the campaign's 14 cm timber
        // riser. The north landing and the other three door positions are flat.
        if(M.Bridge && Vault::Sill(I,2).X==Vault::Stair)
        {
            M.Bridge=Group({},G);
            FrostPiece(M.Bridge,TEXT("Bascule"),{Vault::Stair+253.,0.,0.});
        }
        T.Clear=Group({},G);
        const TCHAR* DeckMesh=I==4?TEXT("WellField"):TEXT("Field");
        M.Surface=Slate ? SlatePart(T.Clear,DeckMesh,{},0.,FVector(1.)) : RoomPart(T.Clear,TEXT("Floor"));
        if(Slate)
        {
            SlateLighting(I);
        }
        else
        {
            const bool Moon=I==0 || I==1 || I==2 || I==4 || I==8;
            if(Moon)M.Beam=RoomPart(M.Wall[0],TEXT("Beam"));
            // The Blender light is in the stone. Local lights provide a matching
            // cool rim on moving characters and a small bounce from actual candles.
            constexpr double RimX[Count]={240.,-24.,0.,185.,-264.,62.,4.,87.,-43.,-67.,12.,73.};
            constexpr double FlameX[Count]={-285.,-339.,278.,-330.,207.,-105.,-365.,-100.,-357.,-103.,-365.,-48.};
            Lamp(G,{RimX[I],-83,251},Moon?FLinearColor(.30f,.55f,1.f):FLinearColor(.51f,.61f,.86f),
                Moon?11.f:5.f,387.f);
            Lamp(G,{FlameX[I],-135,122},{1.f,.47f,.16f},4.6f,143.f);
        }
        if(I==Gate || I==Dais)
        {
            // Keep the four walkable risers and the original throne. The open
            // entry needs its full muster area, where the two statues used to stand.
            if(!Slate || I==Dais)
            {
                auto* Relic=RoomPart(T.Clear,TEXT("Relic"));
                if(Slate)
                {
                    if(auto* Coat=SlateCoat(TEXT("Dais")))Relic->SetMaterial(0,Coat);
                    Relic->SetLightingChannels(false,false,true);
                    Relic->SetCastShadow(true);
                }
            }
            if(I==Dais)for(double X:{-30.5,203.5})
            {
                if(Slate)Lamp(T.Clear,{X,8,119},{1.f,.758f,.531f},2.55f,238.f);
                else Lamp(T.Clear,{X,8,119},{1.f,.31f,.083f},5.f,132.f);
            }
            return;
        }
        if(I==4)
        {
            if(Slate)SlatePart(G,TEXT("Grate"),{-309.375,127.5,0.},0.,FVector(1.));
            else RoomPart(T.Clear,TEXT("Relic"));
            M.Winch=RoomPart(T.Clear,TEXT("Winch"));
            if(Slate)SlateFinish(Cast<UStaticMeshComponent>(M.Winch));
            else Lamp(T.Clear,{-306,121,41},{.038f,.52f,.70f},3.f,126.f);
        }
        if(!Slate && I==5)M.Pen=RoomPart(M.Wall[0],TEXT("Pen"));
        if(!Slate && I==9)M.Armory=RoomPart(T.Clear,TEXT("Relic"));
        Sockets(T,I);
        if(Slate)SlateSockets(T);
        // A cut slab and its substructure belong together. The unsupported
        // sections never survive a repair. Solid rooms reuse their own floor.
        T.Debris=Group({},G);
        const bool Breach=I==1 || I==8 || I==10 || I==11;
        M.BrokenFloor=(Slate && !Breach) ? SlatePart(T.Debris,DeckMesh,{},0.,FVector(1.))
                                        : RoomPart(T.Debris,Breach?TEXT("Breach"):TEXT("Floor"));
        if(Slate && Breach)SlateFinish(M.BrokenFloor,true);
        auto* Obstruction=(Breach || I==3) ? RoomPart(T.Debris,TEXT("Relic")) : FrostPiece(T.Debris,TEXT("V04Relic"));
        if(Slate)SlateFinish(Obstruction);
        if(!Slate && I==8)Lamp(T.Debris,{80,-41,52},{.04f,.43f,.94f},4.f,195.f);
    }
    void FrostBoard()
    {
        RavenHall::PrepareVesper();
        if(Vault::Ash())
        {
            const bool Loaded=Ward.Read();
            checkf(Loaded,TEXT("The Ash Ward placement schedule is missing or incomplete"));
        }
        FrostPiece(Keep,TEXT("Abyss"),{0,0,Vault::Ash()?-467.:-367.},0.,Vault::Ash()?3.84:1.98);
        if(SlatePractice())
        {
            SlateReady();
            UE_LOG(LogGuildTrial,Display,TEXT("SlateCourt practice | 12 fitted vaults | entry and throne included"));
        }
        Crossings=Group({},Keep);
        for(int I=0;I<Count;++I)
        {
            BuildVault(I);
            for(int D:{1,2})
            {
                const int J=Vault::Peer(I,D);
                if(J<0)continue;
                auto* Stop=Group(XYZ(Vault::Socket(I,J)),Crossings);
                FrostPiece(Stop,TEXT("Bolted"),{},D==1?90.:0.);
                Doors.Add({I,J,Stop});
            }
        }
        check(Doors.Num()==Rows*(Cols-1)+(Rows-1)*Cols);
        FocusBack=Group({},Keep);
        for(auto& Pool:Contact)Pool=FrostPiece(FocusBack,TEXT("Shade"));
        UE_LOG(LogGuildTrial,Display,TEXT("FrostgateRooms05 | Vesper | %d physical rooms | %d shared edges | %.0f x %.0f"),
            Count,Doors.Num(),Vault::PitchX,Vault::PitchY);
        UE_LOG(LogGuildTrial,Display,TEXT("Frostgate Vesper | 12 shells | 16 receivers | 35 portals | independent fixtures"));
    }
    template<typename Run>
    static bool VesperAudience(const Run& S)
    {
        using Phase=decltype(S.Beat);
        if constexpr(requires { Phase::Audience; })return S.Beat==Phase::Audience;
        else return false;
    }
    // Slots 0..3 are shared with vesper_ue.py. Never change the base
    // material on a neighbouring room that uses the same source mesh.
    static void UpdateFinish(FVault& M,int I,bool Whole,bool Armed,bool Firing)
    {
        using E=FVault::ELook;
        const E Look=!Whole?E::Ruin:!Armed?E::Repaired:Firing?E::Firing:E::Armed;
        if(M.Shading==Look)return;
        if(M.Shading==E::Ruin || Look==E::Ruin)
        {
            TArray<USceneComponent*> Parts;
            M.Node->GetChildrenComponents(true,Parts);
            for(auto* Part:Parts)
            {
                auto* Mesh=Cast<UStaticMeshComponent>(Part);
                if(Mesh && Mesh->GetStaticMesh() && (Mesh==M.BrokenFloor || Mesh->GetStaticMesh()->GetName().StartsWith(TEXT("SM_FG_V"))))
                    Mesh->SetCustomPrimitiveDataFloat(0,Whole?0.f:1.f);
            }
        }
        if(M.Surface)
        {
            M.Surface->SetCustomPrimitiveDataFloat(1,Whole && Armed?1.f:0.f);
            M.Surface->SetCustomPrimitiveDataFloat(2,Vault::MidGate(I)?1.f:0.f);
            M.Surface->SetCustomPrimitiveDataFloat(3,Look==E::Firing?1.f:0.f);
        }
        // Playtest Main checks this contract as well as the engine BuildId.
        // Record structural changes once. A pulse of the jets is not a new placement.
        const auto WasArmed=M.Shading==E::Armed || M.Shading==E::Firing;
        if(M.Shading==E::Unset || (M.Shading==E::Ruin)!=(!Whole) || WasArmed!=(Whole && Armed))
            UE_LOG(LogGuildTrial,Display,TEXT("Vesper finish v1 | room=%02d built=%d trap=%d"),I+1,int(Whole),int(Whole && Armed));
        M.Shading=Look;
    }
    void Sections(const FRun& S,double Yaw)
    {
        const bool Audience=VesperAudience(S);
        const int DetailRoom=Audience?Dais:S.RoomView;
        const bool Focused=DetailRoom>=0;
        const double Turn=FMath::DegreesToRadians(Audience?Yaw+21.:Focused?22.33:Yaw);
        const bool Face=FMath::Cos(Turn)>-.24;
        const bool Right=FMath::Sin(Turn)>=-.07;
        const bool Expose[]={Face,Right,!Face,!Right};
        Show(Crossings,!Focused);Show(FocusBack,Focused);
        LensRoom=DetailRoom;
        for(int I=0;I<Count;++I)
        {
            auto& M=Chambers[I];
            const bool Here=!Focused || DetailRoom==I;
            Show(M.Node,Here);
            if(!Here)continue;
            const bool Whole=S.Data.Open(I);
            const bool NewFrame=M.Lateral[0] || M.Lateral[1];
            auto& T=Tile[I];
            Show(T.Clear,Whole);Show(T.Debris,!Whole);
            if(Vault::Ash())AshSection(I,Focused,Face,Right,S);
            else for(int D=0;D<4;++D)
            {
                const int J=Vault::Peer(I,D);
                const bool Open=Whole && J>=0 && S.Data.Open(J);
                // Hide the side elevations between loaded neighbours in the
                // overview. Their plinths are always part of the room base.
                const bool Visible=Expose[D] && (Focused || !(D%2) || J<0);
                Show(M.Wall[D],Visible);
                if(D==0)Show(M.Beam,Visible && Whole);
                if(Visible)
                {
                    Show(M.Header[D],!Open || (Focused && (NewFrame || !S.Combat())));
                    Show(M.Leaf[D],!Open);
                }
                Show(M.Edge[D],!Visible && !Open && !Focused);
                if(D==0)
                {
                    Show(M.Passage,Open);
                    Show(M.Return[0],Open && Focused && Visible);
                }
                else
                {
                    // In a still cutaway end the paving at the plinth. Keep
                    // exits and approach decks under moving combatants.
                    const bool ShowDeck=Focused?(Visible || S.Combat()):(D==1 || D==2);
                    auto* Lateral=(D%2)?M.Lateral[D/2]:nullptr;
                    const bool Recess=Lateral && Focused && Visible && Open;
                    Show(M.Return[D],Open && ShowDeck && !Recess);
                    if(Lateral)Show(Lateral,Recess);
                }
            }
            if(M.Bridge!=M.Return[2])
                Show(M.Bridge,Whole && S.Data.Open(I+Cols) && (!Focused || S.Combat()));
            const FChamber& R=S.Data.Rooms[I];
            UpdateFinish(M,I,Whole,R.Fire(),S.Jets[I]>0.);
            Show(M.Winch,Whole && !S.Data.Open(I+Cols));
            Show(M.Armory,Whole && R.Empty());
            Show(M.Pen,Whole && Face && R.Slime());
            if(Whole && R.Fire() && S.Jets[I]>0.)
            {
                // Only the wall heads emit fire. The hero positions already
                // follow the offset thresholds in either direction.
                const int Step=S.Road.Find(I);
                V2 Aim=Step>0?Vault::Socket(S.Road[Step-1],I)-Vault::Centre(I):V2::ZeroVector;
                for(const auto& H:S.Heroes)if(H.Forward() && CellAt(H.At)==I)
                {
                    Aim=Plan(H.At-Cell(I));
                    break;
                }
                if(Vault::Ash())
                {
                    // A full-size room must reach the intruder inside the correct
                    // opening. Account for the burner's local frame below.
                    Aim.X=FMath::Clamp(Aim.X,-Vault::West(I)+57.,Vault::EastEdge(I)-57.);
                    Aim.Y=FMath::Clamp(Aim.Y,-506.,506.);
                }
                else
                {
                    Aim.X=FMath::Clamp(Aim.X,-354.,354.);
                    Aim.Y=FMath::Clamp(Aim.Y,SlatePractice() ? -155. : -184.,156.);
                }
                // A quick ignition and a sustained core keep the flame on
                // the threshold while the leading hero crosses it.
                if(Vault::Ash())Aim.Y-=68.;
                const double Burst=FMath::Clamp(FMath::Min((1.05-S.Jets[I])/.13,S.Jets[I]/.36),.0,1.);
                for(int K=0;K<2;++K)
                    RavenHall::AimVesperJet(M.Sprays[K],Vault::Ash()?Ward.Cells[I].Mouth[K]:Vault::MouthX(Vault::MidGate(I),K),
                        XYZ(Aim,67.+6.*FMath::Sin(S.Time*21.+K)),.14+(Vault::Ash()?.889:.96)*Burst,.115+.134*Burst);
            }
        }
        if(Focused)FocusBack->SetRelativeLocation(XYZ(Vault::Centre(DetailRoom)));
    }
