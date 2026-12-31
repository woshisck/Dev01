#pragma once

#include "CoreMinimal.h"
#include "DungeonRTS/DungeonTypes.h"

/** Per-chunk bookkeeping. Revisions let renderers and navigation rebuild only what changed. */
struct FDungeonChunk
{
	uint32 NavigationRevision = 0;
	uint32 VisualRevision = 0;
	uint32 OccupancyRevision = 0;

	bool bNavigationDirty = false;
	bool bVisualDirty = false;
};

/**
 * Authoritative dungeon data: flat cell array, chunk revisions and the only mutation API.
 *
 * Positions everywhere in the simulation are world-space XY in centimetres. The grid origin is the
 * outer corner of cell (0,0); cells extend along +X and +Y.
 *
 * Plain C++ so it can be tested without a world. Terrain and structures are independent: a structure
 * only adds flags on top of the terrain flags and removing it restores the terrain flags.
 */
class DEVKIT_API FDungeonGrid
{
public:
	void Initialize(int32 InWidth, int32 InHeight, int32 InLayers, float InCellSize, const FVector2D& InOrigin, int32 InChunkSize);

	bool IsInitialized() const { return Cells.Num() > 0; }

	int32 GetWidth() const { return Width; }
	int32 GetHeight() const { return Height; }
	int32 GetLayers() const { return Layers; }
	int32 GetCellCountPerLayer() const { return Width * Height; }
	int32 GetCellCount() const { return Cells.Num(); }
	float GetCellSize() const { return CellSize; }
	const FVector2D& GetOrigin() const { return Origin; }
	int32 GetChunkSize() const { return ChunkSize; }

	bool IsInBounds(int32 X, int32 Y, int32 Layer = 0) const
	{
		return X >= 0 && Y >= 0 && Layer >= 0 && X < Width && Y < Height && Layer < Layers;
	}

	bool IsInBounds(const FIntPoint& Cell) const { return IsInBounds(Cell.X, Cell.Y, 0); }

	/** Unchecked. Callers validate with IsInBounds first. */
	int32 ToIndex(int32 X, int32 Y, int32 Layer = 0) const { return X + Y * Width + Layer * Width * Height; }
	int32 ToIndex(const FIntPoint& Cell) const { return ToIndex(Cell.X, Cell.Y, 0); }
	int32 ToIndex(const FDungeonGridCoord& Coord) const { return ToIndex(Coord.X, Coord.Y, Coord.Layer); }

	FIntPoint ToPoint(int32 Index) const
	{
		if (Index >= Width * Height * Layers) return ExtraPoints[Index - Width * Height * Layers];
		const int32 InLayer = Index % GetCellCountPerLayer();
		return FIntPoint(InLayer % Width, InLayer / Width);
	}

	const FDungeonGridCell& GetCell(int32 Index) const { return Cells[Index]; }

	/** Null when the cell is outside the grid. */
	const FDungeonGridCell* FindCell(const FIntPoint& Cell) const;

	FVector2f CellCenter(const FIntPoint& Cell) const;
	FVector2f CellMin(const FIntPoint& Cell) const;

	/** Floor conversion. The result may be outside the grid, check IsInBounds. */
	FIntPoint PosToCell(const FVector2f& Pos) const;

	bool IsWalkable(int32 Index) const;
	bool IsWalkable(const FIntPoint& Cell) const;
	bool BlocksMovement(int32 Index) const;
	bool BlocksVision(int32 Index) const;

	bool HasLineOfSight(const FVector2f& From, const FVector2f& To, int32 StartNode = INDEX_NONE, int32 EndNode = INDEX_NONE) const;

	// Thin walls on cell edges. Dir is one of the four cardinal unit offsets.

	bool HasWall(const FIntPoint& Cell, const FIntPoint& Dir) const;

	/** Sets or clears the wall on the edge shared by Cell and Cell + Dir. */
	void SetWall(const FIntPoint& Cell, const FIntPoint& Dir, bool bWall);

	/** Floor height in cm relative to the base floor. Zero outside the grid. */
	float GetFloorHeight(const FIntPoint& Cell) const { return IsInBounds(Cell) ? Heights[ToIndex(Cell)] : 0.f; }
	void SetFloorHeight(const FIntPoint& Cell, float InHeight);
	/** Every height in use, highest first. */
	const TArray<float>& GetHeightLevels() const { return HeightLevels; }

