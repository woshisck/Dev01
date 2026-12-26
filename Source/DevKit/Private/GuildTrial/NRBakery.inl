    // Baked at authoring time from Bakery.blend. All static details ride the same bay
    // transform as R01. The mill has a separate build animation; baked goods share
    // a prototype across the always-visible baskets and the removable order tray.
    USceneComponent* BakerIdle=nullptr;

    static bool IsR01BakingPart(const TCHAR* Id)
    {
        static const TCHAR* const OldKit[]={TEXT("WingRug"),TEXT("WingTile"),TEXT("WingLoaves"),
            TEXT("WingKiln"),TEXT("WingBakerPennant"),TEXT("WingMill")};
        for(const auto* Key:OldKit)if(FCString::Strcmp(Key,Id)==0)return true;
        return false;
    }

    bool MountBakery()
    {
#if WITH_EDITOR
        // A fixed-camera comparison in the non-saving workshop only. No asset swap on disk.
        if(FParse::Param(FCommandLine::Get(),TEXT("NightRavenPractice")) &&
           FParse::Param(FCommandLine::Get(),TEXT("NRBOriginal")))
        {
            UE_LOG(LogGuildTrial,Display,TEXT("NRBakery practice comparison R01"));
            return false;
        }
#endif
        enum class EBatch : uint8 { Bench, Mill, Banner, Idle, Proof, Ready };
        struct FBakingPart
        {
            const TCHAR* Name;
            EBatch Destination;
            bool Shared;
            FTransform Relative;
            FLinearColor Tint;
        };
        static const FBakingPart Parts[]={
#include "GuildTrial/NRBakeryLayout.inl"
        };
        TMap<FName,UStaticMesh*> Library;
        for(const auto& Row:Parts)
        {
            const FName Name(Row.Name);
            if(Library.Contains(Name))continue;
            const FString Path=FString::Printf(TEXT("/Game/Building/HarborKit/NightRavenBakery/SM_NRB_%s.SM_NRB_%s"),Row.Name,Row.Name);
            auto* Model=LoadObject<UStaticMesh>(nullptr,*Path);
            if(!Model || !Model->GetMaterial(0))
            {
                UE_LOG(LogGuildTrial,Warning,TEXT("NRBakery: incomplete kit at %s, keeping R01."),*Path);
                return false; // No scene components have been registered yet.
            }
            Library.Add(Name,Model);
        }
#if WITH_EDITOR
        // A new local install may still be compiling the single shared shader.
        Library.FindChecked(FName(Parts[0].Name))->GetMaterial(0)->EnsureIsComplete();
#endif
        BakerIdle=Group({},Worktops[0]);
        Rise=Group({},Worktops[0]);
        BreadTray=Group({},Worktops[0]);
        USceneComponent* const Roots[]={Worktops[0],Machines[0],Worktops[0],BakerIdle,Rise,BreadTray};
        // A single low-poly shadow for curved props that never move relative to
        // the bench. Keep the shelf openings and the individual work stages live.
        // Visibility propagates from the worktop, even in an empty or closed bay.
        const auto* ShadowPath=TEXT("/Game/Building/HarborKit/NightRavenBakery/SM_NRB_Shadow.SM_NRB_Shadow");
        auto* DepthModel=LoadObject<UStaticMesh>(nullptr,ShadowPath);
        if(DepthModel)
        {
            auto* DepthOnly=NewObject<UStaticMeshComponent>(Actor);
            DepthOnly->SetupAttachment(Worktops[0]);
            DepthOnly->SetMobility(EComponentMobility::Movable);
            DepthOnly->SetCanEverAffectNavigation(false);
            DepthOnly->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            DepthOnly->SetStaticMesh(DepthModel);
            DepthOnly->SetLightingChannels(false,true,false);
            DepthOnly->SetVisibleInRayTracing(false);
            DepthOnly->SetAffectDistanceFieldLighting(false);
            DepthOnly->SetAffectDynamicIndirectLighting(false);
            DepthOnly->SetRenderInMainPass(false);
            DepthOnly->SetRenderInDepthPass(false);
            DepthOnly->SetCastShadow(true);
            DepthOnly->RegisterComponent();
        }
        int32 NumBatches=0,NumInstances=0,Shaded=0;
        for(int32 FirstRow=0;FirstRow<int32(UE_ARRAY_COUNT(Parts));)
        {
            const auto& Row=Parts[FirstRow];
            auto* Parent=Roots[static_cast<uint8>(Row.Destination)];
            UInstancedStaticMeshComponent* Copies=Row.Shared?NewObject<UInstancedStaticMeshComponent>(Actor):nullptr;
            UStaticMeshComponent* Component=Copies?Copies:NewObject<UStaticMeshComponent>(Actor);
            Component->SetupAttachment(Parent);
            Component->SetMobility(EComponentMobility::Movable);
            Component->SetCanEverAffectNavigation(false);
            Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Component->SetStaticMesh(Library.FindChecked(FName(Row.Name)));
            Component->SetLightingChannels(false,true,false);
            const bool Footcloth=FCString::Strcmp(Row.Name,TEXT("Footcloth"))==0;
            const bool CastByProxy=DepthModel && Row.Shared && Row.Destination==EBatch::Bench &&
                FCString::Strcmp(Row.Name,TEXT("Rack"))!=0;
            Component->SetCastShadow(!Footcloth && !CastByProxy);
            if(Copies)
            {
                int32 LastRow=FirstRow+1;
                while(LastRow<int32(UE_ARRAY_COUNT(Parts)) && Parts[LastRow].Destination==Row.Destination &&
                      FCString::Strcmp(Parts[LastRow].Name,Row.Name)==0)++LastRow;
                Copies->SetNumCustomDataFloats(3);
                Copies->PreAllocateInstancesMemory(LastRow-FirstRow);
                for(int32 I=FirstRow;I<LastRow;++I)
                {
                    const int32 Index=Copies->AddInstance(Parts[I].Relative);
                    const auto& Dye=Parts[I].Tint;
                    Copies->SetCustomDataValue(Index,0,Dye.R);
                    Copies->SetCustomDataValue(Index,1,Dye.G);
                    Copies->SetCustomDataValue(Index,2,Dye.B);
                }
                NumInstances+=LastRow-FirstRow;
                if(CastByProxy)Shaded+=LastRow-FirstRow;
                ++NumBatches;
                FirstRow=LastRow;
            }
            else
            {
                Component->SetRelativeTransform(Row.Relative);
                if(Row.Destination==EBatch::Banner)Pennants[0]=Component;
                ++FirstRow;
            }
            Component->RegisterComponent();
        }
        UE_LOG(LogGuildTrial,Display,TEXT("NRBakery installed meshes=%d instanceGroups=%d instances=%d proxyInstances=%d"),Library.Num(),NumBatches,NumInstances,Shaded);
        return true;
    }

