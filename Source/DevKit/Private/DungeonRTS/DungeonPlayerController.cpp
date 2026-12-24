#include "DungeonRTS/DungeonPlayerController.h"

#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "DungeonRTS/DungeonCameraPawn.h"
#include "DungeonRTS/DungeonGameMode.h"
#include "DungeonRTS/DungeonGridSubsystem.h"
#include "DungeonRTS/DungeonPresentationSubsystem.h"
#include "DungeonRTS/DungeonSimulationSubsystem.h"

ADungeonPlayerController::ADungeonPlayerController()
{
	bShowMouseCursor = true;
	DefaultMouseCursor = EMouseCursor::Default;
}

void ADungeonPlayerController::BeginPlay()
{
	Super::BeginPlay();

	FInputModeGameAndUI InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	InputMode.SetHideCursorDuringCapture(false);
	SetInputMode(InputMode);
}

UDungeonSimulationSubsystem* ADungeonPlayerController::GetSimSubsystem() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetSubsystem<UDungeonSimulationSubsystem>() : nullptr;
}

UDungeonGridSubsystem* ADungeonPlayerController::GetGridSubsystem() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetSubsystem<UDungeonGridSubsystem>() : nullptr;
}

UDungeonPresentationSubsystem* ADungeonPlayerController::GetPresentation() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetSubsystem<UDungeonPresentationSubsystem>() : nullptr;
}

FString ADungeonPlayerController::GetModeLabel() const
{
	switch (Mode)
	{
	case EDungeonInteractMode::Dig:
		return TEXT("Dig (drag an area)");
	case EDungeonInteractMode::BuildWall:
		return TEXT("Build wall (drag an area)");
	case EDungeonInteractMode::BuildReinforcedWall:
		return TEXT("Build reinforced wall");
	case EDungeonInteractMode::BuildTrap:
		return TEXT("Build trap");
	case EDungeonInteractMode::RemoveStructure:
		return TEXT("Remove wall or trap");
	case EDungeonInteractMode::CancelDesignation:
		return TEXT("Cancel designations");
	case EDungeonInteractMode::AttackMoveArmed:
		return TEXT("Attack-move: click a destination");
	case EDungeonInteractMode::PatrolArmed:
		return TEXT("Patrol: click the far point");
	default:
		return TEXT("Select");
	}
}

bool ADungeonPlayerController::GetBoxSelectRect(FVector2D& OutMin, FVector2D& OutMax) const
{
	if (!bBoxSelecting)
	{
		return false;
	}

	OutMin = FVector2D(FMath::Min(BoxStart.X, BoxCurrent.X), FMath::Min(BoxStart.Y, BoxCurrent.Y));
	OutMax = FVector2D(FMath::Max(BoxStart.X, BoxCurrent.X), FMath::Max(BoxStart.Y, BoxCurrent.Y));
	return (OutMax - OutMin).GetMax() >= 6.0;
}

void ADungeonPlayerController::SetMode(EDungeonInteractMode NewMode)
{
	Mode = NewMode;
	bRectDragging = false;
}

void ADungeonPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	UDungeonSimulationSubsystem* SimSubsystem = GetSimSubsystem();
	if (!SimSubsystem || !SimSubsystem->IsRunning())
	{
		return;
	}

	PruneSelection();
	UpdateCamera(DeltaTime);
	UpdateHover();
	HandleKeys();
	HandleMouse();
	DrawWorldFeedback();
}

void ADungeonPlayerController::PruneSelection()
{
	const UDungeonSimulationSubsystem* SimSubsystem = GetSimSubsystem();
	const FDungeonSimulation* Sim = SimSubsystem ? SimSubsystem->GetSimulation() : nullptr;
	if (!Sim)
	{
		return;
	}

	Selection.RemoveAll([Sim](const FUnitHandle& Handle)
	{
		return !Sim->Units.IsValid(Handle);
	});
}

