#pragma once
#include "Components/InstancedStaticMeshComponent.h"
#include "GuildTrial/Flow01Run.h"
#include "GuildTrial/Flow01Acting.h"

namespace GuildFlow01::Art
{
using namespace GuildTrial;
struct FTile
{
    USceneComponent *Debris=nullptr,*Clear=nullptr,*Embers=nullptr,*Plumes=nullptr,*Moss=nullptr,*Body=nullptr;
};
struct FDoor
{
    int L,R;
    USceneComponent* Stop;
};
struct FDiorama : FStage
{
    FTile Tile[Count];
    TArray<FDoor> Doors;
    USceneComponent *Seal=nullptr,*Gleam=nullptr,*Smoke=nullptr,*Staff=nullptr,*Cup=nullptr,
        *Bench[3]{}, *BackWall=nullptr,*Arch=nullptr,*SeatBack=nullptr;
    UStaticMeshComponent *Motes[16]{}, *Ashes[24]{}, *Wisps[13]{};
    USceneComponent* Drops[3]{};
    TArray<UStaticMeshComponent*> TorchTips;
    UMaterialInterface *StoneMat=nullptr,*TimberMat=nullptr,*DustMat=nullptr,*PinkMat=nullptr;
    TMap<FString,UStaticMesh*> Props;
    struct FBatch
    {
        USceneComponent* Parent;
        UMaterialInterface* Material;
        UStaticMesh* Mesh;
        TArray<FTransform> Parts;
    };
    TArray<FBatch> Batches;
    FModel Visitor,Dealer;
    FActing Acting[6];
    bool WasInn=false,First=true;
    static void Show(USceneComponent* N,bool On)
    {
        if(N && N->IsVisible()!=On)N->SetVisibility(On,true);
    }
    static FVector XYZ(V2 P,double Z=0){return {P.X,P.Y,Z};}
    FVector WorldPos(V2 P,double Z=0)const{return Point(P.X,P.Y,Z);}
    V2 LocalXY(FVector P)const{return V2(Root->GetComponentTransform().InverseTransformPosition(P));}
    // Batch the many small masonry, floor and metal details by shared material
    // and parent. Individual rooms can still be rebuilt independently of others.
    void Piece(USceneComponent* G,EColor Color,FVector At,FVector Size,UStaticMesh* Mesh=nullptr,
        FRotator R=FRotator::ZeroRotator, UMaterialInterface* Override=nullptr)
    {
        // Harbor's single-mesh paint and the engine emissive do not support
        // instancing. Keep them on individual props, batch only the world materials.
        if(!Override || Override==PinkMat)
        {
            auto* PieceMesh=Part(G,Color,At,Size,Mesh,R);
            if(Override)PieceMesh->SetMaterial(0,Override);
            return;
        }
        UMaterialInterface* Material=Override;
        if(!Mesh)Mesh=Cube;
        int K=Batches.Num()-1;
        while(K>=0 && (Batches[K].Mesh!=Mesh || Batches[K].Material!=Material || Batches[K].Parent!=G))--K;
        if(K<0)K=Batches.Add(FBatch{G,Material,Mesh,{}});
        Batches[K].Parts.Emplace(R,At,Size/100.);
    }
    void FinishPieces()
    {
        for(auto& Bundle:Batches)
        {
            auto* M=NewObject<UInstancedStaticMeshComponent>(Actor);
            M->SetupAttachment(Bundle.Parent);M->SetMobility(EComponentMobility::Movable);
            M->SetCanEverAffectNavigation(false);M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            M->SetStaticMesh(Bundle.Mesh);M->SetMaterial(0,Bundle.Material);
            M->AddInstances(Bundle.Parts,false,false,false);M->RegisterComponent();
        }
        Batches.Empty();
    }
    void Relic(USceneComponent* G,const TCHAR* Name,FVector Center,FVector Size,double Yaw=0)
    {
        const FString Key(Name);
        if(!Props.Contains(Key))
        {
            FString Path=FString::Printf(TEXT("/Game/Art/EnvironmentAsset/Prox_Box/SM_%s.SM_%s"),Name,Name);
            Props.Add(Key,LoadObject<UStaticMesh>(nullptr,*Path));
        }
        auto* Mesh=Props[Key];if(!Mesh)return;
        const auto Bounds=Mesh->GetBounds();
        const FVector Scales=Size/(Bounds.BoxExtent.ComponentMax(FVector(.25))*2.);
        const FRotator Y(0,Yaw,0);
        auto* M=Part(G,Rock,Center-Y.RotateVector(Scales*Bounds.Origin),Scales*100.,Mesh,Y);
        M->SetMaterial(0,Mesh->GetMaterial(0));
    }
    void Sconce(USceneComponent* G,FVector Pos,bool Blue=false)
    {
        Piece(G,Ink,Pos-FVector(0,0,27),{11,12,63},Drum);
        Piece(G,Gold,Pos-FVector(0,0,5),{28,28,17},Drum);
        auto* Tip=Part(G,Blue?Aqua:Fire,Pos+FVector(0,0,19),{26,25,48},Ball);
        TorchTips.Add(Tip);
        Piece(G,Blue?TubeLight:Guide,Pos+FVector(0,0,24),{15,15,67},Cone);
        Lamp(G,Pos+FVector(0,10,25),Blue?FLinearColor(.08f,.69f,1.f):FLinearColor(1.f,.39f,.085f),8.3f,293.f);
    }
    void MakeSeal()
    {
        Seal=Group({0,0,5});
        auto* Rune=UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr,
            TEXT("/Engine/EngineMaterials/EmissiveMeshMaterial.EmissiveMeshMaterial")),Actor);
        Rune->SetVectorParameterValue(TEXT("Color"),FLinearColor(4.f,.095f,1.68f));PinkMat=Rune;
        auto Line=[&](V2 From,V2 To,double Width)
        {
            Piece(Seal,Rose,XYZ((From+To)*.5,1),{(To-From).Size()+2,Width,2},Cube,FRotator(0,FRun::Angle(To-From),0),PinkMat);
        };
        auto Ring=[](double I,double R){return V2(FMath::Sin(I),-FMath::Cos(I))*R;};
        for(int I=0;I<60;++I)
        {
            const double D=I*2.*PI/60.;
            for(double R:{89.,111.})Line(Ring(D,R),Ring(D+2.*PI/60.,R),2.8);
            if(I%3==0)Line(Ring(D,96),Ring(D+.034,103),3.5);
        }
        for(int I=0;I<5;++I)
        {
            Line(Ring(I*2.*PI/5.,89.),Ring((I+2)*2.*PI/5.,89.),4.);
            Piece(Seal,TubeLight,XYZ(Ring(I*2.*PI/5.,89.),4.),{9,9,9},Ball);
        }
        Lamp(Seal,{0,0,78},{1.f,.048f,.52f},6.4f,280);
        for(auto*& Fleck:Wisps)
        {
            Fleck=Part(Seal,Rose,{0,0,0},{6,6,8},Ball);
            Fleck->SetMaterial(0,PinkMat);
        }
    }
    void MakeLoot()
    {
        // A's sword and B's soul in the first raid. A's mail in the second.
        for(auto*& Pile:Drops)
        {
            Pile=Group({0,0,0});
            for(int K=0;K<3;++K)
                for(int J=0;J<3-K;++J)
                    Piece(Pile,J%2?Amber:Gold,{30.+K*18,K%2?17.:-6.,6.+J*7.},{27,27,7},Drum);
            Lamp(Pile,{37,0,43},{1.f,.64f,.13f},3.2f,117.f);
        }
        auto* Blade=Group({-30,5,12},Drops[0]);
        Blade->SetRelativeRotation(FRotator(0,-52.,0));
        Piece(Blade,Ice,{13,0,2},{89,15,6});
        Piece(Blade,Steel,{13,0,6},{88,4,4});
        Piece(Blade,Gold,{-34,0,0},{10,48,12});
        Piece(Blade,Hide,{-54,0,0},{32,10,10});
        Piece(Blade,Gold,{-73,0,0},{15,15,15},Ball);
        Piece(Drops[1],Violet,{-24,0,35},{47,44,55},Ball);
        Piece(Drops[1],Aqua,{-24,0,51},{30,26,77},Cone);
        Piece(Drops[1],TubeLight,{-24,15,45},{22,19,27},Ball);
        Lamp(Drops[1],{-24,0,65},{.5f,.19f,1.f},5.f,128.f);
        Piece(Drops[2],Tin,{-27,0,18},{60,76,27},Ball);
        Piece(Drops[2],Steel,{-27,27,16},{49,26,27});
        Piece(Drops[2],Gold,{-27,18,28},{57,10,11});
        for(double SideX:{-1.,1.})Piece(Drops[2],Zinc,{-27.+35*SideX,-29,20},{37,32,25},Ball);
    }
    void MakeEffects()
    {
        MakeLoot();MakeSeal();
        Gleam=Group({0,0,0});
        for(auto*& M:Motes)M=Part(Gleam,Guide,{0,0,0},{8,8,19},Cone);
        Lamp(Gleam,{0,0,117},{1.f,.69f,.29f},48,401);
        Smoke=Group({0,0,0});
        for(int I=0;I<24;++I)Ashes[I]=Part(Smoke,I%4?Zinc:TubeLight,{0,0,0},{10,11,13},Ball);
        Staff=Group({0,0,0});
        Piece(Staff,Wood,{0,0,9},{122,8,8});Piece(Staff,Gold,{60,0,11},{21,20,20},Drum);
        Piece(Staff,Aqua,{73,0,13},{24,23,24},Ball);
        Lamp(Staff,{66,0,51},{.24f,.74f,1.f},3.3f,132.f);
        Cup=Group({0,0,0});
        Piece(Cup,Fire,{0,0,0},{27,27,30},Ball);
        Piece(Cup,Gold,{0,0,16},{12,12,15},Drum);
    }
    #include "GuildTrial/Flow01Castle.inl"
    #include "GuildTrial/FusionSet.inl"
    #include "GuildTrial/Flow01Tavern.inl"

    bool Open(UWorld* InWorld)
    {
        if(!FStage::Init(InWorld,false))return false;
        Inn->SetRelativeLocation(FVector::ZeroVector);Keep->SetRelativeLocation(FVector::ZeroVector);
        StoneMat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Art/EnvironmentAsset/L1/Prop/FloorBrick_03/MI_FloorBrick_03.MI_FloorBrick_03"));
        TimberMat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Art/EnvironmentAsset/L1/Prop/WoodPlank_A/MI_WoodPlank_A_01.MI_WoodPlank_A_01"));
        DustMat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Art/EnvironmentAsset/L1/Prop/WallBrick_01/MI_WallBrick_01.MI_WallBrick_01"));
        CastleSet();TavernSet();MakeEffects();FinishPieces();
        auto* Model=Player.Person->GetSkeletalMeshComponent()->GetSkeletalMeshAsset();
        Visitor=Figure(Model,Plum,Local);Dealer=Figure(Model,Leaf,Local);
        for(int I=0;I<3;++I)Acting[I].Make(Figures[I]);
        Acting[3].Make(King);Acting[4].Make(Visitor);Acting[5].Make(Figures[Local]);
        UE_LOG(LogGuildTrial,Display,TEXT("GameFlow01 Castle 3x4, tavern 3x4 | parts %d doors %d | surface %d%d%d"),
            Actor->GetComponents().Num(),Doors.Num(),StoneMat!=nullptr,TimberMat!=nullptr,DustMat!=nullptr);
        return true;
    }
    void Rooms(const FRun& S)
    {
        for(const auto& D:Doors)Show(D.Stop,!(S.Data.Open(D.L) && S.Data.Open(D.R)));
        for(int I=0;I<Count;++I)
        {
            auto& T=Tile[I];const auto Type=S.Data.Rooms[I];
            Show(T.Debris,Type==ERoom::Broken);Show(T.Clear,Type!=ERoom::Broken);
            if(Type==ERoom::Broken)continue;
            T.Clear->SetRelativeLocation(FVector(0,0,S.Beat==EBeat::Spark && I==OldTrap?-87.*FMath::Max(0.,1.-S.Age/.84):0.));
            if(!T.Embers)continue;
            Show(T.Embers,Type==ERoom::Fire);Show(T.Moss,Type==ERoom::Slime && S.Monster[I]>0);
            if(Type==ERoom::Fire)
            {
                const double Burst=S.Jets[I];
                Show(T.Plumes,Burst>0.);
                if(Burst>0)T.Plumes->SetRelativeScale3D({1.,1.,.21+1.46*FMath::Sin(PI*Burst/1.07)+.11*FMath::Sin(S.Time*24)});
            }
            if(Type==ERoom::Slime && S.Monster[I]>0)
            {
                const double AttackPhase=FMath::Sin(PI*S.Bounce[I]/.42);
                const double Stretch=(S.TimeStopped()?0.:FMath::Sin(S.Time*3.1)*.047)+AttackPhase*.16;
                T.Body->SetRelativeScale3D({1.-Stretch*.5,1.-Stretch*.5,1.+Stretch});
                T.Body->SetRelativeLocation({55.-93.*AttackPhase,0,4.+53.*AttackPhase});
                T.Body->SetRelativeRotation(FRotator(0,S.Clash==I?71.:23.,0));
            }
        }
    }
    void Effects(const FRun& S)
    {
        const double T=S.Time;
        for(int I=0;I<TorchTips.Num();++I)
            TorchTips[I]->SetRelativeScale3D({.24,.24,.46+.09*FMath::Sin(T*9.2+I)+.06*FMath::Cos(T*15+I*3.)});
        const bool Active=S.Seal() || S.Beat==EBeat::Sit;
        Show(Seal,Active);
        if(Active)
        {
            Seal->SetRelativeLocation(XYZ(S.Inn()?GuildFlow01::Tavern().Portal:HallSeal,S.Inn()?6.:13.));
            Seal->SetRelativeRotation(FRotator(0,T*18.,0));
            Seal->SetRelativeScale3D(FVector((S.Inn()?1.:.90)+.036*FMath::Sin(T*3.7)));
            for(int I=0;I<13;++I)
            {
                const double Q=FMath::Fmod(T*.49+I*.286,1.);
                Wisps[I]->SetRelativeLocation({95*FMath::Cos(I*2.4),95*FMath::Sin(I*2.4),110*Q});
                Wisps[I]->SetRelativeScale3D(FVector(.09*FMath::Sin(Q*PI)));
            }
        }
        const bool Rescue=S.Beat==EBeat::Defeated && !S.Second && S.Age>.65;
        Show(Gleam,S.Glow>0 || ((Rescue || S.Beat==EBeat::Gather) && S.PickupTravel()<=0.));
        if(Gleam->IsVisible())
        {
            const bool Loot=Rescue || S.Beat==EBeat::Gather;
            Gleam->SetRelativeLocation(XYZ(Loot?S.Heroes[0].At:Cell(S.FloorFlash)));
            for(int I=0;I<16;++I)
            {
                const double Q=FMath::Fmod(T*1.24+I*.137,1.);
                const double R=Loot?52.:142.;
                Motes[I]->SetRelativeLocation({R*FMath::Cos(I*2.4+Q),R*FMath::Sin(I*2.4+Q),Q*222.});
                Motes[I]->SetRelativeScale3D({.073,.073,.71*FMath::Sin(Q*PI)});
            }
        }
        Show(Smoke,S.Dust>0);
        if(S.Dust>0)
        {
            Smoke->SetRelativeLocation(XYZ(Cell(Dais),91));
            const double Q=1.-S.Dust/1.12;
            for(int I=0;I<24;++I)
            {
                const double V=Q*(.6+(I%7)*.13);
                Ashes[I]->SetRelativeLocation({66.-235*V,95*FMath::Cos(I*2.412)*Q,114*FMath::Sin(I*2.44)*V+51});
                Ashes[I]->SetRelativeScale3D(FVector(.042+.24*FMath::Sin(Q*PI)));
            }
        }
        for(int I=0;I<3;++I)
        {
            const bool Drop=S.PickingUp() && S.PickupTravel()<=0. &&
                (S.Second?I==2:(I<2 && S.Heroes[I].Gone));
            Show(Drops[I],Drop);
            if(Drop)
            {
                const V2 Spot=S.Heroes[I==1?1:0].At+V2(I==2?-46.:5.,16.);
                Drops[I]->SetRelativeLocation(XYZ(Spot,9.+3.*FMath::Sin(6.*T+I)));
            }
        }
        Show(Staff,S.HasStaff && S.PickupTravel()<=0.);
        if(S.HasStaff){Staff->SetRelativeLocation(XYZ(S.StaffPoint+V2(16.,48.),6));Staff->SetRelativeRotation(FRotator(0,-30,0));}
        Show(Cup,S.Beat==EBeat::Drink);
    }
    void BusinessPeople(const FRun& S,float Rate)
    {
        const auto& P=S.Pub;
        InnB::FStageFrame Frame;
        P.FillFrame(Frame);
        for(auto& F:Figures)if(F.Person)F.Person->SetActorHiddenInGame(true);
        Visitor.Person->SetActorHiddenInGame(true);
        Pose(Dealer,WorldPos(GuildFlow01::Tavern().Trader,2),153,false,Rate);
        for(int J=0;J<2;++J)
        {
            const auto& Guest=Frame.Guests[J];
            if(Guest.Role<0)continue;
            const int I=Guest.Role;
            auto& F=I==3?Visitor:Figures[I];
            V2 Point=FRun::GuestPosition(Guest.Pos);
            if(Guest.Seated)Point=GuildFlow01::Tavern().Tables[J]+V2(0,-146);
            Pose(F,WorldPos(Point,Guest.Seated?-32.:5.),Guest.Seated?90.:Guest.Face,
                Guest.Walking,Rate*(Guest.Walking?.89f:1.f));
            Acting[I==3?4:I].Perform(Guest.Seated,false,Guest.Seated?.42:0.);
        }
    }
    void People(const FRun& S)
    {
        const float Rate=S.TimeStopped()?0.f:Fusion()?float(S.Rate()):S.Combat()?float(S.Speed):1.f;
        if(S.Inn())Pose(Player,WorldPos(S.Position,2),S.Facing,S.Way.Num()>0,Rate);
        else Player.Person->SetActorHiddenInGame(true);
        if(!S.Inn())
        {
            const double Lunge=FMath::Sin(PI*S.KingStrike/.38);
            V2 Royal(673,-27);
            double Heading=119.;
            if(S.Clash==Dais)
            {
                const V2 Incoming=(Cell(S.Road[S.Road.Num()-2])-Cell(Dais)).GetSafeNormal();
                Royal=Cell(Dais)-Incoming*64.;
                Heading=FRun::Angle(Incoming);
                Royal+=Incoming*64.*Lunge;
            }
            Pose(King,WorldPos(Royal,49.+16.*Lunge),Heading,false,Rate);
            Acting[3].Perform(false,true,0.,Lunge,FMath::Min(1.,S.Dust*2.5));
        }
        else King.Person->SetActorHiddenInGame(true);
        if(S.Trading()){BusinessPeople(S,Rate);return;}
        for(int I=0;I<3;++I)
        {
            const auto& H=S.Heroes[I];auto& F=Figures[I];
            if(!H.Present || H.Gone){F.Person->SetActorHiddenInGame(true);continue;}
            const bool Moving=H.HP>0 && (S.Beat==EBeat::Arrive || S.Beat==EBeat::Return || S.Beat==EBeat::Sit ||
                (S.Combat() && (H.Flee || S.Clash<0)));
            const double SwingPhase=FMath::Sin(PI*H.Swing/.39);
            const auto Dir=FRotator(0,H.Turn,0).Vector();
            const bool Seated=S.Inn() && S.Beat!=EBeat::Sit;
            const double Fall=FMath::Clamp(H.Fall/.46,0.,1.);
            const V2 Mark=H.At+V2(Dir)*(SwingPhase*32.-Fall*65.);
            const double SitBlend=Seated?1.:S.Beat==EBeat::Sit?FMath::Clamp((S.EntryTime-3.86)/.34,0.,1.):0.;
            Pose(F,WorldPos(Mark,6.-SitBlend*34.+Fall*23.+SwingPhase*9.),H.Turn,Moving,H.HP>0?Rate*(Moving?(S.Inn()?.92f:H.Flee?.74f:.47f):1.f):0.f);
            const bool Sipping=I==0 && S.Beat==EBeat::Drink;
            const double Sip=Sipping?FMath::Clamp(1.27*FMath::Sin(PI*S.Age/2.35),0.,1.):0.;
            Acting[I].Perform(SitBlend>.68,!S.Inn() && !H.Flee && !Sipping,Sip,SwingPhase);
            if(Sipping)
            {
                const auto Hand=Acting[I].Display->GetSocketLocation(TEXT("hand_r"));
                Cup->SetWorldLocation(Hand+FVector(0,0,7.));
                Cup->SetRelativeRotation(FRotator(Sip*102.,0,0));
            }
            if(Fall>0 || SwingPhase>0 || H.Hurt>0)
                F.Person->SetActorRotation(FRotator(0,H.Turn-45.,Fall*88.+SwingPhase*15.-H.Hurt*28.));
        }
        if(S.Beat==EBeat::Free)
        {
            Pose(Dealer,WorldPos(GuildFlow01::Tavern().Trader,2),148,false,Rate);
            Pose(Visitor,WorldPos(S.Data.Placed[0]?V2(-646,197):V2(-664,256),S.Data.Placed[0]?-42.:2.),S.Data.Placed[0]?0.:-26.,false,Rate);
            Pose(Figures[Local],WorldPos(S.Data.Placed[1]?V2(125,259):V2(176,300),S.Data.Placed[1]?-42.:2.),S.Data.Placed[1]?180.:-154.,false,Rate);
            Acting[4].Perform(S.Data.Placed[0],false);
            Acting[5].Perform(S.Data.Placed[1],false);
        }
        else
        {
            Dealer.Person->SetActorHiddenInGame(true);Visitor.Person->SetActorHiddenInGame(true);
            Figures[Local].Person->SetActorHiddenInGame(true);
        }
    }
    void Update(const FRun& S,double Yaw)
    {
        if(First || WasInn!=S.Inn())
        {
            WasInn=S.Inn();First=false;
            Inn->SetVisibility(WasInn,true);Keep->SetVisibility(!WasInn,true);
        }
        if(WasInn)
        {
            for(int I=0;I<3;++I)Show(Bench[I],S.Data.Placed[I]);
            Show(BackWall,FMath::Cos(FMath::DegreesToRadians(Yaw))>-.37);
        }
        else
        {
            Rooms(S);Show(Arch,FMath::Cos(FMath::DegreesToRadians(Yaw))>-.44);
            Show(SeatBack,FMath::Sin(FMath::DegreesToRadians(Yaw))<.64);
        }
        if(Fusion())UpdateShop(S);
        Effects(S);People(S);
    }
};
}
