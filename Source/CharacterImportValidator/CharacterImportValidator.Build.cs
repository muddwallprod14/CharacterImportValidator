using UnrealBuildTool;

public class CharacterImportValidator : ModuleRules
{
	public CharacterImportValidator(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Slate",
			"SlateCore",
			"UnrealEd",
			"EditorStyle",
			"ToolMenus",
			"Json",
			"JsonUtilities",
			"ContentBrowser",
			"AssetRegistry",
			"SkeletalMeshEditor",
			"PhysicsCore"
		});
	}
}
