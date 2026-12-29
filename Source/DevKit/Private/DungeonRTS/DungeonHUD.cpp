#include "DungeonRTS/DungeonHUD.h"

#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "DungeonRTS/DungeonGridSubsystem.h"
#include "DungeonRTS/DungeonPlayerController.h"
#include "DungeonRTS/DungeonPresentationSubsystem.h"
#include "DungeonRTS/DungeonSimulationSubsystem.h"

static const double DungeonLogLifetime = 7.0;
static const int32 DungeonMaxLogLines = 8;

void ADungeonHUD::BeginPlay()
{
	Super::BeginPlay();

	if (UDungeonSimulationSubsystem* SimSubsystem = GetWorld()->GetSubsystem<UDungeonSimulationSubsystem>())
	{
		EventHandle = SimSubsystem->OnDungeonEvent.AddUObject(this, &ADungeonHUD::HandleDungeonEvent);
	}
}

void ADungeonHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		if (UDungeonSimulationSubsystem* SimSubsystem = World->GetSubsystem<UDungeonSimulationSubsystem>())
		{
			SimSubsystem->OnDungeonEvent.Remove(EventHandle);
		}
	}
	Super::EndPlay(EndPlayReason);
}

void ADungeonHUD::AddLogLine(const FString& Text, const FLinearColor& Color)
{
	FLogLine Line;
	Line.Text = Text;
	Line.Color = Color;
	Line.Time = GetWorld()->GetTimeSeconds();
	LogLines.Add(Line);
	if (LogLines.Num() > DungeonMaxLogLines)
	{
		LogLines.RemoveAt(0);
	}
}

void ADungeonHUD::HandleDungeonEvent(const FDungeonEvent& Event)
{
	const UDungeonSimulationSubsystem* SimSubsystem = GetWorld()->GetSubsystem<UDungeonSimulationSubsystem>();
	const FDungeonSimulation* Sim = SimSubsystem ? SimSubsystem->GetSimulation() : nullptr;

	switch (Event.Type)
	{
	case EDungeonEventType::HeroSkill:
		AddLogLine(Event.Text, FLinearColor(1.f, 0.85f, 0.3f));
		break;
	case EDungeonEventType::WaveStarted:
		if (Sim && Sim->bLooterRaid)
		{
			AddLogLine(FString::Printf(TEXT("Raid %d: a hero looter has broken into the basement"), Event.Param), FLinearColor(1.f, 0.7f, 0.3f));
			break;
		}
		AddLogLine(FString::Printf(TEXT("Wave %d: %d adventurers are entering the dungeon"), Event.Param, FMath::RoundToInt(Event.Value)), FLinearColor(1.f, 0.7f, 0.3f));
		break;
	case EDungeonEventType::WaveCleared:
		AddLogLine(FString::Printf(TEXT("Wave %d cleared"), Event.Param), FLinearColor(0.5f, 1.f, 0.5f));
		break;
	case EDungeonEventType::CommandRejected:
		AddLogLine(Event.Text, FLinearColor(1.f, 0.4f, 0.4f));
		break;
	case EDungeonEventType::UnitLevelUp:
		if (Sim && Sim->Units.IsValid(Event.Unit))
		{
			const FMonsterCharacterRecord* Record = Sim->Characters.Find(Sim->Units.Brain[Event.Unit.Index].CharacterIndex);
			AddLogLine(FString::Printf(TEXT("%s reached level %d"), Record ? *Record->GivenName : TEXT("A monster"), Event.Param), FLinearColor(0.6f, 0.9f, 1.f));
		}
		break;
	case EDungeonEventType::UnitDied:
		if (Sim && Sim->GetDefinition(Event.Param) && Sim->GetDefinition(Event.Param)->Faction == EDungeonFaction::Monster)
		{
			AddLogLine(FString::Printf(TEXT("A %s has died"), *Sim->GetDefinition(Event.Param)->DisplayName), FLinearColor(1.f, 0.5f, 0.5f));
		}
		break;
	case EDungeonEventType::UnitEscaped:
		if (Event.Value > 0.f)
		{
			const FString Who = Sim && Sim->bLooterRaid
				? FString::Printf(TEXT("The hero escaped with %d gold (%d / %d lost)"), FMath::RoundToInt(Event.Value), Sim->LootEscaped, Sim->Settings.LooterGoldToLose)
				: FString::Printf(TEXT("A thief escaped with %d gold"), FMath::RoundToInt(Event.Value));
			AddLogLine(Who, FLinearColor(1.f, 0.6f, 0.2f));
		}
		break;
	case EDungeonEventType::LootStolen:
		AddLogLine(FString::Printf(TEXT("%d gold stolen from the treasury"), FMath::RoundToInt(Event.Value)), FLinearColor(1.f, 0.85f, 0.2f));
		break;
	case EDungeonEventType::TrapTriggered:
		AddLogLine(FString::Printf(TEXT("A trap hit %d adventurers"), Event.Param), FLinearColor(1.f, 0.5f, 0.3f));
		break;
	case EDungeonEventType::RelicDamaged:
		RelicAlertUntil = GetWorld()->GetTimeSeconds() + 2.0;
		break;
	case EDungeonEventType::StructureDestroyed:
		if (Event.Param == static_cast<int32>(EDungeonStructureType::Wall) || Event.Param == static_cast<int32>(EDungeonStructureType::ReinforcedWall)
			|| Event.Param == static_cast<int32>(EDungeonStructureType::Gate))
		{
			if (Event.Unit.Index != INDEX_NONE)
			{
				AddLogLine(TEXT("Invaders broke through your defences"), FLinearColor(1.f, 0.6f, 0.2f));
			}
		}
		break;
	case EDungeonEventType::GameWon:
		AddLogLine(TEXT("The relic is safe. You win."), FLinearColor(0.4f, 1.f, 0.4f));
		break;
	case EDungeonEventType::GameLost:
		AddLogLine(TEXT("The relic has been destroyed."), FLinearColor(1.f, 0.3f, 0.3f));
		break;
	default:
		break;
	}
}