void ADungeonPlayerController::UpdateCamera(float DeltaTime)
{
	ADungeonCameraPawn* CameraPawn = Cast<ADungeonCameraPawn>(GetPawn());
	if (!CameraPawn)
	{
		return;
	}

	FVector2D Direction = FVector2D::ZeroVector;
	if (IsInputKeyDown(EKeys::Right))
	{
		Direction.X += 1.0;
	}
	if (IsInputKeyDown(EKeys::Left))
	{
		Direction.X -= 1.0;
	}
	if (IsInputKeyDown(EKeys::Up))
	{
		Direction.Y += 1.0;
	}
	if (IsInputKeyDown(EKeys::Down))
	{
		Direction.Y -= 1.0;
	}

	int32 ViewportX = 0;
	int32 ViewportY = 0;
	GetViewportSize(ViewportX, ViewportY);
	float MouseX = 0.f;
	float MouseY = 0.f;
	const float EdgeMargin = 8.f;
	if (ViewportX > 0 && !bBoxSelecting && !bRectDragging && GetMousePosition(MouseX, MouseY)
		&& MouseX >= 0.f && MouseY >= 0.f && MouseX <= ViewportX && MouseY <= ViewportY)
	{
		if (MouseX <= EdgeMargin)
		{
			Direction.X -= 1.0;
		}
		else if (MouseX >= ViewportX - EdgeMargin)
		{
			Direction.X += 1.0;
		}
		if (MouseY <= EdgeMargin)
		{
			Direction.Y += 1.0;
		}
		else if (MouseY >= ViewportY - EdgeMargin)
		{
			Direction.Y -= 1.0;
		}
	}

	CameraPawn->ApplyPan(Direction.GetSafeNormal(), DeltaTime);

	if (WasInputKeyJustPressed(EKeys::MouseScrollUp))
	{
		CameraPawn->ApplyZoom(1.f);
	}
	if (WasInputKeyJustPressed(EKeys::MouseScrollDown))
	{
		CameraPawn->ApplyZoom(-1.f);
	}
}

void ADungeonPlayerController::UpdateHover()
{
	bHoverValid = false;

	const UDungeonGridSubsystem* GridSubsystem = GetGridSubsystem();
	if (!GridSubsystem)
	{
		return;
	}

	FVector Origin;
	FVector Direction;
	FVector Hit;
	FIntPoint Cell;
	if (DeprojectMousePositionToWorld(Origin, Direction) && GridSubsystem->RayToFloor(Origin, Direction, Hit) && GridSubsystem->WorldToCell(Hit, Cell))
	{
		HoverCell = Cell;
		bHoverValid = true;
	}
}

bool ADungeonPlayerController::UnitToScreen(const FUnitHandle& Handle, FVector2D& OutScreen) const
{
	const UDungeonPresentationSubsystem* Presentation = GetPresentation();
	FVector Position;
	if (!Presentation || !Presentation->GetUnitRenderPosition(Handle, Position))
	{
		return false;
	}

	// Aim at mid-body so clicks on a tall unit land on the unit, not the ground behind it.
	Position.Z += 75.0;
	return ProjectWorldLocationToScreen(Position, OutScreen, false);
}

bool ADungeonPlayerController::PickUnitAtCursor(EDungeonFaction Faction, float PixelRadius, FUnitHandle& OutUnit) const
{
	const UDungeonSimulationSubsystem* SimSubsystem = GetSimSubsystem();
	const FDungeonSimulation* Sim = SimSubsystem ? SimSubsystem->GetSimulation() : nullptr;
	float MouseX = 0.f;
	float MouseY = 0.f;
	if (!Sim || !GetMousePosition(MouseX, MouseY))
	{
		return false;
	}

	TArray<FUnitHandle> Candidates;
	Sim->CollectUnitsInRect(FVector2f(-1.0e9f, -1.0e9f), FVector2f(1.0e9f, 1.0e9f), Faction, Candidates);

	double BestDistance = PixelRadius;
	bool bFound = false;
	for (const FUnitHandle& Candidate : Candidates)
	{
		FVector2D Screen;
		if (!UnitToScreen(Candidate, Screen))
		{
			continue;
		}

		const double Distance = FVector2D::Distance(Screen, FVector2D(MouseX, MouseY));
		if (Distance <= BestDistance)
		{
			BestDistance = Distance;
			OutUnit = Candidate;
			bFound = true;
		}
	}
	return bFound;
}

