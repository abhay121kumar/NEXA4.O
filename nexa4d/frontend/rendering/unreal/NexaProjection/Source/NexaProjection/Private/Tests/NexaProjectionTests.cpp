// Phase 3 automation tests (headless, -nullrhi). Written before the adapter was built; assertions frozen.
// Checkpoints: the same stored world renders without Unreal-specific data in the core; every visible selectable
// part maps to a persistent entity; timeline movement changes the world; renderer restart does not destroy state.
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "NexaEntityActor.h"
#include "NexaProjectionSubsystem.h"

namespace
{
	constexpr EAutomationTestFlags NexaFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::CommandletContext | EAutomationTestFlags::ProductFilter;
	const FString Fixture = FString(TEXT(NEXA4D_ROOT)) / TEXT("backend/assets/fixtures/v1/piston_assembly.json");

	struct FTestWorld
	{
		UWorld* World = nullptr;
		FTestWorld()
		{
			World = UWorld::CreateWorld(EWorldType::Game, false, TEXT("NexaProjectionTest"));
			FWorldContext& Ctx = GEngine->CreateNewWorldContext(EWorldType::Game); Ctx.SetCurrentWorld(World);
			FURL URL; World->InitializeActorsForPlay(URL); World->BeginPlay();
		}
		~FTestWorld() { if (World) { GEngine->DestroyWorldContext(World); World->DestroyWorld(false); } }
		UNexaProjectionSubsystem* Projection() const { return World->GetSubsystem<UNexaProjectionSubsystem>(); }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaCoreHasNoUnrealDependency, "NexaStudio.Projection.P3_1_CoreHasNoUnrealDependency", NexaFlags)
bool FNexaCoreHasNoUnrealDependency::RunTest(const FString&)
{
	TArray<FString> Files; IFileManager::Get().FindFilesRecursive(Files, *(FString(TEXT(NEXA4D_ROOT)) / TEXT("backend/libs")), TEXT("*.hpp"), true, false);
	TestTrue(TEXT("core headers found"), Files.Num() >= 15);
	int32 Hits = 0;
	for (const FString& F : Files)
	{
		FString Text; FFileHelper::LoadFileToString(Text, *F);
		if (Text.Contains(TEXT("CoreMinimal.h")) || Text.Contains(TEXT("#include \"Engine/")) || Text.Contains(TEXT("UObject/")) || Text.Contains(TEXT("SlateCore")) || Text.Contains(TEXT("GENERATED_BODY"))) { Hits++; AddError(FString::Printf(TEXT("Unreal include in core: %s"), *F)); }
	}
	TestEqual(TEXT("no Unreal headers inside backend/libs/"), Hits, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaLoadAndProject, "NexaStudio.Projection.P3_2_EveryVisiblePartMapsToAPersistentEntity", NexaFlags)
bool FNexaLoadAndProject::RunTest(const FString&)
{
	FTestWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
	if (!TestNotNull(TEXT("subsystem"), P)) return false;
	FString Err; const bool bLoaded = P->LoadWorldFile(Fixture, Err);
	TestTrue(FString::Printf(TEXT("fixture loads (%s)"), *Err), bLoaded);
	if (!bLoaded) return false;
	int32 WithGeometry = 0; for (const auto& Pair : P->GetKernel()->view().entities()) if (!P->GetKernel()->view().componentsOf(Pair.first, "geometry").empty()) WithGeometry++;
	TestEqual(TEXT("one actor per entity with geometry"), P->ActorCount(), WithGeometry);
	TestTrue(TEXT("the root (no geometry) has no actor"), P->ActorFor(P->GetKernel()->view().roots()[0]) == nullptr);
	bool Bijection = true;
	for (uint64 Id : P->ProjectedEntities()) { ANexaEntityActor* A = P->ActorFor(Id); if (!A || A->EntityId != Id || P->EntityFor(A) != Id || !P->GetKernel()->view().hasEntity(Id)) Bijection = false; }
	TestTrue(TEXT("actor <-> entity id is a bijection"), Bijection);
	TestTrue(TEXT("ids are the world's persistent ids, not actor names"), P->ProjectedEntities().Num() > 0 && P->GetKernel()->view().hasEntity(P->ProjectedEntities()[0]));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaTimelineChangesWorld, "NexaStudio.Projection.P3_3_TimelineMovementChangesTheWorld", NexaFlags)
bool FNexaTimelineChangesWorld::RunTest(const FString&)
{
	FTestWorld TW; UNexaProjectionSubsystem* P = TW.Projection(); FString Err;
	if (!P || !P->LoadWorldFile(Fixture, Err)) { AddError(Err); return false; }
	P->RefineSome(10000);
	uint64 Crank = 0; for (const auto& Pair : P->GetKernel()->view().entities()) if (Pair.second.name == "crankshaft") Crank = Pair.first;
	ANexaEntityActor* A = P->ActorFor(Crank);
	if (!TestNotNull(TEXT("crankshaft actor"), A)) return false;
	P->SetTime(0.0); const FRotator R0 = A->GetActorRotation(); const FVector L0 = A->GetActorLocation();
	P->SetTime(0.10); const FRotator R1 = A->GetActorRotation();
	TestTrue(TEXT("rotation differs between t=0 and t=0.10 s"), !R0.Equals(R1, 0.5f));
	P->SetTime(0.0); const FRotator R2 = A->GetActorRotation();
	TestTrue(TEXT("deterministic: back to t=0 restores the pose"), R0.Equals(R2, 0.001f) && L0.Equals(A->GetActorLocation(), 0.01f));
	uint64 Piston = 0; for (const auto& Pair : P->GetKernel()->view().entities()) if (Pair.second.name == "piston_1") Piston = Pair.first;
	ANexaEntityActor* B = P->ActorFor(Piston);
	P->SetTime(0.0); const FVector P0 = B ? B->GetActorLocation() : FVector::ZeroVector;
	P->SetTime(0.125); const FVector P1 = B ? B->GetActorLocation() : FVector::ZeroVector;
	TestTrue(TEXT("piston translates over time"), B && !P0.Equals(P1, 0.1f));
	TestTrue(TEXT("world content hash unchanged by time (projection only)"), P->ContentHash() == P->GetKernel()->view().contentHash());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaRendererRestartKeepsWorld, "NexaStudio.Projection.P3_4_RendererRestartDoesNotDestroyWorldState", NexaFlags)
bool FNexaRendererRestartKeepsWorld::RunTest(const FString&)
{
	FTestWorld TW; UNexaProjectionSubsystem* P = TW.Projection(); FString Err;
	if (!P || !P->LoadWorldFile(Fixture, Err)) { AddError(Err); return false; }
	P->RefineSome(10000);
	const uint64 HashBefore = P->ContentHash(); const int32 ActorsBefore = P->ActorCount(); TArray<uint64> IdsBefore = P->ProjectedEntities(); IdsBefore.Sort();
	uint64 Crank = 0; for (const auto& Pair : P->GetKernel()->view().entities()) if (Pair.second.name == "crankshaft") Crank = Pair.first;
	P->Select(Crank);
	P->RebuildProjection();   // the renderer layer dies and is recreated; the kernel is untouched
	TArray<uint64> IdsAfter = P->ProjectedEntities(); IdsAfter.Sort();
	TestTrue(TEXT("world hash identical across renderer restart"), P->ContentHash() == HashBefore);
	TestEqual(TEXT("same number of actors after rebuild"), P->ActorCount(), ActorsBefore);
	TestTrue(TEXT("same persistent ids after rebuild"), IdsBefore == IdsAfter);
	TestTrue(TEXT("selection survives (kernel-side state)"), P->SelectedEntity() == Crank && P->ActorFor(Crank) && P->ActorFor(Crank)->bHighlighted);
	// persisted across processes: save, load into a second subsystem world, compare
	const FString Path = FString(TEXT(NEXA4D_ROOT)) / TEXT("builds/ue/test-autosave.json");
	FString SaveErr; TestTrue(TEXT("autosave writes"), P->SaveWorldFile(Path, SaveErr));
	FTestWorld TW2; UNexaProjectionSubsystem* P2 = TW2.Projection(); FString Err2;
	TestTrue(TEXT("autosave loads in a fresh world"), P2 && P2->LoadWorldFile(Path, Err2));
	if (P2) TestTrue(TEXT("hash identical after reload"), P2->ContentHash() == HashBefore);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaProgressiveRefinement, "NexaStudio.Projection.P3_5_CoarseGeometryIsProgressivelyReplaced", NexaFlags)
bool FNexaProgressiveRefinement::RunTest(const FString&)
{
	FTestWorld TW; UNexaProjectionSubsystem* P = TW.Projection(); FString Err;
	if (!P || !P->LoadWorldFile(Fixture, Err)) { AddError(Err); return false; }
	TestEqual(TEXT("everything starts coarse"), P->CoarseCount(), P->ActorCount());
	const int32 Step1 = P->RefineSome(3);
	TestEqual(TEXT("refinement is bounded per call"), Step1, 3);
	TestEqual(TEXT("three refined"), P->CoarseCount(), P->ActorCount() - 3);
	int32 Guard = 0; while (P->CoarseCount() > 0 && Guard++ < 100) P->RefineSome(5);
	TestEqual(TEXT("eventually nothing is coarse"), P->CoarseCount(), 0);
	uint64 Block = 0; for (const auto& Pair : P->GetKernel()->view().entities()) if (Pair.second.name == "block") Block = Pair.first;
	TestTrue(TEXT("refined actors keep their persistent id"), P->ActorFor(Block) && P->ActorFor(Block)->EntityId == Block && !P->ActorFor(Block)->bCoarse);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaSelectionIsolation, "NexaStudio.Projection.P3_6_SelectionAndPartIsolation", NexaFlags)
bool FNexaSelectionIsolation::RunTest(const FString&)
{
	FTestWorld TW; UNexaProjectionSubsystem* P = TW.Projection(); FString Err;
	if (!P || !P->LoadWorldFile(Fixture, Err)) { AddError(Err); return false; }
	P->RefineSome(10000);
	uint64 Block = 0, Crank = 0; for (const auto& Pair : P->GetKernel()->view().entities()) { if (Pair.second.name == "block") Block = Pair.first; if (Pair.second.name == "crankshaft") Crank = Pair.first; }
	P->Select(Crank);
	TestTrue(TEXT("selected actor highlighted"), P->ActorFor(Crank)->bHighlighted && !P->ActorFor(Block)->bHighlighted);
	P->Select(Block);
	TestTrue(TEXT("selection moves"), P->ActorFor(Block)->bHighlighted && !P->ActorFor(Crank)->bHighlighted);
	P->Isolate(Block);   // block and its valves stay visible; crankshaft hidden
	TestTrue(TEXT("isolated subtree visible"), !P->ActorFor(Block)->IsHidden());
	TestTrue(TEXT("others hidden"), P->ActorFor(Crank)->IsHidden());
	int32 Visible = 0; for (uint64 Id : P->ProjectedEntities()) if (!P->ActorFor(Id)->IsHidden()) Visible++;
	TestEqual(TEXT("visible = block + its 4 valves"), Visible, 5);
	P->ClearIsolation();
	TestTrue(TEXT("all visible again"), !P->ActorFor(Crank)->IsHidden());
	TestTrue(TEXT("describe gives name and geometry"), P->DescribeEntity(Block).Contains(TEXT("block")) && P->DescribeEntity(Block).Contains(TEXT("geometry")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaIncrementalDeltas, "NexaStudio.Projection.P3_7_ProjectionFollowsKernelDeltasIncrementally", NexaFlags)
bool FNexaIncrementalDeltas::RunTest(const FString&)
{
	FTestWorld TW; UNexaProjectionSubsystem* P = TW.Projection(); FString Err;
	if (!P || !P->LoadWorldFile(Fixture, Err)) { AddError(Err); return false; }
	const int32 SpawnedAtLoad = P->SpawnedTotal(); const int32 ActorsAtLoad = P->ActorCount();
	const uint64 Root = P->GetKernel()->view().roots()[0];
	nexa::transactions::WorldChangeSet CS; nexa::foundation::PropertyBag G; G.set("primitive", std::string("box")); G.set("x", nexa::foundation::metres(0.05)); G.set("y", nexa::foundation::metres(0.05)); G.set("z", nexa::foundation::metres(0.05));
	for (int32 I = 0; I < 100; ++I) CS.ops.push_back(nexa::transactions::ops::addEntity("added_" + std::to_string(I), "test.part", Root));
	auto R = P->GetKernel()->submit(CS);
	TestTrue(TEXT("change set applied"), R.ok());
	nexa::transactions::WorldChangeSet CS2; for (uint64 Id : R.value().created_entities) CS2.ops.push_back(nexa::transactions::ops::addComponent(Id, "geometry", G));
	TestTrue(TEXT("components added"), P->GetKernel()->submit(CS2).ok());
	P->Tick(0.016f);
	TestEqual(TEXT("100 new actors from deltas"), P->ActorCount(), ActorsAtLoad + 100);
	TestEqual(TEXT("no rescan: exactly 100 spawns"), P->SpawnedTotal(), SpawnedAtLoad + 100);
	nexa::transactions::WorldChangeSet RM; RM.ops.push_back(nexa::transactions::ops::removeEntity(R.value().created_entities[0]));
	TestTrue(TEXT("removal applied"), P->GetKernel()->submit(RM).ok());
	P->Tick(0.016f);
	TestEqual(TEXT("removed entity's actor destroyed"), P->ActorCount(), ActorsAtLoad + 99);
	TestTrue(TEXT("undo through the kernel restores the actor"), P->GetKernel()->undo());
	P->Tick(0.016f);
	TestEqual(TEXT("actor restored"), P->ActorCount(), ActorsAtLoad + 100);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaSmoothDuringBackground, "NexaStudio.Projection.P3_8_ProjectionTickStaysUnderBudgetDuringBackgroundWork", NexaFlags)
bool FNexaSmoothDuringBackground::RunTest(const FString&)
{
	FTestWorld TW; UNexaProjectionSubsystem* P = TW.Projection(); FString Err;
	if (!P || !P->LoadWorldFile(Fixture, Err)) { AddError(Err); return false; }
	const uint64 Root = P->GetKernel()->view().roots()[0];
	const int32 EntitiesAtLoad = P->EntityCount();
	for (int32 C = 0; C < 30; ++C)
		P->GetKernel()->scheduleJob("gen", [Root, C](const std::atomic<bool>&) {
			nexa::transactions::WorldChangeSet CS;
			for (int32 I = 0; I < 100; ++I) CS.ops.push_back(nexa::transactions::ops::addEntity("g_" + std::to_string(C) + "_" + std::to_string(I), "generated.part", Root));
			return CS;
		});
	double MaxMs = 0.0; int32 Ticks = 0;
	while ((P->GetKernel()->pendingJobs() > 0 || Ticks < 60) && Ticks < 2000)
	{
		const double T0 = FPlatformTime::Seconds(); P->Tick(0.016f); MaxMs = FMath::Max(MaxMs, (FPlatformTime::Seconds() - T0) * 1000.0); Ticks++;
		FPlatformProcess::Sleep(0.002f);
	}
	AddInfo(FString::Printf(TEXT("ticks=%d max subsystem tick=%.2f ms entities=%d"), Ticks, MaxMs, P->EntityCount()));
	TestTrue(TEXT("no projection tick over 100 ms while 3,000 parts generate"), MaxMs <= 100.0);
	TestEqual(TEXT("all generated parts present"), P->EntityCount(), EntitiesAtLoad + 3000);
	return true;
}

// ---- Phase 5 render agreement: a part turned in the world must be turned the same way on screen. Nothing with a
// tilted part had been rendered before the stool, so this had never been checked.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaRotationAgreesWithWorld, "NexaStudio.Projection.P3_9_RendererAgreesWithTheWorldOnRotatedParts", NexaFlags)
bool FNexaRotationAgreesWithWorld::RunTest(const FString&)
{
	// a stool leg: tilted 8 degrees about y (negative, so its top leans towards -x), then yawed to face angle phi
	const double Tilt = -8.0, Yaws[] = { 90.0, 210.0, 330.0 };
	bool AllAgree = true;
	for (double Yaw : Yaws)
	{
		nexa::foundation::Transform T; T.rotation_deg = { 0.0, Tilt, Yaw };
		const nexa::foundation::Vec3 WorldUp = T.rotationQuat().rotate({ 0.0, 0.0, 1.0 });
		const FVector UnrealUp = NexaRender::ToUnreal(T).GetRotation().RotateVector(FVector::UpVector);
		const FVector Expected(WorldUp.x, WorldUp.y, WorldUp.z);
		if (!UnrealUp.Equals(Expected, 1e-4f))
		{
			AllAgree = false;
			AddInfo(FString::Printf(TEXT("yaw %.0f: world up %s, unreal up %s"), Yaw, *Expected.ToString(), *UnrealUp.ToString()));
		}
	}
	TestTrue(TEXT("the renderer turns a part exactly the way the world says it is turned"), AllAgree);
	// and a plain yaw, which every earlier test relied on, still agrees
	nexa::foundation::Transform Y; Y.rotation_deg = { 0.0, 0.0, 90.0 };
	const nexa::foundation::Vec3 WorldFwd = Y.rotationQuat().rotate({ 1.0, 0.0, 0.0 });
	const FVector UnrealFwd = NexaRender::ToUnreal(Y).GetRotation().RotateVector(FVector::ForwardVector);
	TestTrue(TEXT("a plain yaw agrees too"), UnrealFwd.Equals(FVector(WorldFwd.x, WorldFwd.y, WorldFwd.z), 1e-4f));
	// roll and a rotation about all three axes agree as well
	bool ThreeAxes = true;
	const nexa::foundation::Vec3 Cases[] = { { 30.0, 0.0, 0.0 }, { 30.0, -20.0, 140.0 }, { -45.0, 60.0, -30.0 } };
	for (const auto& Deg : Cases)
	{
		nexa::foundation::Transform R; R.rotation_deg = Deg;
		for (const nexa::foundation::Vec3 Axis : { nexa::foundation::Vec3{ 1, 0, 0 }, nexa::foundation::Vec3{ 0, 1, 0 }, nexa::foundation::Vec3{ 0, 0, 1 } })
		{
			const nexa::foundation::Vec3 W = R.rotationQuat().rotate(Axis);
			const FVector U = NexaRender::ToUnreal(R).GetRotation().RotateVector(FVector(Axis.x, Axis.y, Axis.z));
			if (!U.Equals(FVector(W.x, W.y, W.z), 1e-4f)) ThreeAxes = false;
		}
	}
	TestTrue(TEXT("roll, and rotations about all three axes at once, agree"), ThreeAxes);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaDynamicOffsetAxes, "NexaStudio.Projection.P3_10_TimeDrivenOffsetsFollowTheirNames", NexaFlags)
bool FNexaDynamicOffsetAxes::RunTest(const FString&)
{
	nexa::foundation::PropertyBag Bag;
	Bag.set("assembly_x_m", 0.2); Bag.set("assembly_z_m", 0.3); Bag.set("spin_deg", 45.0);
	const FTransform Offset = NexaRender::DynamicOffset(Bag);
	TestTrue(TEXT("x and z offsets land on their own axes, in centimetres"), Offset.GetTranslation().Equals(FVector(20.f, 0.f, 30.f), 1e-3f));
	TestTrue(TEXT("a *_deg variable still yaws"), FMath::IsNearlyEqual(Offset.Rotator().Yaw, 45.f, 1e-3f) && FMath::IsNearlyZero(Offset.Rotator().Pitch, 1e-3f));
	nexa::foundation::PropertyBag Legacy;
	Legacy.set("lift_m", 0.1);
	TestTrue(TEXT("a plain *_m variable still means vertical"), NexaRender::DynamicOffset(Legacy).GetTranslation().Equals(FVector(0.f, 0.f, 10.f), 1e-3f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaDynamicOffsetIsNotScaled, "NexaStudio.Projection.P3_11_TimeDrivenOffsetsAreNotShrunkByPartSize", NexaFlags)
bool FNexaDynamicOffsetIsNotScaled::RunTest(const FString&)
{
	FTestWorld TW;
	ANexaEntityActor* Actor = TW.World->SpawnActor<ANexaEntityActor>();
	if (!TestNotNull(TEXT("actor"), Actor)) return false;
	NexaRender::FRenderItem Thin;
	Thin.Entity = 1; Thin.bHasGeometry = true; Thin.Primitive = NexaRender::EPrimitive::Cylinder;
	Thin.Scale = FVector(0.32, 0.32, 0.03);                         // a seat: 32 cm across, 3 cm thick
	Thin.Transform = FTransform(FQuat::Identity, FVector(0.f, 0.f, 43.5f), FVector::OneVector);
	Actor->Configure(Thin, false);
	const FVector Before = Actor->GetActorLocation();
	nexa::foundation::PropertyBag Lift; Lift.set("assembly_z_m", 0.30);
	Actor->ApplyDynamic(NexaRender::DynamicOffset(Lift));
	const FVector After = Actor->GetActorLocation();
	TestTrue(TEXT("a 30 cm lift moves the part 30 cm, whatever its own size"), FMath::IsNearlyEqual(After.Z - Before.Z, 30.f, 0.05f));
	TestTrue(TEXT("the part keeps its size while lifted"), Actor->GetActorScale3D().Equals(FVector(0.32f, 0.32f, 0.03f), 1e-4f));
	nexa::foundation::PropertyBag Sideways; Sideways.set("assembly_x_m", 0.22);
	Actor->ApplyDynamic(NexaRender::DynamicOffset(Sideways));
	TestTrue(TEXT("a sideways shift moves the part sideways by the full amount"), FMath::IsNearlyEqual(Actor->GetActorLocation().X - Before.X, 22.f, 0.05f) && FMath::IsNearlyEqual(Actor->GetActorLocation().Z, Before.Z, 0.05f));
	Actor->ApplyDynamic(FTransform::Identity);
	TestTrue(TEXT("no offset puts it back exactly"), Actor->GetActorLocation().Equals(Before, 0.01f));
	return true;
}

// Added 2026-09-07: a seat painted black photographed with a grey top, because the engine's cylinder has one section
// for its sides and another for its ends, and only the first slot was being set.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaEverySlotIsPainted, "NexaStudio.Projection.P3_12_EverySlotOfAPartCarriesItsColour", NexaFlags)
bool FNexaEverySlotIsPainted::RunTest(const FString&)
{
	FTestWorld TW; UNexaProjectionSubsystem* P = TW.Projection(); FString Err;
	if (!P || !P->LoadWorldFile(Fixture, Err)) { AddError(Err); return false; }
	P->RefineSome(10000);
	int32 checked = 0;
	for (uint64 E : P->ProjectedEntities())
	{
		const ANexaEntityActor* A = P->ActorFor(E);
		if (!A) continue;
		const UStaticMeshComponent* M = A->FindComponentByClass<UStaticMeshComponent>();
		if (!M || M->GetNumMaterials() == 0) continue;
		bool allTheSame = true;
		const UMaterialInterface* First = M->GetMaterial(0);
		for (int32 Slot = 0; Slot < M->GetNumMaterials(); ++Slot) if (M->GetMaterial(Slot) != First) allTheSame = false;
		TestTrue(*FString::Printf(TEXT("every slot of %s is the part's own material"), *A->EntityName), allTheSame);
		if (First) checked++;
	}
	TestTrue(TEXT("there were parts to check"), checked > 0);
	return true;
}

#endif