void ADungeonHUD::DrawLabel(const FString& Text, float X, float Y, const FLinearColor& Color, float Scale)
{
	DrawText(Text, Color, X, Y, GEngine->GetMediumFont(), Scale, false);
}

void ADungeonHUD::DrawBar(float X, float Y, float Width, float Height, float Fraction, const FLinearColor& Fill)
{
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.75f), X - 1.f, Y - 1.f, Width + 2.f, Height + 2.f);
	DrawRect(Fill, X, Y, Width * FMath::Clamp(Fraction, 0.f, 1.f), Height);
}

void ADungeonHUD::DrawHUD()
{
	Super::DrawHUD();

	const UDungeonSimulationSubsystem* SimSubsystem = GetWorld()->GetSubsystem<UDungeonSimulationSubsystem>();
	const FDungeonSimulation* Sim = SimSubsystem ? SimSubsystem->GetSimulation() : nullptr;
	if (!Sim || !Canvas)
	{
		return;
	}

	DrawResourceBar(*Sim);
	DrawRelicBar(*Sim);
	DrawHealthBars(*Sim);
	DrawStructureLabels(*Sim);
	DrawHeroTracker(*Sim);
	DrawSelectionPanel(*Sim);
	DrawLog();
	RoomButtons.Reset();
	if (Sim->Layout.Rooms.IsEmpty()) DrawHelp();
	else if (Sim->GameState != EDungeonGameState::Lost && Sim->GameState != EDungeonGameState::Won) DrawRooms(*Sim);
	DrawMinimap(*Sim);
	if (Cast<ADungeonPlayerController>(GetOwningPlayerController()) && Cast<ADungeonPlayerController>(GetOwningPlayerController())->IsDebugOverlayEnabled())
	{
		DrawStats(*Sim);
	}
	DrawEndScreen(*Sim);

	if (const ADungeonPlayerController* Controller = Cast<ADungeonPlayerController>(GetOwningPlayerController()))
	{
		FVector2D BoxMin;
		FVector2D BoxMax;
		if (Controller->GetBoxSelectRect(BoxMin, BoxMax))
		{
			const FLinearColor Border(0.3f, 1.f, 0.3f, 1.f);
			DrawRect(FLinearColor(0.3f, 1.f, 0.3f, 0.12f), BoxMin.X, BoxMin.Y, BoxMax.X - BoxMin.X, BoxMax.Y - BoxMin.Y);
			DrawLine(BoxMin.X, BoxMin.Y, BoxMax.X, BoxMin.Y, Border);
			DrawLine(BoxMax.X, BoxMin.Y, BoxMax.X, BoxMax.Y, Border);
			DrawLine(BoxMax.X, BoxMax.Y, BoxMin.X, BoxMax.Y, Border);
			DrawLine(BoxMin.X, BoxMax.Y, BoxMin.X, BoxMin.Y, Border);
		}
	}
}

void ADungeonHUD::DrawResourceBar(const FDungeonSimulation& Sim)
{
	const UDungeonSimulationSubsystem* SimSubsystem = GetWorld()->GetSubsystem<UDungeonSimulationSubsystem>();
	const float Speed = SimSubsystem ? SimSubsystem->GetTimeScale() : 1.f;

	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), 8.f, 8.f, 460.f, 74.f);
	DrawLabel(FString::Printf(TEXT("Stone %d    Gold %d    Exposed %d"), Sim.GetStone(), Sim.GetGold(), Sim.GetExposedGold()), 16.f, 12.f, FLinearColor::White, 1.2f);

	FString WaveText;
	if (Sim.GameState == EDungeonGameState::Won)
	{
		WaveText = TEXT("Victory");
	}
	else if (Sim.GameState == EDungeonGameState::Lost)
	{
		WaveText = TEXT("Defeat");
	}
	else if (Sim.WaveNumber == 0 || Sim.WaveCountdown > 0.f)
	{
		WaveText = FString::Printf(TEXT("Wave %d of %d in %ds"), Sim.GetNextWaveNumber(), Sim.Settings.WavesToWin, FMath::CeilToInt(Sim.WaveCountdown));
	}
	else
	{
		WaveText = FString::Printf(TEXT("Wave %d of %d in progress"), Sim.WaveNumber, Sim.Settings.WavesToWin);
	}

	DrawLabel(WaveText, 16.f, 36.f, FLinearColor(1.f, 0.85f, 0.5f));

	const ADungeonPlayerController* Controller = Cast<ADungeonPlayerController>(GetOwningPlayerController());
	const FString SpeedText = Speed <= 0.f ? TEXT("PAUSED") : FString::Printf(TEXT("%.0fx"), Speed);
	DrawLabel(FString::Printf(TEXT("Mode: %s    Speed: %s"), Controller ? *Controller->GetModeLabel() : TEXT(""), *SpeedText), 16.f, 58.f, FLinearColor(0.7f, 0.9f, 1.f), 0.9f);
}

