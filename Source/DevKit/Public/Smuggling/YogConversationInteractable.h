#pragma once

#include "CoreMinimal.h"
#include "Character/YogInteractable.h"
#include "GameFramework/Actor.h"
#include "YogConversationInteractable.generated.h"

class APlayerCharacterBase;
class UBoxComponent;
class UInteractPromptComponent;
class UPrimitiveComponent;
class UStaticMeshComponent;

/**
 * Any object the player can hold-interact with to start a conversation: a terminal, a radio, a
 * notice board, a crate with a note. Same interact key, prompt and priority rules as
 * AYogNpcCharacter, but with no character attached. Give it a mesh in the details panel or in a
 * Blueprint subclass.
 *
 * NpcId names the NPC row that speaks (trust, faction and demands use it), so the object can be a
 * mouthpiece for a person who is not in the level.
 */
UCLASS()
class DEVKIT_API AYogConversationInteractable : public AActor, public IYogInteractable
{
	GENERATED_BODY()

public:
	AYogConversationInteractable();

	/** Row name in the NPC table. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Conversation")
	FName NpcId;

	/** Starts this conversation instead of the NPC row's. None = use the row. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Conversation")
	FName ConversationOverride;

	/** Skip the dialogue and open NpcId's demand board directly (a notice board). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Conversation")
	bool bOpenDemandBoardOnly = false;

	/** The conversation or board can run only once per level load. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Conversation")
	bool bSingleUse = false;

	/** Show or hide the prompt and block interaction, e.g. from a Lua map script. */
	UFUNCTION(BlueprintCallable, Category = "Conversation")
	void SetInteractionEnabled(bool bEnabled);

	// ~ IYogInteractable
	virtual void TryInteract(APlayerCharacterBase* Player) override;
	virtual int32 GetInteractPriority() const override { return YogInteractPriority::Npc; }
	virtual bool CanInteract(const APlayerCharacterBase* Player) const override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Conversation")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Conversation")
	TObjectPtr<UBoxComponent> InteractBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Conversation")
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

	UFUNCTION()
	void HandleDemandBoardChanged(FName Npc, bool bOpen);

private:
	void RefreshPrompt();

	TWeakObjectPtr<APlayerCharacterBase> NearbyPlayer;
	bool bInteractionEnabled = true;
	bool bUsed = false;
};
