#include "UI/YogTetrisMinigameWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/SizeBox.h"
#include "Fonts/SlateFontInfo.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateBrush.h"

// Fixed popup layout, in widget-local units.
static constexpr float Tetris_PopupWidth = 600.f;
static constexpr float Tetris_PopupHeight = 400.f;
static constexpr float Tetris_CellSize = 20.f;
static constexpr float Tetris_PanelX = 220.f;
static constexpr float Tetris_PreviewCell = 16.f;

static constexpr int32 Tetris_TypeCount = 7;

// Cells of each tetromino in rotation 0, inside an N x N box. Order: I O T S Z J L.
static const FIntPoint Tetris_Shapes[Tetris_TypeCount][4] =
{
	{ FIntPoint(0, 1), FIntPoint(1, 1), FIntPoint(2, 1), FIntPoint(3, 1) },
	{ FIntPoint(0, 0), FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(1, 1) },
	{ FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(1, 1), FIntPoint(2, 1) },
	{ FIntPoint(1, 0), FIntPoint(2, 0), FIntPoint(0, 1), FIntPoint(1, 1) },
	{ FIntPoint(0, 0), FIntPoint(1, 0), FIntPoint(1, 1), FIntPoint(2, 1) },
	{ FIntPoint(0, 0), FIntPoint(0, 1), FIntPoint(1, 1), FIntPoint(2, 1) },
	{ FIntPoint(2, 0), FIntPoint(0, 1), FIntPoint(1, 1), FIntPoint(2, 1) },
};

static const int32 Tetris_BoxSize[Tetris_TypeCount] = { 4, 2, 3, 3, 3, 3, 3 };

static FLinearColor Tetris_TypeColor(int32 Type)
{
	static const FLinearColor Colors[Tetris_TypeCount] =
	{
		FLinearColor(0.20f, 0.85f, 0.95f, 1.f),
		FLinearColor(0.95f, 0.85f, 0.20f, 1.f),
		FLinearColor(0.70f, 0.30f, 0.90f, 1.f),
		FLinearColor(0.30f, 0.85f, 0.35f, 1.f),
		FLinearColor(0.90f, 0.25f, 0.25f, 1.f),
		FLinearColor(0.25f, 0.40f, 0.95f, 1.f),
		FLinearColor(0.95f, 0.60f, 0.20f, 1.f),
	};
	return Colors[FMath::Clamp(Type, 0, Tetris_TypeCount - 1)];
}

static void Tetris_GetCells(int32 Type, int32 Rotation, FIntPoint (&OutCells)[4])
{
	const int32 Box = Tetris_BoxSize[Type];
	for (int32 Index = 0; Index < 4; ++Index)
	{
		FIntPoint Cell = Tetris_Shapes[Type][Index];
		for (int32 Step = 0; Step < (Rotation & 3); ++Step)
		{
			Cell = FIntPoint(Box - 1 - Cell.Y, Cell.X);
		}
		OutCells[Index] = Cell;
	}
}

void UYogTetrisMinigameWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// A WBP subclass arrives with its own root and is left alone.
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}

	USizeBox* Root = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("TetrisRoot"));
	Root->SetWidthOverride(Tetris_PopupWidth);
	Root->SetHeightOverride(Tetris_PopupHeight);
	WidgetTree->RootWidget = Root;

	UBorder* Background = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("TetrisBackground"));
	Background->SetBrushColor(FLinearColor(0.04f, 0.04f, 0.06f, 0.97f));
	Root->AddChild(Background);
}

void UYogTetrisMinigameWidget::BeginMinigame(AYogBuildingBase* InBuilding, APlayerCharacterBase* InPlayer)
{
	ResetGame();
	Super::BeginMinigame(InBuilding, InPlayer);
}

