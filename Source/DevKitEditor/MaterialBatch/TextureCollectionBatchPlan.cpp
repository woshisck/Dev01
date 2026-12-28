#include "MaterialBatch/TextureCollectionBatchPlan.h"

#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

namespace DevKitTextureCollectionBatch
{
namespace
{
const TCHAR* RegistrySchema = TEXT("DevKit.TextureCollectionRegistry.v1");

void Append(FString& Key, const FString& Value)
{
	Key += FString::Printf(TEXT("%d:"), Value.Len()) + Value;
}

bool Normalize(float& Value, FString& Bits)
{
	if (!FMath::IsFinite(Value)) { return false; }
	if (Value == 0.0f) { Value = 0.0f; }
	uint32 Representation = 0;
	FMemory::Memcpy(&Representation, &Value, sizeof(Value));
	Bits = FString::Printf(TEXT("%08x"), Representation);
	return true;
}

bool ValidateRegistry(const FRegistry& Registry, FString& Error)
{
	TSet<FString> MaterialPaths, TextureKeys;
	TSet<int32> MaterialIds, TextureIds;
	TMap<FString, TSet<int32>> Slots;
	int32 MaxMaterial = 0, MaxTexture = 0;
	for (const FMaterialIdentity& Entry : Registry.Materials)
	{
		if (Entry.Path.IsEmpty() || Entry.MaterialId <= 0 || MaterialPaths.Contains(Entry.Path) || MaterialIds.Contains(Entry.MaterialId))
		{ Error = TEXT("Invalid or duplicate material identity in registry."); return false; }
		MaterialPaths.Add(Entry.Path); MaterialIds.Add(Entry.MaterialId);
		MaxMaterial = FMath::Max(MaxMaterial, Entry.MaterialId);
	}
	for (const FTextureIdentity& Entry : Registry.Textures)
	{
		const FString Key = Entry.Channel + TEXT("|") + Entry.Path;
		const bool bFallback = Entry.Slot == 0 && Entry.TextureId == 0 && Entry.Path.IsEmpty();
		if (!FPlanner::Channels().Contains(Entry.Channel) || Entry.Slot < 0 || TextureKeys.Contains(Key)
			|| Slots.FindOrAdd(Entry.Channel).Contains(Entry.Slot)
			|| (!bFallback && (Entry.Slot == 0 || Entry.Path.IsEmpty() || Entry.TextureId <= 0 || Entry.Width <= 0 || Entry.Height <= 0 || TextureIds.Contains(Entry.TextureId))))
		{ Error = TEXT("Invalid or duplicate texture identity/slot in registry."); return false; }
		TextureKeys.Add(Key); Slots.FindOrAdd(Entry.Channel).Add(Entry.Slot);
		if (!bFallback) { TextureIds.Add(Entry.TextureId); }
		MaxTexture = FMath::Max(MaxTexture, Entry.TextureId);
	}
	if (Registry.NextMaterialId <= MaxMaterial || Registry.NextTextureId <= MaxTexture
		|| Registry.NextMaterialId <= 0 || Registry.NextTextureId <= 0)
	{ Error = TEXT("Registry ID counters must exceed all allocated IDs."); return false; }
	return true;
}

TSharedRef<FJsonObject> RegistryObject(const FRegistry& Registry)
{
	TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
	Root->SetStringField(TEXT("schema"), RegistrySchema);
	Root->SetNumberField(TEXT("nextMaterialId"), Registry.NextMaterialId);
	Root->SetNumberField(TEXT("nextTextureId"), Registry.NextTextureId);
	TArray<TSharedPtr<FJsonValue>> Materials, Textures;
	for (const FMaterialIdentity& Entry : Registry.Materials)
	{
		TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
		Object->SetStringField(TEXT("path"), Entry.Path);
		Object->SetNumberField(TEXT("materialId"), Entry.MaterialId);
		Object->SetBoolField(TEXT("tombstone"), Entry.bTombstone);
		Materials.Add(MakeShared<FJsonValueObject>(Object));
	}
	for (const FTextureIdentity& Entry : Registry.Textures)
	{
		TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
		Object->SetStringField(TEXT("channel"), Entry.Channel);
		Object->SetStringField(TEXT("path"), Entry.Path);
		Object->SetNumberField(TEXT("textureId"), Entry.TextureId);
		Object->SetNumberField(TEXT("slot"), Entry.Slot);
		Object->SetNumberField(TEXT("width"), Entry.Width);
		Object->SetNumberField(TEXT("height"), Entry.Height);
		Object->SetBoolField(TEXT("tombstone"), Entry.bTombstone);
		Textures.Add(MakeShared<FJsonValueObject>(Object));
	}
	Root->SetArrayField(TEXT("materials"), Materials);
	Root->SetArrayField(TEXT("textures"), Textures);
	return Root;
}

FString Serialize(const TSharedRef<FJsonObject>& Object)
{
	FString Json;
	FJsonSerializer::Serialize(Object, TJsonWriterFactory<>::Create(&Json));
	return Json;
}

bool ReadInt(const TSharedPtr<FJsonObject>& Object, const TCHAR* Key, int32& Value)
{
	double Number = 0;
	if (!Object.IsValid() || !Object->TryGetNumberField(Key, Number) || !FMath::IsFinite(Number)
		|| Number < 0 || Number > MAX_int32 || Number != FMath::FloorToDouble(Number)) { return false; }
	Value = static_cast<int32>(Number);
	return true;
}
}

const TArray<FString>& FPlanner::Channels()
{
	static const TArray<FString> Names = { TEXT("BaseColor"), TEXT("Normal"), TEXT("ORM"), TEXT("Emissive"), TEXT("Mask") };
	return Names;
}

FPlan FPlanner::Build(const TArray<FMaterialInput>& Inputs, const FRegistry& Previous, TFunction<uint32(const FString&)> BucketHash)
{
	FPlan Plan;
	Plan.Registry = Previous;
	if (!ValidateRegistry(Previous, Plan.Error)) { return Plan; }
	if (!BucketHash) { BucketHash = [](const FString& Key) { return GetTypeHash(Key); }; }
	for (FMaterialIdentity& Entry : Plan.Registry.Materials) { Entry.bTombstone = true; }
	for (FTextureIdentity& Entry : Plan.Registry.Textures) { Entry.bTombstone = Entry.Slot != 0; }
	for (const FString& Channel : Channels())
	{
		if (!Plan.Registry.Textures.ContainsByPredicate([&](const FTextureIdentity& Entry) { return Entry.Channel == Channel && Entry.Slot == 0; }))
		{ FTextureIdentity Entry; Entry.Channel = Channel; Plan.Registry.Textures.Add(Entry); }
	}
	TArray<FMaterialInput> Sorted = Inputs;
	Sorted.Sort([](const FMaterialInput& A, const FMaterialInput& B) { return A.Path < B.Path; });
	TMap<uint32, TArray<int32>> Buckets;
	FString LastPath;
	for (FMaterialInput Input : Sorted)
	{
		if (Input.Path.IsEmpty() || Input.Path == LastPath)
		{ Plan.Error = TEXT("Material inputs must have unique nonempty asset paths."); return Plan; }
		LastPath = Input.Path;
		FMaterialIdentity* Identity = Plan.Registry.Materials.FindByPredicate([&](const FMaterialIdentity& Entry) { return Entry.Path == Input.Path; });
		if (!Identity)
		{
			if (Plan.Registry.NextMaterialId == MAX_int32) { Plan.Error = TEXT("Material ID space exhausted."); return Plan; }
			FMaterialIdentity Entry; Entry.Path = Input.Path; Entry.MaterialId = Plan.Registry.NextMaterialId++;
			Identity = &Plan.Registry.Materials.Add_GetRef(Entry);
		}
		Identity->bTombstone = false;
		FMaterialResult Result; Result.Path = Input.Path; Result.MaterialId = Identity->MaterialId;
		Result.Rejection = Input.Rejection;
		if (Result.Rejection.IsEmpty() && (!Input.bKnownState || Input.MasterPath.IsEmpty() || Input.StateKey.IsEmpty())) { Result.Rejection = TEXT("Unknown render/permutation state"); }
		if (Result.Rejection.IsEmpty() && !Input.bOpaqueSurface) { Result.Rejection = TEXT("Only opaque surface materials are first-stage candidates"); }
		if (Result.Rejection.IsEmpty() && Input.bUsesWorldPositionOffset) { Result.Rejection = TEXT("WorldPositionOffset is outside first-stage scope"); }
		if (Result.Rejection.IsEmpty() && Input.bUsesPixelDepthOffset) { Result.Rejection = TEXT("PixelDepthOffset is outside first-stage scope"); }
		FString Variant; Append(Variant, TEXT("CandidateVariant.v1")); Append(Variant, Input.MasterPath); Append(Variant, Input.StateKey);
		Input.StaticParameters.Sort();
		Append(Variant, FString::FromInt(Input.StaticParameters.Num()));
		for (const FString& Static : Input.StaticParameters) { Append(Variant, Static); }
		Input.Parameters.Sort([](const FParameter& A, const FParameter& B) { return A.Name < B.Name; });
		Input.Textures.Sort([](const FTexture& A, const FTexture& B) { return A.ParameterName < B.ParameterName; });
		FString Canonical = Variant;
		Append(Canonical, TEXT("Parameters")); Append(Canonical, FString::FromInt(Input.Parameters.Num()));
		TSet<FName> Names;
		TSet<FString> TextureChannels;
		for (FParameter& Parameter : Input.Parameters)
		{
			if (Parameter.Name.IsEmpty() || Names.Contains(FName(*Parameter.Name)) || (Parameter.Values.Num() != 1 && Parameter.Values.Num() != 4))
			{ Result.Rejection = TEXT("Duplicate/unknown scalar or vector parameter layout"); break; }
			Names.Add(FName(*Parameter.Name)); Append(Canonical, Parameter.Name); Append(Canonical, FString::FromInt(Parameter.Values.Num()));
			for (float& Value : Parameter.Values)
			{
				FString Bits;
				if (!Normalize(Value, Bits)) { Result.Rejection = TEXT("Non-finite material parameter"); break; }
				Append(Canonical, Bits);
			}
		}
		Append(Canonical, TEXT("Textures")); Append(Canonical, FString::FromInt(Input.Textures.Num()));
		for (const FTexture& Texture : Input.Textures)
		{
			if (Texture.ParameterName.IsEmpty() || Names.Contains(FName(*Texture.ParameterName)) || TextureChannels.Contains(Texture.Channel)
				|| !Channels().Contains(Texture.Channel) || Texture.Path.IsEmpty() || Texture.Width <= 0 || Texture.Height <= 0)
			{ Result.Rejection = TEXT("Ambiguous/unknown texture channel or texture metadata"); break; }
			Names.Add(FName(*Texture.ParameterName)); TextureChannels.Add(Texture.Channel);
			Append(Canonical, Texture.ParameterName); Append(Canonical, Texture.Channel); Append(Canonical, Texture.Path);
		}
		if (Result.Rejection.IsEmpty())
		{
			for (const FTexture& Texture : Input.Textures)
			{
				FTextureIdentity* Entry = Plan.Registry.Textures.FindByPredicate([&](const FTextureIdentity& Item) { return Item.Channel == Texture.Channel && Item.Path == Texture.Path; });
				if (!Entry)
				{
					if (Plan.Registry.NextTextureId == MAX_int32) { Plan.Error = TEXT("Texture ID space exhausted."); return Plan; }
					FTextureIdentity NewEntry; NewEntry.Channel = Texture.Channel; NewEntry.Path = Texture.Path;
					NewEntry.TextureId = Plan.Registry.NextTextureId++;
					for (const FTextureIdentity& Existing : Plan.Registry.Textures)
					{ if (Existing.Channel == Texture.Channel) { NewEntry.Slot = FMath::Max(NewEntry.Slot, Existing.Slot); } }
					if (NewEntry.Slot == MAX_int32) { Plan.Error = TEXT("Texture slot space exhausted."); return Plan; }
					++NewEntry.Slot; Entry = &Plan.Registry.Textures.Add_GetRef(NewEntry);
				}
				Entry->Width = Texture.Width; Entry->Height = Texture.Height; Entry->bTombstone = false;
			}
			Result.CandidateKey = Variant;
			TArray<int32>& Candidates = Buckets.FindOrAdd(BucketHash(Canonical));
			for (int32 Index : Candidates)
			{ if (Plan.Rows[Index].Canonical == Canonical) { Result.ParameterRow = Index; break; } }
			if (Result.ParameterRow == INDEX_NONE)
			{
				FParameterRow Row; Row.Canonical = Canonical; Row.CandidateKey = Variant;
				Row.Parameters = MoveTemp(Input.Parameters); Row.Textures = MoveTemp(Input.Textures);
				Result.ParameterRow = Plan.Rows.Add(MoveTemp(Row)); Candidates.Add(Result.ParameterRow);
			}
		}
		Plan.Materials.Add(MoveTemp(Result));
	}
	return Plan;
}

bool FPlanner::ReadRegistry(const FString& Json, FRegistry& OutRegistry, FString& OutError)
{
	TSharedPtr<FJsonObject> Root;
	FRegistry Parsed;
	FString Schema;
	const TArray<TSharedPtr<FJsonValue>>* Materials = nullptr;
	const TArray<TSharedPtr<FJsonValue>>* Textures = nullptr;
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Root) || !Root.IsValid()
		|| !Root->TryGetStringField(TEXT("schema"), Schema) || Schema != RegistrySchema
		|| !ReadInt(Root, TEXT("nextMaterialId"), Parsed.NextMaterialId) || !ReadInt(Root, TEXT("nextTextureId"), Parsed.NextTextureId)
		|| !Root->TryGetArrayField(TEXT("materials"), Materials) || !Root->TryGetArrayField(TEXT("textures"), Textures))
	{ OutError = TEXT("Invalid TextureCollection registry JSON/schema."); return false; }
	for (const TSharedPtr<FJsonValue>& Value : *Materials)
	{
		const TSharedPtr<FJsonObject>* Object = nullptr;
		FMaterialIdentity Entry;
		if (!Value.IsValid() || !Value->TryGetObject(Object) || !Object || !(*Object).IsValid()
			|| !(*Object)->TryGetStringField(TEXT("path"), Entry.Path) || !ReadInt(*Object, TEXT("materialId"), Entry.MaterialId)
			|| !(*Object)->TryGetBoolField(TEXT("tombstone"), Entry.bTombstone))
		{ OutError = TEXT("Invalid material registry entry."); return false; }
		Parsed.Materials.Add(Entry);
	}
	for (const TSharedPtr<FJsonValue>& Value : *Textures)
	{
		const TSharedPtr<FJsonObject>* Object = nullptr;
		FTextureIdentity Entry;
		if (!Value.IsValid() || !Value->TryGetObject(Object) || !Object || !(*Object).IsValid()
			|| !(*Object)->TryGetStringField(TEXT("channel"), Entry.Channel) || !(*Object)->TryGetStringField(TEXT("path"), Entry.Path)
			|| !ReadInt(*Object, TEXT("textureId"), Entry.TextureId) || !ReadInt(*Object, TEXT("slot"), Entry.Slot)
			|| !ReadInt(*Object, TEXT("width"), Entry.Width) || !ReadInt(*Object, TEXT("height"), Entry.Height)
			|| !(*Object)->TryGetBoolField(TEXT("tombstone"), Entry.bTombstone))
		{ OutError = TEXT("Invalid texture registry entry."); return false; }
		Parsed.Textures.Add(Entry);
	}
	if (!ValidateRegistry(Parsed, OutError)) { return false; }
	OutRegistry = MoveTemp(Parsed); OutError.Reset(); return true;
}

