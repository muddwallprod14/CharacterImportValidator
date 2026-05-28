#pragma once

#include "CoreMinimal.h"
#include "ValidationRule.h"
#include "ValidationConfig.h"

class FCharacterValidator
{
public:
	FCharacterValidator();

	void SetConfig(const FValidationConfig& InConfig);
	TArray<FValidationResult> ValidateAsset(class USkeletalMesh* Mesh) const;
	void ExportReport(const TArray<FValidationResult>& Results, const FString& OutputPath) const;

	int32 CountErrors(const TArray<FValidationResult>& Results) const;
	int32 CountWarnings(const TArray<FValidationResult>& Results) const;

private:
	FValidationConfig Config;
	TArray<TSharedPtr<IValidationRule>> Rules;

	void BuildRules();
};