void ADungeonPlayerController::SelectInBox(const FVector2D& MinCorner, const FVector2D& MaxCorner, bool bAdditive)
{
	const UDungeonSimulationSubsystem* SimSubsystem = GetSimSubsystem();
	const FDungeonSimulation* Sim = SimSubsystem ? SimSubsystem->GetSimulation() : nullptr;
	if (!Sim)
	{
		return;
	}

	if (!bAdditive)
	{
		Selection.Reset();
	}

	TArray<FUnitHandle> Candidates;
	Sim->CollectUnitsInRect(FVector2f(-1.0e9f, -1.0e9f), FVector2f(1.0e9f, 1.0e9f), EDungeonFaction::Monster, Candidates);
	for (const FUnitHandle& Candidate : Candidates)
	{
		FVector2D Screen;
		if (UnitToScreen(Candidate, Screen) && Screen.X >= MinCorner.X && Screen.X <= MaxCorner.X && Screen.Y >= MinCorner.Y && Screen.Y <= MaxCorner.Y)
		{
			Selection.AddUnique(Candidate);
		}
	}
}

void ADungeonPlayerController::IssueUnitCommand(EDungeonCommandType Type, bool bQueue)
{
	UDungeonSimulationSubsystem* SimSubsystem = GetSimSubsystem();
	if (!SimSubsystem || !SimSubsystem->IsRunning() || Selection.Num() == 0)
	{
		return;
	}

	FDungeonCommand Command;
	Command.Type = Type;
	Command.Units = Selection;
	Command.bQueue = bQueue;
	if (bHoverValid)
	{
		Command.Cell = HoverCell;
	}
	SimSubsystem->GetSimulation()->SubmitCommand(MoveTemp(Command));
}

void ADungeonPlayerController::FocusCameraOnNextHero()
{
	const UDungeonSimulationSubsystem* SimSubsystem = GetSimSubsystem();
	const FDungeonSimulation* Sim = SimSubsystem ? SimSubsystem->GetSimulation() : nullptr;
	const UDungeonPresentationSubsystem* Presentation = GetPresentation();
	ADungeonCameraPawn* CameraPawn = Cast<ADungeonCameraPawn>(GetPawn());
	if (!Sim || !Presentation || !CameraPawn)
	{
		return;
	}

	const int32 Capacity = Sim->Units.GetCapacity();
	for (int32 Offset = 1; Offset <= Capacity; ++Offset)
	{
		const int32 Slot = (LastFocusedHeroSlot + Offset) % Capacity;
		if (!Sim->Units.IsSlotActive(Slot) || Sim->Units.Brain[Slot].Faction != EDungeonFaction::Adventurer || Sim->Units.Brain[Slot].bDying)
		{
			continue;
		}

		FVector Position;
		if (!Presentation->GetUnitRenderPosition(Sim->Units.MakeHandle(Slot), Position))
		{
			continue;
		}

		CameraPawn->SetFocus(Position);
		LastFocusedHeroSlot = Slot;
		return;
	}
}

void ADungeonPlayerController::FocusCameraOnLair()
{
	const UDungeonSimulationSubsystem* SimSubsystem = GetSimSubsystem();
	const FDungeonSimulation* Sim = SimSubsystem ? SimSubsystem->GetSimulation() : nullptr;
	const UDungeonGridSubsystem* GridSubsystem = GetGridSubsystem();
	ADungeonCameraPawn* CameraPawn = Cast<ADungeonCameraPawn>(GetPawn());
	if (!Sim || !GridSubsystem || !CameraPawn || Sim->Layout.LairCell == INDEX_NONE)
	{
		return;
	}

	CameraPawn->SetFocus(GridSubsystem->CellToWorld(GridSubsystem->GetGrid().ToPoint(Sim->Layout.LairCell)));
}

