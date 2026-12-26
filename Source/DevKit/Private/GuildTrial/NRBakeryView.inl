// In-engine side-by-side captures use the live bakery, its original lights, materials
// and post-process. Only the lens position and the presence of the workshop UI change.
// This tool is available only through the no-save practice launcher in an editor build.
struct FBakeryLook
{
    const TCHAR* Name;
    FVector Target;
    double Width, Tilt, Azimuth;
};
static TConstArrayView<FBakeryLook> BakeryLooks(bool bRecordLegacy=false)
{
    static const FBakeryLook Poses[]={
        {TEXT("Room"),{},0,0,0}, // the real, unmodified camera and UI
        {TEXT("Board"),{-451,-357,85},574,34,-11},
        {TEXT("Oven"),{-780,-421,197},814,26,-10},
        {TEXT("Mill"),{-313,-121,83},386,35,-19},
        {TEXT("Bread"),{-321,-515,129},232,37,-17},
        {TEXT("Tools"),{-384,-324,82},239,29,-24},
        {TEXT("Brick"),{-800,-384,191},257,20,22},
        {TEXT("Glaze"),{-488,-533,223},339,16,-9},
        {TEXT("Linen"),{-582,-305,107},238,38,20},
        {TEXT("Drawer"),{-370,-306,71},251,21,23},
        // Retain this R02 camera only when comparing archived exposures. The
        // wall sconce can fill its left third from the normal installed position.
        {TEXT("Vault"),{-799,-416,159},496,24,16}
    };
    return MakeArrayView(Poses,int32(UE_ARRAY_COUNT(Poses))-(bRecordLegacy?0:1));
}
bool BakeryCanStudy=false, BakerySequence=false;
int32 BakeryView=0, BakeryHold=0;
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
int32 BakeryKeyFrame=INDEX_NONE;
void CheckBakeryKeys()
{
    if(BakeryKeyFrame<0 || !Viewport.IsValid())return;
    // Use the game controller path, including key release. Only after the last
    // exposure in an unattended, disposable practice session.
    const FKey Check[]={EKeys::F6,EKeys::Right,EKeys::Left,EKeys::Home,EKeys::F6,EKeys::Escape};
    const int32 Expected[]={1,2,1,0,1,0};
    const int32 Slot=BakeryKeyFrame/9;
    const int32 Tick=BakeryKeyFrame%9;
    if(Tick==1 || Tick==3)KeyEvent(Check[Slot],Tick==1?IE_Pressed:IE_Released);
    if(Tick==8)
    {
        if(BakeryView!=Expected[Slot] || !HUD || (BakeryView==0)!=HUD->GetVisibility().IsVisible())
        {
            UE_LOG(LogGuildTrial,Error,TEXT("BAKERY_KEYS_FAIL step=%d expected=%d got=%d"),Slot,Expected[Slot],BakeryView);
            BakeryKeyFrame=INDEX_NONE;
            FPlatformMisc::RequestExit(false);
            return;
        }
        if(Slot+1==int32(UE_ARRAY_COUNT(Check)))
        {
            BakeryKeyFrame=INDEX_NONE;
            UE_LOG(LogGuildTrial,Display,TEXT("BAKERY_KEYS_PASS F6 Right Left Home F6 Escape"));
            FPlatformMisc::RequestExit(false);
            return;
        }
    }
    ++BakeryKeyFrame;
}
#endif
void ChangeBakeryView(int32 Index)
{
    BakeryView=Index;
    BakeryHold=0;
    Hits.Reset();
    if(HUD)HUD->SetVisibility(Index?EVisibility::Hidden:EVisibility::Visible);
    UE_LOG(LogGuildTrial,Display,TEXT("Bakery lens %d %s"),Index,BakeryLooks(BakerySequence)[Index].Name);
}
bool BakeryStudyKeys()
{
    if(!BakeryCanStudy || DragKit>=0)return false;
    if(BakerySequence)return true;
    const bool NextShot=PC->WasInputKeyJustPressed(EKeys::F6);
    if(!BakeryView && !NextShot)return false;
    if(!S.FitDetail || S.Data.Shops.Find(0)!=S.FitBay || !S.Data.Installed(0))return false;
    const int32 N=BakeryLooks().Num();
    if(PC->WasInputKeyJustPressed(EKeys::Home) || PC->WasInputKeyJustPressed(EKeys::Escape))
        ChangeBakeryView(0);
    else if(NextShot || PC->WasInputKeyJustPressed(EKeys::Right))
        ChangeBakeryView((BakeryView+1)%N);
    else if(PC->WasInputKeyJustPressed(EKeys::Left))
        ChangeBakeryView((BakeryView+N-1)%N);
    return true;
}
void BakeryStudyCamera(double Ratio)
{
    if(!BakeryCanStudy)return;
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
    CheckBakeryKeys();
#endif
    if(!BakerySequence && !BakeryView)return;
    if(!S.Fitting || !S.FitDetail || S.Data.Shops.Find(0)!=S.FitBay || !S.Data.Installed(0)
        || !Set.Worktops[0] || S.Modal() || Lesson)
    {
        if(BakeryView)ChangeBakeryView(0);
        return;
    }
    const auto Poses=BakeryLooks(BakerySequence);
    const auto& Pose=Poses[BakeryView];
    if(BakeryView)
    {
        const auto Basis=Set.Worktops[0]->GetComponentTransform();
        const auto Target=Basis.TransformPosition(Pose.Target);
        Boom->SetWorldRotation(FRotator(-Pose.Tilt,Pose.Azimuth*FMath::Sign(Basis.GetScale3D().X)-45.,0.));
        Boom->TargetArmLength=Pose.Width*Ratio/(2.*FMath::Tan(FMath::DegreesToRadians(.5*Lens->FieldOfView)));
        Boom->TargetOffset=Target-Pawn->GetActorLocation();
        if(HUD && HUD->GetVisibility()!=EVisibility::Hidden)HUD->SetVisibility(EVisibility::Hidden);
    }
    if(!BakerySequence || !HUD || FScreenshotRequest::IsScreenshotRequested())return;
    // Allow exposure, shadows and temporal history to settle after each cut.
    const int32 Settle=BakeryView?35:100;
    if(++BakeryHold==Settle)
    {
        const FString Folder=FPaths::ProjectSavedDir()/TEXT("BakeryPlates");
        IFileManager::Get().MakeDirectory(*Folder,true);
        const auto File=FPaths::ConvertRelativePathToFull(Folder/(FString(Pose.Name)+TEXT(".png")));
        FScreenshotRequest::RequestScreenshot(File,true,false);
        UE_LOG(LogGuildTrial,Display,TEXT("Bakery plate %s width=%.2f tilt=%.2f"),Pose.Name,Pose.Width,Pose.Tilt);
    }
    else if(BakeryHold==Settle+6)
    {
        if(BakeryView+1<Poses.Num())ChangeBakeryView(BakeryView+1);
        else
        {
            BakerySequence=false;
            UE_LOG(LogGuildTrial,Display,TEXT("BAKERY_PLATES_COMPLETE %d"),Poses.Num());
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
            if(FParse::Param(FCommandLine::Get(),TEXT("NRBKeyTest")))
            {
                ChangeBakeryView(0);
                BakeryKeyFrame=0;
                return;
            }
#endif
            FPlatformMisc::RequestExit(false);
        }
    }
}
