    // The same emitter is physically moved between the two branch landings
    // and the shared antechamber. The old location is only shown on the map.
    USceneComponent *Kiln=nullptr,*Jets[2]{};
    USceneComponent *Jaws[2]{};
    UPointLightComponent* FurnaceLight=nullptr;
    void BuildKiln()
    {
        // The same gargoyles as the Frostgate room, in the north wall's
        // coordinate frame. Keep both nozzles fixed while the jets lengthen.
        Kiln=Group({},Keep);
        for(auto& Pair:Jaws)Pair=Group({},Kiln);
        Fit(Jaws[0],TEXT("SM_FG_VFang"),{},FVector::OneVector,false);
        Fit(Jaws[1],TEXT("SM_FG_VJaw"),{},FVector::OneVector,false);
        for(int I=0;I<2;++I)
        {
            Jets[I]=Group({},Kiln);
            Fit(Jets[I],TEXT("SM_FG_Flame"),{},FVector::OneVector,false);
            Lamp(Jets[I],{0.,0.,26.},{1.f,.19f,.032f},1.5f,85.f);
        }
        FurnaceLight=NewObject<UPointLightComponent>(Actor);
        FurnaceLight->SetupAttachment(Kiln);FurnaceLight->SetMobility(EComponentMobility::Movable);
        FurnaceLight->SetRelativeLocation({0,0,135});FurnaceLight->SetCastShadows(false);
        FurnaceLight->SetAttenuationRadius(228);FurnaceLight->SetLightColor(FLinearColor(1.f,.18f,.025f));
        FurnaceLight->SetIntensityUnits(ELightUnits::Candelas);FurnaceLight->RegisterComponent();
    }
    void TendKiln(const FStageFrame& S)
    {
        Show(Kiln,S.Burner>=0);
        if(S.Burner<0)return;
        Kiln->SetRelativeLocation(S.Burner==2?FVector(293,0,0):FVector(0,S.Burner?222.:-222.,0));
        Kiln->SetRelativeScale3D(S.Burner==2?FVector(.287,.41,.34):FVector(.36,.43,.34));
        // The upper branch has a centered portal, the other two a left one.
        const bool Centre=S.Burner==0;
        Show(Jaws[0],Centre);Show(Jaws[1],!Centre);
        const double Burst=Pulse(S.FireAge,1.5);
        FurnaceLight->SetIntensity(4.f+float(Burst*19));
        for(int I=0;I<2;++I)
        {
            const double X=Centre?(I?281.25:-281.25):(I?279.8:-106.8);
            RavenHall::AimVesperJet(Jets[I],X,{0,26,48},.21+.048*FMath::Sin(S.Time*6.+I)+.87*Burst,.15+.17*Burst);
        }
    }
