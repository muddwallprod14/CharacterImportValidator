#include "SValidatorPanel.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Views/SListView.h"
#include "Widgets/Views/STableRow.h"
#include "Engine/SkeletalMesh.h"
#include "ContentBrowserModule.h"
#include "IContentBrowserSingleton.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Misc/Paths.h"

#define LOCTEXT_NAMESPACE "CharacterImportValidator"

void SValidatorPanel::Construct(const FArguments& InArgs)
{
	FString ConfigPath = FPaths::ProjectPluginsDir() / TEXT("CharacterImportValidator/Config/ValidationRules.json");
	if (FPaths::FileExists(ConfigPath))
	{
		FValidationConfig Config = FValidationConfig::LoadFromFile(ConfigPath);
		Validator.SetConfig(Config);
	}

	ChildSlot
	[
		SNew(SVerticalBox)

		// Header
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(12.0f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock)
				.Text(LOCTEXT("Title", "Character Import Validator"))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 18))
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("Subtitle", "Validate SkeletalMesh assets against studio pipeline rules"))
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 10))
				.ColorAndOpacity(FSlateColor(FLinearColor(0.6f, 0.6f, 0.6f)))
			]
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(12, 0)
		[
			SNew(SSeparator)
		]

		// Controls
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(12.0f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 8, 0)
			[
				SNew(SButton)
				.Text(LOCTEXT("Browse", "Select Asset..."))
				.OnClicked(this, &SValidatorPanel::OnBrowseAssetClicked)
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 8, 0)
			[
				SNew(SButton)
				.Text(LOCTEXT("Validate", "Run Validation"))
				.OnClicked(this, &SValidatorPanel::OnValidateClicked)
				.IsEnabled_Lambda([this]() { return SelectedMesh.IsValid(); })
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SButton)
				.Text(LOCTEXT("Export", "Export JSON Report"))
				.OnClicked(this, &SValidatorPanel::OnExportReportClicked)
				.IsEnabled_Lambda([this]() { return ResultItems.Num() > 0; })
			]
		]

		// Summary
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(12, 4)
		[
			SNew(STextBlock)
			.Text(this, &SValidatorPanel::GetSummaryText)
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 12))
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(12, 0)
		[
			SNew(SSeparator)
		]

		// Results list
		+ SVerticalBox::Slot()
		.FillHeight(1.0f)
		.Padding(12.0f)
		[
			SAssignNew(ResultsListView, SListView<TSharedPtr<FValidationResult>>)
			.ItemHeight(28)
			.ListItemsSource(&ResultItems)
			.OnGenerateRow(this, &SValidatorPanel::GenerateResultRow)
		]
	];
}

FReply SValidatorPanel::OnBrowseAssetClicked()
{
	FContentBrowserModule& CBModule = FModuleManager::LoadModuleChecked<FContentBrowserModule>("ContentBrowser");

	FOpenAssetDialogConfig Config;
	Config.DialogTitleOverride = LOCTEXT("SelectSkelMesh", "Select a SkeletalMesh");
	Config.AssetClassNames.Add(USkeletalMesh::StaticClass()->GetClassPathName());
	Config.bAllowMultipleSelection = false;

	TArray<FAssetData> SelectedAssets = CBModule.Get().CreateModalOpenAssetDialog(Config);
	if (SelectedAssets.Num() > 0)
	{
		SelectedMesh = Cast<USkeletalMesh>(SelectedAssets[0].GetAsset());
	}

	return FReply::Handled();
}

FReply SValidatorPanel::OnValidateClicked()
{
	ResultItems.Empty();
	ErrorCount = 0;
	WarningCount = 0;
	PassCount = 0;

	if (SelectedMesh.IsValid())
	{
		TArray<FValidationResult> Results = Validator.ValidateAsset(SelectedMesh.Get());
		for (auto& R : Results)
		{
			if (R.IsError()) ErrorCount++;
			else if (R.IsWarning()) WarningCount++;
			else PassCount++;

			ResultItems.Add(MakeShared<FValidationResult>(MoveTemp(R)));
		}
	}

	if (ResultsListView.IsValid())
	{
		ResultsListView->RequestListRefresh();
	}

	return FReply::Handled();
}

FReply SValidatorPanel::OnExportReportClicked()
{
	if (ResultItems.Num() == 0) return FReply::Handled();

	TArray<FValidationResult> Results;
	for (const auto& Item : ResultItems)
	{
		Results.Add(*Item);
	}

	FString OutputPath = FPaths::ProjectSavedDir() / TEXT("ValidationReports") /
		FString::Printf(TEXT("Report_%s.json"), *FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S")));

	Validator.ExportReport(Results, OutputPath);

	FPlatformProcess::ExploreFolder(*FPaths::GetPath(OutputPath));
	return FReply::Handled();
}

TSharedRef<ITableRow> SValidatorPanel::GenerateResultRow(
	TSharedPtr<FValidationResult> Item,
	const TSharedRef<STableViewBase>& OwnerTable)
{
	FString SeverityIcon;
	switch (Item->Severity)
	{
		case EValidationSeverity::Error:   SeverityIcon = TEXT("[X]"); break;
		case EValidationSeverity::Warning: SeverityIcon = TEXT("[!]"); break;
		default:                           SeverityIcon = TEXT("[OK]"); break;
	}

	return SNew(STableRow<TSharedPtr<FValidationResult>>, OwnerTable)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(4, 2).VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(FText::FromString(SeverityIcon))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
				.ColorAndOpacity(GetSeverityColor(Item->Severity))
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(4, 2).VAlign(VAlign_Center)
			[
				SNew(SBox).WidthOverride(140)
				[
					SNew(STextBlock)
					.Text(FText::FromString(Item->RuleName))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
				]
			]
			+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(4, 2).VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(FText::FromString(Item->Message))
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 9))
				.AutoWrapText(true)
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(4, 2).VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(FText::FromString(Item->FixSuggestion))
				.Font(FCoreStyle::GetDefaultFontStyle("Italic", 8))
				.ColorAndOpacity(FSlateColor(FLinearColor(0.5f, 0.8f, 1.0f)))
			]
		];
}

FSlateColor SValidatorPanel::GetSeverityColor(EValidationSeverity Severity) const
{
	switch (Severity)
	{
		case EValidationSeverity::Error:   return FSlateColor(FLinearColor(1.0f, 0.3f, 0.3f));
		case EValidationSeverity::Warning: return FSlateColor(FLinearColor(1.0f, 0.85f, 0.2f));
		default:                           return FSlateColor(FLinearColor(0.3f, 1.0f, 0.4f));
	}
}

FText SValidatorPanel::GetSummaryText() const
{
	if (ResultItems.Num() == 0)
	{
		if (SelectedMesh.IsValid())
		{
			return FText::Format(LOCTEXT("Ready", "Ready to validate: {0}"),
				FText::FromString(SelectedMesh->GetName()));
		}
		return LOCTEXT("NoAsset", "Select a SkeletalMesh to validate");
	}

	return FText::Format(LOCTEXT("Summary", "Results: {0} errors, {1} warnings, {2} passed"),
		FText::AsNumber(ErrorCount), FText::AsNumber(WarningCount), FText::AsNumber(PassCount));
}

#undef LOCTEXT_NAMESPACE
