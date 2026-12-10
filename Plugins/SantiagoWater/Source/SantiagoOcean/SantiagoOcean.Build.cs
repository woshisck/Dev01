// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

// FFT ocean compute shaders and their render-thread driver. Loaded at PostConfigInit (see SantiagoWater.uplugin) because
// global shaders must be registered before the engine initialises its shader types, so it must not depend on Engine.
public class SantiagoOcean : ModuleRules
{
	public SantiagoOcean(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "RenderCore", "RHI", "Projects" });
	}
}
