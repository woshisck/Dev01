#include "Building/YogBuildingBase.h"

#include "Building/YogBuildGrid.h"
#include "Character/PlayerCharacterBase.h"
#include "Component/InteractPromptComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Character/YogBuildPlayerController.h"
#include "Economy/YogProductionComponent.h"
#include "Economy/YogRecipeSubsystem.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Inventory/YogGroundItemSubsystem.h"
#include "Inventory/YogItemContainerComponent.h"
#include "UI/YogMinigameWidget.h"

DEFINE_LOG_CATEGORY_STATIC(LogYogBuildingInteract, Log, All);

static void YogBuilding_SetupPortBox(UBoxComponent *Box, USceneComponent *Parent, const FVector &Location, const FColor &Color)
{
	Box->SetupAttachment(Parent);
	Box->SetRelativeLocation(Location);
	Box->InitBoxExtent(FVector(40.f, 60.f, 60.f));
	Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Box->SetCollisionObjectType(ECC_WorldDynamic);
	Box->SetCollisionResponseToAllChannels(ECR_Ignore);
	Box->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Box->SetGenerateOverlapEvents(true);
	Box->SetCanEverAffectNavigation(false);
	Box->ShapeColor = Color;
	Box->SetLineThickness(2.f);
}

AYogBuildingBase::AYogBuildingBase()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	InteractBox = CreateDefaultSubobject<UBoxComponent>(TEXT("InteractBox"));
	InteractBox->SetupAttachment(SceneRoot);
	InteractBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractBox->SetCollisionObjectType(ECC_WorldDynamic);
	InteractBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	InteractBox->SetGenerateOverlapEvents(true);
	InteractBox->SetCanEverAffectNavigation(false);
	InteractBox->ShapeColor = FColor(255, 220, 60);
	InteractBox->SetLineThickness(2.f);

	InteractPromptComp = CreateDefaultSubobject<UInteractPromptComponent>(TEXT("InteractPromptComp"));

	ImportPortBox = CreateDefaultSubobject<UBoxComponent>(TEXT("ImportPortBox"));
	YogBuilding_SetupPortBox(ImportPortBox, SceneRoot, FVector(-120.f, 0.f, 60.f), FColor(60, 220, 90));

	ExportPortBox = CreateDefaultSubobject<UBoxComponent>(TEXT("ExportPortBox"));
	YogBuilding_SetupPortBox(ExportPortBox, SceneRoot, FVector(120.f, 0.f, 60.f), FColor(255, 150, 40));

	ImportStorage = CreateDefaultSubobject<UYogItemContainerComponent>(TEXT("ImportStorage"));
	ImportStorage->DisplayName = NSLOCTEXT("YogBuilding", "ImportStorage", "Import");

	ExportStorage = CreateDefaultSubobject<UYogItemContainerComponent>(TEXT("ExportStorage"));
	ExportStorage->DisplayName = NSLOCTEXT("YogBuilding", "ExportStorage", "Export");
	ExportStorage->bPlayerCanInsert = false;

#if WITH_EDITORONLY_DATA
	FootprintBox = CreateEditorOnlyDefaultSubobject<UBoxComponent>(TEXT("FootprintBox"));
	if (FootprintBox)
	{
		FootprintBox->SetupAttachment(SceneRoot);
		FootprintBox->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		FootprintBox->SetGenerateOverlapEvents(false);
		FootprintBox->SetCanEverAffectNavigation(false);
		FootprintBox->SetHiddenInGame(true);
		FootprintBox->bIsEditorOnly = true;
		FootprintBox->ShapeColor = FColor(0, 200, 255);
		FootprintBox->SetLineThickness(2.f);
		RefreshFootprintBox();
	}
#endif
}

void AYogBuildingBase::OnConstruction(const FTransform &Transform)
{
	Super::OnConstruction(Transform);
	RefreshFootprintBox();
}