void UYogTetrisMinigameWidget::ResetGame()
{
	Board.Init(0, BoardWidth * BoardHeight);
	Bag.Reset();
	Score = 0;
	LinesCleared = 0;
	DropTimer = 0.f;
	EndTimer = 0.f;
	bWon = false;
	Phase = EPhase::Playing;

	NextType = DrawFromBag();
	SpawnNextPiece();
}

int32 UYogTetrisMinigameWidget::DrawFromBag()
{
	if (Bag.IsEmpty())
	{
		for (int32 Type = 0; Type < Tetris_TypeCount; ++Type)
		{
			Bag.Add(static_cast<uint8>(Type));
		}
		for (int32 Index = Bag.Num() - 1; Index > 0; --Index)
		{
			Bag.Swap(Index, FMath::RandRange(0, Index));
		}
	}
	return Bag.Pop();
}

void UYogTetrisMinigameWidget::SpawnNextPiece()
{
	CurrentType = NextType;
	NextType = DrawFromBag();
	CurrentRotation = 0;
	CurrentX = (BoardWidth - Tetris_BoxSize[CurrentType]) / 2;
	CurrentY = 0;
	DropTimer = 0.f;

	if (!IsValidPosition(CurrentType, CurrentRotation, CurrentX, CurrentY))
	{
		BeginEnding(false);
	}
}

bool UYogTetrisMinigameWidget::IsValidPosition(int32 Type, int32 Rotation, int32 X, int32 Y) const
{
	FIntPoint Cells[4];
	Tetris_GetCells(Type, Rotation, Cells);
	for (const FIntPoint& Cell : Cells)
	{
		const int32 Column = X + Cell.X;
		const int32 Row = Y + Cell.Y;
		if (Column < 0 || Column >= BoardWidth || Row < 0 || Row >= BoardHeight)
		{
			return false;
		}
		if (Board[Row * BoardWidth + Column] != 0)
		{
			return false;
		}
	}
	return true;
}

bool UYogTetrisMinigameWidget::TryMove(int32 DeltaX, int32 DeltaY)
{
	if (!IsValidPosition(CurrentType, CurrentRotation, CurrentX + DeltaX, CurrentY + DeltaY))
	{
		return false;
	}
	CurrentX += DeltaX;
	CurrentY += DeltaY;
	return true;
}

bool UYogTetrisMinigameWidget::TryRotate(int32 Direction)
{
	const int32 NewRotation = (CurrentRotation + Direction + 4) & 3;
	static const int32 Kicks[] = { 0, -1, 1, -2, 2 };
	for (const int32 Kick : Kicks)
	{
		if (IsValidPosition(CurrentType, NewRotation, CurrentX + Kick, CurrentY))
		{
			CurrentRotation = NewRotation;
			CurrentX += Kick;
			return true;
		}
	}
	return false;
}

int32 UYogTetrisMinigameWidget::GetGhostY() const
{
	int32 GhostY = CurrentY;
	while (IsValidPosition(CurrentType, CurrentRotation, CurrentX, GhostY + 1))
	{
		++GhostY;
	}
	return GhostY;
}

void UYogTetrisMinigameWidget::HardDrop()
{
	const int32 GhostY = GetGhostY();
	Score += 2 * (GhostY - CurrentY);
	CurrentY = GhostY;
	LockPiece();
}

void UYogTetrisMinigameWidget::SoftDrop()
{
	if (TryMove(0, 1))
	{
		Score += 1;
		DropTimer = 0.f;
		return;
	}
	LockPiece();
}

void UYogTetrisMinigameWidget::LockPiece()
{
	FIntPoint Cells[4];
	Tetris_GetCells(CurrentType, CurrentRotation, Cells);
	for (const FIntPoint& Cell : Cells)
	{
		Board[(CurrentY + Cell.Y) * BoardWidth + (CurrentX + Cell.X)] = static_cast<uint8>(CurrentType + 1);
	}

	const int32 Cleared = ClearFullLines();
	if (Cleared > 0)
	{
		static const int32 LineScores[] = { 0, 100, 300, 500, 800 };
		Score += LineScores[FMath::Min(Cleared, 4)] * GetLevel();
		LinesCleared += Cleared;
	}

	if (TargetLines > 0 && LinesCleared >= TargetLines)
	{
		BeginEnding(true);
		return;
	}
	SpawnNextPiece();
}

