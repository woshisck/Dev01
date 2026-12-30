#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "DungeonRTS/DungeonSimulation.h"
#include "DungeonHUD.generated.h"

/**
 * Canvas HUD: resources and wave status, selected unit card, relic bar, health bars, event log,
 * box selection and the debug statistics from section 23.3 of the design sheet.
 */
UCLASS()
class DEVKIT_API ADungeonHUD : public AHUD
{
	GENERATED_BODY()

public:
	/** World point under a screen position. False when the position is outside the minimap. */
	bool MinimapToWorld(const FVector2D& Screen, FVector& OutWorld) const;
	int32 RoomAt(FVector2D Mouse) const;

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void DrawHUD() override;

private:
	TArray<FBox2D> RoomButtons;
	void DrawRooms(const FDungeonSimulation& Sim);
	struct FLogLine
	{
		FString Text;
		FLinearColor Color = FLinearColor::White;
		double Time = 0.0;
	};

	void HandleDungeonEvent(const FDungeonEvent& Event);
	void AddLogLine(const FString& Text, const FLinearColor& Color);

	void DrawResourceBar(const FDungeonSimulation& Sim);
	void DrawRelicBar(const FDungeonSimulation& Sim);
	void DrawStructureLabels(const FDungeonSimulation& Sim);
	void DrawMinimap(const FDungeonSimulation& Sim);
	/** Side length of the minimap panel, which sits in the bottom-left corner. */
	float GetMinimapSize() const;

	/** Screen area of the minimap as last drawn; invalid until then. */
	FBox2D MinimapRect = FBox2D(ForceInit);

	/** World XY shown at the minimap's top-left corner, and screen pixels per world unit. */
	FVector2D MinimapWorldTopLeft = FVector2D::ZeroVector;
	double MinimapScale = 0.0;

	void DrawSelectionPanel(const FDungeonSimulation& Sim);
	void DrawHealthBars(const FDungeonSimulation& Sim);
	void DrawHeroTracker(const FDungeonSimulation& Sim);
	void DrawLog();
	float UIScale = 1.f;
	void DrawFitted(const FString& Text, float X, float Y, float W, float H, const FLinearColor& Color, bool bCenter = false);
	void DrawHelp();
	void DrawStats(const FDungeonSimulation& Sim);
	void DrawEndScreen(const FDungeonSimulation& Sim);

	void DrawLabel(const FString& Text, float X, float Y, const FLinearColor& Color, float Scale = 1.f);
	void DrawBar(float X, float Y, float Width, float Height, float Fraction, const FLinearColor& Fill);

	TArray<FLogLine> LogLines;
	FDelegateHandle EventHandle;
	double RelicAlertUntil = 0.0;
};
