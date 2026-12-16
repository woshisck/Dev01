#include "Trade/YogTradeStation.h"

#include "Character/PlayerCharacterBase.h"
#include "Component/InteractPromptComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Trade/YogTradeComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogYogTradeStation, Log, All);

AYogTradeStation::AYogTradeStation()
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

	Trade = CreateDefaultSubobject<UYogTradeComponent>(TEXT("Trade"));
}

void AYogTradeStation::BeginPlay()
{
	Super::BeginPlay();

	InteractBox->OnComponentBeginOverlap.AddDynamic(this, &AYogTradeStation::OnInteractBoxBeginOverlap);
	InteractBox->OnComponentEndOverlap.AddDynamic(this, &AYogTradeStation::OnInteractBoxEndOverlap);
	Trade->OnTradeOpened.AddDynamic(this, &AYogTradeStation::HandleTradeOpenStateChanged);
	Trade->OnTradeClosed.AddDynamic(this, &AYogTradeStation::HandleTradeOpenStateChanged);
}

void AYogTradeStation::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (APlayerCharacterBase* Player = NearbyPlayer.Get())
	{
		Player->UnregisterInteractable(this);
	}
	NearbyPlayer.Reset();
	Super::EndPlay(EndPlayReason);
}

void AYogTradeStation::SetInteractionEnabled(bool bEnabled)
{
	bInteractionEnabled = bEnabled;
	RefreshPrompt();
}

bool AYogTradeStation::CanInteract(const APlayerCharacterBase* Player) const
{
	return bInteractionEnabled && Trade && Trade->CanOpenTrade();
}

void AYogTradeStation::TryInteract(APlayerCharacterBase* Player)
{
	if (CanInteract(Player))
	{
		Trade->OpenTrade(Player);
	}
}

void AYogTradeStation::OnInteractBoxBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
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

void AYogTradeStation::OnInteractBoxEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                               UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	APlayerCharacterBase* Player = Cast<APlayerCharacterBase>(OtherActor);
	if (!Player)
	{
		return;
	}
	// End-overlap fires per component pair: one player component leaving must not hide the prompt
	// or drop the interactable while another is still inside the box.
	if (InteractBox->IsOverlappingActor(Player))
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

void AYogTradeStation::HandleTradeOpenStateChanged()
{
	RefreshPrompt();
}

void AYogTradeStation::RefreshPrompt()
{
	const APlayerCharacterBase* Player = NearbyPlayer.Get();
	const bool bShow = Player && CanInteract(Player);
	UE_LOG(LogYogTradeStation, Log, TEXT("%s prompt: player=%d enabled=%d tradingEnabled=%d open=%d prices=%d -> show=%d"),
		*GetName(), Player != nullptr, bInteractionEnabled, Trade ? Trade->bTradingEnabled : false,
		Trade ? Trade->IsTradeOpen() : false, Trade ? Trade->PriceList.Num() : 0, bShow);
	ShowInteractPrompt(bShow);
}
