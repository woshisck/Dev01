// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

// The water actor (ASantiagoWaterVolume): settings, surface mesh, simulation driver and gameplay wave queries.
public class SantiagoWater : ModuleRules
{
	public SantiagoWater(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "SantiagoOcean" });
		PrivateDependencyModuleNames.AddRange(new string[] { "RenderCore", "RHI", "MeshDescription", "StaticMeshDescription" });
	}
}