void ADungeonHUD::DrawRelicBar(const FDungeonSimulation& Sim)
{
	const FDungeonStructure* Relic = Sim.Structures.Find(Sim.Layout.RelicStructureID);
	const float Fraction = Relic && Relic->MaxHealth > 0.f ? Relic->Health / Relic->MaxHealth : 0.f;
	const float Width = 360.f;
	const float X = (Canvas->SizeX - Width) * 0.5f;

	const bool bAlert = GetWorld()->GetTimeSeconds() < RelicAlertUntil;
	DrawLabel(bAlert ? TEXT("RELIC UNDER ATTACK") : TEXT("Relic"), X, 8.f, bAlert ? FLinearColor(1.f, 0.3f, 0.3f) : FLinearColor(0.6f, 0.9f, 1.f));
	DrawBar(X, 30.f, Width, 14.f, Fraction, bAlert ? FLinearColor(1.f, 0.25f, 0.25f) : FLinearColor(0.2f, 0.8f, 1.f));
}

void ADungeonHUD::DrawHealthBars(const FDungeonSimulation& Sim)
{
	const ADungeonPlayerController* Controller = Cast<ADungeonPlayerController>(GetOwningPlayerController());
	const UDungeonPresentationSubsystem* Presentation = GetWorld()->GetSubsystem<UDungeonPresentationSubsystem>();
	if (!Controller || !Presentation)
	{
		return;
	}

	// Every unit gets a bar at all times: the beta test needs to see both sides without selecting anything first.
	for (int32 Slot = 0; Slot < Sim.Units.GetCapacity(); ++Slot)
	{
		if (!Sim.Units.IsSlotActive(Slot) || Sim.Units.Brain[Slot].bDying)
		{
			continue;
		}

		const FUnitCombatData& Combat = Sim.Units.Combat[Slot];
		const FUnitHandle Handle = Sim.Units.MakeHandle(Slot);

		FVector Position;
		if (!Presentation->GetUnitRenderPosition(Handle, Position))
		{
			continue;
		}

		const FDungeonUnitDefData* Def = Sim.GetDefinition(Sim.Units.Brain[Slot].DefIndex);
		Position.Z += Def ? Def->VisualSize.Z + 25.f : 175.f;

		FVector2D Screen;
		if (!Controller->ProjectWorldLocationToScreen(Position, Screen, false))
		{
			continue;
		}

		const bool bMonster = Sim.Units.Brain[Slot].Faction == EDungeonFaction::Monster;
		const bool bSelected = Controller->GetSelection().Contains(Handle);
		const float BarWidth = 56.f;
		const float BarHeight = 7.f;
		const FLinearColor Fill = bMonster ? FLinearColor(0.3f, 1.f, 0.3f) : FLinearColor(1.f, 0.3f, 0.25f);

		if (bSelected)
		{
			DrawRect(FLinearColor(1.f, 0.95f, 0.3f), Screen.X - BarWidth * 0.5f - 3.f, Screen.Y - 4.f, BarWidth + 6.f, BarHeight + 6.f);
		}
		DrawBar(Screen.X - BarWidth * 0.5f, Screen.Y, BarWidth, BarHeight, Combat.CurrentHealth / FMath::Max(1.f, Combat.MaxHealth), Fill);

		const FUnitBrainData& Brain = Sim.Units.Brain[Slot];
		const TCHAR* Skill = Brain.HealTime > 0.f ? TEXT("  [HEALING]") : Brain.ChargeTime > 0.f ? TEXT("  [CHARGE]")
			: Brain.ShieldTime > 0.f ? TEXT("  [SHIELD]") : TEXT("");
		const FString Label = FString::Printf(TEXT("%s %.0f/%.0f%s"), Def ? *Def->DisplayName : TEXT("?"), Combat.CurrentHealth, Combat.MaxHealth, Skill);
		float TextWidth = 0.f;
		float TextHeight = 0.f;
		GetTextSize(Label, TextWidth, TextHeight, GEngine->GetMediumFont(), 0.75f);
		DrawText(Label, bMonster ? FLinearColor(0.75f, 1.f, 0.75f) : FLinearColor(1.f, 0.7f, 0.65f),
			Screen.X - TextWidth * 0.5f, Screen.Y + BarHeight + 2.f, GEngine->GetMediumFont(), 0.75f, false);
	}
}

