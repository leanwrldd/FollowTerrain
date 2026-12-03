// Attachments build option: where a belt, lift, pipe or hypertube passes straight through a
// foundation or a wall, the matching hole is placed there as a child hologram, so it's paid for
// and built along with it. A lift through a foundation gets a lift floor hole, a pipe or hypertube
// through one gets its floor hole, and a belt, pipe or hypertube through a wall gets that wall hole.
//
// Each frame, before the hologram checks its placement, its path is traced for foundations and
// walls it enters and leaves again. A hole hologram is snapped onto the face it crosses, the way the
// build gun would snap it there, then slid along that face so it sits around the path. The building
// a hole was placed in is then left out of the hologram's clearance check, as vanilla does for a
// belt that ends at a hole. Where no hole fits (its recipe isn't unlocked, or it won't snap there),
// nothing changes: the building blocks the hologram as it would without this option.
//
// The path runs straight through the hole rather than connecting to it, so a belt through a wall
// stays a single belt.

#include "TerrainBeltsModule.h"

#include "TerrainBeltsBuildOptions.h"
#include "Algo/Reverse.h"
#include "AbstractInstanceManager.h"
#include "FGConnectionComponent.h"
#include "FGLightweightBuildableSubsystem.h"
#include "FGRecipe.h"
#include "FGRecipeManager.h"
#include "Buildables/FGBuildableFoundation.h"
#include "Buildables/FGBuildablePipeHyper.h"
#include "Buildables/FGBuildableWall.h"
#include "Components/SplineComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Hologram/FGConveyorBeltHologram.h"
#include "Hologram/FGConveyorLiftHologram.h"
#include "Hologram/FGPipelineHologram.h"
#include "Hologram/FGWallPassthroughHologram.h"
#include "Patching/NativeHookManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogTerrainBeltsAttachments, Log, All);

// Auto-lift, in TerrainBeltsModule.cpp: a belt split into belt -> lift -> belt keeps the lifts and the
// later belts as hidden child holograms of the belt being placed.
namespace TerrainBelts
{
	FName LiftChildName(int32 Index);
	FName BeltChildName(int32 Index);
	int32 NumActiveLifts(const AFGHologram* MainBelt);
}

namespace TerrainBelts::Attachments
{
	namespace
	{
		enum class EKind : uint8
		{
			Belt,
			Lift,
			Pipe,
			Hypertube,
		};

		// The hole recipes, by what passes through them.
		const TCHAR* const LiftFloorHoleRecipe = TEXT("/Game/FactoryGame/Buildable/Factory/FoundationPassthrough/Recipe_FoundationPassthrough_Lift.Recipe_FoundationPassthrough_Lift_C");
		const TCHAR* const PipeFloorHoleRecipe = TEXT("/Game/FactoryGame/Buildable/Factory/FoundationPassthrough/Recipe_FoundationPassthrough_Pipe.Recipe_FoundationPassthrough_Pipe_C");
		const TCHAR* const HypertubeFloorHoleRecipe = TEXT("/Game/FactoryGame/Buildable/Factory/FoundationPassthrough/Recipe_FoundationPassthrough_Hypertube.Recipe_FoundationPassthrough_Hypertube_C");
		const TCHAR* const BeltWallHoleRecipe = TEXT("/Game/FactoryGame/Buildable/Building/ConveyorHole/Recipe_ConveyorWallHole.Recipe_ConveyorWallHole_C");
		const TCHAR* const PipeWallHoleRecipe = TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_PipeSupportWallHole.Recipe_PipeSupportWallHole_C");
		const TCHAR* const HypertubeWallHoleRecipe = TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_HyperTubeWallHole.Recipe_HyperTubeWallHole_C");

		// Child hologram names are this plus the recipe's index in HoleRecipePaths, numbered per hole.
		const TCHAR* const HoleChildPrefix = TEXT("TB_Hole_");
		// Holes of one kind per hologram. More crossings than this are left to block as vanilla.
		constexpr int32 MaxHolesPerRecipe = 6;

		// Lift columns are traced this far past their top (cm): the lift's head stands above its output,
		// so a lift whose output is level with a floor it climbs through still crosses that floor.
		constexpr double LiftTraceOvershoot = 60.0;

