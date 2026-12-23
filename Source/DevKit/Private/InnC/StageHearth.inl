    // The same emitter is physically moved between the two branch landings
    // and the shared antechamber. The old location is only shown on the map.
    USceneComponent *Kiln=nullptr,*Debris=nullptr,*Jets[8]{};
    UPointLightComponent* FurnaceLight=nullptr;
    void BuildKiln()
    {
        Debris=Group({0,-222,15},Keep);
        for(int i=0;i<12;++i)
            Part(Debris,i%3?Granite:Rock,{(i%4-1.5)*48,(i/4-1.)*41.,19.+(i*5)%19},
                {56,53,38},nullptr,FRotator(i*14.,i*22.,i*7.));
        Kiln=Group({0,0,10},Keep);
        Part(Kiln,Stamped,{0,0,3},{168,168,10},Drum);
        Part(Kiln,Gold,{0,0,9},{148,148,6},Drum);
        Part(Kiln,Wine,{0,0,12},{138,138,5},Drum);
        for(int i=0;i<8;++i)
        {
            double A=PI*.25*i;
            FVector At(55*FMath::Cos(A),55*FMath::Sin(A),14);
            Part(Kiln,Black,At,{35,35,14},Drum);
            Part(Kiln,Amber,At+FVector(0,0,8),{31,31,5},Drum);
            Part(Kiln,Fire,At+FVector(0,0,12),{25,25,4},Drum);
            auto* Jet=Jets[i]=Group(At+FVector(0,0,12),Kiln);
            Part(Jet,Fire,{0,0,30},{34,34,62},Cone);
            Part(Jet,Guide,{0,0,16},{24,24,38},Cone);
            Part(Jet,Guide,{1,3,72},{5,5,15},Ball);
        }
        FurnaceLight=NewObject<UPointLightComponent>(Actor);
        FurnaceLight->SetupAttachment(Kiln);FurnaceLight->SetMobility(EComponentMobility::Movable);
        FurnaceLight->SetRelativeLocation({0,0,124});FurnaceLight->SetCastShadows(false);
        FurnaceLight->SetAttenuationRadius(321);FurnaceLight->SetLightColor(FLinearColor(1.f,.18f,.025f));
        FurnaceLight->SetIntensityUnits(ELightUnits::Candelas);FurnaceLight->RegisterComponent();
    }
    void TendKiln(const FStageFrame& S)
    {
        Show(Spikes,false);Show(Debris,!S.Rebuilt);Show(Kiln,S.Burner>=0);
        if(S.Burner<0)return;
        Kiln->SetRelativeLocation(S.Burner==2?FVector(293,0,10):FVector(0,S.Burner?222.:-222.,10));
        const double Burst=Pulse(S.FireAge,1.5);
        FurnaceLight->SetIntensity(10.f+float(Burst*86));
        for(int i=0;i<8;++i)
        {
            const double Flicker=FMath::Sin(S.Time*6+i*1.77);
            Jets[i]->SetRelativeScale3D({.72+.55*Burst,.72+.55*Burst,.50+.15*Flicker+Burst*2.45});
            Jets[i]->SetRelativeRotation(FRotator(8.*Flicker,i*45.,0));
        }
    }
