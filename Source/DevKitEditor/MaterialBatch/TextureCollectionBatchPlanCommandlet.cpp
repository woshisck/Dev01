#include "MaterialBatch/TextureCollectionBatchPlanCommandlet.h"

#include "MaterialBatch/TextureCollectionBatchPlan.h"
#include "MaterialBatch/MaterialBatchBuildPlan.h"
#include "Engine/Texture2D.h"
#include "HAL/FileManager.h"
#include "MaterialShared.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

namespace TCB = DevKitTextureCollectionBatch;

namespace
{
TCB::FMaterialInput ReadMaterial(const FString& Path)
{
	TCB::FMaterialInput Input; Input.Path = Path;
	UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, *Path);
	if (!Material) { Input.Rejection = TEXT("Could not load UMaterialInterface"); return Input; }
	Input.Path = Material->GetPathName();
	UMaterial* Master = Material->GetMaterial();
	if (!Master) { Input.Rejection = TEXT("Missing master material"); return Input; }
	Input.MasterPath = Master->GetPathName();
	Input.bOpaqueSurface = Material->GetBlendMode() == BLEND_Opaque && Master->MaterialDomain == MD_Surface;
	Input.StateKey = FString::Printf(TEXT("PCD3D_SM6;Domain=%d;Blend=%d;Shading=%u;TwoSided=%d;DitheredLOD=%d;ShadowMasked=%d"),
		static_cast<int32>(Master->MaterialDomain), static_cast<int32>(Material->GetBlendMode()),
		static_cast<uint32>(Material->GetShadingModels().GetShadingModelField()), Material->IsTwoSided(),
		Material->IsDitheredLODTransition(), Material->GetCastDynamicShadowAsMasked());
	const FMaterialResource* Resource = Material->GetMaterialResource(SP_PCD3D_SM6);
	Input.bKnownState = Resource && Resource->GetGameThreadShaderMap();
	if (Input.bKnownState)
	{
		Input.bUsesWorldPositionOffset = Resource->MaterialUsesWorldPositionOffset_GameThread();
		Input.bUsesPixelDepthOffset = Resource->MaterialUsesPixelDepthOffset_GameThread();
	}
	FMaterialLayersFunctions Layers;
	if (Material->GetMaterialLayers(Layers) && !Layers.IsEmpty())
	{ Input.Rejection = TEXT("Material layers require an explicit parameter-layout adapter"); }
	if (Material->IsShadingModelFromMaterialExpression())
	{ Input.Rejection = TEXT("Expression-driven shading model requires explicit permutation verification"); }
	TSet<FName> Names;
	for (int32 TypeIndex = 0; TypeIndex < static_cast<int32>(EMaterialParameterType::Num); ++TypeIndex)
	{
		const EMaterialParameterType Type = static_cast<EMaterialParameterType>(TypeIndex);
		TArray<FMaterialParameterInfo> Infos; TArray<FGuid> Ids;
		Material->GetAllParameterInfoOfType(Type, Infos, Ids);
		for (const FMaterialParameterInfo& Info : Infos)
		{
			if (Info.Association != EMaterialParameterAssociation::GlobalParameter || Info.Index != INDEX_NONE
				|| Info.Name.IsNone() || Names.Contains(Info.Name))
			{ Input.Rejection = TEXT("Layered, duplicate or invalid parameter identity"); continue; }
			Names.Add(Info.Name);
			const FString Name = Info.Name.ToString();
			const FHashedMaterialParameterInfo Hashed(Info);
			bool bRead = false;
			switch (Type)
			{
			case EMaterialParameterType::Scalar:
			{
				float Value = 0.0f; bRead = Material->GetScalarParameterValue(Hashed, Value);
				TCB::FParameter Parameter; Parameter.Name = Name; Parameter.Values = { Value }; Input.Parameters.Add(Parameter);
				break;
			}
			case EMaterialParameterType::Vector:
			{
				FLinearColor Value = FLinearColor::Black; bRead = Material->GetVectorParameterValue(Hashed, Value);
				TCB::FParameter Parameter; Parameter.Name = Name; Parameter.Values = { Value.R, Value.G, Value.B, Value.A }; Input.Parameters.Add(Parameter);
				break;
			}
			case EMaterialParameterType::Texture:
			{
				UTexture* Value = nullptr; bRead = Material->GetTextureParameterValue(Hashed, Value);
				const UTexture2D* Texture = Cast<UTexture2D>(Value);
				if (!Texture || Texture->VirtualTextureStreaming)
				{ Input.Rejection = TEXT("Only non-VT Texture2D parameters are supported by this TC plan"); bRead = false; break; }
				TCB::FTexture Binding; Binding.ParameterName = Name; Binding.Path = Texture->GetPathName();
				Binding.Channel = FMaterialBatchBuildPlanBuilder::ClassifyTextureChannelName(Name);
				Binding.Width = Texture->Source.IsValid() ? Texture->Source.GetSizeX() : Texture->GetSizeX();
				Binding.Height = Texture->Source.IsValid() ? Texture->Source.GetSizeY() : Texture->GetSizeY();
				Input.Textures.Add(Binding); break;
			}
			case EMaterialParameterType::StaticSwitch:
			{
				bool Value = false; FGuid Guid;
				bRead = Material->GetStaticSwitchParameterValue(Hashed, Value, Guid);
				Input.StaticParameters.Add(FString::Printf(TEXT("Switch:%s:%d:%s"), *Name, Value, *Guid.ToString())); break;
			}
			case EMaterialParameterType::StaticComponentMask:
			{
				bool R = false, G = false, B = false, A = false; FGuid Guid;
				bRead = Material->GetStaticComponentMaskParameterValue(Hashed, R, G, B, A, Guid);
				Input.StaticParameters.Add(FString::Printf(TEXT("Mask:%s:%d%d%d%d:%s"), *Name, R, G, B, A, *Guid.ToString())); break;
			}
			default:
				Input.Rejection = FString::Printf(TEXT("Unsupported parameter type %d: %s"), TypeIndex, *Name); break;
			}
			if (!bRead && Input.Rejection.IsEmpty()) { Input.Rejection = FString::Printf(TEXT("Could not resolve effective parameter value: %s"), *Name); }
		}
	}
	return Input;
}