		// Spacing of the points the path is traced between (cm). Traces are straight, so a curve is
		// followed this closely.
		constexpr double TraceStep = 100.0;
		// A trace that hits is continued this far past the hit (cm), to find the next face.
		constexpr double TraceRestep = 2.0;
		constexpr int32 MaxTracesPerSegment = 24;
		// Crossings that start or end this close to an end of the path (cm) aren't through anything:
		// the end sits on or against the building.
		constexpr double EndMargin = 15.0;
		// Thicker than this (cm) is not a foundation or wall crossing but two faces that only match.
		constexpr double MaxCrossingThickness = 1000.0;
		// Belts are traced this far above their spline (cm), through the belt rather than along its
		// underside, which may lie on a foundation.
		constexpr double BeltTraceRaise = 30.0;
		// How square to the face the path has to pass for a hole to fit.
		constexpr double MinFloorAlignment = 0.85;
		constexpr double MinWallAlignment = 0.7;
		// A hole that snapped further than this (cm) from where it was aimed didn't snap there.
		constexpr double MaxSnapDrift = 600.0;

		const TCHAR* const HoleRecipePaths[] = {
			LiftFloorHoleRecipe,
			PipeFloorHoleRecipe,
			HypertubeFloorHoleRecipe,
			BeltWallHoleRecipe,
			PipeWallHoleRecipe,
			HypertubeWallHoleRecipe,
		};
		constexpr int32 NumHoleRecipes = UE_ARRAY_COUNT(HoleRecipePaths);

		int32 HoleRecipeIndex(EKind Kind, bool bFloor)
		{
			switch (Kind)
			{
			case EKind::Lift: return bFloor ? 0 : INDEX_NONE;
			case EKind::Pipe: return bFloor ? 1 : 4;
			case EKind::Hypertube: return bFloor ? 2 : 5;
			case EKind::Belt: return bFloor ? INDEX_NONE : 3;
			}
			return INDEX_NONE;
		}

		TSubclassOf<UFGRecipe> GetHoleRecipe(int32 Index)
		{
			static TSubclassOf<UFGRecipe> Loaded[NumHoleRecipes];
			static bool bTried[NumHoleRecipes] = {};
			if (Index < 0 || Index >= NumHoleRecipes)
			{
				return nullptr;
			}
			if (!bTried[Index])
			{
				bTried[Index] = true;
				Loaded[Index] = LoadClass<UFGRecipe>(nullptr, HoleRecipePaths[Index]);
				UE_LOG(LogTerrainBeltsAttachments, Display, TEXT("Hole recipe %s: %s"), HoleRecipePaths[Index], Loaded[Index] != nullptr ? TEXT("found") : TEXT("missing"));
			}
			return Loaded[Index];
		}

		FName HoleChildName(int32 RecipeIndex, int32 Hole)
		{
			return FName(*FString::Printf(TEXT("%s%d"), HoleChildPrefix, RecipeIndex), Hole + 1);
		}

		bool IsHoleChild(const AFGHologram* Child)
		{
			return Child != nullptr && Child->GetNameWithinParentHologram().GetPlainNameString().StartsWith(HoleChildPrefix);
		}

		bool FirstTime(const FString& Key)
		{
			static TSet<FString> Seen;
			bool bAlreadySeen = false;
			Seen.Add(Key, &bAlreadySeen);
			return !bAlreadySeen;
		}

		// A foundation or wall a trace hit. Foundations and walls are mostly lightweight buildables,
		// drawn as instances with no actor of their own; one is told apart by its class and transform,
		// and an actor (a local temporary one) is only spawned for it once a hole is placed in it.
		struct FHost
		{
			TSubclassOf<AFGBuildable> Class;
			FTransform Transform;
			TWeakObjectPtr<AFGBuildable> Actor;
			FLightweightBuildableInstanceRef Lightweight;
			bool bLightweight = false;

			bool IsSame(const FHost& Other) const
			{
				return Class == Other.Class && Transform.GetLocation().Equals(Other.Transform.GetLocation(), 1.0) &&
					Transform.GetRotation().Equals(Other.Transform.GetRotation(), 1e-3);
			}
			bool IsFoundation() const { return Class != nullptr && Class->IsChildOf(AFGBuildableFoundation::StaticClass()); }
			bool IsWall() const { return Class != nullptr && Class->IsChildOf(AFGBuildableWall::StaticClass()); }
		};

