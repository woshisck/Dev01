#pragma once
#include "GuildTrial/FusionDomain.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonSerializer.h"

namespace GuildFlow01
{
// Only persist the morning before OpenDay consumes the prior night's events.
// Rebuilding the counter from those inputs avoids resuming half a transaction,
// a drag, an attack cooldown, or a sandbox. The previous morning stays intact.
class FMorning
{
    TSharedPtr<FJsonObject> Json=MakeShared<FJsonObject>();
    bool Reading=false,Valid=true;
    void Number(const FString& Key,int& Value,int Min=0,int Max=100000000)
    {
        if(!Valid)return;
        if(Reading)
        {
            double V;
            if(!Json->TryGetNumberField(Key,V) || !FMath::IsFinite(V) || V<Min || V>Max || V!=int(V))
            {Valid=false;return;}
            Value=int(V);
        }
        else
        {
            Valid=Value>=Min && Value<=Max;
            if(Valid)Json->SetNumberField(Key,Value);
        }
    }
    void Flag(const TCHAR* Key,bool& Value)
    {
        int V=Value?1:0;Number(Key,V,0,1);Value=V!=0;
    }
    bool Fields()
    {
        int Version=1;
        Number(TEXT("format"),Version,1,1);
        Number(TEXT("serial"),Serial,1);
        Number(TEXT("day"),Bar.Day,2,100000);
        Number(TEXT("speed"),Speed,1,3);
        Number(TEXT("coins"),Keep.Gold);
        Number(TEXT("souls"),Keep.Souls);
        Number(TEXT("threat"),Keep.Threat);
        Number(TEXT("throne"),Keep.HP,1,HpMax);
        Flag(TEXT("anchor"),Keep.Anchor);
        if(!Reading || Json->HasField(TEXT("wings")))Number(TEXT("wings"),Keep.WingMask,0,3);
        else Keep.WingMask=0; // Earlier format-1 mornings predate the galleries.
        if(!Reading || Json->HasField(TEXT("devices")))Number(TEXT("devices"),Keep.DeviceMask,0,15);
        else Keep.DeviceMask=0;
        // Legacy mornings always had the four worktops at their original
        // addresses. New checkpoints also distinguish owned from in-use.
        if(Reading && !Json->HasField(TEXT("workrooms")))
        {
            Keep.Shops=FWorkrooms{};
            for(int I=0;I<4;++I)if(Keep.OwnsKit(I+4))Keep.Shops.Put(I,I+4);
        }
        else
        {
            int LayoutVersion=1;
            Number(TEXT("workrooms"),LayoutVersion,1,1);
            for(int I=0;I<4;++I)
            {
                auto& Bay=Keep.Shops.Sites[I];
                Flag(*FString::Printf(TEXT("bay_%d_open"),I),Bay.Open);
                Number(FString::Printf(TEXT("bay_%d_bench"),I),Bay.Bench,-1,3);
                Number(FString::Printf(TEXT("bay_%d_device"),I),Bay.Machine,-1,3);
            }
        }
        if(!Valid || !Keep.Shops.Sound(Keep.DeviceMask))return false;
        Flag(TEXT("champion"),Champion);
        int Chests=0;
        for(int I=0;I<Count;++I)
        {
            int Room=int(Keep.Rooms[I].Preset());
            Number(FString::Printf(TEXT("room_%d"),I),Room,0,int(ERoom::Mixed));
            Keep.Rooms[I]=ERoom(Room);
            if((I==Gate)!=(Room==int(ERoom::Entry)) || (I==Dais)!=(Room==int(ERoom::Throne)))return false;
            if(Keep.Rooms[I]==ERoom::Treasure)++Chests;
        }
        // Optional addition to format 1. Older mornings keep the direct road.
        if(!Reading || Json->HasField(TEXT("court_doors")))
            Number(TEXT("court_doors"),Keep.Doors,0,Court::AllRows);
        else
        {
            Keep.Doors=Court::Spine;
            if(Court::Linear() && Keep.Route().Num()<2)
            {
                // Earlier saves with only a side path must not be overwritten.
                Keep.Doors=Court::AllRows;
            }
        }
        // Only the original twelve slots belong to the separate practice save.
        for(int I=0;I<=int(EItem::Coffer);++I)Number(FString::Printf(TEXT("hold_%d"),I),Keep.Goods[I]);
        if(!Valid || Chests+Keep.Qty(EItem::Coffer)>1 || Keep.Route().Num()<2)return false;
        for(int I=0;I<InnB::Count;++I)Number(FString::Printf(TEXT("stock_%d"),I),Bar.Qty[I]);
        Number(TEXT("fame"),Bar.Fame);
        Number(TEXT("revived"),Bar.Defeated,0,15);
        Number(TEXT("guest"),Bar.BonusGuest,0,1);
        Number(TEXT("closed"),Bar.ShutDays);
        Number(TEXT("slimes"),Bar.SlimeLevel,1,3);
        Number(TEXT("recipes"),Bar.RecipeBook,0,3);
        Flag(TEXT("baking"),Bar.Baking);
        Flag(TEXT("ready"),Bar.Ripe);
        if(Bar.Baking && Bar.Ripe)return false;
        for(int I=0;I<2;++I)
        {
            Number(FString::Printf(TEXT("fine_%d"),I),Bar.Fine[I],0,Bar.Qty[InnB::Greed+I]);
            Number(FString::Printf(TEXT("crop_%d"),I),Bar.Crop[I],-1,InnB::Count-1);
            if(Bar.Crop[I]!=-1 && Bar.Crop[I]!=InnB::Bloom && Bar.Crop[I]!=InnB::Wheat)return false;
        }
        auto& G=Bar.Guild;
        for(int I=0;I<4;++I)Number(FString::Printf(TEXT("fire_%d"),I),G.KnownFire[I],-1,Count-1);
        Number(TEXT("caution"),G.WaryMask,0,15);
        Number(TEXT("wins"),G.Wins);
        Number(TEXT("returns"),G.RichReturns);
        Number(TEXT("tastes"),G.Tastes);
        Number(TEXT("contracts"),G.Contracts);
        int Posts=G.Posts.Num();
        Number(TEXT("news"),Posts,0,28);
        if(!Valid)return false;
        if(Reading)G.Posts.SetNum(Posts);
        for(int I=0;I<Posts;++I)
        {
            auto& P=G.Posts[I];
            const FString Id=FString::Printf(TEXT("news_%d_"),I);
            Number(Id+TEXT("day"),P.Day,1,Bar.Day);
            Number(Id+TEXT("author"),P.Author,-1,3);
            Number(Id+TEXT("cell"),P.Path,-1,Count-1);
            Number(Id+TEXT("icon"),P.Art,-1,InnB::BadgeCount-1);
            if(Reading)
            {
                if(!Json->TryGetStringField(Id+TEXT("title"),P.Title) || P.Title.Len()>150 ||
                   !Json->TryGetStringField(Id+TEXT("text"),P.Body) || P.Body.Len()>350)return false;
            }
            else
            {
                Json->SetStringField(Id+TEXT("title"),P.Title);
                Json->SetStringField(Id+TEXT("text"),P.Body);
            }
        }
        return Valid;
    }
    static FString File(int Slot)
    {
        return FPaths::ProjectSavedDir()/TEXT("SaveGames")/FString::Printf(TEXT("GuildFusion.Morning%d.json"),Slot);
    }
    bool Read(int Slot)
    {
        const auto Path=File(Slot);
        int64 Bytes=IFileManager::Get().FileSize(*Path);
        if(Bytes<=0 || Bytes>256*1024)return false;
        Reading=true;
        FString Text;
        return FFileHelper::LoadFileToString(Text,*Path) &&
            FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Json) && Json.IsValid() &&
            Fields() && (Serial&1)==Slot;
    }
public:
    FState Keep;
    BShop Bar;
    int Speed=1,Serial=0;
    bool Champion=false;
    bool Latest()
    {
        bool Found=false;
        for(int I=0;I<2;++I)
        {
            FMorning Test;
            if(Test.Read(I) && (!Found || Test.Serial>Serial)){*this=MoveTemp(Test);Found=true;}
        }
        return Found;
    }
    bool Write()
    {
        if(Reading)return false;
        FMorning Previous;
        Serial=Previous.Latest()?Previous.Serial+1:1;
        if(!Fields())return false;
        const auto Path=File(Serial&1);
        const FString Pending=Path+TEXT(".tmp");
        FString Text;
        auto& Files=IFileManager::Get();
        if(!FJsonSerializer::Serialize(Json.ToSharedRef(),TJsonWriterFactory<>::Create(&Text)) ||
           !Files.MakeDirectory(*FPaths::GetPath(Path),true) ||
           !FFileHelper::SaveStringToFile(Text,*Pending,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) ||
           !Files.Move(*Path,*Pending,true))return false;
        FMorning Verify;
        return Verify.Read(Serial&1) && Verify.Serial==Serial && Verify.Keep==Keep && Verify.Bar.Day==Bar.Day;
    }
};
}