void ADungeonPlayerController::HandleKeys()
{
	UDungeonSimulationSubsystem* SimSubsystem = GetSimSubsystem();
	FDungeonSimulation* Sim = SimSubsystem ? SimSubsystem->GetSimulation() : nullptr;
	if (!Sim)
	{
		return;
	}

	const bool bCtrl = IsInputKeyDown(EKeys::LeftControl) || IsInputKeyDown(EKeys::RightControl);
	const bool bShift = IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift);

	static const FKey DigitKeys[10] = { EKeys::Zero, EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine };
	for (int32 Index = 0; Index < 10; ++Index)
	{
		if (!WasInputKeyJustPressed(DigitKeys[Index]))
		{
			continue;
		}

		if (bCtrl)
		{
			ControlGroups[Index] = Selection;
		}
		else if (ControlGroups[Index].Num() > 0)
		{
			Selection = ControlGroups[Index];
			PruneSelection();
		}
	}

	if (WasInputKeyJustPressed(EKeys::Escape))
	{
		SetMode(EDungeonInteractMode::Select);
	}

	if (!bCtrl)
	{
		if (WasInputKeyJustPressed(EKeys::D))
		{
			SetMode(EDungeonInteractMode::Dig);
		}
		else if (WasInputKeyJustPressed(EKeys::W))
		{
			SetMode(EDungeonInteractMode::BuildWall);
		}
		else if (WasInputKeyJustPressed(EKeys::E))
		{
			SetMode(EDungeonInteractMode::BuildReinforcedWall);
		}
		else if (WasInputKeyJustPressed(EKeys::T))
		{
			SetMode(EDungeonInteractMode::BuildTrap);
		}
		else if (WasInputKeyJustPressed(EKeys::R))
		{
			SetMode(EDungeonInteractMode::RemoveStructure);
		}
		else if (WasInputKeyJustPressed(EKeys::C))
		{
			SetMode(EDungeonInteractMode::CancelDesignation);
		}
		else if (WasInputKeyJustPressed(EKeys::A) && Selection.Num() > 0)
		{
			SetMode(EDungeonInteractMode::AttackMoveArmed);
		}
		else if (WasInputKeyJustPressed(EKeys::P) && Selection.Num() > 0)
		{
			SetMode(EDungeonInteractMode::PatrolArmed);
		}
		else if (WasInputKeyJustPressed(EKeys::H))
		{
			IssueUnitCommand(EDungeonCommandType::HoldPosition, false);
		}
		else if (WasInputKeyJustPressed(EKeys::S))
		{
			IssueUnitCommand(EDungeonCommandType::Stop, false);
		}
		else if (WasInputKeyJustPressed(EKeys::X))
		{
			IssueUnitCommand(EDungeonCommandType::Retreat, bShift);
		}
	}

	const auto Recruit = [Sim](const TCHAR* UnitID)
	{
		FDungeonCommand Command;
		Command.Type = EDungeonCommandType::Recruit;
		Command.DefinitionID = FName(UnitID);
		Sim->SubmitCommand(MoveTemp(Command));
	};
	if (WasInputKeyJustPressed(EKeys::F1))
	{
		Recruit(TEXT("GoblinWarrior"));
	}
	if (WasInputKeyJustPressed(EKeys::F2))
	{
		Recruit(TEXT("GoblinArcher"));
	}
	if (WasInputKeyJustPressed(EKeys::F3))
	{
		Recruit(TEXT("Worker"));
	}

	// Battle test helpers.
	if (WasInputKeyJustPressed(EKeys::F5) && bHoverValid)
	{
		FDungeonCommand Command;
		Command.Type = EDungeonCommandType::DebugSpawn;
		Command.DefinitionID = bShift ? FName(TEXT("HumanArcher")) : FName(TEXT("Knight"));
		Command.Cell = HoverCell;
		Sim->SubmitCommand(MoveTemp(Command));
	}
	if (WasInputKeyJustPressed(EKeys::F6))
	{
		FDungeonCommand Command;
		Command.Type = EDungeonCommandType::DebugStartWave;
		Sim->SubmitCommand(MoveTemp(Command));
	}
	if (!bCtrl && WasInputKeyJustPressed(EKeys::F))
	{
		FocusCameraOnNextHero();
	}
	if (WasInputKeyJustPressed(EKeys::Home))
	{
		FocusCameraOnLair();
	}

	if (WasInputKeyJustPressed(EKeys::SpaceBar))
	{
		if (SimSubsystem->GetTimeScale() > 0.f)
		{
			PreviousTimeScale = SimSubsystem->GetTimeScale();
			SimSubsystem->SetTimeScale(0.f);
		}
		else
		{
			SimSubsystem->SetTimeScale(PreviousTimeScale);
		}
	}
	if (WasInputKeyJustPressed(EKeys::Tab))
	{
		const float Current = SimSubsystem->GetTimeScale();
		const float Next = Current < 1.5f ? 2.f : (Current < 2.5f ? 3.f : 1.f);
		SimSubsystem->SetTimeScale(Next);
		PreviousTimeScale = Next;
	}

	if (WasInputKeyJustPressed(EKeys::F10))
	{
		bDebugOverlay = !bDebugOverlay;
	}

	if (WasInputKeyJustPressed(EKeys::Enter) && (Sim->GameState == EDungeonGameState::Won || Sim->GameState == EDungeonGameState::Lost))
	{
		if (ADungeonGameMode* GameMode = GetWorld()->GetAuthGameMode<ADungeonGameMode>())
		{
			Selection.Reset();
			for (TArray<FUnitHandle>& Group : ControlGroups)
			{
				Group.Reset();
			}
			SetMode(EDungeonInteractMode::Select);
			GameMode->RestartDungeon();
		}
	}
}

