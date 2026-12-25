#pragma once

#include "CoreMinimal.h"
#include "DungeonRTS/DungeonTypes.h"

class FDungeonGrid;
class FDungeonStructureStore;

/**
 * Traversal capabilities shared by a class of units. Units with the same profile share flow fields,
 * so profiles are few and fixed rather than one per unit.
 */
struct FDungeonNavProfile
{
	float Radius = 35.f;
	float MoveSpeed = 320.f;

	/** Damage per second against walls. Zero means walls are impassable. */
	float SiegeDPS = 0.f;

	/** Damage per second against closed gates. Zero means closed gates are impassable. */
	float GateDPS = 0.f;

	/** Extra seconds charged for each revealed trap cell on a route. */
	float DangerPenalty = 6.f;
};

enum class ENavCellClass : uint8
{
	Open,
	Breach,
	Blocked
};

/** Cost of entering a cell, split so breach time is not scaled by the diagonal factor. */
struct FDungeonNavCost
{
	ENavCellClass Class = ENavCellClass::Blocked;
	float MoveSeconds = 0.f;
	float BreachSeconds = 0.f;
};

struct FDungeonNavStep
{
	int32 Cell = INDEX_NONE;
	ENavigationAction Action = ENavigationAction::Move;
};

struct FDungeonPath
{
	TArray<FDungeonNavStep> Steps;
	uint32 Revision = 0;
	int32 GoalCell = INDEX_NONE;
	bool bInUse = false;
};

struct FDungeonPathRequest
{
	FUnitHandle Unit;
	int32 StartCell = INDEX_NONE;
	int32 GoalCell = INDEX_NONE;
	int32 ProfileID = 0;

	/** Lets the requester discard results that were superseded by a newer request. */
	uint32 Serial = 0;

	/** True when the goal is an occupied cell (relic, wall) the unit only needs to reach attack range of. */
	bool bGoalIsTarget = false;
};

/** Shared cost-to-go and next-step field toward one target cell for one profile. */
struct FDungeonFlowField
{
	int32 TargetCell = INDEX_NONE;
	int32 ProfileID = 0;
	uint32 Revision = 0;
	double BuiltAtTime = 0.0;
	double LastUsedTime = 0.0;

	TArray<float> Integration;
	TArray<int32> NextCell;
	TArray<ENavigationAction> NextAction;
};

/**
 * Grid navigation: siege-aware A*, shared flow fields, a budgeted path request queue and a path pool.
 *
 * A destructible wall is an expensive route rather than an invalid one, but only for profiles that
 * can breach. Costs are seconds: movement time plus breach time plus danger.
 */
class DEVKIT_API FDungeonNavigation
{
public:
	// Exported classes get their implicit copy members instantiated by MSVC, and FlowFields owns unique pointers.
	FDungeonNavigation() = default;
	FDungeonNavigation(const FDungeonNavigation&) = delete;
	FDungeonNavigation& operator=(const FDungeonNavigation&) = delete;

	void Initialize(const FDungeonGrid* InGrid, const FDungeonStructureStore* InStructures);

	int32 RegisterProfile(const FDungeonNavProfile& Profile);
	const FDungeonNavProfile& GetProfile(int32 ProfileID) const;
	int32 GetProfileCount() const { return Profiles.Num(); }

	FDungeonNavCost GetCellCost(int32 Cell, const FDungeonNavProfile& Profile) const;

	/** Synchronous search. Production code goes through the request queue instead. */
	bool FindPath(int32 StartCell, int32 GoalCell, int32 ProfileID, bool bGoalIsTarget, FDungeonPath& OutPath);

	// Path pool

	int32 AllocatePath();
	FDungeonPath* GetPath(int32 PathID);
	void FreePath(int32 PathID);
	int32 GetActivePathCount() const { return ActivePaths; }

	// Request queue

	void EnqueueRequest(const FDungeonPathRequest& Request);
	int32 GetPendingRequestCount() const { return RequestQueue.Num() - RequestHead; }

	/** Serves requests until the time budget is spent. The callback receives a scratch path it must copy. */
	int32 ProcessRequests(double BudgetSeconds, TFunctionRef<void(const FDungeonPathRequest&, bool, FDungeonPath&)> OnResult);

	// Flow fields

	/** Null when the target is unreachable for every cell, which cannot happen for a valid open target. */
	const FDungeonFlowField* GetFlowField(int32 TargetCell, int32 ProfileID, double SimTime);

	bool FlowStep(const FDungeonFlowField& Field, int32 FromCell, int32& OutNextCell, ENavigationAction& OutAction) const;

	/** Open cells around Center, nearest first. Used for formation slots and spawn points. */
	void CollectOpenCellsNear(int32 CenterCell, int32 Count, TArray<int32>& OutCells) const;

	// Tunables and statistics

	int32 MaxSearchNodes = 40000;
	int32 MaxFlowFields = 6;
	float FlowFieldMinRebuildSeconds = 0.5f;

	int32 StatFlowFieldBuilds = 0;
	int32 StatPathsSolved = 0;
	int32 StatPathsFailed = 0;

private:
	struct FHeapNode
	{
		float Priority = 0.f;
		int32 Cell = INDEX_NONE;

		bool operator<(const FHeapNode& Other) const { return Priority < Other.Priority; }
	};

	bool CanStepDiagonal(int32 FromX, int32 FromY, int32 DX, int32 DY) const;
	bool IsCorridorClear(const FVector2f& From, const FVector2f& To, float Radius) const;
	void SmoothPath(FDungeonPath& Path, int32 StartCell, float Radius) const;
	void BuildFlowField(FDungeonFlowField& Field);

	const FDungeonGrid* Grid = nullptr;
	const FDungeonStructureStore* Structures = nullptr;

	TArray<FDungeonNavProfile> Profiles;

	// A* scratch, reused across searches. Stamps avoid clearing the arrays.
	TArray<float> ScratchG;
	TArray<int32> ScratchParent;
	TArray<uint32> ScratchOpenStamp;
	TArray<uint32> ScratchClosedStamp;
	TArray<FHeapNode> ScratchHeap;
	uint32 SearchStamp = 0;

	TArray<FDungeonPath> PathPool;
	TArray<int32> FreePaths;
	int32 ActivePaths = 0;

	TArray<FDungeonPathRequest> RequestQueue;
	int32 RequestHead = 0;
	FDungeonPath ScratchPath;

	TArray<TUniquePtr<FDungeonFlowField>> FlowFields;
};
