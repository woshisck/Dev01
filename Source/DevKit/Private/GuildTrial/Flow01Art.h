#pragma once
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Styling/SlateBrush.h"
#include "UObject/StrongObjectPtr.h"

namespace GuildFlow01
{
// UV windows preserve the original Feishu illustrations. All simulation and
// interaction are live in the TideLane world; only the book and map are full art.
enum EArtId : int32
{
    Front=Stock, Map=Front+6, Powder, Fighter, Wizard, Blob, BoxTab, BarTab, LootTab,
    Parchment, Strap, ArtCount
};
struct FArt
{
    TArray<TStrongObjectPtr<UTexture2D>> Images;
    FSlateBrush Icons[ArtCount];
    #include "GuildTrial/HandmadePaper.inl"
    bool Read(const FString& Name)
    {
        const FString Path=FPaths::ProjectContentDir()/TEXT("Slate/GuildFlow01")/(Name+TEXT(".png"));
        UTexture2D* Texture=FImageUtils::ImportFileAsTexture2D(Path);
        if(!Texture){UE_LOG(LogGuildTrial,Error,TEXT("GameFlow01 missing %s"),*Path);return false;}
        Images.Emplace(Texture);return true;
    }
    void UV(int Index,int X,int Y,int W,int H)
    {
        auto* Texture=Images.Last().Get();
        auto& Brush=Icons[Index];
        Brush.DrawAs=ESlateBrushDrawType::Image;
        Brush.ImageType=ESlateBrushImageType::FullColor;
        Brush.SetResourceObject(Texture);Brush.SetImageSize(FVector2f(W,H));
        const FVector2f Size(Texture->GetSizeX(),Texture->GetSizeY());
        Brush.SetUVRegion(FBox2f(FVector2f(X+.5,Y+.5)/Size,FVector2f(X+W-.5,Y+H-.5)/Size));
    }
    bool Load()
    {
        for(int I=0;I<6;++I)
        {
            if(!Read(FString::Printf(TEXT("Prologue%d"),I+1)))return false;
            UV(Front+I,18,17,1114,830);
        }
        if(!Read(TEXT("Map")))return false;
        UV(Map,9,9,940,634);
        if(!Read(TEXT("Ash")))return false;
        UV(Powder,71,69,882,884);
        if(!Read(TEXT("Knight")))return false;
        UV(Fighter,153,230,205,205);UV(Parchment,596,702,76,138);
        if(!Read(TEXT("Mage")))return false;
        UV(Wizard,153,230,205,205);
        if(!Read(TEXT("Slime")))return false;
        UV(Blob,245,309,340,341);
        if(!Read(TEXT("Fort")))return false;
        UV(BoxTab,155,168,118,100);
        UV(int(EItem::Slime),123,299,184,179);UV(int(EItem::Fire),332,299,183,179);
        UV(Strap,805,294,407,186);
        if(!Read(TEXT("Kitchen")))return false;
        UV(BarTab,439,165,129,103);
        for(int I=0;I<3;++I)UV(int(EItem::Ale)+I,123+208*I,299,183,178);
        if(!Read(TEXT("Loaf")))return false;
        UV(int(EItem::Stretch),331,299,183,178);
        if(!Read(TEXT("Chest")))return false;
        for(int I=0;I<3;++I)UV(int(EItem::Sword)+I,123+208*I,299,183,178);
        UV(LootTab,720,166,147,102);
        return Leaf.Press(540,604,8131) && Slip.Press(552,112,348);
    }
};
}
