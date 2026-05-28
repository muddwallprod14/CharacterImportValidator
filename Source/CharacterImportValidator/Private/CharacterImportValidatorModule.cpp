#include "CharacterImportValidatorModule.h"
#include "SValidatorPanel.h"
#include "ToolMenus.h"
#include "Framework/Docking/TabManager.h"
#include "Widgets/Docking/SDockTab.h"

#define LOCTEXT_NAMESPACE "CharacterImportValidator"

const FName FCharacterImportValidatorModule::ValidatorTabName(TEXT("CharacterImportValidator"));

void FCharacterImportValidatorModule::StartupModule()
{
	FGlobalTabmanager::Get()->RegisterNomadTabSpawner(
		ValidatorTabName,
		FOnSpawnTab::CreateRaw(this, &FCharacterImportValidatorModule::SpawnValidatorTab))
		.SetDisplayName(LOCTEXT("TabTitle", "Character Validator"))
		.SetMenuType(ETabSpawnerMenuType::Hidden);

	RegisterMenuExtension();
}

void FCharacterImportValidatorModule::ShutdownModule()
{
	FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(ValidatorTabName);
}

void FCharacterImportValidatorModule::RegisterMenuExtension()
{
	UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateLambda([]()
	{
		UToolMenu* Menu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Tools");
		FToolMenuSection& Section = Menu->FindOrAddSection("Pipeline");
		Section.AddMenuEntry(
			"CharacterValidator",
			LOCTEXT("MenuEntry", "Character Import Validator"),
			LOCTEXT("MenuTooltip", "Validate SkeletalMesh imports against studio rules"),
			FSlateIcon(),
			FUIAction(FExecuteAction::CreateLambda([]()
			{
				FGlobalTabmanager::Get()->TryInvokeTab(
					FCharacterImportValidatorModule::ValidatorTabName);
			}))
		);
	}));
}

TSharedRef<SDockTab> FCharacterImportValidatorModule::SpawnValidatorTab(const FSpawnTabArgs& Args)
{
	return SNew(SDockTab)
		.TabRole(ETabRole::NomadTab)
		[
			SNew(SValidatorPanel)
		];
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FCharacterImportValidatorModule, CharacterImportValidator)
