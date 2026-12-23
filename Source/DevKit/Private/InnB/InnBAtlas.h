#pragma once

#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Styling/SlateBrush.h"
#include "UObject/StrongObjectPtr.h"

namespace InnB
{
// 0..11 follow the inventory. Additional art is for UI only, never a new good.
enum EBadge : int32
{
    AnvilArt=24, GrindArt, BigSlime, Coin=28, Soul, Heart, Guard, Spikes, Diadem, FarmerFace, Pantry,
    Hostess, DaySun, NightMoon, RecipeNote, Jar, VisitorFace, RangerFace, MageFace,
    MercFace, Demon, TavernArt, Fortress, Cloche, Board,
    Pixie, GardenArt, Cauldron, ChestArt, Hammer, Rubble, Mirror, Medal, SignOpen, SignClosed, ChatArt, Revive, Parcel,
    Pestle, MapArt, Reveal, DizzyArt, TimerArt, BadgeCount
};

class FIconAtlas
{
    // Transient textures are loaded only on entering Flow B, outside Slate paint.
    TStrongObjectPtr<UTexture2D> Textures[4];
    FSlateBrush Brushes[BadgeCount];
    struct FRegion {int X,Y,R,B;};
    bool LoadPage(int Page,const TCHAR* Name,int Start,int N,const FRegion* Rects,const int* Map=nullptr)
    {
        UTexture2D* Image=FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir()/TEXT("Slate/InnB")/Name);
        if(!Image || Image->GetSizeX()!=1254 || Image->GetSizeY()!=1254)return false;
        Textures[Page].Reset(Image);
        for(int i=0;i<N;++i)
        {
            const auto& R=Rects[i];
            const int Index=Map?Map[i]:Page==0 && i>=12?Coin+i-12:Start+i;
            auto& B=Brushes[Index];
            B.DrawAs=ESlateBrushDrawType::Image;
            B.ImageType=ESlateBrushImageType::FullColor;
            B.SetResourceObject(Image);
            B.SetImageSize(FVector2f(float(R.R-R.X),float(R.B-R.Y)));
            B.SetUVRegion(FBox2f(FVector2f(R.X+.5f,R.Y+.5f)/1254.f,FVector2f(R.R-.5f,R.B-.5f)/1254.f));
        }
        return true;
    }
public:
    bool Load()
    {
        // Measured sprite bounds, including a narrow alpha gutter. Keep the art's
        // aspect ratio; the last two rows are slightly higher than a uniform grid.
        static constexpr FRegion Inventory[]={
            {18,61,251,239},{282,25,502,254},{527,20,724,261},{762,21,978,258},{1018,26,1229,256},
            {10,272,254,508},{272,275,485,509},{503,272,737,506},{748,292,988,501},{998,277,1244,509},
            {9,534,251,743},{267,518,495,748},{505,520,736,748},{770,515,963,751},{997,533,1244,742},
            {28,750,240,981},{258,768,500,965},{503,755,739,968},{740,753,997,974},{1006,752,1235,975},
            {12,985,256,1229},{258,982,502,1222},{509,991,731,1213},{742,991,983,1213},{998,978,1240,1228}
        };
        static constexpr FRegion Cast[]={
            {22,8,403,421},{424,16,826,420},{834,10,1248,420},
            {7,425,412,826},{415,437,832,826},{845,438,1252,820},
            {15,831,412,1232},{421,880,828,1206},{837,862,1237,1211}
        };
        static constexpr FRegion Forge[]={
            {55,51,378,394},{449,28,785,408},{846,31,1215,399},
            {13,424,394,822},{420,475,812,780},{838,463,1247,786},
            {13,869,396,1226},{420,833,818,1226},{847,846,1230,1230}
        };
        // The iron bar takes the old material pack's place in the inventory.
        static constexpr int MaterialMap[]={12,13,14,15,7,16,AnvilArt,GrindArt,BigSlime};
        static_assert(UE_ARRAY_COUNT(Inventory)+Coin-12==VisitorFace && UE_ARRAY_COUNT(Cast)+VisitorFace==Pixie);
        const bool ItemsReady=LoadPage(0,TEXT("InnIcons.png"),0,UE_ARRAY_COUNT(Inventory),Inventory);
        const bool CastReady=LoadPage(1,TEXT("InnCast.png"),VisitorFace,UE_ARRAY_COUNT(Cast),Cast);
        static constexpr FRegion Alchemy[]={
            {17,14,247,251},{256,17,504,250},{518,26,746,248},{763,24,992,250},{1004,15,1244,249},
            {31,256,241,503},{255,271,500,494},{504,256,750,503},{775,261,977,506},{1015,265,1234,504},
            {6,509,249,751},{251,516,496,747},{500,510,750,752},{780,503,976,750},{1000,510,1247,753},
            {14,755,244,992},{265,754,490,997},{498,768,746,989},{749,752,998,996},{1000,758,1244,994},
            {13,1003,241,1242},{248,1004,496,1236},{499,1003,750,1241},{753,1011,996,1238},{1023,1009,1218,1244}
        };
        // The first seven additional inventory entries are Goo, Nail, Bloom, Wheat, Greed, Dizzy and Imp.
        static constexpr int PlantMap[]={Pixie,23,17,18,19,20,GardenArt,Cauldron,21,22,
            ChestArt,Hammer,Rubble,Mirror,Medal,SignOpen,SignClosed,ChatArt,Revive,Parcel,Pestle,MapArt,Reveal,DizzyArt,TimerArt};
        static_assert(UE_ARRAY_COUNT(PlantMap)==UE_ARRAY_COUNT(Alchemy));
        const bool FarmReady=LoadPage(3,TEXT("InnAlchemy.png"),0,UE_ARRAY_COUNT(Alchemy),Alchemy,PlantMap);
        return FarmReady && LoadPage(2,TEXT("InnForge.png"),0,UE_ARRAY_COUNT(Forge),Forge,MaterialMap) && ItemsReady && CastReady;
    }
    const FSlateBrush* Get(int I)const
    {
        return I>=0 && I<BadgeCount && Brushes[I].GetResourceObject()?&Brushes[I]:nullptr;
    }
};
}