void AYogBuildingBase::RefreshFootprintBox()
{
#if WITH_EDITORONLY_DATA
	if (!FootprintBox)
	{
		return;
	}

	float CellSize = 100.f;
	if (const AYogBuildGrid *Grid = GetOwningGrid())
	{
		CellSize = Grid->CellSize;
	}
	else if (const UWorld *World = GetWorld())
	{
		for (TActorIterator<AYogBuildGrid> It(World); It; ++It)
		{
			CellSize = It->CellSize;
			break;
		}
	}

	// Unrotated footprint in local space: the actor itself carries the placement rotation.
	const float HalfHeight = PreviewHeight * 0.5f;
	FootprintBox->SetBoxExtent(FVector(Footprint.X * CellSize * 0.5f,
									   Footprint.Y * CellSize * 0.5f,
									   HalfHeight),
							   false);
	FootprintBox->SetRelativeLocation(FVector(0.f, 0.f, HalfHeight));
#endif
}

FIntPoint AYogBuildingBase::RotateFootprint(const FIntPoint &InFootprint, int32 InRotationSteps)
{
	const bool bQuarterTurn = (((InRotationSteps % 4) + 4) % 4) % 2 == 1;
	return bQuarterTurn ? FIntPoint(InFootprint.Y, InFootprint.X) : InFootprint;
}

FIntPoint AYogBuildingBase::GetRotatedFootprint() const
{
	return RotateFootprint(Footprint, RotationSteps);
}

void AYogBuildingBase::InitAsPlacementPreview(int32 InRotationSteps)
{
	bIsPlacementPreview = true;
	RotationSteps = InRotationSteps;
	SetActorEnableCollision(false);
}

void AYogBuildingBase::InitPlacement(AYogBuildGrid *InGrid, const FIntPoint &InAnchorCell, int32 InRotationSteps)
{
	bIsPlacementPreview = false;
	OwningGrid = InGrid;
	AnchorCell = InAnchorCell;
	RotationSteps = InRotationSteps;
}

void AYogBuildingBase::NotifyPlaced()
{
	if (bIsPlacementPreview || bPlaced)
	{
		return;
	}
	bPlaced = true;
	UE_LOG(LogYogBuildingInteract, Log, TEXT("[%s] NotifyPlaced"), *GetName());
	ConfigureImportFilter();

	// Script first, so OnPlaced can change DefaultRecipe or start a recipe of its own.
	OnPlaced();

	if (UYogProductionComponent *Production = FindComponentByClass<UYogProductionComponent>())
	{
		Production->HandleOwnerPlaced();
	}

	OpenPortsForPawnsAlreadyInside();

	// BeginPlay ran while IsPlaced() was still false, so a player already inside got no prompt then.
	TArray<AActor *> InsideInteract;
	InteractBox->GetOverlappingActors(InsideInteract, APlayerCharacterBase::StaticClass());
	for (AActor *Actor : InsideInteract)
	{
		RegisterPlayer(Cast<APlayerCharacterBase>(Actor));
	}
}

void AYogBuildingBase::BeginPlay()
{
	Super::BeginPlay();

	// The mouse-following placement preview must stay inert, and a building nobody can operate
	// needs no interact volume.
	if (IsPlacementPreview() || !MinigameWidgetClass)
	{
		InteractBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		UE_LOG(LogYogBuildingInteract, Log, TEXT("[%s] BeginPlay: interact box OFF (preview=%d, MinigameWidgetClass=%s)"),
			   *GetName(), IsPlacementPreview(), *GetNameSafe(MinigameWidgetClass));
	}
	else
	{
		InteractBox->OnComponentBeginOverlap.AddDynamic(this, &AYogBuildingBase::HandleInteractBeginOverlap);
		InteractBox->OnComponentEndOverlap.AddDynamic(this, &AYogBuildingBase::HandleInteractEndOverlap);
		UE_LOG(LogYogBuildingInteract, Log, TEXT("[%s] BeginPlay: interact box ON, extent=%s, widget=%s"),
			   *GetName(), *InteractBox->GetScaledBoxExtent().ToString(), *GetNameSafe(MinigameWidgetClass));
	}

	for (const EYogBuildingPort Port : {EYogBuildingPort::Import, EYogBuildingPort::Export})
	{
		UBoxComponent *Box = GetPortBox(Port);
		if (!Box)
		{
			continue;
		}
		if (!HasPort(Port))
		{
			Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			continue;
		}
		Box->OnComponentBeginOverlap.AddDynamic(this, &AYogBuildingBase::HandlePortBeginOverlap);
		Box->OnComponentEndOverlap.AddDynamic(this, &AYogBuildingBase::HandlePortEndOverlap);
	}
}

