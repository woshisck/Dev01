#include "Harbor/YogHarborSubsystem.h"

#include "Character/YogBuildPlayerController.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Input/DragAndDrop.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

namespace HarborLayout
{
    // The Lua response rebuilds the list on a cell change. Keep this operation
    // independent of the source button, which can disappear during the drag.
    class FPlacementDrag final : public FDragDropOperation
    {
    public:
        DRAG_DROP_OPERATOR_TYPE(FPlacementDrag,FDragDropOperation)

        TFunction<void(const FVector2f&,bool,bool)> Sample;
        FString Label;

        static TSharedRef<FPlacementDrag> Begin(const FString& Text, TFunction<void(const FVector2f&,bool,bool)> Callback)
        {
            auto Op=MakeShared<FPlacementDrag>();
            Op->Label=Text;
            Op->Sample=MoveTemp(Callback);
            Op->Construct();
            return Op;
        }
        virtual TSharedPtr<SWidget> GetDefaultDecorator() const override
        {
            return SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                .BorderBackgroundColor(FLinearColor(.01f,.045f,.055f,.91f)).Padding(FMargin(10,6))
                [SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular",14))
                    .ColorAndOpacity(FLinearColor(.46f,1.f,.87f)).Text(FText::FromString(Label))];
        }
        virtual void OnDragged(const FDragDropEvent& Event) override
        {
            FDragDropOperation::OnDragged(Event);
            Sample(Event.GetScreenSpacePosition(),false,false);
        }
        virtual void OnDrop(bool bHandled,const FPointerEvent& Event) override
        {
            Sample(Event.GetScreenSpacePosition(),true,Event.GetEffectingButton()!=EKeys::LeftMouseButton);
            FDragDropOperation::OnDrop(bHandled,Event);
        }
    };
}

// Absolute Slate coordinates include window offsets and monitor DPI. The root
// covers the viewport, so its normalised coordinates map to actual render pixels
// even in a docked editor, resized window or non-default UI scale.
bool UYogHarborSubsystem::LayoutCellAt(const FVector2f& At,FIntPoint& Cell) const
{
    if (!PC.IsValid() || !Root || !Body || CellSize<=0 || !GetWorld()->GetGameViewport()) return false;
    const FGeometry& View=Root->GetTickSpaceGeometry();
    const FVector2f Size=View.GetLocalSize();
    const FVector2f Local=View.AbsoluteToLocal(At);
    if (Local.X<0 || Local.Y<0 || Local.X>=Size.X || Local.Y>=Size.Y) return false;

    const FGeometry& PanelArea=Body->GetTickSpaceGeometry();
    const FVector2f InPanel=PanelArea.AbsoluteToLocal(At);
    const FVector2f Bounds=PanelArea.GetLocalSize();
    if (InPanel.X>=Bounds.X-LayoutWidth && InPanel.Y>=0 && InPanel.Y<Bounds.Y) return false;

    FVector2D Pixels;
    GetWorld()->GetGameViewport()->GetViewportSize(Pixels);
    FVector Ray,Dir;
    if (!PC->DeprojectScreenPositionToWorld(Local.X/Size.X*Pixels.X,Local.Y/Size.Y*Pixels.Y,Ray,Dir)
        || FMath::IsNearlyZero(Dir.Z)) return false;
    const double Depth=(Origin.Z-Ray.Z)/Dir.Z;
    if (Depth<0) return false;
    const FVector Grid=(Ray+Dir*Depth-Origin)/CellSize;
    Cell=FIntPoint(FMath::RoundToInt(Grid.X),FMath::RoundToInt(Grid.Y));
    return true;
}

FReply UYogHarborSubsystem::BeginLayoutDrag(const FString& Id,const FString& Label)
{
    const TWeakObjectPtr<UYogHarborSubsystem> Weak(this);
    auto Track=[Weak,Id,Last=TOptional<FIntPoint>()](const FVector2f& At,bool bReleased,bool bCancelled) mutable
    {
        if (!Weak.IsValid() || Weak->OpenPage!=TEXT("layout")) return;
        FIntPoint Cell;
        if (bCancelled || !Weak->LayoutCellAt(At,Cell))
        {
            if (bReleased && Last.IsSet()) Weak->Request(TEXT("layoutKey"),TEXT("cancel"));
            return;
        }
        if (Last.IsSet() && Last.GetValue()==Cell) return;
        Last=Cell;
        Weak->Request(TEXT("layoutDrag"),FString::Printf(TEXT("%s:%d:%d"),*Id,Cell.X,Cell.Y));
    };
    return FReply::Handled().BeginDragDrop(HarborLayout::FPlacementDrag::Begin(Label,MoveTemp(Track)));
}
