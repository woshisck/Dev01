#if WITH_DEV_AUTOMATION_TESTS

#include "MaterialBatch/TextureCollectionBatchPlan.h"
#include "Misc/AutomationTest.h"
#include <limits>

namespace TCB = DevKitTextureCollectionBatch;

namespace
{
TCB::FMaterialInput MakeMaterial(const TCHAR* Path, const TCHAR* TexturePath = TEXT("/Game/T_Shared.T_Shared"), int32 Width = 512)
{
	TCB::FMaterialInput Input;
	Input.Path = Path; Input.MasterPath = TEXT("/Game/M_Master.M_Master"); Input.StateKey = TEXT("Opaque;DefaultLit;OneSided");
	Input.bKnownState = true; Input.bOpaqueSurface = true;
	TCB::FParameter Parameter; Parameter.Name = TEXT("Roughness"); Parameter.Values = { 0.375f }; Input.Parameters.Add(Parameter);
	TCB::FTexture Texture; Texture.ParameterName = TEXT("BaseColor"); Texture.Channel = TEXT("BaseColor"); Texture.Path = TexturePath;
	Texture.Width = Width; Texture.Height = Width; Input.Textures.Add(Texture);
	return Input;
}

TCB::FTextureIdentity FindTexture(const TCB::FRegistry& Registry, const FString& Path)
{
	const TCB::FTextureIdentity* Found = Registry.Textures.FindByPredicate([&](const TCB::FTextureIdentity& Entry) { return Entry.Path == Path; });
	return Found ? *Found : TCB::FTextureIdentity();
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTCPlanStableOrderTest, "DevKitEditor.MaterialBatch.TextureCollection.StableIdsAndSlots",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTCPlanStableOrderTest::RunTest(const FString& Parameters)
{
	const TCB::FMaterialInput A = MakeMaterial(TEXT("/Game/MI_A.MI_A"), TEXT("/Game/T_A.T_A"));
	const TCB::FMaterialInput B = MakeMaterial(TEXT("/Game/MI_B.MI_B"), TEXT("/Game/T_B.T_B"));
	const TCB::FPlan First = TCB::FPlanner::Build({ A, B });
	const TCB::FPlan Reordered = TCB::FPlanner::Build({ B, A }, First.Registry);
	TestTrue(TEXT("Both plans are valid"), First.IsValid() && Reordered.IsValid());
	TestEqual(TEXT("Input order preserves the complete identity registry"), TCB::FPlanner::WriteRegistry(First.Registry), TCB::FPlanner::WriteRegistry(Reordered.Registry));
	const TCB::FPlan InitialReverse = TCB::FPlanner::Build({ B, A });
	TestEqual(TEXT("Initial allocation is deterministic"), TCB::FPlanner::WriteRegistry(First.Registry), TCB::FPlanner::WriteRegistry(InitialReverse.Registry));
	for (const FString& Channel : TCB::FPlanner::Channels())
	{
		TestTrue(TEXT("Every channel reserves fallback slot zero"), First.Registry.Textures.ContainsByPredicate(
			[&](const TCB::FTextureIdentity& Entry) { return Entry.Channel == Channel && Entry.Slot == 0 && Entry.TextureId == 0 && Entry.Path.IsEmpty(); }));
	}
	TCB::FRegistry RoundTrip; FString Error;
	TestTrue(TEXT("Persistent JSON round trips"), TCB::FPlanner::ReadRegistry(TCB::FPlanner::WriteRegistry(First.Registry), RoundTrip, Error));
	TestEqual(TEXT("Round trip preserves identity and metadata"), TCB::FPlanner::WriteRegistry(First.Registry), TCB::FPlanner::WriteRegistry(RoundTrip));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTCPlanTombstoneTest, "DevKitEditor.MaterialBatch.TextureCollection.AppendOnlyTombstones",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTCPlanTombstoneTest::RunTest(const FString& Parameters)
{
	const TCB::FMaterialInput A = MakeMaterial(TEXT("/Game/MI_A.MI_A"), TEXT("/Game/T_A.T_A"));
	const TCB::FMaterialInput B = MakeMaterial(TEXT("/Game/MI_B.MI_B"), TEXT("/Game/T_B.T_B"));
	const TCB::FMaterialInput C = MakeMaterial(TEXT("/Game/MI_C.MI_C"), TEXT("/Game/T_C.T_C"));
	const TCB::FPlan First = TCB::FPlanner::Build({ A, B });
	const TCB::FTextureIdentity Original = FindTexture(First.Registry, A.Textures[0].Path);
	const TCB::FPlan Removed = TCB::FPlanner::Build({ B, C }, First.Registry);
	const TCB::FTextureIdentity Missing = FindTexture(Removed.Registry, A.Textures[0].Path);
	TestTrue(TEXT("Missing entries remain tombstones"), Missing.bTombstone);
	TestEqual(TEXT("Tombstone keeps original slot"), Missing.Slot, Original.Slot);
	TestTrue(TEXT("New entries append instead of recycling removed slots"), FindTexture(Removed.Registry, C.Textures[0].Path).Slot > FindTexture(First.Registry, B.Textures[0].Path).Slot);
	const TCB::FPlan Restored = TCB::FPlanner::Build({ C, B, A }, Removed.Registry);
	const TCB::FTextureIdentity Returned = FindTexture(Restored.Registry, A.Textures[0].Path);
	TestFalse(TEXT("Reentry activates the original entry"), Returned.bTombstone);
	TestEqual(TEXT("Reentry preserves texture ID"), Returned.TextureId, Original.TextureId);
	TestEqual(TEXT("Reentry preserves slot"), Returned.Slot, Original.Slot);
	TestEqual(TEXT("Reentry preserves material ID"), Restored.Materials[0].MaterialId, First.Materials[0].MaterialId);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTCPlanMixedSizesTest, "DevKitEditor.MaterialBatch.TextureCollection.PreservesDifferentTextureSizes",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTCPlanMixedSizesTest::RunTest(const FString& Parameters)
{
	const TCB::FPlan Plan = TCB::FPlanner::Build({ MakeMaterial(TEXT("/Game/MI_A.MI_A"), TEXT("/Game/T_Small.T_Small"), 256),
		MakeMaterial(TEXT("/Game/MI_B.MI_B"), TEXT("/Game/T_Large.T_Large"), 2048) });
	TestTrue(TEXT("Different dimensions are supported without array resizing"), Plan.IsValid());
	TestEqual(TEXT("Small source dimensions stay unchanged"), FindTexture(Plan.Registry, TEXT("/Game/T_Small.T_Small")).Width, 256);
	TestEqual(TEXT("Large source dimensions stay unchanged"), FindTexture(Plan.Registry, TEXT("/Game/T_Large.T_Large")).Width, 2048);
	TestEqual(TEXT("Both materials are candidates"), Plan.Rows.Num(), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTCPlanCollisionTest, "DevKitEditor.MaterialBatch.TextureCollection.DeduplicationChecksFullCanonicalRecords",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTCPlanCollisionTest::RunTest(const FString& Parameters)
{
	TCB::FMaterialInput A = MakeMaterial(TEXT("/Game/MI_A.MI_A"));
	TCB::FMaterialInput B = MakeMaterial(TEXT("/Game/MI_B.MI_B"));
	TCB::FMaterialInput C = MakeMaterial(TEXT("/Game/MI_C.MI_C")); C.Parameters[0].Values[0] = 0.37500003f;
	const TCB::FPlan Plan = TCB::FPlanner::Build({ A, B, C }, TCB::FRegistry(), [](const FString&) { return 7u; });
	TestEqual(TEXT("Identical parameters share a row even with a forced collision bucket"), Plan.Materials[0].ParameterRow, Plan.Materials[1].ParameterRow);
	TestTrue(TEXT("A distinct float32 value survives a hash collision"), Plan.Materials[0].ParameterRow != Plan.Materials[2].ParameterRow);
	TestEqual(TEXT("Full float32 values are preserved"), Plan.Rows[Plan.Materials[2].ParameterRow].Parameters[0].Values[0], C.Parameters[0].Values[0]);
	A.Parameters[0].Values[0] = -0.0f; B.Parameters[0].Values[0] = 0.0f;
	const TCB::FPlan Zero = TCB::FPlanner::Build({ B, A });
	TestEqual(TEXT("Negative zero normalizes to positive zero"), Zero.Rows.Num(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTCPlanStateTest, "DevKitEditor.MaterialBatch.TextureCollection.RenderStateAndUnknownInputsFailClosed",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTCPlanStateTest::RunTest(const FString& Parameters)
{
	TCB::FMaterialInput A = MakeMaterial(TEXT("/Game/MI_A.MI_A"));
	TCB::FMaterialInput B = MakeMaterial(TEXT("/Game/MI_B.MI_B")); B.StateKey = TEXT("Opaque;DefaultLit;TwoSided");
	TCB::FMaterialInput C = MakeMaterial(TEXT("/Game/MI_C.MI_C")); C.StaticParameters.Add(TEXT("Switch:Detail:1"));
	TCB::FMaterialInput Unknown = MakeMaterial(TEXT("/Game/MI_Unknown.MI_Unknown")); Unknown.bKnownState = false;
	TCB::FMaterialInput WPO = MakeMaterial(TEXT("/Game/MI_WPO.MI_WPO")); WPO.bUsesWorldPositionOffset = true;
	TCB::FMaterialInput PDO = MakeMaterial(TEXT("/Game/MI_PDO.MI_PDO")); PDO.bUsesPixelDepthOffset = true;
	const TCB::FPlan Plan = TCB::FPlanner::Build({ A, B, C, PDO, Unknown, WPO });
	TestEqual(TEXT("Different render/static states remain distinct rows"), Plan.Rows.Num(), 3);
	TestTrue(TEXT("Different render state splits candidate keys"), Plan.Materials[0].CandidateKey != Plan.Materials[1].CandidateKey);
	TestTrue(TEXT("Static switches split candidate keys"), Plan.Materials[0].CandidateKey != Plan.Materials[2].CandidateKey);
	TestTrue(TEXT("PDO is rejected"), !Plan.Materials[3].Rejection.IsEmpty());
	TestTrue(TEXT("Unknown state is rejected"), !Plan.Materials[4].Rejection.IsEmpty());
	TestTrue(TEXT("WPO is rejected"), !Plan.Materials[5].Rejection.IsEmpty());
	TCB::FMaterialInput Duplicate = A;
	const TCB::FParameter DuplicateParameter = Duplicate.Parameters[0];
	Duplicate.Parameters.Add(DuplicateParameter);
	TestTrue(TEXT("Duplicate parameter identity is rejected"), !TCB::FPlanner::Build({ Duplicate }).Materials[0].Rejection.IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTCPlanNaNTest, "DevKitEditor.MaterialBatch.TextureCollection.RejectsNonFiniteValuesAndInvalidRegistry",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTCPlanNaNTest::RunTest(const FString& Parameters)
{
	TCB::FMaterialInput Input = MakeMaterial(TEXT("/Game/MI_A.MI_A"));
	Input.Parameters[0].Values[0] = std::numeric_limits<float>::quiet_NaN();
	const TCB::FPlan Plan = TCB::FPlanner::Build({ Input });
	TestTrue(TEXT("NaN has an explicit rejection"), Plan.Materials[0].Rejection.Contains(TEXT("Non-finite")));
	TestEqual(TEXT("NaN never enters a parameter table"), Plan.Rows.Num(), 0);
	TCB::FRegistry Invalid; TCB::FMaterialIdentity Entry; Entry.Path = Input.Path; Entry.MaterialId = 3; Invalid.Materials.Add(Entry);
	TestFalse(TEXT("A registry that can recycle allocated IDs is rejected"), TCB::FPlanner::Build({ Input }, Invalid).IsValid());
	TCB::FRegistry Parsed; FString Error;
	TestFalse(TEXT("Unknown registry schemas are rejected"), TCB::FPlanner::ReadRegistry(TEXT("{\"schema\":\"unknown\"}"), Parsed, Error));
	return true;
}

#endif
