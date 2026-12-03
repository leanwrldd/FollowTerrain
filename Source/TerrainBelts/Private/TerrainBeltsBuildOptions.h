#pragma once

#include "CoreMinimal.h"

class APlayerController;
class UInputAction;

// Build options: switches that change how the regular build modes behave rather than being build
// modes of their own. The options key (Alt + T by default) opens a small panel that lists them.
// Options are local to this game process; what they produce (a draped spline, say) is what the
// construct message carries.
namespace TerrainBelts::BuildOptions
{
	enum class EOption : uint8
	{
		// Default, Straight and Curve drape over the ground instead of cutting through it.
		FollowTerrain,
		// Like FollowTerrain, but buildings count as obstacles as well as the ground: belts (with
		// their auto-lifts), pipes and hypertubes rise over foundations, machines, other belts and
		// pipes instead of only over terrain and rocks. Railway tracks just follow the terrain.
		AvoidCollisions,
		// Where a belt, lift, pipe or hypertube passes through a foundation or wall, the matching
		// hole (floor hole or wall hole) is placed and built with it. See TerrainBeltsAttachments.cpp.
		Attachments,

		Num
	};

	bool IsEnabled(EOption Option);
	void SetEnabled(EOption Option, bool bEnabled);

	// Opens the panel for this local player, or closes it if it's already open. The keys bound to
	// OpenAction also close it again, since the panel takes keyboard input while it's up.
	void TogglePanel(APlayerController* PlayerController, const UInputAction* OpenAction);
	void ClosePanel();
	bool IsPanelOpen();
	// Closes the panel if its player or world has gone away, or bCanShow is false. Call once a tick.
	void TickPanel(APlayerController* PlayerController, bool bCanShow);

	// The key hint bar row: "Build Options", plus the options that are on.
	FText HintLabel();
}
