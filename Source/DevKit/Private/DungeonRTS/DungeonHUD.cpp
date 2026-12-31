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
static const int32 DungeonMaxLogLines = 3;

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
	case EDungeonEventType::SecondWindCast:
		AddLogLine(FString::Printf(TEXT("Looter casts Second Wind (+%d HP)"), FMath::RoundToInt(Event.Value)), FLinearColor(0.4f, 1.f, 0.6f));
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

// Fit text to the actual font metrics so cards stay readable across viewport sizes.
void ADungeonHUD::DrawFitted(const FString& Text, float X, float Y, float W, float H, const FLinearColor& Color, bool bCenter)
{
	if (Text.IsEmpty() || W <= 0 || H <= 0) return;
	float TW = 0.f, TH = 0.f;
	GetTextSize(Text, TW, TH, GEngine->GetMediumFont(), 1.f);
	if (TW <= 0.f || TH <= 0.f) return;
	const float Scale = FMath::Min(W / TW, H / TH);
	DrawLabel(Text, X + (bCenter ? (W - TW * Scale) * .5f : 0.f), Y + (H - TH * Scale) * .5f, Color, Scale);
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

	UIScale = FMath::Clamp(FMath::Min(Canvas->SizeX / 1280.f, Canvas->SizeY / 720.f), .8f, 2.5f);
	const auto* View = GetWorld()->GetSubsystem<UDungeonPresentationSubsystem>();
	if (View && View->IsKeepClosed())
	{
		RoomButtons.Reset();
		MinimapRect = FBox2D(ForceInit);
		const float W = 382*UIScale, H = 48*UIScale;
		const float X = (Canvas->SizeX-W)*.5f, Y = Canvas->SizeY-H-22*UIScale;
		DrawRect(FLinearColor(.014f,.021f,.032f,.94f),X,Y,W,H);
		DrawRect(FLinearColor(.86f,.54f,.2f),X,Y,W,2*UIScale);
		DrawFitted(TEXT("Click to enter castle    [F5]"), X+10*UIScale,Y+10*UIScale,W-20*UIScale,27*UIScale,FLinearColor(1.f,.84f,.55f),true);
		DrawResourceBar(*Sim);
		DrawEndScreen(*Sim);
		return;
	}
	DrawHealthBars(*Sim);
	DrawStructureLabels(*Sim);
	DrawResourceBar(*Sim);
	DrawRelicBar(*Sim);
	DrawHeroTracker(*Sim);
	DrawSelectionPanel(*Sim);
	DrawLog();
	RoomButtons.Reset();
	if (!Sim->Layout.Rooms.IsEmpty() && Sim->GameState != EDungeonGameState::Lost && Sim->GameState != EDungeonGameState::Won) DrawRooms(*Sim);
	DrawMinimap(*Sim);
	if (Cast<ADungeonPlayerController>(GetOwningPlayerController()) && Cast<ADungeonPlayerController>(GetOwningPlayerController())->IsDebugOverlayEnabled())
	{
		DrawStats(*Sim);
	}
	DrawEndScreen(*Sim);
	if (auto* PC = GetOwningPlayerController(); PC && PC->IsInputKeyDown(EKeys::F4)) DrawHelp();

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

	const float S = UIScale;
	const float W = FMath::Min(360.f * S, Canvas->SizeX * .33f);
	const auto* Controller = Cast<ADungeonPlayerController>(GetOwningPlayerController());
	const FString Mode = Controller && Controller->GetRoomKind() == INDEX_NONE ? Controller->GetModeLabel() : FString();
	const bool bMode = !Mode.IsEmpty() && Mode != TEXT("Select");
	DrawRect(FLinearColor(.01f,.02f,.035f,.92f), 10*S, 10*S, W, (bMode ? 98 : 70)*S);
	FString Stock = FString::Printf(TEXT("Stone %d    Gold %d"), Sim.GetStone(), Sim.GetGold());
	if (Sim.GetExposedGold() > 0) Stock += FString::Printf(TEXT("    Exposed %d"), Sim.GetExposedGold());
	DrawFitted(Stock, 22*S, 16*S, W-24*S, 27*S, FLinearColor::White);
	if (bMode) DrawFitted(Mode, 22*S, 76*S, W-24*S, 24*S, FLinearColor(.5f,.9f,1.f));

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
		WaveText = FString::Printf(TEXT("Wave %d/%d   %ds"), Sim.GetNextWaveNumber(), Sim.Settings.WavesToWin, FMath::CeilToInt(Sim.WaveCountdown));
	}
	else
	{
		WaveText = FString::Printf(TEXT("Wave %d/%d"), Sim.WaveNumber, Sim.Settings.WavesToWin);
	}

	if (Speed <= 0.f) WaveText += TEXT("    PAUSED");
	else if (Speed != 1.f) WaveText += FString::Printf(TEXT("    %gx"), Speed);
	DrawFitted(WaveText, 22*S, 46*S, W-24*S, 25*S, FLinearColor(1.f,.76f,.35f));
	const float HelpY = 12.f*S;
	DrawRect(FLinearColor(.01f,.02f,.035f,.85f), Canvas->SizeX-162*S, HelpY, 146*S, 30*S);
	const auto* Presentation = GetWorld()->GetSubsystem<UDungeonPresentationSubsystem>();
	const TCHAR* Hint = Sim.Layout.Rooms.IsEmpty() ? TEXT("Hold F4   Help") :
		(Presentation && Presentation->IsKeepClosed() ? TEXT("Space   Pause / run") : TEXT("F5   Exterior"));
	DrawFitted(Hint, Canvas->SizeX-162*S, HelpY+3*S, 146*S, 23*S, FLinearColor::White, true);
}

