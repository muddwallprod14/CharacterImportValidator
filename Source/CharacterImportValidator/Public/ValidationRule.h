#pragma once

#include "CoreMinimal.h"

UENUM()
enum class EValidationSeverity : uint8
{
	Pass,
	Warning,
	Error
};

struct FValidationResult
{
	FString RuleName;
	EValidationSeverity Severity;
	FString Message;
	FString FixSuggestion;

	FValidationResult() : Severity(EValidationSeverity::Pass) {}

	FValidationResult(const FString& InRuleName, EValidationSeverity InSeverity,
		const FString& InMessage, const FString& InFix = TEXT(""))
		: RuleName(InRuleName), Severity(InSeverity), Message(InMessage), FixSuggestion(InFix)
	{}

	bool IsPass() const { return Severity == EValidationSeverity::Pass; }
	bool IsWarning() const { return Severity == EValidationSeverity::Warning; }
	bool IsError() const { return Severity == EValidationSeverity::Error; }
};

class IValidationRule
{
public:
	virtual ~IValidationRule() = default;
	virtual FString GetRuleName() const = 0;
	virtual FString GetDescription() const = 0;
	virtual TArray<FValidationResult> Validate(class USkeletalMesh* Mesh) const = 0;
};