void ADungeonHUD::DrawStructureLabels(const FDungeonSimulation& Sim)
{
	const APlayerController* Controller = GetOwningPlayerController();
	const UDungeonGridSubsystem* GridSubsystem = GetWorld()->GetSubsystem<UDungeonGridSubsystem>();
	if (!Controller || !GridSubsystem)
	{
		return;
	}

	for (const FDungeonStructure& Structure : Sim.Structures.Structures)
	{
		const bool bChest = Structure.bActive && Structure.Type == EDungeonStructureType::Treasure;
		const bool bGate = Structure.bActive && Structure.IsGate();
		const bool bWall = Structure.bActive && Structure.IsWall();
		if (!bChest && !bGate && !bWall)
		{
			continue;
		}

		FVector2D Screen;
		if (!Controller->ProjectWorldLocationToScreen(GridSubsystem->CellToWorld(Structure.Cell, 90.f), Screen, false))
		{
			continue;
		}

		if ((bWall || bGate) && Structure.MaxHealth > 0.f)
		{
			const float BarWidth = 44.f;
			DrawBar(Screen.X - BarWidth * 0.5f, Screen.Y - 9.f, BarWidth, 5.f, Structure.Health / Structure.MaxHealth, FLinearColor(0.9f, 0.75f, 0.3f));
		}

		// Numbers only appear on damaged walls, so a long intact wall stays readable.
		if (bWall && Structure.Health >= Structure.MaxHealth)
		{
			continue;
		}

		FString Text;
		if (bChest)
		{
			Text = FString::Printf(TEXT("%d g"), Structure.Value);
		}
		else if (bWall)
		{
			Text = FString::Printf(TEXT("%.0f/%.0f"), Structure.Health, Structure.MaxHealth);
		}
		else if (Structure.bOpen != Structure.bWantsOpen)
		{
			Text = Structure.bWantsOpen ? TEXT("Opening") : TEXT("Closing");
		}
		else
		{
			Text = FString::Printf(TEXT("%s %.0f/%.0f"), Structure.bOpen ? TEXT("Open") : TEXT("Shut"), Structure.Health, Structure.MaxHealth);
		}
		DrawLabel(Text, Screen.X - 20.f, Screen.Y, bChest ? FLinearColor(1.f, 0.85f, 0.2f) : FLinearColor(0.8f, 0.85f, 0.9f), 0.75f);
	}
}

bool ADungeonHUD::MinimapToWorld(const FVector2D& Screen, FVector& OutWorld) const
{
	if (!MinimapRect.bIsValid || MinimapScale <= 0.0 || !MinimapRect.IsInside(Screen))
	{
		return false;
	}

	// The camera looks along +Y, so both world axes run against the screen axes.
	const FVector2D Offset = (Screen - MinimapRect.Min) / MinimapScale;
	OutWorld = FVector(MinimapWorldTopLeft.X - Offset.X, MinimapWorldTopLeft.Y - Offset.Y, 0.0);
	if (const auto* GridSubsystem = GetWorld()->GetSubsystem<UDungeonGridSubsystem>())
	{
		OutWorld.Z = GridSubsystem->FloorAt(FVector2f(OutWorld.X, OutWorld.Y));
	}
	return true;
}

