// Portraits are direct captures of the production mesh and its game material.
// The game reads small PNGs once. The UI never renders another copy of the level.
using RavenStage=Art::FDiorama;
RavenCast::FPortraits Portraits;
static constexpr int GelPortrait=RavenCast::FPortraits::GelPortrait;
static FString PortraitName(int Id){return RavenCast::FPortraits::Name(Id);}
bool ReadPortraits()
{
    if(!Set.StoryCast)return true;
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
    // Allow the portrait source job to run when regenerating from scratch.
    if(FParse::Param(FCommandLine::Get(),TEXT("RavenPortraitSource")))return true;
#endif
    return Portraits.Load(Fusion()) && (!Fusion() || (Portraits.LoadLook(RavenStage::Scout) && Portraits.LoadLook(RavenStage::Overlord)));
}
int BadgeLook(int I)const
{
    if(!Set.StoryCast)return INDEX_NONE;
    if(I==InnB::Imp)return RavenCast::FPortraits::RosePortrait;
    if(I==InnB::Slime || I==InnB::BigSlime)return GelPortrait;
    if(I==InnB::Hostess)return RavenStage::Hostess;
    if(I==InnB::Demon)return RavenStage::Regent;
    if(I==InnB::FarmerFace)return Set.Dealer.Look;
    if(I==InnB::Pixie)return RavenStage::Lulu;
    if(I>=InnB::VisitorFace && I<=InnB::MercFace)return Set.GuestOutfit(S,I-InnB::VisitorFace);
    return INDEX_NONE;
}
