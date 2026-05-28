#include "ValidationConfig.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

FValidationConfig FValidationConfig::LoadFromFile(const FString& FilePath)
{
	FValidationConfig Config = GetDefault();

	FString JsonString;
	if (!FFileHelper::LoadFileToString(JsonString, *FilePath))
	{
		UE_LOG(LogTemp, Warning, TEXT("CharacterValidator: Could not load config from %s, using defaults"), *FilePath);
		return Config;
	}

	TSharedPtr<FJsonObject> JsonObj;
	TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonString);
	if (!FJsonSerializer::Deserialize(Reader, JsonObj) || !JsonObj.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("CharacterValidator: Failed to parse config JSON, using defaults"));
		return Config;
	}

	// Skeleton template
	const TSharedPtr<FJsonObject>* SkeletonObj;
	if (JsonObj->TryGetObjectField(TEXT("skeleton_template"), SkeletonObj))
	{
		for (const auto& Pair : (*SkeletonObj)->Values)
		{
			FString Parent;
			if (Pair.Value->TryGetString(Parent))
			{
				Config.SkeletonTemplate.BoneToParent.Add(Pair.Key, Parent);
			}
		}
	}

	// LOD rules
	JsonObj->TryGetNumberField(TEXT("min_lod_count"), Config.MinLODCount);

	const TArray<TSharedPtr<FJsonValue>>* MaxVertsArray;
	if (JsonObj->TryGetArrayField(TEXT("max_vertices_per_lod"), MaxVertsArray))
	{
		Config.MaxVerticesPerLOD.Empty();
		for (const auto& Val : *MaxVertsArray)
		{
			Config.MaxVerticesPerLOD.Add((int32)Val->AsNumber());
		}
	}

	// Material rules
	JsonObj->TryGetNumberField(TEXT("max_material_slots"), Config.MaxMaterialSlots);

	const TArray<TSharedPtr<FJsonValue>>* SlotNamesArray;
	if (JsonObj->TryGetArrayField(TEXT("required_slot_names"), SlotNamesArray))
	{
		Config.RequiredSlotNames.Empty();
		for (const auto& Val : *SlotNamesArray)
		{
			Config.RequiredSlotNames.Add(Val->AsString());
		}
	}

	// Texture rules
	JsonObj->TryGetNumberField(TEXT("max_texture_size"), Config.MaxTextureSize);
	JsonObj->TryGetBoolField(TEXT("enforce_normalmap_bc5"), Config.bEnforceNormalMapBC5);
	JsonObj->TryGetBoolField(TEXT("enforce_diffuse_bc7"), Config.bEnforceDiffuseBC7);

	// Physics rules
	JsonObj->TryGetBoolField(TEXT("require_physics_asset"), Config.bRequirePhysicsAsset);

	const TArray<TSharedPtr<FJsonValue>>* PhysBoneArray;
	if (JsonObj->TryGetArrayField(TEXT("required_physics_bones"), PhysBoneArray))
	{
		Config.RequiredPhysicsBones.Empty();
		for (const auto& Val : *PhysBoneArray)
		{
			Config.RequiredPhysicsBones.Add(Val->AsString());
		}
	}

	// Naming
	JsonObj->TryGetBoolField(TEXT("enforce_naming"), Config.bEnforceNaming);
	JsonObj->TryGetStringField(TEXT("naming_prefix"), Config.NamingPrefix);

	return Config;
}

FValidationConfig FValidationConfig::GetDefault()
{
	FValidationConfig Config;
	Config.MinLODCount = 3;
	Config.MaxVerticesPerLOD = { 65000, 32000, 16000 };
	Config.MaxMaterialSlots = 4;
	Config.RequiredSlotNames = { TEXT("Body"), TEXT("Head") };
	Config.MaxTextureSize = 2048;
	Config.bEnforceNormalMapBC5 = true;
	Config.bEnforceDiffuseBC7 = true;
	Config.bRequirePhysicsAsset = true;
	Config.RequiredPhysicsBones = { TEXT("pelvis"), TEXT("spine_03"), TEXT("head") };
	Config.bEnforceNaming = true;
	Config.NamingPrefix = TEXT("SK_");

	// Default biped template
	Config.SkeletonTemplate.BoneToParent.Add(TEXT("root"), TEXT(""));
	Config.SkeletonTemplate.BoneToParent.Add(TEXT("pelvis"), TEXT("root"));
	Config.SkeletonTemplate.BoneToParent.Add(TEXT("spine_01"), TEXT("pelvis"));
	Config.SkeletonTemplate.BoneToParent.Add(TEXT("spine_02"), TEXT("spine_01"));
	Config.SkeletonTemplate.BoneToParent.Add(TEXT("spine_03"), TEXT("spine_02"));
	Config.SkeletonTemplate.BoneToParent.Add(TEXT("neck_01"), TEXT("spine_03"));
	Config.SkeletonTemplate.BoneToParent.Add(TEXT("head"), TEXT("neck_01"));
	Config.SkeletonTemplate.BoneToParent.Add(TEXT("clavicle_l"), TEXT("spine_03"));
	Config.SkeletonTemplate.BoneToParent.Add(TEXT("upperarm_l"), TEXT("clavicle_l"));
	Config.SkeletonTemplate.BoneToParent.Add(TEXT("lowerarm_l"), TEXT("upperarm_l"));
	Config.SkeletonTemplate.BoneToParent.Add(TEXT("hand_l"), TEXT("lowerarm_l"));
	Config.SkeletonTemplate.BoneToParent.Add(TEXT("clavicle_r"), TEXT("spine_03"));
	Config.SkeletonTemplate.BoneToParent.Add(TEXT("upperarm_r"), TEXT("clavicle_r"));
	Config.SkeletonTemplate.BoneToParent.Add(TEXT("lowerarm_r"), TEXT("upperarm_r"));
	Config.SkeletonTemplate.BoneToParent.Add(TEXT("hand_r"), TEXT("lowerarm_r"));
	Config.SkeletonTemplate.BoneToParent.Add(TEXT("thigh_l"), TEXT("pelvis"));
	Config.SkeletonTemplate.BoneToParent.Add(TEXT("calf_l"), TEXT("thigh_l"));
	Config.SkeletonTemplate.BoneToParent.Add(TEXT("foot_l"), TEXT("calf_l"));
	Config.SkeletonTemplate.BoneToParent.Add(TEXT("thigh_r"), TEXT("pelvis"));
	Config.SkeletonTemplate.BoneToParent.Add(TEXT("calf_r"), TEXT("thigh_r"));
	Config.SkeletonTemplate.BoneToParent.Add(TEXT("foot_r"), TEXT("calf_r"));

	return Config;
}