void ADungeonHUD::DrawMinimap(const FDungeonSimulation& Sim)
{
	const FDungeonGrid& Grid = Sim.Grid;
	const auto IsFloor = [&Grid](int32 X, int32 Y)
	{
		const EDungeonTerrainType Terrain = Grid.GetCell(Grid.ToIndex(X, Y)).GetTerrain();
		return Terrain != EDungeonTerrainType::Void && Terrain != EDungeonTerrainType::SolidRock && Terrain != EDungeonTerrainType::ReinforcedRock;
	};

	// Frame only the carved part of the grid, so the map stays readable and grows as the player digs.
	FIntPoint Min(Grid.GetWidth(), Grid.GetHeight());
	FIntPoint Max(-1, -1);
	for (int32 Y = 0; Y < Grid.GetHeight(); ++Y)
	{
		for (int32 X = 0; X < Grid.GetWidth(); ++X)
		{
			if (IsFloor(X, Y))
			{
				Min = FIntPoint(FMath::Min(Min.X, X), FMath::Min(Min.Y, Y));
				Max = FIntPoint(FMath::Max(Max.X, X), FMath::Max(Max.Y, Y));
			}
		}
	}
	if (Max.X < 0)
	{
		return;
	}
	Min -= FIntPoint(2, 2);
	Max += FIntPoint(2, 2);

	const float Size = 260.f;
	const float Margin = 16.f;
	const int32 SpanX = Max.X - Min.X + 1;
	const int32 SpanY = Max.Y - Min.Y + 1;
	const float CellPixels = Size / static_cast<float>(FMath::Max(SpanX, SpanY));
	const FVector2D PanelMin(Canvas->SizeX - Size - Margin, Margin);
	const FVector2D MapMin = PanelMin + FVector2D(Size - SpanX * CellPixels, Size - SpanY * CellPixels) * 0.5;
	const FVector2D MapMax = MapMin + FVector2D(SpanX, SpanY) * CellPixels;

	MinimapRect = FBox2D(MapMin, MapMax);
	MinimapWorldTopLeft = Grid.GetOrigin() + FVector2D(Max.X + 1, Max.Y + 1) * Grid.GetCellSize();
	MinimapScale = CellPixels / Grid.GetCellSize();

	const auto ToScreen = [this](const FVector2D& World)
	{
		return MinimapRect.Min + (MinimapWorldTopLeft - World) * MinimapScale;
	};

	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.75f), PanelMin.X - 4.f, PanelMin.Y - 4.f, Size + 8.f, Size + 8.f);

	// Floor and structures. Cells of one colour in a row are merged into one rectangle to keep draw calls low.
	const auto CellColor = [&](int32 X, int32 Y)
	{
		if (!Grid.IsInBounds(X, Y))
		{
			return FColor::Transparent;
		}
		if (const FDungeonStructure* Structure = Sim.Structures.Find(Grid.GetCell(Grid.ToIndex(X, Y)).StructureID))
		{
			switch (Structure->Type)
			{
			case EDungeonStructureType::Wall:
			case EDungeonStructureType::ReinforcedWall:
				return FColor(200, 165, 100);
			case EDungeonStructureType::Gate:
				return Structure->bOpen ? FColor(120, 140, 190) : FColor(235, 235, 255);
			case EDungeonStructureType::Treasure:
				return FColor(255, 215, 30);
			case EDungeonStructureType::Relic:
				return FColor(60, 220, 255);
			case EDungeonStructureType::Trap:
				return FColor(170, 50, 40);
			default:
				break;
			}
		}
		return IsFloor(X, Y) ? FColor(80, 72, 62) : FColor::Transparent;
	};

	for (int32 Y = Min.Y; Y <= Max.Y; ++Y)
	{
		int32 RunStart = Min.X;
		FColor RunColor = CellColor(Min.X, Y);
		for (int32 X = Min.X + 1; X <= Max.X + 1; ++X)
		{
			const FColor Color = X <= Max.X ? CellColor(X, Y) : FColor::Transparent;
			if (X <= Max.X && Color == RunColor)
			{
				continue;
			}
			if (RunColor != FColor::Transparent)
			{
				DrawRect(FLinearColor(RunColor), MapMin.X + (Max.X - X + 1) * CellPixels, MapMin.Y + (Max.Y - Y) * CellPixels,
					(X - RunStart) * CellPixels, CellPixels);
			}
			RunStart = X;
			RunColor = Color;
		}
	}

	for (int32 Slot = 0; Slot < Sim.Units.GetCapacity(); ++Slot)
	{
		if (!Sim.Units.IsSlotActive(Slot) || Sim.Units.Brain[Slot].bDying)
		{
			continue;
		}
		const FVector2D Screen = ToScreen(FVector2D(Sim.Units.Movement[Slot].Position));
		if (MinimapRect.IsInside(Screen))
		{
			const FLinearColor Color = Sim.Units.Brain[Slot].Faction == EDungeonFaction::Monster ? FLinearColor(0.2f, 1.f, 0.2f) : FLinearColor(1.f, 0.15f, 0.1f);
			DrawRect(Color, Screen.X - 2.5f, Screen.Y - 2.5f, 5.f, 5.f);
		}
	}

	// Camera view: the four screen corners dropped onto the floor.
	const APlayerController* Controller = GetOwningPlayerController();
	const UDungeonGridSubsystem* GridSubsystem = GetWorld()->GetSubsystem<UDungeonGridSubsystem>();
	if (!Controller || !GridSubsystem)
	{
		return;
	}

	const FVector2D Corners[4] = { FVector2D(0.0, 0.0), FVector2D(Canvas->SizeX, 0.0), FVector2D(Canvas->SizeX, Canvas->SizeY), FVector2D(0.0, Canvas->SizeY) };
	FVector2D View[4];
	for (int32 Index = 0; Index < 4; ++Index)
	{
		FVector Origin;
		FVector Direction;
		FVector Hit;
		if (!Controller->DeprojectScreenPositionToWorld(Corners[Index].X, Corners[Index].Y, Origin, Direction) || !GridSubsystem->RayToFloor(Origin, Direction, Hit))
		{
			return;
		}
		const FVector2D Screen = ToScreen(FVector2D(Hit.X, Hit.Y));
		View[Index] = FVector2D(FMath::Clamp(Screen.X, MinimapRect.Min.X, MinimapRect.Max.X), FMath::Clamp(Screen.Y, MinimapRect.Min.Y, MinimapRect.Max.Y));
	}
	for (int32 Index = 0; Index < 4; ++Index)
	{
		const FVector2D& From = View[Index];
		const FVector2D& To = View[(Index + 1) % 4];
		DrawLine(From.X, From.Y, To.X, To.Y, FLinearColor::White, 1.f);
	}
}