void AYogBuildingBase::TryInteract(APlayerCharacterBase *Player)
{
	if (!Player || !CanInteract(Player))
	{
		UE_LOG(LogYogBuildingInteract, Log, TEXT("[%s] TryInteract rejected: player=%s CanInteract=%d"),
			   *GetName(), *GetNameSafe(Player), Player ? CanInteract(Player) : false);
		return;
	}
	AYogBuildPlayerController *PC = Player->GetController<AYogBuildPlayerController>();
	if (!PC || !PC->OpenMinigame(this, MinigameWidgetClass, Player))
	{
		UE_LOG(LogYogBuildingInteract, Log, TEXT("[%s] TryInteract: OpenMinigame failed (controller=%s)"),
			   *GetName(), *GetNameSafe(PC));
		return;
	}
	UE_LOG(LogYogBuildingInteract, Log, TEXT("[%s] TryInteract: minigame opened"), *GetName());

	bMinigameRunning = true;
	ActivePlayer = Player;
	ShowInteractPrompt(false);
}

bool AYogBuildingBase::CanInteract(const APlayerCharacterBase *Player) const
{
	// Not IsPlaced(): a building authored straight into the map never goes through NotifyPlaced.
	// Previews are already inert because BeginPlay turns their interact box off.
	return !IsPlacementPreview() && !bMinigameRunning && MinigameWidgetClass != nullptr;
}

void AYogBuildingBase::NotifyMinigameFinished(bool bSuccess, float Score)
{
	bMinigameRunning = false;
	UE_LOG(LogYogBuildingInteract, Log, TEXT("[%s] NotifyMinigameFinished: success=%d score=%.2f"), *GetName(), bSuccess, Score);

	APlayerCharacterBase *Player = ActivePlayer.Get();
	ActivePlayer.Reset();
	if (Player && InteractBox->IsOverlappingActor(Player))
	{
		ShowInteractPrompt(true);
	}

	OnMinigameFinished(bSuccess, Score);
}

void AYogBuildingBase::RegisterPlayer(APlayerCharacterBase *Player)
{
	if (!Player)
	{
		return;
	}
	Player->RegisterInteractable(this);
	const bool bCanInteract = CanInteract(Player);
	UE_LOG(LogYogBuildingInteract, Log, TEXT("[%s] RegisterPlayer %s: placed=%d running=%d widget=%s prompt=%s -> showPrompt=%d"),
		   *GetName(), *Player->GetName(), IsPlaced(), bMinigameRunning, *GetNameSafe(MinigameWidgetClass),
		   *GetNameSafe(InteractPromptComp), bCanInteract);
	ShowInteractPrompt(bCanInteract);
}

void AYogBuildingBase::HandleInteractBeginOverlap(UPrimitiveComponent *OverlappedComp, AActor *OtherActor, UPrimitiveComponent *OtherComp,
												  int32 OtherBodyIndex, bool bFromSweep, const FHitResult &SweepResult)
{
	UE_LOG(LogYogBuildingInteract, Log, TEXT("[%s] InteractBox begin overlap: other=%s comp=%s"),
		   *GetName(), *GetNameSafe(OtherActor), *GetNameSafe(OtherComp));
	RegisterPlayer(Cast<APlayerCharacterBase>(OtherActor));
}

