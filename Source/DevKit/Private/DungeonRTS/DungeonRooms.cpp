#include "DungeonRTS/DungeonSimulation.h"

TConstArrayView<FDungeonRoomSpec> FDungeonSimulation::RoomTypes()
{
	static const FDungeonRoomSpec Types[] = {
		{TEXT("Corridor"), {2,4}, 3, 'Q', {0.f, 0.f, 0.f, 1.3f, 1.f}, TEXT("+30% move speed")},
		{TEXT("Treasury"), {3,3}, 8, 'Z', {0.f, 0.f, 3.f, 1.f, 1.f}, TEXT("+3 armor")},
		{TEXT("Kitchen"), {3,4}, 6, 'V', {1.f, 0.f, 0.f, 1.f, 1.f}, TEXT("+1 HP per second")},
		{TEXT("Bedroom"), {3,3}, 5, 'N', {0.f, 0.f, 0.f, 1.f, 1.2f}, TEXT("+20% attack speed")},
		{TEXT("Barracks"), {4,4}, 10, 'M', {0.f, 5.f, 0.f, 1.f, 1.f}, TEXT("+5 attack damage")},
		{TEXT("Mine"), {3,3}, 20, 'I', {}, TEXT("+10 stone, +10 gold /s"), 10}
	};
	return MakeArrayView(Types);
}

const FDungeonRoomSpec* FDungeonSimulation::FindUnitRoom(int32 Slot) const
{
	const int32 CellIndex = Units.Movement[Slot].CurrentCell;
	if (Units.Brain[Slot].Faction != EDungeonFaction::Monster || CellIndex == INDEX_NONE)
	{
		return nullptr;
	}

	const FIntPoint Cell = Grid.ToPoint(CellIndex);
	for (const FDungeonRoom& Room : Layout.Rooms)
	{
		if (Cell.X >= Room.Min.X && Cell.Y >= Room.Min.Y && Cell.X < Room.Min.X + Room.Size.X && Cell.Y < Room.Min.Y + Room.Size.Y)
		{
			return RoomTypes().IsValidIndex(Room.Kind) ? &RoomTypes()[Room.Kind] : nullptr;
		}
	}
	return nullptr;
}

FDungeonRoomBonus FDungeonSimulation::GetRoomBonus(int32 Slot) const
{
	const FDungeonRoomSpec* Room = FindUnitRoom(Slot);
	return Room ? Room->Bonus : FDungeonRoomBonus();
}

bool FDungeonSimulation::StartCastle()
{
	const FIntPoint Min(Grid.GetWidth()/2 - 2, Grid.GetHeight()/2 - 2);
	const int32 Guard = FindDefinitionIndex(TEXT("GoblinWarrior"));
	if (Min.X < 0 || Min.Y < 0 || Guard == INDEX_NONE || !Layout.Rooms.IsEmpty())
	{
		return false;
	}
	for (int32 Y = 0; Y < Grid.GetHeight(); ++Y)
	{
		for (int32 X = 0; X < Grid.GetWidth(); ++X)
		{
			const bool bInside = X >= Min.X && X < Min.X+4 && Y >= Min.Y && Y < Min.Y+4;
			Grid.SetTerrain({X,Y}, bInside ? EDungeonTerrainType::StoneFloor : EDungeonTerrainType::ReinforcedRock);
		}
	}
	const FIntPoint Throne = Min + FIntPoint(2,3);
	const FIntPoint Spawn = Min + FIntPoint(1,2);
	Layout.bCastleInterior = true;
	Layout.Rooms.Add(FDungeonRoom{Min, {4,4}, Spawn, INDEX_NONE});
	Layout.RelicCell = Grid.ToIndex(Throne);
	Layout.LairCell = Grid.ToIndex(Spawn);
	Layout.EntranceCell = Grid.ToIndex(Min + FIntPoint(1,0));
	Layout.RelicStructureID = PlaceStructure(EDungeonStructureType::Relic, Throne);
	Grid.MarkAllChunksVisualDirty();
	return Layout.RelicStructureID != INDEX_NONE && !SpawnUnit(Guard, Grid.CellCenter(Spawn), true).IsNull();
}

const TCHAR* FDungeonSimulation::RoomError(int32 Kind, FIntPoint Min, bool bRotate) const
{
	if (Layout.Rooms.IsEmpty() || !RoomTypes().IsValidIndex(Kind) ||
		GameState == EDungeonGameState::Won || GameState == EDungeonGameState::Lost)
	{
		return TEXT("Building unavailable");
	}
	const auto& Spec = RoomTypes()[Kind];
	FIntPoint Size = Spec.Size;
	if (bRotate) Swap(Size.X, Size.Y);
	if (!Grid.IsInBounds(Min) || !Grid.IsInBounds(Min + Size - FIntPoint(1,1))) return TEXT("Outside the grid");
	if (!CanAfford(Spec.Stone, 0)) return TEXT("Need more stone");

	bool bConnected = false;
	for (int32 Y = 0; Y < Size.Y; ++Y)
	{
		for (int32 X = 0; X < Size.X; ++X)
		{
			const FIntPoint Cell = Min + FIntPoint(X,Y);
			const auto& Tile = Grid.GetCell(Grid.ToIndex(Cell));
			if (Tile.GetTerrain() != EDungeonTerrainType::ReinforcedRock || Tile.StructureID != INDEX_NONE)
				return TEXT("Already occupied");
			for (FIntPoint D : {FIntPoint(-1,0), FIntPoint(1,0), FIntPoint(0,-1), FIntPoint(0,1)})
			{
				bConnected |= Grid.IsInBounds(Cell+D) && Grid.IsWalkable(Cell+D);
			}
		}
	}
	return bConnected ? nullptr : TEXT("Touch an open castle edge");
}

