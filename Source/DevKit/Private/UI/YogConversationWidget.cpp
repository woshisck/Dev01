#include "UI/YogConversationWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Smuggling/YogConversationSubsystem.h"
#include "UI/YogUiClickProxy.h"

#define LOCTEXT_NAMESPACE "YogConversation"

void UYogConversationWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// Built here rather than in NativeConstruct: by then the slate widget has already been
	// generated from an empty WidgetTree. A WBP subclass arrives with its RootWidget and is left alone.
	BuildFallbackLayout();
}

void UYogConversationWidget::Advance()
{
	if (UYogConversationSubsystem* Conversation = UYogConversationSubsystem::GetConversationSubsystem(this))
	{
		Conversation->Advance();
	}
}

void UYogConversationWidget::Choose(int32 ChoiceIndex)
{
	if (UYogConversationSubsystem* Conversation = UYogConversationSubsystem::GetConversationSubsystem(this))
	{
		Conversation->Choose(ChoiceIndex);
	}
}

void UYogConversationWidget::EndConversation()
{
	if (UYogConversationSubsystem* Conversation = UYogConversationSubsystem::GetConversationSubsystem(this))
	{
		Conversation->EndConversation();
	}
}

void UYogConversationWidget::ShowNode(const FYogDialogueNode& Node)
{
	if (bFallbackLayout)
	{
		RebuildChoiceButtons(Node);
	}
	OnNodeShown(Node);
}

void UYogConversationWidget::SetCoveredByDemandBoard(bool bInCovered)
{
	bCoveredByBoard = bInCovered;
	if (bFallbackLayout)
	{
		SetVisibility((bHasChoices && !bCoveredByBoard) ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
	OnDemandBoardCover(bInCovered);
}

void UYogConversationWidget::BuildFallbackLayout()
{
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}

	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("ConversationRoot"));
	WidgetTree->RootWidget = Canvas;

	ChoiceBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("ChoiceBox"));
	if (UCanvasPanelSlot* BoxSlot = Canvas->AddChildToCanvas(ChoiceBox))
	{
		BoxSlot->SetAnchors(FAnchors(0.5f, 1.f));
		BoxSlot->SetAlignment(FVector2D(0.5f, 1.f));
		BoxSlot->SetPosition(FVector2D(0.f, -140.f));
		BoxSlot->SetAutoSize(true);
	}

	bFallbackLayout = true;
	SetVisibility(ESlateVisibility::Collapsed);
}

void UYogConversationWidget::RebuildChoiceButtons(const FYogDialogueNode& Node)
{
	if (!ChoiceBox || !WidgetTree)
	{
		return;
	}

	ChoiceBox->ClearChildren();
	ChoiceProxies.Reset();

	bHasChoices = !Node.Choices.IsEmpty();
	SetVisibility((bHasChoices && !bCoveredByBoard) ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);

	for (int32 Index = 0; Index < Node.Choices.Num(); ++Index)
	{
		UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Label->SetText(FText::Format(LOCTEXT("ChoiceLabel", "{0}. {1}"), FText::AsNumber(Index + 1), Node.Choices[Index].Text));
		Label->SetAutoWrapText(true);
		Label->SetWrapTextAt(520.f);

		UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
		Button->SetBackgroundColor(FLinearColor(0.04f, 0.04f, 0.07f, 0.92f));
		Button->SetContent(Label);

		UYogUiClickProxy* Proxy = NewObject<UYogUiClickProxy>(this);
		Proxy->Callback = [WeakThis = TWeakObjectPtr<UYogConversationWidget>(this), Index]()
		{
			if (UYogConversationWidget* Widget = WeakThis.Get())
			{
				Widget->Choose(Index);
			}
		};
		Button->OnClicked.AddDynamic(Proxy, &UYogUiClickProxy::HandleClicked);
		ChoiceProxies.Add(Proxy);

		if (UVerticalBoxSlot* RowSlot = ChoiceBox->AddChildToVerticalBox(Button))
		{
			RowSlot->SetPadding(FMargin(0.f, 3.f));
			RowSlot->SetHorizontalAlignment(HAlign_Fill);
		}
	}
}

#undef LOCTEXT_NAMESPACE