		// Temporary actors spawned for lightweight hosts, so one isn't spawned every frame.
		TMap<FString, TWeakObjectPtr<AFGBuildable>> TemporaryHosts;

		FString HostKey(const FHost& Host)
		{
			const FVector Location = Host.Transform.GetLocation();
			return FString::Printf(TEXT("%s@%.0f,%.0f,%.0f"), *GetNameSafe(Host.Class), Location.X, Location.Y, Location.Z);
		}

		AFGBuildable* GetHostActor(FHost& Host)
		{
			if (Host.Actor.IsValid() || !Host.bLightweight)
			{
				return Host.Actor.Get();
			}
			const FString Key = HostKey(Host);
			if (const TWeakObjectPtr<AFGBuildable>* Cached = TemporaryHosts.Find(Key); Cached != nullptr && Cached->IsValid())
			{
				Host.Actor = *Cached;
				return Host.Actor.Get();
			}
			if (TemporaryHosts.Num() > 256)
			{
				for (auto It = TemporaryHosts.CreateIterator(); It; ++It)
				{
					if (!It.Value().IsValid())
					{
						It.RemoveCurrent();
					}
				}
			}
			AFGBuildable* Spawned = Host.Lightweight.SpawnTemporaryBuildable();
			Host.Actor = Spawned;
			TemporaryHosts.Add(Key, Spawned);
			return Spawned;
		}

		bool ResolveHost(UWorld* World, const FHitResult& Hit, FHost& OutHost)
		{
			AActor* Actor = Hit.GetActor();
			if (AFGBuildable* Buildable = Cast<AFGBuildable>(Actor))
			{
				OutHost.Class = Buildable->GetClass();
				OutHost.Transform = Buildable->GetActorTransform();
				OutHost.Actor = Buildable;
				OutHost.bLightweight = false;
				return OutHost.IsFoundation() || OutHost.IsWall();
			}
			AAbstractInstanceManager* Manager = AAbstractInstanceManager::GetInstanceManager(World);
			FInstanceHandle Handle;
			if (Manager == nullptr || !Manager->ResolveHit(Hit, Handle))
			{
				return false;
			}
			if (AFGBuildable* Owner = Handle.GetOwner<AFGBuildable>())
			{
				OutHost.Class = Owner->GetClass();
				OutHost.Transform = Owner->GetActorTransform();
				OutHost.Actor = Owner;
				OutHost.bLightweight = false;
				return OutHost.IsFoundation() || OutHost.IsWall();
			}
			FLightweightBuildableInstanceRef Ref;
			if (!AFGLightweightBuildableSubsystem::ResolveLightweightInstance(Handle, Ref))
			{
				return false;
			}
			OutHost.Class = Ref.GetBuildableClass();
			OutHost.Transform = Ref.GetBuildableTransform();
			OutHost.Lightweight = Ref;
			OutHost.bLightweight = true;
			return OutHost.IsFoundation() || OutHost.IsWall();
		}

		struct FFace
		{
			// Along the path, from its start.
			double Distance = 0.0;
			FHitResult Hit;
			FHost Host;
		};

		// Every foundation or wall face the path runs into, travelling along Points.
		void TraceFaces(UWorld* World, const TArray<FVector>& Points, const FCollisionQueryParams& Params, TArray<FFace>& OutFaces)
		{
			const FCollisionObjectQueryParams ObjectParams(ECC_WorldStatic);
			double Base = 0.0;
			for (int32 Index = 0; Index + 1 < Points.Num(); ++Index)
			{
				const FVector A = Points[Index];
				const FVector B = Points[Index + 1];
				const double Length = FVector::Dist(A, B);
				if (Length < KINDA_SMALL_NUMBER)
				{
					continue;
				}
				const FVector Direction = (B - A) / Length;
				double Offset = 0.0;
				for (int32 Attempt = 0; Attempt < MaxTracesPerSegment && Offset < Length; ++Attempt)
				{
					FHitResult Hit;
					if (!World->LineTraceSingleByObjectType(Hit, A + Direction * Offset, B, ObjectParams, Params))
					{
						break;
					}
					const double HitAt = Offset + Hit.Distance;
					FHost Host;
					if (!Hit.bStartPenetrating && ResolveHost(World, Hit, Host))
					{
						OutFaces.Add({Base + HitAt, Hit, Host});
					}
					Offset = HitAt + TraceRestep;
				}
				Base += Length;
			}
		}