void AYogBuildingBase::HandleInteractEndOverlap(UPrimitiveComponent *OverlappedComp, AActor *OtherActor, UPrimitiveComponent *OtherComp,
												int32 OtherBodyIndex)
{
	// End-overlap fires per component pair: one player component leaving must not hide the prompt
	// while another one is still inside the box.
	APlayerCharacterBase *Player = Cast<APlayerCharacterBase>(OtherActor);
	UE_LOG(LogYogBuildingInteract, Log, TEXT("[%s] InteractBox end overlap: other=%s comp=%s stillInside=%d"),
		   *GetName(), *GetNameSafe(OtherActor), *GetNameSafe(OtherComp), Player ? InteractBox->IsOverlappingActor(Player) : false);
	if (Player && !InteractBox->IsOverlappingActor(Player))
	{
		Player->UnregisterInteractable(this);
		ShowInteractPrompt(false);
	}
}

bool AYogBuildingBase::HasPort(EYogBuildingPort Port) const
{
	return Port == EYogBuildingPort::Import ? bHasImportPort : bHasExportPort;
}

UYogItemContainerComponent *AYogBuildingBase::GetPortStorage(EYogBuildingPort Port) const
{
	if (!HasPort(Port))
	{
		return nullptr;
	}
	return Port == EYogBuildingPort::Import ? ImportStorage.Get() : ExportStorage.Get();
}

UBoxComponent *AYogBuildingBase::GetPortBox(EYogBuildingPort Port) const
{
	return Port == EYogBuildingPort::Import ? ImportPortBox.Get() : ExportPortBox.Get();
}

bool AYogBuildingBase::IsPawnInPort(const APawn *Pawn, EYogBuildingPort Port) const
{
	const UBoxComponent *Box = GetPortBox(Port);
	return Pawn && Box && HasPort(Port) && Box->IsOverlappingActor(Pawn);
}

FText AYogBuildingBase::GetBuildingDisplayName() const
{
	if (!BuildingId.IsNone())
	{
		return FText::FromName(BuildingId);
	}
	FString Name = GetClass()->GetName();
	Name.RemoveFromEnd(TEXT("_C"));
	Name.RemoveFromStart(TEXT("BP_"));
	return FText::FromString(Name);
}

void AYogBuildingBase::ConfigureImportFilter()
{
	if (!ImportStorage || !bRestrictImportToRecipeInputs || BuildingId.IsNone())
	{
		return;
	}
	const UYogRecipeSubsystem *Db = UYogRecipeSubsystem::GetRecipeSubsystem(this);
	if (!Db)
	{
		return;
	}

	// Only recipes that name this building: generic recipes (no Building) would open the port to
	// almost everything and defeat the filter.
	TArray<FName> Allowed;
	for (const FYogRecipe &Recipe : Db->GetRecipesForBuilding(BuildingId))
	{
		if (Recipe.Building != BuildingId)
		{
			continue;
		}
		for (const FYogItemAmount &Input : Recipe.Inputs)
		{
			Allowed.AddUnique(Input.Item);
		}
	}
	// A building whose recipes need no inputs keeps an open import port rather than an unusable one.
	if (!Allowed.IsEmpty())
	{
		ImportStorage->AllowedItems = MoveTemp(Allowed);
	}
}

void AYogBuildingBase::OpenPortFor(APawn *Pawn, EYogBuildingPort Port)
{
	if (!bPlaced || !Pawn || !Pawn->IsPlayerControlled() || !GetPortStorage(Port))
	{
		return;
	}
	if (AYogBuildPlayerController *PC = Cast<AYogBuildPlayerController>(Pawn->GetController()))
	{
		PC->OpenBuildingPort(this, Port);
	}
}

void AYogBuildingBase::OpenPortsForPawnsAlreadyInside()
{
	// A building placed on top of the player gets no begin-overlap for them.
	for (const EYogBuildingPort Port : {EYogBuildingPort::Import, EYogBuildingPort::Export})
	{
		UBoxComponent *Box = GetPortBox(Port);
		if (!Box || !HasPort(Port))
		{
			continue;
		}
		TArray<AActor *> Inside;
		Box->GetOverlappingActors(Inside, APawn::StaticClass());
		for (AActor *Actor : Inside)
		{
			OpenPortFor(Cast<APawn>(Actor), Port);
		}
	}
}

