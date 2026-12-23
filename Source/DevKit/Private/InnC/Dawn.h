#pragma once

namespace InnB
{
// Checkpoints represent the boundary before OpenDay resolves the overnight
// harvest, rest bonus and guest list. All transient actors and UI are rebuilt.
struct FDawnFile
{
    static FString Path()
    {
        FString Replay;
        const bool IsTest=FParse::Value(FCommandLine::Get(),TEXT("InnBQA="),Replay);
        return FPaths::ProjectSavedDir()/(IsTest?TEXT("InnBQA/DawnTest.json"):TEXT("FlowC/Dawn-v1.json"));
    }
    static bool Transfer(FRun& Run,const TSharedPtr<FJsonObject>& Doc,bool Reading)
    {
        bool Valid=true;
        auto Number=[&](const FString& Key,int& Value,int Min=0,int Max=10000000)
        {
            if(Reading)
            {
                if(!Doc->TryGetNumberField(Key,Value) || Value<Min || Value>Max)Valid=false;
            }
            else Doc->SetNumberField(Key,Value);
        };
        auto Bit=[&](const TCHAR* Key,bool& Value)
        {
            if(!Reading)Doc->SetBoolField(Key,Value);
            else if(!Doc->TryGetBoolField(Key,Value))Valid=false;
        };
        auto Words=[&](const FString& Key,FString& Value)
        {
            if(!Reading)Doc->SetStringField(Key,Value);
            else if(!Doc->TryGetStringField(Key,Value) || Value.Len()>256)Valid=false;
        };
        int Version=1;
        Number(TEXT("version"),Version,1,1);
        Number(TEXT("day"),Run.Day,1,100000);
        Number(TEXT("life"),Run.Life,1,FStock::MaxLife);
        Number(TEXT("fame"),Run.Fame);
        Number(TEXT("essence"),Run.Essence);
        Number(TEXT("slimeLevel"),Run.SlimeLevel,1,3);
        Number(TEXT("defeated"),Run.Defeated,0,15);
        Number(TEXT("guest"),Run.BonusGuest,0,1);
        Number(TEXT("closed"),Run.ShutDays);
        Number(TEXT("fire"),Run.FireSlot,-1,2);
        Number(TEXT("room"),Run.Blueprint,0,2);
        Number(TEXT("recipes"),Run.RecipeBook,0,3);
        Bit(TEXT("nursery"),Run.HasTrap);
        Bit(TEXT("formula"),Run.Formula);
        Bit(TEXT("baking"),Run.Baking);
        Bit(TEXT("ripe"),Run.Ripe);
        Bit(TEXT("upper"),Run.Foundry);
        Bit(TEXT("lower"),Run.Restored);
        for(int I=0;I<Count;++I)Number(FString::Printf(TEXT("item%d"),I),Run.Qty[I]);
        for(int I=0;I<2;++I)
        {
            Number(FString::Printf(TEXT("fine%d"),I),Run.Fine[I],0,Run.Qty[Greed+I]);
            Number(FString::Printf(TEXT("bed%d"),I),Run.Crop[I],-1,Wheat);
            if(Run.Crop[I]!=-1 && Run.Crop[I]!=Bloom && Run.Crop[I]!=Wheat)return false;
        }
        auto& G=Run.Guild;
        Number(TEXT("heat"),G.Heat,0,2);
        Number(TEXT("wins"),G.Wins);
        Number(TEXT("fooled"),G.Misled);
        Number(TEXT("treasure"),G.RichReturns);
        Number(TEXT("loaves"),G.Tastes);
        Number(TEXT("contracts"),G.Contracts);
        Number(TEXT("tip"),G.Published,-1,2);
        Number(TEXT("author"),G.Reporter,-1,3);
        Number(TEXT("suspicion"),G.WaryMask,0,15);
        for(int I=0;I<4;++I)
        {
            Number(FString::Printf(TEXT("memory%d"),I),G.KnownFire[I],-1,2);
            Number(FString::Printf(TEXT("path%d"),I),Run.Remember[I],-1,1);
        }
        int Lines=G.Posts.Num();
        Number(TEXT("posts"),Lines,0,28);
        if(!Valid || (G.Published<0)!=(G.Reporter<0) ||
            (Run.Day>1 && (!Run.HasTrap || !Run.Formula || !Run.Foundry || Run.FireSlot<0)) ||
            (Run.FireSlot==1 && (!Run.Restored || Run.Blueprint)))return false;
        if(Reading)G.Posts.SetNum(Lines);
        for(int I=0;I<Lines;++I)
        {
            auto& Post=G.Posts[I];
            const FString K=FString::Printf(TEXT("post%d."),I);
            Number(K+TEXT("date"),Post.Day,1,Run.Day);
            Number(K+TEXT("who"),Post.Author,-1,3);
            Number(K+TEXT("where"),Post.Path,-1,1);
            Number(K+TEXT("icon"),Post.Art,0,BadgeCount-1);
            Words(K+TEXT("title"),Post.Title);
            Words(K+TEXT("text"),Post.Body);
        }
        return Valid;
    }
    static bool Save(FRun& Run)
    {
        if(!Run.Chronicle)return false;
        auto Json=MakeShared<FJsonObject>();
        FString Text;
        if(!Transfer(Run,Json,false) || !FJsonSerializer::Serialize(Json,TJsonWriterFactory<>::Create(&Text)))return false;
        IFileManager& Files=IFileManager::Get();
        const auto File=Path(),Temp=File+TEXT(".tmp");
        if(!Files.MakeDirectory(*FPaths::GetPath(File),true) ||
           !FFileHelper::SaveStringToFile(Text,*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))return false;
        return Files.Move(*File,*Temp,true,false,false,true);
    }
    static bool Read(FRun& Destination)
    {
        if(!Destination.Chronicle)return false;
        const auto File=Path();
        const auto Bytes=IFileManager::Get().FileSize(*File);
        if(Bytes<2 || Bytes>131072)return false;
        TSharedPtr<FJsonObject> Json;
        FString Text;
        FRun Next;
        if(!FFileHelper::LoadFileToString(Text,*File) ||
            !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Json) ||
            !Json.IsValid() || !Transfer(Next,Json,true))return false;
        Next.OpenDay();
        Destination=MoveTemp(Next);
        return true;
    }
};
}
