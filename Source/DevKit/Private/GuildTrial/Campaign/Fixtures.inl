    // Attach to the same floor node as the original nozzles and guardian.
    // A room keeps only the current base and upgrade, even after many swaps.
    struct FSocketProp
    {
        EItem Kind=EItem::None;
        USceneComponent *Handle=nullptr,*Moving=nullptr;
        void Clear()
        {
            if(Handle)
            {
                TArray<USceneComponent*> Children;
                Handle->GetChildrenComponents(true,Children);
                for(int K=Children.Num()-1;K>=0;--K)Children[K]->DestroyComponent();
                Handle->DestroyComponent();
            }
            Handle=Moving=nullptr;Kind=EItem::None;
        }
    };
    FSocketProp Posts[Count],Mechanisms[Count];
    void FitPost(FSocketProp& Socket,USceneComponent* FloorNode,EItem Placement)
    {
        if(Socket.Kind==Placement)return;
        Socket.Clear();
        if(Placement==EItem::None || Placement==EItem::Fire || Placement==EItem::Slime)return;
        Socket.Kind=Placement;
        auto* Pivot=Socket.Handle=Group({},FloorNode);
        if(Court::Active() && Dusk && Placement==EItem::Axe)
        {
            // Reap's ceiling anchor, bracket and blade share the original pivot.
            for(int Index:{1013,1015})
            {
                auto* PieceModel=SixKit.FindRef(Index);
                if(!PieceModel)continue;
                auto Form=PieceModel->GetRelativeTransform();
                Form.AddToTranslation(-XYZ(Court::Local({2255,-2600})));
                TakeStone(PieceModel,Pivot,Form);
            }
            Socket.Moving=Group({0.,0.,460.},Pivot);
            TakeStone(SixKit.FindRef(1017),Socket.Moving,
                FTransform(FRotator(0.,-67.,0.),{0.,0.,-208.}));
        }
        else if(Court::Active() && Dusk && Placement==EItem::Cage)
        {
            for(int Sign:{-1,1})
                TakeStone(Ironwork,Pivot,FTransform(FRotator(0.,Sign*72.,0.),{Sign*139.,-42.,166.}));
        }
        else if(Dusk && Placement==EItem::Axe)
        {
            // The ceiling clevis stays fixed while the steel blade pivots at
            // its own spindle. Both belong to this one removable socket.
            DuskPart(Pivot,TEXT("Pivot"),{8.,-47.,247.},8.);
            Socket.Moving=Group({8.,-47.,247.},Pivot);
            DuskPart(Socket.Moving,TEXT("Axe"));
        }
        else if(Dusk && Placement==EItem::Cage)
        {
            DuskPart(Pivot,TEXT("Bars"),{0.,-123.,3.},0.,FVector(1.),2);
            DuskPart(Pivot,TEXT("Anchors"),{0.,0.,3.},0.,FVector(1.),2);
        }
        else if(Placement==EItem::Gargoyle)
        {
            if(auto* M=FrostPiece(Pivot,TEXT("VWing")))M->SetCastShadow(true);
        }
        else if(Placement==EItem::Nest || Placement==EItem::Cage)
        {
            if(auto* M=FrostPiece(Pivot,Placement==EItem::Nest?TEXT("Nest"):TEXT("Cage")))
            {
                const FBox Bounds=M->GetStaticMesh()->GetBoundingBox();
                const double Scale=241./FMath::Max(1.,Bounds.GetSize().GetMax());
                M->SetRelativeScale3D(FVector(Scale));
                M->SetRelativeLocation(FVector(-Bounds.GetCenter().X*Scale+73.,-Bounds.GetCenter().Y*Scale,
                                                -Bounds.Min.Z*Scale+4.));
                M->SetCastShadow(true);
            }
        }
        else if(Placement==EItem::Axe)
        {
            Part(Pivot,Steel,{0,0,-105},{14,14,204},Drum);
            for(double Sign:{-1.,1.})
            {
                Part(Pivot,Patina,{Sign*37.,0,-174.},{84,15,52},Cube,FRotator(12.*Sign,0,0));
                Part(Pivot,Steel,{Sign*72.,0,-178.},{21,20,78},Cube,FRotator(14.*Sign,0,0));
                Part(Pivot,Gold,{Sign*25.,-9,-179.},{13,9,13},Ball);
            }
            for(double Z:{-25.,-114.,-154.,-209.})Part(Pivot,Gold,{0,0,Z},{23,23,12},Drum);
            Part(Pivot,Ink,{0,0,-181},{36,25,66},Drum);
        }
        else if(Placement==EItem::Log)
        {
            Part(Pivot,Oak,{0,0,-166},{53,53,252},Drum,FRotator(0,0,90));
            for(double Sign:{-1.,1.})
            {
                Part(Pivot,Steel,{0,Sign*92.,-166},{62,62,26},Drum,FRotator(0,0,90));
                Part(Pivot,Gold,{0,Sign*92.,-76},{7,7,154},Drum);
                Part(Pivot,Grain,{0,Sign*126.,-166},{47,47,3},Drum,FRotator(0,0,90));
            }
        }
        else if(Placement==EItem::Rocks)
        {
            for(int N=0;N<7;++N)
                Part(Pivot,N%2?Rock:Rock2,{(N%3-1)*65.,(N/3-1)*58.,18.+10.*(N%2)},
                     {47.,47.,49.},Cube,FRotator(14.*N,32.*N,-19.*N));
        }
    }
    void UpdateFixtures(const FRun& S)
    {
        const auto& Y=S.Year;
        for(int J=0;J<Count;++J)
        {
            auto& Post=Posts[J];
            auto& Lever=Mechanisms[J];
            if(!Y.Active)
            {
                if(Post.Handle)Post.Clear();
                if(Lever.Handle)Lever.Clear();
                continue;
            }
            const bool Visible=!S.Inn() && S.Data.Open(J) && (S.RoomView<0 || S.RoomView==J) && Tile[J].Clear;
            const auto& Site=Y.Rooms[J];
            const auto& Zone=Y.War.Zones[J];
            if(Visible)
            {
                FitPost(Post,Tile[J].Clear,Site.Base);
                FitPost(Lever,Tile[J].Clear,Site.Extra);
            }
            Show(Post.Handle,Visible);Show(Lever.Handle,Visible && (!Site.Used || Zone.Spring>0.));
            if(!Visible)continue;
            const auto Offset=Court::Active()?XYZ(Court::Nest(J)-Court::Point(J)):FVector::ZeroVector;
            if(Court::Active() && Post.Handle)
            {
                // The ceiling blade hangs over the pressure-plate lane;
                // living sentries and cages use the clear defender strip.
                if(Post.Kind==EItem::Axe)Post.Handle->SetRelativeLocation(XYZ(Court::Torch(J)-Court::Point(J)));
                else if(Post.Kind!=EItem::Gargoyle)Post.Handle->SetRelativeLocation(Offset);
            }
            if(Post.Handle && Post.Kind==EItem::Gargoyle)
            {
                double Attack=0.;
                if(Y.InBattle())for(const auto& U:Y.War.Units)
                    if(U.Type==Charter::EType::Gargoyle && U.CellId==J)
                    {
                        Show(Post.Handle,U.Alive());
                        Attack=FMath::Sin(PI*U.Slash/.42);
                    }
                Post.Handle->SetRelativeLocation(Offset+FVector(-87.*Attack,0.,63.*Attack));
                Post.Handle->SetRelativeRotation(FRotator(15.*Attack,0.,0.));
            }
            if(Post.Handle && Post.Kind==EItem::Axe)
            {
                const double Angle=Zone.Flash>0.?71.*FMath::Cos(PI*Zone.Flash/.53):63.;
                if(Post.Moving && Court::Active())Post.Moving->SetRelativeRotation(FRotator(
                    Zone.Flash>0.?61.*FMath::Cos(PI*Zone.Flash/.53):7.,0.,0.));
                else if(Post.Moving)Post.Moving->SetRelativeRotation(FRotator(Angle,8.,0.));
                else
                {
                    Post.Handle->SetRelativeLocation({8.,-47.,247.});
                    Post.Handle->SetRelativeRotation(FRotator(Angle,8.,0.));
                }
            }
            if(!Lever.Handle)continue;
            const double T=FMath::Clamp(1.-Zone.Spring/.74,0.,1.);
            if(Lever.Kind==EItem::Log)
            {
                Lever.Handle->SetRelativeLocation({0.,0.,219.});
                Lever.Handle->SetRelativeRotation(FRotator(Site.Used?73.-146.*T:73.,90.*Site.Direction,0.));
            }
            if(Lever.Kind==EItem::Rocks)
                Lever.Handle->SetRelativeLocation({-68.,Court::Active()?0.:-74.,Site.Used?204.*(1.-T*T):204.});
        }
    }