	/** False when a wall separates two adjacent cells. Does not check the cells themselves. */
	bool CanStep(const FIntPoint& From, const FIntPoint& To) const;
	// An overlapping deck has its own navigation node, linked only within its room and at doors.
	int32 AddDeck(FIntPoint Point, float Z);
	int32 DeckAt(FIntPoint Point, float Z) const;
	int32 TopDeck(FIntPoint Point) const;
	bool HasDecks() const { return !ExtraPoints.IsEmpty(); }
	bool IsRoomNode(int32 Node) const { return DeckLinks.Contains(Node); }
	float NodeHeight(int32 Index) const { return Heights.IsValidIndex(Index) ? Heights[Index] : 0.f; }
	void LinkDecks(int32 A, int32 B);
	int32 NextNode(int32 From, FIntPoint To) const;
	bool HasClearance(FIntPoint Cell, float Z, float Clearance) const;

	// Controlled modifications. Each returns false when validation rejects the change.

	/** Fails when a structure occupies the cell. */
	bool SetTerrain(const FIntPoint& Cell, EDungeonTerrainType Type, uint16 Durability = 0);

	/** Fails when the cell is out of bounds or already holds a structure. */
	bool SetStructure(const FIntPoint& Cell, int32 StructureID, EDungeonCellFlags AddFlags);

	bool ClearStructure(const FIntPoint& Cell);

	/** Reserved / Claimed style markers. Does not touch navigation. */
	void SetMetaFlag(const FIntPoint& Cell, EDungeonCellFlags Flag, bool bSet);

	void SetOwner(const FIntPoint& Cell, uint8 OwnerID);

	/** For state that changes route costs without changing flags, such as a trap becoming known. */
	void InvalidateNavigation(const FIntPoint& Cell);

	uint32 GetRevision() const { return GridRevision; }
	uint32 GetNavigationRevision() const { return NavigationRevision; }

	int32 GetChunkCountX() const { return ChunkCountX; }
	int32 GetChunkCountY() const { return ChunkCountY; }
	int32 GetChunkCount() const { return Chunks.Num(); }
	int32 GetChunkIndexForCell(const FIntPoint& Cell) const;
	const FDungeonChunk& GetChunk(int32 ChunkIndex) const { return Chunks[ChunkIndex]; }
	void GetChunkCellRange(int32 ChunkIndex, FIntPoint& OutMin, FIntPoint& OutMaxExclusive) const;

	/** Returns visual-dirty chunks and clears their flag. */
	void ConsumeDirtyVisualChunks(TArray<int32>& OutChunks);
	void MarkAllChunksVisualDirty();

	/** Cells changed since the last drain, in modification order. */
	void DrainChangedCells(TArray<int32>& OutCells);

	static uint16 BaseFlagsForTerrain(EDungeonTerrainType Type);
	static uint16 BaseMoveCostForTerrain(EDungeonTerrainType Type);

private:
	static constexpr uint16 MetaFlagMask = static_cast<uint16>(EDungeonCellFlags::Reserved) | static_cast<uint16>(EDungeonCellFlags::Claimed);

	void MarkCellChanged(int32 Index, bool bNavigationRelevant);

	int32 Width = 0;
	int32 Height = 0;
	int32 Layers = 1;
	int32 ChunkSize = 16;
	int32 ChunkCountX = 0;
	int32 ChunkCountY = 0;
	float CellSize = 200.f;
	FVector2D Origin = FVector2D::ZeroVector;

	uint32 GridRevision = 0;
	uint32 NavigationRevision = 0;

	TArray<FDungeonGridCell> Cells;
	/** One bit per cardinal side of each cell. */
	TArray<uint8> Walls;
	TArray<float> Heights;
	TArray<FIntPoint> ExtraPoints;
	TMultiMap<int32, int32> ExtraNodes;
	TMap<int32, TArray<int32>> DeckLinks;
	TArray<float> HeightLevels;
	TArray<FDungeonChunk> Chunks;
	TArray<int32> PendingChangedCells;
};
