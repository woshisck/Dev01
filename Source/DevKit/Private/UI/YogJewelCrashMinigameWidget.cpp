#include "UI/YogJewelCrashMinigameWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/SizeBox.h"
#include "Fonts/SlateFontInfo.h"
#include "Layout/Clipping.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateBrush.h"

// Fixed popup layout, in widget-local units.
static constexpr float Jewel_PopupWidth = 600.f;
static constexpr float Jewel_PopupHeight = 400.f;
static constexpr float Jewel_BoardX = 24.f;
static constexpr float Jewel_BoardY = 24.f;
static constexpr float Jewel_CellSize = 44.f;
static constexpr float Jewel_PanelX = 410.f;

static constexpr float Jewel_SwapSeconds = 0.14f;
static constexpr float Jewel_ClearSeconds = 0.22f;
static constexpr float Jewel_FallCellsPerSecond = 10.f;
// Fraction of a cell the pointer must travel from the press point before the drag counts as a swap.
static constexpr float Jewel_DragThreshold = 0.45f;

static FLinearColor Jewel_TypeColor(int32 Type)
{
	static const FLinearColor Colors[UYogJewelCrashMinigameWidget::JewelTypeCount] =
	{
		FLinearColor(0.92f, 0.22f, 0.26f, 1.f),
		FLinearColor(0.30f, 0.85f, 0.35f, 1.f),
		FLinearColor(0.25f, 0.45f, 0.95f, 1.f),
		FLinearColor(0.95f, 0.85f, 0.20f, 1.f),
		FLinearColor(0.70f, 0.30f, 0.90f, 1.f),
		FLinearColor(0.20f, 0.85f, 0.95f, 1.f),
	};
	return Colors[FMath::Clamp(Type, 0, UYogJewelCrashMinigameWidget::JewelTypeCount - 1)];
}

static FVector2D Jewel_ToLocal(const FGeometry& Geometry, const FPointerEvent& MouseEvent)
{
	FVector2D Local = Geometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition());
	return Local;
}

void UYogJewelCrashMinigameWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// A WBP subclass arrives with its own root and is left alone.
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}

	USizeBox* Root = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("JewelRoot"));
	Root->SetWidthOverride(Jewel_PopupWidth);
	Root->SetHeightOverride(Jewel_PopupHeight);
	WidgetTree->RootWidget = Root;

	UBorder* Background = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("JewelBackground"));
	Background->SetBrushColor(FLinearColor(0.04f, 0.04f, 0.06f, 0.97f));
	Root->AddChild(Background);
}

void UYogJewelCrashMinigameWidget::BeginMinigame(AYogBuildingBase* InBuilding, APlayerCharacterBase* InPlayer)
{
	ResetGame();
	Super::BeginMinigame(InBuilding, InPlayer);
}

void UYogJewelCrashMinigameWidget::ResetGame()
{
	Board.Init(0, BoardSize * BoardSize);
	Marked.Init(false, BoardSize * BoardSize);
	FallOffset.Init(0.f, BoardSize * BoardSize);

	Score = 0;
	MovesLeft = MaxMoves;
	Combo = 0;
	PhaseTimer = 0.f;
	bWon = false;
	Phase = EPhase::Idle;
	SwapA = INDEX_NONE;
	SwapB = INDEX_NONE;
	DragIndex = INDEX_NONE;

	FillBoard();
}

void UYogJewelCrashMinigameWidget::FillBoard()
{
	// A fresh board must start with no ready-made lines and at least one possible move.
	for (int32 Attempt = 0; Attempt < 50; ++Attempt)
	{
		for (int32 Row = 0; Row < BoardSize; ++Row)
		{
			for (int32 Column = 0; Column < BoardSize; ++Column)
			{
				uint8 Type = 0;
				bool bFormsLine = true;
				while (bFormsLine)
				{
					Type = static_cast<uint8>(FMath::RandRange(1, JewelTypeCount));
					const int32 Index = ToIndex(Column, Row);
					bFormsLine = (Column >= 2 && Board[Index - 1] == Type && Board[Index - 2] == Type)
						|| (Row >= 2 && Board[Index - BoardSize] == Type && Board[Index - 2 * BoardSize] == Type);
				}
				Board[ToIndex(Column, Row)] = Type;
			}
		}

		if (HasAnyMove())
		{
			break;
		}
	}

	FallOffset.Init(0.f, BoardSize * BoardSize);
}