		struct FCrossing
		{
			FHost Host;
			FHitResult Entry;
			FHitResult Exit;
			FVector Direction;
		};

		// Where the path enters a foundation or wall and leaves it again.
		void FindCrossings(UWorld* World, const TArray<FVector>& Points, const AActor* Hologram, TArray<FCrossing>& OutCrossings)
		{
			FCollisionQueryParams Params(SCENE_QUERY_STAT(TerrainBeltsAttachments), false, Hologram);
			TArray<FFace> Forward;
			TraceFaces(World, Points, Params, Forward);
			if (Forward.IsEmpty())
			{
				return;
			}
			TArray<FVector> Reversed = Points;
			Algo::Reverse(Reversed);
			TArray<FFace> Backward;
			TraceFaces(World, Reversed, Params, Backward);

			double Total = 0.0;
			for (int32 Index = 0; Index + 1 < Points.Num(); ++Index)
			{
				Total += FVector::Dist(Points[Index], Points[Index + 1]);
			}
			for (FFace& Face : Backward)
			{
				Face.Distance = Total - Face.Distance;
			}

			for (const FFace& In : Forward)
			{
				if (In.Distance < EndMargin)
				{
					continue;
				}
				const FFace* Out = nullptr;
				for (const FFace& Candidate : Backward)
				{
					if (Candidate.Distance > In.Distance && Candidate.Host.IsSame(In.Host) && (Out == nullptr || Candidate.Distance < Out->Distance))
					{
						Out = &Candidate;
					}
				}
				if (Out == nullptr || Out->Distance > Total - EndMargin || Out->Distance - In.Distance > MaxCrossingThickness)
				{
					continue;
				}
				const FVector Direction = (Out->Hit.ImpactPoint - In.Hit.ImpactPoint).GetSafeNormal();
				if (Direction.IsNearlyZero())
				{
					continue;
				}
				OutCrossings.Add({In.Host, In.Hit, Out->Hit, Direction});
			}
		}

		// The path, as world points: the lift's column, or the spline.
		bool GetPath(const USplineComponent* Spline, bool bLift, const FVector& Bottom, const FVector& Top, EKind Kind, TArray<FVector>& OutPoints)
		{
			if (bLift)
			{
				if (FMath::Abs(Top.Z - Bottom.Z) < 50.0)
				{
					return false;
				}
				const FVector Up = (Top - Bottom).GetSafeNormal();
				OutPoints = {Bottom, Top + Up * LiftTraceOvershoot};
				return true;
			}
			if (Spline == nullptr)
			{
				return false;
			}
			const double Length = Spline->GetSplineLength();
			if (Length < 50.0)
			{
				return false;
			}
			const FVector Raise(0.0, 0.0, Kind == EKind::Belt ? BeltTraceRaise : 0.0);
			const int32 Steps = FMath::Max(1, FMath::CeilToInt(Length / TraceStep));
			OutPoints.Reset(Steps + 1);
			for (int32 Step = 0; Step <= Steps; ++Step)
			{
				OutPoints.Add(Spline->GetLocationAtDistanceAlongSpline(Length * Step / Steps, ESplineCoordinateSpace::World) + Raise);
			}
			return true;
		}

		bool GetKind(const AFGHologram* Hologram, EKind& OutKind)
		{
			if (Hologram->IsA<AFGConveyorBeltHologram>())
			{
				OutKind = EKind::Belt;
				return true;
			}
			if (Hologram->IsA<AFGConveyorLiftHologram>())
			{
				OutKind = EKind::Lift;
				return true;
			}
			if (const AFGPipelineHologram* Pipe = Cast<AFGPipelineHologram>(Hologram))
			{
				const TSubclassOf<AActor> BuildClass = Pipe->GetBuildClass();
				OutKind = BuildClass != nullptr && BuildClass->IsChildOf(AFGBuildablePipeHyper::StaticClass()) ? EKind::Hypertube : EKind::Pipe;
				return true;
			}
			return false;
		}

