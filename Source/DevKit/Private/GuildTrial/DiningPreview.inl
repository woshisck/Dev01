    // Design-mode extras are transient. No orders, counters or guild events
    // are manufactured, and no extra skeletal actors tick during normal play.
    struct FStandIn
    {
        FModel Model;
        FActing Seated;
        int Frames=0;
    };
    TArray<FStandIn> Crowd;
    void ClearPreview()
    {
        for(auto& Seat:Crowd)if(IsValid(Seat.Model.Person))Seat.Model.Person->Destroy();
        Crowd.Reset();
    }
    int PreviewSize()const
    {
        int N=0;
        for(const auto& Seat:Crowd)if(Seat.Model.Person && !Seat.Model.Person->IsHidden())++N;
        return N;
    }
    void PreviewSeats(const FRun& S)
    {
        if(Crowd.IsEmpty())Crowd.SetNum(Dining::Capacity);
        const EColor Swatches[]={Steel,Violet,Leaf,Leather,Amber,Teal,Wine,Aqua,Rose};
        const int Roles[]={Knight,Mage,Local,Raider,Knight,Local,Raider,Mage,Knight};
        for(int J=0;J<Crowd.Num();++J)
        {
            auto& Extra=Crowd[J];
            const bool Available=J<Dining::BarStart?Dining::Placed(S.Data,J/Dining::Stools):S.Data.Placed[2];
            if(!Available)
            {
                if(Extra.Model.Person)Extra.Model.Person->SetActorHiddenInGame(true);
                continue;
            }
            if(!Extra.Model.Person)
            {
                const int Kind=(J*5+J/Dining::Stools*2)%UE_ARRAY_COUNT(Roles);
                if(StoryCast)
                {
                    const int Outfit=Rek+(J*5)%(Brewer-Rek+1);
                    Extra.Model=NewLook(LoadLook(Outfit)?Outfit:Cadet);
                }
                else Extra.Model=Figure(Player.Person->GetSkeletalMeshComponent()->GetSkeletalMeshAsset(),Swatches[Kind],Roles[Kind]);
                Extra.Seated.Make(Extra.Model);
                Extra.Model.Person->SetActorScale3D(FVector(.94+.03*(J%4)));
            }
            if(Extra.Frames>=3 && !Extra.Model.Person->IsHidden())continue;
            Pose(Extra.Model,WorldPos(Dining::Chair(J),J<Dining::BarStart?-32.:-28.),Dining::Face(J),false,0.f,true);
            Extra.Seated.Perform(true,false,.13+.23*(J%4));
            if(++Extra.Frames==3)Extra.Seated.Base->SetComponentTickEnabled(false);
        }
    }
