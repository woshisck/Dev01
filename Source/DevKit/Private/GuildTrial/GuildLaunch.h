#pragma once

#include "CoreMinimal.h"
#include "Misc/CommandLine.h"

// Both world subsystems must make the same choice, including direct Unreal
// launches that bypass the BAT shortcuts. Only explicit legacy replays or
// art practice sessions keep their original controller and profile.
namespace GuildLaunch
{
struct FEntry
{
    bool Requested=false;
    bool ReplayA=false,ReplayInn=false,ReplayStory=false;
    bool Merged=true;

    FEntry()
    {
        const TCHAR* Cmd=FCommandLine::Get();
        const bool A=FParse::Param(Cmd,TEXT("GuildTrial"));
        const bool Bar=FParse::Param(Cmd,TEXT("InnBTutorial")) || FParse::Param(Cmd,TEXT("InnCTutorial"));
        const bool Story=FParse::Param(Cmd,TEXT("GuildFlow01"));
        const bool Unified=FParse::Param(Cmd,TEXT("GuildFusion"));
        Requested=A || Bar || Story || Unified;

        FString Scenario,Other;
        ReplayStory=FParse::Value(Cmd,TEXT("Guild01QA="),Scenario) && !Scenario.StartsWith(TEXT("Journey"));
        ReplayInn=Bar && !Unified && !Story &&
            (FParse::Value(Cmd,TEXT("InnBQA="),Other) || FParse::Value(Cmd,TEXT("InnCQA="),Other));
        ReplayA=A && !ReplayInn && !Unified && !Story && FParse::Value(Cmd,TEXT("GuildQA="),Other);
        Merged=Unified || !(ReplayStory || ReplayA || ReplayInn ||
            FParse::Param(Cmd,TEXT("Guild01Original")) || FParse::Param(Cmd,TEXT("FrostgatePractice")) ||
            FParse::Param(Cmd,TEXT("MoonGallery")));
    }
};

inline const FEntry& Entry()
{
    static const FEntry Route;
    return Route;
}
}
