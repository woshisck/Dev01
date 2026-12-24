#include "DungeonRTS/DungeonUnits.h"

FUnitHandle FDungeonUnitStorage::Allocate()
{
	int32 Slot = INDEX_NONE;
	if (FreeList.Num() > 0)
	{
		Slot = FreeList.Pop(EAllowShrinking::No);
	}
	else
	{
		Slot = Generation.Add(1);
		Active.Add(0);
		Movement.AddDefaulted();
		Combat.AddDefaulted();
		Brain.AddDefaulted();
	}

	Active[Slot] = 1;
	Movement[Slot] = FUnitMovementData();
	Combat[Slot] = FUnitCombatData();
	Brain[Slot] = FUnitBrainData();
	++ActiveCount;
	return FUnitHandle(Slot, Generation[Slot]);
}

bool FDungeonUnitStorage::Release(const FUnitHandle& Handle)
{
	if (!IsValid(Handle))
	{
		return false;
	}

	Active[Handle.Index] = 0;
	++Generation[Handle.Index];
	FreeList.Add(Handle.Index);
	--ActiveCount;
	return true;
}

bool FDungeonUnitStorage::IsValid(const FUnitHandle& Handle) const
{
	return Generation.IsValidIndex(Handle.Index)
		&& Active[Handle.Index] != 0
		&& Generation[Handle.Index] == Handle.Generation;
}

FUnitHandle FDungeonUnitStorage::MakeHandle(int32 Slot) const
{
	return Generation.IsValidIndex(Slot) ? FUnitHandle(Slot, Generation[Slot]) : FUnitHandle();
}

void FDungeonUnitStorage::Reset()
{
	Movement.Reset();
	Combat.Reset();
	Brain.Reset();
	Generation.Reset();
	Active.Reset();
	FreeList.Reset();
	ActiveCount = 0;
}

// Character manager

static const TCHAR* const GoblinNameStarts[] = { TEXT("Grik"), TEXT("Snag"), TEXT("Mur"), TEXT("Zib"), TEXT("Narg"), TEXT("Brak"), TEXT("Skel"), TEXT("Dren") };
static const TCHAR* const GoblinNameEnds[] = { TEXT("nak"), TEXT("ba"), TEXT("gul"), TEXT("tik"), TEXT("mo"), TEXT("rax"), TEXT("zu"), TEXT("ok") };

int32 FDungeonCharacterManager::CreateRecord(int32 DefIndex, const FDungeonUnitDefData& Def, FRandomStream& Random)
{
	FMonsterCharacterRecord Record;
	Record.PersistentID = FGuid::NewGuid();
	Record.UnitDefinitionID = DefIndex;

	const int32 StartCount = UE_ARRAY_COUNT(GoblinNameStarts);
	const int32 EndCount = UE_ARRAY_COUNT(GoblinNameEnds);
	Record.GivenName = FString::Printf(TEXT("%s%s"), GoblinNameStarts[Random.RandRange(0, StartCount - 1)], GoblinNameEnds[Random.RandRange(0, EndCount - 1)]);

	Record.Aggression = FMath::Clamp(Def.Aggression + Random.FRandRange(-0.2f, 0.2f), 0.f, 1.f);
	Record.Courage = FMath::Clamp(Def.Courage + Random.FRandRange(-0.2f, 0.2f), 0.f, 1.f);
	Record.Greed = FMath::Clamp(Def.Greed + Random.FRandRange(-0.2f, 0.2f), 0.f, 1.f);

	return Records.Add(Record);
}

FMonsterCharacterRecord* FDungeonCharacterManager::Find(int32 Index)
{
	return Records.IsValidIndex(Index) ? &Records[Index] : nullptr;
}

const FMonsterCharacterRecord* FDungeonCharacterManager::Find(int32 Index) const
{
	return Records.IsValidIndex(Index) ? &Records[Index] : nullptr;
}