void ADungeonHUD::DrawHeroTracker(const FDungeonSimulation& Sim)
{
	const ADungeonPlayerController* Controller = Cast<ADungeonPlayerController>(GetOwningPlayerController());
	const UDungeonPresentationSubsystem* Presentation = GetWorld()->GetSubsystem<UDungeonPresentationSubsystem>();
	if (!Controller || !Presentation)
	{
		return;
	}

	const float Margin = 28.f;
	const FVector2D Center(Canvas->SizeX * 0.5, Canvas->SizeY * 0.5);
	const int32 MaxMarkers = 24;
	int32 Alive = 0;
	int32 OffScreen = 0;

	for (int32 Slot = 0; Slot < Sim.Units.GetCapacity(); ++Slot)
	{
		if (!Sim.Units.IsSlotActive(Slot) || Sim.Units.Brain[Slot].Faction != EDungeonFaction::Adventurer || Sim.Units.Brain[Slot].bDying)
		{
			continue;
		}
		++Alive;

		FVector Position;
		FVector2D Screen;
		if (!Presentation->GetUnitRenderPosition(Sim.Units.MakeHandle(Slot), Position) || !Controller->ProjectWorldLocationToScreen(Position, Screen, false))
		{
			continue;
		}

		const bool bOnScreen = Screen.X >= Margin && Screen.X <= Canvas->SizeX - Margin && Screen.Y >= Margin && Screen.Y <= Canvas->SizeY - Margin;
		if (bOnScreen || OffScreen >= MaxMarkers)
		{
			continue;
		}
		++OffScreen;

		// Slide the marker along the ray from the screen centre until it touches the margin rectangle.
		const FVector2D Direction = Screen - Center;
		const double ScaleX = FMath::Abs(Direction.X) > KINDA_SMALL_NUMBER ? (Center.X - Margin) / FMath::Abs(Direction.X) : TNumericLimits<double>::Max();
		const double ScaleY = FMath::Abs(Direction.Y) > KINDA_SMALL_NUMBER ? (Center.Y - Margin) / FMath::Abs(Direction.Y) : TNumericLimits<double>::Max();
		const FVector2D Edge = Center + Direction * FMath::Min(ScaleX, ScaleY);
		const FVector2D Tip = Edge + Direction.GetSafeNormal() * 16.0;

		const FLinearColor Red(1.f, 0.2f, 0.2f);
		DrawRect(Red, Edge.X - 7.f, Edge.Y - 7.f, 14.f, 14.f);
		DrawLine(Edge.X, Edge.Y, Tip.X, Tip.Y, Red, 3.f);
	}

	const float Width = 360.f;
	const float X = (Canvas->SizeX - Width) * 0.5f;
	FString Text;
	FLinearColor Color = FLinearColor(1.f, 0.4f, 0.35f);
	if (Alive == 0)
	{
		Text = TEXT("No heroes on the map   (F6 start the wave now, console: DungeonSpawnKnight)");
		Color = FLinearColor(0.75f, 0.75f, 0.75f);
	}
	else
	{
		Text = FString::Printf(TEXT("Heroes alive: %d, off screen: %d   (F jump to next hero, Home lair)"), Alive, OffScreen);
	}
	DrawLabel(Text, X - 60.f, 50.f, Color, 0.85f);
}

void ADungeonHUD::DrawSelectionPanel(const FDungeonSimulation& Sim)
{
	const ADungeonPlayerController* Controller = Cast<ADungeonPlayerController>(GetOwningPlayerController());
	if (!Controller || Controller->GetSelection().Num() == 0)
	{
		return;
	}

	const TArray<FUnitHandle>& Selection = Controller->GetSelection();
	const float PanelHeight = Selection.Num() == 1 ? 124.f : 54.f;
	const float Y = Canvas->SizeY - PanelHeight - (Sim.Layout.Rooms.IsEmpty() ? 12.f : 112.f);
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), 8.f, Y, 380.f, PanelHeight);

	if (Selection.Num() > 1)
	{
		DrawLabel(FString::Printf(TEXT("%d units selected"), Selection.Num()), 16.f, Y + 8.f, FLinearColor::White, 1.1f);
		DrawLabel(TEXT("Right click: move / attack    A: attack-move"), 16.f, Y + 30.f, FLinearColor(0.7f, 0.9f, 1.f), 0.85f);
		return;
	}

	const FUnitHandle Handle = Selection[0];
	const int32 Slot = Handle.Index;
	const FUnitBrainData& Brain = Sim.Units.Brain[Slot];
	const FUnitCombatData& Combat = Sim.Units.Combat[Slot];
	const FDungeonUnitDefData* Def = Sim.GetDefinition(Brain.DefIndex);
	const FMonsterCharacterRecord* Record = Sim.Characters.Find(Brain.CharacterIndex);

	const FString Name = Record ? Record->GivenName : TEXT("Unnamed");
	DrawLabel(FString::Printf(TEXT("%s the %s"), *Name, Def ? *Def->DisplayName : TEXT("monster")), 16.f, Y + 8.f, FLinearColor::White, 1.15f);
	DrawLabel(FString::Printf(TEXT("HP %.0f / %.0f    Damage %.0f    Armor %.0f"), Combat.CurrentHealth, Combat.MaxHealth, Combat.AttackDamage, Combat.Armor), 16.f, Y + 32.f, FLinearColor(0.8f, 1.f, 0.8f), 0.9f);
	if (const FDungeonRoomSpec* Room = Sim.FindUnitRoom(Slot))
	{
		DrawLabel(FString::Printf(TEXT("In %s: %s"), Room->Name, Room->BonusText), 16.f, Y + 96.f, FLinearColor(1.f, .68f, .22f), 0.9f);
	}
	if (Record)
	{
		DrawLabel(FString::Printf(TEXT("Level %d    XP %d / %d    Kills %d    Battles %d"), Record->Level, Record->Experience,
			FDungeonCharacterManager::ExperienceForNextLevel(Record->Level), Record->KillCount, Record->BattlesSurvived), 16.f, Y + 52.f, FLinearColor(0.7f, 0.9f, 1.f), 0.9f);
		DrawLabel(FString::Printf(TEXT("Aggression %.2f    Courage %.2f"), Record->Aggression, Record->Courage), 16.f, Y + 72.f, FLinearColor(0.8f, 0.8f, 0.8f), 0.85f);
	}
}

