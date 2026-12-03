#pragma once

#include "CoreMinimal.h"
#include "FGConstructDisqualifier.h"
#include "Hologram/FGHologramBuildModeDescriptor.h"
#include "TerrainBeltsBuildModes.generated.h"

/// Builds a pipe from level and plumb straight runs joined by 90 degree bends. Scroll while placing the
/// end to choose which way the pipe arrives.
UCLASS()
class TERRAINBELTS_API UTerrainBeltsPipeBetterStraightBuildMode : public UFGHologramBuildModeDescriptor
{
	GENERATED_BODY()
public:
	UTerrainBeltsPipeBetterStraightBuildMode()
	{
		mDisplayName = INVTEXT("Better Straight");
	}
};

/// Avoid Collisions found no route around a building, and the route it would fall back to runs
/// through one.
UCLASS()
class TERRAINBELTS_API UTerrainBeltsCDRouteBlocked : public UFGConstructDisqualifier
{
	GENERATED_BODY()
public:
	UTerrainBeltsCDRouteBlocked()
	{
		mDisqfualifyingText = INVTEXT("Avoid Collisions: no way around the building in the way. Use a wall hole, or switch the option off.");
	}
};
