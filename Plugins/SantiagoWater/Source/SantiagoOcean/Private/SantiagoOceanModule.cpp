// Copyright Epic Games, Inc. All Rights Reserved.

#include "Interfaces/IPluginManager.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "ShaderCore.h"

/** Maps the plugin's Shaders/ folder to the virtual path /SantiagoShaders so global shaders can include from it. */
class FSantiagoOceanModule : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
		const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("SantiagoWater"));
		check(Plugin.IsValid());
		AddShaderSourceDirectoryMapping(TEXT("/SantiagoShaders"), FPaths::Combine(Plugin->GetBaseDir(), TEXT("Shaders")));
	}
};

IMPLEMENT_MODULE(FSantiagoOceanModule, SantiagoOcean);
