#pragma once

#include "CoreMinimal.h"
#include "Dom/JsonObject.h"

struct FSkeletonTemplate
{
	TMap<FString, FString> BoneToParent;
};

struct FValidationConfig
{
	// Skeleton rules
	FSkeletonTemplate SkeletonTemplate;
	bool bEnforceNaming = true;
	FString NamingPrefix;

	// LOD rules
	int32 MinLODCount = 3;
	TArray<int32> MaxVerticesPerLOD;

	// Material rules
	int32 MaxMaterialSlots = 4;
	TArray<FString> RequiredSlotNames;

	// Texture rules
	int32 MaxTextureSize = 2048;
	bool bEnforceNormalMapBC5 = true;
	bool bEnforceDiffuseBC7 = true;

	// Physics rules
	bool bRequirePhysicsAsset = true;
	TArray<FString> RequiredPhysicsBones;

	static FValidationConfig LoadFromFile(const FString& FilePath);
	static FValidationConfig GetDefault();
};
