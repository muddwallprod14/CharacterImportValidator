#include "CharacterValidator.h"
#include "Engine/SkeletalMesh.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "Materials/MaterialInterface.h"
#include "Engine/Texture2D.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonWriter.h"
#include "Serialization/JsonSerializer.h"

// ============================================================
// Validation Rule Implementations
// ============================================================

class FSkeletonHierarchyRule : public IValidationRule
{
public:
	FSkeletonHierarchyRule(const FSkeletonTemplate& InTemplate) : Template(InTemplate) {}

	virtual FString GetRuleName() const override { return TEXT("Skeleton Hierarchy"); }
	virtual FString GetDescription() const override { return TEXT("Checks bone hierarchy against studio template"); }

	virtual TArray<FValidationResult> Validate(USkeletalMesh* Mesh) const override
	{
		TArray<FValidationResult> Results;
		if (!Mesh || Template.BoneToParent.Num() == 0)
		{
			Results.Add(FValidationResult(GetRuleName(), EValidationSeverity::Pass, TEXT("No template to check against")));
			return Results;
		}

		const FReferenceSkeleton& RefSkel = Mesh->GetRefSkeleton();
		bool bAllMatch = true;

		for (const auto& Pair : Template.BoneToParent)
		{
			int32 BoneIdx = RefSkel.FindBoneIndex(FName(*Pair.Key));
			if (BoneIdx == INDEX_NONE)
			{
				Results.Add(FValidationResult(GetRuleName(), EValidationSeverity::Error,
					FString::Printf(TEXT("Missing required bone: %s"), *Pair.Key),
					TEXT("Add bone to skeleton or update template")));
				bAllMatch = false;
				continue;
			}

			if (!Pair.Value.IsEmpty())
			{
				int32 ParentIdx = RefSkel.GetParentIndex(BoneIdx);
				FString ActualParent = ParentIdx != INDEX_NONE ? RefSkel.GetBoneName(ParentIdx).ToString() : TEXT("");
				if (!ActualParent.Equals(Pair.Value, ESearchCase::IgnoreCase))
				{
					Results.Add(FValidationResult(GetRuleName(), EValidationSeverity::Error,
						FString::Printf(TEXT("Bone '%s' parent mismatch: expected '%s', got '%s'"),
							*Pair.Key, *Pair.Value, *ActualParent),
						TEXT("Fix bone hierarchy in DCC")));
					bAllMatch = false;
				}
			}
		}

		if (bAllMatch)
		{
			Results.Add(FValidationResult(GetRuleName(), EValidationSeverity::Pass,
				FString::Printf(TEXT("All %d template bones present with correct hierarchy"), Template.BoneToParent.Num())));
		}
		return Results;
	}

private:
	FSkeletonTemplate Template;
};

class FBoneScaleRule : public IValidationRule
{
public:
	virtual FString GetRuleName() const override { return TEXT("Bone Scale"); }
	virtual FString GetDescription() const override { return TEXT("Checks for non-uniform bone scale"); }

	virtual TArray<FValidationResult> Validate(USkeletalMesh* Mesh) const override
	{
		TArray<FValidationResult> Results;
		if (!Mesh) return Results;

		const FReferenceSkeleton& RefSkel = Mesh->GetRefSkeleton();
		const TArray<FTransform>& RefPose = RefSkel.GetRefBonePose();
		int32 BadCount = 0;

		for (int32 i = 0; i < RefPose.Num(); ++i)
		{
			FVector Scale = RefPose[i].GetScale3D();
			if (!Scale.Equals(FVector::OneVector, 0.001f))
			{
				if (!FMath::IsNearlyEqual(Scale.X, Scale.Y, 0.001f) ||
					!FMath::IsNearlyEqual(Scale.Y, Scale.Z, 0.001f))
				{
					Results.Add(FValidationResult(GetRuleName(), EValidationSeverity::Error,
						FString::Printf(TEXT("Non-uniform scale on bone '%s': (%.3f, %.3f, %.3f)"),
							*RefSkel.GetBoneName(i).ToString(), Scale.X, Scale.Y, Scale.Z),
						TEXT("Apply scale in DCC before export")));
					BadCount++;
				}
				else if (!Scale.Equals(FVector::OneVector, 0.001f))
				{
					Results.Add(FValidationResult(GetRuleName(), EValidationSeverity::Warning,
						FString::Printf(TEXT("Uniform but non-identity scale on bone '%s': %.3f"),
							*RefSkel.GetBoneName(i).ToString(), Scale.X),
						TEXT("Consider applying scale")));
				}
			}
		}

		if (BadCount == 0)
		{
			Results.Add(FValidationResult(GetRuleName(), EValidationSeverity::Pass,
				TEXT("No non-uniform bone scales detected")));
		}
		return Results;
	}
};