void AYogBuildingBase::HandlePortBeginOverlap(UPrimitiveComponent *OverlappedComp, AActor *OtherActor, UPrimitiveComponent *OtherComp,
											  int32 OtherBodyIndex, bool bFromSweep, const FHitResult &SweepResult)
{
	OpenPortFor(Cast<APawn>(OtherActor), OverlappedComp == ExportPortBox ? EYogBuildingPort::Export : EYogBuildingPort::Import);
}

void AYogBuildingBase::HandlePortEndOverlap(UPrimitiveComponent *OverlappedComp, AActor *OtherActor, UPrimitiveComponent *OtherComp,
											int32 OtherBodyIndex)
{
	APawn *Pawn = Cast<APawn>(OtherActor);
	AYogBuildPlayerController *PC = Pawn ? Cast<AYogBuildPlayerController>(Pawn->GetController()) : nullptr;
	if (!PC)
	{
		return;
	}
	const EYogBuildingPort Left = OverlappedComp == ExportPortBox ? EYogBuildingPort::Export : EYogBuildingPort::Import;
	PC->CloseBuildingPort(this, Left);

	// Boxes that touch or overlap: stepping out of one may leave the player standing in the other.
	const EYogBuildingPort Other = Left == EYogBuildingPort::Import ? EYogBuildingPort::Export : EYogBuildingPort::Import;
	if (IsPawnInPort(Pawn, Other))
	{
		OpenPortFor(Pawn, Other);
	}
}

void AYogBuildingBase::SpillPortStorage()
{
	UYogGroundItemSubsystem *GroundItems = UYogGroundItemSubsystem::GetGroundItems(this);
	if (!GroundItems)
	{
		return;
	}
	for (const EYogBuildingPort Port : {EYogBuildingPort::Import, EYogBuildingPort::Export})
	{
		const UYogItemContainerComponent *Storage = GetPortStorage(Port);
		if (!Storage)
		{
			continue;
		}
		const UBoxComponent *Box = GetPortBox(Port);
		const FVector Where = Box ? Box->GetComponentLocation() : GetActorLocation();
		for (int32 Index = 0; Index < Storage->GetSlotCount(); ++Index)
		{
			const FYogItemStack Stack = Storage->GetSlot(Index);
			if (Stack.IsEmpty())
			{
				continue;
			}
			const FVector Scatter(FMath::FRandRange(-60.f, 60.f), FMath::FRandRange(-60.f, 60.f), 0.f);
			GroundItems->DropItem(Stack.Item, Stack.Count, Where + Scatter);
		}
	}
}

FString AYogBuildingBase::GetModuleName_Implementation() const
{
	// Every character of this string becomes part of Lua's require path, so surrounding whitespace
	// or a ".lua" suffix silently resolves to a file that does not exist.
	FString Module = LuaModule.TrimStartAndEnd();
	Module.RemoveFromEnd(TEXT(".lua"));
	return Module;
}

void AYogBuildingBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// Raised before the grid release so the script can still read the cells it occupied.
	if (bPlaced)
	{
		bPlaced = false;
		OnRemoved(EndPlayReason);

		// Demolishing a building must not delete what the player stored in it. Production stops
		// first so a mid-cycle refund lands in the import port before the port is spilled.
		if (EndPlayReason == EEndPlayReason::Destroyed)
		{
			if (UYogProductionComponent *Production = FindComponentByClass<UYogProductionComponent>())
			{
				Production->StopProduction(Production->bRefundInputsOnRemove);
			}
			SpillPortStorage();
		}
	}

	if (const UWorld *World = GetWorld())
	{
		for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
		{
			if (AYogBuildPlayerController *PC = Cast<AYogBuildPlayerController>(It->Get()))
			{
				PC->HandleBuildingRemoved(this);
			}
		}
	}

	if (AYogBuildGrid *Grid = OwningGrid.Get())
	{
		Grid->ReleaseBuilding(this);
	}
	OwningGrid.Reset();

	Super::EndPlay(EndPlayReason);
}
