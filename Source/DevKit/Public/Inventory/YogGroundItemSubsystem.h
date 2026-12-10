#pragma once

#include "CoreMinimal.h"
#include "InstanceDataTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "YogGroundItemSubsystem.generated.h"

class APawn;
class UInstancedStaticMeshComponent;
class UStaticMesh;
class UYogItemBackpackComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FYogGroundItemCollectedSignature, FName, Item, int32, Count, APawn*, Collector);

/**
 * Items lying on the ground, kept as plain data instead of one actor each.
 *
 * Every ground item is one instance in an instanced static mesh (one component per mesh type, all on
 * a single hidden host actor), so a hundred dropped stacks cost a handful of draw calls and no
 * collision. Pickup is a distance check from each player pawn through a coarse spatial hash, done a
 * few times per second: walk within GroundItemPickupRadius and the stack goes into the backpack and
 * its instance is removed. Whatever does not fit stays on the ground.
 */
UCLASS()
class DEVKIT_API UYogGroundItemSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Ground Items", meta = (WorldContext = "WorldContextObject"))
	static UYogGroundItemSubsystem* GetGroundItems(const UObject* WorldContextObject);

	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/**
	 * Puts Item x Count on the ground at Location (snapped down onto the floor). IgnoredUntilLeft
	 * cannot collect it until it has walked out of pickup range, so a stack dropped at the player's
	 * feet stays dropped. Returns the ground item id, 0 on failure.
	 */
	UFUNCTION(BlueprintCallable, Category = "Ground Items")
	int32 DropItem(FName Item, int32 Count, FVector Location, APawn* IgnoredUntilLeft = nullptr);

	UFUNCTION(BlueprintCallable, Category = "Ground Items")
	bool RemoveGroundItem(int32 GroundItemId);

	UFUNCTION(BlueprintPure, Category = "Ground Items")
	int32 GetGroundItemNum() const { return Items.Num(); }

	/** For pickup sound / VFX. Count may be less than the stack when the backpack was nearly full. */
	UPROPERTY(BlueprintAssignable, Category = "Ground Items")
	FYogGroundItemCollectedSignature OnGroundItemCollected;

private:
	struct FGroundItem
	{
		int32 Id = 0;
		FName Item;
		int32 Count = 0;
		FVector Location = FVector::ZeroVector;
		FIntPoint Cell = FIntPoint::ZeroValue;
		double CollectableAt = 0.0;
		TWeakObjectPtr<APawn> IgnoredPawn;
		TWeakObjectPtr<UInstancedStaticMeshComponent> Visual;
		FPrimitiveInstanceId InstanceId;
	};

	FIntPoint CellOf(const FVector& Location) const;
	FVector SnapToFloor(const FVector& Location) const;
	UInstancedStaticMeshComponent* GetVisualFor(FName Item, float& OutScale, float& OutLift);
	void CollectNear(APawn* Pawn, double Now);
	void ReleaseIgnoredPawns();
	void RemoveInternal(int32 Id);
	void DrawDebug() const;

	static UYogItemBackpackComponent* FindBackpack(const APawn* Pawn);

	TMap<int32, FGroundItem> Items;
	TMap<FIntPoint, TArray<int32>> CellIndex;
	TSet<int32> ItemsIgnoringAPawn;

	UPROPERTY()
	TObjectPtr<AActor> VisualHost;

	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Visuals;

	int32 NextId = 1;
	float CheckAccumulator = 0.f;
};