class FLODCountRule : public IValidationRule
{
public:
	FLODCountRule(int32 InMinCount, const TArray<int32>& InMaxVerts)
		: MinCount(InMinCount), MaxVertsPerLOD(InMaxVerts) {}

	virtual FString GetRuleName() const override { return TEXT("LOD Setup"); }
	virtual FString GetDescription() const override { return TEXT("Checks LOD count and vertex budgets"); }

	virtual TArray<FValidationResult> Validate(USkeletalMesh* Mesh) const override
	{
		TArray<FValidationResult> Results;
		if (!Mesh) return Results;

		FSkeletalMeshRenderData* RenderData = Mesh->GetResourceForRendering();
		if (!RenderData)
		{
			Results.Add(FValidationResult(GetRuleName(), EValidationSeverity::Warning,
				TEXT("No render data available")));
			return Results;
		}

		int32 LODCount = RenderData->LODRenderData.Num();

		if (LODCount < MinCount)
		{
			Results.Add(FValidationResult(GetRuleName(), EValidationSeverity::Error,
				FString::Printf(TEXT("LOD count %d below minimum %d"), LODCount, MinCount),
				FString::Printf(TEXT("Add %d more LODs"), MinCount - LODCount)));
		}
		else
		{
			Results.Add(FValidationResult(GetRuleName(), EValidationSeverity::Pass,
				FString::Printf(TEXT("LOD count: %d (min: %d)"), LODCount, MinCount)));
		}

		for (int32 i = 0; i < LODCount && i < MaxVertsPerLOD.Num(); ++i)
		{
			int32 VertCount = RenderData->LODRenderData[i].GetNumVertices();
			if (VertCount > MaxVertsPerLOD[i])
			{
				Results.Add(FValidationResult(GetRuleName(), EValidationSeverity::Warning,
					FString::Printf(TEXT("LOD%d has %d verts (budget: %d)"), i, VertCount, MaxVertsPerLOD[i]),
					TEXT("Reduce vertex count or increase budget")));
			}
		}

		return Results;
	}

private:
	int32 MinCount;
	TArray<int32> MaxVertsPerLOD;
};

class FMaterialSlotRule : public IValidationRule
{
public:
	FMaterialSlotRule(int32 InMaxSlots, const TArray<FString>& InRequired)
		: MaxSlots(InMaxSlots), RequiredNames(InRequired) {}

	virtual FString GetRuleName() const override { return TEXT("Material Slots"); }
	virtual FString GetDescription() const override { return TEXT("Checks material slot count and naming"); }