FString FPlanner::WriteRegistry(const FRegistry& Registry) { return Serialize(RegistryObject(Registry)); }

FString FPlanner::WritePlan(const FPlan& Plan)
{
	TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
	Root->SetStringField(TEXT("schema"), TEXT("DevKit.TextureCollectionBatchPlan.v1"));
	Root->SetStringField(TEXT("textureBackend"), TEXT("TextureCollection"));
	Root->SetBoolField(TEXT("dryRun"), true);
	Root->SetStringField(TEXT("inputSemantics"), TEXT("CompleteWorkingSetSnapshot"));
	Root->SetStringField(TEXT("error"), Plan.Error);
	Root->SetStringField(TEXT("scope"), TEXT("Explicit material snapshot; tombstones mean absent from this snapshot, not deleted assets. Paths are soft lookup keys; asset rename migration is not implemented."));
	Root->SetStringField(TEXT("renderContract"), TEXT("Candidate groups only: PSO, vertex factory, mesh/LOD/section, lightmap and pass bindings still require verification. No draw-call reduction is claimed. No assets or GPU resources are generated."));
	Root->SetStringField(TEXT("parameterEncoding"), TEXT("Float32 values plus exact normalized bit-pattern canonical keys. Row indices are snapshot-local; MaterialId/TextureId are persistent. Hashes only select candidate buckets."));
	Root->SetStringField(TEXT("fallbackContract"), TEXT("Each channel slot 0 is reserved. Runtime must supply semantic default textures; this planner does not create them. Missing channels use slot 0. Tombstones must bind the fallback texture."));
	Root->SetObjectField(TEXT("registry"), RegistryObject(Plan.Registry));
	TArray<TSharedPtr<FJsonValue>> Materials, Rows;
	for (const FMaterialResult& Entry : Plan.Materials)
	{
		TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
		Object->SetStringField(TEXT("path"), Entry.Path); Object->SetNumberField(TEXT("materialId"), Entry.MaterialId);
		Object->SetNumberField(TEXT("parameterRow"), Entry.ParameterRow); Object->SetStringField(TEXT("candidateKey"), Entry.CandidateKey);
		Object->SetStringField(TEXT("rejection"), Entry.Rejection); Materials.Add(MakeShared<FJsonValueObject>(Object));
	}
	for (int32 Index = 0; Index < Plan.Rows.Num(); ++Index)
	{
		const FParameterRow& Row = Plan.Rows[Index];
		TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
		Object->SetNumberField(TEXT("row"), Index); Object->SetStringField(TEXT("canonical"), Row.Canonical);
		Object->SetStringField(TEXT("candidateKey"), Row.CandidateKey);
		TArray<TSharedPtr<FJsonValue>> Parameters, Textures;
		for (const FParameter& Parameter : Row.Parameters)
		{
			TSharedRef<FJsonObject> ParameterObject = MakeShared<FJsonObject>(); ParameterObject->SetStringField(TEXT("name"), Parameter.Name);
			TArray<TSharedPtr<FJsonValue>> Values;
			for (float Value : Parameter.Values) { Values.Add(MakeShared<FJsonValueNumber>(static_cast<double>(Value))); }
			ParameterObject->SetArrayField(TEXT("float32"), Values); Parameters.Add(MakeShared<FJsonValueObject>(ParameterObject));
		}
		for (const FString& Channel : Channels())
		{
			const FTexture* Texture = Row.Textures.FindByPredicate([&](const FTexture& Entry) { return Entry.Channel == Channel; });
			const FTextureIdentity* Identity = Texture ? Plan.Registry.Textures.FindByPredicate([&](const FTextureIdentity& Entry) { return Entry.Channel == Channel && Entry.Path == Texture->Path; }) : nullptr;
			TSharedRef<FJsonObject> Binding = MakeShared<FJsonObject>(); Binding->SetStringField(TEXT("channel"), Channel);
			Binding->SetStringField(TEXT("parameter"), Texture ? Texture->ParameterName : FString());
			Binding->SetNumberField(TEXT("textureId"), Identity ? Identity->TextureId : 0); Binding->SetNumberField(TEXT("slot"), Identity ? Identity->Slot : 0);
			Textures.Add(MakeShared<FJsonValueObject>(Binding));
		}
		Object->SetArrayField(TEXT("parameters"), Parameters); Object->SetArrayField(TEXT("textures"), Textures);
		Rows.Add(MakeShared<FJsonValueObject>(Object));
	}
	Root->SetArrayField(TEXT("materials"), Materials); Root->SetArrayField(TEXT("parameterRows"), Rows);
	return Serialize(Root);
}
}