int32 UYogJewelCrashMinigameWidget::GetRunLength(int32 Column, int32 Row) const
{
	const uint8 Type = Board[ToIndex(Column, Row)];
	if (Type == 0)
	{
		return 0;
	}

	int32 Horizontal = 1;
	for (int32 C = Column - 1; C >= 0 && Board[ToIndex(C, Row)] == Type; --C)
	{
		++Horizontal;
	}
	for (int32 C = Column + 1; C < BoardSize && Board[ToIndex(C, Row)] == Type; ++C)
	{
		++Horizontal;
	}

	int32 Vertical = 1;
	for (int32 R = Row - 1; R >= 0 && Board[ToIndex(Column, R)] == Type; --R)
	{
		++Vertical;
	}
	for (int32 R = Row + 1; R < BoardSize && Board[ToIndex(Column, R)] == Type; ++R)
	{
		++Vertical;
	}

	return FMath::Max(Horizontal, Vertical);
}

int32 UYogJewelCrashMinigameWidget::CollectMatches()
{
	int32 Count = 0;
	for (int32 Row = 0; Row < BoardSize; ++Row)
	{
		for (int32 Column = 0; Column < BoardSize; ++Column)
		{
			const int32 Index = ToIndex(Column, Row);
			Marked[Index] = GetRunLength(Column, Row) >= 3;
			Count += Marked[Index] ? 1 : 0;
		}
	}
	return Count;
}

bool UYogJewelCrashMinigameWidget::HasAnyMove()
{
	for (int32 Row = 0; Row < BoardSize; ++Row)
	{
		for (int32 Column = 0; Column < BoardSize; ++Column)
		{
			const int32 Index = ToIndex(Column, Row);
			const int32 Neighbours[2] =
			{
				Column + 1 < BoardSize ? ToIndex(Column + 1, Row) : INDEX_NONE,
				Row + 1 < BoardSize ? ToIndex(Column, Row + 1) : INDEX_NONE,
			};
			for (const int32 Other : Neighbours)
			{
				if (Other == INDEX_NONE)
				{
					continue;
				}
				Board.Swap(Index, Other);
				const bool bMatch = GetRunLength(Column, Row) >= 3 || GetRunLength(Other % BoardSize, Other / BoardSize) >= 3;
				Board.Swap(Index, Other);
				if (bMatch)
				{
					return true;
				}
			}
		}
	}
	return false;
}

bool UYogJewelCrashMinigameWidget::AreNeighbours(int32 IndexA, int32 IndexB) const
{
	if (IndexA == INDEX_NONE || IndexB == INDEX_NONE)
	{
		return false;
	}
	const int32 DeltaColumn = FMath::Abs(IndexA % BoardSize - IndexB % BoardSize);
	const int32 DeltaRow = FMath::Abs(IndexA / BoardSize - IndexB / BoardSize);
	return DeltaColumn + DeltaRow == 1;
}

int32 UYogJewelCrashMinigameWidget::CellFromLocal(const FVector2D& Local) const
{
	const int32 Column = FMath::FloorToInt((Local.X - Jewel_BoardX) / Jewel_CellSize);
	const int32 Row = FMath::FloorToInt((Local.Y - Jewel_BoardY) / Jewel_CellSize);
	if (Column < 0 || Column >= BoardSize || Row < 0 || Row >= BoardSize)
	{
		return INDEX_NONE;
	}
	return ToIndex(Column, Row);
}

bool UYogJewelCrashMinigameWidget::TrySwap(int32 IndexA, int32 IndexB)
{
	if (Phase != EPhase::Idle || !AreNeighbours(IndexA, IndexB))
	{
		return false;
	}

	Board.Swap(IndexA, IndexB);
	SwapA = IndexA;
	SwapB = IndexB;
	Phase = EPhase::Swapping;
	PhaseTimer = Jewel_SwapSeconds;
	return true;
}