#if WITH_EDITOR
    int32 LoggedBakeState=INDEX_NONE;
#endif
    void RefreshBread(const FRun& S)
    {
        // Set visibility after toggling the whole bench. SetVisibility propagates to
        // children when moving an occupied worktop into a previously empty room.
        const int32 Site=S.Data.Shops.Find(0);
        const bool Visible=Site>=0;
        bool Done=S.Live && S.Pub.Ripe;
        bool Working=S.Live && !Done && S.Pub.Baking;
        if(S.Chapter())
        {
            Working=S.Batches[1].Pending>0;
            Done=!Working && S.Time-S.Batches[1].FinishedAt<2.4;
        }
#if WITH_EDITOR
        // Optional art review in the non-saving fit-out view. Never override a live order.
        static const bool Practice=FParse::Param(FCommandLine::Get(),TEXT("NightRavenPractice"));
        if(Practice && S.Fitting)
        {
            static const bool InspectProof=FParse::Param(FCommandLine::Get(),TEXT("NRBProof"));
            static const bool InspectReady=FParse::Param(FCommandLine::Get(),TEXT("NRBReady"));
            Done=InspectReady;
            Working=InspectProof && !Done;
        }
#endif
        Show(BakerIdle,Visible && !Working && !Done);
        Show(Rise,Visible && Working);
        Show(BreadTray,Visible && Done);
#if WITH_EDITOR
        if(BakerIdle && Visible && S.Live && !Practice)
        {
            const int32 State=Done?2:Working?1:0;
            if(State!=LoggedBakeState)
            {
                LoggedBakeState=State;
                UE_LOG(LogGuildTrial,Display,TEXT("NRBakery live idle=%d proof=%d ready=%d"),
                    int32(BakerIdle->IsVisible()),int32(Rise->IsVisible()),int32(BreadTray->IsVisible()));
            }
        }
#endif
    }