void ADungeonPlayerController::HandleMouse()
{
	UDungeonSimulationSubsystem* SimSubsystem = GetSimSubsystem();
	FDungeonSimulation* Sim = SimSubsystem ? SimSubsystem->GetSimulation() : nullptr;
	float MouseX = 0.f;
	float MouseY = 0.f;
	if (!Sim || !GetMousePosition(MouseX, MouseY))
	{
		bBoxSelecting = false;
		return;
	}

	const FVector2D Mouse(MouseX, MouseY);
	const bool bShift = IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift);

	if (WasInputKeyJustPressed(EKeys::LeftMouseButton))
	{
		switch (Mode)
		{
		case EDungeonInteractMode::Select:
			bBoxSelecting = true;
			BoxStart = Mouse;
			BoxCurrent = Mouse;
			break;

		case EDungeonInteractMode::AttackMoveArmed:
			IssueUnitCommand(EDungeonCommandType::AttackMove, bShift);
			SetMode(EDungeonInteractMode::Select);
			break;

		case EDungeonInteractMode::PatrolArmed:
			IssueUnitCommand(EDungeonCommandType::Patrol, bShift);
			SetMode(EDungeonInteractMode::Select);
			break;

		default:
			if (bHoverValid)
			{
				bRectDragging = true;
				RectStart = HoverCell;
			}
			break;
		}
	}

	if (bBoxSelecting)
	{
		BoxCurrent = Mouse;
	}

	if (WasInputKeyJustReleased(EKeys::LeftMouseButton))
	{
		if (bBoxSelecting)
		{
			bBoxSelecting = false;
			FVector2D BoxMin;
			FVector2D BoxMax;
			const FVector2D Size = (BoxCurrent - BoxStart).GetAbs();
			if (Size.X < 6.0 && Size.Y < 6.0)
			{
				FUnitHandle Picked;
				if (PickUnitAtCursor(EDungeonFaction::Monster, 28.f, Picked))
				{
					if (!bShift)
					{
						Selection.Reset();
					}
					Selection.AddUnique(Picked);
				}
				else if (!bShift)
				{
					Selection.Reset();
				}
			}
			else
			{
				BoxMin = FVector2D(FMath::Min(BoxStart.X, BoxCurrent.X), FMath::Min(BoxStart.Y, BoxCurrent.Y));
				BoxMax = FVector2D(FMath::Max(BoxStart.X, BoxCurrent.X), FMath::Max(BoxStart.Y, BoxCurrent.Y));
				SelectInBox(BoxMin, BoxMax, bShift);
			}
		}
		else if (bRectDragging)
		{
			bRectDragging = false;
			if (bHoverValid)
			{
				FDungeonCommand Command;
				Command.Cell = RectStart;
				Command.CellB = HoverCell;
				switch (Mode)
				{
				case EDungeonInteractMode::Dig:
					Command.Type = EDungeonCommandType::Mine;
					break;
				case EDungeonInteractMode::BuildWall:
					Command.Type = EDungeonCommandType::BuildStructure;
					Command.Structure = EDungeonStructureType::Wall;
					break;
				case EDungeonInteractMode::BuildReinforcedWall:
					Command.Type = EDungeonCommandType::BuildStructure;
					Command.Structure = EDungeonStructureType::ReinforcedWall;
					break;
				case EDungeonInteractMode::BuildTrap:
					Command.Type = EDungeonCommandType::BuildStructure;
					Command.Structure = EDungeonStructureType::Trap;
					break;
				case EDungeonInteractMode::RemoveStructure:
					Command.Type = EDungeonCommandType::RemoveStructure;
					break;
				case EDungeonInteractMode::CancelDesignation:
					Command.Type = EDungeonCommandType::CancelDesignation;
					break;
				default:
					break;
				}
				if (Command.Type != EDungeonCommandType::None)
				{
					Sim->SubmitCommand(MoveTemp(Command));
				}
			}
		}
	}

	if (WasInputKeyJustPressed(EKeys::RightMouseButton))
	{
		if (Mode != EDungeonInteractMode::Select)
		{
			SetMode(EDungeonInteractMode::Select);
		}
		else if (Selection.Num() > 0)
		{
			FUnitHandle Enemy;
			if (PickUnitAtCursor(EDungeonFaction::Adventurer, 30.f, Enemy))
			{
				FDungeonCommand Command;
				Command.Type = EDungeonCommandType::AttackTarget;
				Command.Units = Selection;
				Command.TargetUnit = Enemy;
				Command.bQueue = bShift;
				Sim->SubmitCommand(MoveTemp(Command));
			}
			else if (bHoverValid)
			{
				IssueUnitCommand(EDungeonCommandType::Move, bShift);
			}
		}
	}
}

