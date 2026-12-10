#pragma once

#include "CoreMinimal.h"
#include "Character/YogInteractable.h"
#include "GameFramework/Character.h"
#include "YogNpcCharacter.generated.h"

class APlayerCharacterBase;
class UBoxComponent;
class UInteractPromptComponent;
class UPrimitiveComponent;

/**
 * A talkable NPC. NpcId points at a row of the NPC table; interacting starts that row's
 * conversation through UYogConversationSubsystem. Give it a mesh and anim class in a Blueprint
 * subclass; it needs no AI to talk.
 */
UCLASS()
class DEVKIT_API AYogNpcCharacter : public ACharacter, public IYogInteractable
{
	GENERATED_BODY()

public:
	AYogNpcCharacter();

	/** Row name in the NPC table. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC")
	FName NpcId;

	/** Starts this conversation instead of the NPC row's. None = use the row. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC")
	FName ConversationOverride;

	/** Turn toward the player when a conversation starts. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC")
	bool bFacePlayerOnTalk = true;

	UFUNCTION(BlueprintPure, Category = "NPC")
	FText GetNpcDisplayName() const;

	// ~ IYogInteractable
	virtual void TryInteract(APlayerCharacterBase* Player) override;
	virtual int32 GetInteractPriority() const override { return YogInteractPriority::Npc; }
	virtual bool CanInteract(const APlayerCharacterBase* Player) const override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Interaction")
	TObjectPtr<UBoxComponent> InteractBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Interaction")
	TObjectPtr<UInteractPromptComponent> InteractPromptComp;

	UFUNCTION()
	void OnInteractBoxBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	                               UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
	                               bool bFromSweep, const FHitResult& SweepHitResult);

	UFUNCTION()
	void OnInteractBoxEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	                             UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	UFUNCTION()
	void HandleConversationEnded(FName ConversationId, FName Npc);

private:
	TWeakObjectPtr<APlayerCharacterBase> NearbyPlayer;
};