		// The buildings each hologram has a hole placed in, which its clearance check leaves out.
		TMap<FObjectKey, TArray<TWeakObjectPtr<AActor>>> HoleHosts;
	}
}

void FTerrainBeltsModule::UpdateAttachmentHoles(AFGHologram* Hologram)
{
	using namespace TerrainBelts;
	using namespace TerrainBelts::Attachments;

	if (Hologram == nullptr || Hologram->GetParentHologram() != nullptr)
	{
		return;
	}
	const FObjectKey Key(Hologram);
	TArray<TWeakObjectPtr<AActor>>& Hosts = HoleHosts.FindOrAdd(Key);
	Hosts.Reset();
	if (HoleHosts.Num() > 64)
	{
		for (auto It = HoleHosts.CreateIterator(); It; ++It)
		{
			if (It.Key().ResolveObjectPtr() == nullptr)
			{
				It.RemoveCurrent();
			}
		}
	}

	int32 Used[NumHoleRecipes] = {};
	auto DisableUnused = [Hologram, &Used]
	{
		for (AFGHologram* Child : Hologram->GetHologramChildren())
		{
			if (!IsHoleChild(Child))
			{
				continue;
			}
			bool bInUse = false;
			for (int32 Recipe = 0; Recipe < NumHoleRecipes && !bInUse; ++Recipe)
			{
				for (int32 Hole = 0; Hole < Used[Recipe] && !bInUse; ++Hole)
				{
					bInUse = Child->GetNameWithinParentHologram() == HoleChildName(Recipe, Hole);
				}
			}
			if (!bInUse && !Child->IsDisabled())
			{
				Child->SetDisabled(true);
			}
		}
	};

	const USplineComponent* Spline = nullptr;
	FVector LiftBottom = FVector::ZeroVector;
	FVector LiftTop = FVector::ZeroVector;
	const AFGConveyorLiftHologram* Lift = Cast<AFGConveyorLiftHologram>(Hologram);
	if (Lift != nullptr)
	{
		LiftBottom = Lift->GetActorLocation();
		LiftTop = (Lift->mTopTransform * Lift->GetActorTransform()).GetLocation();
	}
	else if (const AFGConveyorBeltHologram* Belt = Cast<AFGConveyorBeltHologram>(Hologram))
	{
		Spline = Belt->mSplineComponent;
	}
	else if (const AFGPipelineHologram* Pipe = Cast<AFGPipelineHologram>(Hologram))
	{
		Spline = Pipe->mSplineComponent;
	}

	EKind OwnKind;
	UWorld* World = Hologram->GetWorld();
	if (!BuildOptions::IsEnabled(BuildOptions::EOption::Attachments) || World == nullptr || !GetKind(Hologram, OwnKind))
	{
		DisableUnused();
		return;
	}

	// The hologram's own path, then the lifts and belts of an automatic-lift split, which are hidden
	// children of the belt being placed. Their holes are children of that belt too, built with it.
	struct FPiece
	{
		EKind Kind;
		TArray<FVector> Points;
	};
	TArray<FPiece> Pieces;
	{
		FPiece Own{OwnKind};
		if (GetPath(Spline, Lift != nullptr, LiftBottom, LiftTop, OwnKind, Own.Points))
		{
			Pieces.Add(MoveTemp(Own));
		}
	}
	if (OwnKind == EKind::Belt)
	{
		const int32 NumLifts = NumActiveLifts(Hologram);
		for (int32 Index = 0; Index < NumLifts; ++Index)
		{
			if (const AFGConveyorLiftHologram* SplitLift = Cast<AFGConveyorLiftHologram>(Hologram->FindChildHologramByName(LiftChildName(Index))))
			{
				FPiece Piece{EKind::Lift};
				if (GetPath(nullptr, true, SplitLift->GetActorLocation(), (SplitLift->mTopTransform * SplitLift->GetActorTransform()).GetLocation(), EKind::Lift, Piece.Points))
				{
					Pieces.Add(MoveTemp(Piece));
				}
			}
			const AFGConveyorBeltHologram* SplitBelt = Cast<AFGConveyorBeltHologram>(Hologram->FindChildHologramByName(BeltChildName(Index)));
			if (SplitBelt != nullptr && !SplitBelt->IsDisabled())
			{
				FPiece Piece{EKind::Belt};
				if (GetPath(SplitBelt->mSplineComponent, false, FVector::ZeroVector, FVector::ZeroVector, EKind::Belt, Piece.Points))
				{
					Pieces.Add(MoveTemp(Piece));
				}
			}
		}
	}
	if (Pieces.IsEmpty())
	{
		DisableUnused();
		return;
	}
	const AFGRecipeManager* RecipeManager = AFGRecipeManager::Get(World);

	for (const FPiece& Piece : Pieces)
	{
	const EKind Kind = Piece.Kind;
	TArray<FCrossing> Crossings;
	FindCrossings(World, Piece.Points, Hologram, Crossings);
	const FVector Raise(0.0, 0.0, Kind == EKind::Belt ? BeltTraceRaise : 0.0);

	// Where a hole hologram's opening is: between its connections where it has any (a wall hole's
	// connection meshes, a pipe wall hole's pipe connection), else its origin.
	auto GetHoleAnchor = [](const AFGHologram* Hole)
	{
		FVector Sum = FVector::ZeroVector;
		int32 Count = 0;
		if (const AFGWallPassthroughHologram* WallHole = Cast<AFGWallPassthroughHologram>(Hole))
		{
			for (const UStaticMeshComponent* Mesh : WallHole->mConnectionMeshes)
			{
				if (Mesh != nullptr)
				{
					Sum += Mesh->GetComponentLocation();
					++Count;
				}
			}
		}
		if (Count == 0)
		{
			TInlineComponentArray<UFGConnectionComponent*> Connections(Hole);
			for (const UFGConnectionComponent* Connection : Connections)
			{
				Sum += Connection->GetComponentLocation();
				++Count;
			}
		}
		return Count > 0 ? Sum / Count : Hole->GetActorLocation();
	};

	for (FCrossing& Crossing : Crossings)
	{
		const bool bFloor = Crossing.Host.IsFoundation() && FMath::Abs(Crossing.Direction.Z) >= MinFloorAlignment;
		const bool bWall = Crossing.Host.IsWall() && FMath::Abs(Crossing.Direction | Crossing.Entry.ImpactNormal) >= MinWallAlignment &&
			FMath::Abs(Crossing.Entry.ImpactNormal.Z) < 0.3;
		if (!bFloor && !bWall)
		{
			continue;
		}
		const int32 RecipeIndex = HoleRecipeIndex(Kind, bFloor);
		const TSubclassOf<UFGRecipe> Recipe = GetHoleRecipe(RecipeIndex);
		if (Recipe == nullptr || RecipeManager == nullptr || !RecipeManager->IsRecipeAvailable(Recipe) || Used[RecipeIndex] >= MaxHolesPerRecipe)
		{
			continue;
		}
		AFGBuildable* HostActor = GetHostActor(Crossing.Host);
		if (HostActor == nullptr)
		{
			continue;
		}

		// A floor hole goes on the foundation's top; a wall hole on the face the path comes in by.
		FHitResult Hit = bFloor && Crossing.Exit.ImpactNormal.Z > Crossing.Entry.ImpactNormal.Z ? Crossing.Exit : Crossing.Entry;
		Hit.HitObjectHandle = FActorInstanceHandle(HostActor);
		const FVector Normal = Hit.ImpactNormal.GetSafeNormal();
		const FVector Target = Hit.ImpactPoint - Raise;

		const int32 HoleIndex = Used[RecipeIndex];
		const FName ChildName = HoleChildName(RecipeIndex, HoleIndex);
		AFGHologram* Hole = Hologram->FindChildHologramByName(ChildName);
		if (Hole == nullptr)
		{
			Hole = AFGHologram::SpawnChildHologramFromRecipe(Hologram, ChildName, Recipe, Hologram->GetOwner(), Target,
				[Hologram](AFGHologram* Child)
				{
					Child->SetConstructionInstigator(Hologram->GetConstructionInstigator());
					Child->SetShouldSpawnChildHolograms(false);
				});
			if (Hole == nullptr)
			{
				continue;
			}
			if (FirstTime(GetNameSafe(Recipe)))
			{
				UE_LOG(LogTerrainBeltsAttachments, Display, TEXT("Spawned %s for %s"), *GetNameSafe(Hole->GetClass()), *GetNameSafe(Hologram->GetClass()));
			}
		}
		Hole->SetDisabled(false);
		Hole->SetHologramLocationAndRotation(Hit);

		// Slide it along the face so its opening sits around the path.
		FVector Delta = Target - GetHoleAnchor(Hole);
		const double OffFace = Delta | Normal;
		Delta -= OffFace * Normal;
		if (FVector::Dist(Hole->GetActorLocation(), Target) > MaxSnapDrift || FMath::Abs(OffFace) > MaxSnapDrift)
		{
			// It snapped somewhere else (or not at all): leave the building to block as vanilla.
			if (FirstTime(FString::Printf(TEXT("drift:%s"), *GetNameSafe(Recipe))))
			{
				UE_LOG(LogTerrainBeltsAttachments, Display, TEXT("%s didn't snap where it was aimed (%s, aimed at %s)"),
					*GetNameSafe(Hole->GetClass()), *Hole->GetActorLocation().ToString(), *Target.ToString());
			}
			Hole->SetDisabled(true);
			continue;
		}
		Hole->AddActorWorldOffset(Delta);
		++Used[RecipeIndex];
		Hosts.AddUnique(HostActor);
		if (FirstTime(FString::Printf(TEXT("placed:%s"), *GetNameSafe(Recipe))))
		{
			UE_LOG(LogTerrainBeltsAttachments, Display, TEXT("Placed %s in %s for %s"), *GetNameSafe(Hole->GetClass()), *GetNameSafe(HostActor), *GetNameSafe(Hologram->GetClass()));
		}
	}
	}
	DisableUnused();
}

