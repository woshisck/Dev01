#include "DungeonRTS/DungeonPlayerController.h"

#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "DungeonRTS/DungeonCameraPawn.h"
#include "DungeonRTS/DungeonGameMode.h"
#include "DungeonRTS/DungeonGridSubsystem.h"
#include "DungeonRTS/DungeonHUD.h"
#include "DungeonRTS/DungeonPresentationSubsystem.h"
#include "DungeonRTS/DungeonSimulationSubsystem.h"

static void DungeonPlayerController_SubmitResources(UDungeonSimulationSubsystem* SimSubsystem, int32 Stone, int32 Gold)
{
	if (!SimSubsystem || !SimSubsystem->IsRunning())
	{
		return;
	}

	FDungeonCommand Command;
	Command.Type = EDungeonCommandType::DebugAddResources;
	Command.Cell = FIntPoint(Stone, Gold);
	SimSubsystem->GetSimulation()->SubmitCommand(MoveTemp(Command));
}

ADungeonPlayerController::ADungeonPlayerController()
{
	bShowMouseCursor = true;
	DefaultMouseCursor = EMouseCursor::Default;
}

void ADungeonPlayerController::BeginPlay()
{
	Super::BeginPlay();

	FInputModeGameAndUI InputMode;
	// Edge scrolling needs the cursor to rest against the window border instead of leaving the viewport.
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::LockAlways);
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
	if (RoomKind != INDEX_NONE) return FDungeonSimulation::RoomTypes()[RoomKind].Name;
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
	case EDungeonInteractMode::BuildGate:
		return TEXT("Build gate (drag across a doorway)");
	case EDungeonInteractMode::BuildChest:
		return TEXT("Chest: click to place or add gold");
	case EDungeonInteractMode::RemoveStructure:
		return TEXT("Remove structure or chest");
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

FIntPoint ADungeonPlayerController::RoomMin() const
{
	FIntPoint Size = FDungeonSimulation::RoomTypes()[RoomKind].Size;
	if (bRoomRotated) Swap(Size.X, Size.Y);
	return HoverCell - FIntPoint(Size.X / 2, Size.Y / 2);
}

void ADungeonPlayerController::SelectRoom(int32 Kind)
{
	SetMode(EDungeonInteractMode::Select);
	bBoxSelecting = false;
	bRoomRotated = false;
	RoomTurn = 0;
	RoomKind = Kind;
}