void ADungeonHUD::DrawLog()
{
	const double Now = GetWorld()->GetTimeSeconds();
	LogLines.RemoveAll([Now](const FLogLine& Line)
	{
		return Now - Line.Time > DungeonLogLifetime;
	});

	float Y = 96.f;
	for (const FLogLine& Line : LogLines)
	{
		const float Alpha = FMath::Clamp(static_cast<float>((DungeonLogLifetime - (Now - Line.Time)) / 1.5), 0.f, 1.f);
		FLinearColor Color = Line.Color;
		Color.A = Alpha;
		DrawLabel(Line.Text, 16.f, Y, Color, 0.95f);
		Y += 20.f;
	}
}

int32 ADungeonHUD::RoomAt(FVector2D Mouse) const
{
	return RoomButtons.IndexOfByPredicate([Mouse](const FBox2D& Box) { return Box.IsInside(Mouse); });
}

void ADungeonHUD::DrawRooms(const FDungeonSimulation& Sim)
{
	auto* PC = Cast<ADungeonPlayerController>(GetOwningPlayerController());
	if (!PC) return;
	const auto Types = Sim.RoomTypes();
	const int32 Selected = PC->GetRoomKind();
	const float W = FMath::Min(144.f, (Canvas->SizeX - 24.f) / Types.Num());
	const float X = (Canvas->SizeX - W * Types.Num()) * .5f;
	const float Y = Canvas->SizeY - 76.f;
	const float S = FMath::Min(1.f, W / 135.f);
	const FLinearColor Amber(1.f,.68f,.22f);
	const FLinearColor Mint(.28f,1.f,.68f);
	const FLinearColor Red(1.f,.29f,.22f);
	FString Hint = TEXT("BUILD     Choose a room or press its key     |     Wheel zoom     Space pause");
	FLinearColor HintColor = Amber;
	if (Selected != INDEX_NONE)
	{
		Hint = FString::Printf(TEXT("%s     Click place     R rotate     Shift repeat     RMB cancel"), Types[Selected].BonusText);
		if (PC->HasHoverCell())
		{
			const FIntPoint Min = PC->RoomMin();
			FIntPoint Size = Types[Selected].Size;
			if (PC->IsRoomRotated()) Swap(Size.X, Size.Y);
			const TCHAR* Error = Sim.RoomError(Selected, Min, PC->IsRoomRotated());
			HintColor = Error ? Red : Mint;
			if (Error) Hint = FString(Error) + TEXT("     |     R rotate     RMB cancel");
			const float Step = Sim.Grid.GetCellSize();
			auto Corner = [&](int32 U, int32 V)
			{
				const FVector2f P = Sim.Grid.CellCenter(Min + FIntPoint(U,V));
				return Project(FVector(P.X-Step*.5f, P.Y-Step*.5f, 8.f));
			};
			auto Line = [&](FVector A, FVector B, bool bEdge)
			{
				if (A.Z > 0 && B.Z > 0) DrawLine(A.X,A.Y,B.X,B.Y,HintColor,bEdge ? 3.f : 1.f);
			};
			for (int32 I=0; I<=Size.X; ++I) Line(Corner(I,0), Corner(I,Size.Y), I==0 || I==Size.X);
			for (int32 I=0; I<=Size.Y; ++I) Line(Corner(0,I), Corner(Size.X,I), I==0 || I==Size.Y);
		}
	}
	DrawRect(FLinearColor(.009f,.015f,.028f,.96f), X-5,Y-26,W*Types.Num()+10,96);
	DrawLabel(Hint,X+8,Y-22,HintColor,.86f*S);
	for (int32 I=0; I<Types.Num(); ++I)
	{
		const auto& Spec = Types[I];
		const float L = X+I*W+2;
		const bool bActive = Selected == I;
		const FLinearColor Accent = !Sim.CanAfford(Spec.Stone,0) ? Red : bActive ? Mint : Amber;
		RoomButtons.Emplace(FVector2D(L,Y),FVector2D(L+W-4,Y+64));
		DrawRect(bActive ? FLinearColor(.035f,.18f,.16f) : FLinearColor(.035f,.055f,.09f),L,Y,W-4,64);
		DrawRect(Accent,L,Y,W-4,2);
		FIntPoint Size = Spec.Size;
		if (bActive && PC->IsRoomRotated()) Swap(Size.X,Size.Y);
		DrawLabel(FString::Printf(TEXT("[%c]  %s"), Spec.Key, Spec.Name),L+7,Y+6,FLinearColor::White,S);
		DrawLabel(FString::Printf(TEXT("%dx%d   %d stone"),Size.X,Size.Y,Spec.Stone),L+7,Y+26,Accent,.85f*S);
		DrawLabel(Spec.BonusText,L+7,Y+44,Mint,.78f*S);
	}
}