void UYogJewelCrashMinigameWidget::FinishSwap()
{
	if (CollectMatches() > 0)
	{
		if (MaxMoves > 0)
		{
			--MovesLeft;
		}
		Combo = 1;
		BeginClearing();
		return;
	}

	// No line: the board stays swapped while the bounce-back plays, then the values are restored.
	Phase = EPhase::Reverting;
	PhaseTimer = Jewel_SwapSeconds;
}

void UYogJewelCrashMinigameWidget::BeginClearing()
{
	Phase = EPhase::Clearing;
	PhaseTimer = Jewel_ClearSeconds;
}

void UYogJewelCrashMinigameWidget::ResolveClear()
{
	int32 Removed = 0;
	for (int32 Index = 0; Index < Board.Num(); ++Index)
	{
		if (Marked[Index])
		{
			Board[Index] = 0;
			Marked[Index] = false;
			++Removed;
		}
	}
	Score += Removed * ScorePerJewel * FMath::Max(Combo, 1);

	DropJewels();
	Phase = EPhase::Falling;
}

void UYogJewelCrashMinigameWidget::DropJewels()
{
	for (int32 Column = 0; Column < BoardSize; ++Column)
	{
		int32 WriteRow = BoardSize - 1;
		for (int32 Row = BoardSize - 1; Row >= 0; --Row)
		{
			const uint8 Type = Board[ToIndex(Column, Row)];
			if (Type == 0)
			{
				continue;
			}
			if (WriteRow != Row)
			{
				Board[ToIndex(Column, WriteRow)] = Type;
				Board[ToIndex(Column, Row)] = 0;
				FallOffset[ToIndex(Column, WriteRow)] = static_cast<float>(WriteRow - Row);
			}
			--WriteRow;
		}

		// New jewels enter from above the board, so they fall one extra cell per empty slot.
		const int32 EmptyCount = WriteRow + 1;
		for (int32 Row = 0; Row <= WriteRow; ++Row)
		{
			Board[ToIndex(Column, Row)] = static_cast<uint8>(FMath::RandRange(1, JewelTypeCount));
			FallOffset[ToIndex(Column, Row)] = static_cast<float>(EmptyCount);
		}
	}
}

void UYogJewelCrashMinigameWidget::AdvanceFall(float DeltaTime)
{
	bool bAnyFalling = false;
	for (float& Offset : FallOffset)
	{
		if (Offset > 0.f)
		{
			Offset = FMath::Max(0.f, Offset - Jewel_FallCellsPerSecond * DeltaTime);
			bAnyFalling |= Offset > 0.f;
		}
	}

	if (!bAnyFalling)
	{
		SettleBoard();
	}
}

void UYogJewelCrashMinigameWidget::SettleBoard()
{
	if (CollectMatches() > 0)
	{
		++Combo;
		BeginClearing();
		return;
	}

	Combo = 0;
	if (TargetScore > 0 && Score >= TargetScore)
	{
		BeginEnding(true);
		return;
	}
	if (MaxMoves > 0 && MovesLeft <= 0)
	{
		BeginEnding(false);
		return;
	}

	if (!HasAnyMove())
	{
		FillBoard();
	}
	Phase = EPhase::Idle;
}

void UYogJewelCrashMinigameWidget::BeginEnding(bool bInWon)
{
	bWon = bInWon;
	Phase = EPhase::Ending;
	PhaseTimer = EndScreenSeconds;
	DragIndex = INDEX_NONE;
}

void UYogJewelCrashMinigameWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (IsMinigameFinished() || Board.IsEmpty())
	{
		return;
	}

	const float DeltaTime = FMath::Min(InDeltaTime, 0.1f);

	switch (Phase)
	{
	case EPhase::Swapping:
		PhaseTimer -= DeltaTime;
		if (PhaseTimer <= 0.f)
		{
			FinishSwap();
		}
		break;
	case EPhase::Reverting:
		PhaseTimer -= DeltaTime;
		if (PhaseTimer <= 0.f)
		{
			Board.Swap(SwapA, SwapB);
			SwapA = INDEX_NONE;
			SwapB = INDEX_NONE;
			Phase = EPhase::Idle;
		}
		break;
	case EPhase::Clearing:
		PhaseTimer -= DeltaTime;
		if (PhaseTimer <= 0.f)
		{
			ResolveClear();
		}
		break;
	case EPhase::Falling:
		AdvanceFall(DeltaTime);
		break;
	case EPhase::Ending:
		PhaseTimer -= DeltaTime;
		if (PhaseTimer <= 0.f)
		{
			FinishMinigame(bWon, static_cast<float>(Score));
		}
		break;
	case EPhase::Idle:
	default:
		break;
	}

	Invalidate(EInvalidateWidgetReason::Paint);
}

FReply UYogJewelCrashMinigameWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() != EKeys::LeftMouseButton || Phase != EPhase::Idle || Board.IsEmpty())
	{
		return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	}

	const FVector2D Local = Jewel_ToLocal(InGeometry, InMouseEvent);
	DragIndex = CellFromLocal(Local);
	DragStart = Local;
	DragLocal = Local;

	// Capture so the release is still seen when the pointer leaves the popup mid-drag.
	return FReply::Handled().SetUserFocus(TakeWidget(), EFocusCause::Mouse).CaptureMouse(TakeWidget());
}

FReply UYogJewelCrashMinigameWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (DragIndex == INDEX_NONE)
	{
		return Super::NativeOnMouseMove(InGeometry, InMouseEvent);
	}

	DragLocal = Jewel_ToLocal(InGeometry, InMouseEvent);
	if (Phase != EPhase::Idle)
	{
		return FReply::Handled();
	}

	const FVector2D Delta = DragLocal - DragStart;
	if (FMath::Max(FMath::Abs(Delta.X), FMath::Abs(Delta.Y)) < Jewel_CellSize * Jewel_DragThreshold)
	{
		return FReply::Handled();
	}

	// One swap per drag: the dominant axis picks the neighbour.
	int32 Column = DragIndex % BoardSize;
	int32 Row = DragIndex / BoardSize;
	if (FMath::Abs(Delta.X) >= FMath::Abs(Delta.Y))
	{
		Column += Delta.X > 0.0 ? 1 : -1;
	}
	else
	{
		Row += Delta.Y > 0.0 ? 1 : -1;
	}

	if (Column >= 0 && Column < BoardSize && Row >= 0 && Row < BoardSize)
	{
		TrySwap(DragIndex, ToIndex(Column, Row));
	}
	DragIndex = INDEX_NONE;
	return FReply::Handled();
}

FReply UYogJewelCrashMinigameWidget::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
	{
		return Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
	}

	// Dropping on a neighbour also swaps, for a drag that never crossed the distance threshold.
	if (DragIndex != INDEX_NONE && Phase == EPhase::Idle)
	{
		const int32 DropIndex = CellFromLocal(Jewel_ToLocal(InGeometry, InMouseEvent));
		TrySwap(DragIndex, DropIndex);
	}
	DragIndex = INDEX_NONE;
	return FReply::Handled().ReleaseMouseCapture();
}