int32 UYogTetrisMinigameWidget::ClearFullLines()
{
	int32 Cleared = 0;
	int32 WriteRow = BoardHeight - 1;
	for (int32 ReadRow = BoardHeight - 1; ReadRow >= 0; --ReadRow)
	{
		bool bFull = true;
		for (int32 Column = 0; Column < BoardWidth; ++Column)
		{
			if (Board[ReadRow * BoardWidth + Column] == 0)
			{
				bFull = false;
				break;
			}
		}
		if (bFull)
		{
			++Cleared;
			continue;
		}
		if (WriteRow != ReadRow)
		{
			for (int32 Column = 0; Column < BoardWidth; ++Column)
			{
				Board[WriteRow * BoardWidth + Column] = Board[ReadRow * BoardWidth + Column];
			}
		}
		--WriteRow;
	}
	for (int32 Row = WriteRow; Row >= 0; --Row)
	{
		for (int32 Column = 0; Column < BoardWidth; ++Column)
		{
			Board[Row * BoardWidth + Column] = 0;
		}
	}
	return Cleared;
}

void UYogTetrisMinigameWidget::BeginEnding(bool bInWon)
{
	Phase = EPhase::Ending;
	bWon = bInWon;
	EndTimer = EndScreenSeconds;
}

float UYogTetrisMinigameWidget::GetDropInterval() const
{
	const float Interval = StartDropInterval - (GetLevel() - 1) * DropIntervalPerLevel;
	return FMath::Clamp(Interval, MinDropInterval, FMath::Max(StartDropInterval, MinDropInterval));
}

void UYogTetrisMinigameWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (IsMinigameFinished() || Board.IsEmpty())
	{
		return;
	}

	// A hitch must not make the piece fall through the whole board in one frame.
	const float DeltaTime = FMath::Min(InDeltaTime, 0.1f);

	if (Phase == EPhase::Ending)
	{
		EndTimer -= DeltaTime;
		if (EndTimer <= 0.f)
		{
			FinishMinigame(bWon, static_cast<float>(Score));
		}
	}
	else
	{
		DropTimer += DeltaTime;
		const float Interval = GetDropInterval();
		while (Phase == EPhase::Playing && DropTimer >= Interval)
		{
			DropTimer -= Interval;
			if (!TryMove(0, 1))
			{
				LockPiece();
				break;
			}
		}
	}

	Invalidate(EInvalidateWidgetReason::Paint);
}

FReply UYogTetrisMinigameWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (Phase != EPhase::Playing || IsMinigameFinished())
	{
		return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
	}

	const FKey Key = InKeyEvent.GetKey();
	const bool bRepeat = InKeyEvent.IsRepeat();

	if (Key == EKeys::Left || Key == EKeys::A || Key == EKeys::Gamepad_DPad_Left)
	{
		TryMove(-1, 0);
	}
	else if (Key == EKeys::Right || Key == EKeys::D || Key == EKeys::Gamepad_DPad_Right)
	{
		TryMove(1, 0);
	}
	else if (Key == EKeys::Down || Key == EKeys::S || Key == EKeys::Gamepad_DPad_Down)
	{
		SoftDrop();
	}
	else if (Key == EKeys::Up || Key == EKeys::W || Key == EKeys::X || Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Gamepad_FaceButton_Bottom)
	{
		if (!bRepeat)
		{
			TryRotate(1);
		}
	}
	else if (Key == EKeys::Z || Key == EKeys::Gamepad_FaceButton_Left)
	{
		if (!bRepeat)
		{
			TryRotate(-1);
		}
	}
	else if (Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Top)
	{
		if (!bRepeat)
		{
			HardDrop();
		}
	}
	else
	{
		return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
	}

	Invalidate(EInvalidateWidgetReason::Paint);
	return FReply::Handled();
}