void ADungeonHUD::DrawHelp()
{
	static const TCHAR* const HelpLines[] =
	{
		TEXT("Select: click / drag    Right click: move or attack (Shift queues)"),
		TEXT("A attack-move   P patrol   H hold   S stop   X retreat"),
		TEXT("D dig   W wall   E reinforced   T trap   R remove   C cancel"),
		TEXT("G gate   O open/close gate   B treasure chest"),
		TEXT("F1 warrior   F2 archer   Ctrl+0-9 groups"),
		TEXT("Arrows pan   Wheel zoom   Space pause   Tab speed   F10 debug"),
		TEXT("Battle test: F next hero   Home lair   F6 start wave   Console: DungeonSpawn*"),
	};

	const float LineHeight = 18.f;
	const float Y = Canvas->SizeY - LineHeight * UE_ARRAY_COUNT(HelpLines) - 12.f;
	const float X = Canvas->SizeX - 470.f;
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.45f), X - 8.f, Y - 4.f, 470.f, LineHeight * UE_ARRAY_COUNT(HelpLines) + 8.f);
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(HelpLines); ++Index)
	{
		DrawLabel(HelpLines[Index], X, Y + LineHeight * Index, FLinearColor(0.85f, 0.85f, 0.85f), 0.8f);
	}
}

void ADungeonHUD::DrawStats(const FDungeonSimulation& Sim)
{
	const FDungeonSimStats& Stats = Sim.Stats;
	const UDungeonPresentationSubsystem* Presentation = GetWorld()->GetSubsystem<UDungeonPresentationSubsystem>();

	const FString Lines[] =
	{
		FString::Printf(TEXT("Active units %d (monsters %d, adventurers %d)   Characters %d"), Stats.ActiveUnits, Stats.ActiveMonsters, Stats.ActiveAdventurers, Stats.ActiveCharacters),
		FString::Printf(TEXT("Structures %d   Tasks %d   Projectiles %d   Visible instances %d"), Stats.ActiveStructures, Stats.ActiveTasks, Stats.ActiveProjectiles, Presentation ? Presentation->GetVisibleInstanceCount() : 0),
		FString::Printf(TEXT("Pending paths %d   Active paths %d   Flow field builds %d"), Stats.PendingPathRequests, Stats.ActivePaths, Stats.FlowFieldBuilds),
		FString::Printf(TEXT("Step %.2f ms   AI %.2f   Nav %.2f   Move %.2f   Avoid %.2f   Combat %.2f"), Stats.StepMs, Stats.AIMs, Stats.NavigationMs, Stats.MovementMs, Stats.AvoidanceMs, Stats.CombatMs),
		FString::Printf(TEXT("Steps %llu   Backlog %d   Grid revision %u   Nav revision %u"), Stats.StepCount, Stats.Backlog, Sim.Grid.GetRevision(), Sim.Grid.GetNavigationRevision()),
	};

	const float X = 16.f;
	float Y = 260.f;
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), X - 8.f, Y - 4.f, 640.f, 20.f * UE_ARRAY_COUNT(Lines) + 8.f);
	for (const FString& Line : Lines)
	{
		DrawLabel(Line, X, Y, FLinearColor(0.7f, 1.f, 0.7f), 0.8f);
		Y += 20.f;
	}
}

void ADungeonHUD::DrawEndScreen(const FDungeonSimulation& Sim)
{
	if (Sim.GameState != EDungeonGameState::Won && Sim.GameState != EDungeonGameState::Lost)
	{
		return;
	}

	const bool bWon = Sim.GameState == EDungeonGameState::Won;
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), 0.f, Canvas->SizeY * 0.35f, Canvas->SizeX, Canvas->SizeY * 0.25f);

	const FString Title = bWon ? TEXT("THE RELIC IS SAFE") : TEXT("THE RELIC IS LOST");
	float TitleWidth = 0.f;
	float TitleHeight = 0.f;
	GetTextSize(Title, TitleWidth, TitleHeight, GEngine->GetMediumFont(), 3.f);
	DrawLabel(Title, (Canvas->SizeX - TitleWidth) * 0.5f, Canvas->SizeY * 0.4f, bWon ? FLinearColor(0.4f, 1.f, 0.4f) : FLinearColor(1.f, 0.3f, 0.3f), 3.f);

	const FString Subtitle = FString::Printf(TEXT("Waves cleared: %d    Press Enter to restart"), Sim.WavesCleared);
	float SubWidth = 0.f;
	float SubHeight = 0.f;
	GetTextSize(Subtitle, SubWidth, SubHeight, GEngine->GetMediumFont(), 1.3f);
	DrawLabel(Subtitle, (Canvas->SizeX - SubWidth) * 0.5f, Canvas->SizeY * 0.5f, FLinearColor::White, 1.3f);
}