void ADungeonPlayerController::DrawWorldFeedback() const
{
	UWorld* World = GetWorld();
	UDungeonSimulationSubsystem* SimSubsystem = GetSimSubsystem();
	UDungeonGridSubsystem* GridSubsystem = GetGridSubsystem();
	const UDungeonPresentationSubsystem* Presentation = GetPresentation();
	FDungeonSimulation* Sim = SimSubsystem ? SimSubsystem->GetSimulation() : nullptr;
	if (!World || !Sim || !GridSubsystem || !Presentation)
	{
		return;
	}

	const float CellSize = Sim->Grid.GetCellSize();
	const FVector HalfExtent(CellSize * 0.5f, CellSize * 0.5f, 3.f);

	// Cursor cell and drag rectangle, coloured by whether the action would be accepted.
	if (bHoverValid)
	{
		const bool bBuildMode = Mode == EDungeonInteractMode::BuildWall || Mode == EDungeonInteractMode::BuildReinforcedWall || Mode == EDungeonInteractMode::BuildTrap;
		EDungeonStructureType PreviewType = EDungeonStructureType::None;
		if (Mode == EDungeonInteractMode::BuildWall)
		{
			PreviewType = EDungeonStructureType::Wall;
		}
		else if (Mode == EDungeonInteractMode::BuildReinforcedWall)
		{
			PreviewType = EDungeonStructureType::ReinforcedWall;
		}
		else if (Mode == EDungeonInteractMode::BuildTrap)
		{
			PreviewType = EDungeonStructureType::Trap;
		}

		const FIntPoint Min = bRectDragging ? FIntPoint(FMath::Min(RectStart.X, HoverCell.X), FMath::Min(RectStart.Y, HoverCell.Y)) : HoverCell;
		const FIntPoint Max = bRectDragging ? FIntPoint(FMath::Max(RectStart.X, HoverCell.X), FMath::Max(RectStart.Y, HoverCell.Y)) : HoverCell;
		const bool bShowPreview = Mode != EDungeonInteractMode::Select && Mode != EDungeonInteractMode::AttackMoveArmed && Mode != EDungeonInteractMode::PatrolArmed;

		int32 Drawn = 0;
		for (int32 Y = Min.Y; Y <= Max.Y && Drawn < 600; ++Y)
		{
			for (int32 X = Min.X; X <= Max.X && Drawn < 600; ++X, ++Drawn)
			{
				FColor Color = FColor::White;
				if (bBuildMode)
				{
					FString Reason;
					Color = Sim->CanPlaceStructure(PreviewType, FIntPoint(X, Y), Reason) ? FColor::Green : FColor::Red;
				}
				else if (Mode == EDungeonInteractMode::Dig)
				{
					const FDungeonGridCell* Cell = Sim->Grid.FindCell(FIntPoint(X, Y));
					Color = (Cell && Cell->HasFlag(EDungeonCellFlags::Diggable)) ? FColor::Orange : FColor::Red;
				}
				else if (!bShowPreview)
				{
					Color = FColor(180, 180, 180);
				}

				DrawDebugBox(World, GridSubsystem->CellToWorld(FIntPoint(X, Y), 4.f), HalfExtent, Color, false, -1.f, 0, 3.f);
			}
		}
	}

	// Selection rings and the orders of selected units.
	for (const FUnitHandle& Handle : Selection)
	{
		FVector Position;
		if (!Presentation->GetUnitRenderPosition(Handle, Position))
		{
			continue;
		}

		const FUnitMovementData& Move = Sim->Units.Movement[Handle.Index];
		DrawDebugCircle(World, Position + FVector(0.0, 0.0, 6.0), Move.Radius * 1.4f, 20, FColor::Green, false, -1.f, 0, 4.f, FVector(1.0, 0.0, 0.0), FVector(0.0, 1.0, 0.0), false);

		const FUnitBrainData& Brain = Sim->Units.Brain[Handle.Index];
		const bool bMovingOrder = Brain.OrderType == EUnitOrderType::Move || Brain.OrderType == EUnitOrderType::AttackMove
			|| Brain.OrderType == EUnitOrderType::Retreat || Brain.OrderType == EUnitOrderType::Patrol;
		if (bMovingOrder && Brain.OrderCell != INDEX_NONE)
		{
			const FVector Goal = GridSubsystem->CellToWorld(Sim->Grid.ToPoint(Brain.OrderCell), 6.f);
			DrawDebugLine(World, Position + FVector(0.0, 0.0, 6.0), Goal, FColor::Cyan, false, -1.f, 0, 2.f);
		}

		if (bDebugOverlay)
		{
			if (const FDungeonPath* Path = Sim->Navigation.GetPath(Sim->Units.Movement[Handle.Index].PathID))
			{
				FVector Previous = Position + FVector(0.0, 0.0, 10.0);
				for (int32 Step = Sim->Units.Movement[Handle.Index].PathStep; Step < Path->Steps.Num(); ++Step)
				{
					const FVector Next = GridSubsystem->CellToWorld(Sim->Grid.ToPoint(Path->Steps[Step].Cell), 10.f);
					DrawDebugLine(World, Previous, Next, Path->Steps[Step].Action == ENavigationAction::BreakWall ? FColor::Red : FColor::Yellow, false, -1.f, 0, 2.f);
					Previous = Next;
				}
			}
		}
	}

	if (bDebugOverlay && bHoverValid)
	{
		GridSubsystem->DrawDebugGrid(HoverCell, 8);
	}
}
