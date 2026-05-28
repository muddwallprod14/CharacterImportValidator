#pragma once

#include "Modules/ModuleManager.h"

class FCharacterImportValidatorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

private:
	void RegisterMenuExtension();
	TSharedRef<class SDockTab> SpawnValidatorTab(const class FSpawnTabArgs& Args);

	static const FName ValidatorTabName;
};