	virtual TArray<FValidationResult> Validate(USkeletalMesh* Mesh) const override
	{
		TArray<FValidationResult> Results;
		if (!Mesh) return Results;

		const TArray<FSkeletalMaterial>& Materials = Mesh->GetMaterials();
		int32 SlotCount = Materials.Num();

		if (SlotCount > MaxSlots)
		{
			Results.Add(FValidationResult(GetRuleName(), EValidationSeverity::Warning,
				FString::Printf(TEXT("%d material slots (max: %d)"), SlotCount, MaxSlots),
				TEXT("Consider merging materials")));
		}
		else
		{
			Results.Add(FValidationResult(GetRuleName(), EValidationSeverity::Pass,
				FString::Printf(TEXT("%d material slots (max: %d)"), SlotCount, MaxSlots)));
		}

		for (const FString& Required : RequiredNames)
		{
			bool bFound = false;
			for (const FSkeletalMaterial& Mat : Materials)
			{
				if (Mat.MaterialSlotName.ToString().Contains(Required))
				{
					bFound = true;
					break;
				}
			}
			if (!bFound)
			{
				Results.Add(FValidationResult(GetRuleName(), EValidationSeverity::Warning,
					FString::Printf(TEXT("Missing expected slot containing '%s'"), *Required),
					TEXT("Rename material slots in DCC")));
			}
		}

		for (const FSkeletalMaterial& Mat : Materials)
		{
			if (!Mat.MaterialInterface)
			{
				Results.Add(FValidationResult(GetRuleName(), EValidationSeverity::Error,
					FString::Printf(TEXT("Null material in slot '%s'"), *Mat.MaterialSlotName.ToString()),
					TEXT("Assign a valid material")));
			}
		}

		return Results;
	}

private:
	int32 MaxSlots;
	TArray<FString> RequiredNames;
};

class FPhysicsAssetRule : public IValidationRule
{
public:
	FPhysicsAssetRule(bool bRequired, const TArray<FString>& InBones)
		: bRequire(bRequired), RequiredBones(InBones) {}

	virtual FString GetRuleName() const override { return TEXT("Physics Asset"); }
	virtual FString GetDescription() const override { return TEXT("Checks PhysicsAsset presence and body coverage"); }

	virtual TArray<FValidationResult> Validate(USkeletalMesh* Mesh) const override
	{
		TArray<FValidationResult> Results;
		if (!Mesh) return Results;

		UPhysicsAsset* PhysAsset = Mesh->GetPhysicsAsset();
		if (!PhysAsset)
		{
			if (bRequire)
			{
				Results.Add(FValidationResult(GetRuleName(), EValidationSeverity::Error,
					TEXT("No PhysicsAsset assigned"),
					TEXT("Create and assign a PhysicsAsset")));
			}
			return Results;
		}

		Results.Add(FValidationResult(GetRuleName(), EValidationSeverity::Pass,
			FString::Printf(TEXT("PhysicsAsset assigned: %s"), *PhysAsset->GetName())));

		for (const FString& BoneName : RequiredBones)
		{
			bool bFound = false;
			for (int32 i = 0; i < PhysAsset->SkeletalBodySetups.Num(); ++i)
			{
				if (PhysAsset->SkeletalBodySetups[i] &&
					PhysAsset->SkeletalBodySetups[i]->BoneName.ToString().Equals(BoneName, ESearchCase::IgnoreCase))
				{
					bFound = true;
					break;
				}
			}
			if (!bFound)
			{
				Results.Add(FValidationResult(GetRuleName(), EValidationSeverity::Warning,
					FString::Printf(TEXT("No physics body for bone '%s'"), *BoneName),
					TEXT("Add body in PhysicsAsset editor")));
			}
		}

		return Results;
	}

private:
	bool bRequire;
	TArray<FString> RequiredBones;
};

class FNamingConventionRule : public IValidationRule
{
public:
	FNamingConventionRule(const FString& InPrefix) : Prefix(InPrefix) {}

	virtual FString GetRuleName() const override { return TEXT("Naming Convention"); }
	virtual FString GetDescription() const override { return TEXT("Checks asset naming prefix"); }