bool FDungeonCharacterManager::AddExperience(int32 Index, int32 Amount)
{
	FMonsterCharacterRecord* Record = Find(Index);
	if (!Record || Record->bDead || Amount <= 0)
	{
		return false;
	}

	Record->Experience += Amount;
	bool bLeveled = false;
	while (Record->Level < 20 && Record->Experience >= ExperienceForNextLevel(Record->Level))
	{
		Record->Experience -= ExperienceForNextLevel(Record->Level);
		++Record->Level;
		bLeveled = true;
	}
	return bLeveled;
}

int32 FDungeonCharacterManager::ExperienceForNextLevel(int32 Level)
{
	return 40 + 30 * (FMath::Max(1, Level) - 1);
}

float FDungeonCharacterManager::LevelMultiplier(int32 Level)
{
	return 1.f + 0.12f * static_cast<float>(FMath::Max(1, Level) - 1);
}

int32 FDungeonCharacterManager::CountAlive() const
{
	int32 Alive = 0;
	for (const FMonsterCharacterRecord& Record : Records)
	{
		if (!Record.bDead)
		{
			++Alive;
		}
	}
	return Alive;
}

// Spatial grid

void FDungeonSpatialGrid::Initialize(const FVector2D& InOrigin, const FVector2D& InExtent, float InCellSize)
{
	Origin = InOrigin;
	CellSize = FMath::Max(50.f, InCellSize);
	BucketsX = FMath::Max(1, FMath::CeilToInt(static_cast<float>(InExtent.X) / CellSize));
	BucketsY = FMath::Max(1, FMath::CeilToInt(static_cast<float>(InExtent.Y) / CellSize));
	BucketStart.SetNumZeroed(BucketsX * BucketsY + 1);
	Entries.Reset();
}

int32 FDungeonSpatialGrid::ToBucket(const FVector2f& Pos) const
{
	const int32 X = FMath::Clamp(FMath::FloorToInt((Pos.X - static_cast<float>(Origin.X)) / CellSize), 0, BucketsX - 1);
	const int32 Y = FMath::Clamp(FMath::FloorToInt((Pos.Y - static_cast<float>(Origin.Y)) / CellSize), 0, BucketsY - 1);
	return X + Y * BucketsX;
}

void FDungeonSpatialGrid::Rebuild(const FDungeonUnitStorage& Units)
{
	if (BucketsX <= 0)
	{
		return;
	}

	const int32 Capacity = Units.GetCapacity();
	ScratchBucket.SetNumUninitialized(Capacity, EAllowShrinking::No);

	FMemory::Memzero(BucketStart.GetData(), BucketStart.Num() * sizeof(int32));

	for (int32 Slot = 0; Slot < Capacity; ++Slot)
	{
		if (!Units.IsSlotActive(Slot))
		{
			ScratchBucket[Slot] = INDEX_NONE;
			continue;
		}

		const int32 Bucket = ToBucket(Units.Movement[Slot].Position);
		ScratchBucket[Slot] = Bucket;
		++BucketStart[Bucket + 1];
	}

	for (int32 Bucket = 0; Bucket < BucketsX * BucketsY; ++Bucket)
	{
		BucketStart[Bucket + 1] += BucketStart[Bucket];
	}

	Entries.SetNumUninitialized(BucketStart.Last(), EAllowShrinking::No);
	ScratchFill.SetNumUninitialized(BucketsX * BucketsY, EAllowShrinking::No);
	for (int32 Bucket = 0; Bucket < BucketsX * BucketsY; ++Bucket)
	{
		ScratchFill[Bucket] = BucketStart[Bucket];
	}

	for (int32 Slot = 0; Slot < Capacity; ++Slot)
	{
		if (ScratchBucket[Slot] != INDEX_NONE)
		{
			Entries[ScratchFill[ScratchBucket[Slot]]++] = Slot;
		}
	}
}