void ADungeonPlayerController::SetMode(EDungeonInteractMode NewMode)
{
	RoomKind = INDEX_NONE;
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
	const auto* Sim = SimSubsystem->GetSimulation();
	auto* Presentation = GetPresentation();
	if (Presentation && Sim && !Sim->Layout.Rooms.IsEmpty())
	{
		const bool bClosed = Presentation->IsKeepClosed();
		const bool bFocus = WasInputKeyJustPressed(EKeys::F) || WasInputKeyJustPressed(EKeys::Home);
		const bool bBuild = bClosed && Sim->RoomTypes().ContainsByPredicate([this](const FDungeonRoomSpec& Spec)
		{
			return WasInputKeyJustPressed(FKey(FName(*FString::Chr(Spec.Key))));
		});
		const bool bToggle = WasInputKeyJustPressed(EKeys::F5);
		const bool bEnter = bClosed && (bFocus || bBuild || WasInputKeyJustPressed(EKeys::LeftMouseButton)
			|| WasInputKeyJustPressed(EKeys::MouseScrollUp) || WasInputKeyJustPressed(EKeys::F6));
		if (bToggle || bEnter)
		{
			Presentation->SetKeepClosed(!bClosed, *Sim);
			SetMode(EDungeonInteractMode::Select);
			bBoxSelecting = bRectDragging = false;
			if (bClosed)
			{
				if (auto* CastleCamera = Cast<ADungeonCameraPawn>(GetPawn()))
					CastleCamera->FrameKeep(GetGridSubsystem()->CellToWorld(Sim->Grid.ToPoint(Sim->Layout.RelicCell)), 0.f, false);
			}
			if (bToggle || WasInputKeyJustPressed(EKeys::LeftMouseButton) || WasInputKeyJustPressed(EKeys::MouseScrollUp)) return;
		}
		if (Presentation->IsKeepClosed())
		{
			if (WasInputKeyJustPressed(EKeys::SpaceBar) || WasInputKeyJustPressed(EKeys::Enter)) HandleKeys();
			return;
		}
	}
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
	if (ViewportX > 0 && !FParse::Param(FCommandLine::Get(), TEXT("RenderOffscreen"))
		&& !bBoxSelecting && !bRectDragging && GetMousePosition(MouseX, MouseY)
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

	// The cursor is not over the world while it is on the minimap.
	const ADungeonHUD* Hud = GetHUD<ADungeonHUD>();
	float MouseX = 0.f;
	float MouseY = 0.f;
	FVector MapPoint;
	if (Hud && GetMousePosition(MouseX, MouseY) && (Hud->RoomAt({MouseX,MouseY}) != INDEX_NONE ||
		Hud->MinimapToWorld(FVector2D(MouseX, MouseY), MapPoint)))
	{
		return;
	}

	// Over empty rock the cursor lands on the floor level of the branch last pointed at.
	const UDungeonSimulationSubsystem* SimSubsystem = GetSimSubsystem();
	const FDungeonSimulation* Sim = SimSubsystem ? SimSubsystem->GetSimulation() : nullptr;
	if (Sim && Sim->Layout.bCastleInterior)
	{
		UDungeonGridSubsystem* MutableGrid = GetWorld()->GetSubsystem<UDungeonGridSubsystem>();
		MutableGrid->SetBuildPlaneZ(MutableGrid->GetBaseZ() + Sim->LevelAt(HoverCell) * FDungeonSimulation::StairRise);
	}

	if (!DeprojectMousePositionToWorld(Origin, Direction)) return;
	// A higher deck must not intercept the cursor when extending a lower doorway.
	if (Sim && RoomKind != INDEX_NONE && !FMath::IsNearlyZero(Direction.Z))
	{
		const FIntPoint Size = Sim->RoomTypes()[RoomKind].Size;
		const FIntPoint Half = bRoomRotated ? FIntPoint(Size.Y/2,Size.X/2) : FIntPoint(Size.X/2,Size.Y/2);
		double Best = TNumericLimits<double>::Max();
		for (const auto& Door : Sim->Layout.OpenDoors)
		{
			const double T = (GridSubsystem->GetBaseZ() + Door.Level * Sim->StairRise - Origin.Z) / Direction.Z;
			if (T < 0 || !GridSubsystem->WorldToCell(Origin + Direction*T, Cell)) continue;
			FDungeonDoor Exit, Entry;
			if (!Sim->PlanDoors(RoomKind, Cell-Half, bRoomRotated, RoomTurn, Exit, Entry)
				|| Exit.Cell != Door.Cell + Door.Dir || Exit.Level != Door.Level) continue;
			const double Dist = (Cell-Exit.Cell).SizeSquared();
			if (Dist < Best)
			{
				Best = Dist;
				HoverCell = Cell;
				bHoverValid = true;
			}
		}
		if (bHoverValid) return;
	}
	if (GridSubsystem->RayToFloor(Origin, Direction, Hit) && GridSubsystem->WorldToCell(Hit, Cell))
	{
		HoverCell = Cell;
		bHoverValid = true;
	}
}

bool ADungeonPlayerController::GetUnitScreenRect(const FUnitHandle& Handle, FBox2D& OutRect) const
{
	const UDungeonSimulationSubsystem* SimSubsystem = GetSimSubsystem();
	const FDungeonSimulation* Sim = SimSubsystem ? SimSubsystem->GetSimulation() : nullptr;
	const UDungeonPresentationSubsystem* Presentation = GetPresentation();
	FVector Feet;
	if (!Sim || !Presentation || !Sim->Units.IsValid(Handle) || !Presentation->GetUnitRenderPosition(Handle, Feet))
	{
		return false;
	}

	// Project the whole visual box instead of one point, so tall units and units near the box edge behave as they look.
	const FDungeonUnitDefData* Def = Sim->GetDefinition(Sim->Units.Brain[Handle.Index].DefIndex);
	const float Height = Def ? Def->VisualSize.Z : 150.f;
	const float HalfWidth = FMath::Max(Sim->Units.Movement[Handle.Index].Radius, Def ? Def->VisualSize.X * 0.5f : 0.f);

	FBox2D Rect(ForceInit);
	for (int32 Corner = 0; Corner < 8; ++Corner)
	{
		const FVector Offset((Corner & 1) ? HalfWidth : -HalfWidth, (Corner & 2) ? HalfWidth : -HalfWidth, (Corner & 4) ? Height : 0.f);
		FVector2D Screen;
		if (!ProjectWorldLocationToScreen(Feet + Offset, Screen, false))
		{
			return false;
		}
		Rect += Screen;
	}

	// Far-away units would otherwise shrink to a few pixels and become impossible to click.
	const FVector2D Center = Rect.GetCenter();
	FVector2D Extent = Rect.GetExtent();
	Extent.X = FMath::Max(Extent.X, 11.0);
	Extent.Y = FMath::Max(Extent.Y, 15.0);
	OutRect = FBox2D(Center - Extent, Center + Extent);
	return true;
}

bool ADungeonPlayerController::PickUnitAtCursor(EDungeonFaction Faction, float PixelPadding, FUnitHandle& OutUnit) const
{
	const UDungeonSimulationSubsystem* SimSubsystem = GetSimSubsystem();
	const FDungeonSimulation* Sim = SimSubsystem ? SimSubsystem->GetSimulation() : nullptr;
	float MouseX = 0.f;
	float MouseY = 0.f;
	if (!Sim || !GetMousePosition(MouseX, MouseY))
	{
		return false;
	}

	const FVector2D Mouse(MouseX, MouseY);
	TArray<FUnitHandle> Candidates;
	Sim->CollectUnitsInRect(FVector2f(-1.0e9f, -1.0e9f), FVector2f(1.0e9f, 1.0e9f), Faction, Candidates);

	double BestDistanceSq = TNumericLimits<double>::Max();
	bool bFound = false;
	for (const FUnitHandle& Candidate : Candidates)
	{
		FBox2D Rect;
		if (Sim->Units.Brain[Candidate.Index].bDying || !GetUnitScreenRect(Candidate, Rect) || !Rect.ExpandBy(PixelPadding).IsInside(Mouse))
		{
			continue;
		}

		const double DistanceSq = FVector2D::DistSquared(Rect.GetCenter(), Mouse);
		if (DistanceSq < BestDistanceSq)
		{
			BestDistanceSq = DistanceSq;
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

	const FBox2D SelectionBox(MinCorner, MaxCorner);
	TArray<FUnitHandle> Candidates;
	Sim->CollectUnitsInRect(FVector2f(-1.0e9f, -1.0e9f), FVector2f(1.0e9f, 1.0e9f), EDungeonFaction::Monster, Candidates);
	for (const FUnitHandle& Candidate : Candidates)
	{
		FBox2D Rect;
		if (Sim->Units.Brain[Candidate.Index].bDying || !GetUnitScreenRect(Candidate, Rect))
		{
			continue;
		}

		// Only the middle of the body has to be inside the box: grazing a unit's edge should not select it,
		// but covering most of it should not be required either.
		const FVector2D Core = Rect.GetExtent() * 0.5;
		if (FBox2D(Rect.GetCenter() - Core, Rect.GetCenter() + Core).Intersect(SelectionBox))
		{
			Selection.AddUnique(Candidate);
		}
	}
}

void ADungeonPlayerController::SelectSameTypeOnScreen(int32 DefIndex)
{
	const UDungeonSimulationSubsystem* SimSubsystem = GetSimSubsystem();
	const FDungeonSimulation* Sim = SimSubsystem ? SimSubsystem->GetSimulation() : nullptr;
	if (!Sim)
	{
		return;
	}

	int32 ViewportX = 0;
	int32 ViewportY = 0;
	GetViewportSize(ViewportX, ViewportY);
	const FBox2D Viewport(FVector2D::ZeroVector, FVector2D(ViewportX, ViewportY));

	TArray<FUnitHandle> Candidates;
	Sim->CollectUnitsInRect(FVector2f(-1.0e9f, -1.0e9f), FVector2f(1.0e9f, 1.0e9f), EDungeonFaction::Monster, Candidates);
	for (const FUnitHandle& Candidate : Candidates)
	{
		const FUnitBrainData& Brain = Sim->Units.Brain[Candidate.Index];
		FBox2D Rect;
		if (Brain.DefIndex != DefIndex || Brain.bDying || !GetUnitScreenRect(Candidate, Rect) || !Viewport.IsInside(Rect.GetCenter()))
		{
			continue;
		}
		Selection.AddUnique(Candidate);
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

	const UDungeonGridSubsystem* GridSubsystem = GetGridSubsystem();
	if (bHoverValid && GridSubsystem)
	{
		FColor PingColor = FColor::Transparent;
		if (Type == EDungeonCommandType::Move)
		{
			PingColor = FColor::Green;
		}
		else if (Type == EDungeonCommandType::AttackMove)
		{
			PingColor = FColor(255, 90, 40);
		}
		else if (Type == EDungeonCommandType::Patrol)
		{
			PingColor = FColor::Cyan;
		}

		if (PingColor != FColor::Transparent)
		{
			AddGroundPing(GridSubsystem->CellToWorld(HoverCell, 6.f), SimSubsystem->GetSimulation()->Grid.GetCellSize() * 0.4f, PingColor);
		}
	}
}

void ADungeonPlayerController::DungeonSpawn(const FString& UnitID, int32 Count)
{
	UDungeonSimulationSubsystem* SimSubsystem = GetSimSubsystem();
	FDungeonSimulation* Sim = (SimSubsystem && SimSubsystem->IsRunning()) ? SimSubsystem->GetSimulation() : nullptr;
	if (!Sim)
	{
		return;
	}

	FIntPoint Origin = HoverCell;
	if (!bHoverValid)
	{
		if (Sim->Layout.LairCell == INDEX_NONE)
		{
			return;
		}
		Origin = Sim->Grid.ToPoint(Sim->Layout.LairCell);
	}

	// Fan a group out around the origin so units do not all start on one point.
	Count = FMath::Clamp(Count, 1, 30);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		FIntPoint Cell = Origin + FIntPoint(Index % 5 - 2, Index / 5);
		if (!Sim->Grid.IsInBounds(Cell))
		{
			Cell = Origin;
		}

		FDungeonCommand Command;
		Command.Type = EDungeonCommandType::DebugSpawn;
		Command.DefinitionID = FName(*UnitID);
		Command.Cell = Cell;
		Sim->SubmitCommand(MoveTemp(Command));
	}
}

void ADungeonPlayerController::DungeonSpawnGoblinWarrior(int32 Count)
{
	DungeonSpawn(TEXT("GoblinWarrior"), Count);
}

void ADungeonPlayerController::DungeonSpawnGoblinArcher(int32 Count)
{
	DungeonSpawn(TEXT("GoblinArcher"), Count);
}

void ADungeonPlayerController::DungeonSpawnKnight(int32 Count)
{
	DungeonSpawn(TEXT("Knight"), Count);
}

void ADungeonPlayerController::DungeonSpawnHumanArcher(int32 Count)
{
	DungeonSpawn(TEXT("HumanArcher"), Count);
}

void ADungeonPlayerController::DungeonAddStone(int32 Amount)
{
	DungeonPlayerController_SubmitResources(GetSimSubsystem(), Amount != 0 ? Amount : 500, 0);
}

void ADungeonPlayerController::DungeonAddGold(int32 Amount)
{
	DungeonPlayerController_SubmitResources(GetSimSubsystem(), 0, Amount != 0 ? Amount : 500);
}

void ADungeonPlayerController::DungeonAddResources(int32 Stone, int32 Gold)
{
	const bool bDefault = Stone == 0 && Gold == 0;
	DungeonPlayerController_SubmitResources(GetSimSubsystem(), bDefault ? 500 : Stone, bDefault ? 500 : Gold);
}

void ADungeonPlayerController::AddGroundPing(const FVector& Location, float Radius, const FColor& Color)
{
	FOrderPing& Ping = OrderPings.AddDefaulted_GetRef();
	Ping.Location = Location;
	Ping.Radius = Radius;
	Ping.Color = Color;
	Ping.StartTime = GetWorld()->GetRealTimeSeconds();
}

void ADungeonPlayerController::AddTargetPing(const FUnitHandle& Target, const FColor& Color)
{
	FOrderPing& Ping = OrderPings.AddDefaulted_GetRef();
	Ping.Target = Target;
	Ping.bFollowTarget = true;
	Ping.Color = Color;
	Ping.StartTime = GetWorld()->GetRealTimeSeconds();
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
		if (!Sim->Layout.Rooms.IsEmpty())
		{
			const auto Types = Sim->RoomTypes();
			for (int32 I = 0; I < Types.Num(); ++I)
			{
				if (WasInputKeyJustPressed(FKey(FName(*FString::Chr(Types[I].Key)))))
				{
					SelectRoom(I);
					return;
				}
			}
			if (RoomKind != INDEX_NONE && WasInputKeyJustPressed(EKeys::R))
			{
				bRoomRotated = !bRoomRotated;
				return;
			}
			if (RoomKind != INDEX_NONE && WasInputKeyJustPressed(EKeys::E))
			{
				RoomTurn = (RoomTurn + 1) % 3;
				return;
			}
		}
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
		else if (WasInputKeyJustPressed(EKeys::G))
		{
			SetMode(EDungeonInteractMode::BuildGate);
		}
		else if (WasInputKeyJustPressed(EKeys::B))
		{
			SetMode(EDungeonInteractMode::BuildChest);
		}
		else if (WasInputKeyJustPressed(EKeys::O) && bHoverValid)
		{
			FDungeonCommand Command;
			Command.Type = EDungeonCommandType::ToggleGate;
			Command.Cell = HoverCell;
			Sim->SubmitCommand(MoveTemp(Command));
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

	if (HandleMinimapMouse(Mouse))
	{
		return;
	}

	if (const ADungeonHUD* Hud = GetHUD<ADungeonHUD>())
	{
		const int32 Button = Hud->RoomAt(Mouse);
		if (Button != INDEX_NONE && WasInputKeyJustPressed(EKeys::LeftMouseButton))
		{
			SelectRoom(Button);
			return;
		}
	}
	if (RoomKind != INDEX_NONE)
	{
		if (WasInputKeyJustPressed(EKeys::RightMouseButton))
		{
			SetMode(EDungeonInteractMode::Select);
		}
		else if (bHoverValid && WasInputKeyJustPressed(EKeys::LeftMouseButton) &&
			Sim->BuildRoom(RoomKind, RoomMin(), bRoomRotated, RoomTurn) && !bShift)
		{
			SetMode(EDungeonInteractMode::Select);
		}
		return;
	}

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
				if (PickUnitAtCursor(EDungeonFaction::Monster, 6.f, Picked))
				{
					if (!bShift)
					{
						Selection.Reset();
					}
					Selection.AddUnique(Picked);

					// A second click on the same unit type within the window selects every one of that type on screen.
					static const double DoubleClickSeconds = 0.35;
					const double Now = GetWorld()->GetRealTimeSeconds();
					const int32 PickedDef = Sim->Units.Brain[Picked.Index].DefIndex;
					if (PickedDef == LastClickDefIndex && Now - LastClickTime <= DoubleClickSeconds)
					{
						SelectSameTypeOnScreen(PickedDef);
						LastClickDefIndex = INDEX_NONE;
					}
					else
					{
						LastClickDefIndex = PickedDef;
						LastClickTime = Now;
					}
				}
				else
				{
					LastClickDefIndex = INDEX_NONE;
					if (!bShift)
					{
						Selection.Reset();
					}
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
				case EDungeonInteractMode::BuildGate:
					Command.Type = EDungeonCommandType::BuildStructure;
					Command.Structure = EDungeonStructureType::Gate;
					break;
				case EDungeonInteractMode::BuildChest:
					Command.Type = EDungeonCommandType::BuildStructure;
					Command.Structure = EDungeonStructureType::Treasure;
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
			if (PickUnitAtCursor(EDungeonFaction::Adventurer, 6.f, Enemy))
			{
				FDungeonCommand Command;
				Command.Type = EDungeonCommandType::AttackTarget;
				Command.Units = Selection;
				Command.TargetUnit = Enemy;
				Command.bQueue = bShift;
				Sim->SubmitCommand(MoveTemp(Command));
				AddTargetPing(Enemy, FColor::Red);
			}
			else if (bHoverValid)
			{
				IssueUnitCommand(EDungeonCommandType::Move, bShift);
			}
		}
	}
}

bool ADungeonPlayerController::HandleMinimapMouse(const FVector2D& Mouse)
{
	const ADungeonHUD* Hud = GetHUD<ADungeonHUD>();
	FVector MapPoint;
	const bool bOverMinimap = Hud && Hud->MinimapToWorld(Mouse, MapPoint);

	// A selection or build drag that started in the world keeps working when it crosses the minimap.
	if (bBoxSelecting || bRectDragging)
	{
		return false;
	}

	if (bOverMinimap && WasInputKeyJustPressed(EKeys::LeftMouseButton))
	{
		bMinimapDragging = true;
	}
	if (bMinimapDragging)
	{
		ADungeonCameraPawn* CameraPawn = Cast<ADungeonCameraPawn>(GetPawn());
		if (bOverMinimap && CameraPawn)
		{
			CameraPawn->SetFocus(MapPoint);
		}
		bMinimapDragging = IsInputKeyDown(EKeys::LeftMouseButton);
		return true;
	}
	if (!bOverMinimap)
	{
		return false;
	}

	UDungeonSimulationSubsystem* SimSubsystem = GetSimSubsystem();
	if (WasInputKeyJustPressed(EKeys::RightMouseButton) && SimSubsystem && SimSubsystem->IsRunning())
	{
		if (Mode != EDungeonInteractMode::Select)
		{
			SetMode(EDungeonInteractMode::Select);
		}
		else if (Selection.Num() > 0)
		{
			FDungeonCommand Command;
			Command.Type = EDungeonCommandType::Move;
			Command.Units = Selection;
			Command.Cell = SimSubsystem->GetSimulation()->Grid.PosToCell(FVector2f(FVector2D(MapPoint)));
			Command.bQueue = IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift);
			SimSubsystem->GetSimulation()->SubmitCommand(MoveTemp(Command));
		}
	}
	return true;
}

static void DungeonPlayerController_DrawRing(const UWorld* World, const FVector& Center, float Radius, const FColor& Color, float Thickness)
{
	DrawDebugCircle(World, Center + FVector(0.0, 0.0, 6.0), Radius, 32, Color, false, -1.f, 0, Thickness, FVector(1.0, 0.0, 0.0), FVector(0.0, 1.0, 0.0), false);
}

void ADungeonPlayerController::DrawWorldFeedback()
{
	if (RoomKind != INDEX_NONE) return;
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
		else if (Mode == EDungeonInteractMode::BuildGate)
		{
			PreviewType = EDungeonStructureType::Gate;
		}
		else if (Mode == EDungeonInteractMode::BuildChest)
		{
			PreviewType = EDungeonStructureType::Treasure;
		}
		const bool bBuildMode = PreviewType != EDungeonStructureType::None;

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
					const FDungeonStructure* Existing = Sim->Structures.Find(Sim->Structures.FindAtCell(Sim->Grid, FIntPoint(X, Y)));
					const bool bTopUp = PreviewType == EDungeonStructureType::Treasure && Existing && Existing->Type == EDungeonStructureType::Treasure
						&& !Existing->bFixed && Existing->Value < Sim->Settings.TreasureMaxPerChest;
					Color = bTopUp || Sim->CanPlaceStructure(PreviewType, FIntPoint(X, Y), Reason) ? FColor::Green : FColor::Red;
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

	// Enemy under the cursor while units are selected: a right click would attack it.
	TSet<int32> AttackedSlots;
	if (Mode == EDungeonInteractMode::Select && Selection.Num() > 0 && !bBoxSelecting)
	{
		FUnitHandle HoveredEnemy;
		FVector EnemyPosition;
		if (PickUnitAtCursor(EDungeonFaction::Adventurer, 6.f, HoveredEnemy) && Presentation->GetUnitRenderPosition(HoveredEnemy, EnemyPosition))
		{
			DungeonPlayerController_DrawRing(World, EnemyPosition, Sim->Units.Movement[HoveredEnemy.Index].Radius * 1.5f, FColor(255, 110, 110), 3.f);
		}
	}

	// Click feedback.
	const float Now = World->GetRealTimeSeconds();
	for (int32 Index = OrderPings.Num() - 1; Index >= 0; --Index)
	{
		const FOrderPing& Ping = OrderPings[Index];
		const float Alpha = (Now - Ping.StartTime) / 0.55f;
		FVector Center = Ping.Location;
		float BaseRadius = Ping.Radius;
		if (Ping.bFollowTarget)
		{
			if (!Sim->Units.IsValid(Ping.Target) || !Presentation->GetUnitRenderPosition(Ping.Target, Center))
			{
				OrderPings.RemoveAtSwap(Index);
				continue;
			}
			BaseRadius = Sim->Units.Movement[Ping.Target.Index].Radius * 1.5f;
		}

		if (Alpha >= 1.f)
		{
			OrderPings.RemoveAtSwap(Index);
			continue;
		}

		// Ground pings expand outwards; a target ping closes in on the unit like a lock-on.
		const float Scale = Ping.bFollowTarget ? FMath::Lerp(2.4f, 1.f, Alpha) : FMath::Lerp(0.3f, 1.2f, Alpha);
		DungeonPlayerController_DrawRing(World, Center, BaseRadius * Scale, Ping.Color, 5.f);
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
		DungeonPlayerController_DrawRing(World, Position, Move.Radius * 1.4f, FColor::Green, 4.f);

		const FUnitBrainData& Brain = Sim->Units.Brain[Handle.Index];
		FVector TargetPosition;
		if (Brain.OrderType == EUnitOrderType::AttackTarget && Sim->Units.IsValid(Brain.OrderTarget)
			&& Presentation->GetUnitRenderPosition(Brain.OrderTarget, TargetPosition))
		{
			DrawDebugLine(World, Position + FVector(0.0, 0.0, 6.0), TargetPosition + FVector(0.0, 0.0, 6.0), FColor::Red, false, -1.f, 0, 2.f);

			bool bAlreadyRinged = false;
			AttackedSlots.Add(Brain.OrderTarget.Index, &bAlreadyRinged);
			if (!bAlreadyRinged)
			{
				DungeonPlayerController_DrawRing(World, TargetPosition, Sim->Units.Movement[Brain.OrderTarget.Index].Radius * 1.5f, FColor::Red, 5.f);
			}
		}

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