int32 UYogJewelCrashMinigameWidget::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
                                                FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle,
                                                bool bParentEnabled) const
{
	const int32 SuperLayer = Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);

	const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
	if (!WhiteBrush || Board.IsEmpty())
	{
		return SuperLayer;
	}

	int32 DrawLayer = SuperLayer + 1;

	auto PaintRect = [&](float X, float Y, float Width, float Height, const FLinearColor& Color)
	{
		FSlateDrawElement::MakeBox(OutDrawElements, DrawLayer,
			AllottedGeometry.ToPaintGeometry(FVector2f(Width, Height), FSlateLayoutTransform(FVector2f(X, Y))),
			WhiteBrush, ESlateDrawEffect::None, Color);
	};

	auto PaintText = [&](const FString& Text, float X, float Y, int32 Size, const FLinearColor& Color, const TCHAR* Typeface = TEXT("Regular"))
	{
		FSlateDrawElement::MakeText(OutDrawElements, DrawLayer,
			AllottedGeometry.ToPaintGeometry(FVector2f(Jewel_PopupWidth, Size * 2.f), FSlateLayoutTransform(FVector2f(X, Y))),
			Text, FCoreStyle::GetDefaultFontStyle(Typeface, Size), ESlateDrawEffect::None, Color);
	};

	auto PaintJewel = [&](float X, float Y, float Size, int32 Type, float Alpha)
	{
		FLinearColor Color = Jewel_TypeColor(Type);
		Color.A = Alpha;
		const FLinearColor Dark(Color.R * 0.55f, Color.G * 0.55f, Color.B * 0.55f, Alpha);
		const FLinearColor Light(FMath::Min(Color.R + 0.35f, 1.f), FMath::Min(Color.G + 0.35f, 1.f), FMath::Min(Color.B + 0.35f, 1.f), Alpha);
		const float Inset = Size * 0.1f;
		PaintRect(X + Inset, Y + Inset, Size - 2.f * Inset, Size - 2.f * Inset, Dark);
		PaintRect(X + Inset + 2.f, Y + Inset + 2.f, Size - 2.f * Inset - 4.f, Size - 2.f * Inset - 4.f, Color);
		PaintRect(X + Size * 0.28f, Y + Size * 0.24f, Size * 0.22f, Size * 0.16f, Light);
	};

	const float BoardPixels = BoardSize * Jewel_CellSize;

	// Board background, checker pattern and frame.
	PaintRect(Jewel_BoardX - 3.f, Jewel_BoardY - 3.f, BoardPixels + 6.f, BoardPixels + 6.f, FLinearColor(1.f, 1.f, 1.f, 0.35f));
	++DrawLayer;
	for (int32 Row = 0; Row < BoardSize; ++Row)
	{
		for (int32 Column = 0; Column < BoardSize; ++Column)
		{
			const float Shade = ((Row + Column) & 1) ? 0.03f : 0.06f;
			PaintRect(Jewel_BoardX + Column * Jewel_CellSize, Jewel_BoardY + Row * Jewel_CellSize,
				Jewel_CellSize, Jewel_CellSize, FLinearColor(Shade, Shade, Shade + 0.02f, 1.f));
		}
	}
	++DrawLayer;

	// Jewels. Clipped to the board so refills slide in from its top edge instead of over the frame.
	OutDrawElements.PushClip(FSlateClippingZone(AllottedGeometry.ToPaintGeometry(
		FVector2f(BoardPixels, BoardPixels), FSlateLayoutTransform(FVector2f(Jewel_BoardX, Jewel_BoardY)))));

	const float SwapProgress = FMath::Clamp(1.f - PhaseTimer / Jewel_SwapSeconds, 0.f, 1.f);
	const float ClearProgress = FMath::Clamp(1.f - PhaseTimer / Jewel_ClearSeconds, 0.f, 1.f);

	for (int32 Row = 0; Row < BoardSize; ++Row)
	{
		for (int32 Column = 0; Column < BoardSize; ++Column)
		{
			const int32 Index = ToIndex(Column, Row);
			const uint8 Cell = Board[Index];
			if (Cell == 0)
			{
				continue;
			}

			float X = Jewel_BoardX + Column * Jewel_CellSize;
			float Y = Jewel_BoardY + (Row - FallOffset[Index]) * Jewel_CellSize;
			float Size = Jewel_CellSize;
			float Alpha = 1.f;

			if ((Phase == EPhase::Swapping || Phase == EPhase::Reverting) && (Index == SwapA || Index == SwapB))
			{
				// The board is already swapped; a jewel starts at the other cell and slides home, and the
				// bounce-back runs the same slide in reverse.
				const int32 Other = Index == SwapA ? SwapB : SwapA;
				const float Remaining = Phase == EPhase::Swapping ? 1.f - SwapProgress : SwapProgress;
				X += ((Other % BoardSize) - Column) * Jewel_CellSize * Remaining;
				Y += ((Other / BoardSize) - Row) * Jewel_CellSize * Remaining;
			}
			else if (Phase == EPhase::Clearing && Marked[Index])
			{
				const float Shrink = Jewel_CellSize * 0.5f * ClearProgress;
				X += Shrink;
				Y += Shrink;
				Size -= 2.f * Shrink;
				Alpha = 1.f - ClearProgress * 0.6f;
			}
			else if (Index == DragIndex)
			{
				Alpha = 0.35f;
			}

			PaintJewel(X, Y, Size, Cell - 1, Alpha);
		}
	}
	++DrawLayer;
	OutDrawElements.PopClip();

	// Picked-up jewel follows the pointer, with a frame on its home cell.
	if (DragIndex != INDEX_NONE && Board.IsValidIndex(DragIndex) && Board[DragIndex] != 0)
	{
		const float HomeX = Jewel_BoardX + (DragIndex % BoardSize) * Jewel_CellSize;
		const float HomeY = Jewel_BoardY + (DragIndex / BoardSize) * Jewel_CellSize;
		const FLinearColor Frame(1.f, 1.f, 1.f, 0.9f);
		PaintRect(HomeX, HomeY, Jewel_CellSize, 2.f, Frame);
		PaintRect(HomeX, HomeY + Jewel_CellSize - 2.f, Jewel_CellSize, 2.f, Frame);
		PaintRect(HomeX, HomeY, 2.f, Jewel_CellSize, Frame);
		PaintRect(HomeX + Jewel_CellSize - 2.f, HomeY, 2.f, Jewel_CellSize, Frame);
		++DrawLayer;
		PaintJewel(static_cast<float>(DragLocal.X) - Jewel_CellSize * 0.5f, static_cast<float>(DragLocal.Y) - Jewel_CellSize * 0.5f,
			Jewel_CellSize, Board[DragIndex] - 1, 0.9f);
		++DrawLayer;
	}

	// Side panel.
	const FLinearColor TextColor(0.92f, 0.92f, 0.95f, 1.f);
	const FLinearColor DimColor(0.62f, 0.64f, 0.7f, 1.f);
	PaintText(TEXT("JEWEL CRASH"), Jewel_PanelX, 24.f, 20, FLinearColor(1.f, 0.82f, 0.3f, 1.f), TEXT("Bold"));
	PaintText(FString::Printf(TEXT("Score   %d"), Score), Jewel_PanelX, 70.f, 16, TextColor);
	if (TargetScore > 0)
	{
		PaintText(FString::Printf(TEXT("Target  %d"), TargetScore), Jewel_PanelX, 96.f, 16, TextColor);
		const float BarWidth = 160.f;
		const float Fill = FMath::Clamp(static_cast<float>(Score) / static_cast<float>(TargetScore), 0.f, 1.f);
		PaintRect(Jewel_PanelX, 126.f, BarWidth, 10.f, FLinearColor(0.01f, 0.01f, 0.02f, 1.f));
		++DrawLayer;
		PaintRect(Jewel_PanelX, 126.f, BarWidth * Fill, 10.f, FLinearColor(0.3f, 0.85f, 0.4f, 1.f));
		++DrawLayer;
	}
	if (MaxMoves > 0)
	{
		PaintText(FString::Printf(TEXT("Moves   %d"), MovesLeft), Jewel_PanelX, 152.f, 16, TextColor);
	}
	if (Combo > 1)
	{
		PaintText(FString::Printf(TEXT("COMBO x%d"), Combo), Jewel_PanelX, 190.f, 22, FLinearColor(1.f, 0.55f, 0.2f, 1.f), TEXT("Bold"));
	}

	PaintText(TEXT("Drag a jewel onto a"), Jewel_PanelX, 280.f, 13, DimColor);
	PaintText(TEXT("neighbour to swap them."), Jewel_PanelX, 300.f, 13, DimColor);
	PaintText(TEXT("Match 3 or more."), Jewel_PanelX, 320.f, 13, DimColor);
	PaintText(TEXT("Esc     quit"), Jewel_PanelX, 354.f, 13, DimColor);

	// Result banner over the board.
	if (Phase == EPhase::Ending)
	{
		PaintRect(Jewel_BoardX, Jewel_BoardY + BoardPixels * 0.5f - 45.f, BoardPixels, 90.f, FLinearColor(0.f, 0.f, 0.f, 0.82f));
		++DrawLayer;
		const FString Banner = bWon ? TEXT("COMPLETE!") : TEXT("OUT OF MOVES");
		PaintText(Banner, Jewel_BoardX + 70.f, Jewel_BoardY + BoardPixels * 0.5f - 30.f, 26,
			bWon ? FLinearColor(0.4f, 1.f, 0.5f, 1.f) : FLinearColor(1.f, 0.4f, 0.4f, 1.f), TEXT("Bold"));
		PaintText(FString::Printf(TEXT("Score %d"), Score), Jewel_BoardX + 120.f, Jewel_BoardY + BoardPixels * 0.5f + 8.f, 16, TextColor);
	}

	return DrawLayer;
}
