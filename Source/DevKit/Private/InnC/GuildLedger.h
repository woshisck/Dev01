#pragma once

namespace InnB
{
// Part of the raid snapshot: news, reputation and room knowledge must be rolled
// back along with loot if this defence is retried.
struct FPlayPost
{
    int Day=0, Author=-1, Path=-1, Art=-1;
    FString Title,Body;
};
struct FGuildLedger
{
    int KnownFire[4]={-1,-1,-1,-1};
    int Heat=0, Wins=0, Misled=0, RichReturns=0, Tastes=0, Contracts=0;
    int Published=-1, Reporter=-1, WaryMask=0;
    TArray<FPlayPost> Posts;
    void Add(FPlayPost Post)
    {
        Posts.Insert(MoveTemp(Post),0);
        if(Posts.Num()>28)Posts.SetNum(28);
    }
};
}