	virtual TArray<FValidationResult> Validate(USkeletalMesh* Mesh) const override
	{
		TArray<FValidationResult> Results;
		if (!Mesh || Prefix.IsEmpty()) return Results;

		FString AssetName = Mesh->GetName();
		if (!AssetName.StartsWith(Prefix))
		{
			Results.Add(FValidationResult(GetRuleName(), EValidationSeverity::Warning,
				FString::Printf(TEXT("Asset '%s' doesn't start with '%s'"), *AssetName, *Prefix),
				FString::Printf(TEXT("Rename to '%s%s'"), *Prefix, *AssetName)));
		}
		else
		{
			Results.Add(FValidationResult(GetRuleName(), EValidationSeverity::Pass,
				FString::Printf(TEXT("Naming convention OK: '%s'"), *AssetName)));
		}
		return Results;
	}

private:
	FString Prefix;
};

// ============================================================
// FCharacterValidator
// ============================================================

FCharacterValidator::FCharacterValidator()
{
	Config = FValidationConfig::GetDefault();
	BuildRules();
}

void FCharacterValidator::SetConfig(const FValidationConfig& InConfig)
{
	Config = InConfig;
	BuildRules();
}

void FCharacterValidator::BuildRules()
{
	Rules.Empty();
	Rules.Add(MakeShared<FSkeletonHierarchyRule>(Config.SkeletonTemplate));
	Rules.Add(MakeShared<FBoneScaleRule>());
	Rules.Add(MakeShared<FLODCountRule>(Config.MinLODCount, Config.MaxVerticesPerLOD));
	Rules.Add(MakeShared<FMaterialSlotRule>(Config.MaxMaterialSlots, Config.RequiredSlotNames));
	Rules.Add(MakeShared<FPhysicsAssetRule>(Config.bRequirePhysicsAsset, Config.RequiredPhysicsBones));

	if (Config.bEnforceNaming)
	{
		Rules.Add(MakeShared<FNamingConventionRule>(Config.NamingPrefix));
	}
}

TArray<FValidationResult> FCharacterValidator::ValidateAsset(USkeletalMesh* Mesh) const
{
	TArray<FValidationResult> AllResults;
	for (const auto& Rule : Rules)
	{
		AllResults.Append(Rule->Validate(Mesh));
	}
	return AllResults;
}

int32 FCharacterValidator::CountErrors(const TArray<FValidationResult>& Results) const
{
	int32 Count = 0;
	for (const auto& R : Results) { if (R.IsError()) Count++; }
	return Count;
}

int32 FCharacterValidator::CountWarnings(const TArray<FValidationResult>& Results) const
{
	int32 Count = 0;
	for (const auto& R : Results) { if (R.IsWarning()) Count++; }
	return Count;
}

void FCharacterValidator::ExportReport(const TArray<FValidationResult>& Results, const FString& OutputPath) const
{
	TSharedRef<FJsonObject> RootObj = MakeShared<FJsonObject>();
	TArray<TSharedPtr<FJsonValue>> ResultArray;

	for (const auto& R : Results)
	{
		TSharedRef<FJsonObject> Item = MakeShared<FJsonObject>();
		Item->SetStringField(TEXT("rule"), R.RuleName);
		Item->SetStringField(TEXT("severity"),
			R.IsError() ? TEXT("error") : R.IsWarning() ? TEXT("warning") : TEXT("pass"));
		Item->SetStringField(TEXT("message"), R.Message);
		if (!R.FixSuggestion.IsEmpty())
		{
			Item->SetStringField(TEXT("fix"), R.FixSuggestion);
		}
		ResultArray.Add(MakeShared<FJsonValueObject>(Item));
	}

	RootObj->SetNumberField(TEXT("errors"), CountErrors(Results));
	RootObj->SetNumberField(TEXT("warnings"), CountWarnings(Results));
	RootObj->SetNumberField(TEXT("total_checks"), Results.Num());
	RootObj->SetArrayField(TEXT("results"), ResultArray);

	FString OutputStr;
	TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&OutputStr);
	FJsonSerializer::Serialize(RootObj, Writer);

	FFileHelper::SaveStringToFile(OutputStr, *OutputPath);
	UE_LOG(LogTemp, Log, TEXT("CharacterValidator: Report exported to %s"), *OutputPath);
}