void ADungeonHUD::DrawRelicBar(const FDungeonSimulation& Sim)
{
	const FDungeonStructure* Relic = Sim.Structures.Find(Sim.Layout.RelicStructureID);
	const float Fraction = Relic && Relic->MaxHealth > 0.f ? Relic->Health / Relic->MaxHealth : 0.f;
	const float Width = FMath::Min(320.f * UIScale, Canvas->SizeX * .28f);
	const float X = (Canvas->SizeX - Width) * 0.5f;

	const bool bAlert = GetWorld()->GetTimeSeconds() < RelicAlertUntil;
	DrawRect(FLinearColor(.01f,.02f,.035f,.9f), X-6*UIScale, 10*UIScale, Width+12*UIScale, 56*UIScale);
	DrawFitted(bAlert ? TEXT("RELIC UNDER ATTACK") : FString::Printf(TEXT("Relic   %.0f%%"), Fraction*100), X, 14*UIScale, Width, 25*UIScale, bAlert ? FLinearColor(1.f,.3f,.3f) : FLinearColor::White, true);
	DrawBar(X, 44*UIScale, Width, 14*UIScale, Fraction, bAlert ? FLinearColor(1.f,.25f,.25f) : FLinearColor(.2f,.8f,1.f));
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

		if (Def && (bSelected || Def->ID == TEXT("Looter")))
		{
			DrawFitted(Def->DisplayName, Screen.X - 78*UIScale, Screen.Y + BarHeight + 2.f, 156*UIScale, 21*UIScale,
				bMonster ? FLinearColor::White : FLinearColor(1.f,.65f,.3f), true);
		}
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
		DrawFitted(Text, Screen.X - 64*UIScale, Screen.Y, 128*UIScale, 21*UIScale, bChest ? FLinearColor(1.f, 0.85f, 0.2f) : FLinearColor(0.8f, 0.85f, 0.9f), true);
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

float ADungeonHUD::GetMinimapSize() const
{
	return FMath::Min(218.f * UIScale, Canvas->SizeX * .23f);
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

	const float Size = GetMinimapSize();
	const float Margin = 16.f;
	const int32 SpanX = Max.X - Min.X + 1;
	const int32 SpanY = Max.Y - Min.Y + 1;
	const float CellPixels = Size / static_cast<float>(FMath::Max(SpanX, SpanY));
	const FVector2D PanelMin(Margin, Canvas->SizeY - Size - Margin);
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

	// Room walls, then the open entrance on top.
	for (const FDungeonRoom& Room : Sim.Layout.Rooms)
	{
		const FVector2D Low(Sim.Grid.CellMin(Room.Min));
		const FVector2D A = ToScreen(Low);
		const FVector2D B = ToScreen(Low + FVector2D(Room.Size.X, Room.Size.Y) * Grid.GetCellSize());
		const FLinearColor Outline(.75f, .7f, .6f);
		DrawLine(A.X, A.Y, B.X, A.Y, Outline);
		DrawLine(B.X, A.Y, B.X, B.Y, Outline);
		DrawLine(B.X, B.Y, A.X, B.Y, Outline);
		DrawLine(A.X, B.Y, A.X, A.Y, Outline);
	}
	for (const FDungeonDoor& Open : Sim.Layout.OpenDoors)
	{
		const FVector2D Screen = ToScreen(FVector2D(Grid.CellCenter(Open.Cell)) + FVector2D(Open.Dir) * Grid.GetCellSize() * .5);
		DrawRect(&Open == &Sim.Layout.OpenDoors[0] ? FLinearColor(1.f,.35f,.2f) : FLinearColor(.65f,.8f,.85f), Screen.X - 4.f, Screen.Y - 4.f, 8.f, 8.f);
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

	if (Alive > 0)
	{
		DrawFitted(FString::Printf(TEXT("Invaders  %d   [F]"), Alive), Center.X - 120*UIScale, 70*UIScale,
			240*UIScale, 25*UIScale, FLinearColor(1.f,.52f,.4f), true);
	}
}

void ADungeonHUD::DrawSelectionPanel(const FDungeonSimulation& Sim)
{
	const ADungeonPlayerController* Controller = Cast<ADungeonPlayerController>(GetOwningPlayerController());
	if (!Controller || Controller->GetSelection().Num() == 0)
	{
		return;
	}

	const TArray<FUnitHandle>& Selection = Controller->GetSelection();
	const float S = UIScale;
	const float PanelHeight = (Selection.Num() == 1 ? 96.f : 40.f) * S;
	const float Y = Canvas->SizeY - PanelHeight - GetMinimapSize() - 28.f;
	DrawRect(FLinearColor(.01f,.02f,.035f,.92f), 10*S, Y, 330*S, PanelHeight);

	if (Selection.Num() > 1)
	{
		DrawFitted(FString::Printf(TEXT("%d selected"), Selection.Num()), 22*S, Y+6*S, 306*S, 27*S, FLinearColor::White);
		return;
	}

	const FUnitHandle Handle = Selection[0];
	if (!Sim.Units.IsValid(Handle)) return;
	const int32 Slot = Handle.Index;
	const FUnitBrainData& Brain = Sim.Units.Brain[Slot];
	const FUnitCombatData& Combat = Sim.Units.Combat[Slot];
	const FDungeonUnitDefData* Def = Sim.GetDefinition(Brain.DefIndex);
	const FMonsterCharacterRecord* Record = Sim.Characters.Find(Brain.CharacterIndex);

	FString Title = Def ? Def->DisplayName : TEXT("Unit");
	if (Record) Title = FString::Printf(TEXT("%s   %s   Lv %d"), *Record->GivenName, *Title, Record->Level);
	DrawFitted(Title, 22*S, Y+5*S, 306*S, 26*S, FLinearColor::White);
	DrawBar(22*S, Y+36*S, 306*S, 10*S, Combat.CurrentHealth / FMath::Max(1.f, Combat.MaxHealth), FLinearColor(.2f,.86f,.52f));
	DrawFitted(FString::Printf(TEXT("HP %.0f/%.0f   ATK %.0f   Armor %.0f"), Combat.CurrentHealth, Combat.MaxHealth, Combat.AttackDamage, Combat.Armor),
		22*S, Y+51*S, 306*S, 24*S, FLinearColor::White);
	if (Record) DrawBar(22*S, Y+81*S, 306*S, 5*S, float(Record->Experience) / FDungeonCharacterManager::ExperienceForNextLevel(Record->Level), FLinearColor(.3f,.65f,1.f));
}

void ADungeonHUD::DrawLog()
{
	const double Now = GetWorld()->GetTimeSeconds();
	LogLines.RemoveAll([Now](const FLogLine& Line)
	{
		return Now - Line.Time > DungeonLogLifetime;
	});

	float Y = 112.f * UIScale;
	for (const FLogLine& Line : LogLines)
	{
		const float Alpha = FMath::Clamp(static_cast<float>((DungeonLogLifetime - (Now - Line.Time)) / 1.5), 0.f, 1.f);
		FLinearColor Color = Line.Color;
		Color.A = Alpha;
		DrawFitted(Line.Text, 18*UIScale, Y, 400*UIScale, 23*UIScale, Color);
		Y += 27*UIScale;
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
	const float S = UIScale;
	// The bar is centred in the space right of the minimap.
	const float BarLeft = GetMinimapSize() + 28.f;
	const float W = FMath::Min(180.f*S, (Canvas->SizeX - BarLeft - 12.f) / Types.Num());
	const float X = BarLeft + (Canvas->SizeX - BarLeft - W * Types.Num()) * .5f;
	const float Y = Canvas->SizeY - 88*S;
	float MX = 0.f, MY = 0.f;
	const bool bMouse = PC->GetMousePosition(MX, MY);
	int32 Hovered = INDEX_NONE;
	for (int32 I = 0; I < Types.Num(); ++I)
	{
		const float L = X + I*W + 3*S;
		RoomButtons.Emplace(FVector2D(L,Y), FVector2D(L+W-6*S,Y+76*S));
		if (bMouse && RoomButtons.Last().IsInside(FVector2D(MX,MY))) Hovered = I;
	}
	const FLinearColor Amber(1.f,.68f,.22f);
	const FLinearColor Mint(.28f,1.f,.68f);
	const FLinearColor Red(1.f,.29f,.22f);
	FString Hint;
	FLinearColor HintColor = Amber;
	if (Selected != INDEX_NONE)
	{
		Hint = FString::Printf(TEXT("%s    R rotate    E turn entry    RMB cancel"), Types[Selected].BonusText);
		if (PC->HasHoverCell())
		{
			const FIntPoint Min = PC->RoomMin();
			FIntPoint Size = Types[Selected].Size;
			if (PC->IsRoomRotated()) Swap(Size.X, Size.Y);
			const TCHAR* Error = Sim.RoomError(Selected, Min, PC->IsRoomRotated(), PC->GetRoomTurn());
			HintColor = Error ? Red : Mint;
			if (Error) Hint = Error;
			const float Step = Sim.Grid.GetCellSize();
			const auto* GridSubsystem = GetWorld()->GetSubsystem<UDungeonGridSubsystem>();
			FDungeonDoor Exit, Entry;
			const bool bPlanned = Sim.PlanDoors(Selected, Min, PC->IsRoomRotated(), PC->GetRoomTurn(), Exit, Entry);
			const float BaseZ = (GridSubsystem ? GridSubsystem->GetBaseZ() : 0.f) + 8.f;
			const float PreviewZ = BaseZ + (bPlanned ? Exit.Level : Sim.LevelAt(Min)) * FDungeonSimulation::StairRise;
			auto Corner = [&](int32 U, int32 V)
			{
				const FVector2f P = Sim.Grid.CellCenter(Min + FIntPoint(U,V));
				return Project(FVector(P.X-Step*.5f, P.Y-Step*.5f, PreviewZ));
			};
			auto Line = [&](FVector A, FVector B, bool bEdge)
			{
				if (A.Z > 0 && B.Z > 0) DrawLine(A.X,A.Y,B.X,B.Y,HintColor,bEdge ? 3.f : 1.f);
			};
			for (int32 I=0; I<=Size.X; ++I) Line(Corner(I,0), Corner(I,Size.Y), I==0 || I==Size.X);
			for (int32 I=0; I<=Size.Y; ++I) Line(Corner(0,I), Corner(Size.X,I), I==0 || I==Size.Y);
			// The doorway to cover (white), and where the new open entrance would end up (orange).
			auto DoorLine = [&](const FDungeonDoor& Door, const FLinearColor& Color)
			{
				const FVector2f Mid = Sim.Grid.CellCenter(Door.Cell) + FVector2f(Door.Dir) * (Step*.5f);
				const FVector2f Half = FVector2f(FIntPoint(Door.Dir.Y, Door.Dir.X)) * (Step*.4f);
				const float Z = BaseZ + Door.Level * Sim.StairRise;
				const FVector A = Project(FVector(Mid.X-Half.X, Mid.Y-Half.Y, Z));
				const FVector B = Project(FVector(Mid.X+Half.X, Mid.Y+Half.Y, Z));
				if (A.Z > 0 && B.Z > 0) DrawLine(A.X,A.Y,B.X,B.Y,Color,7.f);
			};
			for (const FDungeonDoor& Door : Sim.Layout.OpenDoors) DoorLine(Door, FLinearColor::White);
			if (bPlanned)
			{
				DoorLine(Entry, FLinearColor(1.f,.45f,.1f));
			}
		}
	}
	if (Hovered != INDEX_NONE)
	{
		const auto& Room = Types[Hovered];
		Hint = FString::Printf(TEXT("%s    %dx%d"), Room.BonusText, Room.Size.X, Room.Size.Y);
		HintColor = Sim.CanAfford(Room.Stone, 0) ? Mint : Red;
	}
	if (!Hint.IsEmpty())
	{
		const float Width = FMath::Min(660*S, W*Types.Num());
		const float Left = X + (W*Types.Num() - Width)*.5f;
		DrawRect(FLinearColor(.01f,.02f,.035f,.94f), Left,Y-43*S,Width,37*S);
		DrawFitted(Hint,Left+8*S,Y-37*S,Width-16*S,25*S,HintColor,true);
	}
	for (int32 I=0; I<Types.Num(); ++I)
	{
		const auto& Spec = Types[I];
		const float L = RoomButtons[I].Min.X;
		const bool bActive = Selected == I;
		const FLinearColor Accent = !Sim.CanAfford(Spec.Stone,0) ? Red : bActive ? Mint : Amber;
		const float Width = W - 6*S;
		DrawRect(bActive ? FLinearColor(.035f,.18f,.16f) : Hovered == I ? FLinearColor(.08f,.13f,.19f) : FLinearColor(.02f,.035f,.06f,.96f),L,Y,Width,76*S);
		DrawRect(Accent,L,Y,Width,(bActive ? 6 : 3)*S);
		DrawFitted(Spec.Name,L+6*S,Y+10*S,Width-12*S,28*S,FLinearColor::White,true);
		DrawFitted(FString::Printf(TEXT("[%c]   %d stone"),Spec.Key,Spec.Stone),L+6*S,Y+42*S,Width-12*S,23*S,Accent,true);
	}
}

void ADungeonHUD::DrawHelp()
{
	const bool bCastle = !RoomButtons.IsEmpty();
	const TCHAR* Lines[] = {
		TEXT("Controls"),
		TEXT("Drag to select    Right click to move or attack"),
		TEXT("A attack-move    P patrol    H hold    S stop    X retreat"),
		bCastle ? TEXT("Q corridor   Z treasury   V kitchen   N bedroom   M barracks   I mine   J resource   U/L stairs up/down") : TEXT("D dig    W wall    E reinforce    T trap    R remove    C cancel"),
		bCastle ? TEXT("R rotate    E turn entry    Shift repeat    Right click cancel") : TEXT("G gate    O toggle gate    B chest"),
		TEXT("F1 warrior    F2 archer    F3 worker    Ctrl + number group"),
		TEXT("Arrows pan    Wheel zoom    Space pause    Tab speed"),
		TEXT("F next hero    Home lair    F6 start wave    F10 debug")
	};
	const float S = UIScale;
	const float W = FMath::Min(780*S, Canvas->SizeX*.94f);
	const float X = (Canvas->SizeX-W)*.5f;
	const float Y = (Canvas->SizeY-320*S)*.5f;
	DrawRect(FLinearColor(.01f,.02f,.04f,.98f), X,Y,W,320*S);
	for (int32 I = 0; I < UE_ARRAY_COUNT(Lines); ++I)
	{
		DrawFitted(Lines[I], X+22*S,Y+(14+37*I)*S,W-44*S,(I ? 26 : 31)*S,I ? FLinearColor::White : FLinearColor(1.f,.75f,.3f));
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
