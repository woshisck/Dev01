#include "UI/YogFishingHudWidget.h"

#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

static UTextBlock* YogFishingHud_MakeText(UWidgetTree* Tree, const TCHAR* Name, int32 FontSize)
{
	UTextBlock* Text = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
	FSlateFontInfo Font = Text->GetFont();
	Font.Size = FontSize;
	Text->SetFont(Font);
	Text->SetShadowOffset(FVector2D(1.0, 1.0));
	Text->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.8f));
	Text->SetJustification(ETextJustify::Center);
	Text->SetVisibility(ESlateVisibility::Collapsed);
	return Text;
}

void UYogFishingHudWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	BuildFallbackLayout();

	if (HintText)
	{
		HintText->SetText(HintLabel);
		HintText->SetColorAndOpacity(FSlateColor(FLinearColor(0.6f, 0.9f, 1.f)));
		HintText->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (StatusText)
	{
		StatusText->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (ToastText)
	{
		ToastText->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (ToastIcon)
	{
		ToastIcon->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (CursorRing)
	{
		if (UMaterialInterface* Material = RingMaterial.LoadSynchronous())
		{
			CursorRing->SetBrushFromMaterial(Material);
		}
		CursorRing->SetDesiredSizeOverride(FVector2D(RingSize, RingSize));
		CursorRing->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UYogFishingHudWidget::BuildFallbackLayout()
{
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}

	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("FishingRoot"));
	WidgetTree->RootWidget = Root;

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("FishingColumn"));
	if (UCanvasPanelSlot* ColumnSlot = Root->AddChildToCanvas(Column))
	{
		ColumnSlot->SetAnchors(FAnchors(0.5f, 0.82f));
		ColumnSlot->SetAlignment(FVector2D(0.5, 0.5));
		ColumnSlot->SetAutoSize(true);
		ColumnSlot->SetPosition(FVector2D::ZeroVector);
	}

	HintText = YogFishingHud_MakeText(WidgetTree, TEXT("HintText"), 22);
	StatusText = YogFishingHud_MakeText(WidgetTree, TEXT("StatusText"), 36);
	ToastText = YogFishingHud_MakeText(WidgetTree, TEXT("ToastText"), 26);
	ToastIcon = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("ToastIcon"));
	ToastIcon->SetDesiredSizeOverride(FVector2D(40.0, 40.0));

	Column->AddChildToVerticalBox(HintText);
	Column->AddChildToVerticalBox(StatusText);

	UHorizontalBox* ToastRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("ToastRow"));
	if (UHorizontalBoxSlot* IconSlot = ToastRow->AddChildToHorizontalBox(ToastIcon))
	{
		IconSlot->SetVerticalAlignment(VAlign_Center);
		IconSlot->SetPadding(FMargin(0.f, 0.f, 8.f, 0.f));
	}
	if (UHorizontalBoxSlot* TextSlot = ToastRow->AddChildToHorizontalBox(ToastText))
	{
		TextSlot->SetVerticalAlignment(VAlign_Center);
	}
	if (UVerticalBoxSlot* RowSlot = Column->AddChildToVerticalBox(ToastRow))
	{
		RowSlot->SetHorizontalAlignment(HAlign_Center);
	}

	CursorRing = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("CursorRing"));
	if (UCanvasPanelSlot* RingSlot = Root->AddChildToCanvas(CursorRing))
	{
		RingSlot->SetAnchors(FAnchors(0.f, 0.f));
		RingSlot->SetAlignment(FVector2D(0.5, 0.5));
		RingSlot->SetSize(FVector2D(RingSize, RingSize));
	}
}

void UYogFishingHudWidget::SetHintVisible(bool bVisible)
{
	if (HintText)
	{
		HintText->SetVisibility(bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UYogFishingHudWidget::SetStatus(const FText& Text, FLinearColor Color)
{
	if (!StatusText)
	{
		return;
	}

	if (Text.IsEmpty())
	{
		StatusText->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}
	StatusText->SetText(Text);
	StatusText->SetColorAndOpacity(FSlateColor(Color));
	StatusText->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UYogFishingHudWidget::ShowToast(const FText& Text, FLinearColor Color, UTexture2D* Icon, float Duration)
{
	if (!ToastText)
	{
		return;
	}

	ToastText->SetText(Text);
	ToastColor = Color;
	ToastDuration = FMath::Max(Duration, 0.1f);
	ToastTimeLeft = ToastDuration;
	ToastText->SetColorAndOpacity(FSlateColor(Color));
	ToastText->SetVisibility(ESlateVisibility::HitTestInvisible);

	if (ToastIcon)
	{
		if (Icon)
		{
			ToastIcon->SetBrushFromTexture(Icon);
			ToastIcon->SetColorAndOpacity(FLinearColor::White);
			ToastIcon->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			ToastIcon->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

void UYogFishingHudWidget::SetCursorRing(bool bVisible, float Progress)
{
	bRingVisible = bVisible;
	if (!CursorRing)
	{
		return;
	}

	CursorRing->SetVisibility(bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (!bVisible)
	{
		return;
	}

	static const FName PercentParam(TEXT("Percent"));
	if (UMaterialInstanceDynamic* Material = CursorRing->GetDynamicMaterial())
	{
		Material->SetScalarParameterValue(PercentParam, FMath::Clamp(Progress, 0.f, 1.f));
	}
}

void UYogFishingHudWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (bRingVisible && CursorRing)
	{
		if (UCanvasPanelSlot* RingSlot = Cast<UCanvasPanelSlot>(CursorRing->Slot))
		{
			RingSlot->SetPosition(UWidgetLayoutLibrary::GetMousePositionOnViewport(this));
		}
	}

	if (ToastTimeLeft > 0.f && ToastText)
	{
		ToastTimeLeft -= InDeltaTime;
		if (ToastTimeLeft <= 0.f)
		{
			ToastText->SetVisibility(ESlateVisibility::Collapsed);
			if (ToastIcon)
			{
				ToastIcon->SetVisibility(ESlateVisibility::Collapsed);
			}
			return;
		}

		// Hold at full opacity, then fade over the last 40% of the time.
		const float Alpha = FMath::Clamp(ToastTimeLeft / (ToastDuration * 0.4f), 0.f, 1.f);
		FLinearColor Faded = ToastColor;
		Faded.A *= Alpha;
		ToastText->SetColorAndOpacity(FSlateColor(Faded));
		if (ToastIcon)
		{
			ToastIcon->SetColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, Alpha));
		}
	}
}
