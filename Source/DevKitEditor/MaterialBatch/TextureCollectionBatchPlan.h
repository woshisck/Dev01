#pragma once

#include "CoreMinimal.h"

// Persistent IDs identify catalog entries. Slots and parameter rows are separate namespaces.
// No GPU descriptors, UObject hard references, or serialized hash values belong in this contract.
namespace DevKitTextureCollectionBatch
{
struct FParameter
{
	FString Name;
	TArray<float> Values; // One scalar or four linear vector components, always full float32.
};

struct FTexture
{
	FString ParameterName;
	FString Channel;
	FString Path;
	int32 Width = 0;
	int32 Height = 0;
};

struct FMaterialInput
{
	FString Path;
	FString MasterPath;
	FString StateKey;
	TArray<FString> StaticParameters;
	TArray<FParameter> Parameters;
	TArray<FTexture> Textures;
	bool bKnownState = false;
	bool bOpaqueSurface = false;
	bool bUsesWorldPositionOffset = false;
	bool bUsesPixelDepthOffset = false;
	FString Rejection;
};

struct FMaterialIdentity
{
	FString Path;
	int32 MaterialId = 0;
	bool bTombstone = false;
};

struct FTextureIdentity
{
	FString Channel;
	FString Path;
	int32 TextureId = 0; // Zero is reserved for the channel's fallback entry.
	int32 Slot = 0;
	int32 Width = 0;
	int32 Height = 0;
	bool bTombstone = false;
};

struct FRegistry
{
	int32 NextMaterialId = 1;
	int32 NextTextureId = 1;
	TArray<FMaterialIdentity> Materials;
	TArray<FTextureIdentity> Textures;
};

struct FParameterRow
{
	FString Canonical;
	FString CandidateKey;
	TArray<FParameter> Parameters;
	TArray<FTexture> Textures;
};

struct FMaterialResult
{
	FString Path;
	int32 MaterialId = 0;
	int32 ParameterRow = INDEX_NONE;
	FString CandidateKey;
	FString Rejection;
};

struct FPlan
{
	FRegistry Registry;
	TArray<FParameterRow> Rows;
	TArray<FMaterialResult> Materials;
	FString Error;
	bool IsValid() const { return Error.IsEmpty(); }
};

class FPlanner
{
public:
	static const TArray<FString>& Channels();
	// Hash overrides are for collision tests; correctness always uses full canonical equality.
	static FPlan Build(const TArray<FMaterialInput>& Inputs, const FRegistry& Previous = FRegistry(),
		TFunction<uint32(const FString&)> BucketHash = {});
	static bool ReadRegistry(const FString& Json, FRegistry& OutRegistry, FString& OutError);
	static FString WriteRegistry(const FRegistry& Registry);
	static FString WritePlan(const FPlan& Plan);
};
}