bool FDungeonSimulation::BuildRoom(int32 Kind, FIntPoint Min, bool bRotate)
{
	if (RoomError(Kind, Min, bRotate)) return false;
	const auto& Spec = RoomTypes()[Kind];
	FIntPoint Size = Spec.Size;
	if (bRotate) Swap(Size.X, Size.Y);
	const FIntPoint Spawn = Min + FIntPoint(Size.X/2, Size.Y/2);
	TrySpend(Spec.Stone, 0);
	for (int32 Y = 0; Y < Size.Y; ++Y)
	{
		for (int32 X = 0; X < Size.X; ++X)
		{
			Grid.SetTerrain(Min + FIntPoint(X,Y), EDungeonTerrainType::StoneFloor);
			if (Spec.Effect == EDungeonRoomEffect::Speed || Spec.Effect == EDungeonRoomEffect::Healing)
			{
				Layout.LocalEffects.Add(Grid.ToIndex(Min + FIntPoint(X,Y)), Spec.Effect);
			}
		}
	}
	Layout.Rooms.Add(FDungeonRoom{Min, Size, Spawn, Kind});
	constexpr int32 MaxStacks = 5;
	if (Spec.Effect == EDungeonRoomEffect::StoneIncome)
	{
		Layout.StoneIncomeTicks.Add(0);
	}
	if (Spec.Effect == EDungeonRoomEffect::Income && Layout.TreasuryTicks.Num() < MaxStacks)
	{
		Layout.TreasuryTicks.Add(0);
	}
	if (Spec.Effect == EDungeonRoomEffect::Health || Spec.Effect == EDungeonRoomEffect::Attack)
	{
		int32& Count = Spec.Effect == EDungeonRoomEffect::Health ? Layout.Bedrooms : Layout.Barracks;
		if (Count < MaxStacks)
		{
			++Count;
			for (int32 Slot = 0; Slot < Units.GetCapacity(); ++Slot)
			{
				if (!Units.IsSlotActive(Slot) || Units.Brain[Slot].bDying || Units.Brain[Slot].Faction != EDungeonFaction::Monster) continue;
				const auto* Record = Characters.Find(Units.Brain[Slot].CharacterIndex);
				RefreshRoomStats(Slot, Record ? FDungeonCharacterManager::LevelMultiplier(Record->Level) : 1.f);
			}
		}
	}
	// Extend the approach when the player builds directly south of the gate.
	const FIntPoint Gate = Grid.ToPoint(Layout.EntranceCell);
	if (Min.Y + Size.Y == Gate.Y && Gate.X >= Min.X && Gate.X < Min.X + Size.X)
	{
		Grid.MarkAllChunksVisualDirty();
		Layout.EntranceCell = Grid.ToIndex(Gate.X, Min.Y);
	}
	return true;
}

void FDungeonSimulation::RefreshRoomStats(int32 Slot, float LevelScale)
{
	const auto& Brain = Units.Brain[Slot];
	const auto* Def = GetDefinition(Brain.DefIndex);
	if (!Def || Brain.Faction != EDungeonFaction::Monster) return;
	auto& Combat = Units.Combat[Slot];
	const float OldMax = Combat.MaxHealth;
	Combat.MaxHealth = Def->MaxHealth * LevelScale * (1.f + 0.1f * Layout.Bedrooms);
	Combat.CurrentHealth = FMath::Min(Combat.MaxHealth, Combat.CurrentHealth + (Combat.MaxHealth - OldMax));
	const float Bonus = Brain.Role == EDungeonUnitRole::Worker ? 0.f : 0.15f * Layout.Barracks;
	Combat.AttackDamage = Def->Damage * LevelScale * (1.f + Bonus);
}

void FDungeonSimulation::UpdateRoomEffects()
{
	const int32 TicksPerSecond = FMath::RoundToInt(1.f / StepSeconds);
	int32 StoneProduced = 0;
	for (int32& Ticks : Layout.StoneIncomeTicks)
	{
		if (++Ticks >= TicksPerSecond)
		{
			Ticks = 0;
			++StoneProduced;
		}
	}
	if (StoneProduced > 0) AddResources(StoneProduced, 0);
	for (int32& Ticks : Layout.TreasuryTicks)
	{
		if (++Ticks >= FMath::RoundToInt(10.f / StepSeconds))
		{
			Ticks = 0;
			AddResources(0, 5);
		}
	}
	if (Layout.LocalEffects.IsEmpty()) return;
	for (int32 Slot = 0; Slot < Units.GetCapacity(); ++Slot)
	{
		if (!Units.IsSlotActive(Slot) || Units.Brain[Slot].bDying || Units.Brain[Slot].Faction != EDungeonFaction::Monster) continue;
		auto& Move = Units.Movement[Slot];
		const auto* Effect = Layout.LocalEffects.Find(Move.CurrentCell);
		const auto* Def = GetDefinition(Units.Brain[Slot].DefIndex);
		if (!Def) continue;
		Move.MovementSpeed = Def->MoveSpeed * (Effect && *Effect == EDungeonRoomEffect::Speed ? 1.2f : 1.f);
		if (Effect && *Effect == EDungeonRoomEffect::Healing)
		{
			auto& Combat = Units.Combat[Slot];
			Combat.CurrentHealth = FMath::Min(Combat.MaxHealth, Combat.CurrentHealth + Combat.MaxHealth * 0.03f * StepSeconds);
		}
	}
}
