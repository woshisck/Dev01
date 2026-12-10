#include "Smuggling/YogNpcCharacter.h"

#include "Character/PlayerCharacterBase.h"
#include "Component/InteractPromptComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Smuggling/YogConversationSubsystem.h"
#include "Smuggling/YogReputationSubsystem.h"

AYogNpcCharacter::AYogNpcCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

	InteractBox = CreateDefaultSubobject<UBoxComponent>(TEXT("InteractBox"));
	InteractBox->SetupAttachment(GetCapsuleComponent());
	InteractBox->InitBoxExtent(FVector(150.f, 150.f, 100.f));
	InteractBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractBox->SetCollisionObjectType(ECC_WorldDynamic);
	InteractBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	InteractBox->SetGenerateOverlapEvents(true);

	InteractPromptComp = CreateDefaultSubobject<UInteractPromptComponent>(TEXT("InteractPromptComp"));
}

void AYogNpcCharacter::BeginPlay()
{
	Super::BeginPlay();

	InteractBox->OnComponentBeginOverlap.AddDynamic(this, &AYogNpcCharacter::OnInteractBoxBeginOverlap);
	InteractBox->OnComponentEndOverlap.AddDynamic(this, &AYogNpcCharacter::OnInteractBoxEndOverlap);

	if (UYogConversationSubsystem* Conversation = UYogConversationSubsystem::GetConversationSubsystem(this))
	{
		Conversation->OnConversationEnded.AddDynamic(this, &AYogNpcCharacter::HandleConversationEnded);
	}

	if (NpcId.IsNone())
	{
		UE_LOG(LogYogSmuggling, Warning, TEXT("%s has no NpcId; talking to it does nothing."), *GetNameSafe(this));
	}
}

void AYogNpcCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (APlayerCharacterBase* Player = NearbyPlayer.Get())
	{
		Player->UnregisterInteractable(this);
	}
	NearbyPlayer.Reset();

	if (UYogConversationSubsystem* Conversation = UYogConversationSubsystem::GetConversationSubsystem(this))
	{
		Conversation->OnConversationEnded.RemoveDynamic(this, &AYogNpcCharacter::HandleConversationEnded);
		// A streamed-out room must not leave the player stuck talking to a vanished NPC.
		if (Conversation->GetConversationNpcActor() == this)
		{
			Conversation->EndConversation();
		}
	}
	Super::EndPlay(EndPlayReason);
}

FText AYogNpcCharacter::GetNpcDisplayName() const
{
	const UYogReputationSubsystem* Reputation = UYogReputationSubsystem::GetReputationSubsystem(this);
	return Reputation ? Reputation->GetNpcDisplayName(NpcId) : FText::FromName(NpcId);
}

bool AYogNpcCharacter::CanInteract(const APlayerCharacterBase* Player) const
{
	const UYogConversationSubsystem* Conversation = UYogConversationSubsystem::GetConversationSubsystem(this);
	return !NpcId.IsNone() && Conversation && !Conversation->IsInConversation();
}

void AYogNpcCharacter::TryInteract(APlayerCharacterBase* Player)
{
	UYogConversationSubsystem* Conversation = UYogConversationSubsystem::GetConversationSubsystem(this);
	if (!Conversation || !CanInteract(Player))
	{
		return;
	}

	if (bFacePlayerOnTalk && Player)
	{
		FVector ToPlayer = Player->GetActorLocation() - GetActorLocation();
		ToPlayer.Z = 0.f;
		if (ToPlayer.SizeSquared() > KINDA_SMALL_NUMBER)
		{
			SetActorRotation(ToPlayer.Rotation());
		}
	}

	const bool bStarted = ConversationOverride.IsNone()
		? Conversation->StartConversationWithNpc(NpcId, this)
		: Conversation->StartConversation(ConversationOverride, NpcId, this);
	if (bStarted)
	{
		ShowInteractPrompt(false);
	}
}

void AYogNpcCharacter::OnInteractBoxBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                                 UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
                                                 bool bFromSweep, const FHitResult& SweepHitResult)
{
	APlayerCharacterBase* Player = Cast<APlayerCharacterBase>(OtherActor);
	if (!Player)
	{
		return;
	}
	NearbyPlayer = Player;
	Player->RegisterInteractable(this);
	ShowInteractPrompt(CanInteract(Player));
}

void AYogNpcCharacter::OnInteractBoxEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                               UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	APlayerCharacterBase* Player = Cast<APlayerCharacterBase>(OtherActor);
	if (!Player)
	{
		return;
	}
	Player->UnregisterInteractable(this);
	if (NearbyPlayer.Get() == Player)
	{
		NearbyPlayer.Reset();
	}
	ShowInteractPrompt(false);
}

void AYogNpcCharacter::HandleConversationEnded(FName ConversationId, FName Npc)
{
	if (APlayerCharacterBase* Player = NearbyPlayer.Get())
	{
		ShowInteractPrompt(CanInteract(Player));
	}
}
