// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class Backrooms : ModuleRules
{
	public Backrooms(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"UMG",
			"Slate",
			"SlateCore",
			"NavigationSystem",
			"AudioMixer"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { "RHI", "RenderCore", "Renderer", "ImageWrapper" });

		PublicIncludePaths.AddRange(new string[] {
			"Backrooms",
			"Backrooms/Gameplay",
			"Backrooms/Variant_Horror",
			"Backrooms/Variant_Horror/UI",
			"Backrooms/Variant_Shooter",
			"Backrooms/Variant_Shooter/AI",
			"Backrooms/Variant_Shooter/UI",
			"Backrooms/Variant_Shooter/Weapons"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
