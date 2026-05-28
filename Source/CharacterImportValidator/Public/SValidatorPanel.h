#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "ValidationRule.h"
#include "CharacterValidator.h"

class SValidatorPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SValidatorPanel) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	TSharedPtr<class SListView<TSharedPtr<FValidationResult>>> ResultsListView;
	TArray<TSharedPtr<FValidationResult>> ResultItems;

	FCharacterValidator Validator;
	TWeakObjectPtr<USkeletalMesh> SelectedMesh;

	FReply OnValidateClicked();
	FReply OnExportReportClicked();
	FReply OnBrowseAssetClicked();

	TSharedRef<ITableRow> GenerateResultRow(
		TSharedPtr<FValidationResult> Item,
		const TSharedRef<STableViewBase>& OwnerTable);

	FSlateColor GetSeverityColor(EValidationSeverity Severity) const;
	FText GetSummaryText() const;

	int32 ErrorCount = 0;
	int32 WarningCount = 0;
	int32 PassCount = 0;
};