bool AbsoluteJsonPath(FString& Path)
{
	if (Path.IsEmpty() || FPaths::IsRelative(Path) || !FPaths::GetExtension(Path).Equals(TEXT("json"), ESearchCase::IgnoreCase)) { return false; }
	Path = FPaths::ConvertRelativePathToFull(Path); FPaths::NormalizeFilename(Path); FPaths::CollapseRelativeDirectories(Path); return true;
}

bool SaveJson(const FString& Path, const FString& Json, bool bNewFile)
{
	if (!IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true)) { return false; }
	return FFileHelper::SaveStringToFile(Json, *Path, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
		&IFileManager::Get(), bNewFile ? FILEWRITE_NoReplaceExisting : 0);
}
}

UTextureCollectionBatchPlanCommandlet::UTextureCollectionBatchPlanCommandlet()
{
	IsClient = false; IsEditor = true; IsServer = false; LogToConsole = true;
}

int32 UTextureCollectionBatchPlanCommandlet::Main(const FString& Params)
{
	if (FParse::Param(*Params, TEXT("Help")))
	{
		UE_LOG(LogTemp, Display, TEXT("-run=TextureCollectionBatchPlan -Materials=/Game/MI_A.MI_A,/Game/MI_B.MI_B [-Registry=absolute.json] [-Report=absolute.json] [-WriteRegistry=new-absolute.json]"));
		UE_LOG(LogTemp, Display, TEXT("inputSemantics=CompleteWorkingSetSnapshot. Materials must contain the complete working set for one registry scope. Omitted members become tombstones; this is not an incremental patch. Use separate registries per region/working set. No SavePackage or -Apply."));
		return 0;
	}
	FString MaterialsArg, RegistryPath, ReportPath, WriteRegistryPath;
	FParse::Value(*Params, TEXT("Materials="), MaterialsArg);
	FParse::Value(*Params, TEXT("Registry="), RegistryPath);
	FParse::Value(*Params, TEXT("Report="), ReportPath);
	FParse::Value(*Params, TEXT("WriteRegistry="), WriteRegistryPath);
	if (MaterialsArg.IsEmpty() || FParse::Param(*Params, TEXT("Apply")))
	{ UE_LOG(LogTemp, Error, TEXT("Use -Materials=/Game/Material,...; this commandlet supports dry-run plans only, never -Apply.")); return 1; }
	if (ReportPath.IsEmpty()) { ReportPath = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Reports/TextureCollectionBatchPlan.json")); }
	if (!AbsoluteJsonPath(ReportPath) || (!RegistryPath.IsEmpty() && !AbsoluteJsonPath(RegistryPath))
		|| (!WriteRegistryPath.IsEmpty() && !AbsoluteJsonPath(WriteRegistryPath)))
	{ UE_LOG(LogTemp, Error, TEXT("Registry, Report and WriteRegistry must be absolute filesystem paths ending in .json; asset-file outputs are prohibited.")); return 1; }
	if ((!RegistryPath.IsEmpty() && (ReportPath.Equals(RegistryPath, ESearchCase::IgnoreCase) || WriteRegistryPath.Equals(RegistryPath, ESearchCase::IgnoreCase)))
		|| (!WriteRegistryPath.IsEmpty() && (WriteRegistryPath.Equals(ReportPath, ESearchCase::IgnoreCase) || IFileManager::Get().FileExists(*WriteRegistryPath))))
	{ UE_LOG(LogTemp, Error, TEXT("Outputs must differ from the input registry; WriteRegistry must be a new file distinct from Report.")); return 1; }
	TCB::FRegistry Previous;
	if (!RegistryPath.IsEmpty())
	{
		FString Json, Error;
		if (!FFileHelper::LoadFileToString(Json, *RegistryPath) || !TCB::FPlanner::ReadRegistry(Json, Previous, Error))
		{ UE_LOG(LogTemp, Error, TEXT("Could not read registry %s: %s"), *RegistryPath, *Error); return 1; }
	}
	TArray<FString> Paths; MaterialsArg.ParseIntoArray(Paths, TEXT(","), true);
	if (Paths.IsEmpty()) { UE_LOG(LogTemp, Error, TEXT("Materials must contain at least one asset path.")); return 1; }
	TArray<TCB::FMaterialInput> Inputs;
	for (FString Path : Paths) { Path.TrimStartAndEndInline(); Inputs.Add(ReadMaterial(Path)); }
	const TCB::FPlan Plan = TCB::FPlanner::Build(Inputs, Previous);
	if (!Plan.IsValid()) { UE_LOG(LogTemp, Error, TEXT("TextureCollection plan failed: %s"), *Plan.Error); return 1; }
	if (!SaveJson(ReportPath, TCB::FPlanner::WritePlan(Plan), false))
	{ UE_LOG(LogTemp, Error, TEXT("Could not save plan: %s"), *ReportPath); return 1; }
	if (!WriteRegistryPath.IsEmpty() && !SaveJson(WriteRegistryPath, TCB::FPlanner::WriteRegistry(Plan.Registry), true))
	{ UE_LOG(LogTemp, Error, TEXT("Plan saved, but could not create new registry: %s"), *WriteRegistryPath); return 1; }
	int32 Candidates = 0;
	for (const TCB::FMaterialResult& Material : Plan.Materials)
	{
		if (Material.Rejection.IsEmpty()) { ++Candidates; }
		else { UE_LOG(LogTemp, Warning, TEXT("Rejected %s: %s"), *Material.Path, *Material.Rejection); }
	}
	UE_LOG(LogTemp, Display, TEXT("TextureCollection dry-run; inputSemantics=CompleteWorkingSetSnapshot (omitted members become tombstones): %d materials, %d candidates, %d distinct parameter rows. No assets modified; PSO/geometry compatibility and draw savings are unverified. Plan: %s"),
		Plan.Materials.Num(), Candidates, Plan.Rows.Num(), *ReportPath);
	return 0;
}
