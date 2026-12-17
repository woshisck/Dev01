#pragma once

#include "CoreMinimal.h"
#include "Character/YogInteractable.h"
#include "GameFramework/Actor.h"
#include "YogTradeStation.generated.h"

class APlayerCharacterBase;
class UBoxComponent;
class UInteractPromptComponent;
class UPrimitiveComponent;
class UStaticMeshComponent;
class UYogTradeComponent;

/**
 * A ready-made trading object: give it a mesh, fill the Trade component's price list and its
 * InitialItems (the stock), place it. Hold interact opens the trade panel. Use it for a vending
 * machine, a market counter or a crate.
 *
 * Only the interaction lives here; the trade rules and the stock grid are both in
 * UYogTradeComponent. To make a character trade, add that component to it and offer trading as a
 * conversation option instead.
 */
UCLASS()
class DEVKIT_API AYogTradeStation : public AActor, public IYogInteractable
{
	GENERATED_BODY()

public:
	AYogTradeStation();

	UFUNCTION(BlueprintCallable, Category = "Trade")
	void SetInteractionEnabled(bool bEnabled);

	UFUNCTION(BlueprintPure, Category = "Trade")
	UYogTradeComponent* GetTrade() const { return Trade; }

	// ~ IYogInteractable
	virtual void TryInteract(APlayerCharacterBase* Player) override;
	virtual int32 GetInteractPriority() const override { return YogInteractPriority::Shop; }
	virtual bool CanInteract(const APlayerCharacterBase* Player) const override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Trade")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Trade")
	TObjectPtr<UBoxComponent> InteractBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Trade")
	TObjectPtr<UInteractPromptComponent> InteractPromptComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Trade")
	TObjectPtr<UYogTradeComponent> Trade;

	UFUNCTION()
	void OnInteractBoxBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	                               UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
	                               bool bFromSweep, const FHitResult& SweepHitResult);

	UFUNCTION()
	void OnInteractBoxEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	                             UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	UFUNCTION()
	void HandleTradeOpenStateChanged();

private:
	void RefreshPrompt();

	TWeakObjectPtr<APlayerCharacterBase> NearbyPlayer;
	bool bInteractionEnabled = true;
};