int32 UYogTetrisMinigameWidget::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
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
			AllottedGeometry.ToPaintGeometry(FVector2f(Tetris_PopupWidth, Size * 2.f), FSlateLayoutTransform(FVector2f(X, Y))),
			Text, FCoreStyle::GetDefaultFontStyle(Typeface, Size), ESlateDrawEffect::None, Color);
	};

	auto PaintBlock = [&](float X, float Y, float Size, const FLinearColor& Color)
	{
		PaintRect(X + 1.f, Y + 1.f, Size - 2.f, Size - 2.f, FLinearColor(Color.R * 0.6f, Color.G * 0.6f, Color.B * 0.6f, Color.A));
		PaintRect(X + 3.f, Y + 3.f, Size - 6.f, Size - 6.f, Color);
	};

	const float BoardPixelWidth = BoardWidth * Tetris_CellSize;
	const float BoardPixelHeight = BoardHeight * Tetris_CellSize;

	// Board background and grid.
	PaintRect(0.f, 0.f, BoardPixelWidth, BoardPixelHeight, FLinearColor(0.01f, 0.01f, 0.02f, 1.f));
	const FLinearColor GridColor(1.f, 1.f, 1.f, 0.05f);
	for (int32 Column = 1; Column < BoardWidth; ++Column)
	{
		PaintRect(Column * Tetris_CellSize, 0.f, 1.f, BoardPixelHeight, GridColor);
	}
	for (int32 Row = 1; Row < BoardHeight; ++Row)
	{
		PaintRect(0.f, Row * Tetris_CellSize, BoardPixelWidth, 1.f, GridColor);
	}
	PaintRect(BoardPixelWidth, 0.f, 2.f, BoardPixelHeight, FLinearColor(1.f, 1.f, 1.f, 0.35f));
	++DrawLayer;

	// Locked cells.
	for (int32 Row = 0; Row < BoardHeight; ++Row)
	{
		for (int32 Column = 0; Column < BoardWidth; ++Column)
		{
			const uint8 Cell = Board[Row * BoardWidth + Column];
			if (Cell != 0)
			{
				PaintBlock(Column * Tetris_CellSize, Row * Tetris_CellSize, Tetris_CellSize, Tetris_TypeColor(Cell - 1));
			}
		}
	}

	// Ghost and falling piece.
	if (Phase == EPhase::Playing)
	{
		FIntPoint Cells[4];
		Tetris_GetCells(CurrentType, CurrentRotation, Cells);
		const FLinearColor PieceColor = Tetris_TypeColor(CurrentType);
		const int32 GhostY = GetGhostY();
		for (const FIntPoint& Cell : Cells)
		{
			PaintRect((CurrentX + Cell.X) * Tetris_CellSize + 2.f, (GhostY + Cell.Y) * Tetris_CellSize + 2.f,
				Tetris_CellSize - 4.f, Tetris_CellSize - 4.f, FLinearColor(PieceColor.R, PieceColor.G, PieceColor.B, 0.25f));
		}
		++DrawLayer;
		for (const FIntPoint& Cell : Cells)
		{
			PaintBlock((CurrentX + Cell.X) * Tetris_CellSize, (CurrentY + Cell.Y) * Tetris_CellSize, Tetris_CellSize, PieceColor);
		}
	}
	++DrawLayer;

	// Side panel.
	const FLinearColor TextColor(0.92f, 0.92f, 0.95f, 1.f);
	const FLinearColor DimColor(0.62f, 0.64f, 0.7f, 1.f);
	PaintText(TEXT("KITCHEN TETRIS"), Tetris_PanelX, 14.f, 20, FLinearColor(1.f, 0.82f, 0.3f, 1.f), TEXT("Bold"));
	PaintText(FString::Printf(TEXT("Score   %d"), Score), Tetris_PanelX, 56.f, 16, TextColor);
	if (TargetLines > 0)
	{
		PaintText(FString::Printf(TEXT("Lines   %d / %d"), LinesCleared, TargetLines), Tetris_PanelX, 82.f, 16, TextColor);
	}
	else
	{
		PaintText(FString::Printf(TEXT("Lines   %d"), LinesCleared), Tetris_PanelX, 82.f, 16, TextColor);
	}
	PaintText(FString::Printf(TEXT("Level   %d"), GetLevel()), Tetris_PanelX, 108.f, 16, TextColor);

	PaintText(TEXT("NEXT"), Tetris_PanelX, 146.f, 14, DimColor);
	const float PreviewX = Tetris_PanelX;
	const float PreviewY = 168.f;
	const float PreviewArea = 4.f * Tetris_PreviewCell + 16.f;
	PaintRect(PreviewX, PreviewY, PreviewArea, PreviewArea, FLinearColor(0.01f, 0.01f, 0.02f, 1.f));
	++DrawLayer;
	{
		FIntPoint Cells[4];
		Tetris_GetCells(NextType, 0, Cells);
		FIntPoint Min(MAX_int32, MAX_int32);
		FIntPoint Max(MIN_int32, MIN_int32);
		for (const FIntPoint& Cell : Cells)
		{
			Min = FIntPoint(FMath::Min(Min.X, Cell.X), FMath::Min(Min.Y, Cell.Y));
			Max = FIntPoint(FMath::Max(Max.X, Cell.X), FMath::Max(Max.Y, Cell.Y));
		}
		const float PieceWidth = (Max.X - Min.X + 1) * Tetris_PreviewCell;
		const float PieceHeight = (Max.Y - Min.Y + 1) * Tetris_PreviewCell;
		const float OriginX = PreviewX + (PreviewArea - PieceWidth) * 0.5f;
		const float OriginY = PreviewY + (PreviewArea - PieceHeight) * 0.5f;
		for (const FIntPoint& Cell : Cells)
		{
			PaintBlock(OriginX + (Cell.X - Min.X) * Tetris_PreviewCell, OriginY + (Cell.Y - Min.Y) * Tetris_PreviewCell,
				Tetris_PreviewCell, Tetris_TypeColor(NextType));
		}
	}
	++DrawLayer;

	PaintText(TEXT("A / D   move"), Tetris_PanelX + 150.f, 150.f, 13, DimColor);
	PaintText(TEXT("W       rotate"), Tetris_PanelX + 150.f, 172.f, 13, DimColor);
	PaintText(TEXT("S       soft drop"), Tetris_PanelX + 150.f, 194.f, 13, DimColor);
	PaintText(TEXT("Space   hard drop"), Tetris_PanelX + 150.f, 216.f, 13, DimColor);
	PaintText(TEXT("Esc     quit"), Tetris_PanelX + 150.f, 238.f, 13, DimColor);

	// Result banner over the board.
	if (Phase == EPhase::Ending)
	{
		PaintRect(0.f, 150.f, BoardPixelWidth, 90.f, FLinearColor(0.f, 0.f, 0.f, 0.82f));
		++DrawLayer;
		const FString Banner = bWon ? TEXT("COMPLETE!") : TEXT("GAME OVER");
		PaintText(Banner, 28.f, 166.f, 26, bWon ? FLinearColor(0.4f, 1.f, 0.5f, 1.f) : FLinearColor(1.f, 0.4f, 0.4f, 1.f), TEXT("Bold"));
		PaintText(FString::Printf(TEXT("Score %d"), Score), 62.f, 204.f, 16, TextColor);
	}

	return DrawLayer;
}
