#pragma once
#include "CoreMinimal.h"

// Presentation snapshot shared by the original tavern and the GameFlow01 set.
namespace InnB
{
struct FGuestPose
{
    int Role=-1;                  // gold, teal, violet, red, farmer or absent (-1)
    FVector2D Pos{0,0};
    double Face=90.;
    bool Walking=false;
    bool Seated=false;
    int Meal=0;                   // 1 bread, 2 ale, 4 potion, 8 sword, 16 armour
};
struct FStageFrame
{
    bool AtBar=true;
    bool Chronicle=false,Rebuilt=false;
    int Burner=-1;
    float FireAge=30;
    bool Plant=false,Alchemy=false,Growing=false,Ruined=false,Chest=false,ExtraSpikes=false;
    double ImpAge=20.;
    double Time=0.;
    FVector2D Player{0,115};
    double Face=-90.;
    bool HasGoal=false;
    FVector2D Goal{0,0};
    FGuestPose Guests[2];
    FGuestPose Farmer;
    bool Dough=false, Ferment=false, Trap=false, Caught=false;
    bool Ripe=false, Kneading=false, Luring=false;
    bool Palace=false, Training=false, Forging=false;
    int PaidTable=-1;
    double PaidAge=10.;

    FGuestPose Hero;
    int Items[2]{};               // per branch: bag, slime, bread, ale, mist, potion, sword, armour, flour
    int Path=-1;                  // -1 undecided, 0 spikes, 1 lower room
    double SpikeAge=10., HeroHitAge=10., KingHitAge=10., SlimeAge=10.;
    bool Duel=false, FogActive=false;
    double Sink=0.;
};
}
