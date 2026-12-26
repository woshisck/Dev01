    // The same emitter is physically moved between the two branch landings
    // and the shared antechamber. The old location is only shown on the map.
    USceneComponent *Kiln=nullptr,*Jets[2]{},*Scorch=nullptr;
    UPointLightComponent* FurnaceLight=nullptr;
    void BuildKiln()
    {
        // The same gargoyles as the Frostgate room, in the north wall's
        // coordinate frame. Keep both nozzles fixed while the jets lengthen.
        Kiln=Group({},Keep);
        Fit(Kiln,TEXT("SM_FG_Fang"),{},FVector::OneVector,false);
        for(int I=0;I<2;++I)
        {
            const double X=I?280.:-107.;
            Jets[I]=Group({X,-92.,25.},Kiln);
            Jets[I]->SetRelativeRotation(FRotator(0,I?42.:-27.,77.));
            Fit(Jets[I],TEXT("SM_FG_Flame"),{},FVector::OneVector,false);
            Lamp(Kiln,{X,-72.,55},{1.f,.19f,.032f},1.5f,85.f);
        }
        Scorch=Group({},Kiln);
        Fit(Scorch,TEXT("SM_FG_Flame"),{},FVector::OneVector,false);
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
        const double Burst=Pulse(S.FireAge,1.5);
        FurnaceLight->SetIntensity(4.f+float(Burst*19));
        for(int I=0;I<2;++I)
            Jets[I]->SetRelativeScale3D({.48,.48,.41+.08*FMath::Sin(S.Time*6.+I)+1.1*Burst});
        Show(Scorch,Burst>.01);
        if(Scorch->IsVisible())Scorch->SetRelativeScale3D({.92,.92,2.13*Burst});
    }
