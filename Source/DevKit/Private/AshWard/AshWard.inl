    // Geometry shared with the art study. The ward changes presentation and the
    // projected distance of an edge, never a saved cell, price, turn or hit time.
    AshWard::FSchedule Ward;
    struct FJointView
    {
        USceneComponent* Node;
        int Side,Second;
        bool Cap;
    };
    struct FChamberView
    {
        TArray<FJointView> Joints;
        USceneComponent* Cap[4]{};
        USceneComponent* Trim[4]{};
        USceneComponent* Port[4]{};
        USceneComponent* Illumination=nullptr;
        UStaticMeshComponent* Ceiling=nullptr;
        UStaticMeshComponent* Vents[2]{};
        TArray<UStaticMeshComponent*> Paving;
        UMaterialInterface* Grade=nullptr;
        V2 Bearing=V2::ZeroVector;
        bool Lit=false,Armed=false;
    };
    FChamberView Wings[Count];
    void BuildAsh(int I)
    {
        auto& M=Chambers[I];auto& T=Tile[I];auto& W=Wings[I];
        auto* G=M.Node=Group(XYZ(Vault::Centre(I)),Keep,FName(*FString::Printf(TEXT("AshWard_%02d"),I+1)));
        T.Clear=Group({},G);
        T.Debris=Group({},G);
        W.Illumination=Group({},G);
        for(int D=0;D<4;++D)
        {
            M.Wall[D]=Group({},G);
            W.Cap[D]=Group({},G);
            W.Trim[D]=Group({},G);
        }
        auto Place=[&](USceneComponent* Parent,const AshWard::FMember& P)
        {
            return Ward.Place(Parent,P,Props);
        };
        auto Extra=[&](USceneComponent* Parent,const TCHAR* Name,FVector At,double Angle,const TCHAR* Coat)
        {
            AshWard::FMember P;
            P.Library=TEXT("AW");P.Mesh=Name;P.Local=At;P.Yaw=Angle;
            if(Coat)P.Materials.Add(Coat);
            return Place(Parent,P);
        };
        const bool BrokenHole=I==1 || I==8 || I==10 || I==11;
        auto MatchPaving=[&](UStaticMeshComponent* Piece,bool Ruin,bool Patch)
        {
            check(Piece);
            for(int32 J=0;J<Piece->GetNumMaterials();++J)
            {
                const FString Slot=Piece->GetMaterial(J)->GetName();
                if(!Patch && !Slot.EndsWith(TEXT("Flags")))continue;
                if(!W.Grade)
                {
                    const auto Path=Slot.LeftChop(5)+TEXT("Course");
                    W.Grade=LoadObject<UMaterialInterface>(nullptr,
                        *FString::Printf(TEXT("/Game/Building/HarborKit/AshWard/Palette/%s.%s"),*Path,*Path));
                    checkf(W.Grade,TEXT("AshWard missing %s"),*Path);
#if WITH_EDITOR
                    W.Grade->EnsureIsComplete();
#endif
                }
                Piece->SetMaterial(J,W.Grade);
                Piece->SetCustomPrimitiveDataFloat(0,Ruin?1.f:0.f);
                Piece->SetCustomPrimitiveDataFloat(2,Vault::MidGate(I)?1.f:0.f);
                Piece->SetCustomPrimitiveDataFloat(4,Piece->GetRelativeLocation().X);
                Piece->SetCustomPrimitiveDataFloat(5,Piece->GetRelativeLocation().Y);
                Piece->SetCustomPrimitiveDataFloat(6,Patch?1.f:0.f);
                Piece->SetCustomPrimitiveDataFloat(9,Ward.Cells[I].Mouth[0]);
                Piece->SetCustomPrimitiveDataFloat(10,Ward.Cells[I].Mouth[1]);
                if(!Ruin)W.Paving.AddUnique(Piece);
            }
        };
        for(const auto& P:Ward.Cells[I].Members)
        {
            const FString& R=P.Role;
            const int D=P.Inside;
            if(R==TEXT("Floor") || R==TEXT("Socket") || R==TEXT("Feature"))
            {
                auto* Mesh=Place(T.Clear,P);
                if(R==TEXT("Floor"))M.Surface=Mesh;
                if(R!=TEXT("Feature"))MatchPaving(Mesh,false,false);
                if(!BrokenHole && R!=TEXT("Feature"))
                {
                    auto* Before=Place(T.Debris,P);
                    MatchPaving(Before,true,false);
                    if(R==TEXT("Floor"))M.BrokenFloor=Before;
                }
            }
            else if(R==TEXT("Pier") || R==TEXT("KCut"))
            {
                W.Joints.Add({Place(G,P),D,P.Second,R==TEXT("KCut")});
            }
            else if(R==TEXT("Top"))
            {
                W.Ceiling=Place(G,P);
                W.Ceiling->SetCastHiddenShadow(true);
                W.Ceiling->SetHiddenInGame(true);
            }
            else if(R==TEXT("Cut"))
            {
                Place(P.Mesh==TEXT("LintelCapCap")?W.Trim[D]:W.Cap[D],P);
            }
            else if(R==TEXT("Header")) M.Header[D]=Place(M.Wall[D],P);
            else if(R==TEXT("Wall") || R==TEXT("Lamp"))Place(M.Wall[D],P);
            else if(R==TEXT("Reveal"))
            {
                W.Port[D]=Place(G,P);
                if(Vault::Peer(I,D)<0)continue;
                M.Leaf[D]=Extra(M.Wall[D],TEXT("Seal"),P.Local,P.Yaw,P.Materials.Num()?*P.Materials[0]:TEXT("MI_AW_Fitting"));
                SlatePart(M.Leaf[D],TEXT("GateBack"),{0.,-25.,0.},0.,FVector(1.));
                M.Return[D]=Group(P.Local,G);
                const int J=Vault::Peer(I,D);
                const double Distance=(Vault::Centre(J)+Vault::Sill(J,(D+2)%4)-Vault::Centre(I)-V2(P.Local)).Size();
                auto* Gang=Extra(M.Return[D],TEXT("Crossing"),{},P.Yaw,P.Materials.Num()?*P.Materials[0]:TEXT("MI_AW_Fitting"));
                Gang->SetRelativeScale3D({1.,Distance*.01,1.});
                if(D==0)M.Passage=Group(P.Local,G);
            }
            else Place(G,P);
        }
        M.Wicket=M.Leaf[0];M.Bar[0]=M.Leaf[1];M.Bar[1]=M.Leaf[3];
        M.Bridge=M.Return[2];M.EastLink=M.Return[1];
        for(const auto& S:Ward.Cells[I].Lights)
        {
            AshWard::Illuminate(W.Illumination,S,false);
            AshWard::Illuminate(W.Illumination,S,true);
        }
        if(I==Gate || I==Dais)return;
        if(BrokenHole)
        {
            // One closed floor mesh per original break contour. Only the rim has geometry.
            const TCHAR* Deck=I==1?TEXT("BreachWide"):I==8?TEXT("Breach"):I==10?TEXT("BreachLift"):TEXT("BreachGrave");
            M.BrokenFloor=Extra(T.Debris,Deck,{},0.,nullptr);
            MatchPaving(M.BrokenFloor,true,true);
        }
        const auto Afterfall=FString::Printf(TEXT("V%02dRelic"),BrokenHole?I+1:4);
        SlateFinish(FrostPiece(T.Debris,*Afterfall));
        if(I==4)
        {
            M.Winch=FrostPiece(T.Clear,TEXT("V05Winch"),{31.,212.,0.});
            SlateFinish(Cast<UStaticMeshComponent>(M.Winch));
        }
        Sockets(T,I);SlateSockets(T);
        if(T.Guard && T.Gel.Paint[0])
        {
            T.Gel.Paint[0]->SetVectorParameterValue(TEXT("Jade"),Ward.Guardian);
        }
        T.Embers->SetRelativeLocation({0.,68.,0.});
        // The old fire heads belonged to a shallow wall. Keep the live event,
        // plume transforms and heights, and use low circular burners on the floor.
        for(USceneComponent* N:T.Embers->GetAttachChildren())
        {
            if(auto* Candle=Cast<UPointLightComponent>(N))
            {
                auto At=Candle->GetRelativeLocation();
                At.X=Ward.Cells[I].Mouth[At.X<0.?0:1];
                Candle->SetRelativeLocation(At);
            }
            if(auto* Head=Cast<UStaticMeshComponent>(N))
            {
                Head->SetHiddenInGame(true);
                Head->SetCastShadow(false);
            }
        }
        TArray<USceneComponent*> Flares;
        T.Plumes->GetChildrenComponents(true,Flares);
        for(auto* N:Flares)if(auto* FlameLight=Cast<UPointLightComponent>(N))
        {
            // Follow the emissive part of each existing jet. AimVesperJet scales the
            // 137 cm plume about its 17.8 cm root, including the short ignition frames.
            const int K=FlameLight->GetRelativeLocation().X<0.?0:1;
            if(USceneComponent* Spray=M.Sprays[K])
            {
                FlameLight->AttachToComponent(Spray,FAttachmentTransformRules::SnapToTargetIncludingScale);
                FlameLight->SetAbsolute(false,false,true);
                FlameLight->SetRelativeLocation(FVector(0.,0.,17.8+137.*.909));
                FlameLight->SetIntensityUnits(ELightUnits::Candelas);
                FlameLight->SetLightColor(FLinearColor(1.f,.395f,.118f));
                FlameLight->SetIntensity(Ward.BurstCandelas);
                FlameLight->SetAttenuationRadius(244.f);
                FlameLight->SetSourceRadius(19.f);
                FlameLight->SetCastShadows(true);
            }
        }
        for(int K=0;K<2;++K)
        {
            W.Vents[K]=Extra(T.Embers,TEXT("Vent"),{Ward.Cells[I].Mouth[K],-109.,0.},0.,TEXT("M_AW_Hearth"));
        }
    }
    void AshSection(int I,bool Focused,bool Face,bool Right,const FRun& S)
    {
        auto& M=Chambers[I];auto& W=Wings[I];
        const bool Whole=S.Data.Open(I);
        if(W.Vents[0])
        {
            const bool Fitted=Whole && S.Data.Rooms[I].Fire();
            const bool Burning=Fitted && S.Jets[I]>0.;
            const int Step=S.Road.Find(I);
            int Dir=I>=Cols ? 0 : 3;
            if(Step>0)
            {
                const int Prev=S.Road[Step-1];
                Dir=Prev==I-Cols?0:Prev==I+1?1:Prev==I+Cols?2:3;
            }
            const V2 GateXY=Vault::Sill(I,Dir);
            if(Fitted!=W.Armed || W.Lit!=Burning || GateXY!=W.Bearing)
            {
                W.Armed=Fitted;W.Lit=Burning;W.Bearing=GateXY;
                for(auto* P:W.Paving)
                {
                    P->SetCustomPrimitiveDataFloat(1,Fitted?1.f:0.f);
                    P->SetCustomPrimitiveDataFloat(3,Burning?1.f:0.f);
                    P->SetCustomPrimitiveDataFloat(7,GateXY.X);
                    P->SetCustomPrimitiveDataFloat(8,GateXY.Y);
                }
                for(auto* P:W.Vents)P->SetCustomPrimitiveDataFloat(3,Burning?1.f:0.f);
            }
        }
        const bool ShowEast=Focused?Ward.Cells[I].Yaw>-90.:Right;
        const bool Expose[]={Focused || Face,ShowEast,!Focused && !Face,!ShowEast};
        bool ShowHeight[4]{};
        for(int D=0;D<4;++D)
        {
            const int J=Vault::Peer(I,D);
            const bool Link=J>=0 && Whole && S.Data.Open(J);
            const bool GateIn=I==Gate && D==0;
            const bool High=Expose[D] && (Focused || J<0 || D%2==0);
            ShowHeight[D]=High;
            Show(M.Wall[D],High);
            Show(M.Header[D],High && (!Link || Focused));
            Show(M.Leaf[D],High && !Link);
            Show(W.Cap[D],!High);
            Show(W.Trim[D],!High && !Link && !GateIn);
            Show(W.Port[D],High && (GateIn || (Focused && Link)));
            if(D==0)Show(M.Passage,Link);
            Show(M.Return[D],Link && (Focused?(S.Combat() && !High):(D==1 || D==2)));
        }
        for(auto& P:W.Joints)
        {
            const bool Raised=ShowHeight[P.Side] || ShowHeight[P.Second];
            Show(P.Node,P.Cap!=Raised);
        }
    }
