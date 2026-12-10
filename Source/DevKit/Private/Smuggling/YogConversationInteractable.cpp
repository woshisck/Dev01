#include "Smuggling/YogConversationInteractable.h"

#include "Character/PlayerCharacterBase.h"
#include "Component/InteractPromptComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Smuggling/YogConversationSubsystem.h"
#include "Smuggling/YogSmugglingTypes.h"

AYogConversationInteractable::AYogConversationInteractable()
{
	PrimaryActorTick.bCanEverTick = false;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;

	InteractBox = CreateDefaultSubobject<UBoxComponent>(TEXT("InteractBox"));
	InteractBox->SetupAttachment(Mesh);
	InteractBox->InitBoxExtent(FVector(150.f, 150.f, 100.f));
	InteractBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractBox->SetCollisionObjectType(ECC_WorldDynamic);
	InteractBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	InteractBox->SetGenerateOverlapEvents(true);

	InteractPromptComp = CreateDefaultSubobject<UInteractPromptComponent>(TEXT("InteractPromptComp"));
}

void AYogConversationInteractable::BeginPlay()
{
	Super::BeginPlay();

	InteractBox->OnComponentBeginOverlap.AddDynamic(this, &AYogConversationInteractable::OnInteractBoxBeginOverlap);
	InteractBox->OnComponentEndOverlap.AddDynamic(this, &AYogConversationInteractable::OnInteractBoxEndOverlap);

	if (UYogConversationSubsystem* Conversation = UYogConversationSubsystem::GetConversationSubsystem(this))
	{
		Conversation->OnConversationEnded.AddDynamic(this, &AYogConversationInteractable::HandleConversationEnded);
		Conversation->OnDemandBoardChanged.AddDynamic(this, &AYogConversationInteractable::HandleDemandBoardChanged);
	}

	if (NpcId.IsNone())
	{
		UE_LOG(LogYogSmuggling, Warning, TEXT("%s has no NpcId; interacting with it does nothing."), *GetNameSafe(this));
	}
}

void AYogConversationInteractable::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (APlayerCharacterBase* Player = NearbyPlayer.Get())
	{
		Player->UnregisterInteractable(this);
	}
	NearbyPlayer.Reset();

	if (UYogConversationSubsystem* Conversation = UYogConversationSubsystem::GetConversationSubsystem(this))
	{
		Conversation->OnConversationEnded.RemoveDynamic(this, &AYogConversationInteractable::HandleConversationEnded);
		Conversation->OnDemandBoardChanged.RemoveDynamic(this, &AYogConversationInteractable::HandleDemandBoardChanged);
		// A streamed-out room must not leave the player stuck talking to a vanished object.
		if (Conversation->GetConversationNpcActor() == this)
		{
			Conversation->EndConversation();
		}
	}
	Super::EndPlay(EndPlayReason);
}

void AYogConversationInteractable::SetInteractionEnabled(bool bEnabled)
{
	bInteractionEnabled = bEnabled;
	RefreshPrompt();
}

bool AYogConversationInteractable::CanInteract(const APlayerCharacterBase* Player) const
{
	if (NpcId.IsNone() || !bInteractionEnabled || (bSingleUse && bUsed))
	{
		return false;
	}
	const UYogConversationSubsystem* Conversation = UYogConversationSubsystem::GetConversationSubsystem(this);
	return Conversation && !Conversation->IsInConversation() && !Conversation->IsDemandBoardOpen();
}

void AYogConversationInteractable::TryInteract(APlayerCharacterBase* Player)
{
	UYogConversationSubsystem* Conversation = UYogConversationSubsystem::GetConversationSubsystem(this);
	if (!Conversation || !CanInteract(Player))
	{
		return;
	}

	bool bStarted = false;
	if (bOpenDemandBoardOnly)
	{
		Conversation->OpenDemandBoard(NpcId);
		bStarted = Conversation->IsDemandBoardOpen();
	}
	else if (ConversationOverride.IsNone())
	{
		bStarted = Conversation->StartConversationWithNpc(NpcId, this);
	}
	else
	{
		bStarted = Conversation->StartConversation(ConversationOverride, NpcId, this);
	}

	if (bStarted)
	{
		bUsed = true;
		RefreshPrompt();
	}
}

void AYogConversationInteractable::OnInteractBoxBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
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
	RefreshPrompt();
}

void AYogConversationInteractable::OnInteractBoxEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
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

void AYogConversationInteractable::HandleConversationEnded(FName ConversationId, FName Npc)
{
	RefreshPrompt();
}

void AYogConversationInteractable::HandleDemandBoardChanged(FName Npc, bool bOpen)
{
	RefreshPrompt();
}

void AYogConversationInteractable::RefreshPrompt()
{
	const APlayerCharacterBase* Player = NearbyPlayer.Get();
	ShowInteractPrompt(Player && CanInteract(Player));
}