void FTerrainBeltsModule::AddAttachmentIgnoredActors(const AFGHologram* Hologram, TSet<AActor*>& IgnoredActors)
{
	using namespace TerrainBelts::Attachments;

	// A piece of an automatic-lift split uses the holes found for the belt being placed.
	const AFGHologram* Root = Hologram;
	while (Root->GetParentHologram() != nullptr)
	{
		Root = Root->GetParentHologram();
	}
	const TArray<TWeakObjectPtr<AActor>>* Hosts = HoleHosts.Find(FObjectKey(Root));
	if (Hosts == nullptr)
	{
		return;
	}
	for (const TWeakObjectPtr<AActor>& Host : *Hosts)
	{
		if (AActor* Actor = Host.Get())
		{
			IgnoredActors.Add(Actor);
		}
	}
}

void FTerrainBeltsModule::RegisterAttachmentHooks()
{
	// Before vanilla's own check, which runs the clearance test the holes' buildings are left out of.
	SUBSCRIBE_UOBJECT_METHOD(AFGConveyorBeltHologram, CheckValidPlacement,
		[](auto& Scope, AFGConveyorBeltHologram* Hologram)
		{
			UpdateAttachmentHoles(Hologram);
		});
	SUBSCRIBE_UOBJECT_METHOD(AFGConveyorLiftHologram, CheckValidPlacement,
		[](auto& Scope, AFGConveyorLiftHologram* Hologram)
		{
			UpdateAttachmentHoles(Hologram);
		});
	SUBSCRIBE_UOBJECT_METHOD(AFGPipelineHologram, CheckValidPlacement,
		[](auto& Scope, AFGPipelineHologram* Hologram)
		{
			UpdateAttachmentHoles(Hologram);
		});

	SUBSCRIBE_UOBJECT_METHOD_AFTER(AFGConveyorBeltHologram, GetIgnoredClearanceActors,
		[](const AFGConveyorBeltHologram* Hologram, TSet<AActor*>& IgnoredActors)
		{
			AddAttachmentIgnoredActors(Hologram, IgnoredActors);
		});
	SUBSCRIBE_UOBJECT_METHOD_AFTER(AFGConveyorLiftHologram, GetIgnoredClearanceActors,
		[](const AFGConveyorLiftHologram* Hologram, TSet<AActor*>& IgnoredActors)
		{
			AddAttachmentIgnoredActors(Hologram, IgnoredActors);
		});
	SUBSCRIBE_UOBJECT_METHOD_AFTER(AFGPipelineHologram, GetIgnoredClearanceActors,
		[](const AFGPipelineHologram* Hologram, TSet<AActor*>& IgnoredActors)
		{
			AddAttachmentIgnoredActors(Hologram, IgnoredActors);
		});
}
